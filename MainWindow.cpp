#include "MainWindow.h"
#include "./ui_mainwindow.h"
#include "qcustomplot.h"

#include <QDebug>
#include <algorithm>

#define HGRID_CELL_COUNT 10
#define VGRID_CELL_COUNT 8

MainWindow::MainWindow(OscilloscopeCore *core, QWidget *parent)
    : QMainWindow(parent), _core(core), _ui(new Ui::MainWindow)
{
    // this->setStyleSheet("background-color: black;");

    _ui->setupUi(this);


    QStringList vpdivStrVals;

    std::transform(_vpdivVals.begin(), _vpdivVals.end(),
                   std::back_inserter(vpdivStrVals),
                   [](double value) { return QString::number(value, 'f', 1); });

    _ui->portSelector->addItems(_core->availablePorts());
    _ui->vpdivSelector->addItems(vpdivStrVals);
    _ui->sampleRateSelector->addItems({"1 MSa/s", "0.1 MSa/s"});

    _ui->customPlot->setBackground(QColor(80, 80, 80));

    _ui->customPlot->xAxis->setRange(0, _duration);
    _ui->customPlot->yAxis->setRange(-_vpdiv * VGRID_CELL_COUNT / 2, _vpdiv * VGRID_CELL_COUNT / 2);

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

    if (_duration != plotData.duration) {
        _duration = plotData.duration;
        _uspdiv = _duration / HGRID_CELL_COUNT / _timeScaleFactor;
        _updateXAxis();
        _updateHGrid();
    }

    _ui->vppValLabel->setText(QString::number(plotData.vpp, 'f', 2) + " V");
    _ui->freqValLabel->setText(QString::number(plotData.freq, 'f', 0) + "Hz");
    _ui->customPlot->graph(0)->setData(plotData.timePoints, plotData.samples);
    _ui->customPlot->replot();
}

void MainWindow::onTimeScaleUp()
{
    _timeScaleFactor *= 2;
    _updateTimeScale();
}

void MainWindow::onTimeScaleDown()
{
    if (_timeScaleFactor == 1) {
        return;
    }
    _timeScaleFactor /= 2;
    _updateTimeScale();
}

void MainWindow::_updateTimeScale()
{
    _uspdiv = _duration / HGRID_CELL_COUNT / _timeScaleFactor;
    _ui->timeScaleLabel->setText(QString::number(_uspdiv) + " us/div");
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

void  MainWindow::onMoveUp()
{
    _vShift -= _vpdiv;
    _updateYAxis();
    _ui->customPlot->replot();
}

void  MainWindow::onMoveDown()
{
    _vShift += _vpdiv;
    _updateYAxis();
    _ui->customPlot->replot();
}

void  MainWindow::onMoveLeft()
{
    _hShift -= _uspdiv;
    _updateXAxis();
    _ui->customPlot->replot();
}

void  MainWindow::onMoveRight()
{
    _hShift += _uspdiv;
    _updateXAxis();
    _ui->customPlot->replot();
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
    double currDuration = _duration/_timeScaleFactor;
    double center = _duration/2 + _hShift;
    double min = center - currDuration/2;
    double max = center + currDuration/2;
    if (min < 0) {
        min = 0;
        max = currDuration;
        _hShift = currDuration/2 - _duration/2;
    }
    if (max > _duration) {
        max = _duration;
        min = _duration - currDuration;
        _hShift = _duration/2 - currDuration/2;
    }
    _ui->customPlot->xAxis->setRange(min, max);
}

void MainWindow::_updateYAxis()
{
    double absRange = _vpdiv * VGRID_CELL_COUNT / 2;
    _ui->customPlot->yAxis->setRange(_vShift - absRange, _vShift + absRange);
}
