# The following five lines of boilerplate have to be in your project's
# CMakeLists in this exact order for cmake to work correctly
cmake_minimum_required(VERSION 3.22)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(TwinA2DPSink)

# TwinA2DPSink depends on Bluetooth Classic (BR/EDR) A2DP, which is only
# available on the original ESP32. Reject every other target at configure time.
if(NOT IDF_TARGET STREQUAL "esp32")
    message(FATAL_ERROR
        "TwinA2DPSink 仅支持 ESP32 经典蓝牙（Bluetooth Classic / A2DP）。"
        "当前目标芯片为 '${IDF_TARGET}'。"
        "ESP32-S3、ESP32-C3 等芯片没有经典蓝牙，无法编译本项目。"
        "请执行: idf.py set-target esp32")
endif()
