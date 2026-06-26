#ifndef SAMPLINGDEVICE_H
#define SAMPLINGDEVICE_H

#include <QObject>
#include <QMetaType>
#include <QSerialPort>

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
    enum ParserState {
        PARSING_HEADER,
        PARSING_MSG_TYPE,
        PARSING_METADATA,
        PARSING_DATA,
        PARSING_TR_SETTING,
        PARSING_SR_SETTING
    };

    enum ParsingResult {
        PARSING_SUCCESS,
        PARSING_CONTINUE,
        PARSING_DATA_END,
        PARSING_ERROR
    };

    enum MsgType {
        MSG_TYPE_DATA,
        MSG_TYPE_TR_SETTING,
        MSG_TYPE_SR_SETTING
    };

    enum CmdType {
        CMD_TYPE_TRIGGER,
        CMD_TYPE_SAMP_RATE
    };

public:
    enum TriggerMode {
        TRIGGER_MODE_AUTO,
        TRIGGER_MODE_NORMAL,
        TRIGGER_MODE_SINGLE
    };

    enum TriggerDirection {
        TRIGGER_DIRECTION_RISING,
        TRIGGER_DIRECTION_FALLING
    };

    enum SampRateVal {
        SR_2MSPS,
        SR_1MSPS,
        SR_100KSPS,
        SR_10KSPS
    };

    explicit SamplingDevice(QObject *parent = nullptr);
    bool startConnection(const QString &portName);
    bool setTrigger(quint8 triggerMode, qint16 triggerVal);
    bool setSampRate(quint8 sampRate);

signals:
    void samplesReceived(const QList<qint16> &samples);
    void sampPeriodUpdated(double sampPeriod);
    void triggerUpdated(quint8 triggerMode, qint16 triggerVal);

private slots:
    void onDataReceived();

private:
    ParsingResult _parsingIteration();

    QSerialPort *_serialPort;
    QByteArray _msgBuff;
    ParserState _parserState{};
    quint8  _msgType{0xFF};
    quint32 _samplingPeriod;
    quint16 _dataLength;
    DeviceSettings _deviceSettings{SR_2MSPS, TRIGGER_MODE_AUTO, 0};
    quint8 _outMsgBuff[16];
};

#endif // SAMPLINGDEVICE_H
