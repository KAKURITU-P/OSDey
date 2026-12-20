#include "osd.hpp"
#include <windows.h>
#include <stdexcept>

namespace osdey {
// Grayscale BGRA and RGBA coincide. Supply opaque alpha after GDI draws the glyphs.
std::vector<std::uint32_t> render(const std::wstring& status, const std::wstring& label,
                                  const std::wstring& text) {
    std::vector<std::uint32_t> out(width * height);
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = -height;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    void* pixels = nullptr;
    HDC dc = CreateCompatibleDC(nullptr);
    HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
    HFONT font = CreateFontW(-34,0,0,0,FW_MEDIUM,0,0,0,DEFAULT_CHARSET,0,0,
                             ANTIALIASED_QUALITY,0,L"Yu Gothic UI");
    bool ok = false;
    if (dc && bitmap && font && pixels) {
        auto oldBitmap = SelectObject(dc, bitmap);
        auto oldFont = SelectObject(dc, font);
        RECT rect{0,0,width,height};
        FillRect(dc,&rect,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(190,190,190));
        ok = TextOutW(dc,20,10,status.c_str(),int(status.size()));
        SetTextColor(dc, RGB(255,255,255));
        ok = ok && TextOutW(dc,20,64,label.c_str(),int(label.size()));
        auto tail = text.size() > 18 ? L"…" + text.substr(text.size()-18) : text;
        if (!tail.empty()) ok = ok && TextOutW(dc,20,118,tail.c_str(),int(tail.size()));
        GdiFlush();
        const auto* src = static_cast<const std::uint32_t*>(pixels);
        for (size_t i = 0; i < out.size(); ++i) out[i] = src[i] | 0xff000000u;
        SelectObject(dc,oldFont);
        SelectObject(dc,oldBitmap);
    }
    if (font) DeleteObject(font);
    if (bitmap) DeleteObject(bitmap);
    if (dc) DeleteDC(dc);
    if (!ok) throw std::runtime_error("GDI failed");
    return out;
}
}
