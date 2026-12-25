#include "board.h"

#include <esp_log.h>

#define TAG "Board"

Board& Board::GetInstance()
{
    static Board* instance = static_cast<Board*>(create_board());
    return *instance;
}

AudioCodec* Board::GetAudioCodec()
{
    return nullptr;
}

void Board::Initialize()
{
    const auto& audio = GetAudioConfig();
    ESP_LOGI(TAG, "board=%s type=%s codec=%s sample_rate=%d",
             GetName(),
             GetBoardType(),
             audio_codec_type_name(audio.codec_type),
             audio.sample_rate);
}
