#include "bt_avrcp.h"

#include <stdint.h>

#include <esp_a2dp_api.h>
#include <esp_avrc_api.h>
#include <esp_err.h>
#include <esp_log.h>

#include "bt_gap.h"

namespace twin_a2dp_sink {

constexpr char kTag[] = "BtAvrcp";

namespace {

bool inited = false;
bool ct_connected = false;
bool tg_connected = false;
uint8_t tl = 0;
uint8_t current_volume = 64;
esp_a2d_conn_hdl_t conn_hdl = ESP_A2D_INVALID_CONN_HDL;

// Returns the next AVRCP transaction label.
uint8_t NextTl(void) {
  tl = static_cast<uint8_t>((tl + 1) % (ESP_USER_AVRC_TRANS_LABEL_MAX + 1));
  return tl;
}

// Sends a press-and-release passthrough command for `key_code`.
esp_err_t SendPassthrough(uint8_t key_code) {
  if (!ct_connected) {
    return ESP_ERR_INVALID_STATE;
  }
  esp_err_t err = esp_avrc_ct_send_passthrough_cmd_by_handle(
      conn_hdl, NextTl(), key_code, ESP_AVRC_PT_CMD_STATE_PRESSED);
  if (err != ESP_OK) {
    return err;
  }
  return esp_avrc_ct_send_passthrough_cmd_by_handle(
      conn_hdl, NextTl(), key_code, ESP_AVRC_PT_CMD_STATE_RELEASED);
}

// Handles AVRCP controller connection and response events.
void AvrcCtCb(esp_avrc_ct_cb_event_t event, esp_avrc_ct_cb_param_t* param) {
  switch (event) {
    case ESP_AVRC_CT_CONNECTION_STATE_EVT:
      ct_connected = param->conn_stat.connected;
      if (ct_connected) {
        conn_hdl = param->conn_stat.conn_hdl;
      }
      ESP_LOGI(kTag, "CT %s", ct_connected ? "connected" : "disconnected");
      break;
    case ESP_AVRC_CT_PASSTHROUGH_RSP_EVT:
      ESP_LOGI(kTag, "passthrough rsp key=0x%x state=%d rsp=%d",
               param->psth_rsp.key_code, param->psth_rsp.key_state,
               param->psth_rsp.rsp_code);
      break;
    case ESP_AVRC_CT_CHANGE_NOTIFY_EVT:
      ESP_LOGI(kTag, "notify event=%d", param->change_ntf.event_id);
      break;
    default:
      ESP_LOGD(kTag, "CT event %d", event);
      break;
  }
}

// Handles AVRCP target connection and absolute-volume events.
void AvrcTgCb(esp_avrc_tg_cb_event_t event, esp_avrc_tg_cb_param_t* param) {
  switch (event) {
    case ESP_AVRC_TG_CONNECTION_STATE_EVT:
      tg_connected = param->conn_stat.connected;
      if (tg_connected) {
        conn_hdl = param->conn_stat.conn_hdl;
      }
      ESP_LOGI(kTag, "TG %s", tg_connected ? "connected" : "disconnected");
      break;
    case ESP_AVRC_TG_SET_ABSOLUTE_VOLUME_CMD_EVT:
      current_volume = param->set_abs_vol.volume;
      ESP_LOGI(kTag, "peer set volume=%u", current_volume);
      break;
    case ESP_AVRC_TG_REGISTER_NOTIFICATION_EVT:
      if (param->reg_ntf.event_id == ESP_AVRC_RN_VOLUME_CHANGE) {
        esp_avrc_rn_param_t rn_param = {};
        rn_param.volume = current_volume;
        esp_avrc_tg_send_rn_rsp_by_handle(conn_hdl, ESP_AVRC_RN_VOLUME_CHANGE,
                                          ESP_AVRC_RN_RSP_INTERIM, &rn_param);
      }
      break;
    default:
      ESP_LOGD(kTag, "TG event %d", event);
      break;
  }
}

}  // namespace

esp_err_t BtAvrcpInit(void) {
  if (inited) {
    return ESP_OK;
  }
  if (!BtGapIsStackReady()) {
    ESP_LOGE(kTag, "GAP stack is not ready");
    return ESP_ERR_INVALID_STATE;
  }

  esp_err_t err = esp_avrc_ct_register_callback(AvrcCtCb);
  if (err != ESP_OK) {
    return err;
  }
  err = esp_avrc_ct_init();
  if (err != ESP_OK) {
    return err;
  }

  err = esp_avrc_tg_register_callback(AvrcTgCb);
  if (err != ESP_OK) {
    return err;
  }
  err = esp_avrc_tg_init();
  if (err != ESP_OK) {
    return err;
  }

  esp_avrc_rn_evt_cap_mask_t evt_set = {};
  esp_avrc_rn_evt_bit_mask_operation(ESP_AVRC_BIT_MASK_OP_SET, &evt_set,
                                     ESP_AVRC_RN_VOLUME_CHANGE);
  err = esp_avrc_tg_set_rn_evt_cap(&evt_set);
  if (err != ESP_OK) {
    return err;
  }

  inited = true;
  ESP_LOGI(kTag, "AVRCP CT/TG ready");
  return ESP_OK;
}

esp_err_t BtAvrcpDeinit(void) {
  if (!inited) {
    return ESP_OK;
  }
  esp_avrc_ct_deinit();
  esp_avrc_tg_deinit();
  inited = false;
  ct_connected = false;
  tg_connected = false;
  return ESP_OK;
}

bool BtAvrcpIsConnected(void) { return ct_connected || tg_connected; }

esp_err_t BtAvrcpPlay(void) { return SendPassthrough(ESP_AVRC_PT_CMD_PLAY); }

esp_err_t BtAvrcpPause(void) { return SendPassthrough(ESP_AVRC_PT_CMD_PAUSE); }

esp_err_t BtAvrcpNext(void) { return SendPassthrough(ESP_AVRC_PT_CMD_FORWARD); }

esp_err_t BtAvrcpPrev(void) {
  return SendPassthrough(ESP_AVRC_PT_CMD_BACKWARD);
}

esp_err_t BtAvrcpVolumeUp(void) {
  return SendPassthrough(ESP_AVRC_PT_CMD_VOL_UP);
}

esp_err_t BtAvrcpVolumeDown(void) {
  return SendPassthrough(ESP_AVRC_PT_CMD_VOL_DOWN);
}

esp_err_t BtAvrcpSetAbsoluteVolume(uint8_t volume) {
  if (!ct_connected) {
    return ESP_ERR_INVALID_STATE;
  }
  if (volume > 127) {
    volume = 127;
  }
  current_volume = volume;
  return esp_avrc_ct_send_set_absolute_volume_cmd_by_handle(conn_hdl, NextTl(),
                                                            volume);
}

uint8_t BtAvrcpGetVolume(void) { return current_volume; }

}  // namespace twin_a2dp_sink
