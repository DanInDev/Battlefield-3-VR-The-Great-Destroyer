#include "vrpaint.h"

#include <windows.h>
#include <objidl.h>

#include <algorithm>
#include <cmath>
#include <string>

namespace Gdiplus {
using std::max;
using std::min;
}
#include <gdiplus.h>

#include "vignette.h"

#pragma comment(lib, "gdiplus.lib")

namespace vrpaint {
namespace {

using namespace Gdiplus;
using vrpanel::Box;

float Linear(float c) { return c <= 0.04045f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f); }
float Encoded(float c) { return c <= 0.0031308f ? c * 12.92f : 1.055f * std::pow(c, 1.0f / 2.4f) - 0.055f; }

// A straight colour's byte times an alpha's in linear light, encoded again.
const uint8_t* Times() {
    static const std::vector<uint8_t> s_table = [] {
        std::vector<uint8_t> t(65536);
        for (int a = 0; a < 256; ++a)
            for (int c = 0; c < 256; ++c)
                t[a * 256 + c] = static_cast<uint8_t>(std::lround(255.0f * Encoded(Linear(c / 255.0f) * (a / 255.0f))));
        return t;
    }();
    return s_table.data();
}
uint32_t Dotted(float r, float g, float b, float a) {
    const uint32_t alpha = static_cast<uint32_t>(std::lround(255.0f * std::clamp(a, 0.0f, 1.0f)));
    const uint8_t* t = Times() + alpha * 256;
    const auto at = [&](float c) { return static_cast<uint32_t>(t[static_cast<int>(std::lround(255.0f * std::clamp(c, 0.0f, 1.0f)))]); };
    return alpha << 24 | at(r) << 16 | at(g) << 8 | at(b);
}

bool Started() {
    static const bool s_ok = [] {
        ULONG_PTR token = 0;
        GdiplusStartupInput in;
        return GdiplusStartup(&token, &in, nullptr) == Ok;
    }();
    return s_ok;
}

const Color kWhite(255, 244, 250, 255), kBlue(255, 102, 184, 255), kDim(255, 143, 180, 212), kLabel(255, 211, 230, 246), kDark(255, 3, 14, 26);
Color With(const Color& c, int alpha) { return Color(static_cast<BYTE>(alpha), c.GetR(), c.GetG(), c.GetB()); }
Color Faint(const Color& c, bool live) { return live ? c : With(c, 95); }

struct Painter {
    Graphics& g;
    FontFamily family;
    explicit Painter(Graphics& graphics) : g(graphics), family(L"Bahnschrift") {}
    const FontFamily* Family() const { return family.IsAvailable() ? &family : FontFamily::GenericSansSerif(); }

