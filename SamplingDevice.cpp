#include "SamplingDevice.h"

#include <QDebug>

#define HEADER_SIZE 2
#define DURATION_SIZE 4
#define DATA_LENGTH_SIZE 2
#define METADATA_SIZE (DURATION_SIZE + DATA_LENGTH_SIZE)
#define MAX_DATA_LENGTH 10000

static quint8 _header[HEADER_SIZE]{0xAA, 0xBB};

SamplingDevice::SamplingDevice(QObject *parent)
    : QObject{parent}
{
    _serialPort = new QSerialPort(this);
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

SamplingDevice::ParsingResult SamplingDevice::_parsingIteration()
{
    qsizetype index;
    switch (_parserState) {
    case PARSING_HEADER:
        index = _msgBuff.indexOf(QByteArrayView(_header, HEADER_SIZE));
        if (index < 0) {
            _msgBuff.clear();
            return PARSING_DATA_END;
        }
        _msgBuff.remove(0, index);
        _parserState = PARSING_METADATA;
        return PARSING_CONTINUE;
    case PARSING_METADATA:
        if (_msgBuff.length() < HEADER_SIZE + METADATA_SIZE) {
            return PARSING_DATA_END;
        }
        memcpy(&_duration, _msgBuff.data() + HEADER_SIZE, DURATION_SIZE);
        memcpy(&_dataLength, _msgBuff.data() + HEADER_SIZE + DURATION_SIZE, DATA_LENGTH_SIZE);
        if (_dataLength > MAX_DATA_LENGTH) {
            _msgBuff.clear();
            return PARSING_ERROR;
        }
        _parserState = PARSING_DATA;
        return PARSING_CONTINUE;
    case PARSING_DATA:
        if (_msgBuff.length() < HEADER_SIZE + METADATA_SIZE + _dataLength) {
            return PARSING_DATA_END;
        }
        emit samplesReceived(_msgBuff.mid(HEADER_SIZE + METADATA_SIZE, _dataLength), _duration);
        _msgBuff.remove(0, HEADER_SIZE + METADATA_SIZE + _dataLength);
        return PARSING_SUCCESS;
    };
    return PARSING_ERROR;
}
