// The owner's sheet: every gun down, its sounds across, each square before | after, made to be read on a phone (1080 wide). Green: the gun's own sound; blue:
// borrowed, with the lender's name; grey: no such part; red: nothing would be heard. A bar in each half: how loud. From tools/soundneeds.h, the table of
// clips and the game's own files (read only; nothing kept, nothing played).
//   build\soundsheet.exe [--game <Battlefield 3's folder>] <picture.png>

#include <windows.h>
#include <objidl.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using std::max;
using std::min;
#include <gdiplus.h>

#include "../src/handlevels.h"
#include "../src/soundmake.h"
#include "../src/soundtable.h"
#include "soundneeds.h"

namespace {

using Gdiplus::Color;
using Gdiplus::RectF;

const Color kPaper(255, 255, 255), kInk(24, 28, 34), kSoft(96, 104, 116);
const Color kOwnFill(202, 236, 208), kBorrowedFill(205, 224, 250), kNoneFill(236, 238, 241), kEmptyFill(250, 200, 198);
const Color kOwnBar(24, 122, 52), kBorrowedBar(28, 88, 176), kEmptyBar(196, 38, 32);

struct Half {
    bool there = false, borrowed = false;
    double db = -99.0;  // its loudest 50 ms as it's played
};
struct Square {
    bool part = false;  // the gun has such a part
    Half before, after;
    std::wstring words;
};

std::wstring Wide(const std::string& s) { return std::wstring(s.begin(), s.end()); }

// The gun a borrowed clip comes from, by its wave's name.
std::string Lender(const soundtable::Row& r) {
    const std::string w = r.wave;
    for (const auto& [part, name] : {std::pair<const char*, const char*>{"g36", "G36C"}, {"scar", "SCAR-L"}, {"saiga", "Saiga"}, {"m16", "M16"}})
        if (w.find(part) != std::string::npos)
            return name;
    return "other gun";
}

Half Of(const soundmake::Maker& maker, const char* clip, bool levelled) {
    Half h;
    const int row = clip ? soundtable::Find(clip) : -1;
    const auto pcm = row >= 0 ? maker.Get(clip) : nullptr;
    if (!pcm)
        return h;
    const handlevels::Level level = handlevels::Measure(reinterpret_cast<const int16_t*>(pcm->data()), pcm->size() / 2);
    const bool dry = !std::strncmp(clip, "dry", 3);
    h.there = true, h.borrowed = soundtable::At(row).borrowed;
    h.db = level.loudest + (levelled ? handlevels::LiftDb(clip, level, dry, maker.Loudest(clip)) : 0.0) - (dry ? 9.1 : 0.0);
    return h;
}

CLSID PngEncoder() {
    UINT count = 0, size = 0;
    Gdiplus::GetImageEncodersSize(&count, &size);
    std::vector<BYTE> bytes(size);
    auto* list = reinterpret_cast<Gdiplus::ImageCodecInfo*>(bytes.data());
    Gdiplus::GetImageEncoders(count, size, list);
    for (UINT i = 0; i < count; ++i)
        if (!wcscmp(list[i].MimeType, L"image/png"))
            return list[i].Clsid;
    return {};
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
    std::wstring game = L"E:\\SteamLibrary\\steamapps\\common\\Battlefield 3", to;
    for (int i = 1; i < argc; ++i)
        if (!wcscmp(argv[i], L"--game") && i + 1 < argc)
            game = argv[++i];
        else
            to = argv[i];
    if (to.empty()) {
        printf("soundsheet [--game <folder>] <picture.png>\n");
        return 2;
    }
    soundmake::Setup s;
    s.game = game;
    s.mod = L"Z:\\no such folder of the mod's";
    s.outputWaitMs = 0;
    s.keep = false;
    soundmake::Maker maker;
    maker.Begin(s);
    maker.Wait(300000);
    if (maker.Now().ready != soundtable::Count()) {
        printf("only %d of %d clips could be made from %ls\n", maker.Now().ready, soundtable::Count(), game.c_str());
        return 1;
    }

    using namespace soundneeds;
    constexpr int kGunCount = static_cast<int>(std::size(kGuns));
    std::vector<std::vector<Square>> sheet(kGunCount, std::vector<Square>(kCols));
    int own = 0, borrowed = 0, empty = 0, emptyBefore = 0;
    for (int g = 0; g < kGunCount; ++g)
        for (int c = 0; c < kCols; ++c) {
            const Need& n = kGuns[g].need[c];
            Square& q = sheet[g][c];
            q.part = n.clip != nullptr;
            if (!q.part) {
                q.words = Wide(n.why);
                if (!std::strcmp(n.why, kSilent))  // (worked by the hands, nothing heard: red, before and now)
                    q.part = true, ++empty, ++emptyBefore;
                continue;
            }
            const bool its = soundtable::Find(n.clip) >= 0;
            const char* const plays = its ? n.clip : n.instead;
            q.after = Of(maker, plays, true), q.before = Of(maker, plays, false);
            q.after.borrowed = q.after.borrowed || !its, q.before.borrowed = q.after.borrowed;
            if (!std::strcmp(n.clip, "lever_m1014"))
                q.before = {};  // (silent till 2026-12-22)
            if (q.after.there && q.after.borrowed)
                q.words = Wide(Lender(soundtable::At(soundtable::Find(plays))));
            if (!q.after.there)
                q.words = L"nothing";
            own += q.after.there && !q.after.borrowed, borrowed += q.after.there && q.after.borrowed, empty += !q.after.there, emptyBefore += !q.before.there;
        }

    // ---- drawn ----
    constexpr int kWide = 1080, kLeft = 20, kName = 208, kGap = 6, kRow = 88, kHead = 470;
    constexpr int kSquare = (kWide - 2 * kLeft - kName - kGap * (kCols - 1)) / kCols;
    const int high = kHead + kGunCount * kRow + 40;
    ULONG_PTR token = 0;
    Gdiplus::GdiplusStartupInput input;
    Gdiplus::GdiplusStartup(&token, &input, nullptr);
    int result = 1;
    {
        Gdiplus::Bitmap picture(kWide, high, PixelFormat32bppARGB);
        Gdiplus::Graphics g(&picture);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
        g.Clear(kPaper);
        const Gdiplus::FontFamily family(L"Segoe UI");
        const auto text = [&](const std::wstring& words, const RectF& box, float px, bool bold, const Color& ink, bool middle, bool wrap = false) {
            Gdiplus::StringFormat f(wrap ? 0 : Gdiplus::StringFormatFlagsNoWrap);
            f.SetAlignment(middle ? Gdiplus::StringAlignmentCenter : Gdiplus::StringAlignmentNear);
            f.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            // (made smaller only where it wouldn't fit, never under 26)
            for (;; px -= 1.0f) {
                const Gdiplus::Font font(&family, px, bold ? Gdiplus::FontStyleBold : Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
                RectF took;
                g.MeasureString(words.c_str(), -1, &font, RectF(0, 0, wrap ? box.Width : 4000.0f, 4000.0f), &f, &took);
                if (px > 26.0f && (took.Width > box.Width + 2.0f || took.Height > box.Height + 8.0f))
                    continue;
                const Gdiplus::SolidBrush brush(ink);
                g.DrawString(words.c_str(), -1, &font, box, &f, &brush);
                return;
            }
        };
        const auto fill = [&](const RectF& r, const Color& c) {
            const Gdiplus::SolidBrush b(c);
            g.FillRectangle(&b, r);
        };
        const auto fillOf = [&](const Half& h) { return !h.there ? kEmptyFill : h.borrowed ? kBorrowedFill : kOwnFill; };
        const auto bar = [&](const Half& h, float x, float bottom, float width) {
            if (!h.there)
                return;
            const float share = static_cast<float>(std::clamp((h.db + 50.0) / 40.0, 0.05, 1.0));  // -50 to -10 dB
            fill(RectF(x, bottom - 14.0f, width, 14.0f), Color(120, 255, 255, 255));
            fill(RectF(x, bottom - 14.0f, width * share, 14.0f), h.borrowed ? kBorrowedBar : kOwnBar);
        };
        text(L"The guns' reload sounds", RectF(kLeft, 14, kWide - 2 * kLeft, 56), 46, true, kInk, false);
        wchar_t line[300];
        swprintf_s(line, L"%d of the guns' own, %d borrowed from a like gun, %d silent (before: %d). All made on your PC from your own copy of the game, now by the mod itself.", own, borrowed, empty, emptyBefore);
        text(line, RectF(kLeft, 74, kWide - 2 * kLeft, 112), 30, false, kInk, false, true);
        // How to read it.
        float y = 200;
        const auto key = [&](float x, const Color& c, const wchar_t* words, float width) {
            fill(RectF(x, y + 4, 40, 40), c);
            text(words, RectF(x + 50, y, width, 48), 28, false, kInk, false);
        };
        key(kLeft, kOwnFill, L"the gun's own", 200);
        key(kLeft + 270, kBorrowedFill, L"borrowed, from whom", 290);
        key(kLeft + 630, kEmptyFill, L"silent", 90);
        key(kLeft + 790, kNoneFill, L"no such part", 180);
        text(L"Left half: before. Right half: now. The bar: how loud it plays.", RectF(kLeft, y + 54, kWide - 2 * kLeft, 44), 28, false, kSoft, false);
        text(L"On some players' PCs all of it may have been silent: the program that made the sounds can be stopped there. That program isn't needed any more.", RectF(kLeft, y + 100, kWide - 2 * kLeft, 80), 28, false, kSoft, false, true);
        for (int c = 0; c < kCols; ++c)
            text(Wide(kColumns[c]), RectF(static_cast<float>(kLeft + kName + c * (kSquare + kGap)), kHead - 84.0f, static_cast<float>(kSquare), 80.0f), 28, true, kInk, true, true);
        for (int i = 0; i < kGunCount; ++i) {
            const float top = static_cast<float>(kHead + i * kRow);
            const std::string more = kGuns[i].moreSaid;
            text(Wide(kGuns[i].name), RectF(kLeft, top + (more.empty() ? 18.0f : 0.0f), kName - 6.0f, 46), 30, true, kInk, false);
            if (!more.empty())
                text(L"+ " + Wide(more), RectF(kLeft, top + 42, kName - 6.0f, 36), 26, false, kSoft, false);
            for (int c = 0; c < kCols; ++c) {
                const Square& q = sheet[i][c];
                const float x = static_cast<float>(kLeft + kName + c * (kSquare + kGap)), w = static_cast<float>(kSquare), h = kRow - 6.0f;
                if (!q.part) {
                    fill(RectF(x, top, w, h), kNoneFill);
                    text(q.words, RectF(x, top, w, h), 26, false, kSoft, true);
                    continue;
                }
                fill(RectF(x, top, w / 2 - 1, h), fillOf(q.before));
                fill(RectF(x + w / 2 + 1, top, w / 2 - 1, h), fillOf(q.after));
                if (!q.words.empty())
                    text(q.words, RectF(x, top + 6, w, 44), 28, false, q.after.there ? kBorrowedBar : kEmptyBar, true);
                bar(q.before, x + 6, top + h - 10, w / 2 - 14);
                bar(q.after, x + w / 2 + 8, top + h - 10, w / 2 - 14);
            }
        }
        const CLSID png = PngEncoder();
        const Gdiplus::Status saved = picture.Save(to.c_str(), &png, nullptr);
        result = saved == Gdiplus::Ok ? 0 : 1;
        printf("%s: %d x %d, %d of the guns' own, %d borrowed, %d silent (before: %d)%s\n", result ? "not written" : "written", kWide, high, own, borrowed, empty, emptyBefore, result ? ": the folder can't be written" : "");
    }
    Gdiplus::GdiplusShutdown(token);
    return result;
}
