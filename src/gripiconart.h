#pragma once
// The grip icon's picture (weapon.txt "gripicon"; docs/research/grip-icon.md): the owner's choice of 2026-12-21, "variant 2" of the drawing
// build\designs\grip_icon_1221.html, made here by code: every curve, width, colour and glow is the drawing's, in its own units (the ring's middle 0,0; the
// ring's radius 138; y down). No picture file and no font: the letters are shapes too (GRIP, TRIGGER, HOLD, TAP), drawn after the capitals of the drawing.
//
// How it is made: a shape's edge by its distance (no jagged edge at any size), a glow by a true Gaussian blur, the drawing's filters step by step as a
// browser does them (their merges in linear light, everything laid over in the screen's own gamma). Each part is a layer of its own, premultiplied, so the
// shader can light the grip, move the arrow and fill the ring by itself. Pure, no call of the game's or of Direct3D: tools/gripicontest.cpp runs it.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace gripiconart {

constexpr int kLayer = 512;             // a layer's side, pixels
constexpr float kReach = 220.0f;        // ... which shows -kReach..kReach units both ways
constexpr float kPerUnit = kLayer / (2.0f * kReach);
constexpr float kRing = 138.0f;         // the ring's radius
constexpr float kTurn = 8.0f, kScale = 0.86f, kAtX = 10.0f, kAtY = 6.0f;  // the controller: turned 8 degrees, 0.86 of its drawing, its middle here

struct Rgb {
    float r, g, b;
};
constexpr Rgb Hex(uint32_t v) { return {((v >> 16) & 255) / 255.0f, ((v >> 8) & 255) / 255.0f, (v & 255) / 255.0f}; }
inline float ToLinear(float c) { return c <= 0.04045f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f); }
inline float ToGamma(float c) { return c <= 0.0031308f ? c * 12.92f : 1.055f * std::pow(c, 1.0f / 2.4f) - 0.055f; }

struct Point {
    float x, y;
};
using Line = std::vector<Point>;    // points joined by straight pieces
using Shape = std::vector<Line>;    // closed contours: inside by the count of crossings (even: outside, a hole)

// Where a picture's pixels are in the drawing's units.
struct Frame {
    int w = kLayer, h = kLayer;
    float x0 = -kReach, y0 = -kReach, perUnit = kPerUnit;
};

// ---- Paths ----
struct Path {
    Shape lines;
    Path& M(float x, float y) {
        lines.push_back({{x, y}});
        return *this;
    }
    Path& L(float x, float y) {
        lines.back().push_back({x, y});
        return *this;
    }
    Path& C(float ax, float ay, float bx, float by, float x, float y) {
        const Point p = lines.back().back();
        constexpr int kPieces = 20;
        for (int i = 1; i <= kPieces; ++i) {
            const float t = static_cast<float>(i) / kPieces, u = 1.0f - t;
            const float a = u * u * u, b = 3 * u * u * t, c = 3 * u * t * t, d = t * t * t;
            lines.back().push_back({a * p.x + b * ax + c * bx + d * x, a * p.y + b * ay + c * by + d * y});
        }
        return *this;
    }
    // A quarter of an ellipse to x, y; first along x (true) or along y.
    Path& Q(bool acrossFirst, float x, float y) {
        constexpr float k = 0.5522847f;
        const Point p = lines.back().back();
        return acrossFirst ? C(p.x + (x - p.x) * k, p.y, x, y - (y - p.y) * k, x, y) : C(p.x, p.y + (y - p.y) * k, x - (x - p.x) * k, y, x, y);
    }
    Path& Z() {
        const Point p = lines.back().front();
        return L(p.x, p.y);
    }
    Path& Circle(float cx, float cy, float r) {
        M(cx + r, cy);
        constexpr int kPieces = 96;
        for (int i = 1; i <= kPieces; ++i) {
            const float a = 6.2831853f * i / kPieces;
            L(cx + r * std::cos(a), cy + r * std::sin(a));
        }
        return *this;
    }
    Path& Box(float x, float y, float w, float h, float r) {
        M(x + r, y).L(x + w - r, y).Q(true, x + w, y + r).L(x + w, y + h - r).Q(false, x + w - r, y + h);
        return L(x + r, y + h).Q(true, x, y + h - r).L(x, y + r).Q(false, x + r, y);
    }
    // The controller's own place in the picture.
    Path& Held(float dx = 0.0f, float dy = 0.0f) {
        const float a = kTurn * 3.14159265f / 180.0f, c = std::cos(a) * kScale, s = std::sin(a) * kScale;
        for (Line& l : lines)
            for (Point& p : l) {
                const float x = p.x + dx, y = p.y + dy;
                p = {x * c - y * s + kAtX, x * s + y * c + kAtY};
            }
        return *this;
    }
    Path& Move(float dx, float dy) {
        for (Line& l : lines)
            for (Point& p : l)
                p.x += dx, p.y += dy;
        return *this;
    }
};

