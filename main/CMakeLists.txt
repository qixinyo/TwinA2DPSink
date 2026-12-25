set(SOURCES
    "main.cpp"
    "audio/audio_codec.cpp"
    "audio/audio_codec_type.cpp"
    "board/board.cpp"
    "bt_sink/bt_sink.cpp"
    "bt_sink/bt_gap.cpp"
    "bt_sink/bt_a2dp_sink.cpp"
    "bt_sink/bt_avrcp.cpp"
)

set(INCLUDE_DIRS
    "."
    "audio"
    "audio/include"
    "board"
    "board/include"
    "bt_sink"
    "bt_sink/include"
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
    ${CMAKE_CURRENT_SOURCE_DIR}/board/${BOARD_DIR}/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/board/${BOARD_DIR}/*.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/board/${BOARD_DIR}/*.c
)
list(APPEND SOURCES ${BOARD_SOURCES})
list(APPEND INCLUDE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/board/${BOARD_DIR})

idf_component_register(
    SRCS ${SOURCES}
    INCLUDE_DIRS ${INCLUDE_DIRS}
    PRIV_REQUIRES driver bt nvs_flash
    WHOLE_ARCHIVE
)
