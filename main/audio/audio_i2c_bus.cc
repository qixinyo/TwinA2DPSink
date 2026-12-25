#include "audio_i2c_bus.h"

#include <cstdint>

#include <driver/i2c_master.h>
#include <esp_err.h>
#include <esp_log.h>

namespace twin_a2dp_sink {

constexpr char kTag[] = "AudioI2cBus";

esp_err_t AudioI2cBusGetOrCreate(gpio_num_t sda, gpio_num_t scl,
                                 i2c_master_bus_handle_t* bus) {
  if (bus == nullptr) {
    return ESP_ERR_INVALID_ARG;
  }

  i2c_master_bus_handle_t existing = nullptr;
  if (i2c_master_get_bus_handle(kAudioI2cPort, &existing) == ESP_OK &&
      existing != nullptr) {
    *bus = existing;
    return ESP_OK;
  }

  i2c_master_bus_config_t bus_cfg = {
      .i2c_port = kAudioI2cPort,
      .sda_io_num = sda,
      .scl_io_num = scl,
      .clk_source = I2C_CLK_SRC_DEFAULT,
      .glitch_ignore_cnt = 7,
      .intr_priority = 0,
      .trans_queue_depth = 0,
      .flags =
          {
              .enable_internal_pullup = true,
              .allow_pd = false,
          },
  };
  esp_err_t err = i2c_new_master_bus(&bus_cfg, bus);
  if (err != ESP_OK) {
    ESP_LOGE(kTag, "I2C bus init failed: %s", esp_err_to_name(err));
    return err;
  }
  ESP_LOGI(kTag, "I2C bus ready, sda=%d scl=%d", sda, scl);
  return ESP_OK;
}

uint8_t AudioCodecI2cAddr8Bit(uint8_t addr) {
  if (addr <= 0x7F) {
    return static_cast<uint8_t>(addr << 1);
  }
  return addr;
}

}  // namespace twin_a2dp_sink
