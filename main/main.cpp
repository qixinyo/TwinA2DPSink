#include "board.h"
#include "bt_sink.h"
#include "twin_target.h"

#include <esp_log.h>

#define TAG "main"

extern "C" void app_main(void)
{
    auto& board = Board::GetInstance();
    board.Initialize();

    ESP_LOGI(TAG, "TwinA2DPSink start, board=%s codec=%s",
             board.GetName(),
             AudioCodecTypeName(board.GetAudioCodecType()));

    esp_err_t err = bt_sink_init();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "bt_sink_init failed: %s", esp_err_to_name(err));
    }
}
