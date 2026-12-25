#pragma once

#include "audio_codec.h"
#include "audio_codec_type.h"
#include "board_audio_config.h"
#include "twin_target.h"

class Board {
public:
    static Board& GetInstance();

    Board(const Board&) = delete;
    Board& operator=(const Board&) = delete;

    virtual ~Board() = default;

    virtual const char* GetName() const = 0;
    virtual const char* GetBoardType() const = 0;
    virtual AudioCodecType GetAudioCodecType() const = 0;
    virtual const BoardAudioConfig& GetAudioConfig() const = 0;

    // Codec driver init is deferred; this step only records board metadata.
    virtual AudioCodec* GetAudioCodec();
    virtual void Initialize();

protected:
    Board() = default;
};

void* create_board();

#define DECLARE_BOARD(BOARD_CLASS_NAME) \
    void* create_board()                \
    {                                   \
        return new BOARD_CLASS_NAME();  \
    }
