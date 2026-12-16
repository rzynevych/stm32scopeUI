#include "MainWindow.h"
#include "./ui_mainwindow.h"
#include "qcustomplot.h"

#include <QDebug>
#include <QSignalBlocker>
#include <algorithm>

using namespace DeviceProtocol;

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
        {TRIGGER_MODE_AUTO, "Auto"},
        {TRIGGER_MODE_NORMAL, "Normal"},
        {TRIGGER_MODE_SINGLE, "Single"}
    };

    QMap<int, QString> triggerDirections{
        {TRIGGER_DIRECTION_RISING, "Rise"},
        {TRIGGER_DIRECTION_FALLING, "Fall"}
    };

    QMap<int, QString> samplingRates{
        {SR_2MSPS, "2MSa/s"},
        {SR_1MSPS, "1MSa/s"},
        {SR_100KSPS, "100KSa/s"},
        {SR_10KSPS, "10KSa/s"}
    };

    QStringList vpdivStrVals;
    std::transform(_vpdivVals.begin(), _vpdivVals.end(),
                   std::back_inserter(vpdivStrVals),
                   [](double value) { return QString::number(value, 'f', 2); });

    _uspdivIndex = _uspdivVals.indexOf(_uspdiv);

    _ui->triggerModeSelector->addItems(triggerModes.values());
    _ui->triggerDirectionSelector->addItems(triggerDirections.values());
    _ui->sampleRateSelector->addItems(samplingRates.values());
    _ui->vpdivSelector->addItems(vpdivStrVals);

    _ui->triggerValInput->setRange(-MAX_SAMPLE_VOLTAGE, MAX_SAMPLE_VOLTAGE);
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

    _ui->customPlot->setNoAntialiasingOnDrag(true);
    _ui->customPlot->graph(0)->setAntialiased(false);
    _ui->customPlot->setAntialiasedElements(QCP::aeNone);

    _ui->customPlot->setOpenGl(true);

    _updateXAxis();
    _updateYAxis();

    _updateHGrid();
    _updateVGrid();
}

void MainWindow::_connectSignals()
{
    connect(_ui->connectButton, &QPushButton::clicked, this, &MainWindow::_onConnectButtonClicked);
    connect(_ui->pauseButton, &QPushButton::clicked, this, &MainWindow::_onPauseButtonClicked);
    connect(_ui->timeScaleDown, &QPushButton::clicked, this, &MainWindow::_onTimeScaleDown);
    connect(_ui->timeScaleUp, &QPushButton::clicked, this, &MainWindow::_onTimeScaleUp);
    connect(_ui->vpdivSelector, &QComboBox::currentIndexChanged, this, &MainWindow::_onVpdivChanged);
    connect(_ui->moveUp, &QPushButton::clicked, this, &MainWindow::_onMoveUp);
    connect(_ui->moveDown, &QPushButton::clicked, this, &MainWindow::_onMoveDown);
    connect(_ui->moveLeft, &QPushButton::clicked, this, &MainWindow::_onMoveLeft);
    connect(_ui->moveRight, &QPushButton::clicked, this, &MainWindow::_onMoveRight);

    connect(_ui->setTriggerButton, &QPushButton::clicked, this, &MainWindow::_onSetTrigger);
    connect(_ui->sampleRateSetButton, &QPushButton::clicked, this, &MainWindow::_onSetSampRate);

    connect(_core, &OscilloscopeCore::availablePortsUpdated, this, &MainWindow::_onAvailablePortsUpdated);
    connect(_core, &OscilloscopeCore::sampPeriodUpdated, this, &MainWindow::_onSampPeriodUpdated);
    connect(_core, &OscilloscopeCore::triggerUpdated, this, &MainWindow::_onTriggerUpdated);
    connect(_core, &OscilloscopeCore::serialErrorOccurred, this, &MainWindow::_onSerialErrorOccurred);
    connect(_core, &OscilloscopeCore::connectionLost, this, &MainWindow::_onConnectionLost);
    connect(_core, &OscilloscopeCore::plotDataReady, this, &MainWindow::onPlotDataReady);
}

void MainWindow::_onConnectButtonClicked()
{
    QString portName = _ui->portSelector->currentText();
    if (_core->isConnected()) {
        _core->stopConnection();
        _ui->statusBar->showMessage("Disconnected");
        _ui->connectButton->setText("Connect");
    } else {
        if (_core->startConnection(portName)) {
            _onSetSampRate();
            _onSetTrigger();
            _ui->statusBar->showMessage("Connected to " + portName);
            _ui->connectButton->setText("Disconnect");
        } else {
            _ui->statusBar->showMessage("Failed to start connection!");
            return;
        }
    }
}

void MainWindow::_onPauseButtonClicked()
{
    _setPaused(!_paused);
}

