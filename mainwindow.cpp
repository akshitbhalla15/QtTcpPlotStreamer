#include "mainwindow.h"

#include "receiver.h"
#include "transmitter.h"

#include <QCoreApplication>
#include <QHBoxLayout>
#include <QProcess>
#include <QPushButton>
#include <QSplitter>
#include <QVBoxLayout>
#include <QWidget>

MainWindow::MainWindow(Role role, QWidget* parent)
  : QMainWindow(parent), m_role(role)
{
  auto* root = new QWidget(this);
  auto* rootLayout = new QVBoxLayout(root);
  rootLayout->setContentsMargins(8, 8, 8, 8);
  rootLayout->setSpacing(8);

  if (m_role == Role::Both)
    rootLayout->addWidget(createLauncherBar());

  if (m_role == Role::Both) {
    auto* splitter = new QSplitter(root);
    splitter->setHandleWidth(8);

    m_transmitter = new TransmitterWidget(splitter);
    m_receiver = new ReceiverWidget(splitter);

    splitter->addWidget(m_transmitter);
    splitter->addWidget(m_receiver);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    rootLayout->addWidget(splitter, 1);

    setWindowTitle("Qt TCP Real-Time Stream (Both Sides)");
  } else if (m_role == Role::TxOnly) {
    m_transmitter = new TransmitterWidget(root);
    rootLayout->addWidget(m_transmitter, 1);
    setWindowTitle("Qt TCP Real-Time Stream (Transmitter)");
  } else {
    m_receiver = new ReceiverWidget(root);
    rootLayout->addWidget(m_receiver, 1);
    setWindowTitle("Qt TCP Real-Time Stream (Receiver)");
  }

  setCentralWidget(root);
}

QWidget* MainWindow::createLauncherBar()
{
  auto* bar = new QWidget(this);
  auto* layout = new QHBoxLayout(bar);
  layout->setContentsMargins(0, 0, 0, 0);

  auto* openTx = new QPushButton("Open Transmitter Window", bar);
  auto* openRx = new QPushButton("Open Receiver Window", bar);
  layout->addWidget(openTx);
  layout->addWidget(openRx);
  layout->addStretch(1);

  auto launchRole = [](const QString& role) {
    const QString exe = QCoreApplication::applicationFilePath();
    QProcess::startDetached(exe, {QString("--role=%1").arg(role)});
  };

  connect(openTx, &QPushButton::clicked, this, [launchRole]() { launchRole("tx"); });
  connect(openRx, &QPushButton::clicked, this, [launchRole]() { launchRole("rx"); });

  return bar;
}

