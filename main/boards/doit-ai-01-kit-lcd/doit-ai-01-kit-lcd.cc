#include "wifi_board.h"
#include "audio/codecs/vb6824_audio_codec.h"
#include "display/lcd_display.h"
#include "application.h"
#include "button.h"
#include "config.h"

#include <wifi_station.h>
#include <esp_log.h>
#include <esp_lcd_panel_vendor.h>
#include "esp_lcd_jd9853.h"
#include <driver/spi_common.h>
#include <esp_adc/adc_oneshot.h>

#include "font_awesome_symbols.h"
#include "settings.h"

#include <wifi_configuration_ap.h>
#include <ssid_manager.h>
#include "assets/lang_config.h"

#define TAG "CustomBoard"

LV_FONT_DECLARE(font_puhui_16_4);
LV_FONT_DECLARE(font_awesome_16_4);

class CustomBoard : public WifiBoard {
private:
    Button boot_button_;
    Button volume_up_button_;
    Button volume_down_button_;
    VbAduioCodec audio_codec;
    LcdDisplay* display;
    adc_oneshot_unit_handle_t adc_handle_ = nullptr;

    void InitializeAdc() {
        adc_oneshot_unit_init_cfg_t init_config = {
            .unit_id = ADC_UNIT_1,
        };
        if (adc_oneshot_new_unit(&init_config, &adc_handle_) == ESP_OK) {
            adc_oneshot_chan_cfg_t config = {
                .atten = ADC_ATTEN_DB_12,
                .bitwidth = ADC_BITWIDTH_DEFAULT,
            };
            adc_oneshot_config_channel(adc_handle_, ADC_CHANNEL_4, &config); // GPIO 4
            adc_oneshot_config_channel(adc_handle_, ADC_CHANNEL_6, &config); // GPIO 7
        }
    }

    void InitializeButtons() {
        boot_button_.OnClick([this]() {
            if (audio_codec.InOtaMode(1) == true) {
                ESP_LOGI(TAG, "OTA mode, do not enter chat");
                return;
            }
            auto &app = Application::GetInstance();
            if (app.GetDeviceState() == kDeviceStateStarting) {
                EnterWifiConfigMode();
                return;
            }
            app.ToggleChatState();
        });

        boot_button_.OnPressRepeat([this](uint16_t count) {
            if (count >= 3 && audio_codec.InOtaMode(1) == false) {
                ResetWifiConfiguration();
            }
        });

        boot_button_.OnLongPress([this]() {
            if (esp_timer_get_time() > 20 * 1000 * 1000) {
                ResetWifiConfiguration();
                return;
            }
            audio_codec.OtaStart(0);
        });

        volume_up_button_.OnClick([this]() {
            auto codec = GetAudioCodec();
            auto volume = codec->output_volume() + 10;
            if (volume > 100) volume = 100;
            codec->SetOutputVolume(volume);
            GetDisplay()->ShowNotification("Volume: " + std::to_string(volume));
        });

        volume_up_button_.OnLongPress([this]() {
            GetAudioCodec()->SetOutputVolume(100);
            GetDisplay()->ShowNotification("Volume: 100");
        });

        volume_down_button_.OnClick([this]() {
            auto codec = GetAudioCodec();
            auto volume = codec->output_volume() - 10;
            if (volume < 0) volume = 0;
            codec->SetOutputVolume(volume);
            GetDisplay()->ShowNotification("Volume: " + std::to_string(volume));
        });

        volume_down_button_.OnLongPress([this]() {
            GetAudioCodec()->SetOutputVolume(0);
            GetDisplay()->ShowNotification("Muted");
        });
    }

