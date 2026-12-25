#include "audio_codec.h"

#include <esp_err.h>
#include <esp_log.h>

#include "audio_codec_type.h"

namespace twin_a2dp_sink {

constexpr char kTag[] = "AudioCodec";

AudioCodec::AudioCodec(const AudioCodecConfig& config) : config_(config) {}

esp_err_t AudioCodec::Initialize() {
  ESP_LOGI(kTag,
           "codec abstraction ready, type=%s (driver not implemented yet)",
           AudioCodecTypeName(config_.type));
  return ESP_OK;
}

esp_err_t AudioCodec::SetOutputVolume(int volume) {
  volume_ = volume;
  return ESP_OK;
}

esp_err_t AudioCodec::EnableOutput(bool enable) {
  output_enabled_ = enable;
  return ESP_OK;
}

AudioCodec* AudioCodecCreate(const AudioCodecConfig& config) {
  // Concrete ES8311/ES8388/I2S drivers are added in a later step.
  return new AudioCodec(config);
}

}  // namespace twin_a2dp_sink
