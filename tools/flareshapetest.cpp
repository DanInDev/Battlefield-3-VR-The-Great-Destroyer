// The suns' and the lamps' flares as in the flat game: src/flareshape.h and src/flareshaperun.cpp themselves (taken in whole), the game's making of the squares (0178BFD0) played here as read:
// for each lamp and each of its parts the middle, half the width and half the height in clip space, and the light.
//   a  an eye's view (square, 106 degrees, told two to one), a sun and a lamp anywhere before it, any turn of the head: each part as wide and as high in degrees as in the flat game's view,
//      round, its middle and its light where they were; the game's own way beside it: 1.27 times as wide and 2.54 times as high
//   b  after the call every number the game's own again, bit for bit; a number the game wrote itself in between stays
//   c  the flat game's own view, a sight's narrower one, a view that isn't one as read: not a bit of it changed
//   d  a picture off its middle (each eye's own angles), taller than wide: the same as a
//   e  "flareshape 2": the light and the growth by place as at the flat screen's place; 0 with "lampglare": the light alone
//   f  "lampglare": a lamp's big glow, never a small one, a ghost, or the sun's
//   g  "whiteglare": 10 degrees beside the sun never more than the word, by the glow's size alone, for every sun of the campaign (their numbers from the game's files); a billboard that looks like
//      one, a sun without such a glow; the draw's share in a scope's picture, the flat view and where nothing is hooked
//   j  pictures each made for its own lens: every part of a light's flare in one direction for both eyes, its size and light by its distance from straight ahead; without it the ghosts apart;
//      a centred picture, the scope's, the word off, the places not hooked: nothing to count from but the middle
//   h  the scope's own picture, a lamp not drawn or of the other kind: as they are; a table not as read: said once, the game's own way from then on
//   i  the words with a file and without one, in small and glued on; the sources: the word, the hook, the draw, the DLL's list
// Usage: flareshapetest (i from the project's folder). The exit code is the number of failed checks.
#include <windows.h>

ULONGLONG g_ticks = 5000;
#define GetTickCount64() g_ticks
#include "../src/flareshaperun.cpp"
#undef GetTickCount64

#include <cstdarg>
#include <cstdio>
#include <fstream>
#include <memory>
#include <random>
#include <string>

