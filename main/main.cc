#include <esp_err.h>
#include <esp_log.h>

#include "audio_codec.h"
#include "audio_codec_type.h"
#include "audio_playback.h"
#include "board.h"
#include "bt_sink.h"

namespace {
constexpr char kTag[] = "main";
}  // namespace

extern "C" void app_main(void) {
  twin_a2dp_sink::Board& board = twin_a2dp_sink::Board::GetInstance();
  board.Initialize();

  ESP_LOGI(kTag, "TwinA2DPSink start, board=%s codec=%s", board.GetName(),
           twin_a2dp_sink::AudioCodecTypeName(board.GetAudioCodecType()));

  esp_err_t err = twin_a2dp_sink::AudioPlaybackStart(board.GetAudioCodec());
  if (err != ESP_OK) {
    ESP_LOGE(kTag, "AudioPlaybackStart failed: %s", esp_err_to_name(err));
  }

  err = twin_a2dp_sink::BtSinkInit();
  if (err != ESP_OK) {
    ESP_LOGE(kTag, "BtSinkInit failed: %s", esp_err_to_name(err));
  }
}