    void InitializeSpi() {
        spi_bus_config_t buscfg = {};
        buscfg.mosi_io_num = DISPLAY_MOSI_PIN;
        buscfg.miso_io_num = GPIO_NUM_NC;
        buscfg.sclk_io_num = DISPLAY_CLK_PIN;
        buscfg.quadwp_io_num = GPIO_NUM_NC;
        buscfg.quadhd_io_num = GPIO_NUM_NC;
        buscfg.max_transfer_sz = DISPLAY_WIDTH * DISPLAY_HEIGHT * sizeof(uint16_t);
        ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO));
    }

    void InitializeJd9853Display() {
        esp_lcd_panel_io_handle_t panel_io = nullptr;
        esp_lcd_panel_handle_t panel = nullptr;
        esp_lcd_panel_io_spi_config_t io_config = {};

        io_config.cs_gpio_num = DISPLAY_CS_PIN;
        io_config.dc_gpio_num = DISPLAY_DC_PIN;
        io_config.spi_mode = 0;
        io_config.pclk_hz = 40 * 1000 * 1000;
        io_config.trans_queue_depth = 10;
        io_config.lcd_cmd_bits = 8;
        io_config.lcd_param_bits = 8;
        ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(SPI2_HOST, &io_config, &panel_io));

        esp_lcd_panel_dev_config_t panel_config = {};
        panel_config.reset_gpio_num = DISPLAY_RST_PIN;
        panel_config.rgb_ele_order = DISPLAY_RGB_ORDER;
        panel_config.bits_per_pixel = 16;
        ESP_ERROR_CHECK(esp_lcd_new_panel_jd9853(panel_io, &panel_config, &panel));

        esp_lcd_panel_reset(panel);
        esp_lcd_panel_init(panel);
        esp_lcd_panel_invert_color(panel, DISPLAY_INVERT_COLOR);
        esp_lcd_panel_set_gap(panel, DISPLAY_OFFSET_X, DISPLAY_OFFSET_Y);
        esp_lcd_panel_swap_xy(panel, DISPLAY_SWAP_XY);
        esp_lcd_panel_mirror(panel, DISPLAY_MIRROR_X, DISPLAY_MIRROR_Y);
        esp_lcd_panel_disp_on_off(panel, true);

        display = new SpiLcdDisplay(panel_io, panel,
                                    DISPLAY_WIDTH, DISPLAY_HEIGHT, 0, 0, DISPLAY_MIRROR_X, DISPLAY_MIRROR_Y, DISPLAY_SWAP_XY,
                                    {
                                        .text_font = &font_puhui_16_4,
                                        .icon_font = &font_awesome_16_4,
                                        .emoji_font = font_emoji_64_init(),
                                    });
    }

public:
    CustomBoard() :
        boot_button_(BOOT_BUTTON_GPIO),
        volume_up_button_(VOLUME_UP_BUTTON_GPIO),
        volume_down_button_(VOLUME_DOWN_BUTTON_GPIO),
        audio_codec(CODEC_TX_GPIO, CODEC_RX_GPIO) {
        InitializeAdc();
        InitializeButtons();
        InitializeSpi();
        InitializeJd9853Display();

        GetBacklight()->RestoreBrightness();
        GetBacklight()->SetBrightness(75);

        audio_codec.OnWakeUp([this](const std::string& command) {
            if (command == std::string(vb6824_get_wakeup_word()) || command == "jarvis" || command == "Jarvis") {
                if (Application::GetInstance().GetDeviceState() != kDeviceStateListening) {
                    Application::GetInstance().WakeWordInvoke(command);
                }
            } else if (command == "开始配网") {
                ResetWifiConfiguration();
            }
        });
    }

    virtual AudioCodec* GetAudioCodec() override {
        return &audio_codec;
    }

    virtual Display* GetDisplay() override {
        return display;
    }

    virtual Backlight* GetBacklight() override {
        if (DISPLAY_BACKLIGHT_PIN != GPIO_NUM_NC) {
            static PwmBacklight backlight(DISPLAY_BACKLIGHT_PIN, DISPLAY_BACKLIGHT_OUTPUT_INVERT);
            return &backlight;
        }
        return nullptr;
    }

    virtual bool GetBatteryLevel(int& level, bool& charging, bool& discharging) override {
        if (adc_handle_ == nullptr) {
            return false;
        }
        int r4a = 0, r4b = 0, r6a = 0, r6b = 0;
        adc_oneshot_read(adc_handle_, ADC_CHANNEL_4, &r4a);
        adc_oneshot_read(adc_handle_, ADC_CHANNEL_4, &r4b);
        adc_oneshot_read(adc_handle_, ADC_CHANNEL_6, &r6a);
        adc_oneshot_read(adc_handle_, ADC_CHANNEL_6, &r6b);

        int avg4 = (r4a + r4b) / 2;
        int avg6 = (r6a + r6b) / 2;
        int avg = (avg6 > 1500 && avg6 < 3300) ? avg6 : avg4;

        static int prev_avg = 0;
        static bool is_charging = false;

        if (prev_avg == 0) {
            prev_avg = avg;
            is_charging = (avg >= 2765);
        } else {
            int diff = avg - prev_avg;
            if (diff >= 25) {
                is_charging = true;
            } else if (diff <= -25) {
                is_charging = false;
            } else if (avg >= 2785) {
                is_charging = true;
            } else if (avg < 2730 && diff < 0) {
                is_charging = false;
            }
            prev_avg = avg;
        }

        int compensated_avg = is_charging ? (avg - 45) : avg;
        int pct = (compensated_avg - 2100) * 100 / (2740 - 2100);
        if (pct < 0) pct = 0;
        if (pct > 100) pct = 100;

        level = pct;
        charging = is_charging;
        discharging = !is_charging;
        return true;
    }
};

DECLARE_BOARD(CustomBoard);
