    enum Side { kLeft, kMiddle, kRight };
    void Text(const std::wstring& t, float x, float middle, float size, const Color& c, Side side = kLeft, int style = FontStyleRegular) {
        const Font font(Family(), size, style, UnitPixel);
        StringFormat f(StringFormat::GenericTypographic());
        f.SetAlignment(side == kLeft ? StringAlignmentNear : side == kMiddle ? StringAlignmentCenter : StringAlignmentFar);
        f.SetLineAlignment(StringAlignmentCenter);
        const SolidBrush brush(c);
        g.DrawString(t.c_str(), static_cast<int>(t.size()), &font, PointF(x, middle + size * 0.05f), &f, &brush);
    }
    // Where each letter of a line stands, `apart` from the last; the line is as wide as its end less `apart`.
    std::vector<float> Letters(const std::wstring& t, float size, float apart, int style) {
        const Font font(Family(), size, style, UnitPixel);
        StringFormat f(StringFormat::GenericTypographic());
        f.SetFormatFlags(f.GetFormatFlags() | StringFormatFlagsMeasureTrailingSpaces);
        std::vector<float> at(t.size() + 1, 0.0f);
        for (size_t i = 0; i < t.size(); ++i) {
            RectF box;
            g.MeasureString(t.c_str(), static_cast<int>(i + 1), &font, PointF(0, 0), &f, &box);
            at[i + 1] = box.Width + apart * (i + 1);
        }
        return at;
    }
    // ... its letters apart by `apart`. How wide it is.
    float Spaced(const std::wstring& t, float x, float middle, float size, float apart, const Color& c, Side side = kLeft, int style = FontStyleRegular) {
        const std::vector<float> at = Letters(t, size, apart, style);
        const float wide = at.back() - apart, left = side == kLeft ? x : side == kMiddle ? x - 0.5f * wide : x - wide;
        for (size_t i = 0; i < t.size(); ++i)
            Text(t.substr(i, 1), left + at[i], middle, size, c, kLeft, style);
        return wide;
    }
    void Line(float x0, float y0, float x1, float y1, const Color& c, float wide) {
        Pen pen(c, wide);
        pen.SetStartCap(LineCapRound), pen.SetEndCap(LineCapRound);
        g.DrawLine(&pen, x0, y0, x1, y1);
    }
    void Fill(const Box& b, const Color& c) {
        const SolidBrush brush(c);
        g.FillRectangle(&brush, b.left, b.top, b.right - b.left, b.bottom - b.top);
    }
    void Frame(const Box& b, const Color& c, float wide) {
        const Pen pen(c, wide);
        g.DrawRectangle(&pen, b.left, b.top, b.right - b.left, b.bottom - b.top);
    }
    void Glow(const Box& b, const Color& c, float reach) {
        for (float w = reach; w > 1.5f; w *= 0.66f)
            Frame(b, With(c, 22), w);
    }
    void Corners(const Box& b, float arm, float wide, const Color& c) {
        const Pen pen(c, wide);
        for (int i = 0; i < 4; ++i) {
            const float x = i & 1 ? b.right : b.left, y = i & 2 ? b.bottom : b.top, dx = i & 1 ? -arm : arm, dy = i & 2 ? -arm : arm;
            const PointF p[3] = {{x + dx, y}, {x, y}, {x, y + dy}};
            g.DrawLines(&pen, p, 3);
        }
    }
    void Chevron(float x, float y, int way, float size, const Color& c) {
        Pen pen(c, 5.0f);
        pen.SetStartCap(LineCapRound), pen.SetEndCap(LineCapRound), pen.SetLineJoin(LineJoinRound);
        const PointF p[3] = {{x - way * size * 0.4f, y - size}, {x + way * size * 0.6f, y}, {x - way * size * 0.4f, y + size}};
        g.DrawLines(&pen, p, 3);
    }
};

std::wstring Wide(const std::string& s) { return std::wstring(s.begin(), s.end()); }
Box In(const Box& b, float x, float y) { return {b.left + x, b.top + y, b.right - x, b.bottom - y}; }

}  // namespace

