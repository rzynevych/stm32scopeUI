#ifndef SAMPLINGDEVICE_H
#define SAMPLINGDEVICE_H

#include <QObject>
#include <QMetaType>
#include <QSerialPort>

struct DeviceSettings
{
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
        PARSING_SETTING
    };

    enum ParsingResult {
        PARSING_SUCCESS,
        PARSING_CONTINUE,
        PARSING_DATA_END,
        PARSING_ERROR
    };

    enum MsgType {
        MSG_TYPE_DATA,
        MSG_TYPE_SETTING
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

    explicit SamplingDevice(QObject *parent = nullptr);
    bool startConnection(const QString &portName);
    bool setTrigger(quint8 triggerMode, qint16 triggerVal);

signals:
    void samplesReceived(const QByteArray &samples, double samplingPeriod);
    void settingsUpdated(const DeviceSettings &deviceSettings);

private slots:
    void onDataReceived();

private:
    ParsingResult _parsingIteration();
    bool _updateSettings(const DeviceSettings &settings);

    QSerialPort *_serialPort;
    QByteArray _msgBuff;
    ParserState _parserState{};
    quint8  _msgType{0xFF};
    quint16 _samplingPeriod;
    quint16 _dataLength;
    DeviceSettings _deviceSettings{TRIGGER_MODE_AUTO, 0};
    quint8 _outMsgBuff[16];
};

#endif // SAMPLINGDEVICE_H
