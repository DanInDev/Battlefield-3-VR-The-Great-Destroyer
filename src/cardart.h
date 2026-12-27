#pragma once
// The cards' pictures (cardshow.h): the player's own controller in gripicon's blue ring, large, the control he is to use lit in it and at work, arrows that say
// which way it goes, and the words under it. Made by code as gripiconart.h makes the grip sign, in the same units (the ring's radius 138, y down) and with its
// colours and glows; the controllers' shapes are measured ones (cardshapes.h).
//
// A picture is a handful of layers painted once, and where each stands at a moment of the animation (Sprites): the mod draws the layers on the card
// (carddraw.cpp), Compose lays them over each other here, alike. Pure: tools/cardshowtest.cpp runs it, tools/cardsheet.cpp writes sheets of them.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <utility>
#include <vector>

#include "cardkeys.h"
#include "cardshapes.h"
#include "gripiconart.h"
#include "tutorialart.h"

namespace cardart {

namespace ga = gripiconart;
namespace ta = tutorialart;
using cardkeys::Family;
using cardkeys::How;
using cardkeys::Key;
using cardkeys::Part;
using ga::Path;
using ga::Point;
using ga::Shape;

// ---- The canvas, every layer's ----
constexpr float kLeft = -256.0f, kTop = -186.0f, kWide = 512.0f, kHigh = 482.0f;  // units: the ring's middle 0,0; the words under it
constexpr float kWordsWide = 416.0f;                                             // a line of words is no wider
constexpr int kMostLines = 3;
constexpr float kLine1 = 190.0f, kLine2 = 234.0f;                                // the lines' middles; one line alone stands on the first
constexpr float kOfThree[kMostLines] = {184.0f, 222.0f, 254.0f};                 // ... and of three
constexpr float kPerUnit = 1.15f;                                                // the mod's: some 1.4 pixels of it for one of the headset's
inline ga::Frame Canvas(float perUnit) {
    ga::Frame f;
    f.w = (static_cast<int>(kWide * perUnit) + 3) & ~3, f.h = (static_cast<int>(kHigh * perUnit) + 3) & ~3;
    f.x0 = kLeft, f.y0 = kTop, f.perUnit = perUnit;
    return f;
}

inline void Box(float (&box)[4]) {  // the mod's canvas: left, top, right, bottom, by its whole pixels
    const ga::Frame f = Canvas(kPerUnit);
    box[0] = f.x0, box[1] = f.y0, box[2] = f.x0 + f.w / f.perUnit, box[3] = f.y0 + f.h / f.perUnit;
}
// A smaller piece of it, so far round 0,0, on the same pixels: the arrow, the ripple and the ring's line.
inline ga::Frame Around(const ga::Frame& f, float reach) {
    ga::Frame a = f;
    const int x = static_cast<int>(std::floor((-reach - f.x0) * f.perUnit)), y = static_cast<int>(std::floor((-reach - f.y0) * f.perUnit));
    a.w = a.h = static_cast<int>(std::ceil(2.0f * reach * f.perUnit)) + 2;
    a.x0 = f.x0 + x / f.perUnit, a.y0 = f.y0 + y / f.perUnit;
    return a;
}

enum Layer : int {
    kBase,    // the ring, the controller with every control dark, the words
    kLit,     // the control, lit (for both sides of a pair: the right one's)
    kArrow,   // an arrow by itself, about the canvas's own 0,0, pointing right
    kRipple,  // a ring of light, 30 units about 0,0; where both hands go away from the face or to it: what they carry, the two controllers and the screen
    kArc,     // the ring's line white all round: shown as far as it is swept
    kLayers
};
// One layer in the picture: turned about its own pivot, sized, and moved so that the pivot stands at `at`.
struct Sprite {
    int layer = kBase;
    float alpha = 1.0f;
    float white = 0.0f;               // brighter, 0..1: as it is pressed
    float sweep = -1.0f;              // 0..1: only so far clockwise from the top (kArc); under 0 whole
    float pivot[2] = {}, at[2] = {};
    float m[4] = {1.0f, 0.0f, 0.0f, 1.0f};  // x' = m0 x + m1 y, y' = m2 x + m3 y
};
constexpr int kMostSprites = 10;
struct Sprites {
    Sprite s[kMostSprites];
    int count = 0;
    Sprite& Add(int layer, float alpha = 1.0f) {
        Sprite& n = s[count < kMostSprites ? count++ : kMostSprites - 1];
        n = Sprite{};
        n.layer = layer, n.alpha = alpha;
        return n;
    }
};
inline void Turn(Sprite& s, float degrees, float sizeX = 1.0f, float sizeY = 0.0f) {
    const float a = degrees * 3.14159265f / 180.0f, c = std::cos(a), n = std::sin(a);
    if (sizeY == 0.0f)
        sizeY = sizeX;
    s.m[0] = c * sizeX, s.m[1] = -n * sizeY, s.m[2] = n * sizeX, s.m[3] = c * sizeY;
}

// What moves, where: the anchors of the picture, units.
struct Spot {
    float x = 0.0f, y = 0.0f;       // the control's middle, or what it turns about
    float r = 20.0f;                // its cap
    float travel = 0.0f;            // how far it goes, or the degrees it turns
    float ax = 0.0f, ay = 0.0f, turned = 0.0f;  // its arrow's middle, and which way it points (degrees, 0 right, 90 down)
    float reach = 60.0f;            // a stick's arrows stand this far from its middle
    float bodyX = 0.0f;             // the wands' grips: the middle between their two sides
    bool twoSides = false;          // ... are squeezed from both
    float away = 0.0f;              // both hands from the face: so far up the picture
};
struct Text {
    ta::Cover line[kMostLines];
    int lines = 0;
};
struct Art {
    ga::Frame f;
    std::vector<ga::Picture> layer;
    Key key;
    Spot spot;
    int side = 0;  // a head's: -1 left, 1 right, 0 both
};

// ---- A controller's own places, millimetres ----
struct Eyeing {              // how a drawing lies in the picture
    float cx = 0.0f, cy = 0.0f, scale = 1.0f, ox = 0.0f, oy = 0.0f, turned = 0.0f;
    bool left = false;
    Point To(float x, float y) const {
        const float a = turned * 3.14159265f / 180.0f, c = std::cos(a), s = std::sin(a);
        const float dx = (x - cx) * scale, dy = (y - cy) * scale;
        const float rx = dx * c - dy * s + ox, ry = dx * s + dy * c + oy;
        return {left ? -rx : rx, ry};
    }
    Shape To(Shape s) const {
        for (ga::Line& l : s)
            for (Point& p : l)
                p = To(p.x, p.y);
        return s;
    }
};
struct Place {
    float x = 0.0f, y = 0.0f, r = 0.0f;
};
struct Body {
    const Point* face = nullptr;
    int faces = 0;
    const Point* faceHole = nullptr;
    int faceHoles = 0;
    const Point* side = nullptr;
    int sides = 0;
    const Point* sideHole = nullptr;
    int sideHoles = 0;
    const Point* trigger = nullptr;
    int triggers = 0;
    Place head;                       // the round of its face
    Place stick, pad, a, b, x, y, menu, system;
    float pivot[2] = {}, pull = -16.0f;   // the trigger's
    float grip[4] = {};               // the grip's button from above: left, top, right, bottom
    float cap[4] = {};                // the stick's cap from the side: its two ends
    Eyeing close, whole, beside;      // the face near, all of it, from the side
    float pair = 0.80f, apart = 57.0f;  // two of them beside each other: so much of `whole`, and each this far aside
    float carry = 0.78f;              // ... carried before him, his head between them: so much of that (as large as stays in the ring all the way)
    float grow = 1.32f;               // the trigger drawn so much larger than it is: it's what is shown
};
template <int N>
void Take(const Point (&p)[N], const Point*& to, int& count) {
    to = p, count = N;
}
inline Body BodyOf(Family f) {
    namespace cs = cardshapes;
    Body b;
    switch (f) {
    case Family::kFrame:
        Take(cs::kFrameFace, b.face, b.faces), Take(cs::kFrameSide, b.side, b.sides), Take(cs::kFrameTrigger, b.trigger, b.triggers);
        b.head = {-10.7f, 38.0f, 35.8f}, b.stick = {-22.3f, 47.0f, 9.2f}, b.a = {4.9f, 45.1f, 4.9f}, b.b = {12.7f, 35.4f, 4.9f}, b.x = {-4.8f, 37.5f, 4.9f}, b.y = {3.1f, 27.7f, 4.9f};
        b.menu = {-12.9f, 25.6f, 2.6f}, b.system = {-5.1f, 57.9f, 4.6f};
        b.pivot[0] = 45.0f, b.pivot[1] = 27.0f;
        b.grip[0] = -26.0f, b.grip[1] = 72.0f, b.grip[2] = -14.5f, b.grip[3] = 101.0f;
        b.cap[0] = 36.5f, b.cap[1] = -8.0f, b.cap[2] = 51.0f, b.cap[3] = -18.0f;
        b.close = {-10.7f, 38.0f, 2.05f, 0.0f, -36.0f}, b.whole = {-9.0f, 67.5f, 1.68f}, b.beside = {78.0f, 10.0f, 1.62f, 0.0f, 0.0f, 52.0f};
        break;
    case Family::kIndex:
        Take(cs::kIndexBody, b.face, b.faces), Take(cs::kIndexSide, b.side, b.sides), Take(cs::kIndexTrigger, b.trigger, b.triggers);
        b.head = {-4.0f, 43.0f, 31.6f}, b.stick = {12.2f, 38.1f, 7.6f}, b.pad = {-5.3f, 46.0f, 9.6f}, b.a = {-19.1f, 55.8f, 4.5f}, b.b = {-21.7f, 43.2f, 4.5f}, b.system = {-10.3f, 63.6f, 3.1f};
        b.pivot[0] = 41.0f, b.pivot[1] = 24.0f;
        b.grip[0] = -24.0f, b.grip[1] = 78.0f, b.grip[2] = -12.0f, b.grip[3] = 134.0f;
        b.cap[0] = 30.0f, b.cap[1] = -1.0f, b.cap[2] = 41.0f, b.cap[3] = -7.5f;
        b.close = {-4.0f, 43.0f, 2.2f, 0.0f, -36.0f}, b.whole = {20.0f, 88.0f, 1.42f}, b.beside = {117.0f, 5.0f, 1.22f, 0.0f, 0.0f, 50.0f};
        b.pair = 0.56f, b.apart = 68.0f, b.grow = 1.6f;
        break;
    case Family::kPico:
        Take(cs::kPicoBody, b.face, b.faces), Take(cs::kPicoSide, b.side, b.sides), Take(cs::kPicoSideHole, b.sideHole, b.sideHoles), Take(cs::kPicoTrigger, b.trigger, b.triggers);
        b.head = {10.4f, 43.0f, 29.8f}, b.stick = {14.0f, 40.8f, 7.6f}, b.a = {3.2f, 56.6f, 4.8f}, b.b = {-5.4f, 45.4f, 4.8f}, b.menu = {16.7f, 58.5f, 3.6f};
        b.pivot[0] = 40.0f, b.pivot[1] = 22.0f;
        b.grip[0] = -12.0f, b.grip[1] = 70.0f, b.grip[2] = 0.0f, b.grip[3] = 97.0f;
        b.cap[0] = 35.5f, b.cap[1] = -7.0f, b.cap[2] = 47.0f, b.cap[3] = -14.0f;
        b.close = {10.4f, 43.0f, 2.25f, -6.0f, -34.0f}, b.whole = {9.3f, 78.0f, 1.66f}, b.beside = {84.0f, -8.0f, 1.5f, 0.0f, 0.0f, 44.0f};
        break;
    case Family::kVive:
        Take(cs::kViveFace, b.face, b.faces), Take(cs::kViveFaceHole, b.faceHole, b.faceHoles), Take(cs::kViveSide, b.side, b.sides), Take(cs::kViveTrigger, b.trigger, b.triggers);
        b.pad = {0.0f, 43.5f, 20.0f}, b.menu = {0.0f, 17.5f, 5.1f}, b.system = {0.0f, 79.0f, 5.1f};
        b.pivot[0] = 47.0f, b.pivot[1] = 17.0f;
        b.grip[0] = -27.5f, b.grip[1] = 56.0f, b.grip[2] = -17.5f, b.grip[3] = 86.0f;
        b.close = {0.0f, 40.0f, 2.1f}, b.whole = {0.0f, 58.0f, 1.62f}, b.beside = {66.0f, 22.0f, 1.10f, 0.0f, 0.0f, 44.0f};
        b.pair = 0.60f, b.apart = 62.0f, b.carry = 0.65f, b.grow = 1.75f;
        break;
    case Family::kMixed:
        Take(cs::kMixedFace, b.face, b.faces), Take(cs::kMixedSide, b.side, b.sides), Take(cs::kMixedTrigger, b.trigger, b.triggers);
        b.stick = {-15.5f, 40.0f, 7.6f}, b.pad = {8.5f, 46.0f, 15.0f}, b.menu = {-12.5f, 57.5f, 4.0f}, b.system = {0.0f, 77.0f, 5.0f};
        b.pivot[0] = 42.0f, b.pivot[1] = 26.0f;
        b.grip[0] = -26.0f, b.grip[1] = 80.0f, b.grip[2] = -14.5f, b.grip[3] = 108.0f;
        b.cap[0] = 34.0f, b.cap[1] = -7.0f, b.cap[2] = 45.0f, b.cap[3] = -16.0f;
        b.close = {0.0f, 46.0f, 1.72f, 0.0f, 6.0f}, b.whole = {0.0f, 69.0f, 1.5f}, b.beside = {74.0f, 6.0f, 1.5f, 0.0f, 0.0f, 50.0f};
        b.carry = 0.575f;
        break;
    default:  // the Quest's, and the plain one's shape
        Take(cs::kQuestFace, b.face, b.faces), Take(cs::kQuestSide, b.side, b.sides), Take(cs::kQuestTrigger, b.trigger, b.triggers);
        b.head = {-7.8f, 44.5f, 33.5f}, b.stick = {5.3f, 35.4f, 8.6f}, b.a = {-6.3f, 52.1f, 5.0f}, b.b = {-16.4f, 39.1f, 5.0f}, b.menu = {10.1f, 53.9f, 4.4f};
        b.pivot[0] = 40.0f, b.pivot[1] = 23.0f;
        b.grip[0] = -20.0f, b.grip[1] = 76.0f, b.grip[2] = -8.5f, b.grip[3] = 104.0f;
        b.cap[0] = 31.5f, b.cap[1] = 1.5f, b.cap[2] = 42.5f, b.cap[3] = -6.5f;
        b.close = {-7.8f, 44.5f, 2.15f, 0.0f, -36.0f}, b.whole = {-6.0f, 70.0f, 1.7f}, b.beside = {78.0f, 10.0f, 1.66f, 0.0f, 0.0f, 52.0f};
        if (f == Family::kPlain) {  // (where its controls are nobody knows: the one asked for alone, in the middle)
            b.stick = {-7.8f, 43.0f, 9.0f}, b.a = b.b = b.x = b.y = {-7.8f, 43.0f, 6.5f}, b.menu = b.pad = {};
        }
        break;
    }
    return b;
}

// ---- Drawing ----
// One colour over a shape's inside, or along its lines, worked out where the shape is alone: a whole canvas for every button is most of a painting's time.
inline ga::Frame About(const ga::Frame& f, const Shape& s, float more, int& x0, int& y0) {
    float l = 1e9f, t = 1e9f, r = -1e9f, b = -1e9f;
    for (const ga::Line& line : s)
        for (const Point& p : line)
            l = (std::min)(l, p.x), r = (std::max)(r, p.x), t = (std::min)(t, p.y), b = (std::max)(b, p.y);
    more += 3.0f / f.perUnit;
    x0 = std::clamp(static_cast<int>(std::floor((l - more - f.x0) * f.perUnit)), 0, f.w - 1), y0 = std::clamp(static_cast<int>(std::floor((t - more - f.y0) * f.perUnit)), 0, f.h - 1);
    ga::Frame a = f;
    a.w = std::clamp(static_cast<int>(std::ceil((r + more - f.x0) * f.perUnit)), x0 + 1, f.w) - x0, a.h = std::clamp(static_cast<int>(std::ceil((b + more - f.y0) * f.perUnit)), y0 + 1, f.h) - y0;
    a.x0 = f.x0 + x0 / f.perUnit, a.y0 = f.y0 + y0 / f.perUnit;
    return a;
}
inline void Covered(ga::Picture& p, const ga::Rgb& c, const ga::Plane& cover, const ga::Frame& a, int x0, int y0, float opacity) {
    for (int y = 0; y < a.h; ++y)
        for (int x = 0; x < a.w; ++x)
            if (const float k = cover[static_cast<size_t>(y) * a.w + x]; k > 0.0f)
                ga::Picture::Lay(&p.at[(static_cast<size_t>(y + y0) * p.f.w + x + x0) * 4], c, k * opacity);
}
inline void Filled(ga::Picture& p, const ga::Rgb& c, const Shape& s, float opacity = 1.0f, float fatter = 0.0f) {
    int x0, y0;
    const ga::Frame a = About(p.f, s, fatter, x0, y0);
    Covered(p, c, ga::Fill(a, s, fatter), a, x0, y0, opacity);
}
inline void Lined(ga::Picture& p, const ga::Rgb& c, const Shape& s, float wide, float opacity = 1.0f) {
    int x0, y0;
    const ga::Frame a = About(p.f, s, 0.5f * wide, x0, y0);
    Covered(p, c, ga::Stroke(a, s, wide), a, x0, y0, opacity);
}
// A picture over a larger one, both on the same pixels.
inline void OverAt(ga::Picture& to, const ga::Picture& p) {
    const int x0 = static_cast<int>(std::lround((p.f.x0 - to.f.x0) * to.f.perUnit)), y0 = static_cast<int>(std::lround((p.f.y0 - to.f.y0) * to.f.perUnit));
    for (int y = (std::max)(0, -y0); y < (std::min)(p.f.h, to.f.h - y0); ++y)
        for (int x = (std::max)(0, -x0); x < (std::min)(p.f.w, to.f.w - x0); ++x) {
            const float* const from = &p.at[(static_cast<size_t>(y) * p.f.w + x) * 4];
            float* const at = &to.at[(static_cast<size_t>(y + y0) * to.f.w + x + x0) * 4];
            const float left = 1.0f - from[3];
            for (int k = 0; k < 4; ++k)
                at[k] = from[k] + at[k] * left;
        }
}
constexpr uint32_t kInk = 0xf1f8ff, kDim = 0x9cc4e6, kHollow = 0x071c30, kSkin = 0x1a62a6;
inline Shape Rounded(const Point* p, int n) {  // a closed line, smooth through its points
    Shape s(1);
    constexpr int kPieces = 6;
    for (int i = 0; i < n; ++i) {
        const Point a = p[(i + n - 1) % n], b = p[i], c = p[(i + 1) % n], d = p[(i + 2) % n];
        for (int k = 0; k < kPieces; ++k) {
            const float t = static_cast<float>(k) / kPieces, u = t * t, v = u * t;
            const auto at = [&](float w, float x, float y, float z) { return 0.5f * (2 * x + (y - w) * t + (2 * w - 5 * x + 4 * y - z) * u + (3 * x - w - 3 * y + z) * v); };
            s[0].push_back({at(a.x, b.x, c.x, d.x), at(a.y, b.y, c.y, d.y)});
        }
    }
    s[0].push_back(s[0].front());
    return s;
}
inline void Append(Shape& to, Shape from) { to.insert(to.end(), std::make_move_iterator(from.begin()), std::make_move_iterator(from.end())); }
inline Shape Round(const Eyeing& e, const Place& p, float more = 0.0f) {
    const Point m = e.To(p.x, p.y);
    return Path().Circle(m.x + 0.13f, m.y + 0.17f, p.r * e.scale + more).lines;  // (not on a pixel row's own middle: a line across the picture)
}
inline Shape Oblong(const Eyeing& e, float l, float t, float r, float b, float corner) { return e.To(Path().Box(l, t, r - l, b - t, corner).lines); }
// Nothing of the controller past the ring: it runs out towards it.
inline void InRing(ga::Picture& p, float from = 112.0f, float to = 131.0f) {
    for (int y = 0; y < p.f.h; ++y)
        for (int x = 0; x < p.f.w; ++x) {
            const float ux = p.f.x0 + (x + 0.5f) / p.f.perUnit, uy = p.f.y0 + (y + 0.5f) / p.f.perUnit, r = std::sqrt(ux * ux + uy * uy);
            if (r > from) {
                const float k = std::clamp((to - r) / (to - from), 0.0f, 1.0f);
                for (int i = 0; i < 4; ++i)
                    p.at[(static_cast<size_t>(y) * p.f.w + x) * 4 + i] *= k;
            }
        }
}
// The controller's body: its fill and its line.
inline void Skin(ga::Picture& p, const Shape& s, float wide) {
    Filled(p, ga::Hex(kSkin), s, 0.80f);
    Lined(p, ga::Hex(kInk), s, wide);
}
inline void Hollow(ga::Picture& p, const Shape& s, float wide = 3.6f) {  // a control not asked for, dark
    Filled(p, ga::Hex(kHollow), s, 0.72f);
    Lined(p, ga::Hex(kDim), s, wide);
}
inline ga::Picture Lit(const ga::Frame& f, const Shape& s) {
    ga::Picture p(f);
    Filled(p, ga::Hex(0xd7efff), s);
    Lined(p, ga::Hex(0xffffff), s, 3.0f);
    return ga::Glowing(std::move(p), ga::kHotGlow, 0.9f);
}
inline Shape Cross(const Eyeing& e, float x, float y, float arm, float half) {  // the Frame's left controller has a cross where the right one has its four buttons
    return e.To(Path().M(x - half, y - arm).L(x + half, y - arm).L(x + half, y - half).L(x + arm, y - half).L(x + arm, y + half).L(x + half, y + half).L(x + half, y + arm)
                    .L(x - half, y + arm).L(x - half, y + half).L(x - arm, y + half).L(x - arm, y - half).L(x - half, y - half).Z().lines);
}
// The controller seen onto its face, every control of it dark. lit: the one asked for is left out (its hollow is drawn with it).
inline void Face(ga::Picture& p, Family f, const Body& b, const Eyeing& e, bool all, const Place* lit) {
    const float wide = e.scale > 1.9f ? 5.6f : 4.6f;
    if (f == Family::kMixed) {  // (its ring of lights stands before the face)
        Shape ring = e.To(Path().Circle(0, 0, 1).lines), hole = ring;
        const auto oval = [&](float rx, float ry) {
            Shape s = Path().Circle(0, 0, 1).lines;
            for (Point& q : s[0])
                q = e.To(q.x * rx, 10.0f + q.y * ry);
            return s;
        };
        ring = oval(48.0f, 31.0f), hole = oval(37.0f, 21.0f);
        Shape band = ring;
        Append(band, hole);
        Filled(p, ga::Hex(kSkin), band, 0.55f);
        Lined(p, ga::Hex(kInk), band, wide * 0.8f);
        Filled(p, ga::Hex(kHollow), e.To(Rounded(b.face, b.faces)));
    }
    if (f == Family::kPico || (f == Family::kIndex && e.scale < 1.9f)) {  // (the band round the hand, behind it; the Index's only where all of it is seen: cut off by the ring it looks like arms)
        const bool pico = f == Family::kPico;
        Shape band = e.To(pico ? Rounded(cardshapes::kPicoBand, static_cast<int>(std::size(cardshapes::kPicoBand)))
                               : Rounded(cardshapes::kIndexFace, static_cast<int>(std::size(cardshapes::kIndexFace))));
        if (!pico)
            Append(band, e.To(Rounded(cardshapes::kIndexFaceHole, static_cast<int>(std::size(cardshapes::kIndexFaceHole)))));
        Filled(p, ga::Hex(kSkin), band, 0.55f);
        Lined(p, ga::Hex(kInk), band, wide * 0.8f, 0.9f);
        Filled(p, ga::Hex(kHollow), e.To(Rounded(b.face, b.faces)));
    }
    Shape body = e.To(Rounded(b.face, b.faces));
    if (b.faceHole)
        Append(body, e.To(Rounded(b.faceHole, b.faceHoles)));
    Skin(p, body, wide);
    if (b.head.r > 0.0f)  // (the round face before the handle)
        Lined(p, ga::Hex(kInk), Round(e, b.head), wide * 0.62f, 0.85f);
    const Shape grip = Oblong(e, b.grip[0], b.grip[1], b.grip[2], b.grip[3], 4.0f);
    Hollow(p, grip, wide * 0.68f);
    if (f == Family::kVive)
        Hollow(p, Oblong(e, -b.grip[2], b.grip[1], -b.grip[0], b.grip[3], 4.0f), wide * 0.68f);
    if (all && f != Family::kPlain) {
        const auto hole = [&](const Place& c, float more = 0.0f) {
            if (c.r > 0.0f && &c != lit)
                Hollow(p, Round(e, c, more), e.scale > 1.9f ? 3.6f : 2.8f);
        };
        if (f == Family::kIndex) {
            Shape s = Path().Box(-9.0f, -14.0f, 18.0f, 28.0f, 8.6f).lines;
            const float a = -12.0f * 3.14159265f / 180.0f;
            for (Point& q : s[0])
                q = e.To(b.pad.x + q.x * std::cos(a) - q.y * std::sin(a), b.pad.y + q.x * std::sin(a) + q.y * std::cos(a));
            Hollow(p, s);
        } else {
            hole(b.pad);
        }
        if (b.stick.r > 0.0f && &b.stick != lit) {
            hole(b.stick, 2.0f);
            Lined(p, ga::Hex(kDim), Round(e, {b.stick.x, b.stick.y, b.stick.r * 0.56f}), e.scale > 1.9f ? 3.0f : 2.4f);
        }
        if (f == Family::kFrame && e.left) {
            const float mx = 0.25f * (b.a.x + b.b.x + b.x.x + b.y.x), my = 0.25f * (b.a.y + b.b.y + b.x.y + b.y.y);
            Hollow(p, Cross(e, mx, my, 13.0f, 4.3f));
        } else {
            hole(b.a), hole(b.b), hole(b.x), hole(b.y);
        }
        if (f == Family::kFrame)
            Hollow(p, Oblong(e, b.menu.x - 5.0f, b.menu.y - 2.4f, b.menu.x + 5.0f, b.menu.y + 2.4f, 2.3f), 3.0f);
        else
            hole(b.menu);
        hole(b.system);
    }
}

inline ga::Picture ArrowPicture(const ga::Frame& f) {
    ga::Picture p(f);
    Lined(p, ga::Hex(0xdff2ff), Path().M(-9, -17).L(9, 0).L(-9, 17).lines, 10.0f);
    return ga::Glowing(std::move(p), ta::kLineGlow);
}
inline ga::Picture RipplePicture(const ga::Frame& f) {
    ga::Picture p(f);
    Lined(p, ga::Hex(0xbfe4ff), Path().Circle(0.13f, 0.17f, 30.0f).lines, 4.0f);
    return ga::Glowing(std::move(p), ta::kLineGlow);
}
inline ga::Picture ArcPicture(const ga::Frame& f) {
    ga::Picture p(f);
    Lined(p, ga::Hex(0xe6f5ff), Path().Circle(0, 0, ga::kRing).lines, 12.0f);
    return ga::Glowing(std::move(p), ga::kHotGlow);
}

// Somebody from above, looking up the picture, about 0,0: the shoulders, the head, its headset with the strap.
inline Shape Shoulders() { return Path().M(-104, 44).C(-104, 18, -60, 6, 0, 6).C(60, 6, 104, 18, 104, 44).C(104, 70, 60, 78, 0, 78).C(-60, 78, -104, 70, -104, 44).Z().lines; }
inline Shape HeadRound() { return Path().M(0, -30).C(28, -30, 43, -8, 43, 18).C(43, 46, 24, 64, 0, 64).C(-24, 64, -43, 46, -43, 18).C(-43, -8, -28, -30, 0, -30).Z().lines; }
inline Shape Strap() { return Path().M(-41, 12).C(-20, 24, 20, 24, 41, 12).lines; }
inline Shape Visor() { return Path().M(-46, -14).C(-46, -44, -34, -50, 0, -50).C(34, -50, 46, -44, 46, -14).C(30, -24, -30, -24, -46, -14).Z().lines; }

// The words' font for a line this wide in the canvas's units at `font` high: smaller till it fits.
constexpr float kFont = 45.0f, kFontOneLine = 34.0f;

// What every card has alike, painted once.
struct Alike {
    ga::Picture ring, arrow, ripple, arc;
    explicit Alike(float perUnit)
        : ring(ga::RingLayer(Around(Canvas(perUnit), 186.0f))), arrow(ArrowPicture(Around(Canvas(perUnit), 54.0f))), ripple(RipplePicture(Around(Canvas(perUnit), 62.0f))),
          arc(ArcPicture(Around(Canvas(perUnit), 186.0f))) {
        // (Darker inside than the grip sign's: this one is looked at for seconds, before a bright desert too.)
        Filled(ring, ga::Hex(0x020c18), Path().Circle(0, 0, ga::kRing - 3.0f).lines, 0.55f);
    }
};
inline Art Paint(Family family, const Key& key, int side, const Text& text, float perUnit, const Alike& alike) {
    Art art;
    art.f = Canvas(perUnit), art.key = key, art.side = side;
    const ga::Frame f = Around(art.f, 160.0f);  // (what is in the ring, with its glow)
    art.layer.reserve(kLayers);
    art.layer.emplace_back(art.f), art.layer.emplace_back(f);
    ga::Picture& base = art.layer[kBase];
    ga::Picture& lit = art.layer[kLit];
    Spot& spot = art.spot;
    OverAt(base, alike.ring);
    const Body b = BodyOf(family);
    ga::Picture p(f);
    const bool carried = key.how == How::kPush || key.how == How::kPull;
    ga::Picture pair(carried ? f : ga::Frame{0, 0});
    const auto close = [&] {
        Eyeing e = b.close;
        e.left = key.left;
        return e;
    };
    bool clip = true;
    switch (key.part) {
    case Part::kStick:
    case Part::kPad: {
        const Eyeing e = close();
        const bool stick = key.part == Part::kStick;
        const Place& c = stick ? b.stick : b.pad;
        Face(p, family, b, e, true, &c);
        const Point m = e.To(c.x, c.y);
        spot.x = m.x, spot.y = m.y;
        const float r = c.r * e.scale * (stick ? 1.12f : 1.0f);
        if (stick) {
            Hollow(p, Path().Circle(m.x + 0.13f, m.y + 0.17f, r * 1.38f).lines, 4.4f);
            spot.r = r * 0.92f, spot.travel = r * 0.62f, spot.reach = r * 1.38f + 27.0f;
        } else {  // a trackpad: a thumb's spot on it
            Hollow(p, Path().Circle(m.x + 0.13f, m.y + 0.17f, r).lines, 4.4f);
            spot.r = r * 0.42f, spot.travel = r * 0.52f, spot.reach = r + 24.0f;
        }
        lit = Lit(f, Path().Circle(m.x + 0.13f, m.y + 0.17f, spot.r).lines);
        if (stick)  // (a stick's cap has its dish)
            Lined(lit, ga::Hex(0x5fb2ee), Path().Circle(m.x + 0.13f, m.y + 0.17f, spot.r * 0.60f).lines, 3.2f, 0.9f);
        break;
    }
    case Part::kFaceA:
    case Part::kFaceB:
    case Part::kFaceX:
    case Part::kFaceY:
    case Part::kMenu: {
        const Eyeing e = close();
        Body spread = b;
        if (family == Family::kFrame && !key.left) {  // (its four stand a little further apart, so that the lit one has room for its letter)
            const float mx = 0.25f * (b.a.x + b.b.x + b.x.x + b.y.x), my = 0.25f * (b.a.y + b.b.y + b.x.y + b.y.y);
            for (Place* c : {&spread.a, &spread.b, &spread.x, &spread.y})
                c->x = mx + (c->x - mx) * 1.36f, c->y = my + (c->y - my) * 1.36f;
        }
        const Place& c = key.part == Part::kFaceA ? spread.a : key.part == Part::kFaceB ? spread.b : key.part == Part::kFaceX ? spread.x : key.part == Part::kFaceY ? spread.y : spread.menu;
        Face(p, family, spread, e, true, &c);
        const Point m = e.To(c.x, c.y);
        spot.x = m.x, spot.y = m.y, spot.r = 20.0f, spot.travel = 0.0f;
        const Shape cap = Path().Circle(m.x + 0.13f, m.y + 0.17f, spot.r).lines;
        Hollow(p, Path().Circle(m.x + 0.13f, m.y + 0.17f, spot.r + 4.0f).lines, 3.4f);
        lit = Lit(f, cap);
        if (key.letter)
            Lined(lit, ga::Hex(0x04213c), ta::Map(ta::FaceLetter(key.letter), 0.86f, 0, 0, 0.86f, m.x, m.y), 5.2f);
        else
            Lined(lit, ga::Hex(0x04213c), Path().M(m.x - 10, m.y - 8).L(m.x + 10, m.y - 8).M(m.x - 10, m.y).L(m.x + 10, m.y).M(m.x - 10, m.y + 8).L(m.x + 10, m.y + 8).lines, 4.0f);
        break;
    }
    case Part::kTrigger: {
        Eyeing e = b.beside;
        e.left = key.left;
        Shape body = e.To(Rounded(b.side, b.sides));
        if (b.sideHole)
            Append(body, e.To(Rounded(b.sideHole, b.sideHoles)));
        if (family == Family::kMixed) {
            const auto oval = [&](float rx, float ry) {
                Shape s = Path().Circle(0, 0, 1).lines;
                const float a = -62.0f * 3.14159265f / 180.0f;
                for (Point& q : s[0]) {
                    const float x = q.x * rx, y = q.y * ry;
                    q = e.To(22.0f + x * std::cos(a) - y * std::sin(a), -9.0f + x * std::sin(a) + y * std::cos(a));
                }
                return s;
            };
            Shape band = oval(46.0f, 15.0f);
            Append(band, oval(37.0f, 8.0f));
            Filled(p, ga::Hex(kSkin), band, 0.55f);
            Lined(p, ga::Hex(kInk), band, 4.6f);
            Filled(p, ga::Hex(kHollow), body);
        }
        if (b.cap[2] > b.cap[0]) {  // (its stick, standing off the face)
            const Point u = e.To(b.cap[0], b.cap[1]), v = e.To(b.cap[2], b.cap[3]), foot = e.To(0.5f * (b.cap[0] + b.cap[2]) + 5.0f, 0.5f * (b.cap[1] + b.cap[3]) + 7.5f);
            Lined(p, ga::Hex(kInk), Path().M(0.5f * (u.x + v.x), 0.5f * (u.y + v.y)).L(foot.x, foot.y).lines, 9.0f);
            Lined(p, ga::Hex(kInk), Path().M(u.x, u.y).L(v.x, v.y).lines, 9.0f);
        }
        Skin(p, body, 5.2f);
        const Point pivot = e.To(b.pivot[0], b.pivot[1]);
        Shape t = Rounded(b.trigger, b.triggers);
        for (Point& q : t[0])
            q = {b.pivot[0] + (q.x - b.pivot[0]) * b.grow, b.pivot[1] + (q.y - b.pivot[1]) * b.grow};
        t = e.To(std::move(t));
        // (Behind it, where it goes to: dark.)
        Filled(p, ga::Hex(kHollow), t, 0.85f, 2.0f);
        lit = Lit(f, t);
        spot.x = pivot.x, spot.y = pivot.y, spot.travel = e.left ? -b.pull : b.pull;
        float most = 0.0f, low = 1e9f, high = -1e9f;
        for (const Point& q : t[0])
            most = (std::max)(most, e.left ? q.x : -q.x), low = (std::min)(low, q.y), high = (std::max)(high, q.y);
        spot.ax = (e.left ? 1.0f : -1.0f) * (std::min)(most + 24.0f, 116.0f), spot.ay = 0.5f * (low + high) + 6.0f, spot.turned = e.left ? 180.0f : 0.0f;
        break;
    }
    case Part::kGrip: {
        Eyeing e = b.whole;
        if (carried) {
            // From above: he sits below with his headset on, and what his hands hold goes from his face up the picture: a controller at each side of the screen, the
            // lit grips at its ends, all of it one layer that moves.
            constexpr float kHis = 0.56f, kHead = 66.0f, kScreen = 28.0f, kHalf = 48.0f;  // his size, his head's place, the screen's as he looks into it, half its width
            const auto his = [](Shape s) { return ta::Map(std::move(s), kHis, 0, 0, kHis, 0, kHead); };
            Skin(p, his(Shoulders()), 4.6f);
            Filled(p, ga::Hex(0x0f4375), his(HeadRound())), Lined(p, ga::Hex(kInk), his(HeadRound()), 4.6f);
            Lined(p, ga::Hex(kInk), his(Strap()), 3.4f);
            Filled(p, ga::Hex(0xa9d4f2), his(Visor())), Lined(p, ga::Hex(kInk), his(Visor()), 3.0f);
            const float across = 0.5f * (b.grip[0] + b.grip[2]), middle = 0.5f * (b.grip[1] + b.grip[3]);
            e.scale *= b.pair * b.carry;
            // (The grips are what is shown: never so slim or short, where the controller is drawn this little, that they can't be made out.)
            const float w = (std::max)(b.grip[2] - b.grip[0], 11.0f / e.scale), h = (std::max)(b.grip[3] - b.grip[1], 26.0f / e.scale);
            e.ox = kHalf - (across - 0.5f * w - e.cx) * e.scale, e.oy = kScreen - (middle - e.cy) * e.scale;
            Eyeing other = e;
            other.left = true;
            const Point m = e.To(across, middle);
            const Shape screen = Path().Box(-kHalf + 2.0f, kScreen - 7.0f, 2.0f * kHalf - 4.0f, 14.0f, 4.0f).lines;
            Filled(pair, ga::Hex(kHollow), screen, 0.9f), Lined(pair, ga::Hex(kInk), screen, 4.0f);
            Face(pair, family, b, other, true, nullptr);
            Face(pair, family, b, e, true, nullptr);
            pair = ga::Glowing(std::move(pair), ta::kLineGlow);
            lit = Lit(f, Oblong(e, across - 0.5f * w, middle - 0.5f * h, across + 0.5f * w, middle + 0.5f * h, 4.0f));
            spot.x = m.x, spot.y = m.y, spot.travel = 3.4f * e.scale, spot.twoSides = family == Family::kVive, spot.bodyX = e.To(0.0f, 0.0f).x;
            spot.away = -42.0f, spot.ax = 0.0f, spot.ay = -56.0f, spot.turned = key.how == How::kPush ? -90.0f : 90.0f;
            clip = false;
            break;
        }
        if (key.both)
            e.scale *= b.pair, e.ox = b.apart;
        e.left = key.left;
        if (key.both) {
            Eyeing other = e;
            other.left = true;
            Face(p, family, b, other, true, nullptr);
        }
        Face(p, family, b, e, true, nullptr);
        const Shape grip = Oblong(e, b.grip[0], b.grip[1], b.grip[2], b.grip[3], 4.0f);
        lit = Lit(f, grip);
        const Point m = e.To(0.5f * (b.grip[0] + b.grip[2]), 0.5f * (b.grip[1] + b.grip[3])), o = e.To(b.grip[0], 0.5f * (b.grip[1] + b.grip[3])), mid = e.To(0.0f, 0.0f);
        spot.x = m.x, spot.y = m.y, spot.travel = (e.left ? -4.2f : 4.2f) * e.scale, spot.r = 16.0f;
        spot.ax = o.x + (e.left ? 24.0f : -24.0f), spot.ay = m.y, spot.turned = e.left ? 180.0f : 0.0f;
        spot.twoSides = family == Family::kVive, spot.bodyX = mid.x;
        clip = !key.both;
        break;
    }
    case Part::kThumb: {  // a right fist from its palm side, the thumb by itself
        const ga::Rgb ink = ga::Hex(kInk), skin = ga::Hex(kSkin);
        const Shape cuff = Path().Box(66, -34, 44, 80, 9).lines;
        Filled(p, ga::Hex(kHollow), cuff, 0.8f), Lined(p, ink, cuff, 5.2f);
        const Shape hand = Path().M(-16, -40).C(8, -52, 40, -48, 70, -28).L(70, 40).C(50, 62, 20, 66, -16, 62).Z().lines;
        Filled(p, skin, hand), Lined(p, ink, hand, 5.6f);
        for (int i = 0; i < 4; ++i) {
            static constexpr float kAcross[4] = {58.0f, 64.0f, 62.0f, 54.0f};
            const Shape finger = Path().Box(20.0f - kAcross[i] - 14.0f, -38.0f + 26.0f * i, kAcross[i] + 14.0f, 25.0f, 12.0f).lines;
            Filled(p, skin, finger), Lined(p, ink, finger, 5.0f);
        }
        ga::Picture t(f);
        const Shape thumb = Path().M(4, -30).C(-2, -52, 2, -78, 6, -96).C(9, -112, 34, -112, 36, -94).C(38, -76, 40, -60, 52, -36).C(46, -14, 14, -12, 4, -30).Z().lines;
        Filled(t, ga::Hex(0xd7efff), thumb), Lined(t, ga::Hex(0xffffff), thumb, 3.0f);
        lit = ga::Glowing(std::move(t), ga::kHotGlow, 0.9f);
        spot.x = 28.0f, spot.y = -26.0f, spot.travel = -84.0f, spot.ax = -34.0f, spot.ay = -82.0f, spot.turned = -90.0f;
        break;
    }
    case Part::kHead: {  // from above: the shoulders stay, the head with its headset turns
        Skin(p, Shoulders(), 5.6f);
        ga::Picture h(f);
        // Where he looks: a fan of light, fading out.
        const Shape fan = Path().M(-26, -20).L(-62, -112).L(62, -112).L(26, -20).Z().lines;
        ga::Plane light = ga::Fill(f, fan);
        for (int y = 0; y < f.h; ++y) {
            const float k = std::clamp((f.y0 + (y + 0.5f) / f.perUnit + 112.0f) / 70.0f, 0.0f, 1.0f);
            for (int x = 0; x < f.w; ++x)
                light[static_cast<size_t>(y) * f.w + x] *= k;
        }
        h.Over(ga::Hex(0x7cc6ff), light, 0.42f);
        Filled(h, ga::Hex(0x0f4375), HeadRound()), Lined(h, ga::Hex(kInk), HeadRound(), 5.2f);
        Lined(h, ga::Hex(kInk), Strap(), 4.4f);
        ga::Picture v(f);
        Filled(v, ga::Hex(0xd7efff), Visor()), Lined(v, ga::Hex(0xffffff), Visor(), 3.0f);
        lit = std::move(h), lit.Over(ga::Glowing(std::move(v), ga::kHotGlow, 0.9f));
        spot.x = 0.0f, spot.y = 16.0f, spot.travel = 42.0f, spot.ax = 92.0f, spot.ay = -44.0f, spot.turned = 48.0f;
        break;
    }
    default: break;
    }
    p = ga::Glowing(std::move(p), ta::kLineGlow);
    if (clip)
        InRing(p);
    if (clip && key.part == Part::kTrigger)
        InRing(lit, 124.0f, 136.0f);
    OverAt(base, p);
    if (text.lines > 0) {
        ga::Frame wf = art.f;
        const int from = static_cast<int>((126.0f - wf.y0) * wf.perUnit);
        wf.h -= from, wf.y0 += from / wf.perUnit;
        ga::Picture w(wf);
        for (int i = 0; i < text.lines; ++i)
            ta::Ink(w, text.line[i], -0.5f * text.line[i].w / f.perUnit, text.lines == kMostLines ? kOfThree[i] : i ? kLine2 : kLine1);
        ta::Words(w);
        OverAt(base, w);
    }
    art.layer.push_back(alike.arrow), art.layer.push_back(carried ? std::move(pair) : alike.ripple), art.layer.push_back(alike.arc);
    return art;
}

// ---- The animation: where every layer stands t seconds after the card came up ----
inline float Go(float t, float from, float to) {
    const float s = std::clamp((t - from) / (to - from), 0.0f, 1.0f);
    return s * s * (3.0f - 2.0f * s);
}
inline float Between(float t, float up, float full, float back, float down) { return Go(t, up, full) * (1.0f - Go(t, back, down)); }
inline float Period(const Key& k) {
    if (k.part == Part::kHead)
        return 3.2f;
    if (k.part == Part::kThumb)
        return 2.0f;
    switch (k.how) {
    case How::kMove: return 3.6f;
    case How::kHold:
    case How::kHoldDown: return 2.8f;
    case How::kPush:
    case How::kPull: return 3.4f;
    default: return 1.5f;
    }
}
inline void ArrowAt(Sprites& s, float x, float y, float turned, float alpha, float size = 1.0f) {
    Sprite& a = s.Add(kArrow, alpha);
    a.at[0] = x, a.at[1] = y;
    Turn(a, turned, size);
}
inline void RippleAt(Sprites& s, float x, float y, float r, float age) {  // from the moment it is pressed, age 0..1
    if (age <= 0.0f || age >= 1.0f)
        return;
    Sprite& n = s.Add(kRipple, (1.0f - age) * 0.9f);
    n.at[0] = x, n.at[1] = y;
    Turn(n, 0.0f, (r + 34.0f * age) / 30.0f);
}
inline Sprites At(const Key& k, const Spot& o, int side, float seconds) {
    Sprites s;
    s.Add(kBase);
    const float period = Period(k), t = std::fmod((std::max)(seconds, 0.0f), period);
    const auto litAt = [&](float x, float y, float alpha, float white) -> Sprite& {
        Sprite& l = s.Add(kLit, alpha);
        l.pivot[0] = o.x, l.pivot[1] = o.y, l.at[0] = x, l.at[1] = y, l.white = white;
        return l;
    };
    if (k.part == Part::kStick || k.part == Part::kPad) {
        static constexpr float kWays[4][2] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};
        static constexpr float kTurned[4] = {-90.0f, 90.0f, 180.0f, 0.0f};
        if (k.how == How::kMove) {
            // One way after the other: the left stick forward and back first, the right one to the sides.
            static constexpr int kOrder[2][4] = {{0, 1, 2, 3}, {2, 3, 0, 1}};
            const int step = (std::min)(3, static_cast<int>(t / 0.9f)), way = kOrder[k.left ? 0 : 1][step];
            const float in = Between(t - step * 0.9f, 0.06f, 0.30f, 0.66f, 0.88f);
            ArrowAt(s, o.x + kWays[way][0] * (o.reach + 7.0f * in), o.y + kWays[way][1] * (o.reach + 7.0f * in), kTurned[way], in, 1.10f);
            litAt(o.x + kWays[way][0] * o.travel * in, o.y + kWays[way][1] * o.travel * in, 1.0f, 0.4f * in);
            return s;
        }
        if (k.how == How::kPress || k.how == How::kHold) {  // straight in: four arrows towards it, the cap sinks
            const bool hold = k.how == How::kHold;
            const float in = hold ? Between(t, 0.15f, 0.40f, 2.35f, 2.6f) : Between(t, 0.35f, 0.55f, 0.90f, 1.10f);
            for (int i = 0; i < 4; ++i)
                ArrowAt(s, o.x - kWays[i][0] * (o.reach + 4.0f - 13.0f * in), o.y - kWays[i][1] * (o.reach + 4.0f - 13.0f * in), kTurned[i], 0.55f + 0.45f * in, 0.72f);
            RippleAt(s, o.x, o.y, o.r, hold ? (t - 0.35f) / 0.6f : (t - 0.50f) / 0.6f);
            Turn(litAt(o.x, o.y, 1.0f, in), 0.0f, 1.0f - 0.20f * in);
            if (hold)
                s.Add(kArc, 1.0f - Go(t, 2.4f, 2.65f)).sweep = std::clamp((t - 0.4f) / 1.8f, 0.0f, 1.0f);
            return s;
        }
        const int way = k.how == How::kFlickLeft ? 2 : k.how == How::kFlickRight ? 3 : 1;
        const bool hold = k.how == How::kHoldDown;
        const float in = hold ? Between(t, 0.20f, 0.42f, 2.35f, 2.6f) : Between(t, 0.42f, 0.54f, 0.86f, 1.02f), dx = kWays[way][0], dy = kWays[way][1];
        // A flick: two arrows after each other, and the cap's own trail.
        ArrowAt(s, o.x + dx * (o.reach + 5.0f * in), o.y + dy * (o.reach + 5.0f * in), kTurned[way], 0.45f + 0.55f * in, 1.05f);
        if (!hold) {
            ArrowAt(s, o.x + dx * (o.reach + 23.0f + 9.0f * in), o.y + dy * (o.reach + 23.0f + 9.0f * in), kTurned[way], 0.30f + 0.70f * in, 1.05f);
            const float gone = in * (1.0f - Go(t, 0.60f, 0.86f));
            if (gone > 0.02f)
                litAt(o.x, o.y, 0.22f * gone, 0.0f), litAt(o.x + dx * o.travel * 0.5f * in, o.y + dy * o.travel * 0.5f * in, 0.34f * gone, 0.0f);
        }
        litAt(o.x + dx * o.travel * 1.15f * in, o.y + dy * o.travel * 1.15f * in, 1.0f, in);
        if (hold)
            s.Add(kArc, 1.0f - Go(t, 2.4f, 2.65f)).sweep = std::clamp((t - 0.42f) / 1.8f, 0.0f, 1.0f);
        return s;
    }
    if (k.part == Part::kThumb) {
        const float up = Go(t, 0.30f, 0.62f) * (1.0f - Go(t, 1.72f, 1.95f));
        ArrowAt(s, o.ax, o.ay - 10.0f * up, o.turned, 0.35f + 0.65f * up, 1.15f);
        Turn(litAt(o.x, o.y, 1.0f, up), o.travel * (1.0f - up));
        return s;
    }
    if (k.part == Part::kHead) {
        const float a = Between(t, 0.15f, 0.65f, 1.25f, 1.65f), b = Between(t, 1.65f, 2.15f, 2.70f, 3.15f);
        const float turn = side < 0 ? -(std::max)(a, b) : side > 0 ? (std::max)(a, b) : b - a;
        for (int i = 0; i < 2; ++i) {
            const float way = i ? 1.0f : -1.0f, on = std::clamp(turn * way, 0.0f, 1.0f);
            if (side != 0 && side != static_cast<int>(way))
                continue;
            ArrowAt(s, way * (o.ax + 6.0f * on), o.ay + 5.0f * on, i ? o.turned : 180.0f - o.turned, 0.35f + 0.65f * on, 1.2f);
        }
        Turn(litAt(o.x, o.y, 1.0f, 0.5f * std::fabs(turn)), o.travel * turn);
        return s;
    }
    const bool hold = k.how == How::kHold;
    const float in = hold ? Between(t, 0.15f, 0.36f, 2.35f, 2.6f) : Between(t, 0.35f, 0.52f, 0.95f, 1.15f);
    if (k.part == Part::kTrigger) {
        const float way = o.turned == 0.0f ? 1.0f : -1.0f;
        Turn(litAt(o.x, o.y, 1.0f, in), o.travel * in);
        ArrowAt(s, o.ax + way * 14.0f * in, o.ay, o.turned, 0.55f + 0.45f * in, 1.1f);
        return s;
    }
    if (k.how == How::kPush || k.how == How::kPull) {
        // Pressed at the one end and held on the way to the other. There it goes out and begins anew: no way back is shown, that is the other card's.
        const bool push = k.how == How::kPush;
        const float held = Go(t, 0.45f, 0.65f), gone = Go(t, 0.95f, 1.95f), there = Go(t, 0.0f, 0.25f) * (1.0f - Go(t, 3.05f, 3.35f)), goes = Between(t, 0.75f, 1.0f, 2.0f, 2.4f);
        const float dy = o.away * (push ? gone : 1.0f - gone);
        s.Add(kRipple, there).at[1] = dy;
        const auto grip = [&](float x, bool mirror) {
            Sprite& l = litAt(x, o.y + dy, there, held);
            if (mirror)
                l.m[0] = -1.0f;
        };
        const float x = o.x + o.travel * held;
        grip(x, false), grip(-x, true);
        if (o.twoSides)
            grip(2.0f * o.bodyX - x, true), grip(x - 2.0f * o.bodyX, false);
        for (int i = 0; i < 2; ++i)
            ArrowAt(s, o.ax, o.ay - 27.0f * i + (push ? -8.0f : 8.0f) * goes, o.turned, 0.35f + 0.65f * goes, 0.92f);
        return s;
    }
    if (k.part == Part::kGrip) {
        const float way = o.turned == 0.0f ? 1.0f : -1.0f;
        const auto pair = [&](bool mirror, float about) {
            Sprite& l = litAt(o.x + o.travel * in, o.y, 1.0f, in);
            if (mirror)
                l.at[0] = 2.0f * about - l.at[0], l.m[0] = -1.0f;
            const float x = o.ax + way * 12.0f * in;
            ArrowAt(s, mirror ? 2.0f * about - x : x, o.ay, mirror ? 180.0f - o.turned : o.turned, 0.55f + 0.45f * in, 1.05f);
        };
        pair(false, 0.0f);
        if (o.twoSides)
            pair(true, o.bodyX);
        if (k.both) {
            pair(true, 0.0f);
            if (o.twoSides) {  // (the other wand's far side: the near one's, moved over)
                Sprite& l = litAt(o.x + o.travel * in - 2.0f * o.bodyX, o.y, 1.0f, in);
                (void)l;
                ArrowAt(s, o.ax + 12.0f * in - 2.0f * o.bodyX, o.ay, 0.0f, 0.55f + 0.45f * in, 1.05f);
            }
        }
        return s;
    }
    RippleAt(s, o.x, o.y, o.r, hold ? (t - 0.32f) / 0.6f : (t - 0.48f) / 0.6f);
    Turn(litAt(o.x, o.y, 1.0f, k.letter ? 0.2f * in : in), 0.0f, 1.0f - 0.16f * in);  // (its letter stays dark)
    if (hold)
        s.Add(kArc, 1.0f - Go(t, 2.4f, 2.65f)).sweep = std::clamp((t - 0.36f) / 1.84f, 0.0f, 1.0f);
    return s;
}

