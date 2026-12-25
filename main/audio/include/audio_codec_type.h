#ifndef TWIN_A2DP_SINK_MAIN_AUDIO_INCLUDE_AUDIO_CODEC_TYPE_H_
#define TWIN_A2DP_SINK_MAIN_AUDIO_INCLUDE_AUDIO_CODEC_TYPE_H_

#ifdef __cplusplus
namespace twin_a2dp_sink {
extern "C" {
#endif

typedef enum {
  kAudioCodecTypeNone = 0,
  kAudioCodecTypeEs8311,
  kAudioCodecTypeEs8388,
} AudioCodecTypeId;

// Returns a stable name for the C codec identifier `type`.
const char* AudioCodecTypeName(AudioCodecTypeId type);

#ifdef __cplusplus
}  // extern "C"

enum class AudioCodecType {
  kNone = kAudioCodecTypeNone,
  kEs8311 = kAudioCodecTypeEs8311,
  kEs8388 = kAudioCodecTypeEs8388,
};

// Returns a stable name for the C++ codec identifier `type`.
inline const char* AudioCodecTypeName(AudioCodecType type) {
  return AudioCodecTypeName(static_cast<AudioCodecTypeId>(type));
}
}  // namespace twin_a2dp_sink
#endif

#endif  // TWIN_A2DP_SINK_MAIN_AUDIO_INCLUDE_AUDIO_CODEC_TYPE_H_
