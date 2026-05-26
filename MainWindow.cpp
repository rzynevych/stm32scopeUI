#include "MainWindow.h"
#include "./ui_mainwindow.h"
#include "qcustomplot.h"

#include <QDebug>
#include <algorithm>

#define HGRID_CELL_COUNT 10
#define VGRID_CELL_COUNT 8
#define MAX_VOLTAGE_VAL 4.0

MainWindow::MainWindow(OscilloscopeCore *core, QWidget *parent)
    : QMainWindow(parent), _core(core), _ui(new Ui::MainWindow)
{
    // this->setStyleSheet("background-color: black;");

    _ui->setupUi(this);


    QStringList vpdivStrVals;
    std::transform(_vpdivVals.begin(), _vpdivVals.end(),
                   std::back_inserter(vpdivStrVals),
                   [](double value) { return QString::number(value, 'f', 1); });

    for (int i = 0; i < 1000;) {
        if (i < 100) {
            i += 10;
        } else {
            i += 100;
        }
        _uspdivVals.append(i);
        if (_uspdiv == i) {
            _uspdivIndex = _uspdivVals.length() - 1;
        }
    }

    QMap<int, QString> triggerModes{
        {SamplingDevice::TRIGGER_MODE_AUTO, "Auto"},
        {SamplingDevice::TRIGGER_MODE_NORMAL, "Normal"},
        {SamplingDevice::TRIGGER_MODE_SINGLE, "Single"}
    };

    QMap<int, QString> triggerDirections{
        {SamplingDevice::TRIGGER_DIRECTION_RISING, "Rise"},
        {SamplingDevice::TRIGGER_DIRECTION_FALLING, "Fall"}
    };

    _ui->triggerModeSelector->addItems(triggerModes.values());
    _ui->triggerDirectionSelector->addItems(triggerDirections.values());
    _ui->portSelector->addItems(_core->availablePorts());
    _ui->vpdivSelector->addItems(vpdivStrVals);
    _ui->sampleRateSelector->addItems({"1 MSa/s", "0.1 MSa/s"});

    _ui->triggerValInput->setRange(-MAX_VOLTAGE_VAL, MAX_VOLTAGE_VAL);
    _ui->triggerValInput->setSingleStep(0.1);

    _ui->customPlot->setBackground(QColor(80, 80, 80));

    _ui->customPlot->addGraph();

    connect(_ui->connectButton, &QPushButton::clicked, this, &MainWindow::onConnectButtonClicked);
    connect(_ui->pauseButton, &QPushButton::clicked, this, &MainWindow::onPauseButtonClicked);
    connect(_ui->timeScaleDown, &QPushButton::clicked, this, &MainWindow::onTimeScaleDown);
    connect(_ui->timeScaleUp, &QPushButton::clicked, this, &MainWindow::onTimeScaleUp);
    connect(_ui->vpdivSelector, &QComboBox::currentIndexChanged, this, &MainWindow::onVpdivChanged);
    connect(_ui->moveUp, &QPushButton::clicked, this, &MainWindow::onMoveUp);
    connect(_ui->moveDown, &QPushButton::clicked, this, &MainWindow::onMoveDown);
    connect(_ui->moveLeft, &QPushButton::clicked, this, &MainWindow::onMoveLeft);
    connect(_ui->moveRight, &QPushButton::clicked, this, &MainWindow::onMoveRight);

    connect(_ui->setTriggerButton, &QPushButton::clicked, this, &MainWindow::onSetTrigger);

    connect(_core, &OscilloscopeCore::settingsUpdated, this, &MainWindow::onSettingsUpdated);
    connect(_core, &OscilloscopeCore::updatePlot, this, &MainWindow::onPlotUpdate);

    QCPAxis *x = _ui->customPlot->xAxis;
    QCPAxis *y = _ui->customPlot->yAxis;

    // Hide axis visuals
    x->setTicks(false);
    x->setTickLabels(false);
    x->setBasePen(Qt::NoPen);
    x->setTickPen(Qt::NoPen);
    x->setSubTickPen(Qt::NoPen);

    y->setTicks(false);
    y->setTickLabels(false);
    y->setBasePen(Qt::NoPen);
    y->setTickPen(Qt::NoPen);
    y->setSubTickPen(Qt::NoPen);

    // Keep grid visible
    x->grid()->setVisible(true);
    y->grid()->setVisible(true);

    _ui->customPlot->axisRect()->setAutoMargins(QCP::msNone);
    _ui->customPlot->axisRect()->setMargins(QMargins(0, 0, 0, 0));

    _updateXAxis();
    _updateYAxis();

    _updateHGrid();
    _updateVGrid();
}

