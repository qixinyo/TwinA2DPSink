#ifndef TWIN_A2DP_SINK_MAIN_BOARD_ESP32_LYRAT_MINI_ESP32_LYRAT_MINI_H_
#define TWIN_A2DP_SINK_MAIN_BOARD_ESP32_LYRAT_MINI_ESP32_LYRAT_MINI_H_

#include "audio_codec.h"
#include "audio_codec_type.h"
#include "board.h"
#include "board_audio_config.h"

namespace twin_a2dp_sink {

enum class BoardButtonId {
  kRec,
  kMode,
  kPlay,
  kSet,
  kVolDown,
  kVolUp,
  kBoot,
  kIo2,
};

using BoardButtonCallback = void (*)(BoardButtonId id);

// ESP32-LyraT-Mini V1.2 board. GetAudioCodec constructs the ES8311 backend.
class Esp32LyratMiniBoard : public Board {
 public:
  const char* GetName() const override;
  const char* GetBoardType() const override;
  AudioCodecType GetAudioCodecType() const override;
  const BoardAudioConfig& GetAudioConfig() const override;
  AudioCodec* GetAudioCodec() override;
  void Initialize() override;

 private:
  // Logs a placeholder button event for `id`.
  static void OnButtonPlaceholder(BoardButtonId id);
  // Creates the board codec abstraction if it is not already registered.
  void RegisterCodec();
  // Registers placeholder callbacks for the board buttons.
  void RegisterButtonCallbacks();

  AudioCodec* codec_ = nullptr;
  BoardButtonCallback button_callbacks_[8] = {};
};

}  // namespace twin_a2dp_sink

#endif  // TWIN_A2DP_SINK_MAIN_BOARD_ESP32_LYRAT_MINI_ESP32_LYRAT_MINI_H_
