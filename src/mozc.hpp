#pragma once
#include "input.hpp"
#include <windows.h>

namespace osdey {
class Mozc {
    HANDLE child{}, request{}, reply{};
    bool waiting = false;
    unsigned long long id = 0;
    Buffer::Clock::time_point limit;
    std::string bytes;
    void close();
public:
    explicit Mozc(bool enabled);
    Mozc(const Mozc&) = delete;
    ~Mozc() { close(); }
    bool available() const { return child != nullptr; }
    void update(Buffer& b);
};
}