namespace scopeview {
std::atomic<bool> g_drawing{false};
}
namespace lensfitrun {
bool g_whole = true;
bool WholeAhead() { return g_whole; }
}  // namespace lensfitrun
std::vector<std::string> g_log;
void Log(const char* format, ...) {
    char line[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    g_log.push_back(line);
}

namespace {
using namespace flareshape;

int g_counted = 0, g_failed = 0;
void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    ++g_counted, g_failed += !pass;
    char detail[1400];
    va_list args;
    va_start(args, format);
    std::vsnprintf(detail, sizeof(detail), format, args);
    va_end(args);
    std::printf("%s %-3s %s: %s\n", pass ? "PASS" : "FAIL", id, what, detail);
}

struct V3 {
    float x = 0, y = 0, z = 0;
};
float Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V3 Cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
V3 Unit(V3 a) {
    const float n = std::sqrt(Dot(a, a));
    return {a.x / n, a.y / n, a.z / n};
}

// The game's view: its shape as told, its eye, its rows to clip.
struct GameView {
    alignas(16) uint8_t bytes[0x500] = {};
    V3 right, up, ahead, eye;
    float across = 1, high = 1, offAcross = 0, offUp = 0;
};
void Put(uint8_t* at, float v) { std::memcpy(at, &v, 4); }
GameView Look(V3 eye, V3 ahead, float roll, float shape, float across, float high, float offAcross = 0, float offUp = 0) {
    GameView v;
    v.eye = eye, v.ahead = Unit(ahead);
    const V3 r = Unit(Cross({0, 1, 0}, v.ahead)), u = Cross(v.ahead, r);
    const float c = std::cos(roll), s = std::sin(roll);
    v.right = {r.x * c + u.x * s, r.y * c + u.y * s, r.z * c + u.z * s}, v.up = Cross(v.ahead, v.right);
    v.across = across, v.high = high, v.offAcross = offAcross, v.offUp = offUp;
    Put(v.bytes + kShapeAt, shape);
    const float e[3] = {eye.x, eye.y, eye.z}, R[3] = {v.right.x, v.right.y, v.right.z}, U[3] = {v.up.x, v.up.y, v.up.z}, A[3] = {v.ahead.x, v.ahead.y, v.ahead.z};
    float row[4][4] = {};
    for (int i = 0; i < 3; ++i) {
        Put(v.bytes + kEyeAt + 4 * i, e[i]);
        row[i][0] = R[i] * across + A[i] * offAcross, row[i][1] = U[i] * high + A[i] * offUp, row[i][2] = A[i] * 0.999f, row[i][3] = A[i];
    }
    for (int k = 0; k < 4; ++k)
        for (int i = 0; i < 3; ++i)
            row[3][k] -= e[i] * row[i][k];
    row[3][2] -= 0.06f;
    std::memcpy(v.bytes + kClipAt, row, sizeof(row));
    return v;
}
GameView Eye(V3 eye, V3 ahead, float roll = 0) { return Look(eye, ahead, roll, 2.0f, 0.755f, 0.755f); }
GameView Flat(V3 eye, V3 ahead, float roll = 0) { return Look(eye, ahead, roll, kFlatShape, 1.0f / (kFlatHalf * kFlatShape), 1.0f / kFlatHalf); }

struct Part {
    float along = 0, wide = 1, high = 1;
    float sizeByPlace[4] = {0, 0, 0, 1}, sizeByHidden[4] = {0, 0, 0, 1}, sizeByFace[4] = {0, 0, 0, 1}, sizeByFar[4] = {0, 0, 0, 1};
    float lightByPlace[4] = {0, 0, 0, 1}, lightByHidden[4] = {0, 0, 0, 1}, lightByFace[4] = {0, 0, 0, 1}, lightByFar[4] = {0, 0, 0, 1};
    float sizeFar = 100, lightFar = 100;
};
struct Lights {
    struct One {
        alignas(16) uint8_t bytes[0x640] = {};
        std::vector<uint8_t> parts;
    };
    std::vector<std::unique_ptr<One>> all;
    std::vector<uint8_t*> buckets = std::vector<uint8_t*>(4, nullptr);
    uint8_t drawer[0x1010] = {};
    Lights() {
        *reinterpret_cast<uint8_t***>(drawer + 0xFE4) = buckets.data();
        *reinterpret_cast<uint32_t*>(drawer + 0xFE8) = 4;
    }
    One& Add(V3 at, float hider, const std::vector<Part>& parts, uint8_t kind = 0, float seen = 1.0f) {
        all.push_back(std::make_unique<One>());
        One& l = *all.back();
        const float place[3] = {at.x, at.y, at.z}, face[3] = {0, 0, -1};
        std::memcpy(l.bytes + kPlaceAt, place, 12), std::memcpy(l.bytes + kFaceAt, face, 12);
        Put(l.bytes + kHiderAt, hider), Put(l.bytes + 0x74, seen);
        l.bytes[0x45] = 1, l.bytes[kKindAt] = kind;
        l.parts.assign(parts.size() * kPartSize, 0xCD);
        for (size_t i = 0; i < parts.size(); ++i) {
            uint8_t* p = l.parts.data() + i * kPartSize;
            const Part& w = parts[i];
            Put(p + kAlongAt, w.along), Put(p + kSizeAt, w.wide), Put(p + kSizeAt + 4, w.high), Put(p + kSizeFarAt, w.sizeFar), Put(p + kLightFarAt, w.lightFar);
            std::memcpy(p + kSizeByPlace, w.sizeByPlace, 16), std::memcpy(p + kSizeByHidden, w.sizeByHidden, 16), std::memcpy(p + kSizeByFace, w.sizeByFace, 16), std::memcpy(p + kSizeByFar, w.sizeByFar, 16);
            std::memcpy(p + kLightByPlace, w.lightByPlace, 16), std::memcpy(p + kLightByHidden, w.lightByHidden, 16), std::memcpy(p + kLightByFace, w.lightByFace, 16), std::memcpy(p + kLightByFar, w.lightByFar, 16);
        }
        *reinterpret_cast<uint8_t**>(l.bytes + kPartsAt) = l.parts.data(), *reinterpret_cast<uint8_t**>(l.bytes + kPartsEndAt) = l.parts.data() + l.parts.size();
        uint8_t*& b = buckets[all.size() % 4];
        *reinterpret_cast<uint8_t**>(l.bytes + 0x620) = b, b = l.bytes;
        return l;
    }
};

// What the game makes of them: 0178BFD0 as read.
struct Square {
    float x, y, wide, high, light;
};
float GameCurve(const uint8_t* c, double t) {
    const double v = t * t * t * Float(c) + t * t * Float(c + 4) + t * Float(c + 8) + Float(c + 12);
    return static_cast<float>(v < 0 ? 0 : v > 1 ? 1 : v);
}
// from: straight ahead, where the two places inside it count from there (ownglowrun.cpp); null: the picture's middle, as the game has it.
std::vector<Square> Make(Lights& lights, const GameView& view, uint32_t kind = 0, const float* from = nullptr) {
    const float cx = from ? from[0] : 0.0f, cy = from ? from[1] : 0.0f;
    std::vector<Square> out;
    const float shape = Float(view.bytes + kShapeAt);
    for (uint8_t* b : lights.buckets)
        for (uint8_t* l = b; l; l = *reinterpret_cast<uint8_t**>(l + 0x620)) {
            if (l[kKindAt] != kind || !l[0x45] || Float(l + 0x74) == 0.0f)
                continue;
            float clip[4], p[3], away[3];
            for (int i = 0; i < 3; ++i)
                p[i] = Float(l + kPlaceAt + 4 * i), away[i] = Float(view.bytes + kEyeAt + 4 * i) - p[i];
            for (int i = 0; i < 4; ++i)
                clip[i] = p[0] * Float(view.bytes + kClipAt + 4 * i) + p[1] * Float(view.bytes + kClipAt + 16 + 4 * i) + p[2] * Float(view.bytes + kClipAt + 32 + 4 * i) + Float(view.bytes + kClipAt + 48 + 4 * i);
            const float x = clip[0] / clip[3] - cx, y = clip[1] / clip[3] - cy, r = std::sqrt(x * x + y * y), far0 = std::sqrt(away[0] * away[0] + away[1] * away[1] + away[2] * away[2]);
            const float face = std::acos((away[0] * Float(l + kFaceAt) + away[1] * Float(l + kFaceAt + 4) + away[2] * Float(l + kFaceAt + 8)) / far0) / 3.1415927f, hidden = 1.0f - Float(l + 0x74);
            for (uint8_t* e = *reinterpret_cast<uint8_t**>(l + kPartsAt); e != *reinterpret_cast<uint8_t**>(l + kPartsEndAt); e += kPartSize) {
                const float size = GameCurve(e + kSizeByPlace, r) * GameCurve(e + kSizeByHidden, hidden) * GameCurve(e + kSizeByFace, face) * GameCurve(e + kSizeByFar, far0 / Float(e + kSizeFarAt));
                const float light = GameCurve(e + kLightByPlace, r) * GameCurve(e + kLightByHidden, hidden) * GameCurve(e + kLightByFace, face) * GameCurve(e + kLightByFar, far0 / Float(e + kLightFarAt));
                const float along = 2.0f * Float(e + kAlongAt);
                out.push_back({x + cx - along * x, y + cy - along * y, static_cast<float>(1.7778 / shape * Float(e + kSizeAt) * size), static_cast<float>(1.7778 * Float(e + kSizeAt + 4) * size), light});
            }
        }
    return out;
}
void Set(int shape, float white, float lamp) { g_shape.store(shape), g_white.store(white), g_lamp.store(lamp); }
std::vector<Square> Hooked(Lights& lights, GameView& view, uint32_t kind = 0) {
    const Round round(lights.drawer, view.bytes, kind);
    return Make(lights, view, kind, round.Ahead());
}
std::vector<uint8_t> Bytes(const Lights& l) {
    std::vector<uint8_t> all;
    for (const auto& o : l.all)
        all.insert(all.end(), o->bytes, o->bytes + sizeof(o->bytes)), all.insert(all.end(), o->parts.begin(), o->parts.end());
    return all;
}

std::vector<Part> SunParts() {  // Thunder Run's desert
    std::vector<Part> p(5);
    p[0] = {0, 1.4f, 1.4f, {0, 0, 0, 0.836f}, {0, 0, -1.0f, 1.01f}}, p[1] = {0, 2.6f, 2.6f, {0, 0, 1.05f, 0}}, p[2] = {0, 2, 2, {0, 0, 0.74f, 0.28f}};
    p[3] = {0.4f, 12, 12}, p[4] = {1, 0.9f, 0.9f, {0, 0, 0, 0.8f}};
    const float a[4] = {0, 0, -0.42f, 0.75f}, hidden[4] = {-0.79f, 2.31f, -2.34f, 0.82f}, b[4] = {0, 0, 0, 0.235f}, c[4] = {0, 0, -0.61f, 0.68f};
    std::memcpy(p[0].lightByPlace, a, 16), std::memcpy(p[0].lightByHidden, hidden, 16), std::memcpy(p[1].lightByPlace, b, 16), std::memcpy(p[4].lightByPlace, c, 16);
    return p;
}
std::vector<Part> LampParts() {
    std::vector<Part> p(4);
    p[0] = {0, 1, 1, {0, 0, 0, 1}, {0, 0, -0.5f, 1}, {0, 0, -0.3f, 1}, {0, 0, -0.35f, 0.9f}}, p[1] = {0, 0.1f, 0.1f}, p[2] = {1, 2, 3}, p[3] = {0, 6, 0.1f};
    return p;
}

// ---- a, d ----
void AsFlat() {
    std::mt19937 random(5);
    std::uniform_real_distribution<float> u(-1, 1);
    Set(1, 1, 1);
    for (int off = 0; off < 2; ++off) {
        float worst = 0, middle = 0, light = 0, wideWas = 0, highWas = 0;
        int squares = 0;
        for (int i = 0; i < 400; ++i) {
            const V3 eye{u(random) * 50, 2, u(random) * 50}, ahead = Unit({u(random), u(random) * 0.5f, 1.2f + u(random)});
            const float roll = u(random);
            GameView v = off ? Look(eye, ahead, roll, 2.0f, 0.72f, 0.61f, 0.12f * u(random), 0.1f * u(random)) : Eye(eye, ahead, roll), flat = Flat(eye, ahead, roll);
            const V3 to = Unit({v.ahead.x + v.right.x * u(random) * 0.9f + v.up.x * u(random) * 0.9f, v.ahead.y + v.right.y * u(random) * 0.9f + v.up.y * u(random) * 0.9f,
                                v.ahead.z + v.right.z * u(random) * 0.9f + v.up.z * u(random) * 0.9f});
            Lights lights;
            std::vector<Part> sun = SunParts();
            for (Part& p : sun)  // (by place: the eye's own, checked beside this)
                p.sizeByPlace[2] = 0, p.sizeByPlace[3] = 1;
            lights.Add({eye.x + to.x * 9000, eye.y + to.y * 9000, eye.z + to.z * 9000}, 500, sun, 0, 0.7f);
            lights.Add({eye.x + to.x * 14, eye.y + to.y * 14, eye.z + to.z * 14}, 0.1f, LampParts(), 0, 0.4f);
            const std::vector<Square> was = Make(lights, v), now = Hooked(lights, v), want = Make(lights, flat);
            for (size_t k = 0; k < now.size(); ++k) {
                if (want[k].wide <= 0)
                    continue;
                ++squares;
                worst = std::max({worst, std::fabs(now[k].wide / v.across / (want[k].wide / flat.across) - 1), std::fabs(now[k].high / v.high / (want[k].high / flat.high) - 1)});
                middle = std::max({middle, std::fabs(now[k].x - was[k].x), std::fabs(now[k].y - was[k].y)}), light = std::max(light, std::fabs(now[k].light - was[k].light));
                wideWas = std::max(wideWas, was[k].wide / v.across / (want[k].wide / flat.across)), highWas = std::max(highWas, was[k].high / v.high / (want[k].high / flat.high));
            }
        }
        Report(off ? "d1" : "a1", off ? "each eye's picture off its middle and wider than high: the same" : "every part as wide and as high as in the flat game, its middle and its light as they were",
               squares > 3000 && worst < 0.002f && middle == 0 && light == 0, "%d squares, %.4f off at the most, middles %.5f, light %.5f; the game's own way %.2f times as wide and %.2f times as high", squares, worst,
               middle, light, wideWas, highWas);
        if (!off)
            Report("a2", "the fault itself: 1.27 times as wide and 2.54 times as high without it", std::fabs(wideWas - 1.272f) < 0.02f && std::fabs(highWas - 2.544f) < 0.03f, "%.3f and %.3f", wideWas, highWas);
    }
}

// ---- b, c ----
void PutBack() {
    std::mt19937 random(9);
    std::uniform_real_distribution<float> u(-1, 1);
    int differ = 0, flatDiffer = 0;
    for (int i = 0; i < 300; ++i) {
        Set(i % 3, 0.1f, i % 2 ? 0.6f : 1.0f);
        Lights lights;
        lights.Add({u(random) * 3000, u(random) * 2000, 9000}, 500, SunParts());
        lights.Add({u(random) * 5, u(random) * 5, 9}, 0.1f, LampParts());
        const std::vector<uint8_t> before = Bytes(lights);
        GameView v = Eye({}, {0.1f * u(random), 0, 1});
        const GameView was = v;
        Hooked(lights, v);
        differ += Bytes(lights) != before || std::memcmp(was.bytes, v.bytes, sizeof(v.bytes));
        Set(1, i % 2 ? kWhite : 1.0f, i % 2 ? kLamp : 1.0f);
        GameView views[3] = {Flat({}, {0, 0.1f, 1}), Look({}, {0, 0, 1}, 0, kFlatShape, 4.0f, 4.0f * kFlatShape), Eye({}, {0, 0, 1})};
        std::memset(views[2].bytes + kClipAt, 0, 64);
        for (GameView& w : views) {
            const Round round(lights.drawer, w.bytes, 0);
            flatDiffer += Bytes(lights) != before;
        }
    }
    Report("b1", "after the call: every number the game's own, bit for bit, the view never touched", differ == 0, "%d of 300 otherwise", differ);
    Report("c1", "the flat game's own view, a sight's narrower one of the same shape, one that isn't a view as read: not a bit changed even inside the call", flatDiffer == 0, "%d of 900 otherwise", flatDiffer);
    Lights lights;
    Lights::One& l = lights.Add({0, 0, 9}, 0.1f, LampParts());
    GameView v = Eye({}, {0, 0, 1});
    Set(1, 1, 0.6f);
    const float was = Float(l.parts.data() + kSizeAt);
    {
        const Round round(lights.drawer, v.bytes, 0);
        Put(l.parts.data() + kPartSize + kSizeAt, 7.0f);
    }
    Report("b2", "a number the game wrote itself during the call stays, the others come back", Float(l.parts.data() + kPartSize + kSizeAt) == 7.0f && Float(l.parts.data() + kSizeAt) == was, "%.2f and %.2f",
           Float(l.parts.data() + kPartSize + kSizeAt), Float(l.parts.data() + kSizeAt));
}

// ---- e ----
void ByPlace() {
    Set(2, 1, 1);
    float worst = 0, past = 1, there = 0;
    for (int i = 0; i <= 50; ++i) {
        const float up = std::tan(static_cast<float>(i) / 57.29578f);
        Lights lights;
        lights.Add({0, up * 9000, 9000}, 500, SunParts());
        GameView v = Eye({}, {0, 0, 1}), flat = Flat({}, {0, 0, 1});
        const std::vector<Square> now = Hooked(lights, v), want = Make(lights, flat);
        if (i <= 27)
            for (size_t k = 0; k < now.size(); ++k)
                worst = std::max({worst, std::fabs(now[k].light - want[k].light), std::fabs(now[k].high / v.high - want[k].high / flat.high)});
        if (i == 40)
            past = now[4].light;
        Set(1, 1, 1);
        if (i == 40)
            there = Hooked(lights, v)[4].light;
        Set(2, 1, 1);
    }
    Report("e1", "\"flareshape 2\": light and growth by the flat screen's place, past its edge as at it; with 1 by the eye's own picture", worst < 0.003f && std::fabs(past - 0.07f) < 0.01f && there > 0.2f,
           "%.4f off at the most up to 27 degrees; a ghost with the sun 40 degrees up: %.3f and %.3f", worst, past, there);
}

// ---- f ----
void Lamps() {
    float light[2][5] = {}, size[2] = {};
    bool rest = true;
    for (int k = 0; k < 2; ++k) {
        Set(1, 0.1f, k ? 0.6f : 1.0f);
        Lights lights;
        std::vector<Part> parts = LampParts();
        parts.push_back({0, 0.33f, 0.33f});
        lights.Add({0.5f, 0.3f, 9}, 0.1f, parts, 0, 0.8f);
        GameView v = Eye({}, {0, 0, 1});
        const std::vector<Square> now = Hooked(lights, v);
        for (int i = 0; i < 5; ++i)
            light[k][i] = now[i].light;
        size[k] = now[0].wide;
        Lights sun;
        sun.Add({0, 300, 9000}, 500, SunParts());
        const std::vector<Square> was = Make(sun, v), sunNow = Hooked(sun, v);
        for (size_t i = 0; i < was.size(); ++i)
            rest &= sunNow[i].light == was[i].light;
    }
    const float mid = light[1][4] / light[0][4];
    Report("f1", "a lamp's glow of 25 degrees and up at 0.6 of its light, its size the same; its small core, its ghost and a streak whole; one of 17 between; the sun's not by this word",
           std::fabs(light[1][0] / light[0][0] - 0.6f) < 0.01f && size[0] == size[1] && light[1][1] == light[0][1] && light[1][2] == light[0][2] && light[1][3] == light[0][3] && mid > 0.65f && mid < 0.95f && rest,
           "%.3f; %.3f %.3f %.3f; %.3f; the sun's %s", light[1][0] / light[0][0], light[1][1] / light[0][1], light[1][2] / light[0][2], light[1][3] / light[0][3], mid, rest ? "whole" : "CHANGED");
    bool falls = LampLet(0.6f, 0.0f) == 1.0f && LampLet(1.0f, 9.0f) == 1.0f && LampLet(0.0f, 9.0f) < 0.001f;
    for (float h = 0; h < 3; h += 0.01f)
        falls &= LampLet(0.6f, h + 0.01f) <= LampLet(0.6f, h);
    Report("f2", "the share: 1 at 12 degrees and under, falling to the word at 24, never back", falls && LampLet(0.6f, 0.2f) == 1.0f && std::fabs(LampLet(0.6f, 0.46f) - 0.6f) < 0.01f, "%.3f %.3f %.3f", LampLet(0.6f, 0.2f),
           LampLet(0.6f, 0.3f), LampLet(0.6f, 0.46f));
}

// ---- g ----
struct SunOf {
    const char* name;
    std::vector<Part> parts;
};
// Every sun of the campaign that has a glow of its own, from the levels' data: the white one (FX/LensFlares/Shaders 900ef1ee) or the yellow one (1d968dc7) and the parts after it that matter here.
std::vector<SunOf> Suns() {
    const auto part = [](float along, float size, std::initializer_list<float> byPlace, std::initializer_list<float> light, float full) {
        Part p{along, size, size};
        std::copy(byPlace.begin(), byPlace.end(), p.sizeByPlace + 2), std::copy(light.begin(), light.end(), p.lightByPlace + 2);
        p.lightByHidden[3] = full;
        return p;
    };
    const auto white = [&](float size, std::initializer_list<float> byPlace, std::initializer_list<float> light, float full) {
        return std::vector<Part>{part(0, size, byPlace, light, full), part(0, 2.6f, {1.05f, 0.0f}, {0.0f, 0.235f}, 1), part(0, 2, {0.743f, 0.278f}, {-0.17f, 1.0f}, 1), part(1, 0.9f, {0.0f, 0.8f}, {-0.61f, 0.68f}, 1)};
    };
    const auto yellow = [&](float size, float light) {
        return std::vector<Part>{part(0, size, {0.3333f, 0.6567f}, {0.0f, light}, 1), part(3, 10, {0.27f, 0.255f}, {0.9f, 0.0f}, 1), part(0.2f, 2, {0.0f, 0.325f}, {3.9f, 0.04f}, 1), part(0, 4, {-1.403f, 0.991f}, {-0.346f, 0.195f}, 1)};
    };
    return {{"Thunder Run, the desert", white(1.4f, {0, 0.836f}, {-0.42f, 0.754f}, 0.816f)}, {"... its streets", white(1, {-0.49f, 0.992f}, {-0.352f, 1.014f}, 0.984f)},
            {"... before the city", white(1.4f, {0, 0.835f}, {-0.142f, 0.225f}, 0.816f)},    {"Going Hunting", white(5, {0, 0.805f}, {0, 0.125f}, 0.6f)},
            {"Comrades", white(0.8f, {-0.561f, 1.006f}, {-0.04f, 0.238f}, 1)},               {"Rock and a Hard Place", white(4, {-0.468f, 1.046f}, {-0.245f, 0.253f}, 0.3f)},
            {"... its second", white(1, {-0.468f, 1.046f}, {-0.245f, 0.253f}, 0.3f)},        {"Swordbreaker (yellow)", yellow(1.5f, 0.995f)},
            {"Kaffarov (yellow)", yellow(1, 0.995f)}};
}
void WhiteGlow() {
    Set(1, kWhite, 0.6f);
    float worst = 0, heart = 9, others = 0;
    bool smaller = true;
    std::string per;
    for (const SunOf& s : Suns()) {
        const bool yellow = std::strstr(s.name, "yellow") != nullptr;
        for (int up = 0; up <= 50; up += 5) {
            Lights lights;
            lights.Add({0, std::tan(up / 57.29578f) * 9000, 9000}, 500, s.parts);
            GameView v = Eye({}, {0, 0, 1});
            Set(1, 1, 0.6f);
            const std::vector<Square> whole = Hooked(lights, v);
            Set(1, kWhite, 0.6f);
            const std::vector<Square> now = Hooked(lights, v);
            for (size_t i = 0; i < now.size(); ++i) {
                const bool own = i == 0 || (yellow && i == 3);
                if (!own) {
                    others = std::max(others, std::fabs(now[i].high - whole[i].high));
                    continue;
                }
                const float light = now[i].light * (yellow ? kYellowLight : kWhiteLight), half = now[i].high / v.high;
                worst = std::max(worst, light * SunLight(std::tan(10 / 57.29578f) / std::max(half, 0.001f)));
                smaller &= now[i].high <= whole[i].high && now[i].wide <= whole[i].wide && now[i].light == whole[i].light;
                if (whole[i].high / v.high > 0.18f)  // (the yellow one's second goes to nothing by itself)
                    heart = std::min(heart, half);
                if (!up && !i) {
                    char one[160];
                    std::snprintf(one, sizeof(one), "%s%s %.0f to %.0f degrees, %.1f in its middle, %.2f at 5 and %.2f at 10", per.empty() ? "" : "; ", s.name, std::atan(whole[i].high / v.high) * 57.3f,
                                  std::atan(half) * 57.3f, light * SunLight(0), light * SunLight(std::tan(5 / 57.29578f) / half), light * SunLight(std::tan(10 / 57.29578f) / half));
                    per += one;
                }
            }
        }
    }
    Report("g1", "every sun's own glow, white and yellow, 0 to 50 degrees off the middle: 10 degrees beside it never more than the word, by its size alone (never larger, its light the game's), the halo, the dirt and the ghosts not touched",
           worst < kWhite * 1.02f && worst > kWhite * 0.9f && smaller && others == 0 && heart > 0.17f, "%.3f at the most, %.2f the smallest; %s", worst, heart, per.c_str());
    // The Great Destroyer's street: a sun's hider and one part. Its sun: a first part of no size, then one that grows.
    Set(1, kWhite, 0.6f);
    Lights board, great;
    std::vector<Part> one(1), sky(3);
    one[0].wide = one[0].high = 0.5f;
    board.Add({0, 0, 60}, 50, one);
    sky[0].wide = sky[0].high = 0, sky[1].wide = sky[1].high = 2, sky[1].sizeByPlace[2] = 0.3f, sky[1].sizeByPlace[3] = 0.69f, sky[2].along = 1;
    great.Add({0, 0, 9000}, 5000, sky);
    GameView v = Eye({}, {0, 0, 1});
    const std::vector<Square> b = Hooked(board, v), g = Hooked(great, v);
    Set(1, 1, 1);
    const std::vector<Square> bWas = Hooked(board, v), gWas = Hooked(great, v);
    Report("g2", "a lone billboard with a sun's hider is a lamp (its light held, its size left); a sun with no glow of its own is left whole",
           b[0].wide == bWas[0].wide && std::fabs(b[0].light / bWas[0].light - 0.6f) < 0.01f && g[1].wide == gWas[1].wide && g[1].light == gWas[1].light, "%.3f of its light; %.3f and %.3f", b[0].light / bWas[0].light,
           g[1].wide, gWas[1].wide);
    // What the draw asks: the flare gone through lately, a scope's own picture, no hook.
    Set(1, kWhite, 0.6f);
    Lights sun;
    sun.Add({0, 300, 9000}, 500, SunParts());
    Hooked(sun, v);
    const float seen = flareshape::White();
    g_ticks += 1001;
    const float none = flareshape::White();
    scopeview::g_drawing = true;
    const float scope = flareshape::White();
    scopeview::g_drawing = false;
    GameView flat = Flat({}, {0, 0, 1});
    Hooked(sun, flat);
    const float inFlat = flareshape::White();
    Set(1, 1.0f, 0.6f);
    g_ticks += 1001;
    Report("g3", "the draw's share: whole where its size is seen to, in a scope's own picture, in the flat game's view and with \"whiteglare 1\"; a tenth where the game's making of it isn't hooked",
           seen == 1.0f && none == kNoHook && scope == 1.0f && inFlat == 1.0f && flareshape::White() == 1.0f, "%.2f %.2f %.2f %.2f %.2f", seen, none, scope, inFlat, flareshape::White());
    bool falls = SunLight(0) == 0.9f && SunLight(1) < 0.001f && SunLight(2) == 0.0f, back = true;
    for (float r = 0; r < 1.2f; r += 0.01f)
        falls &= SunLight(r + 0.01f) <= SunLight(r);
    for (float light = 0.001f; light < 0.89f; light *= 1.1f)
        back &= std::fabs(SunLight(SunReach(light)) / light - 1.0f) < 0.01f;
    Report("g4", "the sun's picture's own light, falling from its middle to nothing at its edge, and where it falls to a light; the two shaders",
           falls && back && IsWhite(0x14b9e2a6ee6e989bull) && IsWhite(0x695c413cd5af425dull) && !IsWhite(0xe50685070c30565dull), "%s, %s", falls ? "falls" : "DOESN'T", back ? "found" : "NOT FOUND");
}

// ---- h ----
void Others() {
    Set(1, 0.1f, 0.6f);
    Lights lights;
    lights.Add({0, 0, 9}, 0.1f, LampParts());
    Lights::One &half = lights.Add({0, 1, 9}, 0.1f, LampParts(), 1), &out = lights.Add({1, 0, 9}, 0.1f, LampParts());
    out.bytes[0x45] = 0;
    GameView v = Eye({}, {0, 0, 1});
    const std::vector<uint8_t> before = Bytes(lights), halfWas = half.parts, outWas = out.parts;
    bool scope = false, others = false;
    {
        scopeview::g_drawing = true;
        const Round round(lights.drawer, v.bytes, 0);
        scope = Bytes(lights) == before;
        scopeview::g_drawing = false;
    }
    {
        const Round round(lights.drawer, v.bytes, 0);
        others = half.parts == halfWas && out.parts == outWas && Bytes(lights) != before;
    }
    Report("h1", "the scope's own picture: nothing changed; a lamp not drawn, or of the other call's kind: left", scope && others && Bytes(lights) == before, "%d %d", scope, others);
    g_log.clear();
    Lights bad;
    bad.buckets[0] = reinterpret_cast<uint8_t*>(uintptr_t{0x10});
    for (int i = 0; i < 3; ++i)
        const Round round(bad.drawer, v.bytes, 0);
    bool stays = false;
    {
        const Round round(lights.drawer, v.bytes, 0);
        stays = Bytes(lights) == before;
    }
    Report("h2", "a table not as read: no fall, said once, the game's own way from then on", g_log.size() == 1 && g_broken && stays, "%d lines", static_cast<int>(g_log.size()));
    g_broken = false;
}

// ---- i ----
std::string Source(const char* path) {
    std::ifstream f(path, std::ios::binary);
    std::string s((std::istreambuf_iterator<char>(f)), {});
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    return s;
}
void WordsRead() {
    Set(0, 1, 1);
    char some[] = "tips 0\r\nwhiteglare 0.2\r\nflareshape 2\r\nlampglare\r\nsunglare 0.35", off[] = "flareshape 0\nwhiteglare 1\nlampglare 1\n", glued[] = "flareshapes 0\nsunflareshape 0\n";
    ReadWords(some);
    const bool read = g_shape == 2 && std::fabs(g_white - 0.2f) < 1e-6f && g_lamp == 1.0f && !std::strstr(some, "flareshape") && !std::strstr(some, "whiteglare") && std::strstr(some, "sunglare 0.35") && std::strstr(some, "tips 0");
    ReadWords(off);
    const bool offRead = !Wanted() && flareshape::White() == 1.0f;
    ReadWords(glued);
    const bool without = g_shape == kShape && g_white == kWhite && g_lamp == kLamp && kShape == 1 && Wanted();
    ReadWords(off);
    ReadWords(nullptr);
    const bool none = g_shape == kShape && g_white == kWhite && g_lamp == kLamp;
    Report("i1", "the words read and taken out, off, without a line and without a file", read && offRead && without && none, "%d %d %d %d", read, offRead, without, none);
    const std::string skin = Source("src/skin.cpp"), hook = Source("src/ownglowrun.cpp"), effects = Source("src/effects.cpp"), lists = Source("CMakeLists.txt");
    if (skin.empty() || hook.empty()) {
        std::printf("SKIP i2: not in the project's folder\n");
        return;
    }
    const auto has = [](const std::string& s, const char* what) { return s.find(what) != std::string::npos; };
    const bool words = has(skin, "\n        flareshape::ReadWords(nullptr);") && has(skin, "\n    flareshape::ReadWords(text);");
    const size_t at = hook.find("void __fastcall ReadHook("), round = hook.find("const flareshape::Round shaped(drawer, view, kind);", at), game = hook.find("g_read(drawer", at);
    const bool hooked = at != std::string::npos && round != std::string::npos && round < game;
    const bool drawn = has(effects, "flareshape::IsWhite(sum) ? flareshape::White() : 1.0f;"), list = has(lists, "\n    src/flareshaperun.cpp\n");
    Report("i2", "the sources: the words' two places, the hook before the game's own, the white glow's draw, the DLL's list", words && hooked && drawn && list, "%d %d %d %d", words, hooked, drawn, list);
}

}  // namespace

