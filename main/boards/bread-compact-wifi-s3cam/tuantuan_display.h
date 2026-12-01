#ifndef TUANTUAN_DISPLAY_H
#define TUANTUAN_DISPLAY_H

#include "device_state.h"
#include "display/lcd_display.h"
#include "tuantuan_eye_motion.h"
#if CONFIG_BOARD_TYPE_BREAD_COMPACT_WIFI_CAM_TOUCH48
#include "../bread-compact-wifi-s3cam-touch48/tt_touch.h"
#include "../bread-compact-wifi-s3cam-touch48/tuantuan_rhythm_game.h"
#endif

class TuantuanDisplay final : public SpiLcdDisplay {
public:
    using SpiLcdDisplay::SpiLcdDisplay;
    ~TuantuanDisplay() override;

    void SetupUI() override;
    bool SetEmotion(const char* emotion) override;
    void SetChatMessage(const char* role, const char* content) override;
#if CONFIG_BOARD_TYPE_BREAD_COMPACT_WIFI_CAM_TOUCH48
    static bool AcceptsTouchInState(DeviceState state);
    void OnTouchEvent(TT_TouchEvent event);
    void OnTouchLevel(bool pressed);
#endif

private:
    struct Eye {
        lv_obj_t* outline = nullptr;
        lv_obj_t* iris = nullptr;
        lv_obj_t* pupil = nullptr;
        lv_obj_t* glint = nullptr;
        lv_obj_t* smile = nullptr;
        lv_point_precise_t smile_points[9] = {};
        lv_obj_t* cheek = nullptr;
    };

    void Tick();
    void ShowEyes(bool visible);
    void DrawEye(Eye& eye, int x, int opening, int gaze_x, int gaze_y, uint32_t color,
                 int width, int smile, bool blush);
#if CONFIG_BOARD_TYPE_BREAD_COMPACT_WIFI_CAM_TOUCH48
    void UpdateGameUi(uint32_t now);
#endif

    lv_obj_t* face_ = nullptr;
    lv_timer_t* timer_ = nullptr;
    Eye left_;
    Eye right_;

    int face_width_ = 0;
    int face_height_ = 0;
    int eye_width_ = 0;
    int eye_height_ = 0;
    int iris_size_ = 0;

    bool use_eyes_ = true;
    bool eyes_visible_ = false;
    bool label_was_hidden_ = false;
    bool image_was_hidden_ = true;
    bool waiting_ = false;
    uint32_t recognized_at_ = 0;
    uint32_t phase_since_ = 0;
    uint32_t mood_since_ = 0;
    uint32_t blink_since_ = 0;
    uint32_t last_tick_ = 0;
#if CONFIG_BOARD_TYPE_BREAD_COMPACT_WIFI_CAM_TOUCH48
    bool touch_mood_active_ = false;
    tuantuan::Mood voice_mood_ = tuantuan::Mood::Neutral;
    TuantuanRhythmGame rhythm_game_;
    TuantuanRhythmGame::Stage shown_game_stage_ = TuantuanRhythmGame::Stage::Off;
    uint8_t shown_game_level_ = 0;
    uint8_t shown_game_score_ = 0;
    uint8_t shown_game_taps_ = 0;
    bool game_touch_pressed_ = false;
    uint32_t game_touch_pressed_since_ = 0;
    lv_obj_t* game_hud_ = nullptr;
    lv_obj_t* game_status_ = nullptr;
    lv_obj_t* game_hint_ = nullptr;
    lv_obj_t* game_dots_[3] = {};
    lv_obj_t* game_timer_ = nullptr;
    int game_timer_width_ = 0;
#endif

    tuantuan::Phase phase_ = tuantuan::Phase::Idle;
    tuantuan::Mood mood_ = tuantuan::Mood::Neutral;
    tuantuan::Pose pose_{850, 0, 0};
};

#endif  // TUANTUAN_DISPLAY_H
