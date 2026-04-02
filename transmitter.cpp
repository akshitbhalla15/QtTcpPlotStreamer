#include "transmitter.h"

#include <QtMath>

#include <QComboBox>
#include <QDataStream>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSpinBox>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <QVBoxLayout>

static int streamVersion()
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
  return QDataStream::Qt_6_2;
#else
  return QDataStream::Qt_5_15;
#endif
}

static void setStatusDot(QLabel* label, const QColor& color)
{
  const int size = 18;
  label->setFixedSize(size, size);
  label->setStyleSheet(QString("border-radius:%1px; background:%2; border:1px solid #333;")
                         .arg(size / 2)
                         .arg(color.name()));
}

TransmitterWidget::TransmitterWidget(QWidget* parent)
  : QWidget(parent)
{
  m_server = new QTcpServer(this);
  connect(m_server, &QTcpServer::newConnection, this, &TransmitterWidget::onNewConnection);

  m_timer = new QTimer(this);
  connect(m_timer, &QTimer::timeout, this, &TransmitterWidget::onSendTick);

  m_titleLabel = new QLabel("Transmitter", this);
  m_titleLabel->setStyleSheet("font-size:18px; font-weight:600;");

  m_sourceCombo = new QComboBox(this);
  m_sourceCombo->addItem("Sine", static_cast<int>(SourceType::Sine));
  m_sourceCombo->addItem("Random", static_cast<int>(SourceType::Random));

  m_modeCombo = new QComboBox(this);
  m_modeCombo->addItem("Framed double (size-prefixed)", static_cast<int>(StreamMode::FramedDouble));
  m_modeCombo->addItem("Raw double stream (8 bytes/sample)", static_cast<int>(StreamMode::RawDouble));

  m_rateHzSpin = new QSpinBox(this);
  m_rateHzSpin->setRange(1, 200);
  m_rateHzSpin->setValue(20); // 50ms
  m_rateHzSpin->setSuffix(" Hz");
  connect(m_rateHzSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int) {
    onRateOrPortChanged();
  });

  m_portSpin = new QSpinBox(this);
  m_portSpin->setRange(1024, 65535);
  m_portSpin->setValue(45454);
  connect(m_portSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int) {
    onRateOrPortChanged();
  });

  m_statusDot = new QLabel(this);
  setStatusDot(m_statusDot, QColor("#d9534f")); // red

  m_listenLabel = new QLabel("Server: stopped", this);
  m_clientsLabel = new QLabel("Clients: 0", this);
  m_valueLabel = new QLabel("Value: --", this);
  m_txRateLabel = new QLabel("TX rate: 0.0 Hz", this);

  m_startStopBtn = new QPushButton("Start", this);
  connect(m_startStopBtn, &QPushButton::clicked, this, &TransmitterWidget::onStartStopClicked);

  auto* form = new QGridLayout();
  form->addWidget(new QLabel("Source:", this), 0, 0);
  form->addWidget(m_sourceCombo, 0, 1);
  form->addWidget(new QLabel("Mode:", this), 1, 0);
  form->addWidget(m_modeCombo, 1, 1);
  form->addWidget(new QLabel("Rate:", this), 2, 0);
  form->addWidget(m_rateHzSpin, 2, 1);
  form->addWidget(new QLabel("Listen port:", this), 3, 0);
  form->addWidget(m_portSpin, 3, 1);

  auto* statusRow = new QHBoxLayout();
  statusRow->addWidget(new QLabel("Receiver:", this));
  statusRow->addWidget(m_statusDot);
  statusRow->addStretch(1);

  auto* statsBox = new QGroupBox("Status", this);
  auto* statsLayout = new QVBoxLayout(statsBox);
  statsLayout->addLayout(statusRow);
  statsLayout->addWidget(m_listenLabel);
  statsLayout->addWidget(m_clientsLabel);
  statsLayout->addWidget(m_valueLabel);
  statsLayout->addWidget(m_txRateLabel);

  auto* root = new QVBoxLayout(this);
  root->addWidget(m_titleLabel);
  root->addLayout(form);
  root->addWidget(statsBox);
  root->addStretch(1);
  root->addWidget(m_startStopBtn);

  updateStatusUi();
}

void TransmitterWidget::onRateOrPortChanged()
{
  if (!m_running)
    return;

  const int hz = m_rateHzSpin->value();
  const int intervalMs = qMax(1, 1000 / hz);
  m_timer->setInterval(intervalMs);
}

void TransmitterWidget::onStartStopClicked()
{
  if (m_running) {
    stopAll();
    return;
  }

  startServerIfNeeded();

  m_txCount = 0;
  m_txRateTimer.restart();
  m_phase = 0.0;
  m_running = true;
  m_startStopBtn->setText("Stop");

  const int hz = m_rateHzSpin->value();
  const int intervalMs = qMax(1, 1000 / hz);
  m_timer->start(intervalMs);

  updateStatusUi();
}

