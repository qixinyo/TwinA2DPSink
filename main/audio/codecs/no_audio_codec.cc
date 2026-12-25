#include "no_audio_codec.h"

#include <cstdint>

#include <driver/gpio.h>
#include <esp_err.h>
#include <esp_log.h>
#include <mutex>
#include <soc/soc_caps.h>
#include <vector>

#if SOC_DAC_SUPPORTED
#include <driver/dac_continuous.h>
#endif

#include "audio_codec.h"

namespace twin_a2dp_sink {

constexpr char kTag[] = "NoAudioCodec";
constexpr int kDmaDescNum = 8;
constexpr int kDmaBufSize = 2048;
constexpr int kWriteChunkSamples = 512;
constexpr int kDefaultClkMinHz = 19600;
constexpr int kDacMidCode = 128;
constexpr gpio_num_t kDacChan0Gpio = GPIO_NUM_25;
constexpr gpio_num_t kDacChan1Gpio = GPIO_NUM_26;

NoAudioCodec::NoAudioCodec(const AudioCodecConfig& config)
    : AudioCodec(config) {
  output_channels_ = 2;
  input_channels_ = 0;
}

NoAudioCodec::~NoAudioCodec() { Release(); }

esp_err_t NoAudioCodec::Initialize() {
  std::lock_guard<std::mutex> lock(mutex_);
  if (initialized_) {
    return ESP_OK;
  }

#if !SOC_DAC_SUPPORTED
  ESP_LOGE(kTag, "internal DAC is not supported on this chip");
  return ESP_ERR_NOT_SUPPORTED;
#else
  if (config_.sample_rate <= 0) {
    ESP_LOGE(kTag, "invalid sample rate=%d", config_.sample_rate);
    return ESP_ERR_INVALID_ARG;
  }

  if (config_.pa_pin != GPIO_NUM_NC) {
    gpio_config_t pa_cfg = {};
    pa_cfg.pin_bit_mask = 1ULL << config_.pa_pin;
    pa_cfg.mode = GPIO_MODE_OUTPUT;
    esp_err_t err = gpio_config(&pa_cfg);
    if (err != ESP_OK) {
      ESP_LOGE(kTag, "PA GPIO config failed: %s", esp_err_to_name(err));
      return err;
    }
    SetPaEnabled(false);
  }

  esp_err_t err = CreateDac();
  if (err != ESP_OK) {
    Release();
    return err;
  }

  initialized_ = true;
  ESP_LOGI(kTag, "internal DAC ready, rate=%d gpio=%d/%d", config_.sample_rate,
           kDacChan0Gpio, kDacChan1Gpio);
  return ESP_OK;
#endif
}

esp_err_t NoAudioCodec::SetOutputVolume(int volume) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (volume < 0) {
    volume = 0;
  } else if (volume > 100) {
    volume = 100;
  }
  volume_ = volume;
  return ESP_OK;
}

esp_err_t NoAudioCodec::SetInputGain(float gain) {
  (void)gain;
  return ESP_ERR_NOT_SUPPORTED;
}

esp_err_t NoAudioCodec::EnableOutput(bool enable) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!initialized_) {
    return ESP_ERR_INVALID_STATE;
  }
  if (enable == output_enabled_) {
    return ESP_OK;
  }

#if !SOC_DAC_SUPPORTED
  return ESP_ERR_NOT_SUPPORTED;
#else
  if (enable) {
    if (dac_handle_ == nullptr) {
      return ESP_ERR_INVALID_STATE;
    }
    if (!dac_enabled_) {
      esp_err_t err = dac_continuous_enable(dac_handle_);
      if (err != ESP_OK) {
        ESP_LOGE(kTag, "DAC enable failed: %s", esp_err_to_name(err));
        return err;
      }
      dac_enabled_ = true;
    }
    SetPaEnabled(true);
  } else {
    SetPaEnabled(false);
    if (dac_enabled_ && dac_handle_ != nullptr) {
      esp_err_t err = dac_continuous_disable(dac_handle_);
      if (err != ESP_OK) {
        ESP_LOGE(kTag, "DAC disable failed: %s", esp_err_to_name(err));
        return err;
      }
      dac_enabled_ = false;
    }
  }
  output_enabled_ = enable;
  return ESP_OK;
#endif
}

esp_err_t NoAudioCodec::EnableInput(bool enable) {
  if (enable) {
    ESP_LOGW(kTag, "internal DAC backend does not implement capture");
    return ESP_ERR_NOT_SUPPORTED;
  }
  input_enabled_ = false;
  return ESP_OK;
}

