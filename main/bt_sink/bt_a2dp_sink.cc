#include "bt_a2dp_sink.h"

#include <cinttypes>
#include <cstdint>

#include <esp_a2dp_api.h>
#include <esp_err.h>
#include <esp_log.h>

#include "audio_playback.h"
#include "bt_gap.h"

namespace twin_a2dp_sink {

constexpr char kTag[] = "BtA2dpSink";

namespace {

bool inited = false;
bool connected = false;
bool streaming = false;
uint32_t sample_rate = 44100;
int channel_count = 2;
uint32_t pcm_packets = 0;
uint32_t pcm_bytes = 0;
esp_a2d_conn_hdl_t conn_hdl = ESP_A2D_INVALID_CONN_HDL;

// Returns the SBC sample rate in Hz encoded by `sbc`.
int SbcSampleRate(const esp_a2d_cie_sbc_t& sbc) {
  if (sbc.samp_freq & ESP_A2D_SBC_CIE_SF_48K) {
    return 48000;
  }
  if (sbc.samp_freq & ESP_A2D_SBC_CIE_SF_44K) {
    return 44100;
  }
  if (sbc.samp_freq & ESP_A2D_SBC_CIE_SF_32K) {
    return 32000;
  }
  return 16000;
}

// Returns the PCM channel count encoded by `sbc`.
int SbcChannelCount(const esp_a2d_cie_sbc_t& sbc) {
  if (sbc.ch_mode & ESP_A2D_SBC_CIE_CH_MODE_MONO) {
    return 1;
  }
  return 2;
}

// Handles A2DP connection, audio, and codec configuration events.
void A2dpCb(esp_a2d_cb_event_t event, esp_a2d_cb_param_t* param) {
  switch (event) {
    case ESP_A2D_CONNECTION_STATE_EVT: {
      const uint8_t* bda = param->conn_stat.remote_bda;
      ESP_LOGI(kTag, "connection state=%d [%02x:%02x:%02x:%02x:%02x:%02x]",
               param->conn_stat.state, bda[0], bda[1], bda[2], bda[3], bda[4],
               bda[5]);
      if (param->conn_stat.state == ESP_A2D_CONNECTION_STATE_CONNECTED) {
        connected = true;
        conn_hdl = param->conn_stat.conn_hdl;
        BtGapSetDiscoverable(false);
      } else if (param->conn_stat.state ==
                 ESP_A2D_CONNECTION_STATE_DISCONNECTED) {
        connected = false;
        streaming = false;
        conn_hdl = ESP_A2D_INVALID_CONN_HDL;
        AudioPlaybackFlush();
        BtGapSetDiscoverable(true);
      }
      break;
    }
    case ESP_A2D_AUDIO_STATE_EVT:
      streaming = (param->audio_stat.state == ESP_A2D_AUDIO_STATE_STARTED);
      ESP_LOGI(kTag, "audio state=%d", param->audio_stat.state);
      if (streaming) {
        pcm_packets = 0;
        pcm_bytes = 0;
      } else {
        AudioPlaybackFlush();
      }
      break;
    case ESP_A2D_AUDIO_CFG_EVT:
      if (param->audio_cfg.mcc.type == ESP_A2D_MCT_SBC) {
        sample_rate = static_cast<uint32_t>(
            SbcSampleRate(param->audio_cfg.mcc.cie.sbc_info));
        channel_count = SbcChannelCount(param->audio_cfg.mcc.cie.sbc_info);
      }
      AudioPlaybackSetStreamFormat(static_cast<int>(sample_rate),
                                   channel_count);
      ESP_LOGI(kTag, "codec cfg type=%d sample_rate=%" PRIu32 " channels=%d",
               param->audio_cfg.mcc.type, sample_rate, channel_count);
      break;
    case ESP_A2D_PROF_STATE_EVT:
      ESP_LOGI(kTag, "profile %s",
               param->a2d_prof_stat.init_state == ESP_A2D_INIT_SUCCESS
                   ? "init"
                   : "deinit");
      if (param->a2d_prof_stat.init_state == ESP_A2D_INIT_SUCCESS) {
        esp_a2d_sink_get_delay_value();
      }
      break;
    case ESP_A2D_SNK_GET_DELAY_VALUE_EVT:
      esp_a2d_sink_set_delay_value(param->a2d_get_delay_value_stat.delay_value +
                                   50);
      break;
    default:
      ESP_LOGD(kTag, "A2DP event %d", event);
      break;
  }
}

// Copies decoded PCM into the playback path. The callback buffer is reused
// by the Bluetooth stack after this function returns.
void A2dpDataCb(const uint8_t* data, uint32_t len) {
  if (data == nullptr || len == 0) {
    return;
  }

  ++pcm_packets;
  pcm_bytes += len;
  esp_err_t err = AudioPlaybackPushPcm(data, len);
  if (err != ESP_OK && err != ESP_ERR_NO_MEM) {
    ESP_LOGW(kTag, "playback push failed: %s", esp_err_to_name(err));
  }
  if ((pcm_packets % 100) == 0) {
    ESP_LOGI(kTag, "PCM packets=%" PRIu32 " bytes=%" PRIu32 " rate=%" PRIu32,
             pcm_packets, pcm_bytes, sample_rate);
  }
}

}  // namespace

esp_err_t BtA2dpSinkInit(void) {
  if (inited) {
    return ESP_OK;
  }
  if (!BtGapIsStackReady()) {
    ESP_LOGE(kTag, "GAP stack is not ready");
    return ESP_ERR_INVALID_STATE;
  }

  esp_err_t err = esp_a2d_register_callback(A2dpCb);
  if (err != ESP_OK) {
    return err;
  }

  err = esp_a2d_sink_init();
  if (err != ESP_OK) {
    ESP_LOGE(kTag, "sink init failed: %s", esp_err_to_name(err));
    return err;
  }

  err = esp_a2d_sink_register_data_callback(A2dpDataCb);
  if (err != ESP_OK) {
    return err;
  }

  inited = true;
  ESP_LOGI(kTag, "A2DP Sink ready");
  return ESP_OK;
}

esp_err_t BtA2dpSinkDeinit(void) {
  if (!inited) {
    return ESP_OK;
  }
  if (connected && conn_hdl != ESP_A2D_INVALID_CONN_HDL) {
    esp_a2d_sink_disconnect_by_handle(conn_hdl);
  }
  esp_a2d_sink_deinit();
  inited = false;
  connected = false;
  streaming = false;
  AudioPlaybackFlush();
  return ESP_OK;
}

bool BtA2dpSinkIsConnected(void) { return connected; }

bool BtA2dpSinkIsStreaming(void) { return streaming; }

uint32_t BtA2dpSinkSampleRate(void) { return sample_rate; }

uint32_t BtA2dpSinkPcmPackets(void) { return pcm_packets; }

uint32_t BtA2dpSinkPcmBytes(void) { return pcm_bytes; }

}  // namespace twin_a2dp_sink
