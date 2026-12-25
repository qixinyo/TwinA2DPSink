#include "es8388_audio_codec.h"

#include <cstdint>

#include <driver/gpio.h>
#include <driver/i2c_master.h>
#include <driver/i2s_std.h>
#include <es8388_codec.h>
#include <esp_codec_dev.h>
#include <esp_codec_dev_defaults.h>
#include <esp_err.h>
#include <esp_log.h>
#include <mutex>

#include "audio_codec.h"
#include "audio_i2c_bus.h"

namespace twin_a2dp_sink {

constexpr char kTag[] = "Es8388AudioCodec";
constexpr int kI2sPort = 0;
constexpr int kMclkMultiple = 256;
constexpr int kBitsPerSample = 16;
constexpr float kDefaultInputGainDb = 24.0f;
constexpr int kAnalogVolume0Db = 30;
constexpr int kAnalogVolumeRegs[] = {46, 47, 48, 49};

Es8388AudioCodec::Es8388AudioCodec(const AudioCodecConfig& config)
    : AudioCodec(config) {
  output_channels_ = 2;
  input_channels_ = 1;
  input_gain_ = kDefaultInputGainDb;
}

Es8388AudioCodec::~Es8388AudioCodec() { Release(); }

esp_err_t Es8388AudioCodec::Initialize() {
  std::lock_guard<std::mutex> lock(mutex_);
  if (initialized_) {
    return ESP_OK;
  }
  if (config_.sample_rate != config_.input_sample_rate) {
    ESP_LOGE(kTag, "duplex rates must match, out=%d in=%d", config_.sample_rate,
             config_.input_sample_rate);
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

  esp_err_t err = CreateDuplexChannels();
  if (err != ESP_OK) {
    Release();
    return err;
  }
  err = CreateCodecDevices();
  if (err != ESP_OK) {
    Release();
    return err;
  }

  initialized_ = true;
  ESP_LOGI(kTag, "ES8388 duplex ready, rate=%d", config_.sample_rate);
  return ESP_OK;
}

esp_err_t Es8388AudioCodec::SetOutputVolume(int volume) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (volume < 0) {
    volume = 0;
  } else if (volume > 100) {
    volume = 100;
  }
  volume_ = volume;
  if (output_dev_ != nullptr && output_open_) {
    int ret = esp_codec_dev_set_out_vol(output_dev_, volume_);
    if (ret != ESP_CODEC_DEV_OK) {
      ESP_LOGE(kTag, "set volume failed: %d", ret);
      return ESP_FAIL;
    }
  }
  return ESP_OK;
}

esp_err_t Es8388AudioCodec::SetInputGain(float gain) {
  std::lock_guard<std::mutex> lock(mutex_);
  input_gain_ = gain;
  if (input_dev_ != nullptr && input_open_) {
    int ret = esp_codec_dev_set_in_gain(input_dev_, input_gain_);
    if (ret != ESP_CODEC_DEV_OK) {
      ESP_LOGE(kTag, "set gain failed: %d", ret);
      return ESP_FAIL;
    }
  }
  return ESP_OK;
}

esp_err_t Es8388AudioCodec::EnableOutput(bool enable) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!initialized_) {
    return ESP_ERR_INVALID_STATE;
  }
  if (enable == output_enabled_) {
    return ESP_OK;
  }
  if (enable) {
    esp_err_t err = OpenOutput();
    if (err != ESP_OK) {
      return err;
    }
    SetPaEnabled(true);
  } else {
    esp_err_t err = MuteOutput();
    if (err != ESP_OK) {
      return err;
    }
    SetPaEnabled(false);
  }
  output_enabled_ = enable;
  return ESP_OK;
}

esp_err_t Es8388AudioCodec::EnableInput(bool enable) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!initialized_) {
    return ESP_ERR_INVALID_STATE;
  }
  if (enable == input_enabled_) {
    return ESP_OK;
  }
  if (enable) {
    esp_err_t err = OpenInput();
    if (err != ESP_OK) {
      return err;
    }
  } else {
    CloseInput();
  }
  input_enabled_ = enable;
  return ESP_OK;
}

