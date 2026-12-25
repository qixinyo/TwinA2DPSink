#include "audio_codec.h"

#include <esp_err.h>
#include <esp_log.h>

#include "audio_codec_type.h"
#include "es7243_audio_codec.h"
#include "es8311_audio_codec.h"
#include "es8374_audio_codec.h"
#include "es8388_audio_codec.h"
#include "es8389_audio_codec.h"
#include "no_audio_codec.h"

namespace twin_a2dp_sink {

constexpr char kTag[] = "AudioCodec";

AudioCodec::AudioCodec(const AudioCodecConfig& config) : config_(config) {}

esp_err_t AudioCodec::Initialize() {
  ESP_LOGI(kTag, "codec abstraction ready, type=%s",
           AudioCodecTypeName(config_.type));
  return ESP_OK;
}

esp_err_t AudioCodec::SetOutputVolume(int volume) {
  volume_ = volume;
  return ESP_OK;
}

esp_err_t AudioCodec::SetInputGain(float gain) {
  input_gain_ = gain;
  return ESP_OK;
}

esp_err_t AudioCodec::EnableOutput(bool enable) {
  output_enabled_ = enable;
  return ESP_OK;
}

esp_err_t AudioCodec::EnableInput(bool enable) {
  input_enabled_ = enable;
  return ESP_OK;
}

esp_err_t AudioCodec::Write(const int16_t* data, int samples) {
  (void)data;
  (void)samples;
  return ESP_ERR_NOT_SUPPORTED;
}

esp_err_t AudioCodec::Read(int16_t* dest, int samples) {
  (void)dest;
  (void)samples;
  return ESP_ERR_NOT_SUPPORTED;
}

AudioCodec* AudioCodecCreate(const AudioCodecConfig& config) {
  switch (config.type) {
    case kAudioCodecTypeEs8311:
      return new Es8311AudioCodec(config);
    case kAudioCodecTypeEs7243:
      return new Es7243AudioCodec(config);
    case kAudioCodecTypeEs8374:
      return new Es8374AudioCodec(config);
    case kAudioCodecTypeEs8388:
      return new Es8388AudioCodec(config);
    case kAudioCodecTypeEs8389:
      return new Es8389AudioCodec(config);
    case kAudioCodecTypeNoAudioCodec:
      return new NoAudioCodec(config);
    case kAudioCodecTypeNone:
    default:
      ESP_LOGW(kTag, "unknown codec type=%d, using base abstraction",
               static_cast<int>(config.type));
      return new AudioCodec(config);
  }
}

}  // namespace twin_a2dp_sink
