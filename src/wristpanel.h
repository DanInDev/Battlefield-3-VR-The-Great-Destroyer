#pragma once

// The wrist panels (issue #59): the ammo counter drawn into a small texture of the mod's own, and where the panels sit on the forearms, the
// counter on the right and the minimap on the left (the owner, 2026-12-02; shown by the wrist glance, wristglance.h, #58). Drawing it into
// the eyes' pictures is #22's; the minimap's picture comes from the HUD (#53). tools/wristpaneltest.cpp draws it on a software graphics card.
//
// The place is BF4-VR's forearm minimap (..\..\bf4-vr): src/xr/theater.cpp's body HUD (hud_watch_along 12 cm from the wrist towards the elbow,
// hud_watch_side 3 cm round the arm, hud_watch_width 12 cm) and src/stereo/hud_layout.cpp's on_body and facing (turned to the eyes, its top edge
// level). The counter's look follows BF4-VR's src/ui/magazine_label (the count's colour: white, amber at a third or less, red empty; a dark card).
// Its digits are BF4-VR's idea of drawing without a font to ship (src/ui/vector_art), here stroked seven-segment digits worked out in code: the
// same on every PC, sharp at the size drawn (two sizes in the atlas, each copied texel for texel), and a test can read them back stroke by stroke.
//
// The counter: the rounds loaded big; under it, small, the magazines left in the pouch (the pouch's rounds over the magazine's size, a part one
// counting) and the magazine's size: "27" over "4/30"; under that, when the server tells it, a grenade's mark and the grenades left ("o2": the
// owner, 2026-12-05, the magazine glance's card: "ammo, reserve and grenade count"). Nothing known (no gun, no server mod asking): nothing drawn,
// the texture see-through.

#include <cmath>
#include <cstdint>
#include <vector>

#include "wristglance.h"

struct ID3D11Device;
struct ID3D11DeviceContext;
struct ID3D11Texture2D;
struct ID3D11ShaderResourceView;
struct ID3D11RenderTargetView;
struct ID3D11VertexShader;
struct ID3D11PixelShader;
struct ID3D11InputLayout;
struct ID3D11Buffer;
struct ID3D11BlendState;
struct ID3D11RasterizerState;
struct ID3D11DepthStencilState;
struct ID3D11SamplerState;
struct D3D11_VIEWPORT;

