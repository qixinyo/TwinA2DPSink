#ifndef TWIN_A2DP_SINK_MAIN_AUDIO_CODECS_ES8388_AUDIO_CODEC_H_
#define TWIN_A2DP_SINK_MAIN_AUDIO_CODECS_ES8388_AUDIO_CODEC_H_

#include <driver/i2s_std.h>
#include <esp_codec_dev.h>
#include <esp_codec_dev_defaults.h>
#include <esp_err.h>
#include <mutex>

#include "audio_codec.h"

namespace twin_a2dp_sink {

// ES8388 duplex backend. Playback and capture share I2S0.
class Es8388AudioCodec : public AudioCodec {
 public:
  explicit Es8388AudioCodec(const AudioCodecConfig& config);
  ~Es8388AudioCodec() override;

  esp_err_t Initialize() override;
  esp_err_t SetOutputVolume(int volume) override;
  esp_err_t SetInputGain(float gain) override;
  esp_err_t EnableOutput(bool enable) override;
  esp_err_t EnableInput(bool enable) override;
  esp_err_t Write(const int16_t* data, int samples) override;
  esp_err_t Read(int16_t* dest, int samples) override;

 private:
  // Creates the duplex I2S channels used by playback and capture.
  esp_err_t CreateDuplexChannels();
  // Creates the ES8388 control, data, and device handles.
  esp_err_t CreateCodecDevices();
  // Opens the playback device, or unmutes it when it is already open.
  esp_err_t OpenOutput();
  // Mutes playback while keeping the duplex TX channel open.
  esp_err_t MuteOutput();
  // Closes the playback device when it is open.
  void CloseOutput();
  // Opens the capture device and applies the current gain.
  esp_err_t OpenInput();
  // Closes the capture device when it is open.
  void CloseInput();
  // Sets the ES8388 analog output volume registers to 0 dB.
  esp_err_t ApplyAnalogVolume();
  // Releases I2S and codec handles owned by this backend.
  void Release();
  // Drives the board PA pin when it is wired.
  void SetPaEnabled(bool enable);

  std::mutex mutex_;
  i2s_chan_handle_t tx_handle_ = nullptr;
  i2s_chan_handle_t rx_handle_ = nullptr;
  const audio_codec_data_if_t* data_if_ = nullptr;
  const audio_codec_ctrl_if_t* ctrl_if_ = nullptr;
  const audio_codec_if_t* codec_if_ = nullptr;
  const audio_codec_gpio_if_t* gpio_if_ = nullptr;
  esp_codec_dev_handle_t output_dev_ = nullptr;
  esp_codec_dev_handle_t input_dev_ = nullptr;
  bool initialized_ = false;
  bool output_open_ = false;
  bool input_open_ = false;
};

}  // namespace twin_a2dp_sink

#endif  // TWIN_A2DP_SINK_MAIN_AUDIO_CODECS_ES8388_AUDIO_CODEC_H_
