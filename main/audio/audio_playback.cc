#include "audio_playback.h"

#include <cinttypes>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

#include <atomic>
#include <esp_err.h>
#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/ringbuf.h>
#include <freertos/task.h>

#include "audio_codec.h"

namespace twin_a2dp_sink {
namespace {

constexpr char kTag[] = "AudioPlayback";
constexpr int kRingBufferBytes = 16 * 1024;
constexpr int kReceiveBytes = 1024;
constexpr int kTaskStackBytes = 8192;
constexpr int kTaskPriority = 12;
constexpr int kResampleLogInterval = 50;
constexpr int kReceiveTimeoutMs = 20;
constexpr int kMaxOutputSamples = 8192;
constexpr int kMaxCarryBytes = 4;
constexpr int kMaxInputSamples = (kReceiveBytes + kMaxCarryBytes) / 2;

AudioCodec* codec = nullptr;
RingbufHandle_t ring_buffer = nullptr;
TaskHandle_t playback_task = nullptr;
std::atomic<bool> running{false};
std::atomic<bool> flush_requested{false};
std::atomic<int> stream_sample_rate{44100};
std::atomic<int> stream_channels{2};
std::atomic<uint32_t> format_generation{0};
bool warned_unsupported = false;
uint32_t convert_chunks = 0;
uint32_t convert_in_frames = 0;
uint32_t convert_out_samples = 0;
uint32_t written_samples = 0;

// Converts stream PCM into the sample rate and channel count expected by
// the bound codec.
class PcmConverter {
 public:
  void Reset() {
    phase_ = 0.0;
    have_last_frame_ = false;
    last_left_ = 0;
    last_right_ = 0;
  }

  // Converts `frames` interleaved input frames into codec PCM.
  // Returns the number of output samples written to `output`.
  int Convert(const int16_t* input, int frames, int input_channels,
              int input_rate, int output_channels, int output_rate,
              int16_t* output, int output_capacity) {
    if (input == nullptr || output == nullptr || frames <= 0 ||
        input_channels <= 0 || output_channels <= 0 || input_rate <= 0 ||
        output_rate <= 0) {
      return 0;
    }

    int produced = 0;
    if (input_rate == output_rate) {
      for (int i = 0; i < frames; ++i) {
        if (produced + output_channels > output_capacity) {
          break;
        }
        WriteFrame(FrameLeft(input, i, input_channels),
                   FrameRight(input, i, input_channels), output_channels,
                   output, &produced);
      }
      Reset();
      return produced;
    }

    const double step =
        static_cast<double>(input_rate) / static_cast<double>(output_rate);
    while (produced + output_channels <= output_capacity) {
      const int index = static_cast<int>(std::floor(phase_));
      if (index + 1 >= frames) {
        break;
      }
      const double frac = phase_ - static_cast<double>(index);
      int16_t left0 = 0;
      int16_t right0 = 0;
      int16_t left1 = 0;
      int16_t right1 = 0;
      SampleAt(input, frames, input_channels, index, &left0, &right0);
      SampleAt(input, frames, input_channels, index + 1, &left1, &right1);
      WriteFrame(Lerp(left0, left1, frac), Lerp(right0, right1, frac),
                 output_channels, output, &produced);
      phase_ += step;
    }

    last_left_ = FrameLeft(input, frames - 1, input_channels);
    last_right_ = FrameRight(input, frames - 1, input_channels);
    have_last_frame_ = true;
    phase_ -= static_cast<double>(frames);
    return produced;
  }

 private:
  static int16_t FrameLeft(const int16_t* input, int frame, int channels) {
    if (channels == 1) {
      return input[frame];
    }
    return input[frame * channels];
  }

  static int16_t FrameRight(const int16_t* input, int frame, int channels) {
    if (channels == 1) {
      return input[frame];
    }
    return input[frame * channels + 1];
  }

  static int16_t Lerp(int16_t start, int16_t end, double frac) {
    const double mixed =
        static_cast<double>(start) +
        (static_cast<double>(end) - static_cast<double>(start)) * frac;
    if (mixed > 32767.0) {
      return 32767;
    }
    if (mixed < -32768.0) {
      return -32768;
    }
    return static_cast<int16_t>(mixed);
  }

  void SampleAt(const int16_t* input, int frames, int channels, int index,
                int16_t* left, int16_t* right) const {
    if (index < 0) {
      *left = have_last_frame_ ? last_left_ : FrameLeft(input, 0, channels);
      *right = have_last_frame_ ? last_right_ : FrameRight(input, 0, channels);
      return;
    }
    if (index >= frames) {
      index = frames - 1;
    }
    *left = FrameLeft(input, index, channels);
    *right = FrameRight(input, index, channels);
  }

