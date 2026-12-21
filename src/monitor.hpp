#pragma once

#include <windows.h>
#include <chrono>
#include <cstring>
#include <string>

namespace osdey {
enum class MonitorEvent : LONG { none, up, down, left, right, tap, twice, hold, repeatUp, repeatDown };

enum MonitorFlag : LONG {
    monitorLeft = 1,
    monitorAxis = 2,
    monitorButton = 4,
    monitorPressed = 8,
    monitorEditing = 16,
    monitorDashboard = 32,
    monitorArmed = 64
};

// All fields are 32-bit and aligned. See MonitorChannel in InputMonitor.cs.
struct MonitorFrame {
    LONG flags;
    float x, y;
    LONG holdProgress, language, output;
    LONG event, eventTick;
    float neutral, direction, dominance, repeatMinimum;
};
static_assert(sizeof(MonitorFrame)==48);

class MonitorWriter {
    using Clock = std::chrono::steady_clock;
    struct Shared {
        volatile LONG enabled;
        volatile LONG sequence;
        MonitorFrame frame;
    };
    static_assert(sizeof(Shared)==56);
    HANDLE mapping{};
    Shared* shared{};
    Clock::time_point next{};
    MonitorEvent lastEvent = MonitorEvent::none;
    LONG eventTick{};
    bool observing = false;
public:
    explicit MonitorWriter(const std::string& token) {
        if (token.size()!=32 || token.find_first_not_of("0123456789abcdef")!=token.npos) return;
        const auto name = "Local\\OSDey.Input." + token;
        mapping = OpenFileMappingA(FILE_MAP_WRITE,FALSE,name.c_str());
        if (mapping) shared = static_cast<Shared*>(MapViewOfFile(mapping,FILE_MAP_WRITE,0,0,sizeof(Shared)));
    }
    MonitorWriter(const MonitorWriter&) = delete;
    ~MonitorWriter() {
        if (shared) UnmapViewOfFile(shared);
        if (mapping) CloseHandle(mapping);
    }

    bool wantsFrame(Clock::time_point now, MonitorEvent event) {
        if (!shared || !InterlockedCompareExchange(&shared->enabled,0,0)) {
            observing = false;
            return false;
        }
        if (!observing) {
            observing = true;
            lastEvent = MonitorEvent::none;
            next = {};
        }
        if (event!=MonitorEvent::none) {
            lastEvent = event;
            eventTick = static_cast<LONG>(GetTickCount());
        }
        return now>=next || event!=MonitorEvent::none;
    }

    void publish(Clock::time_point now, MonitorFrame frame) {
        next = now+std::chrono::milliseconds(33);
        frame.event = static_cast<LONG>(lastEvent);
        frame.eventTick = eventTick;
        InterlockedIncrement(&shared->sequence); // Odd while the snapshot is being written.
        std::memcpy(&shared->frame,&frame,sizeof(frame));
        InterlockedIncrement(&shared->sequence);
    }
};
}
