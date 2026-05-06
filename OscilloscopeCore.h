#ifndef OSCILLOSCOPECORE_H
#define OSCILLOSCOPECORE_H

#include <QObject>

#include "SamplingDevice.h"

class OscilloscopeCore : public QObject
{
    Q_OBJECT
public:
    explicit OscilloscopeCore(QObject *parent = nullptr);

    bool startConnection(const QString &portName);
    const QList<QString> &availablePorts() { return _availablePorts; }

signals:
    void updatePlot(const QList<double> &timePoints, const QList<double> &samples, double time);

private slots:
    void onSamplesReceived(const QByteArray &samples, quint32 duration);

private:
    SamplingDevice *_samplingDevice;
    QList<QString> _availablePorts;
    QList<double> _samples;
    QList<double> _timePoints;
    double _duration;
};

#endif // OSCILLOSCOPECORE_H
