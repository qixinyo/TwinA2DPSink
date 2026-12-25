#include "bt_gap.h"

#include <esp_bt.h>
#include <esp_bt_device.h>
#include <esp_bt_main.h>
#include <esp_gap_bt_api.h>
#include <esp_log.h>
#include <nvs_flash.h>

#include <cstdio>
#include <cstring>
#include <inttypes.h>

#define TAG "BtGap"

static bool s_stack_ready = false;
static bool s_acl_connected = false;
static bool s_discovering = false;
static esp_bd_addr_t s_peer_bda = {0};

static void bda_to_str(const uint8_t* bda, char* out, size_t out_size)
{
    if (bda == nullptr || out == nullptr || out_size < 18) {
        return;
    }
    snprintf(out, out_size, "%02x:%02x:%02x:%02x:%02x:%02x",
             bda[0], bda[1], bda[2], bda[3], bda[4], bda[5]);
}

static void gap_cb(esp_bt_gap_cb_event_t event, esp_bt_gap_cb_param_t* param)
{
    char bda_str[18] = {0};

    switch (event) {
    case ESP_BT_GAP_DISC_RES_EVT: {
        bda_to_str(param->disc_res.bda, bda_str, sizeof(bda_str));
        char name[ESP_BT_GAP_MAX_BDNAME_LEN + 1] = {0};
        for (int i = 0; i < param->disc_res.num_prop; ++i) {
            if (param->disc_res.prop[i].type == ESP_BT_GAP_DEV_PROP_BDNAME &&
                param->disc_res.prop[i].val != nullptr) {
                size_t name_len = static_cast<size_t>(param->disc_res.prop[i].len);
                if (name_len > ESP_BT_GAP_MAX_BDNAME_LEN) {
                    name_len = ESP_BT_GAP_MAX_BDNAME_LEN;
                }
                memcpy(name, param->disc_res.prop[i].val, name_len);
                name[name_len] = '\0';
                break;
            }
        }
        ESP_LOGI(TAG, "discovered %s name=%s", bda_str, name);
        break;
    }
    case ESP_BT_GAP_DISC_STATE_CHANGED_EVT:
        s_discovering = (param->disc_st_chg.state == ESP_BT_GAP_DISCOVERY_STARTED);
        ESP_LOGI(TAG, "discovery %s", s_discovering ? "started" : "stopped");
        break;
    case ESP_BT_GAP_AUTH_CMPL_EVT:
        if (param->auth_cmpl.stat == ESP_BT_STATUS_SUCCESS) {
            ESP_LOGI(TAG, "pairing success: %s", param->auth_cmpl.device_name);
        } else {
            ESP_LOGE(TAG, "pairing failed, status=%d", param->auth_cmpl.stat);
        }
        break;
    case ESP_BT_GAP_PIN_REQ_EVT: {
        esp_bt_pin_code_t pin_code = {'1', '2', '3', '4'};
        ESP_LOGI(TAG, "legacy PIN request, reply 1234");
        esp_bt_gap_pin_reply(param->pin_req.bda, true, 4, pin_code);
        break;
    }
    case ESP_BT_GAP_CFM_REQ_EVT:
        ESP_LOGI(TAG, "SSP confirm request, numeric=%06" PRIu32, param->cfm_req.num_val);
        esp_bt_gap_ssp_confirm_reply(param->cfm_req.bda, true);
        break;
    case ESP_BT_GAP_KEY_NOTIF_EVT:
        ESP_LOGI(TAG, "SSP passkey notify: %06" PRIu32, param->key_notif.passkey);
        break;
    case ESP_BT_GAP_KEY_REQ_EVT:
        ESP_LOGW(TAG, "SSP passkey requested by peer");
        break;
    case ESP_BT_GAP_ACL_CONN_CMPL_STAT_EVT:
        memcpy(s_peer_bda, param->acl_conn_cmpl_stat.bda, sizeof(esp_bd_addr_t));
        s_acl_connected = (param->acl_conn_cmpl_stat.stat == ESP_BT_STATUS_SUCCESS);
        bda_to_str(s_peer_bda, bda_str, sizeof(bda_str));
        ESP_LOGI(TAG, "ACL connected %s status=0x%x", bda_str, param->acl_conn_cmpl_stat.stat);
        break;
    case ESP_BT_GAP_ACL_DISCONN_CMPL_STAT_EVT:
        s_acl_connected = false;
        memset(s_peer_bda, 0, sizeof(s_peer_bda));
        bda_to_str(param->acl_disconn_cmpl_stat.bda, bda_str, sizeof(bda_str));
        ESP_LOGI(TAG, "ACL disconnected %s reason=0x%x",
                 bda_str, param->acl_disconn_cmpl_stat.reason);
        bt_gap_set_discoverable(true);
        break;
    case ESP_BT_GAP_MODE_CHG_EVT:
        ESP_LOGI(TAG, "mode change: %d", param->mode_chg.mode);
        break;
    default:
        ESP_LOGD(TAG, "GAP event %d", event);
        break;
    }
}

