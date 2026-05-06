#include "OscilloscopeCore.h"

#include <QSerialPortInfo>
#include <QDebug>

OscilloscopeCore::OscilloscopeCore(QObject *parent)
    : QObject{parent}, _samplingDevice(new SamplingDevice(this))
{
    connect(_samplingDevice, &SamplingDevice::samplesReceived, this, &OscilloscopeCore::onSamplesReceived);

    QList<QSerialPortInfo> ports = QSerialPortInfo::availablePorts();
    for (auto &p : ports) {
        _availablePorts.append(p.portName());
    }
}

bool OscilloscopeCore::startConnection(const QString &portName)
{
    return _samplingDevice->startConnection(portName);
}

void OscilloscopeCore::onSamplesReceived(const QByteArray &samples, quint32 duration)
{
    _duration = static_cast<double>(duration);
    _timePoints.clear();
    _samples.clear();
    double time = 0;
    double step = _duration / samples.size();
    for (int i = 0; i < samples.size(); ++i) {
        _samples.append(3.3 * static_cast<quint8>(samples[i]) / 256.0 - 3.3/2);
        _timePoints.append(time);
        time += step;
    }
    emit updatePlot(_timePoints, _samples, _duration);
}
