#include "receiver.h"

#include "qcustomplot.h"

#include <QDataStream>
#include <QDateTime>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QComboBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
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

ReceiverWidget::ReceiverWidget(QWidget* parent)
  : QWidget(parent)
{
  m_socket = new QTcpSocket(this);
  connect(m_socket, &QTcpSocket::connected, this, &ReceiverWidget::onSocketConnected);
  connect(m_socket, &QTcpSocket::disconnected, this, &ReceiverWidget::onSocketDisconnected);
  connect(m_socket, &QTcpSocket::readyRead, this, &ReceiverWidget::onSocketReadyRead);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
  connect(m_socket, &QTcpSocket::errorOccurred, this, &ReceiverWidget::onSocketError);
#else
  connect(m_socket,
          QOverload<QAbstractSocket::SocketError>::of(&QTcpSocket::error),
          this,
          &ReceiverWidget::onSocketError);
#endif

  m_titleLabel = new QLabel("Receiver", this);
  m_titleLabel->setStyleSheet("font-size:18px; font-weight:600;");

  m_ipEdit = new QLineEdit(this);
  m_ipEdit->setText("127.0.0.1");

  m_portSpin = new QSpinBox(this);
  m_portSpin->setRange(1024, 65535);
  m_portSpin->setValue(45454);

  m_modeCombo = new QComboBox(this);
  m_modeCombo->addItem("Framed double (size-prefixed)", static_cast<int>(ReceiveMode::FramedDouble));
  m_modeCombo->addItem("Raw double stream (8 bytes/sample)", static_cast<int>(ReceiveMode::RawDouble));

  m_windowSpin = new QDoubleSpinBox(this);
  m_windowSpin->setRange(1.0, 120.0);
  m_windowSpin->setDecimals(1);
  m_windowSpin->setSingleStep(1.0);
  m_windowSpin->setSuffix(" s");
  m_windowSpin->setValue(m_windowSeconds);
  connect(m_windowSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double v) {
    m_windowSeconds = v;
  });

  m_connectBtn = new QPushButton("Connect", this);
  connect(m_connectBtn, &QPushButton::clicked, this, &ReceiverWidget::onConnectDisconnectClicked);

  m_logBtn = new QPushButton("Start CSV log…", this);
  connect(m_logBtn, &QPushButton::clicked, this, &ReceiverWidget::onChooseLogFileClicked);

  m_statusLabel = new QLabel("Disconnected", this);
  m_rateLabel = new QLabel("RX rate: 0.0 Hz", this);
  m_totalLabel = new QLabel("Total: 0", this);
  m_logLabel = new QLabel("Log: off", this);

  m_plot = new QCustomPlot(this);
  m_plot->addGraph();
  m_plot->graph(0)->setPen(QPen(QColor("#2c7fb8"), 2));
  m_plot->xAxis->setLabel("Time (s)");
  m_plot->yAxis->setLabel("Value");
  m_plot->yAxis->setRange(-1.2, 1.2);
  m_plot->axisRect()->setupFullAxesBox(true);
  m_plot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);

  m_plotTimer = new QTimer(this);
  m_plotTimer->setInterval(33); // ~30 FPS redraw cap
  connect(m_plotTimer, &QTimer::timeout, this, &ReceiverWidget::onPlotTick);
  m_plotTimer->start();

  auto* form = new QGridLayout();
  form->addWidget(new QLabel("IP:", this), 0, 0);
  form->addWidget(m_ipEdit, 0, 1);
  form->addWidget(new QLabel("Port:", this), 1, 0);
  form->addWidget(m_portSpin, 1, 1);
  form->addWidget(new QLabel("Mode:", this), 2, 0);
  form->addWidget(m_modeCombo, 2, 1);
  form->addWidget(new QLabel("Window:", this), 3, 0);
  form->addWidget(m_windowSpin, 3, 1);
  form->addWidget(m_connectBtn, 4, 0, 1, 2);
  form->addWidget(m_logBtn, 5, 0, 1, 2);

  auto* statusBox = new QGroupBox("Status", this);
  auto* statusLayout = new QVBoxLayout(statusBox);
  statusLayout->addWidget(m_statusLabel);
  statusLayout->addWidget(m_rateLabel);
  statusLayout->addWidget(m_totalLabel);
  statusLayout->addWidget(m_logLabel);

  auto* root = new QVBoxLayout(this);
  root->addWidget(m_titleLabel);
  root->addLayout(form);
  root->addWidget(m_plot, 1);
  root->addWidget(statusBox);

  setConnectedUi(false);
}

void ReceiverWidget::onConnectDisconnectClicked()
{
  if (m_socket->state() == QAbstractSocket::ConnectedState ||
      m_socket->state() == QAbstractSocket::ConnectingState) {
    m_socket->disconnectFromHost();
    return;
  }

  m_buffer.clear();
  m_expectedPayloadSize = 0;
  m_totalPackets = 0;
  m_rateCount = 0;
  m_rateTimer.restart();
  m_timeBase.invalidate();

  m_plot->graph(0)->data()->clear();
  m_plot->replot(QCustomPlot::rpQueuedReplot);

  m_socket->connectToHost(m_ipEdit->text().trimmed(), static_cast<quint16>(m_portSpin->value()));
  m_statusLabel->setText("Connecting...");
  m_connectBtn->setText("Disconnect");
}