esp_err_t NoAudioCodec::Write(const int16_t* data, int samples) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (data == nullptr || samples <= 0) {
    return ESP_ERR_INVALID_ARG;
  }
  if (!output_enabled_ || !dac_enabled_) {
    return ESP_ERR_INVALID_STATE;
  }
  if ((samples % output_channels_) != 0) {
    return ESP_ERR_INVALID_ARG;
  }

#if !SOC_DAC_SUPPORTED
  (void)data;
  return ESP_ERR_NOT_SUPPORTED;
#else
  const int frames = samples / output_channels_;
  std::vector<uint8_t> codes(static_cast<size_t>(frames));
  for (int i = 0; i < frames; ++i) {
    codes[static_cast<size_t>(i)] = ConvertFrame(data + i * output_channels_);
  }

  int offset = 0;
  while (offset < frames) {
    int chunk = frames - offset;
    if (chunk > kWriteChunkSamples) {
      chunk = kWriteChunkSamples;
    }
    size_t loaded = 0;
    esp_err_t err =
        dac_continuous_write(dac_handle_, codes.data() + offset,
                             static_cast<size_t>(chunk), &loaded, -1);
    if (err != ESP_OK) {
      ESP_LOGE(kTag, "DAC write failed: %s", esp_err_to_name(err));
      return err;
    }
    if (loaded == 0) {
      ESP_LOGE(kTag, "DAC write loaded 0 samples");
      return ESP_FAIL;
    }
    offset += static_cast<int>(loaded);
  }
  return ESP_OK;
#endif
}

esp_err_t NoAudioCodec::Read(int16_t* dest, int samples) {
  (void)dest;
  (void)samples;
  return ESP_ERR_NOT_SUPPORTED;
}

esp_err_t NoAudioCodec::CreateDac() {
#if !SOC_DAC_SUPPORTED
  return ESP_ERR_NOT_SUPPORTED;
#else
  dac_continuous_config_t cont_cfg = {};
  cont_cfg.chan_mask = DAC_CHANNEL_MASK_ALL;
  cont_cfg.desc_num = kDmaDescNum;
  cont_cfg.buf_size = kDmaBufSize;
  cont_cfg.freq_hz = static_cast<uint32_t>(config_.sample_rate);
  cont_cfg.offset = 0;
  // Default PLL starts near 19.6 kHz on ESP32. Use APLL for lower rates.
  cont_cfg.clk_src = config_.sample_rate < kDefaultClkMinHz
                         ? DAC_DIGI_CLK_SRC_APLL
                         : DAC_DIGI_CLK_SRC_DEFAULT;
  // Same mono sample on GPIO25 and GPIO26 so either pin can feed the amp.
  cont_cfg.chan_mode = DAC_CHANNEL_MODE_SIMUL;

  esp_err_t err = dac_continuous_new_channels(&cont_cfg, &dac_handle_);
  if (err != ESP_OK) {
    ESP_LOGE(kTag, "DAC channel create failed: %s", esp_err_to_name(err));
    dac_handle_ = nullptr;
    return err;
  }
  return ESP_OK;
#endif
}

void NoAudioCodec::Release() {
  SetPaEnabled(false);
#if SOC_DAC_SUPPORTED
  if (dac_handle_ != nullptr) {
    if (dac_enabled_) {
      dac_continuous_disable(dac_handle_);
      dac_enabled_ = false;
    }
    dac_continuous_del_channels(dac_handle_);
    dac_handle_ = nullptr;
  }
#endif
  initialized_ = false;
  output_enabled_ = false;
}

void NoAudioCodec::SetPaEnabled(bool enable) {
  if (config_.pa_pin == GPIO_NUM_NC) {
    return;
  }
  gpio_set_level(config_.pa_pin, enable ? 1 : 0);
}

uint8_t NoAudioCodec::ConvertFrame(const int16_t* frame) const {
  int32_t mixed = frame[0];
  if (output_channels_ > 1) {
    mixed = (static_cast<int32_t>(frame[0]) + frame[1]) / 2;
  }
  mixed = mixed * volume_ / 100;
  if (mixed > 32767) {
    mixed = 32767;
  } else if (mixed < -32768) {
    mixed = -32768;
  }
  return static_cast<uint8_t>((mixed >> 8) + kDacMidCode);
}

}  // namespace twin_a2dp_sink
