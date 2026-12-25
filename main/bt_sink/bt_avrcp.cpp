#include "bt_avrcp.h"

#include "bt_gap.h"

#include <esp_a2dp_api.h>
#include <esp_avrc_api.h>
#include <esp_log.h>

#define TAG "BtAvrcp"

static bool s_inited = false;
static bool s_ct_connected = false;
static bool s_tg_connected = false;
static uint8_t s_tl = 0;
static uint8_t s_volume = 64;
static esp_a2d_conn_hdl_t s_conn_hdl = ESP_A2D_INVALID_CONN_HDL;

static uint8_t next_tl(void)
{
    s_tl = static_cast<uint8_t>((s_tl + 1) % (ESP_USER_AVRC_TRANS_LABEL_MAX + 1));
    return s_tl;
}

static esp_err_t send_passthrough(uint8_t key_code)
{
    if (!s_ct_connected) {
        return ESP_ERR_INVALID_STATE;
    }
    esp_err_t err = esp_avrc_ct_send_passthrough_cmd_by_handle(
        s_conn_hdl, next_tl(), key_code, ESP_AVRC_PT_CMD_STATE_PRESSED);
    if (err != ESP_OK) {
        return err;
    }
    return esp_avrc_ct_send_passthrough_cmd_by_handle(
        s_conn_hdl, next_tl(), key_code, ESP_AVRC_PT_CMD_STATE_RELEASED);
}

static void avrc_ct_cb(esp_avrc_ct_cb_event_t event, esp_avrc_ct_cb_param_t* param)
{
    switch (event) {
    case ESP_AVRC_CT_CONNECTION_STATE_EVT:
        s_ct_connected = param->conn_stat.connected;
        if (s_ct_connected) {
            s_conn_hdl = param->conn_stat.conn_hdl;
        }
        ESP_LOGI(TAG, "CT %s", s_ct_connected ? "connected" : "disconnected");
        break;
    case ESP_AVRC_CT_PASSTHROUGH_RSP_EVT:
        ESP_LOGI(TAG, "passthrough rsp key=0x%x state=%d rsp=%d",
                 param->psth_rsp.key_code, param->psth_rsp.key_state, param->psth_rsp.rsp_code);
        break;
    case ESP_AVRC_CT_CHANGE_NOTIFY_EVT:
        ESP_LOGI(TAG, "notify event=%d", param->change_ntf.event_id);
        break;
    default:
        ESP_LOGD(TAG, "CT event %d", event);
        break;
    }
}

static void avrc_tg_cb(esp_avrc_tg_cb_event_t event, esp_avrc_tg_cb_param_t* param)
{
    switch (event) {
    case ESP_AVRC_TG_CONNECTION_STATE_EVT:
        s_tg_connected = param->conn_stat.connected;
        if (s_tg_connected) {
            s_conn_hdl = param->conn_stat.conn_hdl;
        }
        ESP_LOGI(TAG, "TG %s", s_tg_connected ? "connected" : "disconnected");
        break;
    case ESP_AVRC_TG_SET_ABSOLUTE_VOLUME_CMD_EVT:
        s_volume = param->set_abs_vol.volume;
        ESP_LOGI(TAG, "peer set volume=%u", s_volume);
        break;
    case ESP_AVRC_TG_REGISTER_NOTIFICATION_EVT:
        if (param->reg_ntf.event_id == ESP_AVRC_RN_VOLUME_CHANGE) {
            esp_avrc_rn_param_t rn_param = {};
            rn_param.volume = s_volume;
            esp_avrc_tg_send_rn_rsp_by_handle(
                s_conn_hdl, ESP_AVRC_RN_VOLUME_CHANGE, ESP_AVRC_RN_RSP_INTERIM, &rn_param);
        }
        break;
    default:
        ESP_LOGD(TAG, "TG event %d", event);
        break;
    }
}

esp_err_t bt_avrcp_init(void)
{
    if (s_inited) {
        return ESP_OK;
    }
    if (!bt_gap_is_stack_ready()) {
        ESP_LOGE(TAG, "GAP stack is not ready");
        return ESP_ERR_INVALID_STATE;
    }

    esp_err_t err = esp_avrc_ct_register_callback(avrc_ct_cb);
    if (err != ESP_OK) {
        return err;
    }
    err = esp_avrc_ct_init();
    if (err != ESP_OK) {
        return err;
    }

    err = esp_avrc_tg_register_callback(avrc_tg_cb);
    if (err != ESP_OK) {
        return err;
    }
    err = esp_avrc_tg_init();
    if (err != ESP_OK) {
        return err;
    }

    esp_avrc_rn_evt_cap_mask_t evt_set = {};
    esp_avrc_rn_evt_bit_mask_operation(ESP_AVRC_BIT_MASK_OP_SET, &evt_set, ESP_AVRC_RN_VOLUME_CHANGE);
    err = esp_avrc_tg_set_rn_evt_cap(&evt_set);
    if (err != ESP_OK) {
        return err;
    }

    s_inited = true;
    ESP_LOGI(TAG, "AVRCP CT/TG ready");
    return ESP_OK;
}

esp_err_t bt_avrcp_deinit(void)
{
    if (!s_inited) {
        return ESP_OK;
    }
    esp_avrc_ct_deinit();
    esp_avrc_tg_deinit();
    s_inited = false;
    s_ct_connected = false;
    s_tg_connected = false;
    return ESP_OK;
}

bool bt_avrcp_is_connected(void)
{
    return s_ct_connected || s_tg_connected;
}

esp_err_t bt_avrcp_play(void)
{
    return send_passthrough(ESP_AVRC_PT_CMD_PLAY);
}

esp_err_t bt_avrcp_pause(void)
{
    return send_passthrough(ESP_AVRC_PT_CMD_PAUSE);
}

esp_err_t bt_avrcp_next(void)
{
    return send_passthrough(ESP_AVRC_PT_CMD_FORWARD);
}

esp_err_t bt_avrcp_prev(void)
{
    return send_passthrough(ESP_AVRC_PT_CMD_BACKWARD);
}

esp_err_t bt_avrcp_volume_up(void)
{
    return send_passthrough(ESP_AVRC_PT_CMD_VOL_UP);
}

esp_err_t bt_avrcp_volume_down(void)
{
    return send_passthrough(ESP_AVRC_PT_CMD_VOL_DOWN);
}

esp_err_t bt_avrcp_set_absolute_volume(uint8_t volume)
{
    if (!s_ct_connected) {
        return ESP_ERR_INVALID_STATE;
    }
    if (volume > 127) {
        volume = 127;
    }
    s_volume = volume;
    return esp_avrc_ct_send_set_absolute_volume_cmd_by_handle(s_conn_hdl, next_tl(), volume);
}

uint8_t bt_avrcp_get_volume(void)
{
    return s_volume;
}
