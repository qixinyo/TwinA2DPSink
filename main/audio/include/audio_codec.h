#pragma once

#include "audio_codec_type.h"

#include <driver/gpio.h>
#include <esp_err.h>

#include <cstdint>

struct AudioCodecConfig {
    audio_codec_type_t type = AUDIO_CODEC_TYPE_NONE;
    int sample_rate = 44100;
    gpio_num_t i2c_sda = GPIO_NUM_NC;
    gpio_num_t i2c_scl = GPIO_NUM_NC;
    gpio_num_t i2s_mclk = GPIO_NUM_NC;
    gpio_num_t i2s_bclk = GPIO_NUM_NC;
    gpio_num_t i2s_ws = GPIO_NUM_NC;
    gpio_num_t i2s_dout = GPIO_NUM_NC;
    gpio_num_t i2s_din = GPIO_NUM_NC;
    gpio_num_t pa_pin = GPIO_NUM_NC;
    uint8_t i2c_addr = 0;
};

class AudioCodec {
public:
    explicit AudioCodec(const AudioCodecConfig& config);
    virtual ~AudioCodec() = default;

    AudioCodec(const AudioCodec&) = delete;
    AudioCodec& operator=(const AudioCodec&) = delete;

    audio_codec_type_t type() const { return config_.type; }
    const AudioCodecConfig& config() const { return config_; }

    virtual esp_err_t Initialize();
    virtual esp_err_t SetOutputVolume(int volume);
    virtual esp_err_t EnableOutput(bool enable);

protected:
    AudioCodecConfig config_;
    int volume_ = 70;
    bool output_enabled_ = false;
};

// Factory reserved for later codec driver implementations.
AudioCodec* audio_codec_create(const AudioCodecConfig& config);
