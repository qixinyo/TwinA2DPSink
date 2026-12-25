#include "board.h"
#include "config.h"

#include <esp_log.h>

#define TAG "LyraTMini"

enum class BoardButtonId {
    Rec,
    Mode,
    Play,
    Set,
    VolDown,
    VolUp,
    Boot,
    Io2,
};

using BoardButtonCallback = void (*)(BoardButtonId id);

class Esp32LyratMiniBoard : public Board {
public:
    const char* GetName() const override { return BOARD_NAME; }
    const char* GetBoardType() const override { return BOARD_TYPE_NAME; }

    AudioCodecType GetAudioCodecType() const override
    {
        return static_cast<AudioCodecType>(AUDIO_CODEC_TYPE);
    }

    const BoardAudioConfig& GetAudioConfig() const override
    {
        static const BoardAudioConfig config = {
            .codec_type = AUDIO_CODEC_TYPE,
            .sample_rate = AUDIO_OUTPUT_SAMPLE_RATE,
            .i2c_sda = AUDIO_CODEC_I2C_SDA,
            .i2c_scl = AUDIO_CODEC_I2C_SCL,
            .i2s_mclk = AUDIO_I2S_GPIO_MCLK,
            .i2s_bclk = AUDIO_I2S_GPIO_BCLK,
            .i2s_ws = AUDIO_I2S_GPIO_WS,
            .i2s_dout = AUDIO_I2S_GPIO_DOUT,
            .i2s_din = AUDIO_I2S_GPIO_DIN,
            .pa_pin = AUDIO_CODEC_PA_PIN,
            .i2c_addr = AUDIO_CODEC_I2C_ADDR,
        };
        return config;
    }

    AudioCodec* GetAudioCodec() override
    {
        if (codec_ == nullptr) {
            const auto& audio = GetAudioConfig();
            AudioCodecConfig codec_config = {
                .type = audio.codec_type,
                .sample_rate = audio.sample_rate,
                .i2c_sda = audio.i2c_sda,
                .i2c_scl = audio.i2c_scl,
                .i2s_mclk = audio.i2s_mclk,
                .i2s_bclk = audio.i2s_bclk,
                .i2s_ws = audio.i2s_ws,
                .i2s_dout = audio.i2s_dout,
                .i2s_din = audio.i2s_din,
                .pa_pin = audio.pa_pin,
                .i2c_addr = audio.i2c_addr,
            };
            codec_ = audio_codec_create(codec_config);
        }
        return codec_;
    }

    void Initialize() override
    {
        Board::Initialize();
        RegisterCodec();
        RegisterButtonCallbacks();
        ESP_LOGI(TAG,
                 "pins: I2C sda=%d scl=%d, I2S mclk=%d bclk=%d ws=%d dout=%d din=%d, "
                 "PA=%d, ADC keys=%d, LED blue=%d green=%d",
                 AUDIO_CODEC_I2C_SDA,
                 AUDIO_CODEC_I2C_SCL,
                 AUDIO_I2S_GPIO_MCLK,
                 AUDIO_I2S_GPIO_BCLK,
                 AUDIO_I2S_GPIO_WS,
                 AUDIO_I2S_GPIO_DOUT,
                 AUDIO_I2S_GPIO_DIN,
                 AUDIO_CODEC_PA_PIN,
                 BUTTON_ADC_GPIO,
                 LED_BLUE_GPIO,
                 LED_GREEN_GPIO);
    }

private:
    static void OnButtonPlaceholder(BoardButtonId id)
    {
        ESP_LOGI(TAG, "button placeholder: id=%d", static_cast<int>(id));
    }

    void RegisterCodec()
    {
        AudioCodec* codec = GetAudioCodec();
        ESP_LOGI(TAG, "registered codec type=%s", audio_codec_type_name(codec->type()));
    }

    void RegisterButtonCallbacks()
    {
        // Hardware scan is deferred. The six function keys share GPIO39.
        button_callbacks_[static_cast<int>(BoardButtonId::Rec)] = OnButtonPlaceholder;
        button_callbacks_[static_cast<int>(BoardButtonId::Mode)] = OnButtonPlaceholder;
        button_callbacks_[static_cast<int>(BoardButtonId::Play)] = OnButtonPlaceholder;
        button_callbacks_[static_cast<int>(BoardButtonId::Set)] = OnButtonPlaceholder;
        button_callbacks_[static_cast<int>(BoardButtonId::VolDown)] = OnButtonPlaceholder;
        button_callbacks_[static_cast<int>(BoardButtonId::VolUp)] = OnButtonPlaceholder;
        button_callbacks_[static_cast<int>(BoardButtonId::Boot)] = OnButtonPlaceholder;
        button_callbacks_[static_cast<int>(BoardButtonId::Io2)] = OnButtonPlaceholder;
        ESP_LOGI(TAG, "button callback placeholders registered on ADC GPIO%d, Boot GPIO%d, IO2 GPIO%d",
                 BUTTON_ADC_GPIO, BUTTON_BOOT_GPIO, BUTTON_IO2_GPIO);
    }

    AudioCodec* codec_ = nullptr;
    BoardButtonCallback button_callbacks_[8] = {};
};

DECLARE_BOARD(Esp32LyratMiniBoard);