// ---- Pictures ----
using Plane = std::vector<float>;  // one number a pixel, 0..1

inline float PieceDistance(float x, float y, const Point& a, const Point& b) {
    const float dx = b.x - a.x, dy = b.y - a.y, l = dx * dx + dy * dy;
    const float t = l > 0.0f ? std::clamp(((x - a.x) * dx + (y - a.y) * dy) / l, 0.0f, 1.0f) : 0.0f;
    const float ex = x - a.x - t * dx, ey = y - a.y - t * dy;
    return std::sqrt(ex * ex + ey * ey);
}
// Each pixel's distance to the lines in units, as far as reach (else reach).
inline Plane Distances(const Frame& f, const Shape& lines, float reach) {
    Plane d(static_cast<size_t>(f.w) * f.h, reach);
    for (const Line& l : lines)
        for (size_t i = 0; i + 1 < l.size(); ++i) {
            const Point a = l[i], b = l[i + 1];
            const auto col = [&](float x) { return static_cast<int>(std::floor((x - f.x0) * f.perUnit)); };
            const auto row = [&](float y) { return static_cast<int>(std::floor((y - f.y0) * f.perUnit)); };
            const int x0 = (std::max)(0, col((std::min)(a.x, b.x) - reach)), x1 = (std::min)(f.w - 1, col((std::max)(a.x, b.x) + reach) + 1);
            const int y0 = (std::max)(0, row((std::min)(a.y, b.y) - reach)), y1 = (std::min)(f.h - 1, row((std::max)(a.y, b.y) + reach) + 1);
            for (int y = y0; y <= y1; ++y)
                for (int x = x0; x <= x1; ++x) {
                    float& at = d[static_cast<size_t>(y) * f.w + x];
                    at = (std::min)(at, PieceDistance(f.x0 + (x + 0.5f) / f.perUnit, f.y0 + (y + 0.5f) / f.perUnit, a, b));
                }
        }
    return d;
}
// A line drawn this wide, round at its ends and corners (joints: square ends are the caller's, by a Shape filled).
inline Plane Stroke(const Frame& f, const Shape& lines, float width) {
    const float half = width * 0.5f;
    Plane d = Distances(f, lines, half + 1.5f / f.perUnit);
    for (float& v : d)
        v = std::clamp(0.5f + (half - v) * f.perUnit, 0.0f, 1.0f);
    return d;
}
// A shape filled; fatter: that much further out all round.
inline Plane Fill(const Frame& f, const Shape& shape, float fatter = 0.0f) {
    Plane d = Distances(f, shape, fatter + 1.5f / f.perUnit);
    std::vector<float> cuts;
    for (int y = 0; y < f.h; ++y) {
        const float at = f.y0 + (y + 0.5f) / f.perUnit;
        cuts.clear();
        for (const Line& l : shape)
            for (size_t i = 0; i + 1 < l.size(); ++i)
                if ((l[i].y <= at) != (l[i + 1].y <= at))
                    cuts.push_back(l[i].x + (at - l[i].y) / (l[i + 1].y - l[i].y) * (l[i + 1].x - l[i].x));
        std::sort(cuts.begin(), cuts.end());
        size_t passed = 0;
        for (int x = 0; x < f.w; ++x) {
            const float ax = f.x0 + (x + 0.5f) / f.perUnit;
            while (passed < cuts.size() && cuts[passed] <= ax)
                ++passed;
            float& v = d[static_cast<size_t>(y) * f.w + x];
            v = std::clamp(0.5f + (((passed & 1) ? v : -v) + fatter) * f.perUnit, 0.0f, 1.0f);
        }
    }
    return d;
}
inline Plane Blur(const Frame& f, const Plane& in, float sigmaUnits) {
    const float sigma = sigmaUnits * f.perUnit;
    const int reach = static_cast<int>(std::ceil(3.0f * sigma));
    std::vector<float> weight(static_cast<size_t>(reach) + 1);
    float sum = 0.0f;
    for (int i = 0; i <= reach; ++i) {
        weight[i] = std::exp(-0.5f * i * i / (sigma * sigma));
        sum += i ? 2.0f * weight[i] : weight[i];
    }
    for (float& w : weight)
        w /= sum;
    Plane across(in.size(), 0.0f), out(in.size(), 0.0f);
    for (int y = 0; y < f.h; ++y)
        for (int x = 0; x < f.w; ++x)
            if (const float v = in[static_cast<size_t>(y) * f.w + x]; v != 0.0f)
                for (int i = (std::max)(-reach, -x); i <= (std::min)(reach, f.w - 1 - x); ++i)
                    across[static_cast<size_t>(y) * f.w + x + i] += v * weight[i < 0 ? -i : i];
    for (int y = 0; y < f.h; ++y)
        for (int i = (std::max)(-reach, -y); i <= (std::min)(reach, f.h - 1 - y); ++i) {
            const float w = weight[i < 0 ? -i : i];
            const float* const from = &across[static_cast<size_t>(y + i) * f.w];
            float* const to = &out[static_cast<size_t>(y) * f.w];
            for (int x = 0; x < f.w; ++x)
                to[x] += from[x] * w;
        }
    return out;
}

