#ifndef TWIN_A2DP_SINK_MAIN_AUDIO_AUDIO_I2C_BUS_H_
#define TWIN_A2DP_SINK_MAIN_AUDIO_AUDIO_I2C_BUS_H_

#include <cstdint>

#include <driver/gpio.h>
#include <driver/i2c_master.h>
#include <esp_err.h>

namespace twin_a2dp_sink {

inline constexpr int kAudioI2cPort = 0;
inline constexpr int kAudioI2cFreqHz = 100000;

// Returns the shared codec I2C bus, creating it on first use.
esp_err_t AudioI2cBusGetOrCreate(gpio_num_t sda, gpio_num_t scl,
                                 i2c_master_bus_handle_t* bus);

// Converts a 7-bit I2C address to the 8-bit form used by esp_codec_dev.
uint8_t AudioCodecI2cAddr8Bit(uint8_t addr);

}  // namespace twin_a2dp_sink

#endif  // TWIN_A2DP_SINK_MAIN_AUDIO_AUDIO_I2C_BUS_H_
