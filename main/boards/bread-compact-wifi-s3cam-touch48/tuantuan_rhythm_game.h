#ifndef TUANTUAN_RHYTHM_GAME_H
#define TUANTUAN_RHYTHM_GAME_H

#include <cstdint>

class TuantuanRhythmGame {
public:
    enum class Stage { Off, Ready, Demo, Wait, Success, Retry, Timeout, Complete, Exit };

    void Start(uint32_t now_ms);
    void Cancel();
    void Exit(uint32_t now_ms);
    void OnTouchLevel(bool pressed, uint32_t now_ms);
    void Update(uint32_t now_ms);

    bool Active() const { return stage_ != Stage::Off; }
    Stage stage() const { return stage_; }
    uint8_t level() const { return level_; }
    uint8_t score() const { return score_; }
    uint8_t taps() const { return taps_; }
    uint32_t stage_age(uint32_t now_ms) const { return now_ms - entered_ms_; }
    uint8_t demo_beat(uint32_t now_ms) const;
    uint32_t remaining_ms(uint32_t now_ms) const;
    static const char* StageName(Stage stage);

private:
    void Enter(Stage stage, uint32_t now_ms);
    void FinishAnswer(uint32_t now_ms);

    Stage stage_ = Stage::Off;
    uint32_t entered_ms_ = 0;
    uint32_t first_press_ms_ = 0;
    uint32_t last_release_ms_ = 0;
    uint8_t level_ = 1;
    uint8_t score_ = 0;
    uint8_t taps_ = 0;
    bool pressed_ = false;
};

#endif
