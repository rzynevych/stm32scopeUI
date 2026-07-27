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
    int offset = HEADER_SIZE;
    _outMsgBuff[offset] = CMD_TYPE_DISCONNECT;
    offset += CMD_TYPE_SIZE;
    quint64 len = _serialPort->write(reinterpret_cast<char *>(_outMsgBuff), offset);
    bool written = _serialPort->waitForBytesWritten();
    if (!written || len != offset) {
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

bool SamplingDevice::setTrigger(quint8 triggerMode, quint8 triggerDirection, qint16 triggerVal)
{
    _deviceSettings.triggerMode = triggerMode | triggerDirection << 7;
    _deviceSettings.triggerVal = triggerVal;
    int offset = HEADER_SIZE;
    _outMsgBuff[offset] = CMD_TYPE_TRIGGER;
    offset += CMD_TYPE_SIZE;
    _outMsgBuff[offset] = _deviceSettings.triggerMode;
    offset += TRIGGER_MODE_SIZE;
    memcpy(_outMsgBuff + offset, &_deviceSettings.triggerVal, TRIGGER_VAL_SIZE);
    offset += TRIGGER_VAL_SIZE;
    quint64 len = _serialPort->write(reinterpret_cast<char *>(_outMsgBuff), offset);
    return len == offset;
}

bool SamplingDevice::setSampRate(quint8 sampRate)
{
    int offset = HEADER_SIZE;
    _outMsgBuff[offset] = CMD_TYPE_SAMP_RATE;
    offset += CMD_TYPE_SIZE;
    _outMsgBuff[offset] = sampRate;
    offset += SAMP_RATE_SIZE;
    quint64 len = _serialPort->write(reinterpret_cast<char *>(_outMsgBuff), offset);
    return len == offset;
}

ParsingProtocol::ParsingResult SamplingDevice::_parsingIteration()
{
    qsizetype index;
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
    case PARSING_METADATA:
        if (_msgBuff.length() < HEADER_SIZE + MSG_TYPE_SIZE + METADATA_SIZE) {
            return PARSING_DATA_END;
        }
        offset = HEADER_SIZE + MSG_TYPE_SIZE;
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
    case PARSING_DATA:
        offset = HEADER_SIZE + MSG_TYPE_SIZE + METADATA_SIZE;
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
    case PARSING_TR_SETTING:
        if (_msgBuff.length() < TR_SETTING_MSG_LENGTH) {
            return PARSING_DATA_END;
        }
        offset = HEADER_SIZE + MSG_TYPE_SIZE;
        _deviceSettings.triggerMode = _msgBuff[offset];
        offset += TRIGGER_MODE_SIZE;
        memcpy(&_deviceSettings.triggerVal, _msgBuff.data() + offset, TRIGGER_VAL_SIZE);
        offset += TRIGGER_VAL_SIZE;
        _msgBuff.remove(0, offset);
        emit triggerUpdated(_deviceSettings.triggerMode, _deviceSettings.triggerVal);
        _parserState = PARSING_HEADER;
        return PARSING_SUCCESS;
    case PARSING_SR_SETTING:
        if (_msgBuff.length() < SR_SETTING_MSG_LENGTH) {
            return PARSING_DATA_END;
        }
        offset = HEADER_SIZE + MSG_TYPE_SIZE;
        memcpy(&_samplingPeriod, _msgBuff.data() + offset, SAMPLING_PERIOD_SIZE);
        offset += SAMPLING_PERIOD_SIZE;
        _msgBuff.remove(0, offset);
        emit sampPeriodUpdated(static_cast<double>(_samplingPeriod) / SAMPLING_PERIOD_FACTOR);
        _parserState = PARSING_HEADER;
        return PARSING_SUCCESS;
    };
    _parserState = PARSING_HEADER;
    return PARSING_ERROR;
}
