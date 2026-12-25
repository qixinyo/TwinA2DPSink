#include "audio_codec_type.h"

// Maps a codec identifier to a stable display name.

namespace twin_a2dp_sink {

const char* AudioCodecTypeName(AudioCodecTypeId type) {
  switch (type) {
    case kAudioCodecTypeEs8311:
      return "ES8311";
    case kAudioCodecTypeEs7243:
      return "ES7243";
    case kAudioCodecTypeEs8374:
      return "ES8374";
    case kAudioCodecTypeEs8388:
      return "ES8388";
    case kAudioCodecTypeEs8389:
      return "ES8389";
    case kAudioCodecTypeNoAudioCodec:
      return "NO_AUDIO_CODEC";
    case kAudioCodecTypeNone:
    default:
      return "NONE";
  }
}

}  // namespace twin_a2dp_sink
