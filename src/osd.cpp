#include "osd.hpp"
#include <windows.h>
#include <stdexcept>

namespace osdey {
// Grayscale BGRA and RGBA coincide. Supply opaque alpha after GDI draws the glyphs.
std::vector<std::uint32_t>& render(const std::wstring& status, const std::wstring& label,
                                  const std::wstring& text, const Neighbors* neighbors, const std::wstring& reading) {
    const int rows = neighbors ? fullHeight : height;
    struct Canvas {
        std::vector<std::uint32_t> out;
        void* pixels = nullptr;
        HDC dc = nullptr;
        HBITMAP bitmap = nullptr;
        HFONT font = nullptr;
        HFONT candidate = nullptr;
        HFONT small = nullptr;
        Canvas() {
            BITMAPINFO info{};
            info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            info.bmiHeader.biWidth = width;
            info.bmiHeader.biHeight = -fullHeight;
            info.bmiHeader.biPlanes = 1;
            info.bmiHeader.biBitCount = 32;
            dc = CreateCompatibleDC(nullptr);
            bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
            auto makeFont = [](int size, int weight) {
                return CreateFontW(-size,0,0,0,weight,0,0,0,DEFAULT_CHARSET,0,0,
                                   ANTIALIASED_QUALITY,0,L"Yu Gothic UI");
            };
            font = makeFont(34,FW_MEDIUM);
            candidate = makeFont(44,FW_BOLD);
            small = makeFont(26,FW_MEDIUM);
        }
        ~Canvas() {
            if (dc) DeleteDC(dc);
            if (font) DeleteObject(font);
            if (candidate) DeleteObject(candidate);
            if (small) DeleteObject(small);
            if (bitmap) DeleteObject(bitmap);
        }
    };
    static thread_local Canvas canvas;
    auto& [out,pixels,dc,bitmap,font,candidate,small] = canvas;
    out.resize(width*rows);
    bool ok = false;
    if (dc && bitmap && font && candidate && small && pixels) {
        auto oldBitmap = SelectObject(dc, bitmap);
        auto oldFont = SelectObject(dc, font);
        RECT rect{0,0,width,rows};
        FillRect(dc,&rect,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(190,190,190));
        auto line = [target=canvas.dc](const std::wstring& value,int top,int bottom) {
            if (value.empty()) return true;
            RECT box{20,top,width-20,bottom};
            return DrawTextW(target,value.c_str(),int(value.size()),&box,
                             DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS) != 0;
        };
        SelectObject(dc,small);
        ok = line(status,4,42);
        SelectObject(dc,font);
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
            if (!reading.empty()) SelectObject(dc,candidate);
            ok = ok && center(label,108);
            SetTextColor(dc,RGB(255,255,255));
        } else {
            SetTextColor(dc,RGB(255,255,255));
            if (!reading.empty()) SelectObject(dc,candidate);
            ok = ok && line(label,48,102);
        }
        SelectObject(dc,small);
        if (!reading.empty()) {
            SetTextColor(dc,RGB(190,190,190));
            ok = ok && line(L"読み  " + reading,neighbors ? 216 : 101,neighbors ? 245 : 130);
        }
        SetTextColor(dc,RGB(255,255,255));
        // Measure using the same font as the final draw, keeping surrogate pairs intact.
        std::vector<std::wstring> body(1);
        for (size_t i=0;i<text.size();) {
            const auto c = text[i];
            if (c==L'\n') {
                body.emplace_back();
                ++i;
                continue;
            }
            const size_t count = c>=0xd800 && c<=0xdbff && i+1<text.size() &&
                text[i+1]>=0xdc00 && text[i+1]<=0xdfff ? 2 : 1;
            auto glyph = text.substr(i,count);
            auto next = body.back() + glyph;
            SIZE extent{};
            if (!GetTextExtentPoint32W(dc,next.c_str(),int(next.size()),&extent)) ok = false;
            if (extent.cx > width-74 && !body.back().empty()) body.push_back(std::move(glyph));
            else body.back() = std::move(next);
            i += count;
        }
        const size_t maxLines = neighbors ? 2 : 1;
        const size_t start = body.size()>maxLines ? body.size()-maxLines : 0;
        if (start) body[start].insert(0,L"…");
        for (size_t i=start;i<body.size();++i) {
            const int top = (neighbors ? 248 : 132) + int(i-start)*32;
            ok = ok && line(body[i],top,top+32);
        }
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
