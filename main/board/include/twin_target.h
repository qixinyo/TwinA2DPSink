#ifndef TWIN_A2DP_SINK_MAIN_BOARD_INCLUDE_TWIN_TARGET_H_
#define TWIN_A2DP_SINK_MAIN_BOARD_INCLUDE_TWIN_TARGET_H_

#include "sdkconfig.h"

#if !defined(CONFIG_IDF_TARGET_ESP32)
#error \
    "TwinA2DPSink 仅支持 ESP32 经典蓝牙（Bluetooth Classic）。当前芯片不是 ESP32，禁止编译。"
#endif

namespace twin_a2dp_sink {

// True when this firmware is built for the supported ESP32 target.
inline constexpr bool kTwinTargetSupported = true;

}  // namespace twin_a2dp_sink

#endif  // TWIN_A2DP_SINK_MAIN_BOARD_INCLUDE_TWIN_TARGET_H_
