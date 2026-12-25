#ifndef TWIN_A2DP_SINK_MAIN_AUDIO_CODECS_ES7243_AUDIO_CODEC_H_
#define TWIN_A2DP_SINK_MAIN_AUDIO_CODECS_ES7243_AUDIO_CODEC_H_

#include <driver/i2s_std.h>
#include <esp_codec_dev.h>
#include <esp_codec_dev_defaults.h>
#include <esp_err.h>
#include <mutex>

#include "audio_codec.h"

namespace twin_a2dp_sink {

// ES7243 capture backend. Playback is not implemented.
class Es7243AudioCodec : public AudioCodec {
 public:
  explicit Es7243AudioCodec(const AudioCodecConfig& config);
  ~Es7243AudioCodec() override;

  esp_err_t Initialize() override;
  esp_err_t SetOutputVolume(int volume) override;
  esp_err_t SetInputGain(float gain) override;
  esp_err_t EnableOutput(bool enable) override;
  esp_err_t EnableInput(bool enable) override;
  esp_err_t Write(const int16_t* data, int samples) override;
  esp_err_t Read(int16_t* dest, int samples) override;

 private:
  // Creates the I2S RX channel used by the capture path.
  esp_err_t CreateRxChannel();
  // Creates the ES7243 control, data, and device handles.
  esp_err_t CreateCodecDevice();
  // Opens the capture device and applies the current gain.
  esp_err_t OpenInput();
  // Closes the capture device when it is open.
  void CloseInput();
  // Releases I2S and codec handles owned by this backend.
  void Release();

  std::mutex mutex_;
  i2s_chan_handle_t rx_handle_ = nullptr;
  const audio_codec_data_if_t* data_if_ = nullptr;
  const audio_codec_ctrl_if_t* ctrl_if_ = nullptr;
  const audio_codec_if_t* codec_if_ = nullptr;
  esp_codec_dev_handle_t dev_ = nullptr;
  bool initialized_ = false;
  bool device_open_ = false;
};

}  // namespace twin_a2dp_sink

#endif  // TWIN_A2DP_SINK_MAIN_AUDIO_CODECS_ES7243_AUDIO_CODEC_H_