esp_err_t Es8388AudioCodec::Write(const int16_t* data, int samples) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (data == nullptr || samples <= 0) {
    return ESP_ERR_INVALID_ARG;
  }
  if (!output_enabled_ || !output_open_ || output_dev_ == nullptr) {
    return ESP_ERR_INVALID_STATE;
  }
  int bytes = samples * static_cast<int>(sizeof(int16_t));
  int ret = esp_codec_dev_write(output_dev_, const_cast<int16_t*>(data), bytes);
  if (ret != ESP_CODEC_DEV_OK) {
    ESP_LOGE(kTag, "write failed: %d", ret);
    return ESP_FAIL;
  }
  return ESP_OK;
}

esp_err_t Es8388AudioCodec::Read(int16_t* dest, int samples) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (dest == nullptr || samples <= 0) {
    return ESP_ERR_INVALID_ARG;
  }
  if (!input_enabled_ || !input_open_ || input_dev_ == nullptr) {
    return ESP_ERR_INVALID_STATE;
  }
  int bytes = samples * static_cast<int>(sizeof(int16_t));
  int ret = esp_codec_dev_read(input_dev_, dest, bytes);
  if (ret != ESP_CODEC_DEV_OK) {
    ESP_LOGE(kTag, "read failed: %d", ret);
    return ESP_FAIL;
  }
  return ESP_OK;
}

esp_err_t Es8388AudioCodec::CreateDuplexChannels() {
  i2s_chan_config_t chan_cfg =
      I2S_CHANNEL_DEFAULT_CONFIG(kI2sPort, I2S_ROLE_MASTER);
  chan_cfg.auto_clear_after_cb = true;
  esp_err_t err = i2s_new_channel(&chan_cfg, &tx_handle_, &rx_handle_);
  if (err != ESP_OK) {
    ESP_LOGE(kTag, "I2S duplex create failed: %s", esp_err_to_name(err));
    return err;
  }

  i2s_std_config_t std_cfg = {
      .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(
          static_cast<uint32_t>(config_.sample_rate)),
      .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,
                                                      I2S_SLOT_MODE_STEREO),
      .gpio_cfg =
          {
              .mclk = config_.i2s_mclk,
              .bclk = config_.i2s_bclk,
              .ws = config_.i2s_ws,
              .dout = config_.i2s_dout,
              .din = config_.i2s_din,
              .invert_flags =
                  {
                      .mclk_inv = false,
                      .bclk_inv = false,
                      .ws_inv = false,
                  },
          },
  };
  err = i2s_channel_init_std_mode(tx_handle_, &std_cfg);
  if (err != ESP_OK) {
    ESP_LOGE(kTag, "I2S TX init failed: %s", esp_err_to_name(err));
    return err;
  }
  err = i2s_channel_init_std_mode(rx_handle_, &std_cfg);
  if (err != ESP_OK) {
    ESP_LOGE(kTag, "I2S RX init failed: %s", esp_err_to_name(err));
    return err;
  }
  err = i2s_channel_enable(tx_handle_);
  if (err != ESP_OK) {
    ESP_LOGE(kTag, "I2S TX enable failed: %s", esp_err_to_name(err));
    return err;
  }
  err = i2s_channel_enable(rx_handle_);
  if (err != ESP_OK) {
    ESP_LOGE(kTag, "I2S RX enable failed: %s", esp_err_to_name(err));
    return err;
  }
  return ESP_OK;
}

