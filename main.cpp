#include "MainWindow.h"

#include <QApplication>

#include "OscilloscopeCore.h"

int main(int argc, char *argv[])
{
    qputenv("QT_ENABLE_HIGHDPI_SCALING", "0");
    QApplication::setStyle("Fusion");

    QApplication a(argc, argv);
    OscilloscopeCore core;
    MainWindow w(&core);
    w.show();
    return a.exec();
}
