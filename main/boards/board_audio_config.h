#ifndef TWIN_A2DP_SINK_MAIN_BOARD_BOARD_AUDIO_CONFIG_H_
#define TWIN_A2DP_SINK_MAIN_BOARD_BOARD_AUDIO_CONFIG_H_

#include <cstdint>

#include <driver/gpio.h>

#include "audio_codec_type.h"

namespace twin_a2dp_sink {

struct BoardAudioConfig {
  AudioCodecTypeId codec_type = kAudioCodecTypeNone;
  int sample_rate = 44100;
  int input_sample_rate = 44100;
  gpio_num_t i2c_sda = GPIO_NUM_NC;
  gpio_num_t i2c_scl = GPIO_NUM_NC;
  gpio_num_t i2s_mclk = GPIO_NUM_NC;
  gpio_num_t i2s_bclk = GPIO_NUM_NC;
  gpio_num_t i2s_ws = GPIO_NUM_NC;
  gpio_num_t i2s_dout = GPIO_NUM_NC;
  gpio_num_t i2s_din = GPIO_NUM_NC;
  gpio_num_t pa_pin = GPIO_NUM_NC;
  uint8_t i2c_addr = 0;
  gpio_num_t adc_i2s_mclk = GPIO_NUM_NC;
  gpio_num_t adc_i2s_bclk = GPIO_NUM_NC;
  gpio_num_t adc_i2s_ws = GPIO_NUM_NC;
  gpio_num_t adc_i2s_din = GPIO_NUM_NC;
  uint8_t adc_i2c_addr = 0;
};

}  // namespace twin_a2dp_sink

#endif  // TWIN_A2DP_SINK_MAIN_BOARD_BOARD_AUDIO_CONFIG_H_
