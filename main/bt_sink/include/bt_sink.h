#pragma once

#include <esp_err.h>

#ifdef __cplusplus
extern "C" {
#endif

// Init order: GAP stack, AVRCP, A2DP Sink, then discoverable.
esp_err_t bt_sink_init(void);
esp_err_t bt_sink_deinit(void);

#ifdef __cplusplus
}
#endif
