#include "filmhint.h"

#include <windows.h>

#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")

namespace filmhint {

std::vector<uint32_t> Paint() {
    std::vector<uint32_t> out;
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = kPixelsWide;
    info.bmiHeader.biHeight = -kPixelsTall;  // (top row first)
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    HDC dc = CreateCompatibleDC(nullptr);
    void* bits = nullptr;
    HBITMAP picture = dc ? CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0) : nullptr;
    HFONT font = CreateFontA(-60, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                             DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    if (picture && bits && font) {
        HGDIOBJ wasPicture = SelectObject(dc, picture), wasFont = SelectObject(dc, font);
        RECT all{0, 0, kPixelsWide, kPixelsTall};
        FillRect(dc, &all, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        SetTextColor(dc, RGB(225, 225, 225));
        SetBkMode(dc, TRANSPARENT);
        DrawTextA(dc, kText, -1, &all, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        GdiFlush();
        const uint32_t* p = static_cast<const uint32_t*>(bits);
        out.assign(p, p + static_cast<size_t>(kPixelsWide) * kPixelsTall);
        for (uint32_t& v : out)
            v = (v >> 8 & 0xFF) * 0x010101u | 0xFF000000u;
        SelectObject(dc, wasPicture);
        SelectObject(dc, wasFont);
    }
    if (font)
        DeleteObject(font);
    if (picture)
        DeleteObject(picture);
    if (dc)
        DeleteDC(dc);
    return out;
}

}  // namespace filmhint
