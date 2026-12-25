#pragma once

#include "sdkconfig.h"

#if !defined(CONFIG_IDF_TARGET_ESP32)
#error "TwinA2DPSink 仅支持 ESP32 经典蓝牙（Bluetooth Classic）。当前芯片不是 ESP32，禁止编译。"
#endif