// Four numbers a pixel, the colour times its alpha (premultiplied), in the screen's gamma or in linear light.
struct Picture {
    Frame f;
    std::vector<float> at;
    explicit Picture(const Frame& frame) : f(frame), at(static_cast<size_t>(frame.w) * frame.h * 4, 0.0f) {}
    // One colour laid over what's there, by its cover.
    void Over(const Rgb& c, const Plane& cover, float opacity = 1.0f) {
        for (size_t i = 0; i < cover.size(); ++i)
            Lay(&at[i * 4], c, cover[i] * opacity);
    }
    void Over(const Picture& p) {
        for (size_t i = 0; i < at.size(); i += 4) {
            const float left = 1.0f - p.at[i + 3];
            for (int k = 0; k < 4; ++k)
                at[i + k] = p.at[i + k] + at[i + k] * left;
        }
    }
    static void Lay(float* to, const Rgb& c, float a) {
        const float left = 1.0f - a;
        to[0] = c.r * a + to[0] * left, to[1] = c.g * a + to[1] * left, to[2] = c.b * a + to[2] * left, to[3] = a + to[3] * left;
    }
    template <class Curve>
    void Through(Curve&& curve) {
        for (size_t i = 0; i < at.size(); i += 4)
            if (const float a = at[i + 3]; a > 0.0f)
                for (int k = 0; k < 3; ++k)
                    at[i + k] = curve((std::min)(1.0f, at[i + k] / a)) * a;
    }
    Plane Alpha() const {
        Plane a(at.size() / 4);
        for (size_t i = 0; i < a.size(); ++i)
            a[i] = at[i * 4 + 3];
        return a;
    }
    // As a texture has it.
    std::vector<uint8_t> Bytes() const {
        std::vector<uint8_t> b(at.size());
        for (size_t i = 0; i < at.size(); ++i)
            b[i] = static_cast<uint8_t>(std::clamp(at[i], 0.0f, 1.0f) * 255.0f + 0.5f);
        return b;
    }
};
inline Rgb Turned(const Rgb& c) { return {ToLinear(c.r), ToLinear(c.g), ToLinear(c.b)}; }