bool Panel(Picture& out, const vrpanel::Values& now, bool any, const vrpanel::State& state, int pressed) {
    if (!Started())
        return false;
    out.width = static_cast<int>(std::lround(vrpanel::kWidth * kPanelScale));
    out.height = static_cast<int>(std::lround(vrpanel::kHeightAll * kPanelScale));
    out.dots.assign(static_cast<size_t>(out.width) * out.height, 0);
    Bitmap map(out.width, out.height, out.width * 4, PixelFormat32bppPARGB, reinterpret_cast<BYTE*>(out.dots.data()));
    {
        Graphics g(&map);
        if (map.GetLastStatus() != Ok || g.GetLastStatus() != Ok)
            return false;
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetTextRenderingHint(TextRenderingHintAntiAlias);
        g.ScaleTransform(kPanelScale, kPanelScale);
        Painter p(g);
        const Box whole{0, 0, vrpanel::kWidth, vrpanel::kHeightAll};
        const LinearGradientBrush glass(PointF(0, 0), PointF(0, whole.bottom + 1), Color(240, 5, 28, 48), Color(240, 3, 13, 24));
        g.FillRectangle(&glass, 0.0f, 0.0f, whole.right, whole.bottom);
        const Box frame = In(whole, 5, 5);
        p.Glow(frame, Color(255, 47, 143, 230), 12.0f);
        p.Frame(frame, With(kBlue, 200), 2.0f);
        p.Corners(frame, 42.0f, 7.0f, kWhite);
        p.Spaced(L"VR SETTINGS", vrpanel::kSide, 68.0f, 58.0f, 9.0f, kWhite, Painter::kLeft, FontStyleBold);
        const float left = vrpanel::kSide, right = vrpanel::kWidth - vrpanel::kSide;
        p.Line(left, vrpanel::kHead - 3.0f, right, vrpanel::kHead - 3.0f, Color(255, 43, 110, 168), 3.0f);

        for (int row = 0; row < vrpanel::kRows; ++row) {
            const Box b = vrpanel::RowBox(row);
            const bool live = vrpanel::Live(row, now, any), lit = row == state.lit && live;
            const float mid = b.Middle();
            const std::wstring name = Wide(vrpanel::Name(row));
            if (vrpanel::Presses(row)) {
                // A button; RETURN TO DEFAULT the quieter one.
                const bool loud = row == vrpanel::kRecenter || lit;
                const Box k{left, b.top + 7.0f, right, b.bottom - 5.0f};
                p.Fill(k, lit ? Color(200, 24, 110, 190) : With(Color(255, 31, 134, 220), loud ? 62 : 16));
                p.Frame(k, With(lit ? kWhite : kBlue, loud ? 215 : live ? 110 : 45), 3.0f);
                p.Spaced(row == vrpanel::kRecenter && state.ahead > 0 ? L"LOOK AHEAD  " + std::to_wstring(state.ahead) : row == pressed ? L"DONE" : name, 0.5f * (left + right), k.Middle(), loud ? vrpanel::kLetter : vrpanel::kPick, 4.0f,
                         row == pressed || loud ? kWhite : Faint(kDim, live), Painter::kMiddle, loud ? FontStyleBold : FontStyleRegular);
                continue;
            }
            if (lit) {
                const Box r{b.left + 8.0f, b.top + 4.0f, b.right - 8.0f, b.bottom - 4.0f};
                const LinearGradientBrush fill(PointF(r.left - 1, 0), PointF(r.right + 1, 0), Color(190, 24, 110, 190), Color(90, 14, 66, 120));
                g.FillRectangle(&fill, r.left, r.top, r.right - r.left, r.bottom - r.top);
                p.Fill({r.left, r.top, r.left + 6.0f, r.bottom}, kWhite);
            } else if (row && row - 1 != state.lit) {
                p.Line(left, b.top, right, b.top, Color(255, 27, 69, 108), 2.2f);
            }
            const bool twoLines = row == vrpanel::kResolution, tank = row == vrpanel::kTank;
            p.Spaced(name, left, tank ? b.top + vrpanel::kTankName : twoLines ? mid - 14.0f : mid, vrpanel::kLetter, 1.9f, Faint(lit ? kWhite : Color(255, 220, 236, 249), live));
            if (twoLines)  // (the game makes its pictures as it starts: said before it's picked, and louder after)
                p.Spaced(state.restart ? L"RESTART THE GAME" : L"FROM THE NEXT START", left + 2.0f, mid + 25.0f, 27.0f, 1.0f, state.restart ? kWhite : lit ? kLabel : kDim,
                         Painter::kLeft, state.restart ? FontStyleBold : FontStyleRegular);
            if (tank)  // (what MOTION is, said before it's picked; how it goes, after)
                p.Spaced(now.tank > 0.5f ? L"HOLD GRIP AND TILT. THE THUMBSTICKS WORK TOO" : L"MOTION: HOLD GRIP AND TILT THE TANK'S STICKS", left + 2.0f, b.top + vrpanel::kTankHelp,
                         27.0f, 1.0f, lit ? kLabel : kDim);
            const char* const* words = nullptr;
            const int n = vrpanel::Options(row, &words);
            if (row == vrpanel::kHud) {
                const bool on = now.hud > 0.5f;
                const float high = 28.0f, wide = 116.0f, x = right - wide;
                p.Spaced(on ? L"ON" : L"OFF", x - 22.0f, mid, vrpanel::kPick, 1.4f, kWhite, Painter::kRight, FontStyleBold);
                GraphicsPath pill;
                pill.AddArc(x, mid - high, 2 * high, 2 * high, 90, 180);
                pill.AddArc(right - 2 * high, mid - high, 2 * high, 2 * high, 270, 180);
                pill.CloseFigure();
                const SolidBrush in(on ? Color(255, 31, 134, 220) : Color(160, 4, 18, 31)), knob(on ? kWhite : kDim);
                const Pen edge(on ? kWhite : kDim, 5.0f);
                g.FillPath(&in, &pill);
                g.DrawPath(&edge, &pill);
                g.FillEllipse(&knob, (on ? right - high : x + high) - 16.5f, mid - 16.5f, 33.0f, 33.0f);
            } else if (n > 0) {
                const int is = std::min(static_cast<int>(std::lround(vrpanel::Of(now, row))), n - 1);  // (-1: none of them underlined)
                const float at = tank ? b.top + vrpanel::kTankPicks : mid;
                for (int i = 0; i < n; ++i) {
                    const Box o = vrpanel::OptionBox(row, i);
                    const Color& c = i == is ? kWhite : lit ? kLabel : kDim;
                    const int style = i == is ? FontStyleBold : FontStyleRegular;
                    std::wstring word = Wide(words[i]), remark;  // (what a pick has in brackets stands smaller beside it, on the same foot)
                    if (const size_t bracket = word.find(L" ("); bracket != std::wstring::npos)
                        remark = word.substr(bracket + 1), word.resize(bracket);
                    constexpr float kRemark = 26.0f, kBeside = 13.0f;
                    const float first = p.Letters(word, vrpanel::kPick, 1.4f, style).back() - 1.4f;
                    const float wide = first + (remark.empty() ? 0.0f : kBeside + p.Letters(remark, kRemark, 0.8f, style).back() - 0.8f), from = 0.5f * (o.left + o.right - wide);
                    p.Spaced(word, from, at, vrpanel::kPick, 1.4f, c, Painter::kLeft, style);
                    if (!remark.empty())
                        p.Spaced(remark, from + first + kBeside, at + 0.35f * (vrpanel::kPick - kRemark), kRemark, 0.8f, c, Painter::kLeft, style);
                    if (i == is)
                        p.Line(from, at + 31.0f, from + wide, at + 31.0f, kBlue, 6.0f);
                }
            } else if (vrpanel::Slides(row)) {
                const vrpanel::Range& r = vrpanel::kRange[row];
                const float v = vrpanel::Of(now, row), share = std::clamp((v - r.least) / (r.most - r.least), 0.0f, 1.0f);
                const float from = vrpanel::kSlideLeft, across = vrpanel::kSlideRight - from, x = from + share * across;
                const Color quiet = Faint(Color(255, 58, 109, 155), live);
                if (lit)  // (its number while it's pointed at)
                    p.Text(std::to_wstring(std::lround(row == vrpanel::kVibration ? v * 100.0f : v)), from - 26.0f, mid, 34.0f, kWhite, Painter::kRight);
                p.Line(from, mid, from + across, mid, quiet, 5.5f);
                for (int i = 0; i <= 10; ++i)
                    p.Fill({from + i * across * 0.1f - 1.8f, mid + 23.0f, from + i * across * 0.1f + 1.8f, mid + 32.0f}, quiet);
                p.Line(from, mid, x, mid, Faint(kWhite, live), 9.5f);
                const SolidBrush knob(Color(255, 6, 33, 60));
                const Pen edge(live ? kWhite : Color(255, 80, 100, 120), 7.0f);
                g.FillEllipse(&knob, x - 19, mid - 19, 38.0f, 38.0f);
                g.DrawEllipse(&edge, x - 19, mid - 19, 38.0f, 38.0f);
            } else if (row == vrpanel::kHeight) {
                const Box less = vrpanel::LessBox(row), more = vrpanel::MoreBox(row);
                p.Chevron(less.left + 22.0f, mid, -1, 17.0f, now.height > vrpanel::kRange[row].least ? kBlue : With(kBlue, 70));
                p.Chevron(more.right - 22.0f, mid, 1, 17.0f, now.height < vrpanel::kRange[row].most ? kBlue : With(kBlue, 70));
                p.Spaced(Wide(vrpanel::Word(row, now.height)), 0.5f * (less.left + more.right), mid, vrpanel::kPick, 1.4f, kWhite, Painter::kMiddle, FontStyleBold);
            }
        }
        g.Flush(FlushIntentionSync);
    }
    // The colours times the alpha as GDI+ has them (in the encoded values), told again in linear light.
    const uint8_t* const times = Times();
    for (uint32_t& d : out.dots) {
        const uint32_t a = d >> 24;
        if (a == 255 || !d)
            continue;
        const auto c = [&](int shift) {
            const uint32_t v = a ? std::min(255u, ((d >> shift & 255u) * 255u + a / 2) / a) : 0u;
            return static_cast<uint32_t>(times[a * 256 + v]) << shift;
        };
        d = a << 24 | c(16) | c(8) | c(0);
    }
    return true;
}

