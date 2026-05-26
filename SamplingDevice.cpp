#include "SamplingDevice.h"

#include <QDebug>
#include <cstring>

#define HEADER_SIZE 2
#define MSG_TYPE_SIZE 1
#define SAMPLING_PERIOD_SIZE 2
#define DATA_LENGTH_SIZE 2
#define METADATA_SIZE (SAMPLING_PERIOD_SIZE + DATA_LENGTH_SIZE)
#define MAX_DATA_LENGTH 10000

#define TRIGGER_MODE_SIZE 1
#define TRIGGER_VAL_SIZE 2
#define SETTING_MSG_LENGTH (HEADER_SIZE + MSG_TYPE_SIZE + TRIGGER_MODE_SIZE + TRIGGER_VAL_SIZE)

#define SAMPLING_PERIOD_FACTOR 1000.0

static quint8 _header[HEADER_SIZE]{0xAA, 0xBB};

SamplingDevice::SamplingDevice(QObject *parent)
    : QObject{parent}
{
    _serialPort = new QSerialPort(this);
    memcpy(_outMsgBuff, _header, HEADER_SIZE);
    connect(_serialPort, &QSerialPort::readyRead, this, &SamplingDevice::onDataReceived);
}

bool SamplingDevice::startConnection(const QString &portName)
{
    _serialPort->setPortName(portName);
    return _serialPort->open(QIODevice::ReadWrite);
}

void SamplingDevice::onDataReceived()
{
    // qDebug() << "onDataReceived";
    _msgBuff.append(_serialPort->readAll());
    ParsingResult res;
    do {
        res = _parsingIteration();
    } while (res != PARSING_DATA_END);
}

bool SamplingDevice::setTrigger(quint8 triggerMode, qint16 triggerVal)
{
    _deviceSettings.triggerMode = triggerMode;
    _deviceSettings.triggerVal = triggerVal;
    return _updateSettings(_deviceSettings);
}

bool SamplingDevice::_updateSettings(const DeviceSettings &settings)
{
    int offset = HEADER_SIZE;
    _outMsgBuff[offset] = settings.triggerMode;
    offset += TRIGGER_MODE_SIZE;
    memcpy(_outMsgBuff + offset, &settings.triggerVal, TRIGGER_VAL_SIZE);
    offset += TRIGGER_VAL_SIZE;
    quint64 len = _serialPort->write(reinterpret_cast<char *>(_outMsgBuff), offset);
    return len == offset;
}

SamplingDevice::ParsingResult SamplingDevice::_parsingIteration()
{
    qsizetype index;
    quint8 msgType;
    size_t offset;
    switch (_parserState) {
    case PARSING_HEADER:
        index = _msgBuff.indexOf(QByteArrayView(_header, HEADER_SIZE));
        if (index < 0) {
            _msgBuff.clear();
            return PARSING_DATA_END;
        }
        _msgBuff.remove(0, index);
        _parserState = PARSING_MSG_TYPE;
        return PARSING_CONTINUE;
    case PARSING_MSG_TYPE:
        if (_msgBuff.length() < HEADER_SIZE + MSG_TYPE_SIZE)
            return PARSING_DATA_END;
        msgType = _msgBuff[HEADER_SIZE];
        if (msgType == MSG_TYPE_DATA) {
            _parserState = PARSING_METADATA;
            return PARSING_CONTINUE;
        } else if (msgType == MSG_TYPE_SETTING) {
            _parserState = PARSING_SETTING;
            return PARSING_CONTINUE;
        } else {
            _msgBuff.remove(0, HEADER_SIZE);
            _parserState = PARSING_HEADER;
            return PARSING_ERROR;
        }
    case PARSING_METADATA:
        if (_msgBuff.length() < HEADER_SIZE + MSG_TYPE_SIZE + METADATA_SIZE) {
            return PARSING_DATA_END;
        }
        offset = HEADER_SIZE + MSG_TYPE_SIZE;
        memcpy(&_samplingPeriod, _msgBuff.data() + offset, SAMPLING_PERIOD_SIZE);
        offset += SAMPLING_PERIOD_SIZE;
        memcpy(&_dataLength, _msgBuff.data() + offset, DATA_LENGTH_SIZE);
        if (_dataLength > MAX_DATA_LENGTH || _dataLength > _msgBuff.length() - HEADER_SIZE - METADATA_SIZE) {
            _msgBuff.remove(0, HEADER_SIZE);
            _parserState = PARSING_HEADER;
            return PARSING_ERROR;
        }
        _parserState = PARSING_DATA;
        return PARSING_CONTINUE;
    case PARSING_DATA:
        offset = HEADER_SIZE + MSG_TYPE_SIZE + METADATA_SIZE;
        if (_msgBuff.length() < offset + _dataLength) {
            return PARSING_DATA_END;
        }
        emit samplesReceived(_msgBuff.mid(offset, _dataLength), static_cast<double>(_samplingPeriod)/SAMPLING_PERIOD_FACTOR);
        _msgBuff.remove(0, offset + _dataLength);
        _parserState = PARSING_HEADER;
        return PARSING_SUCCESS;
    case PARSING_SETTING:
        if (_msgBuff.length() < SETTING_MSG_LENGTH) {
            return PARSING_DATA_END;
        }
        offset = HEADER_SIZE + MSG_TYPE_SIZE;
        _deviceSettings.triggerMode = _msgBuff[offset];
        offset += TRIGGER_MODE_SIZE;
        memcpy(&_deviceSettings.triggerVal, _msgBuff.data() + offset, TRIGGER_VAL_SIZE);
        offset += TRIGGER_VAL_SIZE;
        _msgBuff.remove(0, offset);
        emit settingsUpdated(_deviceSettings);
        _parserState = PARSING_HEADER;
        return PARSING_SUCCESS;
    };
    _parserState = PARSING_HEADER;
    return PARSING_ERROR;
}
