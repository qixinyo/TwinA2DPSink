#include "bt_sink.h"

#include <esp_err.h>
#include <esp_log.h>

#include "bt_a2dp_sink.h"
#include "bt_avrcp.h"
#include "bt_gap.h"

namespace twin_a2dp_sink {

constexpr char kTag[] = "BtSink";

esp_err_t BtSinkInit(void) {
  ESP_LOGI(kTag, "Bluetooth Sink init");

  esp_err_t err = BtGapInit();
  if (err != ESP_OK) {
    return err;
  }

  // AVRCP must be initialized before A2DP.
  err = BtAvrcpInit();
  if (err != ESP_OK) {
    return err;
  }

  err = BtA2dpSinkInit();
  if (err != ESP_OK) {
    return err;
  }

  return BtGapSetDiscoverable(true);
}

esp_err_t BtSinkDeinit(void) {
  BtA2dpSinkDeinit();
  BtAvrcpDeinit();
  BtGapDeinit();
  return ESP_OK;
}

}  // namespace twin_a2dp_sink
