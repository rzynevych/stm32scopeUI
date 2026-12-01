#ifndef SAMPLINGDEVICEPROTOCOL_H
#define SAMPLINGDEVICEPROTOCOL_H

namespace DeviceProtocol {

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

inline constexpr int    SAMPLES_COUNT{1000};
inline constexpr int    V_TO_MV_FACTOR{1000};
inline constexpr double MAX_SAMPLE_VOLTAGE{4.0};
inline constexpr int    MAX_SAMPLE_INT_VAL{4095};
inline constexpr double SAMPLING_PERIOD_TO_SECONDS_COEFF{1e6};

} // namespace DeviceProtocol

namespace ParsingProtocol {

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
    CMD_TYPE_SAMP_RATE,
    CMD_TYPE_DISCONNECT
};

inline constexpr int HEADER_BYTE1{0xAA};
inline constexpr int HEADER_BYTE2{0xBB};
inline constexpr int FOOTER_BYTE1{0xCC};
inline constexpr int FOOTER_BYTE2{0xDD};

inline constexpr int HEADER_SIZE{2};
inline constexpr int FOOTER_SIZE{2};
inline constexpr int MSG_TYPE_SIZE{1};
inline constexpr int SEQ_SIZE{1};
inline constexpr int DATA_LENGTH_SIZE{2};
inline constexpr int TRIGGER_SEARCH_TIME_SIZE{4};
inline constexpr int METADATA_SIZE{SEQ_SIZE + DATA_LENGTH_SIZE + TRIGGER_SEARCH_TIME_SIZE};
inline constexpr int SAMPLE_SIZE{2};

inline constexpr int CMD_LEN_SIZE{1};
inline constexpr int CMD_TYPE_SIZE{1};
inline constexpr int SAMP_RATE_SIZE{1};
inline constexpr int SAMPLING_PERIOD_SIZE{4};
inline constexpr int TRIGGER_MODE_SIZE{1};
inline constexpr int TRIGGER_VAL_SIZE{2};
inline constexpr int CRC8_SIZE{1};
inline constexpr int TR_SETTING_MSG_LENGTH{HEADER_SIZE + MSG_TYPE_SIZE + TRIGGER_MODE_SIZE + TRIGGER_VAL_SIZE};
inline constexpr int SR_SETTING_MSG_LENGTH{HEADER_SIZE + MSG_TYPE_SIZE + SAMPLING_PERIOD_SIZE};

inline constexpr int DISCONNECT_CMD_TIMEOUT_MS{200};

inline constexpr double SAMPLING_PERIOD_FACTOR {1e3};

} // namespace ParsingProtocol

#endif // SAMPLINGDEVICEPROTOCOL_H
