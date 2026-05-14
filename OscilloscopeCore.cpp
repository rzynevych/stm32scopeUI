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
    _plotData.duration = static_cast<double>(duration);
    _plotData.timePoints.clear();
    _plotData.samples.clear();
    double time = 0;
    double step = _plotData.duration / samples.size();
    double vmin = 0;
    double vmax = 0;
    double avg = 0;
    int periodCounter = 0;
    bool belowAvg = false;
    for (int i = 0; i < samples.size(); ++i) {
        double val = 3.3 * static_cast<quint8>(samples[i]) / 256.0 - 3.3/2;
        if (val < vmin) vmin = val;
        if (val > vmax) vmax = val;
        avg = (vmax + vmin) / 2;
        if (val < avg) belowAvg = true;
        if (belowAvg && val > avg) {
            periodCounter++;
            belowAvg = false;
        }
        _plotData.samples.append(val);
        _plotData.timePoints.append(time);
        time += step;
    }
    _plotData.vpp = vmax - vmin;
    _plotData.freq = 1e6 * periodCounter / duration;
    emit updatePlot(_plotData);
}
