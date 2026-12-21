#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace osdey {
constexpr int width = 768, height = 180, fullHeight = 320;
struct Neighbors {
    std::wstring above, below;
};
std::vector<std::uint32_t>& render(const std::wstring& status, const std::wstring& label,
                                  const std::wstring& text, const Neighbors* neighbors = nullptr,
                                  const std::wstring& reading = {});
}