esp_err_t Es8388AudioCodec::CreateCodecDevices() {
  i2c_master_bus_handle_t bus = nullptr;
  esp_err_t err =
      AudioI2cBusGetOrCreate(config_.i2c_sda, config_.i2c_scl, &bus);
  if (err != ESP_OK) {
    return err;
  }

  audio_codec_i2s_cfg_t i2s_cfg = {
      .port = static_cast<uint8_t>(kI2sPort),
      .rx_handle = rx_handle_,
      .tx_handle = tx_handle_,
      .clk_src = 0,
  };
  data_if_ = audio_codec_new_i2s_data(&i2s_cfg);
  if (data_if_ == nullptr) {
    ESP_LOGE(kTag, "I2S data interface create failed");
    return ESP_FAIL;
  }

  uint8_t addr = config_.i2c_addr == 0
                     ? ES8388_CODEC_DEFAULT_ADDR
                     : AudioCodecI2cAddr8Bit(config_.i2c_addr);
  audio_codec_i2c_cfg_t i2c_cfg = {
      .port = static_cast<uint8_t>(kAudioI2cPort),
      .addr = addr,
      .bus_handle = bus,
      .clock_speed_hz = kAudioI2cFreqHz,
  };
  ctrl_if_ = audio_codec_new_i2c_ctrl(&i2c_cfg);
  gpio_if_ = audio_codec_new_gpio();
  if (ctrl_if_ == nullptr || gpio_if_ == nullptr) {
    ESP_LOGE(kTag, "ES8388 control interface create failed");
    return ESP_FAIL;
  }

  es8388_codec_cfg_t codec_cfg = {};
  codec_cfg.ctrl_if = ctrl_if_;
  codec_cfg.gpio_if = gpio_if_;
  codec_cfg.codec_mode = ESP_CODEC_DEV_WORK_MODE_BOTH;
  // ESP32 is the I2S master, so the codec stays in slave mode.
  codec_cfg.master_mode = false;
  codec_cfg.pa_pin = config_.pa_pin;
  codec_cfg.pa_reverted = false;
  codec_cfg.hw_gain.pa_voltage = 5.0;
  codec_cfg.hw_gain.codec_dac_voltage = 3.3;
  codec_if_ = es8388_codec_new(&codec_cfg);
  if (codec_if_ == nullptr) {
    ESP_LOGE(kTag, "ES8388 codec interface create failed");
    return ESP_FAIL;
  }

  esp_codec_dev_cfg_t dev_cfg = {
      .dev_type = ESP_CODEC_DEV_TYPE_OUT,
      .codec_if = codec_if_,
      .data_if = data_if_,
  };
  output_dev_ = esp_codec_dev_new(&dev_cfg);
  dev_cfg.dev_type = ESP_CODEC_DEV_TYPE_IN;
  input_dev_ = esp_codec_dev_new(&dev_cfg);
  if (output_dev_ == nullptr || input_dev_ == nullptr) {
    ESP_LOGE(kTag, "esp_codec_dev_new failed");
    return ESP_FAIL;
  }
  esp_codec_set_disable_when_closed(output_dev_, false);
  esp_codec_set_disable_when_closed(input_dev_, false);
  return ESP_OK;
}

esp_err_t Es8388AudioCodec::OpenOutput() {
  if (!output_open_) {
    esp_codec_dev_sample_info_t sample_cfg = {
        .bits_per_sample = kBitsPerSample,
        .channel = static_cast<uint8_t>(output_channels_),
        .channel_mask = 0x03,
        .sample_rate = static_cast<uint32_t>(config_.sample_rate),
        .mclk_multiple = kMclkMultiple,
    };
    int ret = esp_codec_dev_open(output_dev_, &sample_cfg);
    if (ret != ESP_CODEC_DEV_OK) {
      ESP_LOGE(kTag, "output open failed: %d", ret);
      return ESP_FAIL;
    }
    output_open_ = true;
  }

  int ret = esp_codec_dev_set_out_vol(output_dev_, volume_);
  if (ret != ESP_CODEC_DEV_OK) {
    ESP_LOGE(kTag, "set volume failed: %d", ret);
    return ESP_FAIL;
  }
  esp_err_t err = ApplyAnalogVolume();
  if (err != ESP_OK) {
    return err;
  }
  ret = esp_codec_dev_set_out_mute(output_dev_, false);
  if (ret != ESP_CODEC_DEV_OK) {
    ESP_LOGE(kTag, "unmute failed: %d", ret);
    return ESP_FAIL;
  }
  return ESP_OK;
}

