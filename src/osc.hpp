#pragma once
#include "input.hpp"

namespace osdey {
std::string utf8(const std::wstring& input);
enum class Output { dry, draft, post };
std::string packet(const std::wstring& text, Output mode);
bool transmit(const std::string& bytes, unsigned short port);
std::string typingPacket(bool on);
class Typing {
    using Clock = std::chrono::steady_clock;
    bool active = false;
    Clock::time_point until{};
    unsigned short port;
public:
    explicit Typing(unsigned short destination = 9000) : port(destination) {}
    ~Typing() { update(Clock::now(),false,false); }
    void update(Clock::time_point now, bool eligible, bool activity);
};
std::wstring handle(Effect effect, const Editor& editor, Output mode, bool* accepted = nullptr);
}
