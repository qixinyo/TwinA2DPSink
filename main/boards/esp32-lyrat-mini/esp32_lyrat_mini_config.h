#ifndef TWIN_A2DP_SINK_MAIN_BOARD_ESP32_LYRAT_MINI_ESP32_LYRAT_MINI_CONFIG_H_
#define TWIN_A2DP_SINK_MAIN_BOARD_ESP32_LYRAT_MINI_ESP32_LYRAT_MINI_CONFIG_H_

#include <cstdint>

#include <driver/gpio.h>

#include "audio_codec_type.h"

namespace twin_a2dp_sink {

// Pin map from Espressif ESP32-LyraT-Mini V1.2 hardware reference:
// https://docs.espressif.com/projects/esp-adf/zh_CN/latest/multimedia-boards/dev-boards/board-esp32-lyrat-mini-v1.2.html
inline constexpr char kBoardName[] = "ESP32-LyraT-Mini V1.2";
inline constexpr char kBoardTypeName[] = "esp32-lyrat-mini";
inline constexpr AudioCodecTypeId kAudioCodecType = kAudioCodecTypeEs8311;
inline constexpr int kAudioOutputSampleRate = 44100;
inline constexpr int kAudioInputSampleRate = 44100;

// Shared I2C bus for ES8311 and ES7243.
inline constexpr gpio_num_t kAudioCodecI2cSda = GPIO_NUM_18;
inline constexpr gpio_num_t kAudioCodecI2cScl = GPIO_NUM_23;
inline constexpr uint8_t kAudioCodecI2cAddr = 0x18;
inline constexpr uint8_t kAudioAdcI2cAddr = 0x13;
inline constexpr gpio_num_t kAudioCodecPaPin = GPIO_NUM_21;  // PA_CTRL, NS4150

// ES8311 playback path on I2S0.
inline constexpr gpio_num_t kAudioI2sGpioMclk = GPIO_NUM_0;
inline constexpr gpio_num_t kAudioI2sGpioBclk = GPIO_NUM_5;
inline constexpr gpio_num_t kAudioI2sGpioWs = GPIO_NUM_25;
inline constexpr gpio_num_t kAudioI2sGpioDout = GPIO_NUM_26;  // I2S0_DSDIN
inline constexpr gpio_num_t kAudioI2sGpioDin = GPIO_NUM_35;   // I2S0_ASDOUT

// ES7243 microphone ADC on I2S1. MCLK is shared with GPIO0.
inline constexpr gpio_num_t kAudioAdcI2sGpioMclk = GPIO_NUM_0;
inline constexpr gpio_num_t kAudioAdcI2sGpioBclk = GPIO_NUM_32;
inline constexpr gpio_num_t kAudioAdcI2sGpioWs = GPIO_NUM_33;
inline constexpr gpio_num_t kAudioAdcI2sGpioDin =
    GPIO_NUM_36;  // SENSOR_VP / I2S_DATA

// Function keys Rec/Mode/Play/Set/Vol-/Vol+ share SENSOR_VN as an ADC ladder.
inline constexpr gpio_num_t kButtonAdcGpio = GPIO_NUM_39;
inline constexpr gpio_num_t kButtonBootGpio =
    GPIO_NUM_0;  // IO0_KEY, also I2S MCLK
inline constexpr gpio_num_t kButtonIo2Gpio =
    GPIO_NUM_2;  // IO2_KEY, also SD DATA0

inline constexpr gpio_num_t kLedBlueGpio = GPIO_NUM_27;
inline constexpr gpio_num_t kLedGreenGpio = GPIO_NUM_22;

inline constexpr gpio_num_t kHeadphoneDetectGpio = GPIO_NUM_19;  // PJ_DET

inline constexpr gpio_num_t kSdCmdGpio = GPIO_NUM_15;
inline constexpr gpio_num_t kSdClkGpio = GPIO_NUM_14;
inline constexpr gpio_num_t kSdData0Gpio = GPIO_NUM_2;
inline constexpr gpio_num_t kSdCdGpio = GPIO_NUM_34;
inline constexpr gpio_num_t kSdData1Gpio =
    GPIO_NUM_NC;  // NC unless 4-bit parts are populated
inline constexpr gpio_num_t kSdData2Gpio = GPIO_NUM_NC;
inline constexpr gpio_num_t kSdData3Gpio = GPIO_NUM_NC;

}  // namespace twin_a2dp_sink

#endif  // TWIN_A2DP_SINK_MAIN_BOARD_ESP32_LYRAT_MINI_ESP32_LYRAT_MINI_CONFIG_H_
