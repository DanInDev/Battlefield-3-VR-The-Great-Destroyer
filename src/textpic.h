#pragma once

// A line of text as coverage (0-255 a pixel), drawn by Windows (GDI) into a picture of its own: for the few words the mod puts in the world (worldmarks.cpp:
// points, what to press at a vehicle). Needs no window and no game: tools/worldmarkstest.cpp checks it.

#include <windows.h>

#include <string>
#include <vector>

namespace textpic {

enum class Align { kLeft, kMiddle, kRight };

// text added into cover (w by h), its cell from top on, tall pixels high, between left and right. Returns its width in pixels (0: nothing drawn).
// Words wider than left to right are drawn smaller, till they fit, in the middle of their cell (#123: "SUPPRESSION ASSIST" ran off the points' panel).
inline int Draw(std::vector<unsigned char>& cover, int w, int h, const std::string& text, int left, int right, int top, int tall, Align align, int weight = FW_BOLD) {
    cover.resize(static_cast<size_t>(w) * h, 0);
    if (text.empty())
        return 0;
    HDC dc = CreateCompatibleDC(nullptr);
    if (!dc)
        return 0;
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HBITMAP bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    HFONT font = CreateFontW(tall, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                             DEFAULT_PITCH | FF_SWISS, L"Bahnschrift");
    int width = 0;
    if (bmp && font && bits) {
        HGDIOBJ wasBmp = SelectObject(dc, bmp), wasFont = SelectObject(dc, font);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255, 255, 255));
        SIZE size{};
        GetTextExtentPoint32A(dc, text.c_str(), static_cast<int>(text.size()), &size);
        for (int tries = 0; size.cx > right - left && right > left && tries < 4; ++tries) {
            const int smaller = tall * (right - left) / size.cx - tries;  // (the font's width isn't quite in step with its height: a pixel less each try)
            if (smaller < 6)
                break;
            SelectObject(dc, wasFont);
            DeleteObject(font);
            font = CreateFontW(smaller, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                               DEFAULT_PITCH | FF_SWISS, L"Bahnschrift");
            if (!font)
                break;
            SelectObject(dc, font);
            top += (tall - smaller) / 2, tall = smaller;
            GetTextExtentPoint32A(dc, text.c_str(), static_cast<int>(text.size()), &size);
        }
        width = size.cx;
        const int x = align == Align::kLeft ? left : align == Align::kRight ? right - width : left + (right - left - width) / 2;
        TextOutA(dc, x, top, text.c_str(), static_cast<int>(text.size()));
        GdiFlush();
        const unsigned char* p = static_cast<const unsigned char*>(bits);
        for (size_t i = 0; i < cover.size(); ++i)
            if (p[i * 4 + 1] > cover[i])
                cover[i] = p[i * 4 + 1];
        SelectObject(dc, wasBmp);
        SelectObject(dc, wasFont);
    }
    if (font)
        DeleteObject(font);
    if (bmp)
        DeleteObject(bmp);
    DeleteDC(dc);
    return width;
}

// The coverage in ink over a dark edge reach pixels round it (so it reads over snow and over night alike), RGBA8 premultiplied, put over rgba.
inline void Ink(const std::vector<unsigned char>& cover, int w, int h, const unsigned char* ink, int reach, std::vector<unsigned char>& rgba) {
    rgba.resize(static_cast<size_t>(w) * h * 4, 0);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            int edge = 0;
            for (int dy = -reach; dy <= reach; ++dy)
                for (int dx = -reach; dx <= reach; ++dx)
                    if (dx * dx + dy * dy <= reach * reach && x + dx >= 0 && x + dx < w && y + dy >= 0 && y + dy < h) {
                        const int c = cover[static_cast<size_t>(y + dy) * w + x + dx];
                        edge = c > edge ? c : edge;
                    }
            const int c = cover[static_cast<size_t>(y) * w + x];
            unsigned char* p = &rgba[(static_cast<size_t>(y) * w + x) * 4];
            const int dark = edge * 165 / 255;
            for (int k = 0; k < 4; ++k) {
                const int under = k == 3 ? dark + p[3] * (255 - dark) / 255 : p[k] * (255 - dark) / 255;
                p[k] = static_cast<unsigned char>((k == 3 ? c : ink[k] * c / 255) + under * (255 - c) / 255);
            }
        }
}

}  // namespace textpic