// The drawing's two glows round a picture (its filters "txtglow" and "hot"): the wide one twice, the near one, the picture itself.
struct Glow {
    float wide, close;      // their blurs, in units of the group they're drawn in
    uint32_t wideColour, nearColour;
    float nearOpacity;
};
constexpr Glow kTextGlow{9.0f, 3.0f, 0x0a82dc, 0x4db2ff, 0.9f}, kHotGlow{14.0f, 5.0f, 0x2aa4ff, 0x8fd4ff, 1.0f};
inline Picture Glowing(Picture source, const Glow& g, float scale = 1.0f) {
    const Plane alpha = source.Alpha(), wide = Blur(source.f, alpha, g.wide * scale), close = Blur(source.f, alpha, g.close * scale);
    Picture out(source.f);
    const Rgb out_ = Turned(Hex(g.wideColour));
    out.Over(out_, wide);
    out.Over(out_, wide);
    out.Over(Turned(Hex(g.nearColour)), close, g.nearOpacity);
    source.Through(ToLinear);
    out.Over(source);
    out.Through(ToGamma);
    return out;
}

// ---- The letters: the capitals the words need, 54 units high as the drawing sets them (a capital is 38.3 tall, y 0 the line they stand on) ----
struct Letter {
    char c;
    float wide;  // how far on the next one starts, before the spacing
};
inline constexpr Letter kLetters[] = {{'G', 34.9f}, {'R', 35.2f}, {'I', 14.9f}, {'P', 33.6f}, {'T', 26.0f}, {'E', 32.3f}, {'H', 36.7f},
                                      {'O', 34.9f}, {'L', 31.0f}, {'D', 35.4f}, {'A', 35.0f}, {' ', 13.2f}};
