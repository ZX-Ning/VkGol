#pragma once

#include <chrono>
#include <cstdint>

class RateCounter {
public:
    void reset() {
        sampleStart = Clock::now();
        count = 0;
        rate = 0;
    }

    // Poll even when idle so a full interval without events reports zero.
    void update(bool occurred) {
        const auto now = Clock::now();
        count += occurred;
        const double seconds =
            std::chrono::duration<double>(now - sampleStart).count();
        if (seconds >= 1.0) {
            rate = count / seconds;
            count = 0;
            sampleStart = now;
        }
    }

    double perSecond() const {
        return rate;
    }

private:
    using Clock = std::chrono::steady_clock;
    Clock::time_point sampleStart = Clock::now();
    uint64_t count = 0;
    double rate = 0;
};
