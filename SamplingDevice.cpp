#include "SamplingDevice.h"

#include <QDebug>
#include <cstring>

using namespace DeviceProtocol;
using namespace ParsingProtocol;

static quint8 _header[HEADER_SIZE]{HEADER_BYTE1, HEADER_BYTE2};

SamplingDevice::SamplingDevice(QObject *parent)
    : QObject{parent}
{
    _serialPort = new QSerialPort(this);
    memcpy(_outMsgBuff, _header, HEADER_SIZE);
    connect(_serialPort, &QSerialPort::readyRead, this, &SamplingDevice::onDataReceived);
    connect(_serialPort, &QSerialPort::errorOccurred, this,
            [this](QSerialPort::SerialPortError error) {
                if (error == QSerialPort::NoError) {
                    return;
                }

                const QString message = _serialPort->errorString();
                emit serialErrorOccurred(error, message);

                // Qt reports an unexpectedly removed/open-resource failure as ResourceError.
                if (error == QSerialPort::ResourceError) {
                    if (_serialPort->isOpen()) {
                        _serialPort->close();
                    }
                    _msgBuff.clear();
                    _parserState = PARSING_HEADER;
                    emit connectionLost(message);
                }
            });

    _samples.resize(SAMPLES_COUNT);
}

SamplingDevice::~SamplingDevice()
{
    if (_serialPort->isOpen()) {
        stopConnection();
    }
}

bool SamplingDevice::startConnection(const QString &portName)
{
    _serialPort->setPortName(portName);
    return _serialPort->open(QIODevice::ReadWrite);
}

void SamplingDevice::stopConnection()
{
    if (!_serialPort->isOpen()) {
        return;
    }

    int offset = HEADER_SIZE;
    _outMsgBuff[offset] = CMD_TYPE_SIZE;
    offset += CMD_LEN_SIZE;
    _outMsgBuff[offset] = CMD_TYPE_DISCONNECT;
    offset += CMD_TYPE_SIZE;
    quint64 len = sendMsg(offset);
    bool written = _serialPort->waitForBytesWritten(DISCONNECT_CMD_TIMEOUT_MS);
    if (!written || len != offset + CRC8_SIZE) {
        qCritical() << "Failed to send disconnect message";
    }
    _serialPort->close();
}

void SamplingDevice::onDataReceived()
{
    // qDebug() << "onDataReceived";
    _msgBuff.append(_serialPort->readAll());
    ParsingResult res;
    do {
        res = _parsingIteration();
        // qDebug() << _parserState << res;
    } while (res != PARSING_DATA_END);
}

static uint8_t crc8(const uint8_t* data, size_t length)
{
    uint8_t crc = 0x00;
    for (size_t i = 0; i < length; ++i) {
        crc ^= data[i];
        for (int bit = 0; bit < 8; ++bit) {
            if (crc & 0x80)
                crc = (crc << 1) ^ 0x07;
            else
                crc <<= 1;
        }
    }
    return crc;
}

qint64 SamplingDevice::sendMsg(quint64 len)
{
    int offset = HEADER_SIZE + CMD_LEN_SIZE;
    _outMsgBuff[len] = crc8(_outMsgBuff + offset, len - offset);
    return _serialPort->write(reinterpret_cast<char *>(_outMsgBuff), len + CRC8_SIZE);
}

bool SamplingDevice::setTrigger(quint8 triggerMode, quint8 triggerDirection, qint16 triggerVal)
{
    _deviceSettings.triggerMode = triggerMode | triggerDirection << 7;
    _deviceSettings.triggerVal = triggerVal;
    int offset = HEADER_SIZE;
    _outMsgBuff[offset] = CMD_TYPE_SIZE + TRIGGER_MODE_SIZE + TRIGGER_VAL_SIZE;
    offset += CMD_LEN_SIZE;
    _outMsgBuff[offset] = CMD_TYPE_TRIGGER;
    offset += CMD_TYPE_SIZE;
    _outMsgBuff[offset] = _deviceSettings.triggerMode;
    offset += TRIGGER_MODE_SIZE;
    memcpy(_outMsgBuff + offset, &_deviceSettings.triggerVal, TRIGGER_VAL_SIZE);
    offset += TRIGGER_VAL_SIZE;
    quint64 len = sendMsg(offset);
    return len == offset;
}

bool SamplingDevice::setSampRate(quint8 sampRate)
{
    int offset = HEADER_SIZE;
    _outMsgBuff[offset] = CMD_TYPE_SIZE + SAMP_RATE_SIZE;
    offset += CMD_LEN_SIZE;
    _outMsgBuff[offset] = CMD_TYPE_SAMP_RATE;
    offset += CMD_TYPE_SIZE;
    _outMsgBuff[offset] = sampRate;
    offset += SAMP_RATE_SIZE;
    quint64 len = sendMsg(offset);
    return len == offset;
}

ParsingProtocol::ParsingResult SamplingDevice::_parsingIteration()
{
    switch (_parserState) {
    case PARSING_HEADER:
        return _parseHeader();
    case PARSING_MSG_TYPE:
        return _parseMsgType();
    case PARSING_METADATA:
        return _parseMetadata();
    case PARSING_DATA:
        return _parseData();
    case PARSING_TR_SETTING:
        return _parseTriggerSetting();
    case PARSING_SR_SETTING:
        return _parseSampRateSetting();
    };
    _parserState = PARSING_HEADER;
    return PARSING_ERROR;
}

