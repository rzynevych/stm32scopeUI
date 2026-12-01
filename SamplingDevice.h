#ifndef SAMPLINGDEVICE_H
#define SAMPLINGDEVICE_H

#include <QObject>
#include <QMetaType>
#include <QSerialPort>

#include "SamplingDeviceProtocol.h"

struct DeviceSettings
{
    quint8 samplingRate;
    quint8 triggerMode;
    qint16 triggerVal;
};

Q_DECLARE_METATYPE(DeviceSettings);

class SamplingDevice : public QObject
{
    Q_OBJECT

public:

    explicit SamplingDevice(QObject *parent = nullptr);
    ~SamplingDevice();
    bool startConnection(const QString &portName);
    void stopConnection();
    bool setTrigger(quint8 triggerMode, quint8 triggerDirection, qint16 triggerVal);
    bool setSampRate(quint8 sampRate);
    qint64 sendMsg(quint64 len);

signals:
    void samplesReceived(const QVector<qint16> &samples);
    void sampPeriodUpdated(double sampPeriod);
    void triggerUpdated(quint8 triggerMode, qint16 triggerVal);
    void serialErrorOccurred(QSerialPort::SerialPortError error, const QString &message);
    void connectionLost(const QString &message);

private slots:
    void onDataReceived();

private:
    ParsingProtocol::ParsingResult _parsingIteration();
    ParsingProtocol::ParsingResult _parseHeader();
    ParsingProtocol::ParsingResult _parseMsgType();
    ParsingProtocol::ParsingResult _parseMetadata();
    ParsingProtocol::ParsingResult _parseData();
    ParsingProtocol::ParsingResult _parseTriggerSetting();
    ParsingProtocol::ParsingResult _parseSampRateSetting();

    QSerialPort *_serialPort;
    QByteArray _msgBuff;
    QVector<qint16> _samples;
    ParsingProtocol::ParserState _parserState{};
    quint8  _msgType;
    quint8  _seq;
    quint32 _samplingPeriod;
    quint16 _dataLength;
    DeviceSettings _deviceSettings{DeviceProtocol::SR_2MSPS, DeviceProtocol::TRIGGER_MODE_AUTO, 0};
    quint8 _outMsgBuff[16];
};

#endif // SAMPLINGDEVICE_H
