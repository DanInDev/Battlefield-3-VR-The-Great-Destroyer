// What isn't drawn doesn't stop the gun or the hands (src/seenplaces.h, seenplacesdesk.h, and src/seenplacesdraw.cpp on Windows' software device): a made-up world of
// boxes with shapes and boxes that are drawn, each eye's depth made from what's drawn, the looks at it by the mod's own shader, the rays by the game's thread's side.
//   U   a wall nobody sees: let through after three pictures or so, its place remembered while he looks away
//   D   drawn walls, glass, wire fences, a rail whose shape is a full box, a thing whose shape stands off it: they stop, however long it's looked at
//   B   a barrier 5 cm before a real parapet, its shapes met from inside too; a floor over the drawn one, with a shape of its own and without
//   W   walked up to and back over level ground, at every height; beside a table's top; what's straight behind, not what's seen through it
//   K   what isn't known stops: outside the view, behind his own gun or a table, no depth, a depth that shows nothing at all
//   R   something drawn there after all: stops at once; another level; more faces than are kept
//   A   the rays ahead; the word; the wiring read from src
// Usage: seenplacestest. The exit code is the number of failed checks.
#include <windows.h>

#include <d3d11.h>

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "../src/gripicon.h"
#include "../src/seenplacesdesk.h"
#include "../src/seenplacesdraw.h"
#include "../src/solid.h"
#include "../src/unseenwall.h"

namespace {

int g_checks = 0, g_failed = 0;
void Check(bool ok, const char* what, const char* format = "", ...) {
    char more[300] = "";
    va_list args;
    va_start(args, format);
    std::vsnprintf(more, sizeof(more), format, args);
    va_end(args);
    ++g_checks;
    g_failed += !ok;
    std::printf("%s %s %s\n", ok ? "ok  " : "FAIL", what, more);
}

struct Box {
    float low[3], high[3];
};
// A ray (from + t * way, t 0 to 1) into a box, by its front; begun inside (both): by its far side, whose normal is along the ray.
bool Into(const Box& b, const float* from, const float* way, float& t, int& face, bool both = false) {
    float in = 0.0f, out = 1e9f;
    int f = -1, back = -1;
    for (int k = 0; k < 3; ++k) {
        if (std::fabs(way[k]) < 1e-9f) {
            if (from[k] < b.low[k] || from[k] > b.high[k])
                return false;
            continue;
        }
        float a = (b.low[k] - from[k]) / way[k], c = (b.high[k] - from[k]) / way[k];
        const bool swap = a > c;
        if (swap)
            std::swap(a, c);
        if (a > in)
            in = a, f = k * 2 + (swap ? 1 : 0);
        if (c < out)
            out = c, back = k * 2 + (swap ? 0 : 1);
    }
    if (f < 0 && both && back >= 0 && out > 0.0f) {
        t = out, face = back;
        return true;
    }
    if (f < 0 || in > out)
        return false;
    t = in, face = f;
    return true;
}

struct Shape {
    Box box;
    uint32_t entity;
    int material;
    const char* name;
    int sort = -1;
};
struct World {
    std::vector<Shape> shapes;
    std::vector<Box> drawn;
    std::vector<Box> marked;  // his own hands and gun
};

int g_out = 0;  // looks on their way
constexpr int kPixels = 640;
constexpr float kNearPlane = 0.06f, kFarPlane = 1000.0f;
struct Device {
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
} g;

gripicon::Camera Eye(const float* at, float yaw, float pitch) {
    gripicon::Camera c;
    const float s = std::sin(yaw), k = std::cos(yaw), sp = std::sin(pitch), kp = std::cos(pitch);
    const float right[3] = {k, 0, -s}, back[3] = {-s * kp, -sp, -k * kp};
    float up[3];
    gripicon::Cross(back, right, up);
    std::memcpy(c.rows, right, 12), std::memcpy(c.rows + 3, up, 12), std::memcpy(c.rows + 6, back, 12), std::memcpy(c.eye, at, 12);
    c.fov = 1.75f, c.aspect = 1.0f, c.along[0] = -0.032f, c.along[1] = 0.032f, c.off[0][0] = 0.05f, c.off[1][0] = -0.05f, c.off[0][1] = c.off[1][1] = 0.02f;
    return c;
}

// The eye's depth as the game keeps it (with its stencil), drawn by hand: a ray a pixel, the way seenplacesdraw.cpp's numbers are read (gripicon::InEye's inverse).
ID3D11Texture2D* Depth(const World& w, const gripicon::Camera& c, int eye, bool nothing) {
    struct Texel {
        float depth;
        uint32_t mark;
    };
    std::vector<Texel> t(static_cast<size_t>(kPixels) * kPixels, Texel{1.0f, 0});
    const float h = std::tan(0.5f * c.fov), wide = h * c.aspect, k = kFarPlane / (kFarPlane - kNearPlane);
    float from[3];
    for (int i = 0; i < 3; ++i)
        from[i] = c.eye[i] + c.rows[i] * c.along[eye];
    for (int y = 0; y < kPixels && !nothing; ++y)
        for (int x = 0; x < kPixels; ++x) {
            const float a = ((x + 0.5f) / kPixels * 2.0f - 1.0f + 2.0f * c.off[eye][0]) * wide, b = (1.0f - (y + 0.5f) / kPixels * 2.0f + 2.0f * c.off[eye][1]) * h;
            float way[3], best = 1e9f, at = 0.0f;
            int face = 0;
            uint32_t mark = 0;
            for (int i = 0; i < 3; ++i)
                way[i] = c.rows[i] * a + c.rows[3 + i] * b - c.rows[6 + i];
            for (const Box& o : w.drawn)
                if (Into(o, from, way, at, face) && at < best)
                    best = at, mark = 0;
            for (const Box& o : w.marked)
                if (Into(o, from, way, at, face) && at < best)
                    best = at, mark = 32;
            if (best < 1e8f)
                t[static_cast<size_t>(y) * kPixels + x] = {k - kNearPlane * k / best, mark};
        }
    D3D11_TEXTURE2D_DESC d{};
    d.Width = d.Height = kPixels, d.MipLevels = d.ArraySize = 1, d.Format = DXGI_FORMAT_R32G8X24_TYPELESS, d.SampleDesc.Count = 1, d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA s{t.data(), kPixels * 8, 0};
    ID3D11Texture2D* texture = nullptr;
    g.device->CreateTexture2D(&d, &s, &texture);
    return texture;
}

// The game's thread's side and the drawing's, a picture after another; the looks back two pictures late.
struct Run {
    World world;
    std::unique_ptr<seenplaces::Side> side = std::make_unique<seenplaces::Side>();
    gripicon::Camera camera;
    ID3D11Texture2D* depth[2] = {};
    unsigned long long now = 1000;
    bool noDepth = false, farOnly = false, twoSided = true;
    std::vector<ground::Segment> rays;  // asked for every picture beside those looked at