void Beam(Picture& out) {
    out.width = 16, out.height = 128;
    out.dots.resize(static_cast<size_t>(out.width) * out.height);
    for (int y = 0; y < out.height; ++y)
        for (int x = 0; x < out.width; ++x) {
            const float off = std::fabs((x + 0.5f) / out.width * 2.0f - 1.0f), along = 1.0f - (y + 0.5f) / out.height;  // 0 at the hand
            const float core = std::clamp((0.42f - off) / 0.16f, 0.0f, 1.0f), glow = std::pow(1.0f - off, 2.0f) * 0.35f;
            const float there = std::clamp(along / 0.12f, 0.0f, 1.0f) * (0.45f + 0.5f * along);
            out.dots[static_cast<size_t>(y) * out.width + x] = Dotted(0.75f + 0.16f * core, 0.90f + 0.06f * core, 1.0f, std::max(core, glow) * there);
        }
}

void Dot(Picture& out) {
    out.width = out.height = 64;
    out.dots.resize(static_cast<size_t>(out.width) * out.height);
    for (int y = 0; y < out.height; ++y)
        for (int x = 0; x < out.width; ++x) {
            const float dx = (x + 0.5f) / 32.0f - 1.0f, dy = (y + 0.5f) / 32.0f - 1.0f, r = std::sqrt(dx * dx + dy * dy);
            const auto soft = [](float d) { return std::clamp(0.5f - d * 16.0f, 0.0f, 1.0f); };
            // (White in a blue ring, a soft glow round them.)
            const float middle = soft(r - 0.36f), ring = soft(std::fabs(r - 0.50f) - 0.14f), glow = std::pow(std::clamp(1.0f - r, 0.0f, 1.0f), 1.5f) * 0.8f;
            const float a = std::max({middle, ring, glow}), k = middle;
            out.dots[static_cast<size_t>(y) * out.width + x] = Dotted(0.08f + 0.92f * k, 0.50f + 0.50f * k, 0.88f + 0.12f * k, a);
        }
}

