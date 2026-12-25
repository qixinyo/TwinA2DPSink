#include "bt_a2dp_sink.h"

#include "bt_gap.h"

#include <esp_a2dp_api.h>
#include <esp_gap_bt_api.h>
#include <esp_log.h>

#include <cstring>
#include <inttypes.h>

#define TAG "BtA2dpSink"

static bool s_inited = false;
static bool s_connected = false;
static bool s_streaming = false;
static uint32_t s_sample_rate = 44100;
static uint32_t s_pcm_packets = 0;
static uint32_t s_pcm_bytes = 0;
static esp_a2d_conn_hdl_t s_conn_hdl = ESP_A2D_INVALID_CONN_HDL;

static int sbc_sample_rate(const esp_a2d_cie_sbc_t& sbc)
{
    if (sbc.samp_freq & ESP_A2D_SBC_CIE_SF_48K) {
        return 48000;
    }
    if (sbc.samp_freq & ESP_A2D_SBC_CIE_SF_44K) {
        return 44100;
    }
    if (sbc.samp_freq & ESP_A2D_SBC_CIE_SF_32K) {
        return 32000;
    }
    return 16000;
}

static void a2dp_cb(esp_a2d_cb_event_t event, esp_a2d_cb_param_t* param)
{
    switch (event) {
    case ESP_A2D_CONNECTION_STATE_EVT: {
        uint8_t* bda = param->conn_stat.remote_bda;
        ESP_LOGI(TAG, "connection state=%d [%02x:%02x:%02x:%02x:%02x:%02x]",
                 param->conn_stat.state, bda[0], bda[1], bda[2], bda[3], bda[4], bda[5]);
        if (param->conn_stat.state == ESP_A2D_CONNECTION_STATE_CONNECTED) {
            s_connected = true;
            s_conn_hdl = param->conn_stat.conn_hdl;
            bt_gap_set_discoverable(false);
        } else if (param->conn_stat.state == ESP_A2D_CONNECTION_STATE_DISCONNECTED) {
            s_connected = false;
            s_streaming = false;
            s_conn_hdl = ESP_A2D_INVALID_CONN_HDL;
            bt_gap_set_discoverable(true);
        }
        break;
    }
    case ESP_A2D_AUDIO_STATE_EVT:
        s_streaming = (param->audio_stat.state == ESP_A2D_AUDIO_STATE_STARTED);
        ESP_LOGI(TAG, "audio state=%d", param->audio_stat.state);
        if (s_streaming) {
            s_pcm_packets = 0;
            s_pcm_bytes = 0;
        }
        break;
    case ESP_A2D_AUDIO_CFG_EVT:
        if (param->audio_cfg.mcc.type == ESP_A2D_MCT_SBC) {
            s_sample_rate = static_cast<uint32_t>(sbc_sample_rate(param->audio_cfg.mcc.cie.sbc_info));
        }
        ESP_LOGI(TAG, "codec cfg type=%d sample_rate=%" PRIu32,
                 param->audio_cfg.mcc.type, s_sample_rate);
        break;
    case ESP_A2D_PROF_STATE_EVT:
        ESP_LOGI(TAG, "profile %s",
                 param->a2d_prof_stat.init_state == ESP_A2D_INIT_SUCCESS ? "init" : "deinit");
        if (param->a2d_prof_stat.init_state == ESP_A2D_INIT_SUCCESS) {
            esp_a2d_sink_get_delay_value();
        }
        break;
    case ESP_A2D_SNK_GET_DELAY_VALUE_EVT:
        esp_a2d_sink_set_delay_value(param->a2d_get_delay_value_stat.delay_value + 50);
        break;
    default:
        ESP_LOGD(TAG, "A2DP event %d", event);
        break;
    }
}

static void a2dp_data_cb(const uint8_t* data, uint32_t len)
{
    if (data == nullptr || len == 0) {
        return;
    }

    // Internal SBC decoder already produced PCM. Speaker output waits for the
    // board codec driver; keep the stream counters for bring-up.
    ++s_pcm_packets;
    s_pcm_bytes += len;
    if ((s_pcm_packets % 100) == 0) {
        ESP_LOGI(TAG, "PCM packets=%" PRIu32 " bytes=%" PRIu32 " rate=%" PRIu32,
                 s_pcm_packets, s_pcm_bytes, s_sample_rate);
    }
}

esp_err_t bt_a2dp_sink_init(void)
{
    if (s_inited) {
        return ESP_OK;
    }
    if (!bt_gap_is_stack_ready()) {
        ESP_LOGE(TAG, "GAP stack is not ready");
        return ESP_ERR_INVALID_STATE;
    }

    esp_err_t err = esp_a2d_register_callback(a2dp_cb);
    if (err != ESP_OK) {
        return err;
    }

    err = esp_a2d_sink_init();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "sink init failed: %s", esp_err_to_name(err));
        return err;
    }

    err = esp_a2d_sink_register_data_callback(a2dp_data_cb);
    if (err != ESP_OK) {
        return err;
    }

    s_inited = true;
    ESP_LOGI(TAG, "A2DP Sink ready");
    return ESP_OK;
}

esp_err_t bt_a2dp_sink_deinit(void)
{
    if (!s_inited) {
        return ESP_OK;
    }
    if (s_connected && s_conn_hdl != ESP_A2D_INVALID_CONN_HDL) {
        esp_a2d_sink_disconnect_by_handle(s_conn_hdl);
    }
    esp_a2d_sink_deinit();
    s_inited = false;
    s_connected = false;
    s_streaming = false;
    return ESP_OK;
}

bool bt_a2dp_sink_is_connected(void)
{
    return s_connected;
}

bool bt_a2dp_sink_is_streaming(void)
{
    return s_streaming;
}

uint32_t bt_a2dp_sink_sample_rate(void)
{
    return s_sample_rate;
}

uint32_t bt_a2dp_sink_pcm_packets(void)
{
    return s_pcm_packets;
}

uint32_t bt_a2dp_sink_pcm_bytes(void)
{
    return s_pcm_bytes;
}
