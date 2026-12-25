#include "board.h"

#include <esp_log.h>

#include "audio_codec.h"
#include "audio_codec_type.h"
#include "board_audio_config.h"

namespace twin_a2dp_sink {

constexpr char kTag[] = "Board";

Board& Board::GetInstance() {
  static Board* instance = static_cast<Board*>(CreateBoard());
  return *instance;
}

AudioCodec* Board::GetAudioCodec() { return nullptr; }

void Board::Initialize() {
  const auto& audio = GetAudioConfig();
  ESP_LOGI(kTag, "board=%s type=%s codec=%s sample_rate=%d", GetName(),
           GetBoardType(), AudioCodecTypeName(audio.codec_type),
           audio.sample_rate);
}

}  // namespace twin_a2dp_sink
