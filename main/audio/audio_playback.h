#ifndef TWIN_A2DP_SINK_MAIN_AUDIO_AUDIO_PLAYBACK_H_
#define TWIN_A2DP_SINK_MAIN_AUDIO_AUDIO_PLAYBACK_H_

#include <cstdint>

#include <esp_err.h>

#include "audio_codec.h"

namespace twin_a2dp_sink {

// Starts the playback task bound to `codec`. The codec stays owned by the
// caller and must outlive the playback path.
esp_err_t AudioPlaybackStart(AudioCodec* codec);

// Stops the playback task and releases the ring buffer.
void AudioPlaybackStop();

// Records the PCM format of the current A2DP stream.
void AudioPlaybackSetStreamFormat(int sample_rate, int channels);

// Copies one decoded PCM packet into the playback ring buffer.
esp_err_t AudioPlaybackPushPcm(const uint8_t* data, uint32_t len);

// Drops buffered PCM after the stream stops or disconnects.
void AudioPlaybackFlush();

}  // namespace twin_a2dp_sink

#endif  // TWIN_A2DP_SINK_MAIN_AUDIO_AUDIO_PLAYBACK_H_
