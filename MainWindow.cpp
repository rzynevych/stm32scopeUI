#include "MainWindow.h"
#include "./ui_mainwindow.h"
#include "qcustomplot.h"

#include <QDebug>

MainWindow::MainWindow(OscilloscopeCore *core, QWidget *parent)
    : QMainWindow(parent), _core(core), _ui(new Ui::MainWindow)
{
    _ui->setupUi(this);

    _ui->portSelector->addItems(_core->availablePorts());

    _ui->customPlot->setBackground(QColor(100, 100, 100));
    _ui->customPlot->yAxis->setRange(-2, 2);

    _ui->customPlot->addGraph();

    connect(_ui->connectButton, &QPushButton::clicked, this, &MainWindow::onConnectButtonClicked);
    connect(_ui->pauseButton, &QPushButton::clicked, this, &MainWindow::onPauseButtonClicked);
    connect(_core, &OscilloscopeCore::updatePlot, this, &MainWindow::onPlotUpdate);

    // _ui->customPlot->xAxis->setVisible(false);
    // _ui->customPlot->yAxis->setVisible(false);
    // _ui->customPlot->xAxis2->setVisible(false);
    // _ui->customPlot->yAxis2->setVisible(false);

    // _ui->customPlot->axisRect()->setAutoMargins(QCP::msNone);
    // _ui->customPlot->axisRect()->setMargins(QMargins(0, 0, 0, 0));

    // Grid generators
    // QSharedPointer<QCPAxisTickerFixed> xTicker(new QCPAxisTickerFixed);
    // QSharedPointer<QCPAxisTickerFixed> yTicker(new QCPAxisTickerFixed);
    // xTicker->setTickStep(10.0);
    // yTicker->setTickStep(0.2);

    // _ui->customPlot->xAxis->setTicker(xTicker);
    // _ui->customPlot->yAxis->setTicker(yTicker);

}

MainWindow::~MainWindow()
{
    delete _ui;
}

void MainWindow::onConnectButtonClicked()
{
    qDebug() << "startConnection:" << _core->startConnection("COM6");
}

void MainWindow::onPauseButtonClicked()
{
    _paused = !_paused;
}

void MainWindow::onPlotUpdate(const QList<double> &timePoints, const QList<double> &samples, double time)
{
    if (_paused) {
        return;
    }

    _ui->customPlot->xAxis->setRange(0, time);

    _ui->customPlot->graph(0)->setData(timePoints, samples);
    _ui->customPlot->replot();
}
