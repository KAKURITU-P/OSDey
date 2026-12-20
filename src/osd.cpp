#include "osd.hpp"
#include <windows.h>
#include <stdexcept>

namespace osdey {
// Grayscale BGRA and RGBA coincide. Supply opaque alpha after GDI draws the glyphs.
std::vector<std::uint32_t>& render(const std::wstring& status, const std::wstring& label,
                                  const std::wstring& text, const Neighbors* neighbors) {
    const int rows = neighbors ? fullHeight : height;
    struct Canvas {
        std::vector<std::uint32_t> out;
        void* pixels = nullptr;
        HDC dc = nullptr;
        HBITMAP bitmap = nullptr;
        HFONT font = nullptr;
        Canvas() {
            BITMAPINFO info{};
            info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            info.bmiHeader.biWidth = width;
            info.bmiHeader.biHeight = -fullHeight;
            info.bmiHeader.biPlanes = 1;
            info.bmiHeader.biBitCount = 32;
            dc = CreateCompatibleDC(nullptr);
            bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
            font = CreateFontW(-34,0,0,0,FW_MEDIUM,0,0,0,DEFAULT_CHARSET,0,0,
                                     ANTIALIASED_QUALITY,0,L"Yu Gothic UI");
        }
        ~Canvas() {
            if (dc) DeleteDC(dc);
            if (font) DeleteObject(font);
            if (bitmap) DeleteObject(bitmap);
        }
    };
    static thread_local Canvas canvas;
    auto& [out,pixels,dc,bitmap,font] = canvas;
    out.resize(width*rows);
    bool ok = false;
    if (dc && bitmap && font && pixels) {
        auto oldBitmap = SelectObject(dc, bitmap);
        auto oldFont = SelectObject(dc, font);
        RECT rect{0,0,width,rows};
        FillRect(dc,&rect,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(190,190,190));
        ok = TextOutW(dc,20,10,status.c_str(),int(status.size()));
        if (neighbors) {
            auto center = [target=canvas.dc](const std::wstring& value, int top) {
                RECT row{96,top,width-96,top+54};
                return DrawTextW(target,value.c_str(),int(value.size()),&row,
                                 DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS) != 0;
            };
            ok = ok && center(neighbors->above,54) && center(neighbors->below,162);
            ok = ok && TextOutW(dc,36,59,L"↑",1) && TextOutW(dc,36,167,L"↓",1);
            RECT focus{12,108,width-12,162};
            FillRect(dc,&focus,static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));
            SetTextColor(dc,RGB(0,0,0));
            ok = ok && center(label,108);
            SetTextColor(dc,RGB(255,255,255));
        } else {
            SetTextColor(dc,RGB(255,255,255));
            ok = ok && TextOutW(dc,20,64,label.c_str(),int(label.size()));
        }
        auto tail = text.size() > 18 ? L"…" + text.substr(text.size()-18) : text;
        if (!tail.empty()) ok = ok && TextOutW(dc,20,rows-62,tail.c_str(),int(tail.size()));
        GdiFlush();
        const auto* src = static_cast<const std::uint32_t*>(pixels);
        for (size_t i = 0; i < out.size(); ++i) out[i] = src[i] | 0xff000000u;
        SelectObject(dc,oldFont);
        SelectObject(dc,oldBitmap);
    }
    if (!ok) throw std::runtime_error("GDI failed");
    return out;
}
}