void MainWindow::_setPaused(bool paused)
{
    _paused = paused;
    _ui->pauseButton->setText(_paused ? "Run" : "Pause");
}

void MainWindow::onPlotDataReady(const PlotData &plotData)
{
    if (_paused) {
        return;
    }

    static int counter = 0;
    // qDebug() << "counter:" << counter;
    counter++;

    _ui->vppValLabel->setText(QString::number(plotData.vpp, 'f', 2) + " V");
    _ui->avgValLabel->setText(QString::number(plotData.avg, 'f', 2) + " V");
    _ui->freqValLabel->setText(QString::number(plotData.freq, 'f', 0) + "Hz");
    _ui->customPlot->graph(0)->setData(plotData.timePoints, plotData.samples);
    _ui->customPlot->replot();
}

void MainWindow::_onTimeScaleUp()
{
    if (_uspdivIndex == 0) {
        return;
    }
    _uspdivIndex--;
    _updateTimeScale();
}

void MainWindow::_onTimeScaleDown()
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

void MainWindow::_onVpdivChanged(int index)
{
    _vpdiv = _vpdivVals[index];
    _updateYAxis();
    _updateVGrid();
    _ui->customPlot->replot();
}

void MainWindow::_onMoveUp()
{
    _vShift -= _vpdiv;
    _updateYAxis();
    _ui->customPlot->replot();
}

void MainWindow::_onMoveDown()
{
    _vShift += _vpdiv;
    _updateYAxis();
    _ui->customPlot->replot();
}

void MainWindow::_onMoveLeft()
{
    _hShift -= _uspdiv;
    _updateXAxis();
    _ui->customPlot->replot();
}

void MainWindow::_onMoveRight()
{
    _hShift += _uspdiv;
    _updateXAxis();
    _ui->customPlot->replot();
}

void MainWindow::_onSetTrigger()
{
    quint8 triggerMode = _ui->triggerModeSelector->currentIndex();
    quint8 triggerDirection = _ui->triggerDirectionSelector->currentIndex();
    qint16 triggerVal = static_cast<qint16>(_ui->triggerValInput->value() * V_TO_MV_FACTOR);
    qDebug() << "out triggerMode:" << triggerMode << "triggerVal:" << triggerVal;
    _core->setTrigger(triggerMode, triggerDirection, triggerVal);
}

void MainWindow::_onSetSampRate()
{
    quint8 sampRate = _ui->sampleRateSelector->currentIndex();
    qDebug() << "out sampRate:" << sampRate;
    _core->setSampRate(sampRate);
}

void MainWindow::_onAvailablePortsUpdated(const QList<QString> &availablePorts)
{
    const QString selectedPort = _ui->portSelector->currentText();
    const QSignalBlocker blocker(_ui->portSelector);
    _ui->portSelector->clear();
    _ui->portSelector->addItems(availablePorts);

    const int selectedIndex = _ui->portSelector->findText(selectedPort);
    if (selectedIndex >= 0) {
        _ui->portSelector->setCurrentIndex(selectedIndex);
    }

    _ui->connectButton->setEnabled(availablePorts.length() > 0);
}

void MainWindow::_onSampPeriodUpdated(double sampPeriod)
{
    _samplingPeriod = sampPeriod;
    double uspdiv = sampPeriod * SAMPLES_COUNT / HGRID_CELL_COUNT;
    int i = 0;
    while (i < _uspdivVals.length() - 1 && uspdiv - _uspdivVals[i + 1] >= 0) {
        i++;
    }
    _uspdivIndex = i;
    _updateTimeScale();
    _ui->pauseButton->setEnabled(true);
    _setPaused(false);
    qDebug() << "onSampPeriodUpdated:" << sampPeriod;
}

void MainWindow::_onTriggerUpdated(quint8 triggerMode, qint16 triggerVal)
{
    qDebug() << "in triggerMode:" << triggerMode << "triggerVal:" << triggerVal;
}

void MainWindow::_onSerialErrorOccurred(QSerialPort::SerialPortError error, const QString &message)
{
    qWarning() << "Serial port error" << error << message;
    _ui->statusBar->showMessage("Serial port error: " + message);
}

void MainWindow::_onConnectionLost(const QString &message)
{
    _ui->connectButton->setText("Connect");
    _ui->connectButton->setEnabled(!_core->availablePorts().isEmpty());
    _ui->statusBar->showMessage("Serial device disconnected: " + message);
}

void MainWindow::_updateHGrid()
{
    QSharedPointer<QCPAxisTickerFixed> xTicker(new QCPAxisTickerFixed);
    xTicker->setTickStep(_uspdiv);

    _ui->customPlot->xAxis->setTicker(xTicker);
}

void MainWindow::_updateVGrid()
{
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