constexpr float kSpacing = 3.0f, kTall = 38.3f;
inline float WideOf(char c) {
    for (const Letter& l : kLetters)
        if (l.c == c)
            return l.wide;
    return 0.0f;
}
inline bool Drawable(const char* text) {
    for (; *text; ++text)
        if (WideOf(*text) == 0.0f)
            return false;
    return true;
}
inline float TextWide(const char* text) {
    float w = 0.0f;
    for (; *text; ++text)
        w += WideOf(*text) + kSpacing;
    return w;
}
inline Shape LetterShape(char c) {
    constexpr float T = -kTall, S = 6.4f, B = 6.0f;  // the top, an upright's width, a bar's
    Path p;
    const auto box = [&p](float x0, float y0, float x1, float y1) { p.M(x0, y0).L(x1, y0).L(x1, y1).L(x0, y1).Z(); };
    switch (c) {
    case 'G':
        p.M(3.8f, -24.4f).Q(false, 17.5f, T - 0.4f).Q(true, 30.9f, -27.2f).L(24.2f, -27.2f).C(23.2f, -30.6f, 20.4f, -32.3f, 17.5f, -32.3f);
        p.Q(true, 10.3f, -24.4f).L(10.3f, -13.0f).Q(false, 17.5f, -5.9f).Q(true, 24.7f, -13.8f).L(24.7f, -15.0f).L(17.9f, -15.0f).L(17.9f, -21.0f);
        p.L(31.2f, -21.0f).L(31.2f, -14.0f).Q(false, 17.5f, 0.4f).Q(true, 3.8f, -13.0f).Z();
        break;
    case 'R':
        p.M(4.5f, 0).L(4.5f, T).L(20.9f, T).Q(true, 31.4f, -27.1f).C(31.4f, -21.8f, 28.6f, -17.6f, 24.0f, -16.2f).L(33.0f, 0).L(25.4f, 0).L(17.0f, -15.7f);
        p.L(10.9f, -15.7f).L(10.9f, 0).Z();
        p.M(10.9f, -32.3f).L(20.4f, -32.3f).Q(true, 24.8f, -27.1f).Q(false, 20.4f, -21.7f).L(10.9f, -21.7f).Z();
        break;
    case 'I': box(4.2f, T, 4.2f + S, 0); break;
    case 'P':
        p.M(4.4f, 0).L(4.4f, T).L(19.8f, T).Q(true, 31.3f, -26.5f).Q(false, 19.8f, -14.8f).L(10.8f, -14.8f).L(10.8f, 0).Z();
        p.M(10.8f, -32.3f).L(19.8f, -32.3f).Q(true, 24.9f, -26.5f).Q(false, 19.8f, -20.8f).L(10.8f, -20.8f).Z();
        break;
    case 'T': p.M(-0.8f, T).L(26.8f, T).L(26.8f, T + B).L(16.2f, T + B).L(16.2f, 0).L(9.8f, 0).L(9.8f, T + B).L(-0.8f, T + B).Z(); break;
    case 'E':
        p.M(4.4f, 0).L(4.4f, T).L(29.6f, T).L(29.6f, T + B).L(10.8f, T + B).L(10.8f, -22.0f).L(26.7f, -22.0f).L(26.7f, -16.0f).L(10.8f, -16.0f);
        p.L(10.8f, -B).L(29.6f, -B).L(29.6f, 0).Z();
        break;
    case 'H':
        p.M(4.5f, 0).L(4.5f, T).L(10.9f, T).L(10.9f, -22.0f).L(25.9f, -22.0f).L(25.9f, T).L(32.3f, T).L(32.3f, 0).L(25.9f, 0).L(25.9f, -16.0f);
        p.L(10.9f, -16.0f).L(10.9f, 0).Z();
        break;
    case 'O':
        p.M(3.7f, -24.8f).Q(false, 17.5f, T - 0.4f).Q(true, 31.2f, -24.8f).L(31.2f, -13.4f).Q(false, 17.5f, 0.4f).Q(true, 3.7f, -13.4f).Z();
        p.M(10.2f, -24.8f).Q(false, 17.5f, -32.4f).Q(true, 24.7f, -24.8f).L(24.7f, -13.4f).Q(false, 17.5f, -5.9f).Q(true, 10.2f, -13.4f).Z();
        break;
    case 'L': p.M(4.5f, 0).L(4.5f, T).L(10.9f, T).L(10.9f, -B).L(29.6f, -B).L(29.6f, 0).Z(); break;
    case 'D':
        p.M(4.5f, 0).L(4.5f, T).L(17.2f, T).Q(true, 31.7f, -24.7f).L(31.7f, -13.4f).Q(false, 17.2f, 0).Z();
        p.M(10.9f, -32.3f).L(17.2f, -32.3f).Q(true, 25.2f, -24.7f).L(25.2f, -13.4f).Q(false, 17.2f, -B).L(10.9f, -B).Z();
        break;
    case 'A':
        p.M(0.9f, 0).L(15.2f, T).L(19.7f, T).L(34.1f, 0).L(27.3f, 0).L(24.8f, -7.3f).L(10.0f, -7.3f).L(7.5f, 0).Z();
        p.M(17.5f, -28.4f).L(12.2f, -13.3f).L(22.8f, -13.3f).Z();
        break;
    default: break;
    }
    return p.lines;
}
// A word standing on y with its middle at 0, as the drawing's text is set (its last letter's spacing counted in).
inline Shape Word(const char* text, float y) {
    Shape s;
    float x = -0.5f * TextWide(text);
    for (; *text; ++text) {
        Path p;
        p.lines = LetterShape(*text);
        p.Move(x, y);
        s.insert(s.end(), p.lines.begin(), p.lines.end());
        x += WideOf(*text) + kSpacing;
    }
    return s;
}

// ---- The layers ----
enum Layer : int {
    kLayerRing,        // the blue disc, the ring's glow and its thin line
    kLayerController,  // the controller, its body the soft blue, without its grip
    kLayerGripLit,     // the grip, lit
    kLayerGripDark,    // ... and dark: only its line
    kLayerArrow,       // the small arrow at the grip
    kLayerTriggerLit,  // the trigger, lit
    kLayers
};
// The arrow moved from the grip to the trigger, and the second one of a tap beside the first, in the picture's units.
constexpr float kSecondArrow[2] = {-22.14f, -3.11f}, kTriggerArrow[2] = {17.6f, -125.2f};

