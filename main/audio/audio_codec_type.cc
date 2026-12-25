#include "audio_codec_type.h"

// Maps a codec identifier to a stable display name.

namespace twin_a2dp_sink {

const char* AudioCodecTypeName(AudioCodecTypeId type) {
  switch (type) {
    case kAudioCodecTypeEs8311:
      return "ES8311";
    case kAudioCodecTypeEs8388:
      return "ES8388";
    case kAudioCodecTypeNone:
    default:
      return "NONE";
  }
}

}  // namespace twin_a2dp_sink