// ---- j ----
void OneDirection() {
    std::mt19937 random(11);
    std::uniform_real_distribution<float> u(-1, 1);
    Set(1, kWhite, kLamp);
    float worst[2] = {}, size = 0, light = 0;
    int squares = 0;
    const V3 eye{0, 2, 0};
    for (int can = 0; can < 2; ++can) {
        SetAhead(can != 0);
        for (int i = 0; i < 300; ++i) {
            const V3 ahead = Unit({u(random), u(random) * 0.5f, 1.2f + u(random)});
            const float roll = u(random), scale = 0.658f, out = 0.33f * std::fabs(u(random)), up = 0.2f * u(random);
            // (The left eye's straight ahead right of its picture's middle, the right eye's left of it, both as far up: the same light, far away.)
            GameView eyes[2] = {Look(eye, ahead, roll, 2.0f, scale, scale, out, up), Look(eye, ahead, roll, 2.0f, scale, scale, -out, up)};
            const V3 to = Unit({eyes[0].ahead.x + eyes[0].right.x * u(random) * 0.9f + eyes[0].up.x * u(random) * 0.9f, eyes[0].ahead.y + eyes[0].right.y * u(random) * 0.9f + eyes[0].up.y * u(random) * 0.9f,
                                eyes[0].ahead.z + eyes[0].right.z * u(random) * 0.9f + eyes[0].up.z * u(random) * 0.9f});
            Lights lights;
            lights.Add({eye.x + to.x * 9000, eye.y + to.y * 9000, eye.z + to.z * 9000}, 500, SunParts(), 0, 0.7f);
            const std::vector<Square> l = Hooked(lights, eyes[0]), r = Hooked(lights, eyes[1]);
            for (size_t k = 0; k < l.size(); ++k) {
                ++squares;
                // Each part's direction, a tangent across and up from straight ahead.
                const float lx = (l[k].x - out) / scale, rx = (r[k].x + out) / scale, ly = (l[k].y - up) / scale, ry = (r[k].y - up) / scale;
                worst[can] = std::max({worst[can], std::fabs(lx - rx), std::fabs(ly - ry)});
                if (can)
                    size = std::max({size, std::fabs(l[k].wide - r[k].wide), std::fabs(l[k].high - r[k].high)}), light = std::max(light, std::fabs(l[k].light - r[k].light));
            }
        }
    }
    Report("j1", "a far light's glow, halo and ghosts in one direction for both eyes, as big and as bright in each", worst[1] < 0.0005f && size < 0.0005f && light < 0.0005f && squares > 2000,
           "%d squares; %.5f of a tangent apart at the most (%.3f by the pictures' middles), sizes %.5f, light %.5f", squares, worst[1], worst[0], size, light);
    // A light straight ahead: every part on it, in both eyes.
    GameView left = Look(eye, {0, 0, 1}, 0, 2.0f, 0.658f, 0.658f, 0.165f, 0.193f);
    Lights lights;
    lights.Add({0, 2, 9000}, 500, SunParts(), 0, 0.7f);
    const std::vector<Square> on = Hooked(lights, left);
    float off = 0;
    for (const Square& q : on)
        off = std::max({off, std::fabs(q.x - 0.165f), std::fabs(q.y - 0.193f)});
    // Nothing to count from but the middle: a centred picture, the scope's, the word off, no hooks.
    GameView centred = Eye(eye, {0, 0, 1});
    const auto from = [&](GameView& v) {
        const Round round(lights.drawer, v.bytes, 0);
        return round.Ahead() != nullptr;
    };
    const bool moved = from(left), middle = from(centred);
    scopeview::g_drawing.store(true);
    const bool scope = from(left);
    scopeview::g_drawing.store(false), lensfitrun::g_whole = false;
    const bool word = from(left);
    lensfitrun::g_whole = true, SetAhead(false);
    const bool hooks = from(left);
    // Every word of its own off: the ghosts through straight ahead all the same.
    SetAhead(true), Set(0, 1, 1);
    const bool alone = from(left);
    SetAhead(false), Set(1, 1, 1);
    Report("j2", "a light straight ahead: every part on it; no other place than the middle for a centred picture, the scope's, with the word off or without the hooks; with it, whatever the flares' other words say",
           off < 0.0005f && moved && alone && !middle && !scope && !word && !hooks, "%.5f off; %d %d, %d %d %d %d", off, moved, alone, middle, scope, word, hooks);
}

int main() {
    AsFlat();
    OneDirection();
    PutBack();
    ByPlace();
    Lamps();
    WhiteGlow();
    Others();
    WordsRead();
    for (const std::string& l : g_log)
        std::printf("  log: %s\n", l.c_str());
    std::printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
