#pragma once
#include "input.hpp"
#include <chrono>
#include <algorithm>
#include <cmath>

namespace osdey {
enum class Press { none, tap, hold, twice };

class WaitForNeutral {
    using Clock = std::chrono::steady_clock;
    Clock::time_point since = Clock::time_point::max();
public:
    bool ready(Clock::time_point now, float x, float y, bool pressed) {
        if (pressed || !(std::hypot(x,y) <= Detector::neutralRadius)) {
            since = Clock::time_point::max();
            return false;
        }
        if (since == Clock::time_point::max()) since = now;
        return now-since >= std::chrono::milliseconds(50);
    }
};

// A complete neutral release is required after interruption or a consumed press.
class HoldButton {
    using Clock = std::chrono::steady_clock;
    enum class State { blocked, ready, down };
    State state = State::blocked;
    Clock::time_point start{};
    Clock::time_point deadline{};
    bool pending = false;
    bool second = false;
public:
    int progress(Clock::time_point now,std::chrono::milliseconds threshold) const {
        if (state != State::down || threshold.count() <= 0) return -1;
        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now-start).count();
        return int(std::clamp<decltype(elapsed)>(elapsed*1000/threshold.count(),0,1000));
    }

    Press gesture(Clock::time_point now, float x, float y, bool down,
                  std::chrono::milliseconds threshold, bool shortcut) {
        auto event = sample(now,x,y,down,threshold);
        if (!shortcut) return event;
        if (event == Press::hold) {
            pending = second = false;
            return event;
        }
        if (pending) {
            if (state == State::blocked || (!second && now >= deadline)) {
                pending = second = false;
                return Press::tap;
            }
            if (down) second = true;
            if (event == Press::tap) {
                pending = second = false;
                return Press::twice;
            }
        } else if (event == Press::tap) {
            pending = true;
            deadline = now + std::chrono::milliseconds(300);
        }
        return Press::none;
    }
    Press sample(Clock::time_point now, float x, float y, bool down,
                 std::chrono::milliseconds threshold) {
        if (!(std::hypot(x,y) <= Detector::neutralRadius)) {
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
