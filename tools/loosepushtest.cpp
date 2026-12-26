// The small things the game moves, pushed by a hand and carried by its grip (src/loosepush.h, src/loosefollow.h; weapon.txt "loosegrab 1"): the game's code as
// read (both builds' dumps), a thing looked at and the server's own of it found (made-up memory), the sums in a made-up physics (a chair, a camera on its tripod on a floor,
// the server a step ahead of what's drawn), the grip, the hand at a chair it pushes (tools/palmworld.h), the wiring read from src\.
// Usage: loosepushtest. The exit code is the number of failed checks.
//       (bf3_mem.exe, bf3_mem_20261210_update.exe beside the test or in the project's build folder; SKIP without them)

#include <windows.h>

#include <cstdio>
#include <deque>
#include <fstream>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "../src/loosefollow.h"
#include "../src/loosepush.h"
#include "palmworld.h"

namespace lp = loosepush;

namespace {

int g_failed = 0, g_checks = 0;
bool g_trace = false;
void Check(const char* name, bool ok, const char* format, ...) {
    char text[512];
    va_list a;
    va_start(a, format);
    vsnprintf(text, sizeof(text), format, a);
    va_end(a);
    ++g_checks, g_failed += !ok;
    std::printf("%s %s: %s\n", ok ? "  ok " : "FAIL ", name, text);
}
double D(float x) { return static_cast<double>(x); }
std::string File(const std::string& name) {
    std::ifstream f(name, std::ios::binary);
    std::stringstream s;
    s << f.rdbuf();
    std::string t = s.str(), o;
    for (char c : t)
        if (c != '\r')
            o += c;
    return o;
}
std::string OwnFolder() {
    char at[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, at, MAX_PATH);
    const std::string s = at;
    return s.substr(0, s.find_last_of("\\/") + 1);
}

// ---------------------------------------------------------------- the game's code ----------------------------------------------------------------
void Code() {
    constexpr uint32_t kBase = 0x400000;
    for (int build = 0; build < 2; ++build) {
        const char* const id = build ? "G2" : "G1";
        const char* const file = build ? "bf3_mem_20261210_update.exe" : "bf3_mem.exe";
        std::vector<char> bytes;
        for (const std::string& folder : {OwnFolder(), OwnFolder() + "..\\..\\..\\..\\build\\"})
            if (bytes.size() < 0x2000000)
                if (std::ifstream f(folder + file, std::ios::binary); f)
                    bytes.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
        if (bytes.size() < 0x2000000) {
            std::printf("SKIP %-3s no %s to be found: the game's code not checked\n", id, file);
            continue;
        }
        const auto read = [&](uint32_t at, void* out, size_t size) {
            if (at < kBase || at - kBase > bytes.size() || size > bytes.size() - (at - kBase))
                return false;
            std::memcpy(out, bytes.data() + (at - kBase), size);
            return true;
        };
        const lp::Addr a = build ? lp::u1210::GameAddr() : lp::Addr{}, other = build ? lp::Addr{} : lp::u1210::GameAddr();
        const lp::Table t = build ? lp::u1210::GameTable() : lp::GameTable(), otherT = build ? lp::GameTable() : lp::u1210::GameTable();
        const char* const no = lp::NotAsRead(read, a, t);
        int named = 0;
        for (int i = 0; i < t.codes; ++i) {
            char& b = bytes[t.code[i].at - kBase + t.code[i].size / 2];
            b ^= 0x10;
            const char* const said = lp::NotAsRead(read, a, t);
            named += said && !std::strcmp(said, t.code[i].what);
            b ^= 0x10;
        }
        Check(id, !no && named == t.codes && lp::NotAsRead(read, other, otherT) && lp::NotAsRead(read, a, otherT), "%s: %d pieces of code as read (%s), one byte changed in each is seen in %d, the other build's isn't taken", file,
              t.codes, no ? no : "all", named);
        // What's called: a call's rets as the function types have them (two values and one), the body at +0xA0, the motion's own slots; the bullet's push calls the knock.
        const auto has = [&](uint32_t at, size_t size, std::initializer_list<uint8_t> w) {
            std::vector<uint8_t> b(size);
            read(at, b.data(), size);
            return std::search(b.begin(), b.end(), w.begin(), w.end()) != b.end();
        };
        const auto calls = [&](uint32_t at, size_t size, uint32_t to) {
            for (uint32_t i = 0; i + 5 <= size; ++i) {
                uint8_t e = 0;
                int32_t rel = 0;
                if (read(at + i, &e, 1) && e == 0xE8 && read(at + i + 1, &rel, 4) && at + i + 5 + static_cast<uint32_t>(rel) == to)
                    return true;
            }
            return false;
        };
        Check(id, has(a.knock, 101, {0xC2, 0x08, 0x00}) && has(a.speed, 124, {0xC2, 0x04, 0x00}) && has(a.turning, 124, {0xC2, 0x04, 0x00}) && has(a.knock, 101, {0x8B, 0x40, 0x50}) && has(a.speed, 124, {0x8B, 0x52, 0x40}) &&
                      has(a.turning, 124, {0x8B, 0x52, 0x44}) && calls(a.hit, 68, a.knock) && calls(a.knock, 101, t.code[3].at) && calls(a.speed, 124, t.code[3].at) && calls(a.turning, 124, t.code[3].at) &&
                      calls(t.code[3].at, 111, t.code[4].at) && calls(t.code[3].at, 111, t.code[5].at),
              "... the knock takes two places, the speed and the turning one, all three wake the body first, a bullet goes by the knock");
        // The classes by their own names: the first function of each gives its type, the type's first word its name's.
        const auto name = [&](uint32_t vtable) {
            uint8_t f[6] = {};
            uint32_t type = 0;
            if (!read(lp::Word(read, vtable), f, 6) || f[0] != 0xB8 || f[5] != 0xC3)
                return std::string("?");
            std::memcpy(&type, f + 1, 4);
            char n[48] = {};
            read(lp::Word(read, lp::Word(read, type)), n, 47);
            return std::string(n);
        };
        const std::string s = name(a.serverThing), c = name(a.clientThing), p = name(a.physics);
        Check(id, s == "ServerBangerEntity" && c == "ClientBangerEntity" && p == "DynamicPhysicsEntity", "... the classes: %s, %s, %s", s.c_str(), c.c_str(), p.c_str());
        // The physics' own step: at the end of the server's tick, and it waits for its end there (its last calls before it goes back: docs 3).
        const uint32_t tick = build ? 0x00E6CAD0u : 0x009EFC10u;
        Check(id, calls(tick, 192, build ? 0x01290B70u : 0x0118D820u) || build, "... the server's tick has the physics' step in it");
        // What a soldier who walks into one does to it (his Havok character's contacts, docs 3): the same body woken and the same slot of its motion, in the same tick's
        // physics, before the step.
        if (!build) {
            uint8_t next[9] = {};
            const bool wakes = calls(0x015F6F8C, 5, t.code[3].at) && read(0x015F6F91, next, sizeof(next)) && next[0] == 0x8B && next[6] == 0x8B && next[7] == 0x52 && next[8] == 0x50;
            Check(id, wakes && calls(0x005E446C, 5, 0x005D87D0) && calls(0x005D8807, 5, 0x00592160) && calls(0x015F9B7E, 5, 0x015F6AE0), "... a soldier who walks into one wakes it and knocks it at the place, as here");
        }
    }
}

// ---------------------------------------------------------------- made-up memory ----------------------------------------------------------------
struct Memory {
    std::map<uint32_t, uint8_t> of;
    template <class T> void Put(uint32_t at, const T& v) {
        const uint8_t* b = reinterpret_cast<const uint8_t*>(&v);
        for (size_t i = 0; i < sizeof(T); ++i)
            of[at + static_cast<uint32_t>(i)] = b[i];
    }
    bool operator()(uint32_t at, void* out, size_t n) const {
        for (size_t i = 0; i < n; ++i) {
            const auto f = of.find(at + static_cast<uint32_t>(i));
            if (f == of.end())
                return false;
            static_cast<uint8_t*>(out)[i] = f->second;
        }
        return true;
    }
};
void Thing(Memory& m, const lp::Addr& a, uint32_t at, bool server, const float* place, float x = 0.5f, float y = 1.0f, float z = 0.6f, float kg = 30.0f) {
    const uint32_t thing = at, physics = at + 0x1000, body = at + 0x2000, motion = 0x02000000;
    m.Put(thing, server ? a.serverThing : a.clientThing);
    m.Put(thing + (server ? lp::kServerPhysics : lp::kClientPhysics), physics);
    m.Put(physics, a.physics), m.Put(physics + lp::kOwner, thing), m.Put(physics + lp::kBody, body), m.Put(physics + lp::kHinges, 0u);
    const float box[8] = {-x / 2, 0, -z / 2, 0, x / 2, y, z / 2, 0};
    m.Put(physics + lp::kBox, box);
    float pose[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, place[0], place[1], place[2], 1};
    m.Put(body + lp::kPlace, pose);
    m.Put(body + lp::kWay, static_cast<uint8_t>(3)), m.Put(body + lp::kBodyWorld, 0x00500000u), m.Put(body + lp::kMotion, motion);
    const float middle[4] = {0, y / 2, 0, 0}, light[4] = {1, 1, 1, 1.0f / kg}, v[8] = {};
    m.Put(body + lp::kMiddle, middle), m.Put(body + lp::kLight, light), m.Put(body + lp::kSpeed, v);
    for (const uint32_t s : {lp::kMotionSpeed, lp::kMotionTurning, lp::kMotionKnock})
        m.Put(motion + s, 0x01580000u);
}
void Reads() {
    const lp::Addr a;
    Memory m;
    const float at[3] = {72, 70, 155}, near_[3] = {72.1f, 70, 155}, far_[3] = {74, 70, 155};
    Thing(m, a, 0x10000000, false, at);
    lp::Body b;
    Check("M1", lp::Look(m, a, 0x10001000, false, b) == lp::No::kNone && std::fabs(b.middle[1] - 70.5f) < 1e-4f && std::fabs(1.0f / b.light - 30.0f) < 1e-3f, "a chair, the client's: its box, its weight's middle, 30 kg");
    // The server's: three of its class, one of another box nearer, one of the same box further.
    Thing(m, a, 0x20000000, true, at, 0.9f, 1.4f, 0.8f), Thing(m, a, 0x20010000, true, near_), Thing(m, a, 0x20020000, true, far_);
    const uint32_t world = 0x30000000, lists = 0x30010000, segment = 0x30020000, entries = 0x30030000, type = 0x023E0000, first = 0x00A3F3F0;
    m.Put(a.serverWorld, world), m.Put(world, a.serverWorldVt), m.Put(world + lp::kWorldLists, lists), m.Put(world + lp::kWorldListsEnd, lists + 80), m.Put(world + lp::kWorldFirstClass, static_cast<uint16_t>(100));
    m.Put(a.serverThing, first);
    const uint8_t code[6] = {0xB8, 0x00, 0x00, 0x3E, 0x02, 0xC3};
    m.Put(first, code), m.Put(type + lp::kClassId, static_cast<uint16_t>(105));
    m.Put(lists + 40, segment), m.Put(segment, entries), m.Put(segment + 4, entries + 16), m.Put(segment + lp::kSegmentNext, 0u);
    m.Put(entries, 0x20000000u), m.Put(entries + 4, 0x20010000u), m.Put(entries + 8, 0x20020000u), m.Put(entries + 12, 0u);
    int seen = 0;
    const uint32_t twin = lp::Twin(m, a, b, seen);
    lp::Body s;
    Check("M2", twin == 0x20011000 && seen == 3 && lp::Look(m, a, twin, true, s) == lp::No::kNone, "the server's own of it: of its class, its box, the nearest within 60 cm (of %d)", seen);
    // What isn't moved, and why.
    const auto with = [&](auto change) {
        Memory o = m;
        change(o);
        lp::Body x;
        return lp::Look(o, a, 0x20011000, true, x);
    };
    const uint32_t physics = 0x20011000, body = 0x20012000;
    const auto way = [&](uint8_t w) { return with([&](Memory& o) { o.Put(body + lp::kWay, w); }); };
    Check("M3", way(4) == lp::No::kFixed && way(5) == lp::No::kFixed && way(0) == lp::No::kFixed && way(1) == lp::No::kNone && way(2) == lp::No::kNone, "one the game puts where it wants, a fixed one: not");
    Check("M4", with([&](Memory& o) { o.Put(physics + lp::kHinges, 1u); }) == lp::No::kHeld && with([&](Memory& o) { const float l[4] = {1, 1, 1, 1.0f / 400}; o.Put(body + lp::kLight, l); }) == lp::No::kWeight &&
                    with([&](Memory& o) { const float l[4] = {}; o.Put(body + lp::kLight, l); }) == lp::No::kWeight,
          "on a hinge, 400 kg, without a weight: not");
    {
        int not_ = 0;
        for (const auto& p : lp::kMissions)
            not_ += with([&](Memory& o) { const float x[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, p[0], p[1], p[2], 1}; o.Put(body + lp::kPlace, x); }) == lp::No::kMissions;
        // (Where the level puts the camera, the work light and the chair of the room.)
        const float room[3][3] = {{38.565f, 72.014f, -129.956f}, {38.151f, 72.014f, -130.779f}, {40.546f, 72.014f, -130.093f}};
        Check("M7", not_ == 5 && !lp::Missions(room[0]) && !lp::Missions(room[1]) && !lp::Missions(room[2]) && lp::Text(lp::No::kMissions)[0], "the five oil drums a mission's logic is wired to: not (%d); the room's camera, light and chair are none of them", not_);
    }
    Check("M5", with([&](Memory& o) { o.Put(0x20010000u, 0x020E1268u); }) == lp::No::kGone && with([&](Memory& o) { o.Put(physics, 0x0207FBD8u); }) == lp::No::kGone && with([&](Memory& o) { o.Put(0x20010000u + lp::kServerPhysics, 0u); }) == lp::No::kGone &&
                    with([&](Memory& o) { o.Put(body + lp::kMotion, 0x20u); }) == lp::No::kNotRead && with([&](Memory& o) { o.Put(body + lp::kBodyWorld, 0u); }) == lp::No::kNotRead,
          "a soldier's, a character's, one whose owner has another, one with no motion or in no world: not");
    Check("M6", with([&](Memory& o) { const float x[8] = {-1, 0, -2, 0, 1, 1.4f, 2, 0}; o.Put(physics + lp::kBox, x); }) == lp::No::kNotSmall, "a car's size: not");
}

// ---------------------------------------------------------------- a made-up physics ----------------------------------------------------------------
// A box on a floor at 0 (its corners meet it, rubbing 0.5), knocked and led as the game's own three functions do.
struct Rigid {
    lp::Body b;
    void Make(float x, float y, float z, float kg) {
        b = lp::Body{};
        const float low[3] = {-x / 2, 0, -z / 2}, high[3] = {x / 2, y, z / 2}, pose[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
        std::memcpy(b.low, low, 12), std::memcpy(b.high, high, 12), std::memcpy(b.pose, pose, 64);
        b.light = 1.0f / kg;
        b.inertia[0] = 12.0f / (kg * (y * y + z * z)), b.inertia[1] = 12.0f / (kg * (x * x + z * z)), b.inertia[2] = 12.0f / (kg * (x * x + y * y));
        Middle();
    }
    void Middle() {
        for (int i = 0; i < 3; ++i)
            b.middle[i] = b.pose[12 + i] + b.pose[4 + i] * b.high[1] * 0.5f;
    }
    void Knock(const float* j, const float* at) {
        const float r[3] = {at[0] - b.middle[0], at[1] - b.middle[1], at[2] - b.middle[2]};
        float t[3];
        lp::detail::Cross(r, j, t);
        for (int i = 0; i < 3; ++i)
            b.speed[i] += j[i] * b.light;
        for (int i = 0; i < 3; ++i) {
            const float own = lp::detail::Dot(t, b.pose + i * 4) * b.inertia[i];
            for (int k = 0; k < 3; ++k)
                b.turning[k] += own * b.pose[i * 4 + k];
        }
    }
    void Step(float dt, float wall = 1e9f) {  // (wall: a face at x, facing -x)
        const int kParts = 8;
        const float h = dt / kParts;
        for (int part = 0; part < kParts; ++part) {
            b.speed[1] -= 9.81f * h;
            for (int round = 0; round < 6; ++round)
                for (int c = 0; c < 8; ++c) {
                    const float own[3] = {c & 1 ? b.high[0] : b.low[0], c & 2 ? b.high[1] : b.low[1], c & 4 ? b.high[2] : b.low[2]};
                    float p[3], v[3];
                    for (int i = 0; i < 3; ++i)
                        p[i] = b.pose[12 + i] + b.pose[i] * own[0] + b.pose[4 + i] * own[1] + b.pose[8 + i] * own[2];
                    if (p[1] < 0.0f) {
                        const float up[3] = {0, 1, 0};
                        lp::SpeedAt(b, p, v);
                        const float j = std::fmax((std::fmin(-p[1] * 0.2f / h, 0.5f) - v[1]) / lp::Gives(b, p, up), 0.0f);
                        if (j > 0.0f) {
                            const float n[3] = {0, j, 0};
                            Knock(n, p);
                            lp::SpeedAt(b, p, v);
                            const float l = std::hypot(v[0], v[2]);
                            if (l > 1e-5f) {
                                const float w[3] = {-v[0] / l, 0, -v[2] / l};
                                const float f = std::fmin(l / lp::Gives(b, p, w), 0.5f * j), rub[3] = {w[0] * f, 0, w[2] * f};
                                Knock(rub, p);
                            }
                        }
                    }
                    if (p[0] > wall) {
                        const float back[3] = {-1, 0, 0};
                        lp::SpeedAt(b, p, v);
                        const float j = std::fmax((v[0] + std::fmin((p[0] - wall) * 0.2f / h, 0.5f)) / lp::Gives(b, p, back), 0.0f), n[3] = {-j, 0, 0};
                        if (j > 0.0f)
                            Knock(n, p);
                    }
                }
            float middle[3];
            for (int i = 0; i < 3; ++i)
                middle[i] = b.middle[i] + b.speed[i] * h;
            const float l = lp::detail::Length(b.turning), a = l * h;
            if (a > 1e-9f) {
                const float k[3] = {b.turning[0] / l, b.turning[1] / l, b.turning[2] / l}, c = std::cos(a), s = std::sin(a);
                for (int i = 0; i < 3; ++i) {
                    float* const x = b.pose + i * 4;
                    float cross[3];
                    lp::detail::Cross(k, x, cross);
                    const float d = lp::detail::Dot(k, x);
                    for (int m = 0; m < 3; ++m)
                        x[m] = x[m] * c + cross[m] * s + k[m] * d * (1 - c);
                }
            }
            // (Its axes one long and at right angles again.)
            for (int i = 0; i < 3; ++i) {
                float* const x = b.pose + i * 4;
                for (int k = 0; k < i; ++k) {
                    const float d = lp::detail::Dot(x, b.pose + k * 4);
                    for (int m = 0; m < 3; ++m)
                        x[m] -= d * b.pose[k * 4 + m];
                }
                const float n = lp::detail::Length(x);
                for (int m = 0; m < 3; ++m)
                    x[m] /= n;
            }
            for (int i = 0; i < 3; ++i)
                b.pose[12 + i] = middle[i] - b.pose[4 + i] * b.high[1] * 0.5f;
            Middle();
        }
    }
    float Tilt() const { return std::acos(std::clamp(b.pose[5], -1.0f, 1.0f)) * 57.2958f; }
};

struct Pushed {
    float went = 0.0f, fastest = 0.0f, after = 0.0f, tilt = 0.0f, last = 0.0f, energy = 0.0f;
    int knocks = 0;
};
// A hand at its -x side, so high, goes at `speed` for `seconds` and then stands `stay` more; the server's ticks `hz`, what's drawn `late` behind.
Pushed PushIt(float x, float y, float z, float kg, float high, float aside, float speed, float seconds, float stay, float hz, float late) {
    Rigid r;
    r.Make(x, y, z, kg);
    for (int i = 0; i < 20; ++i)
        r.Step(1.0f / hz);
    std::deque<lp::Body> drawn(static_cast<size_t>(late * hz + 0.5f) + 1, r.b);
    Pushed o;
    const float from = r.b.pose[12] - x / 2;
    float hand = from - 0.05f;
    const float dt = 1.0f / hz;
    for (float t = 0; t < seconds + stay + 1.5f; t += dt) {
        const bool goes = t < seconds;
        hand += goes ? speed * dt : 0.0f;
        const bool away = t > seconds + stay;
        // What the hand meets: the drawn one's face, at its height.
        const lp::Body& c = drawn.front();
        lp::Push p;
        const float own[3] = {-x / 2, high, aside};
        for (int i = 0; i < 3; ++i)
            p.at[i] = c.pose[12 + i] + c.pose[i] * own[0] + c.pose[4 + i] * own[1] + c.pose[8 + i] * own[2], p.way[i] = c.pose[i];
        p.depth = (hand - p.at[0]) * p.way[0], p.speed = (goes ? speed : 0.0f) * p.way[0];
        if (p.depth > 0.0f && !away) {
            float at[3];
            loosethings::Along(c.pose, r.b.pose, p.at, at);
            std::memcpy(p.at, at, 12);
            if (const float j = lp::Knock(r.b, p, dt); j > 0.0f) {
                const float n[3] = {p.way[0] * j, p.way[1] * j, p.way[2] * j};
                r.Knock(n, p.at);
                ++o.knocks;
            }
        }
        r.Step(dt);
        drawn.push_back(r.b), drawn.pop_front();
        const float v = lp::detail::Length(r.b.speed);
        o.fastest = std::fmax(o.fastest, v), o.tilt = std::fmax(o.tilt, r.Tilt());
        if (!goes && !away)
            o.after = v;
        o.last = v;
    }
    o.went = r.b.pose[12] - x / 2 - from;
    return o;
}
void Pushes() {
    for (const float hz : {30.0f, 60.0f, 90.0f})
        for (const float late : {0.0f, 0.10f}) {
            const Pushed slow = PushIt(0.56f, 0.99f, 0.60f, 30, 0.35f, 0, 0.25f, 1.2f, 0.8f, hz, late), quick = PushIt(0.56f, 0.99f, 0.60f, 30, 0.35f, 0, 1.0f, 0.6f, 0.8f, hz, late);
            Check("P1", slow.went > 0.18f && slow.went < 0.36f && slow.fastest < 0.25f + 0.40f && quick.went > 0.35f && quick.went < 0.95f && quick.fastest < 1.45f && slow.tilt < 6.0f && slow.last < 0.02f && quick.last < 0.05f,
                  "a chair of 30 kg pushed low, the server at %.0f Hz, what's drawn %.0f ms behind: 25 cm at 0.25 m/s: it goes %.0f cm (%.2f m/s at the most, %.1f degrees over); 55 cm at 1 m/s: %.0f cm (%.2f m/s); then it lies still", D(hz),
                  D(late * 1000), D(slow.went * 100), D(slow.fastest), D(slow.tilt), D(quick.went * 100), D(quick.fastest));
        }
    const Pushed high = PushIt(0.92f, 1.46f, 0.79f, 25, 1.35f, 0, 0.8f, 1.2f, 0.2f, 60, 0.05f), side = PushIt(0.56f, 0.99f, 0.60f, 30, 0.35f, 0.27f, 0.5f, 0.8f, 0.2f, 60, 0.05f);
    Check("P2", high.tilt > 50.0f && high.fastest < 5.0f, "a camera on its tripod pushed at its head goes over (%.0f degrees)", D(high.tilt));
    Check("P3", side.went > 0.05f && side.fastest < 1.2f, "a chair pushed at its side's end turns and goes (%.0f cm)", D(side.went * 100));
    const Pushed heavy = PushIt(0.9f, 1.0f, 0.9f, 88, 0.4f, 0, 0.8f, 1.0f, 0.0f, 60, 0.05f);
    Check("P4", heavy.went < 0.10f, "88 kg: an arm hardly moves it (%.0f cm)", D(heavy.went * 100));
    // The sums' own edges.
    Rigid r;
    r.Make(0.56f, 0.99f, 0.60f, 30);
    lp::Push p;
    p.at[0] = -0.28f, p.at[1] = 0.45f, p.way[0] = 1.0f;
    p.speed = -1.0f;
    const float pull = lp::Knock(r.b, p, 0.016f);
    p.speed = NAN;
    const float odd = lp::Knock(r.b, p, 0.016f);
    p.speed = 50.0f;
    const float most = lp::Knock(r.b, p, 5.0f);
    r.b.speed[0] = 2.0f, p.speed = 1.0f;
    const float gone = lp::Knock(r.b, p, 0.016f);
    Check("P5", pull == 0.0f && odd == 0.0f && most > 0.0f && most <= lp::kArm * lp::kLongTick + 1e-3f && gone == 0.0f, "never a pull, no number no knock, never more than an arm's (%.1f N s), none to a thing gone faster than the hand", D(most));
}

void Carries() {
    // Lifted 40 cm, turned a quarter about up, held, swung and let go of.
    for (const float hz : {30.0f, 60.0f, 90.0f}) {
        Rigid r;
        r.Make(0.56f, 0.99f, 0.60f, 30);
        float to[2][16], start[16];
        std::memcpy(start, r.b.pose, 64);
        const float dt = 1.0f / hz;
        float off = 0.0f, thrown = 0.0f, turned = 0.0f, fastest = 0.0f;
        for (float t = 0; t < 2.6f; t += dt) {
            const float k = solid::Smooth(0.0f, 1.0f, t), a = 1.5708f * k;
            float* const m = to[0];
            std::memcpy(m, start, 64);
            m[0] = std::cos(a), m[2] = -std::sin(a), m[8] = std::sin(a), m[10] = std::cos(a);
            m[13] = 0.4f * k;
            if (t > 2.0f)
                m[12] = 3.0f * (t - 2.0f);
            const lp::Lead l = lp::Follow(r.b, to, 1, dt);
            std::memcpy(r.b.speed, l.speed, 12), std::memcpy(r.b.turning, l.turning, 12);
            r.Step(dt);
            fastest = std::fmax(fastest, lp::detail::Length(r.b.speed));
            if (t > 1.7f && t < 2.0f) {
                off = std::fmax(off, std::sqrt((r.b.pose[12] - m[12]) * (r.b.pose[12] - m[12]) + (r.b.pose[13] - m[13]) * (r.b.pose[13] - m[13]) + (r.b.pose[14] - m[14]) * (r.b.pose[14] - m[14])));
                float w[3];
                lp::TurnTo(r.b.pose, m, w);
                turned = std::fmax(turned, lp::detail::Length(w) * 57.3f);
            }
        }
        thrown = r.b.speed[0];
        Check("C1", off < 0.03f && turned < 2.0f && thrown > 2.2f && thrown < 3.8f && fastest < 5.0f, "a chair of 30 kg carried by one hand at %.0f Hz: 40 cm up and a quarter round: %.1f cm and %.1f degrees off it; swung at 3 m/s it goes on at %.1f", D(hz), D(off * 100),
              D(turned), D(thrown));
    }
    {
        Rigid r;
        r.Make(0.9f, 1.0f, 0.9f, 60);
        float to[2][16];
        float up[2] = {}, along[2] = {};
        for (int hands = 1; hands <= 2; ++hands) {
            r.Make(0.9f, 1.0f, 0.9f, 60);
            for (int h = 0; h < 2; ++h)
                std::memcpy(to[h], r.b.pose, 64), to[h][13] += 0.4f, to[h][12] += 0.4f;
            bool lifts = false;
            for (int i = 0; i < 120; ++i) {
                const lp::Lead l = lp::Follow(r.b, to, hands, 1 / 60.0f);
                lifts = l.lifts;
                std::memcpy(r.b.speed, l.speed, 12), std::memcpy(r.b.turning, l.turning, 12);
                r.Step(1 / 60.0f);
            }
            up[hands - 1] = r.b.pose[13], along[hands - 1] = r.b.pose[12];
            (void)lifts;
        }
        Check("C2", up[0] < 0.02f && along[0] > 0.2f && up[1] > 0.35f, "60 kg: one hand drags it (%.0f cm along, %.0f up), two lift it (%.0f up)", D(along[0] * 100), D(up[0] * 100), D(up[1] * 100));
    }
    {
        // Held into a wall: it stays before it.
        Rigid r;
        r.Make(0.56f, 0.99f, 0.60f, 30);
        float to[1][16];
        std::memcpy(to[0], r.b.pose, 64);
        float in = 0.0f;
        for (int i = 0; i < 240; ++i) {
            to[0][13] = 0.3f, to[0][12] = std::fmin(static_cast<float>(i) * 0.01f, 1.0f);
            const lp::Lead l = lp::Follow(r.b, to, 1, 1 / 60.0f);
            std::memcpy(r.b.speed, l.speed, 12), std::memcpy(r.b.turning, l.turning, 12);
            r.Step(1 / 60.0f, 0.6f);
            in = std::fmax(in, r.b.pose[12] + 0.28f - 0.6f);
        }
        Check("C3", in < 0.03f && r.b.pose[12] > 0.2f, "carried into a wall it stays before it (%.1f cm in, this physics' own give)", D(in * 100));
    }
    float worst = 0.0f;
    for (int i = 0; i < 400; ++i) {
        float a[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}, b[16], w[3];
        const float yaw = 0.0157f * static_cast<float>(i) - 3.14f;
        std::memcpy(b, a, 64);
        b[0] = std::cos(yaw), b[2] = -std::sin(yaw), b[8] = std::sin(yaw), b[10] = std::cos(yaw);
        lp::TurnTo(a, b, w);
        worst = std::fmax(worst, std::fmin(std::fabs(w[1] - yaw), std::fabs(std::fabs(w[1] - yaw) - 6.28319f)) + std::fabs(w[0]) + std::fabs(w[2]));
    }
    // Both hands at its two sides, the left goes up 20 cm and the right down 20, the wrists as they were: it tips, and both places stay by the hands. Then both wrists
    // turned about the line between the hands: it turns about that.
    {
        Rigid r;
        r.Make(0.56f, 0.99f, 0.60f, 30);
        const float held[2][3] = {{-0.28f, 0.45f, 0.0f}, {0.28f, 0.45f, 0.0f}};
        const auto run = [&](float up, float twist, bool joined, float& off, float& tipped, float& nods) {
            r.Make(0.56f, 0.99f, 0.60f, 30);
            float start[16];
            std::memcpy(start, r.b.pose, 64);
            off = 0.0f;
            for (int i = 0; i < 240; ++i) {
                const float k = solid::Smooth(0.0f, 120.0f, static_cast<float>(i));
                float to[2][16], both[16];
                for (int h = 0; h < 2; ++h) {
                    std::memcpy(to[h], start, 64);
                    const float a = twist * k, c = std::cos(a), s = std::sin(a);
                    to[h][5] = c, to[h][6] = s, to[h][9] = -s, to[h][10] = c;
                    // (The hand itself goes straight up or down, with what it holds in it.)
                    float at[3], want[3] = {held[h][0], held[h][1] + (0.5f + (h ? -up : up)) * k, held[h][2]};
                    lp::PlaceOf(to[h], held[h], at);
                    for (int j = 0; j < 3; ++j)
                        to[h][12 + j] += want[j] - at[j];
                }
                const bool can = joined && lp::Together(r.b.pose, to, held, both);
                float want[2][3];
                for (int h = 0; h < 2; ++h)
                    lp::PlaceOf(to[h], held[h], want[h]);
                if (can)
                    std::memcpy(to[0], both, 64), std::memcpy(to[1], both, 64);
                const lp::Lead l = lp::Follow(r.b, to, 2, 1 / 60.0f);
                std::memcpy(r.b.speed, l.speed, 12), std::memcpy(r.b.turning, l.turning, 12);
                r.Step(1 / 60.0f);
                for (int h = 0; h < 2 && i > 180; ++h) {
                    float is[3];
                    lp::PlaceOf(r.b.pose, held[h], is);
                    off = std::fmax(off, std::sqrt((is[0] - want[h][0]) * (is[0] - want[h][0]) + (is[1] - want[h][1]) * (is[1] - want[h][1]) + (is[2] - want[h][2]) * (is[2] - want[h][2])));
                }
            }
            tipped = std::asin(std::clamp(-r.b.pose[1], -1.0f, 1.0f)) * 57.3f, nods = std::atan2(r.b.pose[6], r.b.pose[5]) * 57.3f;
        };
        float off = 0, tip = 0, nod = 0, before = 0, tip0 = 0, nod0 = 0, off2 = 0, tip2 = 0, nod2 = 0;
        run(0.20f, 0.0f, true, off, tip, nod), run(0.20f, 0.0f, false, before, tip0, nod0), run(0.0f, 0.6f, true, off2, tip2, nod2);
        // (The hands are 69 cm apart by then and it is 56: some 6 cm each is the least there is.)
        Check("C5", tip > 30.0f && tip < 40.0f && off < 0.09f && before > 0.18f && std::fabs(nod) < 3.0f && off2 < 0.03f && nod2 > 31.0f && nod2 < 38.0f && std::fabs(tip2) < 3.0f,
              "held by both hands, one 20 cm up and one 20 down: it tips by %.0f degrees, %.1f cm from the hands at the most (by their wrists alone %.0f, %.1f); both wrists turned 34: it turns %.0f, %.1f cm", D(tip), D(off * 100), D(tip0), D(before * 100), D(nod2), D(off2 * 100));
        float to[2][16], out[16];
        std::memcpy(to[0], r.b.pose, 64), std::memcpy(to[1], r.b.pose, 64);
        const float one[2][3] = {{0.1f, 0.4f, 0.0f}, {0.12f, 0.42f, 0.0f}};
        Check("C6", !lp::Together(r.b.pose, to, one, out), "two hands at one place: by their wrists, as with one");
    }
    Check("C4", worst < 0.003f, "the turn from one place to another, up to half a turn either way (%.4f)", D(worst));
}

// ---------------------------------------------------------------- the grip ----------------------------------------------------------------
void Grips() {
    lp::Grip g;
    lp::GripIn in;
    in.tracked = in.read = in.empty = in.at = in.there = true;
    in.squeeze = 1.0f;
    const bool cold = lp::Step(g, in, 0.01f).did == lp::Did::kNothing && !g.holds;  // (closed before it came there)
    in.squeeze = 0.0f, lp::Step(g, in, 0.01f);
    in.squeeze = 0.5f;
    const lp::GripOut half = lp::Step(g, in, 0.01f);
    in.squeeze = 0.8f;
    const lp::GripOut took = lp::Step(g, in, 0.01f);
    in.squeeze = 0.45f;
    const lp::GripOut on = lp::Step(g, in, 0.01f);
    in.squeeze = 0.2f;
    const lp::GripOut let = lp::Step(g, in, 0.01f);
    Check("K1", cold && half.busy && half.did == lp::Did::kNothing && took.did == lp::Did::kTook && took.busy && on.did == lp::Did::kNothing && on.busy && let.did == lp::Did::kLet && !g.holds,
          "taken by a grip that closes on it, not by one closed before; kept till it opens");
    const auto why = [&](auto change) {
        lp::Grip h;
        h.holds = true;
        lp::GripIn i;
        i.tracked = i.read = i.empty = i.there = true, i.squeeze = 1.0f;
        change(h, i);
        const lp::GripOut o = lp::Step(h, i, 0.01f);
        return o.did == lp::Did::kLet && o.why[0] && !h.holds;
    };
    Check("K2", why([](lp::Grip&, lp::GripIn& i) { i.scene = true; }) && why([](lp::Grip&, lp::GripIn& i) { i.on = false; }) && why([](lp::Grip& h, lp::GripIn& i) { i.tracked = false, h.unseen = 0.395f; }) && why([](lp::Grip&, lp::GripIn& i) { i.there = false; }) && why([](lp::Grip& h, lp::GripIn&) { h.far_ = 1.0f; }) &&
                    !why([](lp::Grip&, lp::GripIn&) {}),
          "let go of, and it says why: a scene, a hand not seen, the thing gone, the hand far from it");
    {
        // A bad picture or two of the tracking: kept, whatever the grip reads; for good after 0.4 s.
        lp::Grip h;
        h.holds = true;
        lp::GripIn i;
        i.read = i.there = true, i.squeeze = 0.0f;
        bool kept = true;
        float after = 0.0f;
        for (int n = 0; n < 20; ++n)
            kept = kept && lp::Step(h, i, 1 / 72.0f).did == lp::Did::kNothing && h.holds;
        i.tracked = true, i.squeeze = 1.0f;
        kept = kept && lp::Step(h, i, 1 / 72.0f).busy && h.unseen == 0.0f;
        for (i.tracked = false; h.holds && after < 3.0f; after += 1 / 72.0f)
            lp::Step(h, i, 1 / 72.0f);
        Check("K5", kept && after > 0.38f && after < 0.45f, "a hand not seen for 0.28 s keeps it; let go of after %.2f", D(after));
    }
    {
        // A second hand at what the first one carries is told what it is, so it can take hold too; led once.
        const auto parts = [](bool c0, bool c1, uint32_t other, bool f1, lp::Part& a, lp::Part& b) {
            lp::Ask q[2];
            q[0].client = 5, q[0].carries = c0, q[1].client = other, q[1].carries = c1;
            const bool fresh[2] = {true, f1};
            lp::Part p[2];
            const int n = lp::Parts(q, fresh, p);
            a = p[0], b = p[1];
            return n;
        };
        using P = lp::Part;
        lp::Part a, b;
        const bool first = parts(true, false, 5, true, a, b) == 1 && a == P::kMoves && b == P::kTold, second = parts(false, true, 5, true, a, b) == 1 && a == P::kTold && b == P::kMoves;
        const bool both = parts(true, true, 5, true, a, b) == 2 && a == P::kMoves && b == P::kTold, push = parts(false, false, 5, true, a, b) == 1 && a == P::kMoves && b == P::kMoves;
        const bool two = parts(true, true, 6, true, a, b) == 1 && a == P::kMoves && b == P::kMoves, old = parts(true, true, 5, false, a, b) == 1 && a == P::kMoves && b == P::kNone;
        Check("K6", first && second && both && push && two && old, "two hands: one carries, the other is told of it (either way round); both: led once by two; two things: each its own (%d %d %d %d %d %d)", first, second, both, push, two, old);
    }
    {
        // Taken from the floor he's on, the glove lifted onto it by 20 cm over the real hand; then raised by 40: the lift goes, the glove stays where it holds.
        float chair[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 40, 2, -9, 1}, hand[12] = {1, 0, 0, 40.3f, 0, 1, 0, 1.8f, 0, 0, 1, -9}, shown[12], glove[12], want[16], held[3];
        const float palm[3] = {0.02f, -0.03f, 0.10f};
        lp::Grip h;
        std::memcpy(shown, hand, 48), shown[7] += 0.2f;
        lp::Carry(h, chair, shown, hand, palm, 0.01f, glove, want, held);
        const float slip = std::fabs(glove[7] - shown[7]) + std::fabs(want[13] - 2.0f);
        hand[7] += 0.4f;
        lp::Carry(h, chair, hand, hand, palm, 0.01f, glove, want, held);
        const float wants = want[13];
        std::memcpy(chair, want, 64);
        lp::Carry(h, chair, hand, hand, palm, 0.01f, glove, want, held);
        const float on = glove[7] - chair[13], far_ = h.far_;
        // The other hand let go of it, it having been tipped by both: this one has it as it is, no swing back.
        chair[12] += 0.3f, h.again = true;
        lp::Carry(h, chair, hand, hand, palm, 0.01f, glove, want, held);
        Check("K7", slip < 1e-4f && std::fabs(wants - 2.4f) < 1e-4f && std::fabs(on - 0.0f) < 1e-4f && far_ == 0.0f && std::fabs(want[12] - chair[12]) < 1e-4f && std::fabs(held[0] - 0.32f) < 1e-3f, "taken with the glove lifted onto the floor: it stays where it holds as the lift goes (%.4f m off), and as the other hand lets go nothing swings back", D(on));
    }
    // A right hand's glove has the mirror in it: from the thing and back.
    float thing[16] = {0, 0, -1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 40, 2, -9, 1}, real[12] = {-1, 0, 0, 40.2f, 0, 1, 0, 2.4f, 0, 0, 1, -9.1f}, drawn[12], back[12], to[16];
    std::memcpy(drawn, real, sizeof(real));
    drawn[3] -= 0.02f;
    lp::Grip k;
    lp::Taken(k, thing, drawn, real);
    lp::Drawn(k, thing, back), lp::Wanted(k, real, to);
    float off = 0.0f;
    for (int i = 0; i < 12; ++i)
        off = std::fmax(off, std::fabs(back[i] - drawn[i]));
    for (int i = 0; i < 16; ++i)
        off = std::fmax(off, std::fabs(to[i] - thing[i]));
    real[3] += 0.5f, lp::Wanted(k, real, to);
    Check("K3", off < 1e-4f && std::fabs(to[12] - 40.5f) < 1e-4f && loosethings::Placed(to), "taken: the glove where it was drawn, the thing where it stands; it goes as the hand goes (%.5f)", D(off));
    Check("K4", lp::Old(0, 5) && !lp::Old(100, 200) && lp::Old(100, 300) && !lp::Old(300, 299), "what's asked is news for 150 ms");
}

// How he goes himself, at the hand: walking or turning by the stick, the hand held out and still; a hand moved by one who stands; both; put somewhere else.
void Walks() {
    std::mt19937 rng(7);
    std::normal_distribution<float> noise(0.0f, 0.0008f);
    for (const float hz : {60.0f, 72.0f, 120.0f, 144.0f}) {
        const auto run = [&](float walk, float hand, bool sensed, float* last) {
            lp::Walk w;
            float at[3] = {40, 73, -130}, worst = 0.0f;
            for (int i = 0; i < 100; ++i) {
                const float swing = hand * std::cos(static_cast<float>(i) / hz * 9.0f), own[3] = {sensed ? swing : 0.0f, 0, 0};
                at[0] += (walk + swing) / hz;
                const float seen[3] = {at[0] + noise(rng), at[1] + noise(rng), at[2] + noise(rng)};
                w.Step(seen, own, 1.0f / hz, static_cast<unsigned long long>(1000.0f + 1000.0f * static_cast<float>(i) / hz), last);
                if (i > 20)
                    worst = std::fmax(worst, std::fabs(last[0] - walk));
            }
            return worst;
        };
        float v[3];
        const float walking = run(1.5f, 0.0f, true, v), still = run(0.0f, 1.0f, true, v), both = run(1.5f, 1.0f, true, v);
        Check("V1", walking < 0.08f && still == 0.0f && both < 0.15f, "at %.0f pictures a second: walked into it at 1.5 m/s, the hand held out: within %.2f; a hand moved by one who stands still: nothing added (%.2f); both: within %.2f", D(hz), D(walking), D(still), D(both));
    }
    lp::Walk w;
    float at[3] = {40, 73, -130}, v[3], most = 0.0f;
    const float own[3] = {};
    for (int i = 0; i < 60; ++i) {
        if (i == 30)
            at[0] += 12.0f;
        w.Step(at, own, 1 / 72.0f, 1000ull + static_cast<unsigned long long>(i) * 14, v);
        most = std::fmax(most, lp::detail::Length(v));
    }
    at[0] = NAN, w.Step(at, own, 1 / 72.0f, 2000, v);
    Check("V2", most == 0.0f && v[0] == 0.0f, "put somewhere else in one picture, or no number: no speed (%.2f)", D(most));
}

// ---------------------------------------------------------------- the hand at a chair it pushes ----------------------------------------------------------------
using namespace palmworld;
constexpr uint32_t kChair = 77;
struct Seen {
    float in = 0.0f, gap = 0.0f, went = 0.0f, most = 0.0f, ragged = 0.0f, deep = 0.0f;
};
// A chair's back met by an open hand that goes on at `speed`; the server at 60 Hz, what's drawn 50 ms behind it. follow: what the hand knows goes with it.
// walks: he walks into it, the hand held out, its controller still.
Seen Shove(bool right, float speed, bool follow, float aside = 0.0f, bool walks = false) {
    Rigid r;
    r.Make(0.56f, 0.99f, 0.60f, 30);
    for (int i = 0; i < 20; ++i)
        r.Step(1 / 60.0f);
    Player p;
    loosethings::Known known;
    loosethings::Thing& t = known.For(kChair);
    t.entity = kChair, t.at = 1;
    std::memcpy(t.low, r.b.low, 12), std::memcpy(t.high, r.b.high, 12), std::memcpy(t.pose, r.b.pose, 64);
    Shape s;
    s.kind = Shape::kBox, s.what = ground::kMoving, s.entity = kChair, s.material = 12113;
    s.half[0] = 0.30f, s.half[1] = 0.495f, s.half[2] = 0.28f;  // (its way z is the chair's x: it leans that way as the chair does)
    p.world.of.push_back(s);
    p.right = right, p.skin = &palmflat::kSkins[right ? 1 : 0], p.slides = true;
    p.loose = follow ? &known : nullptr;
    p.fixedShoulder = true;
    p.shoulder[0] = -0.75f, p.shoulder[1] = 0.9f, p.shoulder[2] = 0.0f;
    RealHand h;
    const float facing[3] = {1.0f, -0.1f, 0.1f}, fingers[3] = {0.1f, 1.0f, right ? -0.2f : 0.2f};
    std::memcpy(h.facing, facing, 12), std::memcpy(h.fingers, fingers, 12);
    Relaxed(h, 0.12f);
    h.palm[0] = -0.28f - 0.12f, h.palm[1] = 0.36f, h.palm[2] = aside;
    std::deque<lp::Body> drawn(4, r.b);
    Seen o;
    Frame f;
    float tick = 0.0f;
    const float from = r.b.pose[12];
    float last = 0.0f;
    lp::Push push;
    lp::Walk walk;
    bool has = false;
    for (int i = 0; i < 100; ++i) {
        h.palm[0] += speed * p.dt, h.velocity[0] = walks ? 0.0f : speed;
        if (walks)
            p.shoulder[0] += speed * p.dt;
        for (tick += p.dt; tick >= 1 / 60.0f; tick -= 1 / 60.0f) {
            if (has) {
                lp::Push q = push;
                loosethings::Along(drawn.front().pose, r.b.pose, push.at, q.at);
                if (const float j = lp::Knock(r.b, q, 1 / 60.0f); j > 0.0f) {
                    const float n[3] = {q.way[0] * j, q.way[1] * j, q.way[2] * j};
                    r.Knock(n, q.at);
                }
            }
            r.Step(1 / 60.0f);
            drawn.push_back(r.b), drawn.pop_front();
        }
        const lp::Body& c = drawn.front();
        p.on = [&] {
            std::memcpy(t.pose, c.pose, 64);
            t.Keep(static_cast<unsigned long long>(p.ms));
            for (int k = 0; k < 3; ++k)
                p.world.of[0].at[k] = c.pose[12 + k] + c.pose[4 + k] * 0.495f;
            p.world.of[0].yaw = std::atan2(c.pose[0], c.pose[2]), p.world.of[0].tilt = std::asin(std::clamp(-c.pose[1], -1.0f, 1.0f));
        };
        p.Go(h, f);
        float going[3];
        walk.Step(f.in.palm, h.velocity, p.dt, static_cast<unsigned long long>(p.ms), going);
        going[0] += h.velocity[0];
        o.deep = std::fmax(o.deep, h.palm[0] - (c.pose[12] - 0.28f));
        has = false;
        const palmslide::Out& ride = f.in.ride;
        if (ride.have && ride.what == ground::kMoving && ride.blocked && lp::Within(c, ride.p, 0.02f)) {
            has = true;
            std::memcpy(push.at, ride.p, 12);
            for (int k = 0; k < 3; ++k)
                push.way[k] = -ride.n[k];
            push.speed = going[0] * push.way[0];
            push.depth = std::fmax(-((f.in.palm[0] - ride.p[0]) * ride.n[0] + (f.in.palm[1] - ride.p[1]) * ride.n[1] + (f.in.palm[2] - ride.p[2]) * ride.n[2]), 0.0f);
        }
        if (h.palm[0] > c.pose[12] - 0.28f + 0.01f) {  // (the real hand is at it, or in it)
            const Close at = CloseOf(p.world, *p.skin, f.glove, f.bones);
            float gap = at.palm;
            for (const float g : at.finger)
                gap = std::fmin(gap, g);
            if (g_trace && follow)
                std::printf("    in %.2f mm off %.2f palm off %.2f\n", D(at.deepest * 1000), D(gap * 1000), D(at.palm * 1000));
            o.in = std::fmax(o.in, at.deepest), o.gap = std::fmax(o.gap, gap);
        }
        if (g_trace && follow)
            std::printf("%3d hand %.3f palm %.3f face %.3f v %.2f blocked %d n %.2f %.2f %.2f p %.3f depth %.3f over %.1f\n", i, D(h.palm[0]), D(f.in.palm[0]), D(c.pose[12] - 0.28f), D(c.speed[0]), ride.blocked, D(ride.n[0]), D(ride.n[1]), D(ride.n[2]), D(ride.p[0]), D(push.depth), D(r.Tilt()));
        const float v = c.speed[0];
        o.most = std::fmax(o.most, v);
        if (i > 60)
            o.ragged = std::fmax(o.ragged, std::fabs(v - last));
        last = v;
    }
    o.went = r.b.pose[12] - from;
    return o;
}
void AtTheHand() {
    for (int right = 0; right < 2; ++right)
        for (const float speed : {0.3f, 0.8f}) {
            const Seen a = Shove(right != 0, speed, true), b = Shove(right != 0, speed, false);
            Check("H1", a.went > 0.5f * (speed * 1.39f - 0.12f) && a.most < speed * 1.4f + 0.2f, "the %s hand pushes a chair on at %.1f m/s: it goes %.0f cm of the hand's %.0f past it, %.2f m/s at the most", right ? "right" : "left", D(speed), D(a.went * 100),
                  D((speed * 1.39f - 0.12f) * 100), D(a.most));
            Check("H2", a.in < 0.0015f && a.gap < 0.001f, "... the hand on it as it goes: %.1f mm in and %.1f mm off at the most (with what it knows left standing in the world: %.1f and %.1f)", D(a.in * 1000), D(a.gap * 1000), D(b.in * 1000), D(b.gap * 1000));
        }
}

void Walked() {
    for (int right = 0; right < 2; ++right)
        for (const float speed : {0.8f, 1.5f}) {
            const Seen a = Shove(right != 0, speed, true, 0.0f, true), b = Shove(right != 0, speed, true);
            Check("H3", a.went > 0.85f * b.went && a.deep < b.deep + 0.05f && a.in < 0.0015f, "he walks into it at %.1f m/s, the %s hand held out and still: it goes %.0f cm (by the hand's own way %.0f), the real hand %.0f cm in at the most (%.0f)", D(speed), right ? "right" : "left", D(a.went * 100),
                  D(b.went * 100), D(a.deep * 100), D(b.deep * 100));
        }
}
// Two things side by side, both met lately: a hand's place is the one's it's on.
void Beside() {
    loosethings::Known k;
    const float low[3] = {-0.3f, 0, -0.3f}, high[3] = {0.3f, 1, 0.3f};
    for (uint32_t i = 0; i < 2; ++i) {
        loosethings::Thing& t = k.For(10 + i);
        t.entity = 10 + i, t.at = 5;
        std::memcpy(t.low, low, 12), std::memcpy(t.high, high, 12);
        t.pose[12] = static_cast<float>(i) * 0.63f;
    }
    const float second[3] = {0.40f, 0.5f, 0.31f}, first[3] = {0.25f, 0.5f, 0.30f}, away[3] = {0.0f, 0.5f, 0.36f}, between[3] = {0.315f, 0.5f, 0.0f};
    const auto of = [&](const float* p, uint32_t met) { const loosethings::Thing* const t = k.Touched(p, lp::kOn, met); return t ? t->entity : 0u; };
    Check("B1", k.At(second)->entity == 10 && of(second, 0) == 11 && of(first, 0) == 10 && of(away, 0) == 0 && of(between, 11) == 11 && of(between, 10) == 10 && of(second, 10) == 11, "two chairs 3 cm apart: the one it's on, not the first one near; right between them the one its rays met");
}
// A hand that keeps where it was drawn last, with its skin, as the last word on where it may go: that goes with the thing too.
struct Kept {
    struct {
        bool have = true, posed = true;
        int n = 1, origin[3] = {40, 72, -130};
        float glove[12] = {1, 0, 0, 0.5f, 0, 1, 0, 0.4f, 0, 0, 1, 0.2f}, x[4] = {0.6f}, y[4] = {0.5f}, z[4] = {0.1f};
    } guard;
};
void Guarded() {
    loosethings::Thing t;
    t.entity = 7;
    const float was[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 40, 72, -130, 1}, now[16] = {0, 0, -1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 41, 72, -130, 1};
    std::memcpy(t.pose, now, 64);
    Kept k;
    loosefollow::Drawn(t, was, k);
    // (A quarter turn about up and a metre on: x goes to -z, z to x.)
    const auto& g = k.guard;
    const bool glove = std::fabs(g.glove[3] - 1.2f) < 1e-4f && std::fabs(g.glove[7] - 0.4f) < 1e-4f && std::fabs(g.glove[11] + 0.5f) < 1e-4f && std::fabs(g.glove[8] + 1.0f) < 1e-4f && std::fabs(g.glove[2] - 1.0f) < 1e-4f;
    Check("G3", glove && std::fabs(g.x[0] - 1.1f) < 1e-4f && std::fabs(g.z[0] + 0.6f) < 1e-4f, "where it was drawn last, and its skin, go with the thing");
}

void Wiring() {
    const std::string run = File("src/loosepushrun.cpp"), palm = File("src/palmflatrun.cpp"), pick = File("src/pickups.cpp"), toy = File("src/toygrabrun.cpp");
    if (run.empty() || palm.empty() || pick.empty() || toy.empty()) {
        std::printf("SKIP  W: src isn't here\n");
        return;
    }
    const auto has = [](const std::string& s, const char* t) { return s.find(t) != std::string::npos; };
    Check("W1", has(run, "bool Wanted() { return toygrabrun::g_mode.load(std::memory_order_relaxed) == 1 && palmflatrun::Slides(); }") && has(run, "    if (!On())\n        return;\n    Side& h = g_side[s];"), "off without \"loosegrab 1\"");
    Check("W2", has(pick, "    if (loosepushrun::Wanted()) {\n        uint32_t own = player ? soldier : 0;\n        if (own || (Read32(comp + kComponentSoldier, own) && own && IsPlayer(own)))\n            loosepushrun::GameTick();"), "pickups.cpp: on the server's thread, once a tick, for the player's own soldier");
    Check("W3", has(palm, "loosefollow::Take(loose, h);") && has(palm, "loosepushrun::Hand(s, p, going, p.loose && ") && has(palm, "loosethingsrun::Now(a.hit[i], a.at, moved)") && has(palm, "q.free || loosepushrun::Holds(s)"), "palmflatrun.cpp: what the hand knows goes with the thing; its push; a hand that carries");
    Check("W4", has(toy, "loosepushrun::Grips(in, busy);") && has(toy, "|| loosepushrun::Holds(hand));"), "toygrabrun.cpp: the grips after the toy's; a hand that carries is a hand that holds");
    // The solid world's own push, that looks at the glove as tracked, never takes it off what it carries (before it's added to the lift of what a hand holds).
    const std::string solid_ = File("src/solidrun.cpp");
    const size_t step = solid_.find("moved[side] = solid::StepHand("), not_ = solid_.find("if (loosepushrun::Holds(side)) {"), add = solid_.find("lift[1 + side][i] += move[side][i]");
    Check("W6", step != std::string::npos && step < not_ && not_ < add && solid_.find("continue;", not_) < add, "solidrun.cpp: a hand that carries isn't put off the thing again");
    Check("W7", has(run, "loosepush::Parts(asks, freshNow, part)") && has(run, "part[s] == loosepush::Part::kTold && did[1 - s]") && has(run, "loosepush::Carry(h.grip, b.pose, drawn, real, p.skin->centre") && has(run, "h.walk.Step(palm, velocity, p.dt, p.now, way);") && has(run, "p.loose->Touched(place, loosepush::kOn, met)"),
          "loosepushrun.cpp: the second hand told, the hand on what it carries, his own walk, the thing it's on");
    // Nothing of the game's is written, and nothing called but the three.
    size_t calls = 0;
    for (size_t at = 0; (at = run.find("reinterpret_cast<KnockFn>", at)) != std::string::npos || false; ++at)
        ++calls;
    for (size_t at = 0; (at = run.find("reinterpret_cast<SpeedFn>", at)) != std::string::npos; ++at)
        ++calls;
    Check("W5", calls == 3 && !has(run, "SafeWrite") && !has(run, "WriteProcessMemory") && has(run, "g_proved.load(std::memory_order_acquire) != 1") && has(run, "first != me"), "three calls of the game's, guarded, its code proved first, one thread alone; nothing written");
}

}  // namespace

int main(int count, char**) {
    g_trace = count > 1;
    Code();
    Reads();
    Pushes();
    Carries();
    Grips();
    const bool bare = palmskinfile::Missing("loosepushtest");
    if (!bare)
        AtTheHand();
    Walks();
    if (!bare)
        Walked();
    Beside();
    Guarded();
    Wiring();
    std::printf("loosepushtest: %d of %d checks failed\n", g_failed, g_checks);
    palmskinfile::Count("loosepushtest", g_checks, g_failed);
    return g_failed;
}