ParsingProtocol::ParsingResult SamplingDevice::_parseHeader()
{
    qsizetype index = _msgBuff.indexOf(QByteArrayView(_header, HEADER_SIZE));
    if (index < 0) {
        _msgBuff.clear();
        return PARSING_DATA_END;
    }
    _msgBuff.remove(0, index);
    _parserState = PARSING_MSG_TYPE;
    return PARSING_CONTINUE;
}

ParsingProtocol::ParsingResult SamplingDevice::_parseMsgType()
{
    if (_msgBuff.length() < HEADER_SIZE + MSG_TYPE_SIZE)
        return PARSING_DATA_END;
    _msgType = _msgBuff[HEADER_SIZE];
    if (_msgType == MSG_TYPE_DATA) {
        _parserState = PARSING_METADATA;
        return PARSING_CONTINUE;
    } else if (_msgType == MSG_TYPE_TR_SETTING) {
        _parserState = PARSING_TR_SETTING;
        return PARSING_CONTINUE;
    } else if (_msgType == MSG_TYPE_SR_SETTING) {
        _parserState = PARSING_SR_SETTING;
        return PARSING_CONTINUE;
    } else {
        _msgBuff.remove(0, HEADER_SIZE);
        _parserState = PARSING_HEADER;
        return PARSING_ERROR;
    }
}

ParsingProtocol::ParsingResult SamplingDevice::_parseMetadata()
{
    if (_msgBuff.length() < HEADER_SIZE + MSG_TYPE_SIZE + METADATA_SIZE) {
        return PARSING_DATA_END;
    }
    size_t offset = HEADER_SIZE + MSG_TYPE_SIZE;
    _seq = _msgBuff[offset];
    offset += SEQ_SIZE;
    // qDebug() << _seq;
    memcpy(&_dataLength, _msgBuff.data() + offset, DATA_LENGTH_SIZE);
    // qDebug() << _dataLength;
    offset += DATA_LENGTH_SIZE;
    quint32 time;
    memcpy(&time, _msgBuff.data() + offset, TRIGGER_SEARCH_TIME_SIZE);
    // qDebug() << time;
    if (_dataLength != SAMPLES_COUNT * SAMPLE_SIZE) {
        _msgBuff.remove(0, HEADER_SIZE);
        _parserState = PARSING_HEADER;
        return PARSING_ERROR;
    }
    _parserState = PARSING_DATA;
    return PARSING_CONTINUE;
}

ParsingProtocol::ParsingResult SamplingDevice::_parseData()
{
    size_t offset = HEADER_SIZE + MSG_TYPE_SIZE + METADATA_SIZE;
    if (_msgBuff.length() < offset + _dataLength + FOOTER_SIZE) {
        return PARSING_DATA_END;
    }
    if (quint8(_msgBuff[offset + _dataLength]) != FOOTER_BYTE1 || quint8(_msgBuff[offset + _dataLength + 1]) != FOOTER_BYTE2) {
        _msgBuff.remove(0, HEADER_SIZE);
        _parserState = PARSING_HEADER;
        return PARSING_ERROR;
    }
    memcpy(_samples.data(), _msgBuff.data() + offset, _dataLength);
    emit samplesReceived(_samples);
    _msgBuff.remove(0, offset + _dataLength + FOOTER_SIZE);
    _parserState = PARSING_HEADER;
    return PARSING_SUCCESS;
}

ParsingProtocol::ParsingResult SamplingDevice::_parseTriggerSetting()
{
    if (_msgBuff.length() < TR_SETTING_MSG_LENGTH) {
        return PARSING_DATA_END;
    }
    size_t offset = HEADER_SIZE + MSG_TYPE_SIZE;
    _deviceSettings.triggerMode = _msgBuff[offset];
    offset += TRIGGER_MODE_SIZE;
    memcpy(&_deviceSettings.triggerVal, _msgBuff.data() + offset, TRIGGER_VAL_SIZE);
    offset += TRIGGER_VAL_SIZE;
    _msgBuff.remove(0, offset);
    emit triggerUpdated(_deviceSettings.triggerMode, _deviceSettings.triggerVal);
    _parserState = PARSING_HEADER;
    return PARSING_SUCCESS;
}

ParsingProtocol::ParsingResult SamplingDevice::_parseSampRateSetting()
{
    if (_msgBuff.length() < SR_SETTING_MSG_LENGTH) {
        return PARSING_DATA_END;
    }
    size_t offset = HEADER_SIZE + MSG_TYPE_SIZE;
    memcpy(&_samplingPeriod, _msgBuff.data() + offset, SAMPLING_PERIOD_SIZE);
    offset += SAMPLING_PERIOD_SIZE;
    _msgBuff.remove(0, offset);
    emit sampPeriodUpdated(static_cast<double>(_samplingPeriod) / SAMPLING_PERIOD_FACTOR);
    _parserState = PARSING_HEADER;
    return PARSING_SUCCESS;
}
