#pragma once

#include <QByteArray>
#include <QElapsedTimer>
#include <QFile>
#include <QTextStream>
#include <QWidget>

class QCustomPlot;
class QLabel;
class QLineEdit;
class QPushButton;
class QDoubleSpinBox;
class QSpinBox;
class QTcpSocket;
class QTimer;

class ReceiverWidget final : public QWidget
{
  Q_OBJECT

public:
  explicit ReceiverWidget(QWidget* parent = nullptr);

private slots:
  void onConnectDisconnectClicked();
  void onChooseLogFileClicked();
  void onSocketConnected();
  void onSocketDisconnected();
  void onSocketReadyRead();
  void onSocketError();
  void onPlotTick();

private:
  enum class ReceiveMode { FramedDouble, RawDouble };

  void setConnectedUi(bool connected);
  void pushPoint(double value);
  bool tryParseOneFrame(double* outValue);
  bool tryParseOneRawDouble(double* outValue);
  void stopLogging();

  QTcpSocket* m_socket = nullptr;

  // Framing
  QByteArray m_buffer;
  quint32 m_expectedPayloadSize = 0;

  // UI
  QLabel* m_titleLabel = nullptr;
  QLineEdit* m_ipEdit = nullptr;
  QSpinBox* m_portSpin = nullptr;
  class QComboBox* m_modeCombo = nullptr;
  QDoubleSpinBox* m_windowSpin = nullptr;
  QPushButton* m_connectBtn = nullptr;
  QPushButton* m_logBtn = nullptr;
  QLabel* m_statusLabel = nullptr;
  QLabel* m_rateLabel = nullptr;
  QLabel* m_totalLabel = nullptr;
  QLabel* m_logLabel = nullptr;
  QCustomPlot* m_plot = nullptr;

  // Plot data
  QElapsedTimer m_timeBase;
  double m_windowSeconds = 10.0;
  QTimer* m_plotTimer = nullptr;

  // Stats
  quint64 m_totalPackets = 0;
  quint64 m_rateCount = 0;
  QElapsedTimer m_rateTimer;

  // CSV logging
  bool m_logging = false;
  QFile m_logFile;
  QTextStream m_logStream;
};

