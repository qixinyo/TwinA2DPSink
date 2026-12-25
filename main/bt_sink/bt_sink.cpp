#include "bt_sink.h"

#include "bt_a2dp_sink.h"
#include "bt_avrcp.h"
#include "bt_gap.h"

#include <esp_log.h>

#define TAG "BtSink"

esp_err_t bt_sink_init(void)
{
    ESP_LOGI(TAG, "Bluetooth Sink init");

    esp_err_t err = bt_gap_init();
    if (err != ESP_OK) {
        return err;
    }

    // AVRCP must be initialized before A2DP.
    err = bt_avrcp_init();
    if (err != ESP_OK) {
        return err;
    }

    err = bt_a2dp_sink_init();
    if (err != ESP_OK) {
        return err;
    }

    return bt_gap_set_discoverable(true);
}

esp_err_t bt_sink_deinit(void)
{
    bt_a2dp_sink_deinit();
    bt_avrcp_deinit();
    bt_gap_deinit();
    return ESP_OK;
}