void ReceiverWidget::onChooseLogFileClicked()
{
  if (m_logging) {
    stopLogging();
    return;
  }

  const QString defaultName = QString("stream_%1.csv").arg(QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss"));
  const QString path =
    QFileDialog::getSaveFileName(this, "Save CSV log", defaultName, "CSV (*.csv)");
  if (path.isEmpty())
    return;

  m_logFile.setFileName(path);
  if (!m_logFile.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
    m_logLabel->setText(QString("Log: failed (%1)").arg(m_logFile.errorString()));
    return;
  }

  m_logStream.setDevice(&m_logFile);
  m_logStream.setRealNumberNotation(QTextStream::FixedNotation);
  m_logStream.setRealNumberPrecision(9);
  m_logStream << "t_seconds,value\n";
  m_logStream.flush();

  m_logging = true;
  m_logBtn->setText("Stop CSV log");
  m_logLabel->setText(QString("Log: %1").arg(path));
}

void ReceiverWidget::onSocketConnected()
{
  setConnectedUi(true);
}

void ReceiverWidget::onSocketDisconnected()
{
  stopLogging();
  setConnectedUi(false);
}

void ReceiverWidget::onSocketError()
{
  const auto err = m_socket->errorString();
  m_statusLabel->setText(QString("Error: %1").arg(err));
}

bool ReceiverWidget::tryParseOneFrame(double* outValue)
{
  if (m_expectedPayloadSize == 0) {
    if (m_buffer.size() < static_cast<int>(sizeof(quint32)))
      return false;

    QDataStream in(m_buffer);
    in.setVersion(streamVersion());
    in.setByteOrder(QDataStream::BigEndian);
    quint32 size = 0;
    in >> size;

    m_buffer.remove(0, static_cast<int>(sizeof(quint32)));
    m_expectedPayloadSize = size;
  }

  if (m_expectedPayloadSize == 0)
    return false;

  if (m_buffer.size() < static_cast<int>(m_expectedPayloadSize))
    return false;

  const QByteArray payload = m_buffer.left(static_cast<int>(m_expectedPayloadSize));
  m_buffer.remove(0, static_cast<int>(m_expectedPayloadSize));
  m_expectedPayloadSize = 0;

  QDataStream in(payload);
  in.setVersion(streamVersion());
  in.setByteOrder(QDataStream::BigEndian);
  double v = 0.0;
  in >> v;
  *outValue = v;
  return true;
}

bool ReceiverWidget::tryParseOneRawDouble(double* outValue)
{
  if (m_buffer.size() < static_cast<int>(sizeof(double)))
    return false;

  const QByteArray chunk = m_buffer.left(static_cast<int>(sizeof(double)));
  m_buffer.remove(0, static_cast<int>(sizeof(double)));

  QDataStream in(chunk);
  in.setVersion(streamVersion());
  in.setByteOrder(QDataStream::BigEndian);
  double v = 0.0;
  in >> v;
  *outValue = v;
  return true;
}

void ReceiverWidget::onSocketReadyRead()
{
  m_buffer.append(m_socket->readAll());

  const auto mode = static_cast<ReceiveMode>(m_modeCombo->currentData().toInt());
  double value = 0.0;
  const auto parseOne = [this, mode](double* out) -> bool {
    return (mode == ReceiveMode::RawDouble) ? tryParseOneRawDouble(out) : tryParseOneFrame(out);
  };

  while (parseOne(&value)) {
    pushPoint(value);
    m_totalPackets++;
    m_rateCount++;
  }

  m_totalLabel->setText(QString("Total: %1").arg(m_totalPackets));

  if (m_rateTimer.isValid() && m_rateTimer.elapsed() >= 1000) {
    const double seconds = m_rateTimer.elapsed() / 1000.0;
    const double hz = seconds > 0 ? (m_rateCount / seconds) : 0.0;
    m_rateLabel->setText(QString("RX rate: %1 Hz").arg(hz, 0, 'f', 1));
    m_rateTimer.restart();
    m_rateCount = 0;
  }
}

void ReceiverWidget::pushPoint(double value)
{
  if (!m_timeBase.isValid())
    m_timeBase.start();

  const double t = m_timeBase.elapsed() / 1000.0;
  m_plot->graph(0)->addData(t, value);
  m_plot->graph(0)->data()->removeBefore(t - m_windowSeconds);

  m_plot->xAxis->setRange(t, m_windowSeconds, Qt::AlignRight);
  m_plot->graph(0)->rescaleValueAxis(true);

  if (m_logging && m_logFile.isOpen()) {
    m_logStream << t << "," << value << "\n";
    if ((m_totalPackets % 50) == 0)
      m_logStream.flush();
  }
}

void ReceiverWidget::onPlotTick()
{
  m_plot->replot(QCustomPlot::rpQueuedReplot);
}

void ReceiverWidget::setConnectedUi(bool connected)
{
  m_ipEdit->setEnabled(!connected);
  m_portSpin->setEnabled(!connected);
  m_modeCombo->setEnabled(!connected);

  if (connected) {
    m_statusLabel->setText("Connected");
    m_connectBtn->setText("Disconnect");
  } else {
    if (m_socket->state() == QAbstractSocket::ConnectingState) {
      m_statusLabel->setText("Connecting...");
      m_connectBtn->setText("Disconnect");
    } else {
      m_statusLabel->setText("Disconnected");
      m_connectBtn->setText("Connect");
      m_rateLabel->setText("RX rate: 0.0 Hz");
    }
  }
}

void ReceiverWidget::stopLogging()
{
  if (!m_logging)
    return;

  m_logging = false;
  if (m_logFile.isOpen()) {
    m_logStream.flush();
    m_logFile.close();
  }
  m_logBtn->setText("Start CSV log…");
  m_logLabel->setText("Log: off");
}

