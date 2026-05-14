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
    void onPlotUpdate(const PlotData &plotData);

private slots:
    void onConnectButtonClicked();
    void onPauseButtonClicked();
    void onTimeScaleUp();
    void onTimeScaleDown();
    void onVpdivChanged(int index);
    void onMoveUp();
    void onMoveDown();
    void onMoveLeft();
    void onMoveRight();

private:
    void _updateHGrid();
    void _updateVGrid();
    void _updateXAxis();
    void _updateYAxis();
    void _updateTimeScale();

    Ui::MainWindow *_ui;
    OscilloscopeCore *_core;
    QList<double> _vpdivVals{0.5, 1, 2, 5, 10};
    bool   _paused{false};
    int    _timeScaleFactor{1};
    double _duration{1000};
    double _vpdiv{0.5};
    double _uspdiv{100};
    double _vShift{0};
    double _hShift{0};
};
#endif // MAINWINDOW_H
