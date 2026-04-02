#include "mainwindow.h"

#include <QApplication>
#include <QString>

int main(int argc, char *argv[])
{
  QApplication app(argc, argv);

  MainWindow::Role role = MainWindow::Role::Both;
  const QStringList args = QCoreApplication::arguments();
  for (const QString& a : args) {
    if (a == "--role=tx" || a == "--tx")
      role = MainWindow::Role::TxOnly;
    else if (a == "--role=rx" || a == "--rx")
      role = MainWindow::Role::RxOnly;
    else if (a == "--role=both")
      role = MainWindow::Role::Both;
  }

  MainWindow w(role);
  w.resize(role == MainWindow::Role::Both ? 1200 : 520, 700);
  w.show();

  return app.exec();
}