esp_err_t bt_gap_init(void)
{
    if (s_stack_ready) {
        return ESP_OK;
    }

    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "NVS init failed: %s", esp_err_to_name(err));
        return err;
    }

    err = esp_bt_controller_mem_release(ESP_BT_MODE_BLE);
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
        ESP_LOGW(TAG, "BLE mem release: %s", esp_err_to_name(err));
    }

    esp_bt_controller_config_t bt_cfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
    err = esp_bt_controller_init(&bt_cfg);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "controller init failed: %s", esp_err_to_name(err));
        return err;
    }

    err = esp_bt_controller_enable(ESP_BT_MODE_CLASSIC_BT);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "controller enable failed: %s", esp_err_to_name(err));
        return err;
    }

    esp_bluedroid_config_t bluedroid_cfg = BT_BLUEDROID_INIT_CONFIG_DEFAULT();
    err = esp_bluedroid_init_with_cfg(&bluedroid_cfg);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "bluedroid init failed: %s", esp_err_to_name(err));
        return err;
    }

    err = esp_bluedroid_enable();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "bluedroid enable failed: %s", esp_err_to_name(err));
        return err;
    }

    err = esp_bt_gap_register_callback(gap_cb);
    if (err != ESP_OK) {
        return err;
    }

    err = esp_bt_gap_set_device_name(BT_GAP_DEVICE_NAME);
    if (err != ESP_OK) {
        return err;
    }

    esp_bt_io_cap_t iocap = ESP_BT_IO_CAP_IO;
    esp_bt_gap_set_security_param(ESP_BT_SP_IOCAP_MODE, &iocap, sizeof(uint8_t));

    esp_bt_pin_code_t pin_code = {'1', '2', '3', '4'};
    esp_bt_gap_set_pin(ESP_BT_PIN_TYPE_FIXED, 4, pin_code);

    // Stay hidden until AVRCP and A2DP are initialized.
    err = bt_gap_set_discoverable(false);
    if (err != ESP_OK) {
        return err;
    }

    s_stack_ready = true;
    char bda_str[18] = {0};
    bda_to_str(esp_bt_dev_get_address(), bda_str, sizeof(bda_str));
    ESP_LOGI(TAG, "Classic BT ready, name=%s addr=%s", BT_GAP_DEVICE_NAME, bda_str);
    return ESP_OK;
}

esp_err_t bt_gap_deinit(void)
{
    if (!s_stack_ready) {
        return ESP_OK;
    }

    bt_gap_stop_discovery();
    bt_gap_set_discoverable(false);
    esp_bluedroid_disable();
    esp_bluedroid_deinit();
    esp_bt_controller_disable();
    esp_bt_controller_deinit();
    s_stack_ready = false;
    s_acl_connected = false;
    return ESP_OK;
}

esp_err_t bt_gap_set_discoverable(bool enable)
{
    if (enable) {
        return esp_bt_gap_set_scan_mode(ESP_BT_CONNECTABLE, ESP_BT_GENERAL_DISCOVERABLE);
    }
    return esp_bt_gap_set_scan_mode(ESP_BT_NON_CONNECTABLE, ESP_BT_NON_DISCOVERABLE);
}

esp_err_t bt_gap_start_discovery(uint8_t inquiry_len)
{
    if (inquiry_len == 0) {
        inquiry_len = 8;
    } else if (inquiry_len > 0x30) {
        inquiry_len = 0x30;
    }
    return esp_bt_gap_start_discovery(ESP_BT_INQ_MODE_GENERAL_INQUIRY, inquiry_len, 0);
}

esp_err_t bt_gap_stop_discovery(void)
{
    return esp_bt_gap_cancel_discovery();
}

bool bt_gap_is_stack_ready(void)
{
    return s_stack_ready;
}

bool bt_gap_is_connected(void)
{
    return s_acl_connected;
}

void bt_gap_get_peer_bda(esp_bd_addr_t out_bda)
{
    if (out_bda != nullptr) {
        memcpy(out_bda, s_peer_bda, sizeof(esp_bd_addr_t));
    }
}
