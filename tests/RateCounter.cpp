#include <print>
#include <thread>

#include "../src/RateCounter.hpp"

int main() {
    using namespace std::chrono_literals;
    RateCounter steps, frames;
    steps.update(true);
    frames.update(false);
    if (steps.perSecond() != 0) {
        return 1;
    }
    std::this_thread::sleep_for(1s);
    steps.update(true);
    frames.update(true);
    if (steps.perSecond() <= frames.perSecond() || frames.perSecond() <= 0) {
        return 1;
    }
    frames.update(true);
    frames.reset();
    if (frames.perSecond() != 0) {
        return 1;
    }
    std::this_thread::sleep_for(1s);
    steps.update(false);
    frames.update(false);
    if (steps.perSecond() != 0 || frames.perSecond() != 0) {
        return 1;
    }
    std::println("Rate counters passed");
}
