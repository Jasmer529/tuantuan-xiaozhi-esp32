#include "tuantuan_rhythm_game.h"

namespace {

constexpr uint32_t kReadyMs = 850;
constexpr uint32_t kDemoLeadMs = 250;
constexpr uint32_t kBeatMs = 420;
constexpr uint32_t kBlinkMs = 150;
constexpr uint32_t kAnswerMs = 5000;
constexpr uint32_t kAnswerGraceMs = 1500;
constexpr uint32_t kQuietMs = 550;

}  // namespace

void TuantuanRhythmGame::Enter(Stage stage, uint32_t now_ms) {
    stage_ = stage;
    entered_ms_ = now_ms;
    if (stage == Stage::Wait) {
        taps_ = 0;
        pressed_ = false;
    }
}

void TuantuanRhythmGame::Start(uint32_t now_ms) {
    level_ = 1;
    score_ = 0;
    taps_ = 0;
    pressed_ = false;
    Enter(Stage::Ready, now_ms);
}

void TuantuanRhythmGame::Cancel() {
    stage_ = Stage::Off;
    pressed_ = false;
}

void TuantuanRhythmGame::Exit(uint32_t now_ms) {
    if (Active()) {
        Enter(Stage::Exit, now_ms);
    }
}

void TuantuanRhythmGame::OnTouchLevel(bool pressed, uint32_t now_ms) {
    if (stage_ != Stage::Wait || pressed == pressed_) {
        return;
    }
    pressed_ = pressed;
    if (pressed) {
        if (taps_ == 0 && stage_age(now_ms) >= kAnswerMs) {
            return;
        }
        if (taps_ > 0 && now_ms - first_press_ms_ > kAnswerGraceMs) {
            return;
        }
        if (taps_ == 0) {
            first_press_ms_ = now_ms;
        }
        ++taps_;
        if (taps_ > level_) {
            Enter(Stage::Retry, now_ms);
        }
    } else {
        last_release_ms_ = now_ms;
    }
}

void TuantuanRhythmGame::FinishAnswer(uint32_t now_ms) {
    if (taps_ == level_) {
        ++score_;
        Enter(Stage::Success, now_ms);
    } else {
        Enter(Stage::Retry, now_ms);
    }
}

void TuantuanRhythmGame::Update(uint32_t now_ms) {
    const uint32_t age = stage_age(now_ms);
    switch (stage_) {
        case Stage::Off: break;
        case Stage::Ready:
            if (age >= kReadyMs) Enter(Stage::Demo, now_ms);
            break;
        case Stage::Demo:
            if (age >= kDemoLeadMs + kBeatMs * level_ + 250) Enter(Stage::Wait, now_ms);
            break;
        case Stage::Wait:
            if (taps_ == 0) {
                if (age >= kAnswerMs) Enter(Stage::Timeout, now_ms);
            } else if ((!pressed_ && now_ms - last_release_ms_ >= kQuietMs) ||
                       now_ms - first_press_ms_ >= kAnswerGraceMs) {
                FinishAnswer(now_ms);
            }
            break;
        case Stage::Success:
            if (age >= 1200) {
                if (level_ == 3) {
                    Enter(Stage::Complete, now_ms);
                } else {
                    ++level_;
                    Enter(Stage::Ready, now_ms);
                }
            }
            break;
        case Stage::Retry:
            if (age >= 1300) Enter(Stage::Demo, now_ms);
            break;
        case Stage::Timeout:
            if (age >= 1700) Cancel();
            break;
        case Stage::Complete:
            if (age >= 2300) Cancel();
            break;
        case Stage::Exit:
            if (age >= 700) Cancel();
            break;
    }
}

uint8_t TuantuanRhythmGame::demo_beat(uint32_t now_ms) const {
    if (stage_ != Stage::Demo) return 0;
    const uint32_t age = stage_age(now_ms);
    if (age < kDemoLeadMs) return 0;
    const uint32_t beat_age = age - kDemoLeadMs;
    const uint8_t beat = static_cast<uint8_t>(beat_age / kBeatMs);
    if (beat >= level_ || beat_age % kBeatMs >= kBlinkMs) return 0;
    return beat + 1;
}

uint32_t TuantuanRhythmGame::remaining_ms(uint32_t now_ms) const {
    if (stage_ != Stage::Wait) return 0;
    const uint32_t age = stage_age(now_ms);
    return age >= kAnswerMs ? 0 : kAnswerMs - age;
}

const char* TuantuanRhythmGame::StageName(Stage stage) {
    switch (stage) {
        case Stage::Off: return "off";
        case Stage::Ready: return "ready";
        case Stage::Demo: return "demo";
        case Stage::Wait: return "wait";
        case Stage::Success: return "success";
        case Stage::Retry: return "retry";
        case Stage::Timeout: return "timeout";
        case Stage::Complete: return "complete";
        case Stage::Exit: return "exit";
    }
    return "unknown";
}
