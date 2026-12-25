#ifndef TWIN_A2DP_SINK_MAIN_BT_SINK_INCLUDE_BT_A2DP_SINK_H_
#define TWIN_A2DP_SINK_MAIN_BT_SINK_INCLUDE_BT_A2DP_SINK_H_

#include <stdbool.h>
#include <stdint.h>

#include <esp_err.h>

#ifdef __cplusplus
namespace twin_a2dp_sink {
extern "C" {
#endif

// Registers the A2DP sink callbacks and starts the sink profile.
esp_err_t BtA2dpSinkInit(void);
// Disconnects and deinitializes the A2DP sink profile.
esp_err_t BtA2dpSinkDeinit(void);

bool BtA2dpSinkIsConnected(void);
bool BtA2dpSinkIsStreaming(void);
uint32_t BtA2dpSinkSampleRate(void);
uint32_t BtA2dpSinkPcmPackets(void);
uint32_t BtA2dpSinkPcmBytes(void);

#ifdef __cplusplus
}  // extern "C"
}  // namespace twin_a2dp_sink
#endif

#endif  // TWIN_A2DP_SINK_MAIN_BT_SINK_INCLUDE_BT_A2DP_SINK_H_