  static void WriteFrame(int16_t left, int16_t right, int output_channels,
                         int16_t* output, int* produced) {
    if (output_channels == 1) {
      output[*produced] = static_cast<int16_t>(
          (static_cast<int32_t>(left) + static_cast<int32_t>(right)) / 2);
      *produced += 1;
      return;
    }
    output[*produced] = left;
    output[*produced + 1] = right;
    *produced += 2;
  }

  double phase_ = 0.0;
  bool have_last_frame_ = false;
  int16_t last_left_ = 0;
  int16_t last_right_ = 0;
};

PcmConverter converter;
int16_t output_buffer[kMaxOutputSamples];
int16_t input_buffer[kMaxInputSamples];
uint8_t carry_bytes[kMaxCarryBytes];
int carry_size = 0;
uint32_t seen_format_generation = 0;
uint8_t pending_bytes[kReceiveBytes + kMaxCarryBytes];

void ResetStreamState() {
  converter.Reset();
  carry_size = 0;
  warned_unsupported = false;
  convert_chunks = 0;
  convert_in_frames = 0;
  convert_out_samples = 0;
  written_samples = 0;
}

void DrainRingBuffer() {
  if (ring_buffer == nullptr) {
    return;
  }
  size_t item_size = 0;
  void* item = nullptr;
  while ((item = xRingbufferReceiveUpTo(ring_buffer, &item_size, 0,
                                        kReceiveBytes)) != nullptr) {
    vRingbufferReturnItem(ring_buffer, item);
  }
}

bool CodecCanPlay() {
  return codec != nullptr && codec->OutputChannels() > 0 &&
         codec->OutputSampleRate() > 0;
}

esp_err_t EnsureOutputEnabled() {
  if (codec == nullptr) {
    return ESP_ERR_INVALID_STATE;
  }
  if (codec->OutputEnabled()) {
    return ESP_OK;
  }
  return codec->EnableOutput(true);
}

void WriteConverted(const uint8_t* data, int bytes) {
  if (!CodecCanPlay()) {
    if (!warned_unsupported) {
      ESP_LOGW(kTag, "codec does not support playback");
      warned_unsupported = true;
    }
    return;
  }

  const int input_channels = stream_channels.load();
  const int input_rate = stream_sample_rate.load();
  const int frame_bytes = input_channels * static_cast<int>(sizeof(int16_t));
  if (frame_bytes <= 0 || bytes < frame_bytes) {
    return;
  }

  const int frames = bytes / frame_bytes;
  const int output_rate = codec->OutputSampleRate();
  const int output_channels = codec->OutputChannels();
  const int max_frames = kMaxInputSamples / input_channels;
  if (max_frames <= 0) {
    return;
  }

  int frame_offset = 0;
  while (frame_offset < frames) {
    int chunk_frames = frames - frame_offset;
    if (chunk_frames > max_frames) {
      chunk_frames = max_frames;
    }
    const int chunk_bytes = chunk_frames * frame_bytes;
    std::memcpy(input_buffer, data + frame_offset * frame_bytes,
                static_cast<size_t>(chunk_bytes));
    const int produced = converter.Convert(
        input_buffer, chunk_frames, input_channels, input_rate, output_channels,
        output_rate, output_buffer, kMaxOutputSamples);
    if (produced <= 0) {
      if (chunk_frames >= 2 || input_rate == output_rate) {
        ESP_LOGW(kTag, "convert produced no samples, rate=%d frames=%d",
                 input_rate, chunk_frames);
      }
      frame_offset += chunk_frames;
      continue;
    }

    esp_err_t err = EnsureOutputEnabled();
    if (err != ESP_OK) {
      ESP_LOGE(kTag, "enable output failed: %s", esp_err_to_name(err));
      return;
    }
    err = codec->Write(output_buffer, produced);
    if (err != ESP_OK) {
      ESP_LOGE(kTag, "codec write failed: %s", esp_err_to_name(err));
      return;
    }
    ++convert_chunks;
    convert_in_frames += static_cast<uint32_t>(chunk_frames);
    convert_out_samples += static_cast<uint32_t>(produced);
    written_samples += static_cast<uint32_t>(produced);
    if (convert_chunks == 1 || (convert_chunks % kResampleLogInterval) == 0) {
      ESP_LOGI(kTag,
               "playback %d -> %d chunks=%" PRIu32 " in_frames=%" PRIu32
               " out_samples=%" PRIu32 " written=%" PRIu32 " last=%d",
               input_rate, output_rate, convert_chunks, convert_in_frames,
               convert_out_samples, written_samples, produced);
    }
    frame_offset += chunk_frames;
  }
}

void PlaybackTask(void* /*arg*/) {
  while (running.load()) {
    if (flush_requested.exchange(false)) {
      DrainRingBuffer();
      ResetStreamState();
    }
    const uint32_t generation = format_generation.load();
    if (generation != seen_format_generation) {
      seen_format_generation = generation;
      ResetStreamState();
      const int stream_rate = stream_sample_rate.load();
      const int codec_rate = codec != nullptr ? codec->OutputSampleRate() : 0;
      if (stream_rate != codec_rate) {
        ESP_LOGI(kTag, "resample enabled, stream=%d codec=%d", stream_rate,
                 codec_rate);
      } else {
        ESP_LOGI(kTag, "resample bypassed, rate=%d", stream_rate);
      }
    }

    size_t item_size = 0;
    void* item =
        xRingbufferReceiveUpTo(ring_buffer, &item_size,
                               pdMS_TO_TICKS(kReceiveTimeoutMs), kReceiveBytes);
    if (item == nullptr || item_size == 0) {
      continue;
    }

    const uint8_t* received = static_cast<const uint8_t*>(item);
    int pending_size = carry_size;
    if (carry_size > 0) {
      std::memcpy(pending_bytes, carry_bytes, static_cast<size_t>(carry_size));
    }
    std::memcpy(pending_bytes + pending_size, received, item_size);
    pending_size += static_cast<int>(item_size);
    vRingbufferReturnItem(ring_buffer, item);

    const int input_channels = stream_channels.load();
    const int frame_bytes = input_channels * static_cast<int>(sizeof(int16_t));
    if (frame_bytes <= 0) {
      carry_size = 0;
      continue;
    }
    const int aligned = pending_size - (pending_size % frame_bytes);
    if (aligned > 0) {
      WriteConverted(pending_bytes, aligned);
    }
    carry_size = pending_size - aligned;
    if (carry_size > 0 && carry_size <= kMaxCarryBytes) {
      std::memcpy(carry_bytes, pending_bytes + aligned,
                  static_cast<size_t>(carry_size));
    } else {
      carry_size = 0;
    }
  }
  playback_task = nullptr;
  vTaskDelete(nullptr);
}

}  // namespace

esp_err_t AudioPlaybackStart(AudioCodec* playback_codec) {
  if (playback_codec == nullptr) {
    return ESP_ERR_INVALID_ARG;
  }
  if (running.load()) {
    codec = playback_codec;
    return ESP_OK;
  }

  codec = playback_codec;
  ResetStreamState();
  seen_format_generation = format_generation.load();
  ring_buffer = xRingbufferCreate(kRingBufferBytes, RINGBUF_TYPE_BYTEBUF);
  if (ring_buffer == nullptr) {
    ESP_LOGE(kTag, "ring buffer create failed");
    codec = nullptr;
    return ESP_ERR_NO_MEM;
  }

  running.store(true);
  const BaseType_t created =
      xTaskCreate(PlaybackTask, "audio_playback", kTaskStackBytes, nullptr,
                  kTaskPriority, &playback_task);
  if (created != pdPASS) {
    ESP_LOGE(kTag, "playback task create failed");
    running.store(false);
    vRingbufferDelete(ring_buffer);
    ring_buffer = nullptr;
    codec = nullptr;
    return ESP_ERR_NO_MEM;
  }

  ESP_LOGI(kTag, "playback ready, codec_rate=%d codec_channels=%d",
           codec->OutputSampleRate(), codec->OutputChannels());
  return ESP_OK;
}

void AudioPlaybackStop() {
  if (!running.load()) {
    return;
  }
  running.store(false);
  flush_requested.store(true);
  for (int i = 0; i < 50 && playback_task != nullptr; ++i) {
    vTaskDelay(pdMS_TO_TICKS(10));
  }
  if (ring_buffer != nullptr) {
    vRingbufferDelete(ring_buffer);
    ring_buffer = nullptr;
  }
  codec = nullptr;
  ResetStreamState();
}

void AudioPlaybackSetStreamFormat(int sample_rate, int channels) {
  if (sample_rate <= 0) {
    sample_rate = 44100;
  }
  if (channels != 1 && channels != 2) {
    channels = 2;
  }
  const int previous_rate = stream_sample_rate.exchange(sample_rate);
  const int previous_channels = stream_channels.exchange(channels);
  if (previous_rate != sample_rate || previous_channels != channels) {
    format_generation.fetch_add(1);
    ESP_LOGI(kTag, "stream format rate=%d channels=%d", sample_rate, channels);
  }
}

esp_err_t AudioPlaybackPushPcm(const uint8_t* data, uint32_t len) {
  if (!running.load() || ring_buffer == nullptr) {
    return ESP_ERR_INVALID_STATE;
  }
  if (data == nullptr || len == 0) {
    return ESP_ERR_INVALID_ARG;
  }
  if (xRingbufferSend(ring_buffer, data, len, 0) != pdTRUE) {
    ESP_LOGW(kTag, "ring buffer full, drop %" PRIu32 " bytes", len);
    return ESP_ERR_NO_MEM;
  }
  return ESP_OK;
}

void AudioPlaybackFlush() { flush_requested.store(true); }

}  // namespace twin_a2dp_sink
