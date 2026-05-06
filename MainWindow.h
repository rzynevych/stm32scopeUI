#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "OscilloscopeCore.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(OscilloscopeCore *core, QWidget *parent = nullptr);
    ~MainWindow();

public slots:
    void onPlotUpdate(const QList<double> &timePoints, const QList<double> &samples, double time);
    void onConnectButtonClicked();
    void onPauseButtonClicked();

private:
    Ui::MainWindow *_ui;
    OscilloscopeCore *_core;
    bool _paused = false;
};
#endif // MAINWINDOW_H
