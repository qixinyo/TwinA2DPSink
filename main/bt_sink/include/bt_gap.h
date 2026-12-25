#pragma once

#include <esp_bt_defs.h>
#include <esp_err.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BT_GAP_DEVICE_NAME "TwinA2DPSink"

esp_err_t bt_gap_init(void);
esp_err_t bt_gap_deinit(void);

esp_err_t bt_gap_set_discoverable(bool enable);
esp_err_t bt_gap_start_discovery(uint8_t inquiry_len);
esp_err_t bt_gap_stop_discovery(void);

bool bt_gap_is_stack_ready(void);
bool bt_gap_is_connected(void);
void bt_gap_get_peer_bda(esp_bd_addr_t out_bda);

#ifdef __cplusplus
}
#endif
