#include "esp32_lyrat_mini.h"

#include <esp_log.h>

#include "audio_codec.h"
#include "audio_codec_type.h"
#include "board.h"
#include "board_audio_config.h"
#include "esp32_lyrat_mini_config.h"

namespace twin_a2dp_sink {

constexpr char kTag[] = "LyraTMini";

const char* Esp32LyratMiniBoard::GetName() const { return kBoardName; }

const char* Esp32LyratMiniBoard::GetBoardType() const { return kBoardTypeName; }

AudioCodecType Esp32LyratMiniBoard::GetAudioCodecType() const {
  return static_cast<AudioCodecType>(kAudioCodecType);
}

const BoardAudioConfig& Esp32LyratMiniBoard::GetAudioConfig() const {
  static const BoardAudioConfig kConfig = {
      .codec_type = kAudioCodecType,
      .sample_rate = kAudioOutputSampleRate,
      .i2c_sda = kAudioCodecI2cSda,
      .i2c_scl = kAudioCodecI2cScl,
      .i2s_mclk = kAudioI2sGpioMclk,
      .i2s_bclk = kAudioI2sGpioBclk,
      .i2s_ws = kAudioI2sGpioWs,
      .i2s_dout = kAudioI2sGpioDout,
      .i2s_din = kAudioI2sGpioDin,
      .pa_pin = kAudioCodecPaPin,
      .i2c_addr = kAudioCodecI2cAddr,
  };
  return kConfig;
}

AudioCodec* Esp32LyratMiniBoard::GetAudioCodec() {
  if (codec_ == nullptr) {
    const auto& audio = GetAudioConfig();
    AudioCodecConfig codec_config = {
        .type = audio.codec_type,
        .sample_rate = audio.sample_rate,
        .i2c_sda = audio.i2c_sda,
        .i2c_scl = audio.i2c_scl,
        .i2s_mclk = audio.i2s_mclk,
        .i2s_bclk = audio.i2s_bclk,
        .i2s_ws = audio.i2s_ws,
        .i2s_dout = audio.i2s_dout,
        .i2s_din = audio.i2s_din,
        .pa_pin = audio.pa_pin,
        .i2c_addr = audio.i2c_addr,
    };
    codec_ = AudioCodecCreate(codec_config);
  }
  return codec_;
}

void Esp32LyratMiniBoard::Initialize() {
  Board::Initialize();
  RegisterCodec();
  RegisterButtonCallbacks();
  ESP_LOGI(kTag,
           "pins: I2C sda=%d scl=%d, I2S mclk=%d bclk=%d ws=%d dout=%d din=%d, "
           "PA=%d, ADC keys=%d, LED blue=%d green=%d",
           kAudioCodecI2cSda, kAudioCodecI2cScl, kAudioI2sGpioMclk,
           kAudioI2sGpioBclk, kAudioI2sGpioWs, kAudioI2sGpioDout,
           kAudioI2sGpioDin, kAudioCodecPaPin, kButtonAdcGpio, kLedBlueGpio,
           kLedGreenGpio);
}

void Esp32LyratMiniBoard::OnButtonPlaceholder(BoardButtonId id) {
  ESP_LOGI(kTag, "button placeholder: id=%d", static_cast<int>(id));
}

void Esp32LyratMiniBoard::RegisterCodec() {
  AudioCodec* codec = GetAudioCodec();
  ESP_LOGI(kTag, "registered codec type=%s", AudioCodecTypeName(codec->Type()));
}

void Esp32LyratMiniBoard::RegisterButtonCallbacks() {
  // Hardware scan is deferred. The six function keys share GPIO39.
  button_callbacks_[static_cast<int>(BoardButtonId::kRec)] =
      OnButtonPlaceholder;
  button_callbacks_[static_cast<int>(BoardButtonId::kMode)] =
      OnButtonPlaceholder;
  button_callbacks_[static_cast<int>(BoardButtonId::kPlay)] =
      OnButtonPlaceholder;
  button_callbacks_[static_cast<int>(BoardButtonId::kSet)] =
      OnButtonPlaceholder;
  button_callbacks_[static_cast<int>(BoardButtonId::kVolDown)] =
      OnButtonPlaceholder;
  button_callbacks_[static_cast<int>(BoardButtonId::kVolUp)] =
      OnButtonPlaceholder;
  button_callbacks_[static_cast<int>(BoardButtonId::kBoot)] =
      OnButtonPlaceholder;
  button_callbacks_[static_cast<int>(BoardButtonId::kIo2)] =
      OnButtonPlaceholder;
  ESP_LOGI(kTag,
           "button callback placeholders registered on ADC GPIO%d, Boot "
           "GPIO%d, IO2 GPIO%d",
           kButtonAdcGpio, kButtonBootGpio, kButtonIo2Gpio);
}

// Creates the LyraT-Mini board. The caller owns the returned pointer.
void* CreateBoard() { return new Esp32LyratMiniBoard(); }

}  // namespace twin_a2dp_sink
