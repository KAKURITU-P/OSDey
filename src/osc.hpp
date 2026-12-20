#pragma once
#include "input.hpp"

namespace osdey {
std::string utf8(const std::wstring& input);
enum class Output { dry, draft, post };
std::string packet(const std::wstring& text, Output mode);
bool transmit(const std::string& bytes, unsigned short port);
std::wstring handle(Effect effect, const Editor& editor, Output mode, bool* accepted = nullptr);
}
