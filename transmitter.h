#pragma once

#include <QElapsedTimer>
#include <QList>
#include <QWidget>

class QComboBox;
class QLabel;
class QPushButton;
class QSpinBox;
class QTcpServer;
class QTcpSocket;
class QTimer;

class TransmitterWidget final : public QWidget
{
  Q_OBJECT

public:
  explicit TransmitterWidget(QWidget* parent = nullptr);

private slots:
  void onStartStopClicked();
  void onNewConnection();
  void onSendTick();
  void onRateOrPortChanged();

private:
  enum class SourceType { Sine, Random };
  enum class StreamMode { FramedDouble, RawDouble };

  void setUiEnabled(bool enabled);
  void updateStatusUi();
  void stopAll();
  void startServerIfNeeded();
  void removeClient(QTcpSocket* sock);
  double nextValue();
  QByteArray packFrame(double value) const;
  QByteArray packRaw(double value) const;

  QTcpServer* m_server = nullptr;
  QList<QTcpSocket*> m_clients;
  QTimer* m_timer = nullptr;

  // UI
  QLabel* m_titleLabel = nullptr;
  QComboBox* m_sourceCombo = nullptr;
  QComboBox* m_modeCombo = nullptr;
  QSpinBox* m_rateHzSpin = nullptr;
  QSpinBox* m_portSpin = nullptr;
  QLabel* m_statusDot = nullptr;
  QLabel* m_listenLabel = nullptr;
  QLabel* m_clientsLabel = nullptr;
  QLabel* m_valueLabel = nullptr;
  QLabel* m_txRateLabel = nullptr;
  QPushButton* m_startStopBtn = nullptr;

  // Data generation / stats
  bool m_running = false;
  double m_phase = 0.0;
  double m_lastValue = 0.0;

  quint64 m_txCount = 0;
  QElapsedTimer m_txRateTimer;
};

