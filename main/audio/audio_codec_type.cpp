#include "audio_codec_type.h"

const char* audio_codec_type_name(audio_codec_type_t type)
{
    switch (type) {
        case AUDIO_CODEC_TYPE_ES8311:
            return "ES8311";
        case AUDIO_CODEC_TYPE_ES8388:
            return "ES8388";
        case AUDIO_CODEC_TYPE_NONE:
        default:
            return "NONE";
    }
}
