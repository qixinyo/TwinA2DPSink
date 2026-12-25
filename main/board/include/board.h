#ifndef TWIN_A2DP_SINK_MAIN_BOARD_INCLUDE_BOARD_H_
#define TWIN_A2DP_SINK_MAIN_BOARD_INCLUDE_BOARD_H_

#include "audio_codec.h"
#include "audio_codec_type.h"
#include "board_audio_config.h"
#include "twin_target.h"

namespace twin_a2dp_sink {

static_assert(kTwinTargetSupported, "TwinA2DPSink requires the ESP32 target.");

// Abstract board selected at build time. Owns board metadata and codec access.
class Board {
 public:
  // Returns the process-wide board instance, creating it on first use.
  static Board& GetInstance();

  Board(const Board&) = delete;
  Board& operator=(const Board&) = delete;

  virtual ~Board() = default;

  virtual const char* GetName() const = 0;
  virtual const char* GetBoardType() const = 0;
  virtual AudioCodecType GetAudioCodecType() const = 0;
  virtual const BoardAudioConfig& GetAudioConfig() const = 0;

  // Returns the board codec, or nullptr when no driver is registered.
  virtual AudioCodec* GetAudioCodec();
  // Records board metadata. Codec driver init remains deferred.
  virtual void Initialize();

 protected:
  Board() = default;
};

// Creates the board selected at build time. The caller owns the pointer.
void* CreateBoard();

}  // namespace twin_a2dp_sink

#endif  // TWIN_A2DP_SINK_MAIN_BOARD_INCLUDE_BOARD_H_
