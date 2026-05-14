#ifndef OSCILLOSCOPECORE_H
#define OSCILLOSCOPECORE_H

#include "SamplingDevice.h"

#include <QMetaType>

struct PlotData
{
    QList<double> timePoints;
    QList<double> samples;
    double duration;
    double vpp;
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

signals:
    void updatePlot(const PlotData &plotData);

private slots:
    void onSamplesReceived(const QByteArray &samples, quint32 duration);

private:
    SamplingDevice *_samplingDevice;
    QList<QString> _availablePorts;
    PlotData _plotData;
};

#endif // OSCILLOSCOPECORE_H
