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
    CMD_TYPE_SAMP_RATE
};

inline constexpr int HEADER_SIZE{2};
inline constexpr int MSG_TYPE_SIZE{1};
inline constexpr int DATA_LENGTH_SIZE{2};
inline constexpr int METADATA_SIZE{DATA_LENGTH_SIZE};
inline constexpr int MAX_DATA_LENGTH{10000};

inline constexpr int CMD_TYPE_SIZE{1};
inline constexpr int SAMP_RATE_SIZE{1};
inline constexpr int SAMPLING_PERIOD_SIZE{4};
inline constexpr int TRIGGER_MODE_SIZE{1};
inline constexpr int TRIGGER_VAL_SIZE{2};
inline constexpr int TR_SETTING_MSG_LENGTH{HEADER_SIZE + MSG_TYPE_SIZE + TRIGGER_MODE_SIZE + TRIGGER_VAL_SIZE};
inline constexpr int SR_SETTING_MSG_LENGTH{HEADER_SIZE + MSG_TYPE_SIZE + SAMPLING_PERIOD_SIZE};

inline constexpr double SAMPLING_PERIOD_FACTOR {1e3};

} // namespace ParsingProtocol

#endif // SAMPLINGDEVICEPROTOCOL_H
