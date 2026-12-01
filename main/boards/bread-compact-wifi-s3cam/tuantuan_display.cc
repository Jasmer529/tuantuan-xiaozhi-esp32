#include "tuantuan_display.h"

#include <cstdio>
#include <cstring>

#include "application.h"
#if CONFIG_BOARD_TYPE_BREAD_COMPACT_WIFI_CAM_TOUCH48
#include <esp_log.h>
#endif

namespace {

using tuantuan::Mood;
using tuantuan::Phase;

constexpr uint32_t kMidnight = 0x101F28;
constexpr uint32_t kIris = 0x267D78;
constexpr uint32_t kPupil = 0x102C35;
#if CONFIG_BOARD_TYPE_BREAD_COMPACT_WIFI_CAM_TOUCH48
constexpr uint32_t kGameExitHoldMs = 900;
#endif

lv_obj_t* Shape(lv_obj_t* parent, uint32_t color, int radius = LV_RADIUS_CIRCLE) {
    auto* object = lv_obj_create(parent);
    lv_obj_remove_style_all(object);
    lv_obj_remove_flag(object, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(object, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(object, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(object, lv_color_hex(color), 0);
    lv_obj_set_style_radius(object, radius, 0);
    return object;
}

void SetHidden(lv_obj_t* object, bool hidden) {
    lv_obj_set_flag(object, LV_OBJ_FLAG_HIDDEN, hidden);
}

bool GetMood(const char* emotion, Mood& mood) {
    if (strcmp(emotion, "neutral") == 0) {
        mood = Mood::Neutral;
    } else if (strcmp(emotion, "happy") == 0 || strcmp(emotion, "laughing") == 0 ||
               strcmp(emotion, "funny") == 0 || strcmp(emotion, "loving") == 0 ||
               strcmp(emotion, "embarrassed") == 0) {
        mood = Mood::Happy;
    } else if (strcmp(emotion, "surprised") == 0 || strcmp(emotion, "shocked") == 0) {
        mood = Mood::Surprised;
    } else if (strcmp(emotion, "sad") == 0 || strcmp(emotion, "crying") == 0 ||
               strcmp(emotion, "sleepy") == 0 || strcmp(emotion, "relaxed") == 0) {
        mood = Mood::Soft;
    } else if (strcmp(emotion, "thinking") == 0 || strcmp(emotion, "confused") == 0) {
        mood = Mood::Curious;
    } else if (strcmp(emotion, "winking") == 0) {
        mood = Mood::Wink;
    } else {
        return false;
    }
    return true;
}

}  // namespace

TuantuanDisplay::~TuantuanDisplay() {
    DisplayLockGuard lock(this);
    if (lock && timer_ != nullptr) {
        lv_timer_delete(timer_);
    }
    // LcdDisplay owns emoji_box_ and deletes its children.
}

void TuantuanDisplay::SetupUI() {
    if (setup_ui_called_ || display_ == nullptr) {
        return;
    }
    SpiLcdDisplay::SetupUI();

    DisplayLockGuard lock(this);
    if (!lock || emoji_box_ == nullptr || emoji_label_ == nullptr || emoji_image_ == nullptr) {
        return;
    }

    // The port has already applied the saved rotation. Use logical screen dimensions.
    const int screen_width = lv_display_get_horizontal_resolution(display_);
    const int screen_height = lv_display_get_vertical_resolution(display_);
    face_width_ = screen_width * 84 / 100;
    face_height_ = screen_height * 53 / 100;
    eye_width_ = face_width_ * 29 / 100;
    eye_height_ = face_height_ * 62 / 100;
    iris_size_ = std::min(eye_width_, eye_height_) * 56 / 100;

    face_ = Shape(emoji_box_, kMidnight, face_height_ / 4);
    lv_obj_set_size(face_, face_width_, face_height_);
    lv_obj_set_style_border_width(face_, 1, 0);
    lv_obj_set_style_border_color(face_, lv_color_hex(0x26434F), 0);
    lv_obj_set_pos(face_, 0, 0);

    for (auto* eye : {&left_, &right_}) {
        eye->outline = Shape(face_, 0x9DEFE2);
        eye->iris = Shape(eye->outline, kIris);
        eye->pupil = Shape(eye->iris, kPupil);
        eye->glint = Shape(eye->iris, 0xF0FFFC);
        eye->smile = lv_line_create(face_);
        lv_obj_remove_flag(eye->smile, LV_OBJ_FLAG_CLICKABLE);
        const int smile_width = eye_width_ * 90 / 100;
        const int smile_height = eye_height_ * 42 / 100;
        for (int i = 0; i < 9; ++i) {
            const int offset = i - 4;
            eye->smile_points[i] = {static_cast<lv_value_precise_t>(i * smile_width / 8),
                                    static_cast<lv_value_precise_t>(smile_height * offset * offset / 16)};
        }
        lv_line_set_points(eye->smile, eye->smile_points, 9);
        lv_obj_set_style_line_color(eye->smile, lv_color_hex(0xDFFAFF), 0);
        lv_obj_set_style_line_width(eye->smile, std::max(4, eye_height_ / 14), 0);
        lv_obj_set_style_line_rounded(eye->smile, true, 0);
        SetHidden(eye->smile, true);
        eye->cheek = Shape(face_, 0xD2718A);
        lv_obj_set_size(eye->pupil, iris_size_ * 6 / 10, iris_size_ * 6 / 10);
        lv_obj_center(eye->pupil);
        lv_obj_set_size(eye->glint, iris_size_ / 5, iris_size_ / 5);
        lv_obj_align(eye->glint, LV_ALIGN_TOP_LEFT, iris_size_ / 5, iris_size_ / 6);
        lv_obj_set_size(eye->cheek, eye_width_ / 4, std::max(4, eye_height_ / 9));
        lv_obj_set_style_bg_opa(eye->cheek, LV_OPA_40, 0);
        SetHidden(eye->cheek, true);
    }

#if CONFIG_BOARD_TYPE_BREAD_COMPACT_WIFI_CAM_TOUCH48
    game_hud_ = lv_obj_create(lv_screen_active());
    lv_obj_remove_style_all(game_hud_);
    lv_obj_remove_flag(game_hud_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(game_hud_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(game_hud_, screen_width, screen_height);
    lv_obj_set_pos(game_hud_, 0, 0);

    game_status_ = lv_label_create(game_hud_);
    lv_obj_set_style_text_color(game_status_, lv_color_hex(0xDFFAFF), 0);
    lv_obj_set_style_text_align(game_status_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_width(game_status_, screen_width - 20);
    lv_obj_align(game_status_, LV_ALIGN_TOP_MID, 0, screen_height / 10);

    game_hint_ = lv_label_create(game_hud_);
    lv_obj_set_style_text_color(game_hint_, lv_color_hex(0xA5F2E0), 0);
    lv_obj_set_style_text_align(game_hint_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_width(game_hint_, screen_width - 20);
    lv_obj_align(game_hint_, LV_ALIGN_BOTTOM_MID, 0, -47);

    const int dot_size = std::min(18, screen_width / 14);
    for (int i = 0; i < 3; ++i) {
        game_dots_[i] = Shape(game_hud_, 0x2A4D56);
        lv_obj_set_size(game_dots_[i], dot_size, dot_size);
        lv_obj_set_pos(game_dots_[i], screen_width / 2 + (i - 1) * (dot_size + 13) - dot_size / 2,
                       screen_height - 30);
    }
    game_timer_width_ = screen_width * 64 / 100;
    auto* timer_track = Shape(game_hud_, 0x2A4D56, 4);
    lv_obj_set_size(timer_track, game_timer_width_, 4);
    lv_obj_set_pos(timer_track, (screen_width - game_timer_width_) / 2, screen_height - 8);
    game_timer_ = Shape(timer_track, 0xA5F2E0, 4);
    lv_obj_set_size(game_timer_, game_timer_width_, 4);
    SetHidden(game_hud_, true);
#endif

    SetHidden(face_, true);
    last_tick_ = phase_since_ = blink_since_ = lv_tick_get();
    timer_ = lv_timer_create(
        [](lv_timer_t* timer) {
            static_cast<TuantuanDisplay*>(lv_timer_get_user_data(timer))->Tick();
        },
        33, this);
    if (timer_ == nullptr) {
        lv_obj_delete(face_);
        face_ = nullptr;
    }
}

bool TuantuanDisplay::SetEmotion(const char* emotion) {
    if (emotion == nullptr) {
        return false;
    }
    DisplayLockGuard lock(this);
    if (!lock) {
        return false;
    }
    Mood mood;
    const auto state = Application::GetInstance().GetDeviceState();
    if (face_ != nullptr && GetMood(emotion, mood) &&
        (state == kDeviceStateIdle || state == kDeviceStateConnecting ||
         state == kDeviceStateListening || state == kDeviceStateSpeaking)) {
        use_eyes_ = true;
#if CONFIG_BOARD_TYPE_BREAD_COMPACT_WIFI_CAM_TOUCH48
        voice_mood_ = mood;
        if (!touch_mood_active_) {
            mood_ = mood;
            mood_since_ = lv_tick_get();
        }
#else
        mood_ = mood;
        mood_since_ = lv_tick_get();
#endif
        return true;
    }

    // The LVGL port uses a recursive lock. Restore the original widgets before
    // forwarding an alert, so its icon remains visible during the next refresh.
    const bool was_visible = eyes_visible_;
    ShowEyes(false);
    const bool shown = SpiLcdDisplay::SetEmotion(emotion);
    if (shown) {
        use_eyes_ = false;
    } else if (was_visible) {
        ShowEyes(true);
    }
    return shown;
}

#if CONFIG_BOARD_TYPE_BREAD_COMPACT_WIFI_CAM_TOUCH48
bool TuantuanDisplay::AcceptsTouchInState(DeviceState state) {
    return state == kDeviceStateIdle || state == kDeviceStateConnecting ||
           state == kDeviceStateListening || state == kDeviceStateSpeaking;
}

void TuantuanDisplay::OnTouchEvent(TT_TouchEvent event) {
    DisplayLockGuard lock(this);
    const auto state = Application::GetInstance().GetDeviceState();
    if (!lock || face_ == nullptr || !AcceptsTouchInState(state)) {
        return;
    }
    const uint32_t now = lv_tick_get();
    if (state == kDeviceStateIdle && rhythm_game_.Active()) {
        if (event == TT_TOUCH_LONG) rhythm_game_.Exit(now);
        return;
    }
    if (state == kDeviceStateIdle && event == TT_TOUCH_DOUBLE) {
        rhythm_game_.Start(now);
        touch_mood_active_ = false;
        mood_ = voice_mood_;
        use_eyes_ = true;
        return;
    }
    switch (event) {
        case TT_TOUCH_SINGLE: mood_ = Mood::Happy; break;
        case TT_TOUCH_LONG: mood_ = Mood::Surprised; break;
        case TT_TOUCH_DOUBLE: mood_ = Mood::Wink; break;
        default: return;
    }
    use_eyes_ = true;
    mood_since_ = lv_tick_get();
    touch_mood_active_ = true;
}

void TuantuanDisplay::OnTouchLevel(bool pressed) {
    DisplayLockGuard lock(this);
    if (lock && Application::GetInstance().GetDeviceState() == kDeviceStateIdle) {
        const uint32_t now = lv_tick_get();
        game_touch_pressed_ = pressed;
        if (pressed) game_touch_pressed_since_ = now;
        rhythm_game_.OnTouchLevel(pressed, now);
    }
}

void TuantuanDisplay::UpdateGameUi(uint32_t now) {
    if (game_hud_ == nullptr) return;
    const auto stage = rhythm_game_.stage();
    SetHidden(game_hud_, stage == TuantuanRhythmGame::Stage::Off);
    if (stage == TuantuanRhythmGame::Stage::Off) {
        shown_game_stage_ = stage;
        return;
    }

    const uint8_t level = rhythm_game_.level();
    const uint8_t score = rhythm_game_.score();
    const uint8_t taps = rhythm_game_.taps();
    if (stage != shown_game_stage_ || level != shown_game_level_ ||
        score != shown_game_score_ || taps != shown_game_taps_) {
        ESP_LOGI("TuantuanGame", "stage=%s level=%u score=%u taps=%u",
                 TuantuanRhythmGame::StageName(stage), level, score, taps);
        char status[40];
        std::snprintf(status, sizeof(status), "LEVEL %u / 3     SCORE %u", level, score);
        lv_label_set_text(game_status_, status);
        const char* hint = "";
        switch (stage) {
            case TuantuanRhythmGame::Stage::Ready: hint = "GET READY"; break;
            case TuantuanRhythmGame::Stage::Demo: hint = "WATCH"; break;
            case TuantuanRhythmGame::Stage::Wait: hint = "YOUR TURN"; break;
            case TuantuanRhythmGame::Stage::Success: hint = "GREAT!"; break;
            case TuantuanRhythmGame::Stage::Retry: hint = "TRY AGAIN"; break;
            case TuantuanRhythmGame::Stage::Timeout: hint = "TIME UP"; break;
            case TuantuanRhythmGame::Stage::Complete: hint = "YOU WIN!"; break;
            case TuantuanRhythmGame::Stage::Exit: hint = "EXIT"; break;
            case TuantuanRhythmGame::Stage::Off: break;
        }
        lv_label_set_text(game_hint_, hint);
        shown_game_stage_ = stage;
        shown_game_level_ = level;
        shown_game_score_ = score;
        shown_game_taps_ = taps;
    }

    const uint8_t demo_beat = rhythm_game_.demo_beat(now);
    for (int i = 0; i < 3; ++i) {
        SetHidden(game_dots_[i], i >= level && stage != TuantuanRhythmGame::Stage::Complete);
        const bool lit = (stage == TuantuanRhythmGame::Stage::Demo && demo_beat == i + 1) ||
                         (stage == TuantuanRhythmGame::Stage::Wait && i < taps) ||
                         ((stage == TuantuanRhythmGame::Stage::Success ||
                           stage == TuantuanRhythmGame::Stage::Complete) && i < level);
        const auto color = lv_color_hex(lit ? 0xA5F2E0 : 0x2A4D56);
        if (!lv_color_eq(lv_obj_get_style_bg_color(game_dots_[i], LV_PART_MAIN), color)) {
            lv_obj_set_style_bg_color(game_dots_[i], color, 0);
        }
    }
    SetHidden(game_timer_, stage != TuantuanRhythmGame::Stage::Wait);
    if (stage == TuantuanRhythmGame::Stage::Wait) {
        const int width = std::max(1, game_timer_width_ *
            static_cast<int>(rhythm_game_.remaining_ms(now)) / 5000);
        lv_obj_set_width(game_timer_, width);
    }
}
#endif

void TuantuanDisplay::SetChatMessage(const char* role, const char* content) {
    SpiLcdDisplay::SetChatMessage(role, content);
    if (role == nullptr || content == nullptr || content[0] == '\0' || strcmp(role, "user") != 0) {
        return;
    }

    // The existing STT handler produces this subtitle. Waiting is a visual
    // phase between recognition and speaking, without changing the audio state.
    DisplayLockGuard lock(this);
    if (lock && Application::GetInstance().GetDeviceState() == kDeviceStateListening) {
        recognized_at_ = lv_tick_get();
        waiting_ = true;
    }
}

void TuantuanDisplay::ShowEyes(bool visible) {
    if (eyes_visible_ == visible) {
        return;
    }
    eyes_visible_ = visible;
    SetHidden(face_, !visible);
    if (visible) {
        label_was_hidden_ = lv_obj_has_flag(emoji_label_, LV_OBJ_FLAG_HIDDEN);
        image_was_hidden_ = lv_obj_has_flag(emoji_image_, LV_OBJ_FLAG_HIDDEN);
        SetHidden(emoji_label_, true);
        SetHidden(emoji_image_, true);
        if (gif_controller_) {
            gif_controller_->Stop();
        }
    } else {
        SetHidden(emoji_label_, label_was_hidden_);
        SetHidden(emoji_image_, image_was_hidden_);
        if (gif_controller_ && !image_was_hidden_ && !preview_image_cached_) {
            gif_controller_->Start();
        }
    }
}

void TuantuanDisplay::Tick() {
    const uint32_t now = lv_tick_get();
    const uint32_t dt = now - last_tick_;
    last_tick_ = now;
    const auto state = Application::GetInstance().GetDeviceState();
#if CONFIG_BOARD_TYPE_BREAD_COMPACT_WIFI_CAM_TOUCH48
    if (state == kDeviceStateIdle) {
        if (rhythm_game_.Active() && rhythm_game_.stage() != TuantuanRhythmGame::Stage::Exit &&
            game_touch_pressed_ && now - game_touch_pressed_since_ >= kGameExitHoldMs) {
            rhythm_game_.Exit(now);
        }
        rhythm_game_.Update(now);
    } else if (rhythm_game_.Active()) {
        rhythm_game_.Cancel();
    }
    if (state != kDeviceStateIdle) game_touch_pressed_ = false;
    UpdateGameUi(now);
    if (!AcceptsTouchInState(state) && touch_mood_active_) {
        touch_mood_active_ = false;
        mood_ = voice_mood_;
        mood_since_ = now;
    } else if (touch_mood_active_ && now - mood_since_ >=
                (mood_ == Mood::Happy || mood_ == Mood::Surprised ? 3200u : 1600u)) {
        touch_mood_active_ = false;
        mood_ = voice_mood_;
        mood_since_ = now;
    }
#endif
    waiting_ = state == kDeviceStateListening && tuantuan::IsWaiting(waiting_, now, recognized_at_);

    Phase next_phase;
    switch (state) {
        case kDeviceStateIdle:
            next_phase = Phase::Idle;
            break;
        case kDeviceStateConnecting:
            next_phase = Phase::Connecting;
            break;
        case kDeviceStateListening:
            next_phase = waiting_ ? Phase::Waiting : Phase::Listening;
            break;
        case kDeviceStateSpeaking:
            next_phase = Phase::Speaking;
            break;
        default:
            ShowEyes(false);
            return;
    }

    if (!use_eyes_) {
        ShowEyes(false);
        return;
    }
    if (preview_image_cached_) {
        return;  // LcdDisplay hides emoji_box_ for the duration of a camera preview.
    }
    if (!eyes_visible_ || next_phase != phase_) {
        phase_ = next_phase;
        phase_since_ = blink_since_ = now;
    }
    ShowEyes(true);
    auto target = tuantuan::TargetPose(phase_, mood_, now - phase_since_);
#if CONFIG_BOARD_TYPE_BREAD_COMPACT_WIFI_CAM_TOUCH48
    if (touch_mood_active_ && (mood_ == Mood::Happy || mood_ == Mood::Surprised)) {
        target.gaze_x = 0;
        target.gaze_y = 0;
    }
    const auto game_stage = rhythm_game_.stage();
    if (game_stage != TuantuanRhythmGame::Stage::Off) {
        target.gaze_x = game_stage == TuantuanRhythmGame::Stage::Retry ? 420 : 0;
        target.gaze_y = 0;
        if (game_stage == TuantuanRhythmGame::Stage::Wait) target.opening = 870;
        if (game_stage == TuantuanRhythmGame::Stage::Success ||
            game_stage == TuantuanRhythmGame::Stage::Complete) target.opening = 760;
    }
#endif
    pose_ = tuantuan::Step(pose_, target, dt);

    const uint32_t mood_age = now - mood_since_;
    int smile = 0;
    int wide = 0;
    int touch_blink = 1000;
#if CONFIG_BOARD_TYPE_BREAD_COMPACT_WIFI_CAM_TOUCH48
    if (touch_mood_active_ && mood_ == Mood::Happy) {
        smile = tuantuan::TouchSmile(mood_age);
        touch_blink = tuantuan::TouchHappyBlink(mood_age);
    } else if (touch_mood_active_ && mood_ == Mood::Surprised) {
        wide = tuantuan::TouchWide(mood_age);
    }
    if (game_stage == TuantuanRhythmGame::Stage::Success ||
        game_stage == TuantuanRhythmGame::Stage::Complete) {
        smile = std::min<uint32_t>(1000, rhythm_game_.stage_age(now) * 5);
    }
#endif
    const int blink = wide > 0 ? 1000 : tuantuan::Blink(now - blink_since_);
    int opening = (pose_.opening + wide * 200 / 1000) * blink * touch_blink / 1000000;
#if CONFIG_BOARD_TYPE_BREAD_COMPACT_WIFI_CAM_TOUCH48
    if (game_stage == TuantuanRhythmGame::Stage::Demo && rhythm_game_.demo_beat(now) != 0) {
        opening = std::max(20, opening / 12);
    }
#endif
    const int eye_width = eye_width_ + eye_width_ * 38 * wide / 100000;

    uint32_t color = wide > 0                     ? 0xF5FEFF
                           : phase_ == Phase::Waiting    ? 0xB8BBF4
                           : phase_ == Phase::Speaking ? 0x80E9DE
                                                       : 0xA5F2E0;
    bool blush = mood_ == Mood::Happy;
#if CONFIG_BOARD_TYPE_BREAD_COMPACT_WIFI_CAM_TOUCH48
    if (touch_mood_active_) {
        blush = blush && smile > 200;
    }
    if (game_stage != TuantuanRhythmGame::Stage::Off) {
        color = game_stage == TuantuanRhythmGame::Stage::Retry ? 0xF2C99E : 0xDFFAFF;
        blush = game_stage == TuantuanRhythmGame::Stage::Success ||
                game_stage == TuantuanRhythmGame::Stage::Complete;
    }
#endif
    DrawEye(left_, face_width_ * 28 / 100, opening, pose_.gaze_x, pose_.gaze_y, color,
            eye_width, smile, blush);
    const int wink = mood_ == Mood::Wink && mood_age < 600 ? tuantuan::Wave(mood_age, 600) : 0;
    const int right_opening = opening * (1000 - wink) / 1000;
    DrawEye(right_, face_width_ * 72 / 100, right_opening, pose_.gaze_x, pose_.gaze_y, color,
            eye_width, smile, blush);
}

void TuantuanDisplay::DrawEye(Eye& eye, int x, int opening, int gaze_x, int gaze_y, uint32_t color,
                              int width, int smile, bool blush) {
    const int height = std::max(4, eye_height_ * opening / 1000);
    const int center_y = face_height_ * 46 / 100;
    lv_obj_set_size(eye.outline, width, height);
    lv_obj_set_pos(eye.outline, x - width / 2, center_y - height / 2);
    SetHidden(eye.outline, smile >= 500);
    const int smile_width = eye_width_ * 90 / 100;
    const int smile_height = eye_height_ * 42 / 100;
    lv_obj_set_pos(eye.smile, x - smile_width / 2, center_y - smile_height / 2);
    lv_obj_set_style_line_opa(eye.smile, static_cast<lv_opa_t>(LV_OPA_COVER * smile / 1000), 0);
    SetHidden(eye.smile, smile == 0);
    if (!lv_color_eq(lv_obj_get_style_bg_color(eye.outline, LV_PART_MAIN), lv_color_hex(color))) {
        lv_obj_set_style_bg_color(eye.outline, lv_color_hex(color), 0);
    }

    const int iris_size = iris_size_ * width / eye_width_;
    const int travel_x = (width - iris_size) * 32 / 100;
    const int travel_y = (height - iris_size) * 35 / 100;
    const bool iris_visible = height > iris_size + 3 && smile < 900;
    SetHidden(eye.iris, !iris_visible);
    if (iris_visible) {
        lv_obj_set_size(eye.iris, iris_size, iris_size);
        lv_obj_set_pos(eye.iris, (width - iris_size) / 2 + travel_x * gaze_x / 1000,
                       (height - iris_size) / 2 + travel_y * gaze_y / 1000);
        lv_obj_set_size(eye.pupil, iris_size * 6 / 10, iris_size * 6 / 10);
        lv_obj_center(eye.pupil);
        lv_obj_set_size(eye.glint, iris_size / 5, iris_size / 5);
        lv_obj_align(eye.glint, LV_ALIGN_TOP_LEFT, iris_size / 5, iris_size / 6);
    }
    lv_obj_set_pos(eye.cheek, x - eye_width_ / 8, face_height_ * 72 / 100);
    SetHidden(eye.cheek, !blush);
}
