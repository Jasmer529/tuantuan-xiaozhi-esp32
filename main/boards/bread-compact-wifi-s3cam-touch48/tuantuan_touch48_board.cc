#include "config.h"

#if !CONFIG_USE_DEFAULT_MESSAGE_STYLE || !CONFIG_LCD_ST7789_240X320
#error "The Tuantuan touch board requires the 240x320 LVGL eyes display"
#endif

// Reuse the exact camera, display and audio wiring of the existing S3-CAM.
// Suppress its factory so this build exports only the touch board factory.
#define TUANTUAN_TOUCH48_VARIANT
#include "../bread-compact-wifi-s3cam/compact_wifi_board_s3cam.cc"
#undef TUANTUAN_TOUCH48_VARIANT

#include "tt_touch.h"

#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

namespace {

constexpr char kTouchTag[] = "TuantuanTouch";
constexpr TickType_t kPollTicks = pdMS_TO_TICKS(20);

const char* EventName(TT_TouchEvent event) {
    switch (event) {
        case TT_TOUCH_SINGLE: return "SHORT";
        case TT_TOUCH_LONG: return "LONG";
        case TT_TOUCH_DOUBLE: return "DOUBLE";
        default: return "NONE";
    }
}

}  // namespace

class TuantuanTouch48Board final : public CompactWifiBoardS3Cam {
public:
    TuantuanTouch48Board() {
        gpio_config_t input = {};
        input.pin_bit_mask = 1ULL << TUANTUAN_TOUCH_GPIO;
        input.mode = GPIO_MODE_INPUT;
        input.pull_down_en = GPIO_PULLDOWN_ENABLE;
        ESP_ERROR_CHECK(gpio_config(&input));
        ESP_LOGI(kTouchTag, "GPIO48 input ready; status LED disabled; active level HIGH");
        if (xTaskCreate(TouchTask, "tuantuan_touch", 4096, this, 4, nullptr) != pdPASS) {
            ESP_LOGE(kTouchTag, "Failed to start touch polling task");
        }
    }

    Led* GetLed() override { return Board::GetLed(); }

private:
    static void TouchTask(void* arg) {
        auto* board = static_cast<TuantuanTouch48Board*>(arg);
        TT_Touch touch = {};
        bool last_raw = gpio_get_level(TUANTUAN_TOUCH_GPIO) != 0;
        ESP_LOGI(kTouchTag, "GPIO48 initial level=%d", last_raw);
        while (true) {
            const bool raw = gpio_get_level(TUANTUAN_TOUCH_GPIO) != 0;
            const uint32_t now_ms = static_cast<uint32_t>(esp_timer_get_time() / 1000);
            if (raw != last_raw) {
                ESP_LOGI(kTouchTag, "GPIO48 raw=%d", raw);
                last_raw = raw;
            }
            const bool was_stable = touch.stable;
            const TT_TouchEvent event = tt_touch_update(&touch, raw, now_ms);
            auto& app = Application::GetInstance();
            if (touch.stable != was_stable && app.GetDeviceState() == kDeviceStateIdle) {
                auto* display = static_cast<TuantuanDisplay*>(board->GetDisplay());
                const bool pressed = touch.stable;
                app.Schedule([display, pressed]() { display->OnTouchLevel(pressed); });
            }
            if (!TuantuanDisplay::AcceptsTouchInState(app.GetDeviceState())) {
                tt_touch_cancel(&touch);
            } else if (event != TT_TOUCH_NONE) {
                ESP_LOGI(kTouchTag, "gesture=%s", EventName(event));
                auto* display = static_cast<TuantuanDisplay*>(board->GetDisplay());
                app.Schedule([display, event]() { display->OnTouchEvent(event); });
            }
            vTaskDelay(kPollTicks);
        }
    }
};

DECLARE_BOARD(TuantuanTouch48Board);