void Wand(Picture& out) {
    // A rounded, slimmer to its front, dark glass in a light edge; a bright ring at the front where the line begins.
    out.width = 96, out.height = 416;
    out.dots.resize(static_cast<size_t>(out.width) * out.height);
    const float half = out.width * 0.5f;
    for (int y = 0; y < out.height; ++y)
        for (int x = 0; x < out.width; ++x) {
            const float px = x + 0.5f - half, py = y + 0.5f, end = 34.0f, front = 26.0f;
            const float along = std::clamp((py - 44.0f) / (out.height - 44.0f - end - 12.0f), 0.0f, 1.0f), wide = front + (end - front) * along;
            const float cy = std::clamp(py, 44.0f, out.height - end - 12.0f);
            const float off = std::sqrt(px * px + (py - cy) * (py - cy)) - wide;  // how far outside its edge
            const auto soft = [](float d) { return std::clamp(0.5f - d, 0.0f, 1.0f); };
            const float body = soft(off), edge = soft(std::fabs(off + 2.5f) - 2.5f), glow = std::pow(std::clamp(1.0f - off / 12.0f, 0.0f, 1.0f), 2.0f) * 0.55f;
            const float ring = soft(std::fabs(std::sqrt(px * px + (py - 44.0f) * (py - 44.0f)) - 12.0f) - 3.0f);
            const float light = std::max(edge, ring), inside = body * (0.55f + 0.45f * (1.0f - std::fabs(px) / wide));
            const float a = std::max({light, body * 0.92f, off > 0.0f ? glow : 0.0f});
            const float r = light > 0.0f ? 0.05f + 0.90f * light : off > 0.0f ? 0.10f : 0.07f * inside, g = light > 0.0f ? 0.25f + 0.72f * light : off > 0.0f ? 0.52f : 0.30f * inside,
                        b = light > 0.0f ? 0.45f + 0.55f * light : off > 0.0f ? 0.90f : 0.52f * inside;
            out.dots[static_cast<size_t>(y) * out.width + x] = Dotted(r, g, b, a);
        }
}

void Vignette(Picture& out, int kind) {
    out.width = kVignetteAcross * kVignetteCell, out.height = kVignetteDown * kVignetteCell;
    out.dots.resize(static_cast<size_t>(out.width) * out.height);
    const float side = std::tan(kVignetteHalf * 0.01745329f);
    std::vector<uint8_t> line(1024);
    for (int s = 0; s < vignette::kSteps; ++s) {
        // (By the distance from the middle, once a step: 1024 of them out to the corner.)
        for (size_t i = 0; i < line.size(); ++i)
            line[i] = static_cast<uint8_t>(std::lround(
                255.0f * vignette::Dark(kind, static_cast<float>(s + 1) / vignette::kSteps, std::atan(i / 1023.0f * 1.4143f * side) * 57.29578f)));
        const int left = (s % kVignetteAcross) * kVignetteCell, top = (s / kVignetteAcross) * kVignetteCell;
        for (int y = 0; y < kVignetteCell; ++y)
            for (int x = 0; x < kVignetteCell; ++x) {
                const float dx = (x + 0.5f) / (kVignetteCell / 2) - 1.0f, dy = (y + 0.5f) / (kVignetteCell / 2) - 1.0f;
                const int at = std::min(1023, static_cast<int>(std::lround(std::sqrt(dx * dx + dy * dy) / 1.4143f * 1023.0f)));
                out.dots[static_cast<size_t>(top + y) * out.width + left + x] = static_cast<uint32_t>(line[at]) << 24;
            }
    }
}

}  // namespace vrpaint
