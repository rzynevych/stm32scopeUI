#include "OscilloscopeCore.h"

#include <QSerialPortInfo>
#include <QDebug>

#define ADC_MAX_VOLTAGE 3.3

OscilloscopeCore::OscilloscopeCore(QObject *parent)
    : QObject{parent}, _samplingDevice(new SamplingDevice(this))
{
    connect(_samplingDevice, &SamplingDevice::samplesReceived, this, &OscilloscopeCore::onSamplesReceived);
    connect(_samplingDevice, &SamplingDevice::settingsUpdated, this, &OscilloscopeCore::settingsUpdated);

    QList<QSerialPortInfo> ports = QSerialPortInfo::availablePorts();
    for (auto &p : ports) {
        _availablePorts.append(p.portName());
    }
}

bool OscilloscopeCore::startConnection(const QString &portName)
{
    return _samplingDevice->startConnection(portName);
}

bool OscilloscopeCore::setTrigger(quint8 triggerMode, qint16 triggerVal)
{
    return _samplingDevice->setTrigger(triggerMode, triggerVal);
}

void OscilloscopeCore::onSamplesReceived(const QByteArray &samples, double samplingPeriod)
{
    _plotData.samplingPeriod = samplingPeriod;
    _plotData.timePoints.clear();
    _plotData.samples.clear();
    double time = -samplingPeriod * samples.length()/2;
    double vmin = 1000;
    double vmax = -1000;
    double avg = 0;
    int periodCounter = 0;
    bool belowAvg = false;
    for (int i = 0; i < samples.size(); ++i) {
        double val = ADC_MAX_VOLTAGE * static_cast<quint8>(samples[i])/255.0 - ADC_MAX_VOLTAGE/2.0;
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
        time += samplingPeriod;
    }
    _plotData.vpp = vmax - vmin;
    _plotData.freq = 1e6 * periodCounter / (samples.length() * samplingPeriod);
    emit updatePlot(_plotData);
}
