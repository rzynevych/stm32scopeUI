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
    static constexpr int HGRID_CELL_COUNT{10};
    static constexpr int VGRID_CELL_COUNT{8};

public:
    MainWindow(OscilloscopeCore *core, QWidget *parent = nullptr);
    ~MainWindow();

public slots:
    void onPlotDataReady(const PlotData &plotData);

private slots:
    void _onConnectButtonClicked();
    void _onPauseButtonClicked();
    void _onTimeScaleUp();
    void _onTimeScaleDown();
    void _onVpdivChanged(int index);
    void _onMoveUp();
    void _onMoveDown();
    void _onMoveLeft();
    void _onMoveRight();
    void _onSetTrigger();
    void _onSetSampRate();

    void _onAvailablePortsUpdated(const QList<QString> &availablePorts);
    void _onSampPeriodUpdated(double sampPeriod);
    void _onTriggerUpdated(quint8 triggerMode, qint16 triggerVal);
    void _onSerialErrorOccurred(QSerialPort::SerialPortError error, const QString &message);
    void _onConnectionLost(const QString &message);

private:
    void _initControls();
    void _initGraph();
    void _connectSignals();

    void _updateHGrid();
    void _updateVGrid();
    void _updateXAxis();
    void _updateYAxis();
    void _updateTimeScale();
    void _setPaused(bool paused);

    Ui::MainWindow *_ui;
    OscilloscopeCore *_core;
    QList<double> _vpdivVals{1, 0.5, 0.2, 0.1, 0.05};
    QList<double> _uspdivVals{1, 2, 5, 10, 20, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000, 50000, 100000};
    bool   _paused{true};
    int    _uspdivIndex;
    double _samplingPeriod{0.5}; // in microseconds
    double _vpdiv{_vpdivVals[0]};
    double _uspdiv{50};
    double _vShift{0};
    double _hShift{0};
};
#endif // MAINWINDOW_H
