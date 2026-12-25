#ifndef TWIN_A2DP_SINK_MAIN_BT_SINK_INCLUDE_BT_SINK_H_
#define TWIN_A2DP_SINK_MAIN_BT_SINK_INCLUDE_BT_SINK_H_

#include <esp_err.h>

#ifdef __cplusplus
namespace twin_a2dp_sink {
extern "C" {
#endif

// Initializes GAP, AVRCP, and A2DP Sink, then makes the device discoverable.
esp_err_t BtSinkInit(void);
// Stops A2DP Sink, AVRCP, and the GAP stack.
esp_err_t BtSinkDeinit(void);

#ifdef __cplusplus
}  // extern "C"
}  // namespace twin_a2dp_sink
#endif

#endif  // TWIN_A2DP_SINK_MAIN_BT_SINK_INCLUDE_BT_SINK_H_
