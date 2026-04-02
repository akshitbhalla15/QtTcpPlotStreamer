#pragma once

#include <QMainWindow>

class ReceiverWidget;
class TransmitterWidget;

class MainWindow final : public QMainWindow
{
  Q_OBJECT

public:
  enum class Role { Both, TxOnly, RxOnly };

  explicit MainWindow(Role role, QWidget* parent = nullptr);

private:
  QWidget* createLauncherBar();

  Role m_role = Role::Both;
  TransmitterWidget* m_transmitter = nullptr;
  ReceiverWidget* m_receiver = nullptr;
};

