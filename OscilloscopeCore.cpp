#include "OscilloscopeCore.h"

#include <QSerialPortInfo>
#include <QDebug>

#include <algorithm>

#define MAX_SAMPLE_VOLTAGE 4.0
#define MAX_SAMPLE_INT_VAL 4095
#define SAMPLING_PERIOD_TO_SECONDS_COEFF 1e6

OscilloscopeCore::OscilloscopeCore(QObject *parent)
    : QObject{parent}, _samplingDevice(new SamplingDevice(this))
{
    connect(_samplingDevice, &SamplingDevice::samplesReceived, this, &OscilloscopeCore::onSamplesReceived);
    connect(_samplingDevice, &SamplingDevice::sampPeriodUpdated, this, &OscilloscopeCore::onSampPeriodUpdated);
    connect(_samplingDevice, &SamplingDevice::triggerUpdated, this, &OscilloscopeCore::triggerUpdated);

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

bool OscilloscopeCore::setSampRate(quint8 sampRate)
{
    return _samplingDevice->setSampRate(sampRate);
}

void OscilloscopeCore::onSampPeriodUpdated(double sampPeriod)
{
    _samplingPeriod = sampPeriod;
    emit sampPeriodUpdated(_samplingPeriod);
}

static inline double rawSampleToVoltage(qint16 val)
{
    return 2 * MAX_SAMPLE_VOLTAGE * static_cast<double>(val)/MAX_SAMPLE_INT_VAL - MAX_SAMPLE_VOLTAGE;
}

void OscilloscopeCore::onSamplesReceived(const QList<qint16> &samples)
{
    _plotData.timePoints.clear();
    _plotData.samples.clear();
    double time = -_samplingPeriod * samples.length()/2;
    double vmin = rawSampleToVoltage(*std::min_element(samples.begin(), samples.end()));
    double vmax = rawSampleToVoltage(*std::max_element(samples.begin(), samples.end()));
    double vsum = 0;
    double midrange = (vmax + vmin) / 2;

    int prevPeriodPos = 0;
    int periodPos = 0;
    int periodSum = 0;
    int periodCounter = 0;
    bool belowMid = false;
    for (int i = 0; i < samples.size(); ++i) {
        double val = rawSampleToVoltage(samples[i]);
        vsum += val;
        // qDebug() << samples[i];
        if (val < vmin) vmin = val;
        if (val > vmax) vmax = val;
        if (val < midrange) {
            belowMid = true;
        }
        // find points of average crossing
        if (belowMid && val > midrange) {
            prevPeriodPos = periodPos;
            periodPos = i;
            belowMid = false;
            if (periodCounter != 0) {
                periodSum += periodPos - prevPeriodPos;
            }
            periodCounter++;
        }
        _plotData.samples.append(val);
        _plotData.timePoints.append(time);
        time += _samplingPeriod;
    }
    _plotData.vpp = vmax - vmin;
    _plotData.avg = vsum/samples.size();
    _plotData.freq = periodSum ? SAMPLING_PERIOD_TO_SECONDS_COEFF / (_samplingPeriod * periodSum / (periodCounter - 1)) : 0;
    emit updatePlot(_plotData);
}