    explicit Run(World w) : world(std::move(w)) {
        seenplaces::Desk& d = seenplaces::TheDesk();
        static seenplaces::Looked s_gone;
        for (; g_out > 0; Sleep(1))
            g_out -= seenplacesdraw::Back(g.ctx, s_gone);
        d.asked = seenplaces::Asked{}, d.backs = 0, d.said = d.held = seenplaces::Said{};
        const float at[3] = {0.0f, 1.6f, 0.0f};
        camera = Eye(at, 0.0f, 0.0f);
    }
    ~Run() { Drop(); }
    void Drop() {
        for (ID3D11Texture2D*& t : depth) {
            if (t)
                t->Release();
            t = nullptr;
        }
    }
    void Look(float yaw, float pitch) {
        float at[3];
        std::memcpy(at, camera.eye, 12);
        camera = Eye(at, yaw, pitch);
        Drop();
    }
    bool Cast(const float* from, const float* to, const Shape*& what, float* point, float* normal) const {
        const float way[3] = {to[0] - from[0], to[1] - from[1], to[2] - from[2]};
        float best = 1.0f, t = 0.0f;
        int face = 0, f = 0;
        what = nullptr;
        for (const Shape& s : world.shapes)
            if (Into(s.box, from, way, t, face, twoSided) && t < best)
                best = t, f = face, what = &s;
        for (int i = 0; i < 3 && what; ++i)
            point[i] = from[i] + way[i] * best, normal[i] = i == f / 2 ? (f & 1 ? 1.0f : -1.0f) : 0.0f;
        return what != nullptr;
    }
    // The ray as src/ground.cpp's CastDrawn has it (groundtest r8 runs that one): on through what isn't drawn. Where it's stopped (false: nowhere).
    bool Ray(const float* from, const float* to, float* at) {
        const float way[3] = {to[0] - from[0], to[1] - from[1], to[2] - from[2]}, len = std::sqrt(seenplaces::Dot(way, way)), unit[3] = {way[0] / len, way[1] / len, way[2] / len};
        const Shape* s;
        float normal[3], begin[3], end[3];
        if (!Cast(from, to, s, at, normal))
            return false;
        for (int through = 0;;) {
            float behind = 0.0f;
            bool sure = false;
            const Shape& w = *s;
            if (!side->Passes(w.entity, true, w.material, w.sort, at, normal, way, now, [&](char(&n)[96]) { return strcpy_s(n, w.name), true; }, behind, &sure))
                return true;
            float next[3] = {at[0], at[1], at[2]}, turned[3] = {}, along = 0.0f;
            for (int k = 0; k < 3; ++k)
                along += (at[k] - from[k]) * unit[k];
            const float past = std::fmax(len, along + seenplaces::Further(normal, unit, behind));
            for (int k = 0; k < 3; ++k)
                end[k] = from[k] + unit[k] * past;
            bool hit = false;
            float on = unseenwall::kBehind;
            do {
                for (int k = 0; k < 3; ++k)
                    begin[k] = next[k] + unit[k] * on;
                on = seenplaces::kFarSide;
                hit = ++through <= seenplaces::kThrough && Cast(begin, end, s, next, turned);
            } while (hit && s->entity == w.entity && !(seenplaces::Dot(turned, way) < 0.0f));
            if (!seenplaces::Reaches(at, normal, behind, hit, next)) {
                const float lower = seenplaces::Lower(normal, unit, behind, sure);
                side->Held(lower > 0.0f);
                for (int k = 0; k < 3; ++k)
                    at[k] += unit[k] * lower;
                return along + lower <= len;
            }
            side->Passed();
            float whole = 0.0f;
            for (int k = 0; k < 3; ++k)
                whole += (next[k] - from[k]) * unit[k];
            if (!hit || whole > len)
                return false;
            std::memcpy(at, next, 12), std::memcpy(normal, turned, 12);
        }
    }
    // A picture: a ray, what it met asked for, each eye's look.
    bool Picture(const float* from, const float* to, float* at) {
        now += 14;
        const bool stopped = Ray(from, to, at);
        for (const ground::Segment& r : rays) {
            float ignored[3];
            Ray(r.from, r.to, ignored);
        }
        side->Done(now);
        seenplaces::Desk& d = seenplaces::TheDesk();
        for (int eye = 0; eye < 2; ++eye) {
            if (!depth[eye])
                depth[eye] = Depth(world, camera, eye, farOnly);
            // (The software device draws on threads of its own: waited for here, so a look is back after four, two pictures, every time.)
            static seenplaces::Looked s_back;
            g.ctx->Flush();
            for (int tries = 0; g_out > 4 && tries < 5000; ++tries)
                if (!seenplacesdraw::Back(g.ctx, s_back))
                    Sleep(1);
                else if (--g_out; d.backs < seenplaces::Desk::kBacks)
                    d.back[d.backs++] = s_back;
            g_out += seenplacesdraw::Look(g.ctx, eye, camera, noDepth ? nullptr : depth[eye], kNearPlane, kFarPlane, d.asked);
        }
        return stopped;
    }
    // Pictures till the ray isn't stopped at z any more (most: that many, none let it).
    int Till(const float* from, const float* to, float z, int most) {
        float at[3];
        for (int i = 0; i < most; ++i)
            if (!Picture(from, to, at) || std::fabs(at[2] - z) > 0.005f)
                return i;
        return most;
    }
};

constexpr int kConcrete = 12108, kOdd = 0x1111;
const Shape kFloorShape = {{{-20, -1, -20}, {20, 0, 20}}, 1, kConcrete, "street"};
const Box kFloorDrawn = {{-20, -1, -20}, {20, 0, 20}};
const ground::Segment kEyesOwn = {{0, 1.6f, 0}, {0, -0.3f, 2.2f}, 0xB5, seenplaces::kTag};  // (the ray from the eye onto the floor before him: Ahead's)
World Street() { return {{kFloorShape}, {kFloorDrawn}, {}}; }

const float kFrom[3] = {0.1f, 1.4f, 0.2f}, kTo[3] = {0.1f, 1.4f, 1.2f};

void Unseen() {
    World w = Street();
    w.shapes.push_back({{{-3, 0, 0.7f}, {3, 3, 0.9f}}, 7, kOdd, "levels/x/collisioncube_01_Mesh"});
    Run r(w);
    r.rays.push_back(kEyesOwn);
    float at[3];
    const int pictures = r.Till(kFrom, kTo, 0.7f, 100);
    Check(pictures >= 4 && pictures <= 9, "U1 a wall nobody sees lets the ray on after a few pictures", "(%d)", pictures);
    const seenplaces::Said& said = seenplaces::TheDesk().said;
    Check(said.serial >= 1 && std::strstr(said.name, "collisioncube") && std::fabs(said.at[2] - 0.7f) < 0.001f && said.behind > 1.0f && seenplaces::TheDesk().told.passed > 0, "U2 what's told of it: its name, the place, and that rays went on", "(%s)", said.name);
    // The hand along it: the cells round it are known already.
    int stops = 0;
    for (int i = 0; i < 20; ++i) {
        const float x = 0.1f + 0.01f * static_cast<float>(i), from[3] = {x, 1.4f, 0.2f}, to[3] = {x, 1.4f, 1.2f};
        stops += r.Picture(from, to, at);
    }
    Check(stops == 0, "U3 20 cm along it at a metre a second: not stopped again", "(%d)", stops);
    r.Look(2.6f, 0.0f);
    int away = 0;
    for (int i = 0; i < 60; ++i)
        away += r.Picture(kFrom, kTo, at);
    r.Look(0.0f, 0.0f);
    int back = 0;
    for (int i = 0; i < 30; ++i)
        back += r.Picture(kFrom, kTo, at);
    Check(away == 0 && back == 0, "U4 he looks away and back: still let through", "(%d, %d)", away, back);
    // From the side, at 25 degrees along its face, and from a crouch.
    Run s(w);
    s.rays.push_back(kEyesOwn);
    const float high[3] = {-0.7f, 1.2f, 0.45f}, to[3] = {0.5f, 1.2f, 1.0f};
    const int slant = s.Till(high, to, 0.7f, 100);
    Check(slant <= 12, "U5 met at a slant", "(%d)", slant);
}

void Drawn() {
    const auto holds = [](const char* what, World w, const float* from, const float* to, float z, float yaw = 0.0f, float pitch = 0.0f) {
        Run r(std::move(w));
        r.rays.push_back(kEyesOwn);
        r.Look(yaw, pitch);
        const int n = r.Till(from, to, z, 120);
        Check(n == 120, what, "(%d of 120 pictures)", n);
    };
    World w = Street();
    const Box wall = {{-3, 0, 0.7f}, {3, 3, 0.9f}};
    w.shapes.push_back({wall, 7, kOdd, "wall"}), w.drawn.push_back(wall);
    holds("D1 a drawn wall stops, 120 pictures", w, kFrom, kTo, 0.7f);
    World g1 = Street(), g2 = Street(), g3 = Street();
    g1.shapes.push_back({wall, 7, 0x310A, "shop"}), g2.shapes.push_back({wall, 7, kOdd, "shop", 10}), g3.shapes.push_back({wall, 7, kOdd, "props/office_glasswall_01_Mesh"});
    holds("D2 glass by its material", g1, kFrom, kTo, 0.7f), holds("D3 glass by the game's sort of ground", g2, kFrom, kTo, 0.7f), holds("D4 glass by its name", g3, kFrom, kTo, 0.7f);
    World n = Street();
    n.shapes.push_back({wall, 7, 0, ""});
    holds("D5 neither a name nor a material: stops", n, kFrom, kTo, 0.7f);
    // Plain concrete no eye sees is let through as any other is; a shop's window of it by its name, and one whose name isn't known, not.
    World c1 = Street(), c2 = Street(), c3 = Street();
    c1.shapes.push_back({wall, 7, kConcrete, "props/x/block"}), c2.shapes.push_back({wall, 7, kConcrete, "me_storefront_residentwindowblock"}), c3.shapes.push_back({wall, 7, kConcrete, ""});
    {
        Run r(c1);
        r.rays.push_back(kEyesOwn);
        const int n = r.Till(kFrom, kTo, 0.7f, 60);
        Check(n < 12, "D13 undrawn, of plain concrete: let through", "(%d pictures)", n);
    }
    holds("D14 a shop's window of the same", c2, kFrom, kTo, 0.7f), holds("D15 ... or of a thing whose name isn't known", c3, kFrom, kTo, 0.7f);
    // A wire fence no list knows: 3 mm wires every 5 cm, its shape a full box.
    World f = Street();
    f.shapes.push_back({{{-3, 0, 0.7f}, {3, 3, 0.72f}}, 7, kOdd, "a net"});
    for (int i = -20; i <= 20; ++i)
        f.drawn.push_back({{0.05f * i, 0, 0.709f}, {0.05f * i + 0.003f, 3, 0.712f}}), f.drawn.push_back({{-1, 1.4f + 0.05f * i, 0.709f}, {1, 1.403f + 0.05f * i, 0.712f}});
    holds("D6 a wire fence, 3 mm every 5 cm, by its picture alone", f, kFrom, kTo, 0.7f);
    // Barbed wire 20 cm apart: by its material and by its name.
    World b1 = Street(), b2 = Street();
    b1.shapes.push_back({wall, 7, 0x5843, ""}), b2.shapes.push_back({wall, 7, kOdd, "fencemetalbarbwire_02_256b"});
    holds("D7 barbed wire by its material", b1, kFrom, kTo, 0.7f), holds("D8 ... by its name", b2, kFrom, kTo, 0.7f);
    // A rail: its shape a box from the ground to 1.35 m, drawn a bar at 1.0 to 1.05 and posts a metre apart.
    World a = Street();
    a.shapes.push_back({{{-3, 0, 0.6f}, {3, 1.35f, 0.65f}}, 7, kOdd, "railing_01"});
    a.drawn.push_back({{-3, 1.0f, 0.6f}, {3, 1.05f, 0.65f}});
    for (int i = -3; i <= 3; ++i)
        a.drawn.push_back({{i - 0.02f, 0, 0.6f}, {i + 0.02f, 1.05f, 0.65f}});
    const float bar[3] = {0.3f, 1.02f, 0.2f}, barTo[3] = {0.3f, 1.02f, 1.0f}, over[3] = {0.3f, 1.2f, 0.2f}, overTo[3] = {0.3f, 1.2f, 1.0f};
    holds("D9 a rail whose shape is a full box: its bar stops", a, bar, barTo, 0.6f, 0.0f, -0.4f);
    Run r(a);
    r.rays.push_back(kEyesOwn);
    r.Look(0.0f, -0.4f);
    const int pass = r.Till(over, overTo, 0.6f, 120);
    float at[3];
    const bool stops = r.Picture(bar, barTo, at) && r.Picture(bar, barTo, at) && std::fabs(at[2] - 0.6f) < 0.001f;
    Check(pass < 20 && stops, "D10 the hand over the bar passes, the bar stops still", "(%d pictures)", pass);
    // Its shape 10 cm off what's drawn of it (sandbags), nothing else behind.
    World s = Street();
    s.shapes.push_back({wall, 7, kOdd, "sandbags"}), s.drawn.push_back({{-3, 0, 0.8f}, {3, 3, 0.9f}});
    holds("D11 a shape 10 cm off its own mesh stops", s, kFrom, kTo, 0.7f);
    // An open shelf shut by its own box, its back 60 cm in: a hand let in would go into that.
    World h = Street();
    h.shapes.push_back({{{-1, 0, 0.7f}, {1, 2, 1.35f}}, 7, kOdd, "shelf"}), h.drawn.push_back({{-1, 0, 1.3f}, {1, 2, 1.35f}});
    holds("D12 an open shelf whose shape is a full box stops", h, kFrom, kTo, 0.7f);
}

void Behind() {
    float at[3];
    World w = Street();
    w.shapes.push_back({{{-3, 0, 0.65f}, {3, 3, 0.66f}}, 7, kOdd, "barrier"});
    w.shapes.push_back({{{-3, 0, 0.7f}, {3, 3, 0.9f}}, 8, kConcrete, "parapet"}), w.drawn.push_back({{-3, 0, 0.7f}, {3, 3, 0.9f}});
    Run r(w);
    r.rays.push_back(kEyesOwn);
    const int n = r.Till(kFrom, kTo, 0.65f, 100);
    bool stops = true;
    for (int i = 0; i < 60; ++i)
        stops = stops && r.Picture(kFrom, kTo, at) && std::fabs(at[2] - 0.7f) < 0.001f;
    Check(n < 12 && stops, "B1 a barrier 5 cm before a real parapet: the parapet's own face stops it", "(%d pictures)", n);
    for (const float thick : {0.03f, 0.045f}) {  // (its far side closer than the parapet, met from inside with its outward normal)
        World v = w;
        v.shapes[1].box.high[2] = 0.65f + thick;
        Run t(v);
        t.rays.push_back(kEyesOwn);
        const int m = t.Till(kFrom, kTo, 0.65f, 100);
        const bool on = t.Picture(kFrom, kTo, at);
        // (A ray that ends before the parapet: nothing's in its way, and the barrier doesn't hold it for that.)
        const float shortTo[3] = {0.1f, 1.4f, 0.68f};
        float none[3];
        const bool ends = t.Picture(kFrom, shortTo, none);
        Check(m < 12 && on && std::fabs(at[2] - 0.7f) < 0.001f && !ends, "B1 ... however thick it is", "(%.1f cm: %d pictures, z %.3f)", static_cast<double>(thick * 100.0f), m, static_cast<double>(at[2]));
    }
    // A floor's shape 12 cm over the drawn floor that has its own; one 12 cm over it where the drawn one has none.
    World f = Street();
    f.shapes.push_back({{{-3, 0.1f, -3}, {3, 0.12f, 3}}, 7, kConcrete, "slab"});  // (the last roof's floor's material)
    const float from[3] = {0.1f, 0.6f, 0.8f}, to[3] = {0.1f, -0.4f, 0.8f};
    Run a(f);
    a.Look(0.0f, -0.9f);
    a.rays.push_back(kEyesOwn);
    int down = 0;
    for (; down < 100 && a.Picture(from, to, at) && at[1] > 0.05f; ++down)
        ;
    Check(down < 100 && at[1] < 0.05f, "B2 a floor nobody sees 12 cm over the drawn one lifts nothing", "(%d pictures, y %.3f)", down, static_cast<double>(at[1]));
    World h = f;
    h.shapes.erase(h.shapes.begin());
    const Box side = {{-3, 0, 1.6f}, {3, 3, 1.8f}};
    h.shapes.push_back({side, 9, kConcrete, "wall"}), h.drawn.push_back(side);
    Run c(h);
    c.Look(0.0f, -0.9f);
    c.rays.push_back({{0, 1.0f, 0.5f}, {0, 1.0f, 2.0f}, 0xB5, seenplaces::kTag});
    float least = 1.0f;
    int lowAt = -1;
    bool never = true;
    for (int i = 0; i < 100; ++i) {
        never = never && c.Picture(from, to, at);
        least = std::fmin(least, at[1]);
        if (lowAt < 0 && at[1] < 0.02f)
            lowAt = i;
    }
    Check(never && lowAt >= 0 && lowAt < 12 && std::fabs(least) < 0.008f && std::fabs(at[1]) < 0.008f, "B3 ... where the drawn floor has no shape of its own: as low as what's drawn, nothing falls through",
          "(%d pictures, y %.3f, never under %.3f)", lowAt, static_cast<double>(at[1]), static_cast<double>(least));
    Check(seenplaces::TheDesk().held.serial >= 1 && seenplaces::TheDesk().held.lowered && !std::strcmp(seenplaces::TheDesk().held.name, "slab"), "B4 ... and that's told", "(%s)", seenplaces::TheDesk().held.name);
    // A floor's shape 2 cm over what's drawn (the 2 to 4 cm of a gun on the air): down onto it; one half a centimetre over it is the floor.
    for (const float over : {0.02f, 0.005f}) {
        World l = h;
        l.shapes[0].box.low[1] = over - 0.02f, l.shapes[0].box.high[1] = over;
        Run r2(l);
        r2.Look(0.0f, -0.9f);
        r2.rays.push_back({{0, 1.0f, 0.5f}, {0, 1.0f, 2.0f}, 0xB5, seenplaces::kTag});
        for (int i = 0; i < 40; ++i)
            r2.Picture(from, to, at);
        Check(std::fabs(at[1] - (over > 0.01f ? 0.0f : over)) < 0.006f, "B5 a floor's shape just over the drawn one", "(%.1f cm: y %.3f)", static_cast<double>(over * 100.0f), static_cast<double>(at[1]));
    }
}

// An undrawn wall over level ground: what's seen through it close by is the ground, and nothing's behind it all the same.
void Walked() {
    float at[3];
    World w = Street();
    w.shapes.push_back({{{-3, 0, 0.7f}, {3, 3, 0.701f}}, 7, kOdd, "objects/invisiblecollision_01/invisiblecollision_01_scalable"});
    const auto eye = [](Run& r, float y, float z, float pitch) {
        const float e[3] = {0.0f, y, z};
        r.camera = Eye(e, 0.0f, pitch), r.Drop();
    };
    int held = 0, slowest = 0;
    for (const float high : {1.6f, 1.0f})
        for (const float y : {1.4f, 1.0f, 0.8f, 0.6f, 0.5f, 0.35f}) {
            if (y > high)
                continue;
            Run r(w);
            r.rays.push_back(kEyesOwn);
            eye(r, high, 0.0f, -0.6f);
            const float a[3] = {0.1f, y, 0.2f}, b[3] = {0.1f, y, 1.2f};
            const int n = r.Till(a, b, 0.7f, 100);
            held += n == 100, slowest = std::max(slowest, n);
        }
    Check(held == 0 && slowest < 14, "W1 a wall nobody sees over level ground, standing and kneeling, the ray 0.35 to 1.4 m high: let through", "(%d held, %d pictures at the most)", held, slowest);
    int stops = 0;
    for (const float y : {1.4f, 1.2f, 1.0f, 0.7f}) {
        Run r(w);
        r.rays.push_back(kEyesOwn);
        eye(r, 1.6f, 0.0f, -0.5f);
        const float a[3] = {0.1f, y, 0.2f}, b[3] = {0.1f, y, 1.2f}, a2[3] = {0.1f, y, 0.45f}, b2[3] = {0.1f, y, 1.4f};
        r.Till(a, b, 0.7f, 100);
        for (int step = 0; step <= 40; ++step) {  // (up to 25 cm from it, looking down more and more, and back)
            const float in = 1.0f - std::fabs(static_cast<float>(step) - 20.0f) / 20.0f;
            eye(r, 1.6f, 0.45f * in, -0.5f - 0.5f * in);
            for (int i = 0; i < 3; ++i)
                stops += r.Picture(in > 0.5f ? a2 : a, in > 0.5f ? b2 : b, at) && at[2] < 0.75f;
        }
    }
    Check(stops == 0, "W2 walked up to and back: never stopped by it again", "(%d of 492 pictures)", stops);
    // A drawn wall walked up to the same way stops all the while, and a table's top behind the wall takes no hand level above it.
    World d = Street();
    d.shapes.push_back({{{-3, 0, 0.7f}, {3, 3, 0.9f}}, 7, kOdd, "wall"}), d.drawn.push_back({{-3, 0, 0.7f}, {3, 3, 0.9f}});
    Run r(d);
    r.rays.push_back(kEyesOwn);
    int through = 0;
    const float a[3] = {0.1f, 1.0f, 0.2f}, b[3] = {0.1f, 1.0f, 1.2f};
    for (int step = 0; step <= 40; ++step) {
        const float in = 1.0f - std::fabs(static_cast<float>(step) - 20.0f) / 20.0f;
        eye(r, 1.6f, 0.45f * in, -0.5f - 0.5f * in);
        for (int i = 0; i < 3; ++i)
            through += !(r.Picture(a, b, at) && std::fabs(at[2] - 0.7f) < 0.001f);
    }
    Check(through == 0, "W3 a drawn wall walked up to and back stops all the while", "(%d)", through);
    World t = w;
    const Box top = {{-1, 0.7f, 0.75f}, {1, 0.75f, 1.5f}};
    t.shapes.push_back({top, 9, kConcrete, "table"}), t.drawn.push_back(top);
    Run s(t);
    s.rays.push_back(kEyesOwn);
    eye(s, 1.6f, 0.0f, -0.6f);
    const float over[3] = {0.1f, 0.9f, 0.2f}, overTo[3] = {0.1f, 0.9f, 1.2f}, edge[3] = {0.1f, 0.72f, 0.2f}, edgeTo[3] = {0.1f, 0.72f, 1.2f};
    const int n = s.Till(over, overTo, 0.7f, 100), m = s.Till(edge, edgeTo, 0.7f, 100);
    const bool stopped = s.Picture(edge, edgeTo, at) && std::fabs(at[2] - 0.75f) < 0.001f;
    Check(n < 14 && m < 14 && stopped, "W4 a hand level above a table seen through it passes; the table's edge stops it", "(%d and %d pictures, z %.3f)", n, m, static_cast<double>(at[2]));
}

void NotKnown() {
    float at[3];
    World w = Street();
    w.shapes.push_back({{{-3, 0, 0.7f}, {3, 3, 0.9f}}, 7, kOdd, "cube"});
    {
        Run r(w);
        r.rays.push_back(kEyesOwn);
        r.Look(2.6f, 0.0f);
        Check(r.Till(kFrom, kTo, 0.7f, 80) == 80, "K1 outside the view: stops");
        r.Look(0.0f, 0.0f);
        const int n = r.Till(kFrom, kTo, 0.7f, 80);
        Check(n < 12, "K2 ... looked at: let through", "(%d pictures)", n);
    }
    {
        World o = w;
        o.marked.push_back({{-0.3f, 1.1f, 0.35f}, {0.5f, 1.7f, 0.4f}});
        Run r(o);
        r.rays.push_back(kEyesOwn);
        const int n = r.Till(kFrom, kTo, 0.7f, 80);
        o.marked.clear(), o.drawn.push_back({{-0.3f, 1.1f, 0.35f}, {0.5f, 1.7f, 0.4f}});
        Run t(o);
        t.rays.push_back(kEyesOwn);
        const int m = t.Till(kFrom, kTo, 0.7f, 80);
        o.drawn.pop_back(), o.marked.push_back({{0.05f, 1.35f, 0.4f}, {0.15f, 1.45f, 0.75f}});
        Run s(o);
        s.rays.push_back(kEyesOwn);
        const int k = s.Till(kFrom, kTo, 0.7f, 80);
        Check(n == 80 && m == 80 && k == 80, "K3 hidden by his own gun, by a board, or his hand in it: not known, stops", "(%d %d %d)", n, m, k);
    }
    {
        Run r(w);
        r.rays.push_back(kEyesOwn);
        r.noDepth = true;
        const int n = r.Till(kFrom, kTo, 0.7f, 80);
        Run t(w);
        t.rays.push_back(kEyesOwn);
        t.farOnly = true;
        const int m = t.Till(kFrom, kTo, 0.7f, 80);
        Check(n == 80 && m == 80, "K4 no depth to read, or one that shows nothing anywhere: stops", "(%d %d)", n, m);
        // A drawn wall, then a cleared depth for a minute and a half.
        World o = w;
        o.drawn.push_back({{-3, 0, 0.7f}, {3, 3, 0.9f}});
        Run e(o);
        e.rays.push_back(kEyesOwn);
        const int seen = e.Till(kFrom, kTo, 0.7f, 20);
        e.farOnly = true, e.Drop();
        const int empty = e.Till(kFrom, kTo, 0.7f, 200);
        Check(seen == 20 && empty == 200, "K5 ... and after the wall was seen drawn: stops all the same", "(%d %d)", seen, empty);
        // A balcony's view: nothing within six metres but the floor before him a moment ago.
        World v;
        v.shapes.push_back({{{-3, 0, 0.7f}, {3, 3, 0.9f}}, 7, kOdd, "cube"}), v.shapes.push_back(kFloorShape);
        v.drawn.push_back({{-20, -1, -20}, {20, 0, 0.6f}}), v.drawn.push_back({{-300, -100, 200}, {300, 20, 220}});
        Run y(v);
        y.rays.push_back(kEyesOwn);
        y.rays.push_back({{0.0f, 1.0f, 0.3f}, {0.0f, -0.3f, 0.35f}, 0xB5, seenplaces::kTag});
        y.Look(0.0f, -1.0f);
        for (int i = 0; i < 8; ++i)
            y.Picture(kFrom, kTo, at);
        y.Look(0.0f, 0.1f);
        const int city = y.Till(kFrom, kTo, 0.7f, 80);
        Check(city < 12, "K6 a balcony's view, all of it far off: let through", "(%d pictures)", city);
    }
}

void Again() {
    World w = Street();
    w.shapes.push_back({{{-3, 0, 0.7f}, {3, 3, 0.9f}}, 7, kOdd, "cube"});
    Run r(w);
    r.rays.push_back(kEyesOwn);
    float at[3];
    r.Till(kFrom, kTo, 0.7f, 80);
    r.world.drawn.push_back({{-3, 0, 0.7f}, {3, 3, 0.9f}});
    r.Drop();
    int n = 0;
    while (n < 50 && !(r.Picture(kFrom, kTo, at) && std::fabs(at[2] - 0.7f) < 0.001f))
        ++n;
    Check(n <= 5, "R1 something's drawn there after all: it stops again", "(%d pictures)", n);
    Run s(w);
    s.rays.push_back(kEyesOwn);
    s.Till(kFrom, kTo, 0.7f, 80);
    seenplaces::TheDesk().forget.store(true);
    s.side->Done(s.now);
    s.farOnly = true, s.Drop();
    Check(s.Till(kFrom, kTo, 0.7f, 40) == 40, "R2 another level: nothing of the last one's is known");
    // More faces than are kept: the one that isn't drawn is remembered through 500 others.
    auto b = std::make_unique<seenplaces::Board>();
    const auto yes = [] { return true; };
    float behind = 0.0f;
    const float p[3] = {5, 1, 5}, n1[3] = {0, 0, -1};
    unsigned long long now = 1000;
    seenplaces::Patch ask[seenplaces::kPatches];
    seenplaces::Count seen[64], none[64];
    for (int i = 0; i < 64; ++i)
        seen[i].drawn = 5, none[i].nothing = 64;
    const float q[3] = {9, 1, 9};
    b->Passes(99, q, n1, now, yes, behind);
    b->Back(ask[0], seen, 0, 500, now);
    int k = b->Ask(ask, now);
    b->Back(ask[0], seen, 0, 500, now);
    for (int i = 0; i < 6; ++i) {
        b->Passes(7, p, n1, now, yes, behind);
        k = b->Ask(ask, now);
        b->Back(ask[0], none, 0, 500, now += 14);
    }
    const bool open = k == 1 && b->Passes(7, p, n1, now, yes, behind);
    for (int i = 0; i < 500; ++i) {
        const float o[3] = {static_cast<float>(i), 0, 0};
        b->Passes(100u + static_cast<uint32_t>(i), o, n1, now += 14, yes, behind);
        b->Ask(ask, now);
    }
    Check(open && b->Passes(7, p, n1, now, yes, behind), "R3 500 other faces after it: still known");
    int refused = 0;
    for (int i = 0; i < 100; ++i) {
        const float o[3] = {static_cast<float>(i), 5, 0};
        refused += b->Passes(1000u + static_cast<uint32_t>(i), o, n1, now + 14, yes, behind);
    }
    Check(refused == 0 && b->Ask(ask, now + 14) == seenplaces::kPatches, "R4 a hundred faces in one frame: all stop, eight are looked at");
    // Stopped again twice: for good, never to and fro.
    auto f = std::make_unique<seenplaces::Board>();
    int opened = 0;
    bool was = false;
    for (int i = 0; i < 400; ++i) {
        const bool on = f->Passes(7, p, n1, now, yes, behind);
        opened += on && !was, was = on;
        f->Ask(ask, now);
        f->Back(ask[0], i % 40 == 39 ? seen : none, 500, 900, now += 14);
    }
    Check(opened == 2 && !was, "R6 something drawn there now and then: it stops for good after the second time", "(let through %d times)", opened);
    // What's straight behind: a surface, then out of sight, then free three times over: free for good, whatever's said after.
    auto h = std::make_unique<seenplaces::Board>();
    bool sure = false;
    const auto look = [&](uint8_t code, int times) {
        for (int i = 0; i < times; ++i) {
            h->Passes(7, p, n1, now, yes, behind);
            h->Ask(ask, now);
            for (seenplaces::Count& c : none)
                c.behind = code;
            h->Back(ask[0], none, 500, 900, now += 14);
        }
        return h->Passes(7, p, n1, now, yes, behind, &sure);
    };
    const bool unknown = look(seenplaces::kNotKnown, 20);
    const bool lost = look(seenplaces::kHalves + 40, 8) && std::fabs(behind - 0.4f) < 0.001f && !sure;
    const bool met = look(20, 1) && std::fabs(behind - 0.1f) < 0.001f && sure, nearest = look(24, 3) && std::fabs(behind - 0.1f) < 0.001f;
    const bool freed = look(seenplaces::kClear, 3) && behind > 1.0f, stays = look(20, 50) && behind > 1.0f && !sure;
    Check(!unknown && lost && met && nearest && freed && stays, "R7 what's straight behind: not known holds; out of sight; a surface, the nearest; free for good", "(%d%d%d%d%d%d)", unknown, lost, met, nearest, freed, stays);
    const bool names = !seenplaces::Kept("props/streetprops/railing_01/railing_01_Mesh", 5) && seenplaces::Kept("nature/Tree_oak_01", 5) && seenplaces::Kept("tree_01", 5) &&
                       seenplaces::Kept("props/streetprops/streettree_01", 5) && !seenplaces::Kept("levels/x/street", 5);
    Check(names, "R8 a street's rail isn't a tree's");
    {
        // Where rays are let through, for who goes by the things' own faces.
        seenplaces::Open open_[seenplaces::kOpens];
        const int unsaid = h->Opens(open_);
        h->Passes(7, p, n1, now, yes, behind), h->Passed();
        const int n = h->Opens(open_);
        const float before[3] = {5.1f, 1.1f, 4.7f}, far_[3] = {5, 1, 4.5f}, aside[3] = {6.2f, 1, 5};
        Check(unsaid == 0 && n == 1 && seenplaces::NearOpen(open_[0], before, 0.4f) && !seenplaces::NearOpen(open_[0], far_, 0.4f) && !seenplaces::NearOpen(open_[0], aside, 0.4f),
              "R9 a place a ray was let through is known to a hand 40 cm from it, before it and along it", "(%d, %.2f m round)", n, static_cast<double>(open_[0].round));
    }
    Check(!b->Passes(0, p, n1, now, yes, behind) && !b->Passes(5, p, std::vector<float>{0, 0, 0}.data(), now, yes, behind), "R5 no thing, no normal: stops");
}

std::string Source(const char* name) {
    for (const char* root : {"src/", "../src/", "../../src/", "../../../src/", "../../../../src/"}) {
        std::ifstream f(std::string(root) + name, std::ios::binary);
        if (!f)
            continue;
        std::stringstream s;
        s << f.rdbuf();
        std::string t = s.str();
        t.erase(std::remove(t.begin(), t.end(), '\r'), t.end());
        return t;
    }
    return {};
}
int Count(const std::string& t, const char* what) {
    int n = 0;
    for (size_t at = t.find(what); at != std::string::npos; at = t.find(what, at + 1))
        ++n;
    return n;
}
void Rest() {
    const uint8_t from[5] = {solid::kBarrel, solid::kPalm0, solid::kPalm1, solid::kAhead0, solid::kAhead1};
    ground::Segment s[ground::kFanMost] = {{{0, 1.4f, 0}, {0, 1.4f, 1}, 0xB5, solid::kBarrel}, {{0, 1.6f, 0}, {0, -1, 0}, 0xB5, solid::kFeet}, {{1, 1, 0}, {1, 1, 0.5f}, 0xB5, solid::kPalm1}};
    int kinds = 0;
    bool fine = true;
    for (uint32_t t = 0; t < 6; ++t) {
        const int n = seenplaces::Ahead(s, 3, ground::kFanMost, t, 0xB5, from, solid::kFeet);
        fine = fine && n == 4 && s[3].tag == seenplaces::kTag && solid::Apart(s[3].from, s[3].to) < 5.0f && s[3].flags == 0xB5;
        kinds |= s[3].from[0] == 1.0f ? 1 : s[3].from[1] == 1.6f ? 2 : std::fabs(s[3].to[2] - 1.4f) < 1e-4f ? 4 : 0;
    }
    Check(fine && kinds == 7, "A1 the rays ahead in turn: the barrel's, a palm's, the eye's onto the floor; one a frame", "(%d)", kinds);
    Check(seenplaces::Ahead(s, 0, ground::kFanMost, 0, 0xB5, from, solid::kFeet) == 0 && seenplaces::Ahead(s, ground::kFanMost, ground::kFanMost, 0, 0xB5, from, solid::kFeet) == ground::kFanMost,
          "A2 no fan, or a full one: none");
    static_assert(seenplaces::kTag >= solid::kTags);
    char text[] = "hudeye 1\r\n seenplaces 0 log\r\nseenplacesx 1\r\n";
    const seenplaces::Word a = seenplaces::Take(text), none = seenplaces::Take(nullptr);
    char alone[] = "seenplaces";
    const seenplaces::Word b = seenplaces::Take(alone);
    Check(!a.on && a.log && !std::strstr(text, " seenplaces 0") && std::strstr(text, "seenplacesx 1") && std::strstr(text, "hudeye 1") && none.on && !none.log && b.on, "A3 the word");
    seenplaces::TheDesk().on.store(false);
    World w = Street();
    w.shapes.push_back({{{-3, 0, 0.7f}, {3, 3, 0.9f}}, 7, kOdd, "cube"});
    {
        Run r(w);
        r.rays.push_back(kEyesOwn);
        Check(r.Till(kFrom, kTo, 0.7f, 40) == 40, "A4 the word off: everything stops as before");
    }
    seenplaces::TheDesk().on.store(true);
    seenplaces::TheDesk().walls.store(false);
    {
        Run r(w);
        r.rays.push_back(kEyesOwn);
        Check(r.Till(kFrom, kTo, 0.7f, 40) == 40 && !seenplaces::TheDesk().On(), "A4 ... and with \"unseenwalls 0\"");
    }
    seenplaces::TheDesk().walls.store(true);
    const std::string gr = Source("ground.cpp"), sk = Source("skin.cpp"), so = Source("solidrun.cpp"), gi = Source("gripicon_run.cpp");
    if (gr.empty() || sk.empty()) {
        std::printf("skip A5 the wiring: src isn't beside this\n");
        return;
    }
    Check(Count(sk, "seenplaces::ReadWord(text);") == 1 && Count(sk, "seenplaces::ReadWord(nullptr);") == 1 && Count(gr, "g_seen.Done(") == 1 && Count(gr, "g_seen.Passes(") == 1 && Count(gr, "g_seen.Passed();") == 1 && Count(gr, "g_seen.Held(") == 1 &&
              Count(so, "seenplaces::Ahead(") == 1 && Count(gi, "g_alsoEyes") >= 2,
          "A5 the word read with a file and without; the fan's rays; the ray ahead; both eyes");
}

}  // namespace

int main() {
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &g.device, nullptr, &g.ctx))) {
        std::printf("skip: no software device\n");
        return 0;
    }
    seenplacesdraw::Start();
    const char* why = nullptr;
    for (int i = 0; i < 3000 && !seenplacesdraw::Ready(g.device, &why) && !why; ++i)
        Sleep(10);
    Check(!why && seenplacesdraw::Ready(g.device), "S1 the shader compiles and its buffers are made", "%s", why ? why : "");
    if (!why) {
        Unseen();
        Drawn();
        Behind();
        Walked();
        NotKnown();
        Again();
        Rest();
    }
    seenplacesdraw::Release();
    g.ctx->Release();
    g.device->Release();
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed;
}