inline Picture RingLayer(const Frame& f = {}) {
    Picture p(f);
    for (int y = 0; y < f.h; ++y)
        for (int x = 0; x < f.w; ++x) {
            const float ux = f.x0 + (x + 0.5f) / f.perUnit, uy = f.y0 + (y + 0.5f) / f.perUnit, r = std::sqrt(ux * ux + uy * uy) / 150.0f;
            if (r >= 1.0f)
                continue;
            // #03101d 0.72 in the middle, #062039 0.55 at 0.8 of the way, #0b3a63 0 at the edge.
            const Rgb a = r < 0.8f ? Hex(0x03101d) : Hex(0x062039), b = r < 0.8f ? Hex(0x062039) : Hex(0x0b3a63);
            const float oa = r < 0.8f ? 0.72f : 0.55f, ob = r < 0.8f ? 0.55f : 0.0f, t = r < 0.8f ? r / 0.8f : (r - 0.8f) / 0.2f;
            Picture::Lay(&p.at[(static_cast<size_t>(y) * f.w + x) * 4], {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t}, oa + (ob - oa) * t);
        }
    Path ring;
    ring.Circle(0, 0, kRing);
    const Plane wide = Stroke(f, ring.lines, 17.0f), b = Blur(f, wide, 20.0f), a = Blur(f, wide, 5.0f);
    // (The glow is one colour, so its merges keep that colour in any light: only its cover adds up.)
    Plane glow(b.size());
    for (size_t i = 0; i < glow.size(); ++i)
        glow[i] = 1.0f - (1.0f - b[i]) * (1.0f - b[i]) * (1.0f - a[i]);
    p.Over(Hex(0x2f8fe6), glow);
    p.Over(Hex(0x66b8ff), Stroke(f, ring.lines, 5.0f), 0.55f);
    return p;
}
inline Path TriggerPath() { return Path().M(-34, -99).C(-38, -124, -12, -134, 6, -126).C(13, -122, 16, -115, 15, -108); }
inline Path BodyPath() {
    return Path().M(-44, -36).C(-62, -62, -52, -99, -14, -105).C(26, -110, 56, -90, 54, -56).C(53, -36, 41, -26, 39, -8).L(35, 84).C(34, 101, 22, 109, 6, 109)
        .C(-10, 109, -20, 101, -21, 84).L(-24, -4).C(-26, -18, -36, -24, -44, -36).Z();
}
inline Picture ControllerLayer(const Frame& f = {}) {
    Picture p(f);
    const Rgb line = Hex(0xf1f8ff);
    const float width = 6.5f * kScale;
    p.Over(line, Stroke(f, TriggerPath().Held().lines, width));
    const Shape body = BodyPath().Held().lines;
    p.Over(Hex(0x071c30), Fill(f, body), 0.55f);
    p.Over(line, Stroke(f, body, width));
    p.Over(line, Stroke(f, Path().Circle(-11, -66, 19).Held().lines, width));
    p.Over(line, Fill(f, Path().Circle(-11, -66, 7).Held().lines));
    p.Over(line, Fill(f, Path().Circle(29, -79, 6).Held().lines));
    p.Over(line, Fill(f, Path().Circle(31, -55, 6).Held().lines));
    return Glowing(std::move(p), kTextGlow, kScale);
}
inline Path GripPath() { return Path().Box(-40, 0, 24, 66, 11); }
inline Picture GripLayer(bool lit, const Frame& f = {}) {
    Picture p(f);
    const Shape grip = GripPath().Held().lines;
    if (lit) {
        p.Over(Hex(0xd7efff), Fill(f, grip));
        p.Over(Hex(0xffffff), Stroke(f, grip, 3.0f * kScale));
        return Glowing(std::move(p), kHotGlow, kScale);
    }
    p.Over(Hex(0x071c30), Fill(f, grip), 0.75f);
    p.Over(Hex(0x9cc4e6), Stroke(f, grip, 4.0f * kScale));
    return p;
}
inline Picture ArrowLayer(const Frame& f = {}) {
    Picture p(f);
    p.Over(Hex(0xa9dcff), Stroke(f, Path().M(-76, 17).L(-58, 33).L(-76, 49).Held().lines, 7.0f * kScale));
    return Glowing(std::move(p), kTextGlow, kScale);
}
inline Picture TriggerLayer(const Frame& f = {}) {
    Picture p(f);
    const Shape trigger = Path(TriggerPath()).L(-14, -105).Z().Held().lines;
    p.Over(Hex(0xd7efff), Fill(f, trigger));
    p.Over(Hex(0xffffff), Stroke(f, trigger, 6.5f * kScale));
    return Glowing(std::move(p), kHotGlow, kScale);
}
inline Picture LayerOf(int layer) {
    switch (layer) {
    case kLayerRing: return RingLayer();
    case kLayerController: return ControllerLayer();
    case kLayerGripLit: return GripLayer(true);
    case kLayerGripDark: return GripLayer(false);
    case kLayerArrow: return ArrowLayer();
    default: return TriggerLayer();
    }
}

