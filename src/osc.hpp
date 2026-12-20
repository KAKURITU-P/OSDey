#pragma once
#include "input.hpp"

namespace osdey {
std::string utf8(const std::wstring& input);
std::string packet(const std::wstring& text);
bool transmit(const std::string& bytes, unsigned short port);
std::wstring handle(Effect effect, const Editor& editor, bool live);
}
