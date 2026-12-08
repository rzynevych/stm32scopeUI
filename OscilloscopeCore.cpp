#include "OscilloscopeCore.h"

#include <QSerialPortInfo>
#include <QDebug>

#include <algorithm>

using namespace DeviceProtocol;

OscilloscopeCore::OscilloscopeCore(QObject *parent)
    : QObject{parent}, _samplingDevice(new SamplingDevice(this))
{
    connect(_samplingDevice, &SamplingDevice::samplesReceived, this, &OscilloscopeCore::_onSamplesReceived);
    connect(_samplingDevice, &SamplingDevice::sampPeriodUpdated, this, &OscilloscopeCore::_onSampPeriodUpdated);
    connect(_samplingDevice, &SamplingDevice::triggerUpdated, this, &OscilloscopeCore::triggerUpdated);
    connect(_samplingDevice, &SamplingDevice::serialErrorOccurred, this, &OscilloscopeCore::serialErrorOccurred);
    connect(_samplingDevice, &SamplingDevice::connectionLost, this, &OscilloscopeCore::_onDeviceConnectionLost);
    connect(&_availablePortsCheckTimer, &QTimer::timeout, this, &OscilloscopeCore::_checkAvailablePorts);

    _availablePortsCheckTimer.setInterval(1000);
    _availablePortsCheckTimer.start();

    _plotData.timePoints.resize(SAMPLES_COUNT);
    _plotData.samples.resize(SAMPLES_COUNT);
}

void OscilloscopeCore::_checkAvailablePorts()
{
    QList<QSerialPortInfo> ports = QSerialPortInfo::availablePorts();

    QList<QString> availablePorts;
    for (auto &p : ports) {
        availablePorts.append(p.portName());
    }

    if (availablePorts == _availablePorts) {
        return;
    }

    _availablePorts = availablePorts;
    emit availablePortsUpdated(_availablePorts);
}

bool OscilloscopeCore::startConnection(const QString &portName)
{
    _connected = _samplingDevice->startConnection(portName);
    return _connected;
}

void OscilloscopeCore::stopConnection()
{
    _connected = false;
    _samplingDevice->stopConnection();
}

void OscilloscopeCore::_onDeviceConnectionLost(const QString &message)
{
    if (!_connected) {
        return;
    }
    _connected = false;
    emit connectionLost(message);
}

bool OscilloscopeCore::setTrigger(quint8 triggerMode, quint8 triggerDirection, qint16 triggerVal)
{
    return _samplingDevice->setTrigger(triggerMode, triggerDirection, triggerVal);
}

bool OscilloscopeCore::setSampRate(quint8 sampRate)
{
    return _samplingDevice->setSampRate(sampRate);
}

void OscilloscopeCore::_onSampPeriodUpdated(double sampPeriod)
{
    _samplingPeriod = sampPeriod;
    emit sampPeriodUpdated(_samplingPeriod);
}

static inline double rawSampleToVoltage(qint16 val)
{
    return 2 * MAX_SAMPLE_VOLTAGE * static_cast<double>(val)/MAX_SAMPLE_INT_VAL - MAX_SAMPLE_VOLTAGE;
}

void OscilloscopeCore::_onSamplesReceived(const QList<qint16> &samples)
{

    double time = -_samplingPeriod * samples.length()/2;
    double vmin = rawSampleToVoltage(*std::min_element(samples.begin(), samples.end()));
    double vmax = rawSampleToVoltage(*std::max_element(samples.begin(), samples.end()));
    double vsum = 0;
    double midrange = (vmax + vmin) / 2;
    double hyst = std::max((vmax - vmin) / HYSTERESIS_FACTOR, MIN_HYSTERESIS);
    double tresholdLow = midrange - hyst;
    double tresholdHigh = midrange + hyst;

    int prevPeriodPos = 0;
    int periodPos = 0;
    int periodSum = 0;
    int periodCounter = 0;
    bool belowLow = false;
    for (int i = 0; i < samples.size(); ++i) {
        double val = rawSampleToVoltage(samples[i]);
        vsum += val;
        if (val < tresholdLow) {
            belowLow = true;
        }
        // find points of average crossing
        if (belowLow && val > tresholdHigh) {
            prevPeriodPos = periodPos;
            periodPos = i;
            belowLow = false;
            if (periodCounter != 0) {
                periodSum += periodPos - prevPeriodPos;
            }
            periodCounter++;
        }
        _plotData.samples[i] = val;
        _plotData.timePoints[i] = time;
        time += _samplingPeriod;
    }
    bool freqIsValid = (vmax - vmin) >= MIN_VPP_FOR_FREQ && periodCounter >= 2;
    _plotData.vpp = vmax - vmin;
    _plotData.avg = vsum/samples.size();
    _plotData.freq = (freqIsValid) ?
                        SAMPLING_PERIOD_TO_SECONDS_COEFF / (_samplingPeriod * periodSum / (periodCounter - 1)) : 0;
    emit plotDataReady(_plotData);
}
