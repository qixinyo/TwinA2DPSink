#ifndef TWIN_A2DP_SINK_MAIN_AUDIO_CODECS_NO_AUDIO_CODEC_H_
#define TWIN_A2DP_SINK_MAIN_AUDIO_CODECS_NO_AUDIO_CODEC_H_

#include <driver/gpio.h>
#include <esp_err.h>
#include <mutex>
#include <soc/soc_caps.h>

#if SOC_DAC_SUPPORTED
#include <driver/dac_continuous.h>
#endif

#include "audio_codec.h"

namespace twin_a2dp_sink {

// Playback backend for boards without an external codec. PCM is mixed to
// mono and driven out through the ESP32 internal DAC onto GPIO25/GPIO26.
class NoAudioCodec : public AudioCodec {
 public:
  explicit NoAudioCodec(const AudioCodecConfig& config);
  ~NoAudioCodec() override;

  esp_err_t Initialize() override;
  esp_err_t SetOutputVolume(int volume) override;
  esp_err_t SetInputGain(float gain) override;
  esp_err_t EnableOutput(bool enable) override;
  esp_err_t EnableInput(bool enable) override;
  esp_err_t Write(const int16_t* data, int samples) override;
  esp_err_t Read(int16_t* dest, int samples) override;

 private:
  // Allocates the continuous DAC channels used for analog playback.
  esp_err_t CreateDac();
  // Releases DAC and PA resources owned by this backend.
  void Release();
  // Drives the board PA pin when it is wired.
  void SetPaEnabled(bool enable);
  // Mixes one interleaved PCM frame to a volume-scaled 8-bit DAC code.
  uint8_t ConvertFrame(const int16_t* frame) const;

  std::mutex mutex_;
#if SOC_DAC_SUPPORTED
  dac_continuous_handle_t dac_handle_ = nullptr;
#endif
  bool initialized_ = false;
  bool dac_enabled_ = false;
};

}  // namespace twin_a2dp_sink

#endif  // TWIN_A2DP_SINK_MAIN_AUDIO_CODECS_NO_AUDIO_CODEC_H_
