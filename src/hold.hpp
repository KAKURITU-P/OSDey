#pragma once
#include <chrono>
#include <cmath>

namespace osdey {
enum class Press { none, tap, hold };

// A complete neutral release is required after interruption or a consumed press.
class HoldButton {
    using Clock = std::chrono::steady_clock;
    enum class State { blocked, ready, down };
    State state = State::blocked;
    Clock::time_point start{};
public:
    Press sample(Clock::time_point now, float x, float y, bool down,
                 std::chrono::milliseconds threshold) {
        if (!(std::hypot(x,y) <= 0.30f)) {
            state = State::blocked;
            return Press::none;
        }
        if (state == State::down) {
            if (now-start >= threshold) {
                state = State::blocked;
                return Press::hold;
            }
            if (!down) {
                state = State::ready;
                return Press::tap;
            }
        } else if (!down) {
            state = State::ready;
        } else if (state == State::ready) {
            start = now;
            state = State::down;
        }
        return Press::none;
    }
};
}
