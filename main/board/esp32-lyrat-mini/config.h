#pragma once

#include "audio_codec_type.h"

#include <driver/gpio.h>

// Pin map from Espressif ESP32-LyraT-Mini V1.2 hardware reference:
// https://docs.espressif.com/projects/esp-adf/zh_CN/latest/multimedia-boards/dev-boards/board-esp32-lyrat-mini-v1.2.html
#define BOARD_NAME               "ESP32-LyraT-Mini V1.2"
#define BOARD_TYPE_NAME          "esp32-lyrat-mini"
#define AUDIO_CODEC_TYPE         AUDIO_CODEC_TYPE_ES8311
#define AUDIO_OUTPUT_SAMPLE_RATE 44100

// Shared I2C bus for ES8311 and ES7243.
#define AUDIO_CODEC_I2C_SDA      GPIO_NUM_18
#define AUDIO_CODEC_I2C_SCL      GPIO_NUM_23
#define AUDIO_CODEC_I2C_ADDR     0x18
#define AUDIO_CODEC_PA_PIN       GPIO_NUM_21  // PA_CTRL, NS4150

// ES8311 playback path on I2S0.
#define AUDIO_I2S_GPIO_MCLK      GPIO_NUM_0
#define AUDIO_I2S_GPIO_BCLK      GPIO_NUM_5
#define AUDIO_I2S_GPIO_WS        GPIO_NUM_25
#define AUDIO_I2S_GPIO_DOUT      GPIO_NUM_26  // I2S0_DSDIN
#define AUDIO_I2S_GPIO_DIN       GPIO_NUM_35  // I2S0_ASDOUT

// ES7243 microphone ADC on I2S1. MCLK is shared with GPIO0.
#define AUDIO_ADC_I2S_GPIO_MCLK  GPIO_NUM_0
#define AUDIO_ADC_I2S_GPIO_BCLK  GPIO_NUM_32
#define AUDIO_ADC_I2S_GPIO_WS    GPIO_NUM_33
#define AUDIO_ADC_I2S_GPIO_DIN   GPIO_NUM_36  // SENSOR_VP / I2S_DATA

// Function keys Rec/Mode/Play/Set/Vol-/Vol+ share SENSOR_VN as an ADC ladder.
#define BUTTON_ADC_GPIO          GPIO_NUM_39
#define BUTTON_BOOT_GPIO         GPIO_NUM_0   // IO0_KEY, also I2S MCLK
#define BUTTON_IO2_GPIO          GPIO_NUM_2   // IO2_KEY, also SD DATA0

#define LED_BLUE_GPIO            GPIO_NUM_27
#define LED_GREEN_GPIO           GPIO_NUM_22

#define HEADPHONE_DETECT_GPIO    GPIO_NUM_19  // PJ_DET

#define SD_CMD_GPIO              GPIO_NUM_15
#define SD_CLK_GPIO              GPIO_NUM_14
#define SD_DATA0_GPIO            GPIO_NUM_2
#define SD_CD_GPIO               GPIO_NUM_34
#define SD_DATA1_GPIO            GPIO_NUM_NC  // NC unless 4-bit parts are populated
#define SD_DATA2_GPIO            GPIO_NUM_NC
#define SD_DATA3_GPIO            GPIO_NUM_NC
