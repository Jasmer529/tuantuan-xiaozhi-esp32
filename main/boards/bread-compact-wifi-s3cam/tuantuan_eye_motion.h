#ifndef TUANTUAN_EYE_MOTION_H
#define TUANTUAN_EYE_MOTION_H

#include <algorithm>
#include <cstdint>

namespace tuantuan {

enum class Phase { Idle, Connecting, Listening, Waiting, Speaking };
enum class Mood { Neutral, Happy, Surprised, Soft, Curious, Wink };

struct Pose {
    int opening;
    int gaze_x;
    int gaze_y;
};

// Interpolation in thousandths. The velocity falls to zero at each endpoint.
constexpr int Ease(int progress) { return progress * progress * (3000 - 2 * progress) / 1000000; }

constexpr int Wave(uint32_t age_ms, uint32_t period_ms) {
    const int phase = static_cast<int>((age_ms % period_ms) * 2000 / period_ms);
    return Ease(phase <= 1000 ? phase : 2000 - phase);
}

constexpr int Blink(uint32_t age_ms) {
    constexpr uint32_t cycle_ms = 12100;
    const uint32_t position = age_ms % cycle_ms;
    for (const uint32_t start : {2950u, 6820u, 10560u}) {
        if (position >= start && position < start + 225) {
            const int elapsed = static_cast<int>(position - start);
            if (elapsed < 75) {
                return 1000 - Ease(elapsed * 1000 / 75);
            }
            return elapsed < 105 ? 0 : Ease((elapsed - 105) * 1000 / 120);
        }
    }
    return 1000;
}

constexpr bool IsWaiting(bool recognized, uint32_t now, uint32_t since) {
    return recognized && now - since < 6500;
}

constexpr Pose TargetPose(Phase phase, Mood mood, uint32_t age_ms) {
    Pose pose{850, 0, 0};
    switch (phase) {
        case Phase::Idle:
            pose.gaze_x = Wave(age_ms, 6800) * 12 / 10 - 600;
            pose.gaze_y = Wave(age_ms + 750, 5300) / 3 - 150;
            break;
        case Phase::Connecting:
            pose = {910, 0, -220};
            break;
        case Phase::Listening:
            pose = {1000, 0, 0};
            break;
        case Phase::Waiting:
            pose = {800, 250 + Wave(age_ms, 2350) / 2, -470};
            break;
        case Phase::Speaking:
            pose = {830 + Wave(age_ms, 620) * 140 / 1000, Wave(age_ms + 600, 2100) / 2 - 250, 0};
            break;
    }

    if (mood == Mood::Happy) {
        pose.opening = pose.opening * 76 / 100;
        pose.gaze_y -= 250;
    } else if (mood == Mood::Surprised) {
        pose.opening = std::min(1060, pose.opening + 130);
    } else if (mood == Mood::Soft) {
        pose.opening = pose.opening * 65 / 100;
        pose.gaze_y += 230;
    } else if (mood == Mood::Curious) {
        pose.gaze_x = 520;
        pose.gaze_y = -330;
    }
    return pose;
}

constexpr int Approach(int current, int target, int max_step) {
    return current + std::clamp(target - current, -max_step, max_step);
}

constexpr int Between(uint32_t age_ms, uint32_t start_ms, uint32_t end_ms, int from, int to) {
    if (age_ms <= start_ms) return from;
    if (age_ms >= end_ms) return to;
    return from + (to - from) * static_cast<int>(age_ms - start_ms) /
                      static_cast<int>(end_ms - start_ms);
}

// Touch animations follow the happy/surprised key shapes from the Tuya eyes.
constexpr int TouchSmile(uint32_t age_ms) {
    if (age_ms < 300) return 0;
    if (age_ms < 800) return Between(age_ms, 300, 800, 0, 1000);
    if (age_ms < 1900) return 1000;
    return Between(age_ms, 1900, 3200, 1000, 0);
}

constexpr int TouchHappyBlink(uint32_t age_ms) {
    if (age_ms < 150) return Between(age_ms, 0, 150, 1000, 80);
    return Between(age_ms, 150, 380, 80, 1000);
}

constexpr int TouchWide(uint32_t age_ms) {
    if (age_ms < 380) return Between(age_ms, 0, 380, 0, 1000);
    if (age_ms < 1200) return Between(age_ms, 380, 1200, 1000, 780);
    if (age_ms < 2050) return Between(age_ms, 1200, 2050, 780, 940);
    return Between(age_ms, 2050, 3200, 940, 0);
}

constexpr Pose Step(Pose current, Pose target, uint32_t dt_ms) {
    const int dt = static_cast<int>(std::min<uint32_t>(dt_ms, 65));
    return {Approach(current.opening, target.opening, dt * 4),
            Approach(current.gaze_x, target.gaze_x, dt * 5),
            Approach(current.gaze_y, target.gaze_y, dt * 5)};
}

}  // namespace tuantuan

#endif  // TUANTUAN_EYE_MOTION_H
