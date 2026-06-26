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
    void onSetTrigger();
    void onSetSampRate();

    void onSampPeriodUpdated(double sampPeriod);
    void onTriggerUpdated(quint8 triggerMode, qint16 triggerVal);

private:
    void _initControls();
    void _initGraph();
    void _connectSignals();

    void _updateHGrid();
    void _updateVGrid();
    void _updateXAxis();
    void _updateYAxis();
    void _updateTimeScale();

    Ui::MainWindow *_ui;
    OscilloscopeCore *_core;
    QList<double> _vpdivVals{1, 0.5, 0.2, 0.1, 0.05};
    QList<double> _uspdivVals{10, 20, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000, 50000, 100000};
    bool   _paused{false};
    int    _uspdivIndex;
    double _samplingPeriod{0.5}; // in microseconds
    double _vpdiv{_vpdivVals[0]};
    double _uspdiv{50};
    double _vShift{0};
    double _hShift{0};
};
#endif // MAINWINDOW_H
