#pragma once
// The tips' pictures (tutorial.h): gripicon's blue ring small, the control he is to use lit in it, and its words to the ring's right, bracketed, the deed under
// them; and the plain words NO AMMO and NO GRENADES. After the drawings the owner liked on 2026-12-22 (build\designs\ui_1222: ui_prompts_layouts.png's B, the
// small tip of ui_prompts_ingame.png; its prompts.js, whose shapes and numbers these are), in the same units as gripiconart.h (the ring's radius 138, y down) and
// by its tools. Two layers a picture: all of it with the control dark, and the control lit by itself, so the shader lights it as he does it.
// The letters are Windows' own Bahnschrift, the drawing's, given here as a cover (tutorialdraw.cpp). Pure: tools/tutorialtest.cpp runs it.

#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

#include "gripiconart.h"

namespace tutorialart {

namespace ga = gripiconart;

enum class Art : uint8_t { kNone, kGrip, kTrigger, kBoth, kStick, kUp, kDown, kSides, kPush, kFaceUp, kFaceLow, kMenu };
struct Icon {
    Art art = Art::kNone;
    bool left = false;    // the left controller's (the drawing's are the right's: mirrored)
    char letter = 0;      // a face button's
    bool hold = false;    // held: the ring three quarters white, as a hold's
};

constexpr float kPerUnit = 0.9f;                 // pixels a unit: at the size it's seen one of its pixels is under one of the headset's
constexpr int kIcon = 344;                       // the icon's square, pixels: 191 units each way
inline ga::Frame IconFrame() { return {kIcon, kIcon, -0.5f * kIcon / kPerUnit, -0.5f * kIcon / kPerUnit, kPerUnit}; }

// ---- small tools on gripiconart's ----
inline ga::Shape Map(ga::Shape s, float a, float b, float c, float d, float e, float f) {
    for (ga::Line& l : s)
        for (ga::Point& p : l)
            p = {a * p.x + c * p.y + e, b * p.x + d * p.y + f};
    return s;
}
inline void Fade(ga::Picture& p) {  // (the handle fades out at the ring's foot: the drawing's mask, whole to 43 units under the middle, gone at 113)
    for (int y = 0; y < p.f.h; ++y) {
        const float at = p.f.y0 + (y + 0.5f) / p.f.perUnit, k = std::clamp((113.0f - at) / 70.0f, 0.0f, 1.0f);
        if (k < 1.0f)
            for (int x = 0; x < p.f.w * 4; ++x)
                p.at[static_cast<size_t>(y) * p.f.w * 4 + x] *= k;
    }
}
inline void Mirror(ga::Picture& p) {
    for (int y = 0; y < p.f.h; ++y)
        for (int x = 0; x < p.f.w / 2; ++x)
            for (int k = 0; k < 4; ++k)
                std::swap(p.at[(static_cast<size_t>(y) * p.f.w + x) * 4 + k], p.at[(static_cast<size_t>(y) * p.f.w + p.f.w - 1 - x) * 4 + k]);
}
// from laid over to, its left top corner at x, y.
inline void Lay(ga::Picture& to, const ga::Picture& from, int x0, int y0) {
    for (int y = 0; y < from.f.h; ++y)
        for (int x = 0; x < from.f.w; ++x) {
            const int tx = x + x0, ty = y + y0;
            if (tx < 0 || ty < 0 || tx >= to.f.w || ty >= to.f.h)
                continue;
            const float* a = &from.at[(static_cast<size_t>(y) * from.f.w + x) * 4];
            float* b = &to.at[(static_cast<size_t>(ty) * to.f.w + tx) * 4];
            for (int k = 0; k < 4; ++k)
                b[k] = a[k] + b[k] * (1.0f - a[3]);
        }
}
constexpr ga::Glow kLineGlow{8.0f, 2.6f, 0x0a82dc, 0x4db2ff, 0.8f};
inline ga::Shape Chevron(float x, float y, float turned, float size = 1.0f) {
    const float a = turned * 3.14159265f / 180.0f, c = std::cos(a) * size, s = std::sin(a) * size;
    return Map(ga::Path().M(-9, -16).L(9, 0).L(-9, 16).lines, c, s, -s, c, x, y);
}
inline void Append(ga::Shape& to, const ga::Shape& from) { to.insert(to.end(), from.begin(), from.end()); }

// ---- the controller from above, its head large in the ring (the drawing's "head"): what is on it dark, then its lit part ----
inline ga::Path HeadPath() {
    return ga::Path().M(-92, -24).C(-92, -68, -52, -96, 0, -96).C(52, -96, 92, -68, 92, -24).C(92, 8, 60, 26, 50, 56).L(46, 150).L(-46, 150).L(-50, 56)
        .C(-60, 26, -92, 8, -92, -24).Z();
}
struct Two {
    ga::Picture base, lit;
};
inline Two Head(const ga::Frame& f, const std::vector<ga::Path>& rings, const std::vector<ga::Path>& dots) {
    ga::Picture p(f);
    const ga::Rgb white = ga::Hex(0xf1f8ff);
    p.Over(white, ga::Stroke(f, ga::Path().M(-44, -93).C(-40, -117, -12, -122, 6, -119).C(20, -117, 28, -109, 30, -97).lines, 5.6f));
    const ga::Shape head = HeadPath().lines;
    p.Over(ga::Hex(0x104676), ga::Fill(f, head), 0.62f);
    p.Over(white, ga::Stroke(f, head, 5.6f));
    for (const ga::Path& r : rings)
        p.Over(white, ga::Stroke(f, r.lines, 4.4f));
    for (const ga::Path& d : dots)
        p.Over(white, ga::Fill(f, d.lines));
    Two t{ga::Glowing(std::move(p), kLineGlow), ga::Picture(f)};
    Fade(t.base);
    return t;
}
inline void Cap(Two& t, float x, float y, float r, const ga::Shape& marks = {}, float markWide = 0.0f) {
    const ga::Shape cap = ga::Path().Circle(x, y, r).lines;
    // (Dark: its line alone, so the control can be found before it lights.)
    t.base.Over(ga::Hex(0x071c30), ga::Fill(t.base.f, cap), 0.75f);
    t.base.Over(ga::Hex(0x9cc4e6), ga::Stroke(t.base.f, cap, 4.0f));
    ga::Picture p(t.lit.f);
    p.Over(ga::Hex(0xd7efff), ga::Fill(p.f, cap));
    p.Over(ga::Hex(0xffffff), ga::Stroke(p.f, cap, 3.0f));
    p = ga::Glowing(std::move(p), ga::kHotGlow);
    if (!marks.empty())
        p.Over(ga::Hex(0x04213c), markWide > 0.0f ? ga::Stroke(p.f, marks, markWide) : ga::Fill(p.f, marks));
    t.lit.Over(p);
}
inline void Chevrons(Two& t, const ga::Shape& s, float wide) {
    ga::Picture p(t.lit.f);
    p.Over(ga::Hex(0xdff2ff), ga::Stroke(p.f, s, wide));
    t.lit.Over(ga::Glowing(std::move(p), kLineGlow));
}
// The four letters of the face buttons, as shapes about their middle, some 28 units high.
inline ga::Shape FaceLetter(char c) {
    ga::Path p;
    switch (c) {
    case 'A': p.M(-10, 13).L(0, -13).L(10, 13).M(-6.2f, 5).L(6.2f, 5); break;
    case 'B': p.M(-8, 13).L(-8, -13).L(2, -13).C(11, -13, 11, -1, 2, -1).L(-8, -1).M(2, -1).C(13, -1, 13, 13, 2, 13).L(-8, 13); break;
    case 'X': p.M(-9, -13).L(9, 13).M(9, -13).L(-9, 13); break;
    case 'Y': p.M(-10, -13).L(0, 1).L(10, -13).M(0, 1).L(0, 13); break;
    default: break;
    }
    return p.lines;
}

inline Two Drawn(const Icon& i) {
    const ga::Frame f = IconFrame();
    const auto ring = [](float x, float y, float r) { return ga::Path().Circle(x, y, r); };
    switch (i.art) {
    case Art::kGrip:
    case Art::kBoth: {
        Two t{ga::ControllerLayer(f), ga::GripLayer(true, f)};
        t.base.Over(ga::GripLayer(false, f));
        t.lit.Over(ga::ArrowLayer(f));
        if (i.art == Art::kBoth) {  // (both controllers, each two thirds as large: the picture drawn anew from its own pixels)
            Two both{ga::Picture(f), ga::Picture(f)};
            for (int side = 0; side < 2; ++side)
                for (int layer = 0; layer < 2; ++layer) {
                    const ga::Picture& from = layer ? t.lit : t.base;
                    ga::Picture part(f);
                    for (int y = 0; y < f.h; ++y)
                        for (int x = 0; x < f.w; ++x) {
                            float ux = (f.x0 + (x + 0.5f) / f.perUnit - (side ? 54.0f : -54.0f)) / 0.70f, uy = (f.y0 + (y + 0.5f) / f.perUnit - 4.0f) / 0.70f;
                            if (!side)
                                ux = -ux;
                            const float px = (ux - f.x0) * f.perUnit - 0.5f, py = (uy - f.y0) * f.perUnit - 0.5f;
                            const int ix = static_cast<int>(std::floor(px)), iy = static_cast<int>(std::floor(py));
                            if (ix < 0 || iy < 0 || ix + 1 >= f.w || iy + 1 >= f.h)
                                continue;
                            const float ax = px - ix, ay = py - iy;
                            for (int k = 0; k < 4; ++k) {
                                const auto at = [&](int cx, int cy) { return from.at[(static_cast<size_t>(cy) * f.w + cx) * 4 + k]; };
                                part.at[(static_cast<size_t>(y) * f.w + x) * 4 + k] =
                                    (at(ix, iy) * (1 - ax) + at(ix + 1, iy) * ax) * (1 - ay) + (at(ix, iy + 1) * (1 - ax) + at(ix + 1, iy + 1) * ax) * ay;
                            }
                        }
                    (layer ? both.lit : both.base).Over(part);
                }
            return both;
        }
        return t;
    }
    case Art::kTrigger: {  // (from its side: the trigger hangs under its nose, the grip's button dark below it)
        const auto put = [](const ga::Shape& s) { return Map(s, 0.93f, 0, 0, 0.93f, 9, 3); };
        ga::Picture p(f);
        const ga::Rgb white = ga::Hex(0xf1f8ff);
        p.Over(white, ga::Stroke(f, put(ga::Path().M(2, -88).L(2, -100).lines), 5.6f));
        p.Over(white, ga::Fill(f, put(ga::Path().Box(-17, -114, 38, 14, 7).lines)));
        const ga::Shape body = put(ga::Path().M(-58, -62).C(-58, -80, -44, -87, -26, -87).L(30, -87).C(54, -87, 66, -72, 64, -52).C(62, -30, 52, -18, 55, 2).L(68, 78)
                                       .C(71, 96, 60, 105, 46, 105).C(33, 105, 26, 98, 23, 86).L(5, 6).C(0, -14, -10, -24, -26, -28).C(-48, -32, -58, -44, -58, -62).Z().lines);
        p.Over(ga::Hex(0x14568e), ga::Fill(f, body), 0.62f);
        p.Over(white, ga::Stroke(f, body, 5.6f));
        const float a = -12.5f * 3.14159265f / 180.0f, c = std::cos(a), s = std::sin(a);
        const ga::Shape grip = put(Map(ga::Path().Box(3, 19, 15, 42, 7).lines, c, s, -s, c, 10 - c * 10 + s * 40, 40 - s * 10 - c * 40));
        p.Over(ga::Hex(0x0b2a47), ga::Fill(f, grip));
        p.Over(white, ga::Stroke(f, grip, 4.1f));
        const ga::Shape trigger = put(ga::Path().M(-56, -36).C(-64, -10, -60, 18, -38, 36).C(-30, 42, -20, 35, -24, 25).C(-33, 6, -32, -8, -20, -26).C(-30, -28, -44, -29, -56, -36).Z().lines);
        Two t{ga::Glowing(std::move(p), kLineGlow), ga::Picture(f)};
        t.base.Over(ga::Hex(0x071c30), ga::Fill(f, trigger), 0.75f);
        t.base.Over(ga::Hex(0x9cc4e6), ga::Stroke(f, trigger, 4.0f));
        ga::Picture l(f);
        l.Over(ga::Hex(0xd7efff), ga::Fill(f, trigger));
        l.Over(ga::Hex(0xffffff), ga::Stroke(f, trigger, 2.8f));
        t.lit.Over(ga::Glowing(std::move(l), ga::kHotGlow));
        Chevrons(t, put(Chevron(-86, 0, 0)), 6.5f);
        return t;
    }
    case Art::kStick:
    case Art::kUp:
    case Art::kDown:
    case Art::kSides:
    case Art::kPush: {
        constexpr float cx = -4, cy = -16;
        const bool push = i.art == Art::kPush;
        Two t = Head(f, {ring(cx, cy, push ? 33.0f : 31.0f), ring(47, -73, 6.5f), ring(67, -55, 6.5f)}, {});
        // (Not a whole unit: a circle whose middle lies on a row of pixels' own middle leaves a line across the picture.)
        const float dy = i.art == Art::kUp ? -11.3f : i.art == Art::kDown ? 11.3f : 0.0f;
        Cap(t, cx, cy + dy, push ? 24.0f : 21.0f);
        ga::Shape arrows;
        if (push)  // (pressed in: four arrows towards it)
            for (float a : {0.0f, 90.0f, 180.0f, 270.0f}) {
                const float q = a * 3.14159265f / 180.0f;
                Append(arrows, Chevron(cx - 54 * std::cos(q), cy - 54 * std::sin(q), a, 0.68f));
            }
        if (i.art == Art::kStick || i.art == Art::kUp)
            Append(arrows, Chevron(cx, cy - 56, -90, push ? 1.0f : 1.0f));
        if (i.art == Art::kStick || i.art == Art::kDown)
            Append(arrows, Chevron(cx, cy + 56, 90));
        if (i.art == Art::kStick || i.art == Art::kSides)
            Append(arrows, Chevron(cx - 56, cy, 180)), Append(arrows, Chevron(cx + 56, cy, 0));
        Chevrons(t, arrows, push ? 8.5f : 9.5f);
        return t;
    }
    case Art::kFaceUp:
    case Art::kFaceLow: {
        const bool up = i.art == Art::kFaceUp;
        const float lx = up ? 34.0f : 42.0f, ly = up ? -52.0f : 2.0f, ox = up ? 42.0f : 34.0f, oy = up ? 2.0f : -52.0f;
        Two t = Head(f, {ring(-40, -28, 25), ring(ox, oy, 11)}, {ring(-40, -28, 9)});
        // (The letter mirrored first where the whole picture is mirrored after.)
        Cap(t, lx, ly, 27, Map(FaceLetter(i.letter), i.left ? -1.0f : 1.0f, 0, 0, 1, lx, ly), 5.6f);
        return t;
    }
    case Art::kMenu: {
        Two t = Head(f, {ring(-40, -40, 25), ring(34, -58, 10), ring(48, -28, 10)}, {ring(-40, -40, 9)});
        Cap(t, 8, 26, 27, ga::Path().M(-4, 17).L(20, 17).M(-4, 26).L(20, 26).M(-4, 35).L(20, 35).lines, 4.6f);
        return t;
    }
    default: return {ga::Picture(f), ga::Picture(f)};
    }
}

// ---- the words ----
// Their cover from Windows' text drawing, a pixel a pixel of the picture; the bracketed control's (54 units high) and the deed's (50, wider set).
struct Cover {
    int w = 0, h = 0;       // the cover's own size
    ga::Plane at;           // 0..1; the text's left edge at x 0, its capitals' middle at h / 2
};
struct Plate {
    int w = 0, h = 0;                 // pixels; both layers
    float box[4] = {};                // its left, top, right, bottom in units, the ring's middle 0,0 (a plain word: its own middle)
    std::vector<uint8_t> layer[2];
};
constexpr float kWordsAt = 183.0f;    // where the bracket's left edge stands right of the ring's middle
constexpr float kAir = 36.0f;         // units kept free round the words for their glow

inline void Words(ga::Picture& p) {
    const ga::Plane alpha = p.Alpha(), dark = ga::Blur(p.f, alpha, 12.0f), wide = ga::Blur(p.f, alpha, 8.0f), close = ga::Blur(p.f, alpha, 3.0f);
    ga::Picture out(p.f);
    for (int n = 0; n < 4; ++n)  // (the drawing's dark ground under them: legible over snow and sky)
        out.Over(ga::Hex(0x020a14), dark, 0.95f);
    out.Over(ga::Hex(0x0a82dc), wide);
    out.Over(ga::Hex(0x4db2ff), close, 0.85f);
    out.Over(p);
    p = std::move(out);
}
inline void Ink(ga::Picture& p, const Cover& c, float x, float y) {  // the text's left edge and its capitals' middle, units
    const int x0 = static_cast<int>(std::lround((x - p.f.x0) * p.f.perUnit)), y0 = static_cast<int>(std::lround((y - p.f.y0) * p.f.perUnit)) - c.h / 2;
    for (int cy = 0; cy < c.h; ++cy)
        for (int cx = 0; cx < c.w; ++cx) {
            const int tx = cx + x0, ty = cy + y0;
            if (tx >= 0 && ty >= 0 && tx < p.f.w && ty < p.f.h)
                ga::Picture::Lay(&p.at[(static_cast<size_t>(ty) * p.f.w + tx) * 4], ga::Hex(0xf4faff), c.at[static_cast<size_t>(cy) * c.w + cx]);
        }
}
inline int Round4(float v) { return (static_cast<int>(std::ceil(v)) + 7) & ~7; }

// A tip: the ring with its control, and to its right [control] over the deed.
inline Plate Tip(const Icon& icon, const Cover& control, const Cover& deed) {
    Two t = Drawn(icon);
    if (icon.left)
        Mirror(t.base), Mirror(t.lit);
    ga::Picture ring = ga::RingLayer(IconFrame());
    if (icon.hold) {
        ga::Path arc;
        arc.M(0, -ga::kRing);
        for (int i = 1; i <= 72; ++i) {
            const float a = 0.72f * 6.2831853f * i / 72;
            arc.L(ga::kRing * std::sin(a), -ga::kRing * std::cos(a));
        }
        ga::Picture p(ring.f);
        p.Over(ga::Hex(0xe6f5ff), ga::Stroke(p.f, arc.lines, 13.0f));
        ring.Over(ga::Glowing(std::move(p), ga::kHotGlow));
    }
    ring.Over(t.base);
    const float wide = (std::max)(control.w / kPerUnit + 38.0f, deed.w / kPerUnit);
    ga::Frame f;
    f.perUnit = kPerUnit, f.x0 = ring.f.x0, f.y0 = ring.f.y0, f.h = kIcon;
    f.w = Round4((kWordsAt + wide + kAir - f.x0) * kPerUnit);
    ga::Picture all(f), lit(f);
    {   // (the words in a frame of their own: the blurs cost by the pixel)
        const int from = static_cast<int>((kWordsAt - kAir - f.x0) * kPerUnit);
        ga::Frame wf = f;
        wf.w = f.w - from, wf.x0 = f.x0 + from / kPerUnit;
        ga::Picture w(wf);
        const float up = -44.0f, l = kWordsAt, r = l + 38.0f + control.w / kPerUnit, h = 3.5f;
        ga::Path b;
        for (int s = 0; s < 2; ++s) {
            const float outer = s ? r + h : l - h, inner = s ? r - 14.0f : l + 14.0f, line = s ? r - h : l + h;
            b.M(inner, up - 29 - h).L(outer, up - 29 - h).L(outer, up + 29 + h).L(inner, up + 29 + h).L(inner, up + 29 - h).L(line, up + 29 - h).L(line, up - 29 + h).L(inner, up - 29 + h).Z();
        }
        w.Over(ga::Hex(0xf4faff), ga::Fill(wf, b.lines));
        Ink(w, control, l + 19.0f, up);
        Ink(w, deed, l, up + 70.0f);
        Words(w);
        Lay(all, w, from, 0);
    }
    Lay(all, ring, 0, 0);
    Lay(lit, t.lit, 0, 0);
    Plate p;
    p.w = f.w, p.h = f.h;
    p.box[0] = f.x0, p.box[1] = f.y0, p.box[2] = f.x0 + f.w / kPerUnit, p.box[3] = f.y0 + f.h / kPerUnit;
    p.layer[0] = all.Bytes(), p.layer[1] = lit.Bytes();
    return p;
}
// A plain word, no ring and no brackets.
inline Plate Word(const Cover& c) {
    ga::Frame f;
    f.perUnit = kPerUnit, f.w = Round4(c.w + 2 * kAir * kPerUnit), f.h = Round4((50.0f + 2 * kAir) * kPerUnit);
    f.x0 = -0.5f * f.w / kPerUnit, f.y0 = -0.5f * f.h / kPerUnit;
    ga::Picture w(f);
    Ink(w, c, -0.5f * c.w / kPerUnit, 0.0f);
    Words(w);
    Plate p;
    p.w = f.w, p.h = f.h;
    p.box[0] = f.x0, p.box[1] = f.y0, p.box[2] = -f.x0, p.box[3] = -f.y0;
    p.layer[0] = w.Bytes(), p.layer[1] = ga::Picture(f).Bytes();
    return p;
}

}  // namespace tutorialart
