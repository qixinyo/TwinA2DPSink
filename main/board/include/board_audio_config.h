#pragma once

#include "audio_codec_type.h"

#include <driver/gpio.h>

#include <cstdint>

struct BoardAudioConfig {
    audio_codec_type_t codec_type = AUDIO_CODEC_TYPE_NONE;
    int sample_rate = 44100;
    gpio_num_t i2c_sda = GPIO_NUM_NC;
    gpio_num_t i2c_scl = GPIO_NUM_NC;
    gpio_num_t i2s_mclk = GPIO_NUM_NC;
    gpio_num_t i2s_bclk = GPIO_NUM_NC;
    gpio_num_t i2s_ws = GPIO_NUM_NC;
    gpio_num_t i2s_dout = GPIO_NUM_NC;
    gpio_num_t i2s_din = GPIO_NUM_NC;
    gpio_num_t pa_pin = GPIO_NUM_NC;
    uint8_t i2c_addr = 0;
};