esp_err_t Es8388AudioCodec::MuteOutput() {
  if (output_dev_ == nullptr || !output_open_) {
    return ESP_OK;
  }
  int ret = esp_codec_dev_set_out_mute(output_dev_, true);
  if (ret != ESP_CODEC_DEV_OK) {
    ESP_LOGE(kTag, "mute failed: %d", ret);
    return ESP_FAIL;
  }
  return ESP_OK;
}

void Es8388AudioCodec::CloseOutput() {
  if (output_dev_ != nullptr && output_open_) {
    esp_codec_dev_close(output_dev_);
    output_open_ = false;
  }
}

esp_err_t Es8388AudioCodec::OpenInput() {
  if (input_open_) {
    return ESP_OK;
  }
  esp_codec_dev_sample_info_t sample_cfg = {
      .bits_per_sample = kBitsPerSample,
      .channel = static_cast<uint8_t>(input_channels_),
      .channel_mask = 0x01,
      .sample_rate = static_cast<uint32_t>(config_.input_sample_rate),
      .mclk_multiple = kMclkMultiple,
  };
  int ret = esp_codec_dev_open(input_dev_, &sample_cfg);
  if (ret != ESP_CODEC_DEV_OK) {
    ESP_LOGE(kTag, "input open failed: %d", ret);
    return ESP_FAIL;
  }
  ret = esp_codec_dev_set_in_gain(input_dev_, input_gain_);
  if (ret != ESP_CODEC_DEV_OK) {
    ESP_LOGE(kTag, "set gain failed: %d", ret);
    esp_codec_dev_close(input_dev_);
    return ESP_FAIL;
  }
  input_open_ = true;
  return ESP_OK;
}

void Es8388AudioCodec::CloseInput() {
  if (input_dev_ != nullptr && input_open_) {
    esp_codec_dev_close(input_dev_);
    input_open_ = false;
  }
}

esp_err_t Es8388AudioCodec::ApplyAnalogVolume() {
  for (int reg : kAnalogVolumeRegs) {
    int ret = esp_codec_dev_write_reg(output_dev_, reg, kAnalogVolume0Db);
    if (ret != ESP_CODEC_DEV_OK) {
      ESP_LOGE(kTag, "analog volume reg %d failed: %d", reg, ret);
      return ESP_FAIL;
    }
  }
  return ESP_OK;
}

void Es8388AudioCodec::Release() {
  CloseOutput();
  CloseInput();
  SetPaEnabled(false);
  if (output_dev_ != nullptr) {
    esp_codec_dev_delete(output_dev_);
    output_dev_ = nullptr;
  }
  if (input_dev_ != nullptr) {
    esp_codec_dev_delete(input_dev_);
    input_dev_ = nullptr;
  }
  if (codec_if_ != nullptr) {
    audio_codec_delete_codec_if(codec_if_);
    codec_if_ = nullptr;
  }
  if (ctrl_if_ != nullptr) {
    audio_codec_delete_ctrl_if(ctrl_if_);
    ctrl_if_ = nullptr;
  }
  if (gpio_if_ != nullptr) {
    audio_codec_delete_gpio_if(gpio_if_);
    gpio_if_ = nullptr;
  }
  if (data_if_ != nullptr) {
    audio_codec_delete_data_if(data_if_);
    data_if_ = nullptr;
  }
  if (rx_handle_ != nullptr) {
    i2s_channel_disable(rx_handle_);
    i2s_del_channel(rx_handle_);
    rx_handle_ = nullptr;
  }
  if (tx_handle_ != nullptr) {
    i2s_channel_disable(tx_handle_);
    i2s_del_channel(tx_handle_);
    tx_handle_ = nullptr;
  }
  initialized_ = false;
  output_enabled_ = false;
  input_enabled_ = false;
}

void Es8388AudioCodec::SetPaEnabled(bool enable) {
  if (config_.pa_pin == GPIO_NUM_NC) {
    return;
  }
  gpio_set_level(config_.pa_pin, enable ? 1 : 0);
}

}  // namespace twin_a2dp_sink