namespace wristpanel {

using wristglance::Pose;
using wristglance::Q4;
using wristglance::V3;

// ---- The place ----

struct Place {
    float along = 0.12f;  // metres from the grip towards the elbow (BF4-VR hud_watch_along 12 cm)
    float side = 0.03f;   // metres off the arm, out of the palm's side (hud_watch_side 3 cm; mirrored on the right arm)
    float width = 0.12f;  // metres (hud_watch_width)
};

struct Quad {
    V3 centre;
    V3 right, up;  // the panel's axes in the room: right level, up = (to the eyes) x right
    float width = 0.0f, height = 0.0f;
    V3 corners[4];  // top left, top right, bottom right, bottom left (as the eyes see it)
};

// A panel centred on centre, turned to eye with its top edge level (hud_layout::facing), width metres wide; heightOverWidth the picture's shape.
inline Quad Facing(const V3& centre, const V3& eye, float heightOverWidth, float width) {
    Quad q;
    q.centre = centre;
    V3 z{eye.x - q.centre.x, eye.y - q.centre.y, eye.z - q.centre.z};
    const float zl = std::sqrt(z.x * z.x + z.y * z.y + z.z * z.z);
    z = zl > 1e-6f ? V3{z.x / zl, z.y / zl, z.z / zl} : V3{0.0f, 0.0f, 1.0f};
    // Right = up x z, level; straight up or down it falls back to the room's x (hud_layout::facing).
    V3 x{z.z, 0.0f, -z.x};
    const float xl = std::sqrt(x.x * x.x + x.z * x.z);
    x = xl > 1e-4f ? V3{x.x / xl, 0.0f, x.z / xl} : V3{1.0f, 0.0f, 0.0f};
    const V3 y{z.y * x.z - z.z * x.y, z.z * x.x - z.x * x.z, z.x * x.y - z.y * x.x};
    q.right = x, q.up = y;
    q.width = width;
    q.height = width * heightOverWidth;
    const float hw = q.width * 0.5f, hh = q.height * 0.5f;
    const float sx[4] = {-hw, hw, hw, -hw}, sy[4] = {hh, hh, -hh, -hh};
    for (int i = 0; i < 4; ++i)
        q.corners[i] = {q.centre.x + x.x * sx[i] + y.x * sy[i], q.centre.y + x.y * sx[i] + y.y * sy[i], q.centre.z + x.z * sx[i] + y.z * sy[i]};
    return q;
}

// A panel on a forearm: hand 0 the left grip, 1 the right (its side mirrored), facing eye; heightOverWidth the picture's shape.
inline Quad PanelOn(const Pose& grip, int hand, const V3& eye, float heightOverWidth, const Place& p = {}) {
    const float* e = wristglance::kToElbow;
    return Facing(wristglance::TransformPoint(grip, {hand == 1 ? -p.side : p.side, p.along * e[1], p.along * e[2]}), eye, heightOverWidth, p.width);
}

// The readout at a magazine in hand (wristglance::HeldMagazine's point, that hand's grip, #92): moved toward from it towards the eye, so it floats
// in front of the magazine rather than inside the hand, width metres wide.
inline Quad AtMagazine(const Pose& grip, const wristglance::Config& magazine, const V3& eye, float heightOverWidth, float toward = 0.05f,
                       float width = 0.085f) {
    V3 c = wristglance::detail::GlancePoint(grip, magazine);
    const V3 d{eye.x - c.x, eye.y - c.y, eye.z - c.z};
    const float l = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
    if (l > toward + 0.05f)
        c = {c.x + d.x / l * toward, c.y + d.y / l * toward, c.z + d.z / l * toward};
    return Facing(c, eye, heightOverWidth, width);
}

// A panel held in front of the head (the brow gesture's objectives, browglance.h): at local in the head's axes (x right, y up, -z ahead), turned
// to the eyes, width metres wide. It moves with the head, as a look through binoculars does.
inline Quad AheadOfHead(const Pose& head, const V3& local, float heightOverWidth, float width) {
    return Facing(wristglance::TransformPoint(head, local), head.position, heightOverWidth, width);
}

// The minimap on the off hand's forearm (the left, right-handed), the counter on the gun hand's (wristglance's wrists).
inline Quad MinimapOn(const Pose& left, const Pose& right, const V3& eye, float heightOverWidth, bool leftHanded, const Place& p = {}) {
    const int hand = wristglance::LeftWrist(leftHanded).hand;
    return PanelOn(hand == 0 ? left : right, hand, eye, heightOverWidth, p);
}
inline Quad CounterOn(const Pose& left, const Pose& right, const V3& eye, float heightOverWidth, bool leftHanded, const Place& p = {}) {
    const int hand = wristglance::RightWrist(leftHanded).hand;
    return PanelOn(hand == 0 ? left : right, hand, eye, heightOverWidth, p);
}

// ---- The counter's picture ----

inline constexpr int kPanelWidth = 128, kPanelHeight = 124;  // the texture (RGBA8, premultiplied alpha)
inline constexpr int kBigWidth = 32, kBigHeight = 48;       // a big glyph's cell (the rounds loaded)
inline constexpr int kSmallWidth = 16, kSmallHeight = 24;   // a small glyph's (the magazines)
inline constexpr int kGlyphs = 12;                          // 0-9, '/' and the grenade's mark
inline constexpr int kSlash = 10, kGrenade = 11;
inline constexpr int kAtlasWidth = kGlyphs * kBigWidth, kAtlasHeight = kBigHeight + kSmallHeight;  // big glyphs on top, small under (R8 coverage)
inline constexpr int kBigTop = 6, kSmallTop = 62, kGrenadeTop = 92;  // the lines' tops in the panel

// The strokes' lines in a cell (fractions of its width and height) and their half-width (of the width).
inline constexpr float kStrokeLeft = 0.24f, kStrokeRight = 0.76f, kStrokeTop = 0.12f, kStrokeBottom = 0.88f, kStrokeRadius = 0.075f;

// Battlefield 3's ammo readout (the owner, 2026-12-14, #92): the rounds in the gun large, the spare rounds small after a slash, in the HUD's pale
// cyan-white on a dark blue-grey backing, orange when low, red when empty.
inline constexpr unsigned char kCard[4] = {8, 13, 18, 170};        // BF3's HUD backing (a dark blue-grey) at 170 alpha, premultiplied
inline constexpr unsigned char kInkFull[3] = {214, 238, 245};      // BF3's HUD text: pale cyan-white
inline constexpr unsigned char kInkLow[3] = {255, 150, 30};        // BF3's warning orange: a third of the magazine or less
inline constexpr unsigned char kInkEmpty[3] = {235, 64, 52};       // red: empty
inline constexpr unsigned char kInkSmall[3] = {165, 200, 212};     // the spare rounds' line: the HUD's dimmer cyan
inline constexpr unsigned char kInkGrenade[3] = {150, 200, 120};   // the grenades' line: olive green, told apart from the rounds at a glance

struct Counts {
    bool known = false;  // ammo::/posebridge::ServerAmmo said
    int loaded = 0;      // rounds in the gun
    int spare = 0;       // rounds in the pouch
    int capacity = 0;    // a magazine's
    int grenades = -1;   // hand grenades left (the server's /ammo/state fourth number); -1 not told: no line
};

// The counter at a held magazine: the game's own HUD counter only while the server tells no counts (#103, the owner 2026-12-21: "it only shows
// what was in the gun, not every bullet that was left in reserve"): with the pouch the spare rounds are the server's, and the game's counter,
// which knows only the gun's own, reads 0 after the slash.
inline bool CounterFromGame(bool gameStrip, const Counts& counts) {
    return gameStrip && !(counts.known && counts.capacity > 0);
}

struct Glyph {
    int glyph = 0;  // 0-9, kSlash, kGrenade
    int x = 0, y = 0;  // its cell's top left in the panel
    bool big = false;
    const unsigned char* ink = kInkFull;
};

struct Layout {
    int count = 0;
    Glyph glyph[16];
};

inline char GlyphChar(int g) { return g >= 0 && g <= 9 ? static_cast<char>('0' + g) : g == kSlash ? '/' : g == kGrenade ? 'o' : '?'; }

inline const unsigned char* InkFor(int loaded, int capacity) {
    return loaded <= 0 ? kInkEmpty : loaded * 3 <= capacity ? kInkLow : kInkFull;
}

namespace detail {
// A number's digits (most significant first) into out; their count.
inline int Digits(int n, int* out) {
    int tmp[8], k = 0;
    do {
        tmp[k++] = n % 10;
        n /= 10;
    } while (n > 0 && k < 8);
    for (int i = 0; i < k; ++i)
        out[i] = tmp[k - 1 - i];
    return k;
}
}  // namespace detail

inline Layout LayoutFor(const Counts& c) {
    Layout l;
    if (!c.known || c.capacity <= 0)
        return l;
    const int loaded = c.loaded < 0 ? 0 : c.loaded > 999 ? 999 : c.loaded;
    const int capacity = c.capacity > 999 ? 999 : c.capacity;
    const int spare = c.spare < 0 ? 0 : c.spare;
    // (BF3's: the spare rounds themselves, not magazines; capacity only says a magazine's there at all.)
    (void)capacity;
    int big[8], under[16];
    const int nb = detail::Digits(loaded, big);
    int ns = 0;
    under[ns++] = kSlash;
    ns += detail::Digits(spare > 999 ? 999 : spare, under + ns);
    const unsigned char* ink = InkFor(c.loaded, c.capacity);
    const int bx = (kPanelWidth - nb * kBigWidth) / 2, sx = (kPanelWidth - ns * kSmallWidth) / 2;
    for (int i = 0; i < nb; ++i)
        l.glyph[l.count++] = {big[i], bx + i * kBigWidth, kBigTop, true, ink};
    for (int i = 0; i < ns; ++i)
        l.glyph[l.count++] = {under[i], sx + i * kSmallWidth, kSmallTop, false, kInkSmall};
    if (c.grenades >= 0) {
        int line[4];
        line[0] = kGrenade;
        const int ng = 1 + detail::Digits(c.grenades > 99 ? 99 : c.grenades, line + 1);
        const int gx = (kPanelWidth - ng * kSmallWidth) / 2;
        for (int i = 0; i < ng; ++i)
            l.glyph[l.count++] = {line[i], gx + i * kSmallWidth, kGrenadeTop, false, c.grenades == 0 ? kInkEmpty : kInkGrenade};
    }
    return l;
}

// The atlas's coverage (0-255, kAtlasWidth x kAtlasHeight): each glyph's strokes as capsules, a pixel's coverage by its centre's distance to the
// nearest stroke (one pixel of soft edge).
inline void MakeAtlas(std::vector<unsigned char>& atlas) {
    atlas.assign(static_cast<size_t>(kAtlasWidth) * kAtlasHeight, 0);
    struct Seg {
        float u0, v0, u1, v1;
    };
    const float x0 = kStrokeLeft, x1 = kStrokeRight, y0 = kStrokeTop, ym = 0.5f, y1 = kStrokeBottom;
    const Seg strokes[7] = {{x0, y0, x1, y0}, {x1, y0, x1, ym}, {x1, ym, x1, y1}, {x0, y1, x1, y1}, {x0, ym, x0, y1}, {x0, y0, x0, ym}, {x0, ym, x1, ym}};
    // a b c d e f g lit per digit (bit 0 a ... bit 6 g)
    const unsigned char lit[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
    const Seg slash{x1, y0, x0, y1};
    // The grenade's mark: a round body (an octagon about the cell's lower middle) under a short neck and its lever off to the right.
    Seg grenade[10];
    {
        const float cx = 0.5f, cy = 0.6f, rx = 0.27f, ry = 0.25f;
        for (int k = 0; k < 8; ++k) {
            const float a0 = k * 0.785398f, a1 = (k + 1) * 0.785398f;
            grenade[k] = {cx + rx * std::cos(a0), cy + ry * std::sin(a0), cx + rx * std::cos(a1), cy + ry * std::sin(a1)};
        }
        grenade[8] = {cx, cy - ry, cx, 0.2f};
        grenade[9] = {cx, 0.2f, 0.74f, 0.3f};
    }
    for (int size = 0; size < 2; ++size) {
        const int w = size == 0 ? kBigWidth : kSmallWidth, h = size == 0 ? kBigHeight : kSmallHeight, top = size == 0 ? 0 : kBigHeight;
        const float r = kStrokeRadius * w;
        for (int g = 0; g < kGlyphs; ++g) {
            Seg segs[10];
            int n = 0;
            if (g == kSlash) {
                segs[n++] = slash;
            } else if (g == kGrenade) {
                for (const Seg& s : grenade)
                    segs[n++] = s;
            } else {
                for (int s = 0; s < 7; ++s)
                    if (lit[g] & (1 << s))
                        segs[n++] = strokes[s];
            }
            for (int py = 0; py < h; ++py) {
                for (int px = 0; px < w; ++px) {
                    const float cx = px + 0.5f, cy = py + 0.5f;
                    float best = 1e9f;
                    for (int s = 0; s < n; ++s) {
                        const float ax = segs[s].u0 * w, ay = segs[s].v0 * h, bx = segs[s].u1 * w, by = segs[s].v1 * h;
                        const float dx = bx - ax, dy = by - ay, len2 = dx * dx + dy * dy;
                        float t = len2 > 0.0f ? ((cx - ax) * dx + (cy - ay) * dy) / len2 : 0.0f;
                        t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
                        const float ex = ax + dx * t - cx, ey = ay + dy * t - cy;
                        best = std::fmin(best, std::sqrt(ex * ex + ey * ey));
                    }
                    float cover = r + 0.5f - best;
                    cover = cover < 0.0f ? 0.0f : cover > 1.0f ? 1.0f : cover;
                    atlas[static_cast<size_t>(top + py) * kAtlasWidth + g * w + px] = static_cast<unsigned char>(std::lround(cover * 255.0f));
                }
            }
        }
    }
}

// The counter's picture worked out on the processor (RGBA8, premultiplied, kPanelWidth x kPanelHeight): what Counter::Draw draws on the card,
// for the test to hold the card's picture against. Nothing known: all zero.
inline void Composite(const Counts& c, std::vector<unsigned char>& rgba) {
    rgba.assign(static_cast<size_t>(kPanelWidth) * kPanelHeight * 4, 0);
    const Layout l = LayoutFor(c);
    if (l.count == 0)
        return;
    for (size_t i = 0; i < rgba.size(); i += 4)
        for (int k = 0; k < 4; ++k)
            rgba[i + k] = kCard[k];
    std::vector<unsigned char> atlas;
    MakeAtlas(atlas);
    for (int i = 0; i < l.count; ++i) {
        const Glyph& g = l.glyph[i];
        const int w = g.big ? kBigWidth : kSmallWidth, h = g.big ? kBigHeight : kSmallHeight, top = g.big ? 0 : kBigHeight;
        for (int py = 0; py < h; ++py) {
            for (int px = 0; px < w; ++px) {
                const float cover = atlas[static_cast<size_t>(top + py) * kAtlasWidth + g.glyph * w + px] / 255.0f;
                unsigned char* p = &rgba[(static_cast<size_t>(g.y + py) * kPanelWidth + g.x + px) * 4];
                for (int k = 0; k < 3; ++k)
                    p[k] = static_cast<unsigned char>(std::lround(g.ink[k] * cover + p[k] * (1.0f - cover)));
                p[3] = static_cast<unsigned char>(std::lround(255.0f * cover + p[3] * (1.0f - cover)));
            }
        }
    }
}

// The counter on the graphics card: its own texture (kPanelWidth x kPanelHeight RGBA8, a render target and a shader resource), drawn on demand.
// Draw puts back every state it touches. The render thread's (or a test's).
class Counter {
public:
    Counter() = default;
    Counter(const Counter&) = delete;
    Counter& operator=(const Counter&) = delete;
    ~Counter() { Release(); }

    bool Init(ID3D11Device* device);
    void Release();
    // The counts drawn into the texture: the card and the digits, or see-through with nothing known.
    bool Draw(ID3D11DeviceContext* ctx, const Counts& c);
    ID3D11Texture2D* Texture() const { return tex_; }
    ID3D11ShaderResourceView* View() const { return srv_; }

private:
    ID3D11Texture2D* tex_ = nullptr;
    ID3D11RenderTargetView* rtv_ = nullptr;
    ID3D11ShaderResourceView* srv_ = nullptr;
    ID3D11Texture2D* atlas_ = nullptr;
    ID3D11ShaderResourceView* atlasSrv_ = nullptr;
    ID3D11VertexShader* vs_ = nullptr;
    ID3D11PixelShader* ps_ = nullptr;
    ID3D11InputLayout* layout_ = nullptr;
    ID3D11Buffer* vb_ = nullptr;
    ID3D11BlendState* blend_ = nullptr;
    ID3D11RasterizerState* rs_ = nullptr;
    ID3D11DepthStencilState* ds_ = nullptr;
};

// A panel's picture drawn into an eye (#22): a quad at four clip-space corners (top left, top right, bottom right, bottom left: Quad's order;
// x y z w, wristview.h Clip), into target within viewport, the picture sampled linearly and blended premultiplied over what's there, no depth
// test. Draw puts back every state it touches (the counter's same list). The render thread's (or a test's).
class Painter {
public:
    Painter() = default;
    Painter(const Painter&) = delete;
    Painter& operator=(const Painter&) = delete;
    ~Painter() { Release(); }

    bool Init(ID3D11Device* device);
    void Release();
    bool Draw(ID3D11DeviceContext* ctx, ID3D11RenderTargetView* target, const D3D11_VIEWPORT& viewport, const float (&corners)[4][4],
              ID3D11ShaderResourceView* picture, bool opaque = false, const float* part = nullptr,  // part: u0 v0 u1 v1 of picture, else all
              float opacity = 1.0f);  // (a panel fading in or out: the whole picture, its card too, that much over what's there)

private:
    ID3D11VertexShader* vs_ = nullptr;
    ID3D11PixelShader* ps_ = nullptr;
    ID3D11PixelShader* opaquePs_ = nullptr;  // (alpha taken as 1: a picture whose alpha means nothing, the HUD grab's)
    ID3D11InputLayout* layout_ = nullptr;
    ID3D11Buffer* vb_ = nullptr;
    ID3D11SamplerState* sampler_ = nullptr;
    ID3D11BlendState* blend_ = nullptr;
    ID3D11RasterizerState* rs_ = nullptr;
    ID3D11DepthStencilState* ds_ = nullptr;
};

}  // namespace wristpanel
