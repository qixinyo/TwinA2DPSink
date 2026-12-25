#pragma once

#include <esp_err.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t bt_a2dp_sink_init(void);
esp_err_t bt_a2dp_sink_deinit(void);

bool bt_a2dp_sink_is_connected(void);
bool bt_a2dp_sink_is_streaming(void);
uint32_t bt_a2dp_sink_sample_rate(void);
uint32_t bt_a2dp_sink_pcm_packets(void);
uint32_t bt_a2dp_sink_pcm_bytes(void);

#ifdef __cplusplus
}
#endif
