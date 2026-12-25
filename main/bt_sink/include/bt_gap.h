#ifndef TWIN_A2DP_SINK_MAIN_BT_SINK_INCLUDE_BT_GAP_H_
#define TWIN_A2DP_SINK_MAIN_BT_SINK_INCLUDE_BT_GAP_H_

#include <stdbool.h>
#include <stdint.h>

#include <esp_bt_defs.h>
#include <esp_err.h>

#ifdef __cplusplus
namespace twin_a2dp_sink {
#endif

inline constexpr char kBtGapDeviceName[] = "TwinA2DPSink";

#ifdef __cplusplus
extern "C" {
#endif

// Initializes NVS and the Classic Bluetooth GAP stack.
esp_err_t BtGapInit(void);
// Tears down the GAP stack.
esp_err_t BtGapDeinit(void);

// Makes the device connectable and discoverable when `enable` is true.
esp_err_t BtGapSetDiscoverable(bool enable);
// Starts inquiry for `inquiry_len` units. Zero selects the default length.
esp_err_t BtGapStartDiscovery(uint8_t inquiry_len);
// Cancels an in-progress inquiry.
esp_err_t BtGapStopDiscovery(void);

bool BtGapIsStackReady(void);
bool BtGapIsConnected(void);
// Copies the current peer address into `out_bda`. `out_bda` may be null.
void BtGapGetPeerBda(esp_bd_addr_t out_bda);

#ifdef __cplusplus
}  // extern "C"
}  // namespace twin_a2dp_sink
#endif

#endif  // TWIN_A2DP_SINK_MAIN_BT_SINK_INCLUDE_BT_GAP_H_