// A layer as a texture the canvas's size has it, a smaller one at its own place; the picture's own numbers are let go of.
inline std::vector<uint8_t> Bytes(const ga::Frame& f, ga::Picture& p) {
    std::vector<uint8_t> piece = p.Bytes();
    std::vector<float>().swap(p.at);
    if (p.f.w == f.w && p.f.h == f.h)
        return piece;
    std::vector<uint8_t> all(static_cast<size_t>(f.w) * f.h * 4, 0);
    const int x0 = static_cast<int>(std::lround((p.f.x0 - f.x0) * f.perUnit)), y0 = static_cast<int>(std::lround((p.f.y0 - f.y0) * f.perUnit));
    for (int y = 0; y < p.f.h; ++y) {
        if (y + y0 < 0 || y + y0 >= f.h)
            continue;
        const int from = (std::max)(0, -x0), to = (std::min)(p.f.w, f.w - x0);
        if (to > from)
            std::copy_n(&piece[(static_cast<size_t>(y) * p.f.w + from) * 4], static_cast<size_t>(to - from) * 4, &all[(static_cast<size_t>(y + y0) * f.w + from + x0) * 4]);
    }
    return all;
}

// ---- The layers over each other, as the card's shader does it: premultiplied, `alpha` of all of it ----
inline void Compose(const Art& art, const Sprites& s, float alpha, ga::Picture& out) {
    for (int n = 0; n < s.count; ++n) {
        const Sprite& p = s.s[n];
        if (p.alpha <= 0.0f)
            continue;
        const ga::Picture& from = art.layer[p.layer];
        const float det = p.m[0] * p.m[3] - p.m[1] * p.m[2];
        if (std::fabs(det) < 1e-6f)
            continue;
        const float i0 = p.m[3] / det, i1 = -p.m[1] / det, i2 = -p.m[2] / det, i3 = p.m[0] / det;
        for (int y = 0; y < out.f.h; ++y)
            for (int x = 0; x < out.f.w; ++x) {
                const float ux = out.f.x0 + (x + 0.5f) / out.f.perUnit, uy = out.f.y0 + (y + 0.5f) / out.f.perUnit;
                const float dx = ux - p.at[0], dy = uy - p.at[1];
                const float qx = (p.pivot[0] + i0 * dx + i1 * dy - from.f.x0) * from.f.perUnit - 0.5f, qy = (p.pivot[1] + i2 * dx + i3 * dy - from.f.y0) * from.f.perUnit - 0.5f;
                const int ix = static_cast<int>(std::floor(qx)), iy = static_cast<int>(std::floor(qy));
                if (ix < 0 || iy < 0 || ix + 1 >= from.f.w || iy + 1 >= from.f.h)
                    continue;
                float k = p.alpha;
                if (p.sweep >= 0.0f) {
                    float turn = std::atan2(ux, -uy) / 6.2831853f;
                    if (turn < 0.0f)
                        turn += 1.0f;
                    k *= std::clamp((p.sweep - turn) * 180.0f + 0.5f, 0.0f, 1.0f);
                }
                if (k <= 0.0f)
                    continue;
                const float ax = qx - ix, ay = qy - iy;
                const float* a = &from.at[(static_cast<size_t>(iy) * from.f.w + ix) * 4];
                const float* b = a + from.f.w * 4;
                float c[4];
                for (int i = 0; i < 4; ++i)
                    c[i] = ((a[i] * (1 - ax) + a[i + 4] * ax) * (1 - ay) + (b[i] * (1 - ax) + b[i + 4] * ax) * ay);
                const float w = 0.6f * p.white;
                c[0] += (c[3] * 0.94f - c[0]) * w, c[1] += (c[3] * 0.98f - c[1]) * w, c[2] += (c[3] - c[2]) * w;
                float* o = &out.at[(static_cast<size_t>(y) * out.f.w + x) * 4];
                for (int i = 0; i < 4; ++i)
                    o[i] = c[i] * k * alpha + o[i] * (1.0f - c[3] * k * alpha);
            }
    }
}

}  // namespace cardart