MainWindow::~MainWindow()
{
    delete _ui;
}

void MainWindow::onConnectButtonClicked()
{
    qDebug() << centralWidget()->size();

    qDebug() << "startConnection:" << _core->startConnection("COM6");
}

void MainWindow::onPauseButtonClicked()
{
    _paused = !_paused;
    _ui->pauseButton->setText(_paused ? "Run" : "Pause");
}

void MainWindow::onPlotUpdate(const PlotData &plotData)
{
    if (_paused) {
        return;
    }

    _samplingPeriod = plotData.samplingPeriod;

    _ui->vppValLabel->setText(QString::number(plotData.vpp, 'f', 2) + " V");
    _ui->freqValLabel->setText(QString::number(plotData.freq, 'f', 0) + "Hz");
    _ui->customPlot->graph(0)->setData(plotData.timePoints, plotData.samples);
    _ui->customPlot->replot();
}

void MainWindow::onTimeScaleUp()
{
    if (_uspdivIndex == 0) {
        return;
    }
    _uspdivIndex--;
    _updateTimeScale();
}

void MainWindow::onTimeScaleDown()
{
    if (_uspdivIndex == _uspdivVals.length() - 1) {
        return;
    }
    _uspdivIndex++;
    _updateTimeScale();
}

void MainWindow::_updateTimeScale()
{
    _uspdiv = _uspdivVals[_uspdivIndex];
    _updateXAxis();
    _updateHGrid();
    _ui->customPlot->replot();
}

void MainWindow::onVpdivChanged(int index)
{
    _vpdiv = _vpdivVals[index];
    _updateYAxis();
    _updateVGrid();
    _ui->customPlot->replot();
}

void MainWindow::onMoveUp()
{
    _vShift -= _vpdiv;
    _updateYAxis();
    _ui->customPlot->replot();
}

void MainWindow::onMoveDown()
{
    _vShift += _vpdiv;
    _updateYAxis();
    _ui->customPlot->replot();
}

void MainWindow::onMoveLeft()
{
    _hShift -= _uspdiv;
    _updateXAxis();
    _ui->customPlot->replot();
}

void MainWindow::onMoveRight()
{
    _hShift += _uspdiv;
    _updateXAxis();
    _ui->customPlot->replot();
}

void MainWindow::onSetTrigger()
{
    quint8 triggerMode = _ui->triggerModeSelector->currentIndex() | _ui->triggerDirectionSelector->currentIndex() << 7;
    qint16 triggerVal = static_cast<qint16>(_ui->triggerValInput->value() * 1000);
    qDebug() << "out triggerMode:" << triggerMode << "triggerVal:" << triggerVal;
    _core->setTrigger(triggerMode, triggerVal);
}

void MainWindow::onSettingsUpdated(const DeviceSettings &deviceSettings)
{
    qDebug() << "in triggerMode:" << deviceSettings.triggerMode << "triggerVal:" << deviceSettings.triggerVal;
}

void MainWindow::_updateHGrid()
{
    // Grid generators
    QSharedPointer<QCPAxisTickerFixed> xTicker(new QCPAxisTickerFixed);
    xTicker->setTickStep(_uspdiv);

    _ui->customPlot->xAxis->setTicker(xTicker);
}

void MainWindow::_updateVGrid()
{
    // Grid generators
    QSharedPointer<QCPAxisTickerFixed> yTicker(new QCPAxisTickerFixed);
    yTicker->setTickStep(_vpdiv);

    _ui->customPlot->yAxis->setTicker(yTicker);
}

void MainWindow::_updateXAxis()
{
    double absRange = _uspdiv * HGRID_CELL_COUNT / 2;
    _ui->customPlot->xAxis->setRange(-absRange + _hShift, absRange + _hShift);
    _ui->timeScaleLabel->setText(QString::number(_uspdiv) + " us/div");
}

void MainWindow::_updateYAxis()
{
    double absRange = _vpdiv * VGRID_CELL_COUNT / 2;
    _ui->customPlot->yAxis->setRange(_vShift - absRange, _vShift + absRange);
}
