#include "MainWindow.h"
#include "./ui_mainwindow.h"
#include "qcustomplot.h"

#include <QDebug>
#include <algorithm>

#define SAMPLES_COUNT 1000
#define HGRID_CELL_COUNT 10
#define VGRID_CELL_COUNT 8
#define MAX_VOLTAGE_VAL 4.0

MainWindow::MainWindow(OscilloscopeCore *core, QWidget *parent)
    : QMainWindow(parent), _core(core), _ui(new Ui::MainWindow)
{
    // this->setStyleSheet("background-color: black;");

    _ui->setupUi(this);

    _initControls();
    _initGraph();
    _connectSignals();
}

MainWindow::~MainWindow()
{
    delete _ui;
}

void MainWindow::_initControls()
{
    QMap<int, QString> triggerModes{
        {DeviceProtocol::TRIGGER_MODE_AUTO, "Auto"},
        {DeviceProtocol::TRIGGER_MODE_NORMAL, "Normal"},
        {DeviceProtocol::TRIGGER_MODE_SINGLE, "Single"}
    };

    QMap<int, QString> triggerDirections{
        {DeviceProtocol::TRIGGER_DIRECTION_RISING, "Rise"},
        {DeviceProtocol::TRIGGER_DIRECTION_FALLING, "Fall"}
    };

    QMap<int, QString> samplingRates{
        {DeviceProtocol::SR_2MSPS, "2MSa/s"},
        {DeviceProtocol::SR_1MSPS, "1MSa/s"},
        {DeviceProtocol::SR_100KSPS, "100KSa/s"},
        {DeviceProtocol::SR_10KSPS, "10KSa/s"}
    };

    QStringList vpdivStrVals;
    std::transform(_vpdivVals.begin(), _vpdivVals.end(),
                   std::back_inserter(vpdivStrVals),
                   [](double value) { return QString::number(value, 'f', 2); });

    _uspdivIndex = _uspdivVals.indexOf(_uspdiv);

    _ui->portSelector->addItems(_core->availablePorts());
    _ui->triggerModeSelector->addItems(triggerModes.values());
    _ui->triggerDirectionSelector->addItems(triggerDirections.values());
    _ui->sampleRateSelector->addItems(samplingRates.values());
    _ui->vpdivSelector->addItems(vpdivStrVals);

    _ui->triggerValInput->setRange(-MAX_VOLTAGE_VAL, MAX_VOLTAGE_VAL);
    _ui->triggerValInput->setSingleStep(0.1);
}

void MainWindow::_initGraph()
{
    _ui->customPlot->setBackground(QColor(80, 80, 80));
    _ui->customPlot->addGraph();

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

    QPen graphPen = _ui->customPlot->graph(0)->pen();
    graphPen.setWidth(2);
    graphPen.setColor(QColor(255, 255, 0));
    _ui->customPlot->graph(0)->setPen(graphPen);

    _updateXAxis();
    _updateYAxis();

    _updateHGrid();
    _updateVGrid();
}

void MainWindow::_connectSignals()
{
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
    connect(_ui->sampleRateSetButton, &QPushButton::clicked, this, &MainWindow::onSetSampRate);

    connect(_core, &OscilloscopeCore::sampPeriodUpdated, this, &MainWindow::onSampPeriodUpdated);
    connect(_core, &OscilloscopeCore::triggerUpdated, this, &MainWindow::onTriggerUpdated);
    connect(_core, &OscilloscopeCore::updatePlot, this, &MainWindow::onPlotUpdate);
}

void MainWindow::onConnectButtonClicked()
{
    qDebug() << centralWidget()->size();

    if (!_core->startConnection("COM6")) {
        qCritical() << "Failed to start connection!";
        return;
    }
    // onSetSampRate();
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

    _ui->vppValLabel->setText(QString::number(plotData.vpp, 'f', 2) + " V");
    _ui->avgValLabel->setText(QString::number(plotData.avg, 'f', 2) + " V");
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

void MainWindow::onSetSampRate()
{
    quint8 sampRate = _ui->sampleRateSelector->currentIndex();
    qDebug() << "out sampRate:" << sampRate;
    _core->setSampRate(sampRate);
}

void MainWindow::onSampPeriodUpdated(double sampPeriod)
{
    _samplingPeriod = sampPeriod;
    double uspdiv = sampPeriod * SAMPLES_COUNT / HGRID_CELL_COUNT;
    int i = 0;
    while (uspdiv - _uspdivVals[i + 1] >= 0 && i < _uspdivVals.length() - 1) {
        i++;
    }
    _uspdivIndex = i;
    _updateTimeScale();
    _paused = false;
    qDebug() << "onSampPeriodUpdated:" << sampPeriod;
}

void MainWindow::onTriggerUpdated(quint8 triggerMode, qint16 triggerVal)
{
    qDebug() << "in triggerMode:" << triggerMode << "triggerVal:" << triggerVal;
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
    int timeVal = _uspdiv;
    QString unit{"us/div"};
    if (_uspdiv >= 1000) {
        unit = "ms/div";
        timeVal /= 1000;
    }
    _ui->timeScaleLabel->setText(QString::number(timeVal) + " " + unit);
}

void MainWindow::_updateYAxis()
{
    double absRange = _vpdiv * VGRID_CELL_COUNT / 2;
    _ui->customPlot->yAxis->setRange(_vShift - absRange, _vShift + absRange);
}
