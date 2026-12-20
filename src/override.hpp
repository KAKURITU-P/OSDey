#pragma once
#include <chrono>

namespace osdey {
// Tracks only our request. SteamVR and the scene decide what happens to the input.
class OverrideTrial {
    using Clock = std::chrono::steady_clock;
    Clock::time_point end{};
public:
    bool update(Clock::time_point now, bool toggle, bool allowed) {
        if (!allowed || (toggle && now < end)) end = {};
        else if (toggle) end = now + std::chrono::seconds(10);
        return now < end;
    }
    void cancel() { end = {}; }
};
}
