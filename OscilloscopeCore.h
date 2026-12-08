#ifndef OSCILLOSCOPECORE_H
#define OSCILLOSCOPECORE_H

#include "SamplingDevice.h"

#include <QMetaType>
#include <QTimer>

struct PlotData
{
    QVector<double> timePoints;
    QVector<double> samples;
    double vpp;
    double avg;
    double freq;
};

Q_DECLARE_METATYPE(PlotData);

class OscilloscopeCore : public QObject
{
    Q_OBJECT
    static constexpr int    HYSTERESIS_FACTOR{20};  // for frequency measurement
    static constexpr double MIN_VPP_FOR_FREQ{0.1};
    static constexpr double MIN_HYSTERESIS{0.01};

public:
    explicit OscilloscopeCore(QObject *parent = nullptr);

    bool startConnection(const QString &portName);
    void stopConnection();
    const QList<QString> &availablePorts() { return _availablePorts; }
    bool setTrigger(quint8 triggerMode, quint8 triggerDirection, qint16 triggerVal);
    bool setSampRate(quint8 sampRate);

    inline bool isConnected() { return _connected; }

signals:
    void availablePortsUpdated(const QList<QString> &availablePorts);
    void plotDataReady(const PlotData &plotData);
    void triggerUpdated(quint8 triggerMode, qint16 triggerVal);
    void sampPeriodUpdated(double sampPeriod);
    void serialErrorOccurred(QSerialPort::SerialPortError error, const QString &message);
    void connectionLost(const QString &message);

private slots:
    void _onSampPeriodUpdated(double sampPeriod);
    void _onSamplesReceived(const QVector<qint16> &samples);
    void _checkAvailablePorts();
    void _onDeviceConnectionLost(const QString &message);

private:
    SamplingDevice *_samplingDevice;
    QList<QString> _availablePorts;
    PlotData _plotData;
    QTimer _availablePortsCheckTimer;
    double _samplingPeriod{0.5};
    bool   _connected{false};
};

#endif // OSCILLOSCOPECORE_H
