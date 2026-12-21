#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace osdey {
constexpr int width = 768, height = 180, fullHeight = 320;
constexpr int cardWidth = 576, minimalHeight = 92;
struct OverlayCard {
    bool minimal = false;
    std::wstring state;
    std::wstring action;
};
struct Neighbors {
    std::wstring above, below;
};
std::vector<std::uint32_t>& render(const std::wstring& status, const std::wstring& label,
                                  const std::wstring& text, const Neighbors* neighbors = nullptr,
                                  const std::wstring& reading = {}, const OverlayCard* card = nullptr);
}
