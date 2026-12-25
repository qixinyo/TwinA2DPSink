#ifndef TWIN_A2DP_SINK_MAIN_AUDIO_INCLUDE_AUDIO_CODEC_H_
#define TWIN_A2DP_SINK_MAIN_AUDIO_INCLUDE_AUDIO_CODEC_H_

#include <cstdint>

#include <driver/gpio.h>
#include <esp_err.h>

#include "audio_codec_type.h"

namespace twin_a2dp_sink {

struct AudioCodecConfig {
  AudioCodecTypeId type = kAudioCodecTypeNone;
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

// Audio codec abstraction. Concrete ES8311/ES8388 drivers plug in later.
class AudioCodec {
 public:
  // Stores `config`. The codec does not take ownership of external buses.
  explicit AudioCodec(const AudioCodecConfig& config);
  virtual ~AudioCodec() = default;

  AudioCodec(const AudioCodec&) = delete;
  AudioCodec& operator=(const AudioCodec&) = delete;

  AudioCodecTypeId Type() const { return config_.type; }
  const AudioCodecConfig& Config() const { return config_; }

  // Prepares the codec abstraction. Returns ESP_OK on success.
  virtual esp_err_t Initialize();
  // Sets the output volume to `volume`. Returns ESP_OK on success.
  virtual esp_err_t SetOutputVolume(int volume);
  // Enables or disables audio output according to `enable`.
  virtual esp_err_t EnableOutput(bool enable);

 protected:
  AudioCodecConfig config_;
  int volume_ = 70;
  bool output_enabled_ = false;
};

// Creates a codec for `config`. The caller owns the returned pointer.
AudioCodec* AudioCodecCreate(const AudioCodecConfig& config);

}  // namespace twin_a2dp_sink

#endif  // TWIN_A2DP_SINK_MAIN_AUDIO_INCLUDE_AUDIO_CODEC_H_
