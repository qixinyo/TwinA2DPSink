set(SOURCES
    "main.cc"
    "audio/audio_codec.cc"
    "audio/audio_codec_type.cc"
    "audio/audio_i2c_bus.cc"
    "audio/audio_playback.cc"
    "audio/codecs/es8311_audio_codec.cc"
    "audio/codecs/es7243_audio_codec.cc"
    "audio/codecs/es8374_audio_codec.cc"
    "audio/codecs/es8388_audio_codec.cc"
    "audio/codecs/es8389_audio_codec.cc"
    "audio/codecs/no_audio_codec.cc"
    "boards/board.cc"
    "bt_sink/bt_sink.cc"
    "bt_sink/bt_gap.cc"
    "bt_sink/bt_a2dp_sink.cc"
    "bt_sink/bt_avrcp.cc"
)

set(INCLUDE_DIRS
    "."
    "audio"
    "audio/codecs"
    "boards"
    "bt_sink"
)

set(BOARD_DIR "")

if(CONFIG_BOARD_TYPE_ESP32_LYRAT_MINI)
    set(BOARD_DIR "esp32-lyrat-mini")
endif()

# Kconfig values are empty during the early CMake expansion pass.
if(CMAKE_BUILD_EARLY_EXPANSION AND NOT BOARD_DIR)
    set(BOARD_DIR "esp32-lyrat-mini")
endif()

if(NOT CMAKE_BUILD_EARLY_EXPANSION AND NOT BOARD_DIR)
    message(FATAL_ERROR "未选择开发板。请在 menuconfig 中打开 TwinA2DPSink -> Target Board。")
endif()

file(GLOB BOARD_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/boards/${BOARD_DIR}/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/boards/${BOARD_DIR}/*.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/boards/${BOARD_DIR}/*.c
)
list(APPEND SOURCES ${BOARD_SOURCES})
list(APPEND INCLUDE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/boards/${BOARD_DIR})

idf_component_register(
    SRCS ${SOURCES}
    INCLUDE_DIRS ${INCLUDE_DIRS}
    PRIV_REQUIRES
        esp_driver_gpio
        esp_driver_i2c
        esp_driver_i2s
        esp_driver_dac
        esp_ringbuf
        bt
        nvs_flash
        esp_codec_dev
    WHOLE_ARCHIVE
)
