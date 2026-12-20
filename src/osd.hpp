#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace osdey {
constexpr int width = 768, height = 180;
std::vector<std::uint32_t> render(const std::wstring& status, const std::wstring& label,
                                  const std::wstring& text);
}
