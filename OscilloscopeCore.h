#ifndef OSCILLOSCOPECORE_H
#define OSCILLOSCOPECORE_H

#include "SamplingDevice.h"

#include <QMetaType>
#include <QTimer>

struct PlotData
{
    QList<double> timePoints;
    QList<double> samples;
    double vpp;
    double avg;
    double freq;
};

Q_DECLARE_METATYPE(PlotData);

class OscilloscopeCore : public QObject
{
    Q_OBJECT
public:
    explicit OscilloscopeCore(QObject *parent = nullptr);

    bool startConnection(const QString &portName);
    const QList<QString> &availablePorts() { return _availablePorts; }
    bool setTrigger(quint8 triggerMode, quint8 triggerDirection, qint16 triggerVal);
    bool setSampRate(quint8 sampRate);

signals:
    void availablePortsUpdated(const QList<QString> &availablePorts);
    void plotDataReady(const PlotData &plotData);
    void triggerUpdated(quint8 triggerMode, qint16 triggerVal);
    void sampPeriodUpdated(double sampPeriod);

private slots:
    void _onSampPeriodUpdated(double sampPeriod);
    void _onSamplesReceived(const QList<qint16> &samples);
    void _checkAvailablePorts();

private:
    SamplingDevice *_samplingDevice;
    QList<QString> _availablePorts;
    PlotData _plotData;
    QTimer _availablePortsCheckTimer;
    double _samplingPeriod{0.5};
};

#endif // OSCILLOSCOPECORE_H
