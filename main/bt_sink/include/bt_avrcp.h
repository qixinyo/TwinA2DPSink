#pragma once

#include <esp_err.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t bt_avrcp_init(void);
esp_err_t bt_avrcp_deinit(void);

bool bt_avrcp_is_connected(void);

esp_err_t bt_avrcp_play(void);
esp_err_t bt_avrcp_pause(void);
esp_err_t bt_avrcp_next(void);
esp_err_t bt_avrcp_prev(void);
esp_err_t bt_avrcp_volume_up(void);
esp_err_t bt_avrcp_volume_down(void);
esp_err_t bt_avrcp_set_absolute_volume(uint8_t volume);

uint8_t bt_avrcp_get_volume(void);

#ifdef __cplusplus
}
#endif
