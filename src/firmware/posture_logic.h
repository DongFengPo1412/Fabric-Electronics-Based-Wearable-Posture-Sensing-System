#pragma once
#include <stdint.h>
#include <math.h>

namespace Posture {
constexpr float kPitchThreshold = 30.0f;
constexpr float kRollThreshold = 35.0f;
inline bool IsAbnormal(float pitch, float roll) {
    return isfinite(pitch) && isfinite(roll) &&
           (fabsf(pitch) > kPitchThreshold || fabsf(roll) > kRollThreshold);
}

// Give short periods of low acceleration time to recover without resetting the IMU.
constexpr uint32_t kImuRetryMs = 2000;
class InvalidSamples {
    bool active_ = false;
    uint32_t since_ = 0;
public:
    void Reset() { active_ = false; }

    bool RetryDue(uint32_t now, bool valid) {
        if (valid) {
            Reset();
        } else if (!active_) {
            active_ = true;
            since_ = now;
        } else if (uint32_t(now - since_) >= kImuRetryMs) {
            Reset();
            return true;
        }
        return false;
    }
};

// GPIO2 is active low. Invalid samples keep the indicator off rather than
// presenting an old sample as a normal posture. Intervals are nominal targets.
class Feedback {
    int intensity_ = 0, step_ = 5;
    uint32_t last_ = 0;
    bool started_ = false;
public:
    int Update(uint32_t now, bool abnormal, bool valid) {
        if (!valid) {
            started_ = false; intensity_ = 0; last_ = now;
            return 1023;
        }
        if (!started_) {
            started_ = true;
            intensity_ = 0; step_ = 5; last_ = now;
            return 1023;
        }
        // Keep the last output and timer across valid threshold crossings.
        // Restarting here would hold the LED off under rapid jitter.
        uint32_t interval = abnormal ? 50 : 25;
        if (uint32_t(now - last_) < interval) return 1023 - intensity_;
        last_ = now;
        if (abnormal) {
            intensity_ = intensity_ == 1023 ? 0 : 1023;
            step_ = intensity_ == 1023 ? -5 : 5;
        } else {
            intensity_ += step_;
            if (intensity_ >= 1023) { intensity_ = 1023; step_ = -5; }
            else if (intensity_ <= 0) { intensity_ = 0; step_ = 5; }
        }
        return 1023 - intensity_;
    }
};
}
