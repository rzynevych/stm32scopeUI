#ifndef SAMPLINGDEVICE_H
#define SAMPLINGDEVICE_H

#include <QObject>
#include <QSerialPort>

class SamplingDevice : public QObject
{
    Q_OBJECT
    enum ParserState {
        PARSING_HEADER,
        PARSING_METADATA,
        PARSING_DATA
    };

    enum ParsingResult {
        PARSING_SUCCESS,
        PARSING_CONTINUE,
        PARSING_DATA_END,
        PARSING_ERROR
    };

public:
    explicit SamplingDevice(QObject *parent = nullptr);
    bool startConnection(const QString &portName);

signals:
    void samplesReceived(const QByteArray &samples, quint32 duration);

private slots:
    void onDataReceived();

private:
    ParsingResult _parsingIteration();

    QSerialPort *_serialPort;
    QByteArray _msgBuff;
    ParserState _parserState{};
    quint32 _duration;
    quint16 _dataLength;
};

#endif // SAMPLINGDEVICE_H
