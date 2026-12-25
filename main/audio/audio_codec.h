#ifndef TWIN_A2DP_SINK_MAIN_AUDIO_AUDIO_CODEC_H_
#define TWIN_A2DP_SINK_MAIN_AUDIO_AUDIO_CODEC_H_

#include <cstdint>

#include <driver/gpio.h>
#include <esp_err.h>

#include "audio_codec_type.h"

namespace twin_a2dp_sink {

struct AudioCodecConfig {
  AudioCodecTypeId type = kAudioCodecTypeNone;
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

// Shared codec interface. Playback and capture backends plug in later.
class AudioCodec {
 public:
  // Stores `config`. The codec does not take ownership of external buses.
  explicit AudioCodec(const AudioCodecConfig& config);
  virtual ~AudioCodec() = default;

  AudioCodec(const AudioCodec&) = delete;
  AudioCodec& operator=(const AudioCodec&) = delete;

  AudioCodecTypeId Type() const { return config_.type; }
  const AudioCodecConfig& Config() const { return config_; }
  int OutputSampleRate() const { return config_.sample_rate; }
  int InputSampleRate() const { return config_.input_sample_rate; }
  int OutputChannels() const { return output_channels_; }
  int InputChannels() const { return input_channels_; }
  int OutputVolume() const { return volume_; }
  float InputGain() const { return input_gain_; }
  bool OutputEnabled() const { return output_enabled_; }
  bool InputEnabled() const { return input_enabled_; }

  // Prepares buses and the codec device. Returns ESP_OK on success.
  virtual esp_err_t Initialize();
  // Sets the output volume to `volume`. Returns ESP_OK on success.
  virtual esp_err_t SetOutputVolume(int volume);
  // Sets the input gain in dB to `gain`. Returns ESP_OK on success.
  virtual esp_err_t SetInputGain(float gain);
  // Enables or disables audio output according to `enable`.
  virtual esp_err_t EnableOutput(bool enable);
  // Enables or disables audio input according to `enable`.
  virtual esp_err_t EnableInput(bool enable);
  // Writes `samples` interleaved PCM samples from `data`.
  virtual esp_err_t Write(const int16_t* data, int samples);
  // Reads `samples` interleaved PCM samples into `dest`.
  virtual esp_err_t Read(int16_t* dest, int samples);

 protected:
  AudioCodecConfig config_;
  int volume_ = 70;
  float input_gain_ = 30.0f;
  bool output_enabled_ = false;
  bool input_enabled_ = false;
  int output_channels_ = 2;
  int input_channels_ = 1;
};

// Creates a codec for `config`. The caller owns the returned pointer.
AudioCodec* AudioCodecCreate(const AudioCodecConfig& config);

}  // namespace twin_a2dp_sink

#endif  // TWIN_A2DP_SINK_MAIN_AUDIO_AUDIO_CODEC_H_
