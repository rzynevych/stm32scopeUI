#include "MainWindow.h"

#include <QApplication>

#include "OscilloscopeCore.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    OscilloscopeCore core;
    MainWindow w(&core);
    w.show();
    return a.exec();
}