// ---- The words in their brackets ----
// The label's picture: its own middle 0,0 (212 under the ring's; 232 under a tap's, clear of its rings).
constexpr int kLabelW = 560, kLabelH = 160;
inline Frame LabelFrame() { return {kLabelW, kLabelH, -0.5f * kLabelW / kPerUnit, -0.5f * kLabelH / kPerUnit, kPerUnit}; }
// How far from the middle the brackets stand (their inner ends; the outer 14 on): the drawing's for its three, else the word's width and its air.
inline float BracketAt(const char* text) {
    if (std::strcmp(text, "GRIP") == 0)
        return 74.0f;
    if (std::strcmp(text, "HOLD GRIP") == 0)
        return 150.0f;
    if (std::strcmp(text, "TAP GRIP") == 0)
        return 132.0f;
    return std::floor(0.5f * TextWide(text) + 9.0f);
}
constexpr float kFatter = 0.4f;  // (the drawing's own bold: its uprights 7.2 wide where the letters above have 6.4)
inline Picture LabelPicture(const char* text) {
    const Frame f = LabelFrame();
    Picture p(f);
    const float in = BracketAt(text), out = in + 14.0f, h = 3.5f;
    // (Square ends and sharp corners, 7 wide: filled, not stroked.)
    Path b;
    for (float s : {-1.0f, 1.0f})
        b.M(s * in, -29 - h).L(s * (out + h), -29 - h).L(s * (out + h), 29 + h).L(s * in, 29 + h).L(s * in, 29 - h).L(s * (out - h), 29 - h).L(s * (out - h), -29 + h)
            .L(s * in, -29 + h).Z();
    p.Over(Hex(0xf4faff), Fill(f, b.lines));
    p.Over(Hex(0xf4faff), Fill(f, Word(text, 18.0f), kFatter));
    return Glowing(std::move(p), kTextGlow);
}
// Any words of the game's beside a prompt ("BREACH", "TO PICK UP M416"), from their cover as the PC's own text drawing gives it: the same white and glow.
inline Picture SentencePicture(int w, int h, const Plane& cover) {
    Picture p(Frame{w, h, -0.5f * w / kPerUnit, -0.5f * h / kPerUnit, kPerUnit});
    p.Over(Hex(0xf4faff), cover);
    return Glowing(std::move(p), kTextGlow, 0.7f);
}

// ---- A texture's smaller copies, each half the one before, averaged as they are (premultiplied) ----
inline std::vector<std::vector<uint8_t>> Smaller(std::vector<uint8_t> full, int w, int h, int most = 7) {
    std::vector<std::vector<uint8_t>> all;
    all.push_back(std::move(full));
    while (static_cast<int>(all.size()) < most && w > 1 && h > 1) {
        const std::vector<uint8_t>& from = all.back();
        const int nw = w / 2, nh = h / 2;
        std::vector<uint8_t> to(static_cast<size_t>(nw) * nh * 4);
        for (int y = 0; y < nh; ++y)
            for (int x = 0; x < nw; ++x)
                for (int k = 0; k < 4; ++k) {
                    const size_t a = (static_cast<size_t>(2 * y) * w + 2 * x) * 4 + k;
                    to[(static_cast<size_t>(y) * nw + x) * 4 + k] = static_cast<uint8_t>((from[a] + from[a + 4] + from[a + w * 4] + from[a + w * 4 + 4] + 2) / 4);
                }
        all.push_back(std::move(to));
        w = nw, h = nh;
    }
    return all;
}

}  // namespace gripiconart
