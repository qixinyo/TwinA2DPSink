#pragma once

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    AUDIO_CODEC_TYPE_NONE = 0,
    AUDIO_CODEC_TYPE_ES8311,
    AUDIO_CODEC_TYPE_ES8388,
} audio_codec_type_t;

const char* audio_codec_type_name(audio_codec_type_t type);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
enum class AudioCodecType {
    None = AUDIO_CODEC_TYPE_NONE,
    Es8311 = AUDIO_CODEC_TYPE_ES8311,
    Es8388 = AUDIO_CODEC_TYPE_ES8388,
};

inline const char* AudioCodecTypeName(AudioCodecType type)
{
    return audio_codec_type_name(static_cast<audio_codec_type_t>(type));
}
#endif
