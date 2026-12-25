#ifndef TWIN_A2DP_SINK_MAIN_AUDIO_AUDIO_CODEC_TYPE_H_
#define TWIN_A2DP_SINK_MAIN_AUDIO_AUDIO_CODEC_TYPE_H_

#ifdef __cplusplus
namespace twin_a2dp_sink {
extern "C" {
#endif

typedef enum {
  kAudioCodecTypeNone = 0,
  kAudioCodecTypeEs8311,
  kAudioCodecTypeEs7243,
  kAudioCodecTypeEs8374,
  kAudioCodecTypeEs8388,
  kAudioCodecTypeEs8389,
  kAudioCodecTypeNoAudioCodec,
} AudioCodecTypeId;

// Returns a stable name for the C codec identifier `type`.
const char* AudioCodecTypeName(AudioCodecTypeId type);

#ifdef __cplusplus
}  // extern "C"

enum class AudioCodecType {
  kNone = kAudioCodecTypeNone,
  kEs8311 = kAudioCodecTypeEs8311,
  kEs7243 = kAudioCodecTypeEs7243,
  kEs8374 = kAudioCodecTypeEs8374,
  kEs8388 = kAudioCodecTypeEs8388,
  kEs8389 = kAudioCodecTypeEs8389,
  kNoAudioCodec = kAudioCodecTypeNoAudioCodec,
};

// Returns a stable name for the C++ codec identifier `type`.
inline const char* AudioCodecTypeName(AudioCodecType type) {
  return AudioCodecTypeName(static_cast<AudioCodecTypeId>(type));
}
}  // namespace twin_a2dp_sink
#endif

#endif  // TWIN_A2DP_SINK_MAIN_AUDIO_AUDIO_CODEC_TYPE_H_