void TransmitterWidget::startServerIfNeeded()
{
  if (m_server->isListening())
    return;

  const quint16 port = static_cast<quint16>(m_portSpin->value());
  const bool ok = m_server->listen(QHostAddress::AnyIPv4, port);
  if (!ok) {
    m_listenLabel->setText(QString("Server: failed (%1)").arg(m_server->errorString()));
  }
}

void TransmitterWidget::stopAll()
{
  m_running = false;
  m_timer->stop();
  m_startStopBtn->setText("Start");

  const auto clients = m_clients;
  m_clients.clear();
  for (QTcpSocket* c : clients) {
    if (!c)
      continue;
    c->disconnect(this);
    c->disconnectFromHost();
    c->deleteLater();
  }

  if (m_server->isListening())
    m_server->close();

  updateStatusUi();
}

void TransmitterWidget::onNewConnection()
{
  while (m_server->hasPendingConnections()) {
    auto* sock = m_server->nextPendingConnection();
    if (!sock)
      continue;

    m_clients.push_back(sock);
    connect(sock, &QTcpSocket::disconnected, this, [this, sock]() { removeClient(sock); });
  }

  updateStatusUi();
}

void TransmitterWidget::removeClient(QTcpSocket* sock)
{
  if (!sock)
    return;

  m_clients.removeAll(sock);
  sock->deleteLater();
  updateStatusUi();
}

double TransmitterWidget::nextValue()
{
  const auto source = static_cast<SourceType>(m_sourceCombo->currentData().toInt());
  switch (source) {
    case SourceType::Sine: {
      const double v = qSin(m_phase);
      m_phase += 0.15;
      return v;
    }
    case SourceType::Random: {
      return (QRandomGenerator::global()->generateDouble() * 2.0) - 1.0;
    }
  }
  return 0.0;
}

QByteArray TransmitterWidget::packFrame(double value) const
{
  QByteArray payload;
  {
    QDataStream out(&payload, QIODevice::WriteOnly);
    out.setVersion(streamVersion());
    out.setByteOrder(QDataStream::BigEndian);
    out << value;
  }

  QByteArray frame;
  frame.reserve(static_cast<int>(sizeof(quint32) + payload.size()));
  {
    QDataStream out(&frame, QIODevice::WriteOnly);
    out.setVersion(streamVersion());
    out.setByteOrder(QDataStream::BigEndian);
    out << static_cast<quint32>(payload.size());
  }
  frame.append(payload);
  return frame;
}

QByteArray TransmitterWidget::packRaw(double value) const
{
  QByteArray bytes;
  bytes.reserve(static_cast<int>(sizeof(double)));
  QDataStream out(&bytes, QIODevice::WriteOnly);
  out.setVersion(streamVersion());
  out.setByteOrder(QDataStream::BigEndian);
  out << value;
  return bytes;
}

void TransmitterWidget::onSendTick()
{
  m_lastValue = nextValue();
  m_valueLabel->setText(QString("Value: %1").arg(m_lastValue, 0, 'f', 6));

  if (!m_clients.isEmpty()) {
    const auto mode = static_cast<StreamMode>(m_modeCombo->currentData().toInt());
    const QByteArray bytes = (mode == StreamMode::RawDouble) ? packRaw(m_lastValue) : packFrame(m_lastValue);
    for (QTcpSocket* c : m_clients) {
      if (!c || c->state() != QAbstractSocket::ConnectedState)
        continue;
      const qint64 written = c->write(bytes);
      if (written == bytes.size())
        m_txCount++;
    }
  }

  if (m_txRateTimer.isValid() && m_txRateTimer.elapsed() >= 1000) {
    const double seconds = m_txRateTimer.elapsed() / 1000.0;
    const double hz = seconds > 0 ? (m_txCount / seconds) : 0.0;
    m_txRateLabel->setText(QString("TX rate: %1 Hz").arg(hz, 0, 'f', 1));
    m_txRateTimer.restart();
    m_txCount = 0;
  }
}

void TransmitterWidget::setUiEnabled(bool enabled)
{
  m_sourceCombo->setEnabled(enabled);
  m_modeCombo->setEnabled(enabled);
  m_rateHzSpin->setEnabled(enabled);
  m_portSpin->setEnabled(enabled);
}

void TransmitterWidget::updateStatusUi()
{
  int connectedCount = 0;
  for (QTcpSocket* c : m_clients) {
    if (c && c->state() == QAbstractSocket::ConnectedState)
      connectedCount++;
  }
  const bool connected = connectedCount > 0;
  setStatusDot(m_statusDot, connected ? QColor("#5cb85c") : QColor("#d9534f"));

  if (m_server->isListening()) {
    m_listenLabel->setText(QString("Server: listening on %1")
                             .arg(static_cast<int>(m_server->serverPort())));
  } else {
    if (!m_running)
      m_listenLabel->setText("Server: stopped");
  }
  m_clientsLabel->setText(QString("Clients: %1").arg(connectedCount));

  if (m_running) {
    setUiEnabled(false);
  } else {
    setUiEnabled(true);
    m_valueLabel->setText("Value: --");
    m_txRateLabel->setText("TX rate: 0.0 Hz");
  }
}

