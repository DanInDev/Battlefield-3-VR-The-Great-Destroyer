// The open handcuff on Blackburn's right wrist (src/cuffpart.h the piece, src/cuffswing.h its movement, src/cuffdraw.h its draw), without the game. Each check
// prints PASS or FAIL, or SKIP with what it needs; the exit code is the number failed.
//   c1  the piece from the player's own files, cut here as the mod cuts it (src/cuffcut.h) and kept in build\parts: its counts, its bones, its vertices laid out as the arms'; the other
//       handcuffs' mesh of as many indices refused (build\mesh_3492_0, the game's own draw in The Great Destroyer), and any other count, stride or bone
//   c2  the file: packed and unpacked the same; cut short, a byte changed, another version: refused
//   c3  hung straight, the five pieces' matrices are one, the prop's own bind pose set in the ring's eye
//   c4  on the game's own recorded bones (build\survey: the train's guns): the chain's top in the ring's eye as the game skins it, in every picture; by the wrist's
//       bone alone it would stand off it, which is what this guards against
//   c5  the movement at 45, 72, 90 and 120 pictures a second: hung, lowered, moved and stopped, shaken at 5 a second, thrown, spun, raised, rolled, a tremor, a
//       gun there at once, and 500 made-up ways: no link off its length, nothing deeper than 2 mm, at rest within a second and a half of the hand; the arm
//       turned slowly under it asleep: it hangs on in the room, no jump as it wakes; at rest it hangs plumb
//   c6  breaks: a hitch, a jump, a load, lost and found, no time or a wrong one, numbers that are none
//   c7  the hands of the recordings (the game's own reloads): the piece against the arm's own skin
//   c8  when it shows, and the words beside "cuffclose"
//   c9  the draw on a software graphics card by the code skin.cpp draws it with: there, and everything bound as it was after
//   c10 the mod's own closed ring against the arms' mesh's
//   c11 what a picture costs
//   c12 the gun in the hand: a flat side it hangs and is swung against, and the train's guns by their own shapes (build\guns) through their recorded reloads;
//       the cuff never over their sights, however they're held; the train pistol by three boxes, against its own mesh
//   c13 the game's own arm (a scripted scene's): its bones' whole-metre hops no movement, whose arm a picture's is, never beside the game's own chain; the other
//       hand put through the hanging cuff
//   c14 the game's side as written (src/cuffrun.cpp, hands.cpp, skin.cpp): made once under a lock, no thread or memory missing ends the game, its clinks in play
// Usage: cufftest [build folder] [--game <Battlefield 3's folder>] [--pictures <folder> --skin <the bare arm's colours, 2048 square, BC1>]   (--pictures: the sheet's, cuff_*.bmp)

#include <windows.h>

#include <d3d11.h>
#include <d3dcompiler.h>
#include <intrin.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <random>
#include <string>
#include <vector>

#include "../src/cuffcut.h"
#include "../src/cuffdir.h"
#include "../src/cuffdraw.h"
#include "../src/cuffgun.h"
#include "../src/cuffpart.h"
#include "../src/cuffseen.h"
#include "../src/cuffswing.h"
#include "../src/cuffwords.h"
#include "../src/gunshape.h"
#include "cuffstage.h"
#include "streetrec.h"
#include "buildfolder.h"

namespace {

using streetrec::Check, streetrec::Skip, streetrec::Totals, streetrec::Has, streetrec::ReadFile;
using namespace cuffstage;
using cuffswing::Q;
using cuffswing::V;

std::string g_build = buildfolder::With("guns\\m416.bin");
constexpr float kDeg = 57.29578f;

// ---------------------------------------------------------------- ways a hand goes

// The forearm's own frame (x the palm's way, z to the hand) looking along z with the palm facing x.
Q Look(V z, V x) {
    z = Unit(z);
    x = Unit(x - z * Dot(x, z));
    return cuffswing::FromAxes(x, Cross(z, x), z);
}
struct Pose {
    V at;   // the wrist
    Q turn;
};
// ... as the matrix the game's side gives: the right arm's bind space -> the room.
void Matrix(const Pose& p, float* m) {
    const cuffswing::ArmFrame& a = cuffswing::Arm();
    const V x = Turn(p.turn, V{1, 0, 0}), y = Turn(p.turn, V{0, 1, 0}), z = Turn(p.turn, V{0, 0, 1});
    const float ax[3][3] = {{a.x.x, a.x.y, a.x.z}, {a.y.x, a.y.y, a.y.z}, {a.z.x, a.z.y, a.z.z}};
    const float r[3][3] = {{x.x, y.x, z.x}, {x.y, y.y, z.y}, {x.z, y.z, z.z}};
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            m[i * 4 + j] = r[i][0] * ax[0][j] + r[i][1] * ax[1][j] + r[i][2] * ax[2][j];
    const float at[3] = {p.at.x, p.at.y, p.at.z}, w[3] = {a.at.x, a.at.y, a.at.z};
    for (int i = 0; i < 3; ++i)
        m[i * 4 + 3] = at[i] - (m[i * 4] * w[0] + m[i * 4 + 1] * w[1] + m[i * 4 + 2] * w[2]);
}
float Ease(float u) {
    u = std::clamp(u, 0.0f, 1.0f);
    return u * u * (3.0f - 2.0f * u);
}
using Way = std::function<Pose(float)>;

double CyclesPerUs() {
    static const double rate = [] {
        const auto t = std::chrono::steady_clock::now();
        const unsigned long long c = __rdtsc();
        while (std::chrono::steady_clock::now() - t < std::chrono::milliseconds(60)) {
        }
        return static_cast<double>(__rdtsc() - c) / std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t).count();
    }();
    return rate;
}

struct Run {
    float stretch = 0.0f, drawnStretch = 0.0f, deep = 0.0f, worked = 0.0f, fast = 0.0f, spin = 0.0f, rest = 0.0f;
    int bad = 0, held = 0, heldMost = 0, steps = 0, asleepAt = -1, frames = 0, afresh = 0;
    std::vector<float> us;
};
struct Set {
    float hz = 90.0f, seconds = 4.0f, stillFrom = 1.0f, step = cuffswing::kStep;
    float gapAt = -1.0f, gap = 0.0f;   // one picture this long, at this time
    float gunAt = -1.0f;               // from here a gun's side is there, through the cuff
    std::function<void(cuffswing::Swing&, float)> each;
};
Run Go(const Way& way, const Set& set) {
    cuffswing::Swing s;
    s.step = set.step;
    Run r;
    cuffswing::Drawn d;
    V lastTip{}, lastEye{};
    bool have = false;
    int held = 0;
    const float dt = 1.0f / set.hz;
    for (float t = 0.0f; t <= set.seconds; t += dt) {
        float gap = dt;
        if (set.gapAt >= 0.0f && t >= set.gapAt && t < set.gapAt + dt)
            gap = set.gap;
        float m[12];
        Matrix(way(t), m);
        if (set.each)
            set.each(s, t);
        cuffswing::Plane plane[1];
        int planes = 0;
        if (set.gunAt >= 0.0f && t >= set.gunAt)
            plane[0] = {{0.0f, -0.10f, -0.02f}, {0.0f, 0.6f, 0.8f}, true}, planes = 1;
        ULONG64 begin = 0, end = 0;  // (this thread's own cycles: what else runs on the PC doesn't count)
        QueryThreadCycleTime(GetCurrentThread(), &begin);
        s.Run(m, have ? gap : 0.0f, plane, planes, d);
        QueryThreadCycleTime(GetCurrentThread(), &end);
        r.us.push_back(static_cast<float>(static_cast<double>(end - begin) / CyclesPerUs()));
        ++r.frames;
        const cuffswing::Told& told = s.told;
        r.afresh += told.afresh ? 1 : 0;
        r.stretch = std::max(r.stretch, told.stretch);
        r.spin = std::max(r.spin, told.spin);
        r.steps = std::max(r.steps, told.steps);
        r.worked = std::max(r.worked, s.Deep(s.Worked(), true));
        const float deep = s.Deep(s.Shown(), true);
        if (have)
            r.deep = std::max(r.deep, deep);
        held = told.held ? held + 1 : 0;
        r.held += told.held ? 1 : 0, r.heldMost = std::max(r.heldMost, held);
        // The chain as drawn, by its matrices: each piece's far end in the next one's near one.
        float eye[3], last[3];
        cuffpart::Apply(m, cuffpart::kEye, eye);
        std::memcpy(last, cuffpart::kEye, sizeof(last));
        const int order[4] = {cuffpart::kLinkRing, cuffpart::kLinkMiddle, cuffpart::kLinkCuff, cuffpart::kCheek};
        for (int k = 0; k < 4; ++k) {
            const float top[3] = {cuffpart::kAt[k], 0.0f, 0.0f};
            float a[3];
            cuffpart::Apply(d.piece[order[k]], top, a);
            const float gapNow = std::sqrt((a[0] - last[0]) * (a[0] - last[0]) + (a[1] - last[1]) * (a[1] - last[1]) + (a[2] - last[2]) * (a[2] - last[2]));
            r.drawnStretch = std::max(r.drawnStretch, gapNow / cuffpart::kLength[2]);
            if (k < 3) {
                const float low[3] = {cuffpart::kAt[k + 1], 0.0f, 0.0f};
                cuffpart::Apply(d.piece[order[k]], low, last);
            }
        }
        const float tipIn[3] = {-0.14f, 0.0f, 0.0f};
        float tipArm[3], tip[3];
        cuffpart::Apply(d.piece[cuffpart::kCheek], tipIn, tipArm);
        cuffpart::Apply(m, tipArm, tip);
        for (int b = 0; b < cuffpart::kPieces; ++b)
            if (!cuffpart::Rigid(d.piece[b]))
                ++r.bad;
        const V now{tip[0], tip[1], tip[2]}, eyeNow{eye[0], eye[1], eye[2]};
        if (have) {
            const float speed = Length((now - lastTip) - (eyeNow - lastEye)) / dt;
            r.fast = std::max(r.fast, speed);
            if (t > set.stillFrom && speed > 0.02f)
                r.rest = t - set.stillFrom;
        }
        lastTip = now, lastEye = eyeNow, have = true;
    }
    return r;
}
float Of(std::vector<float> v, float share) {
    std::sort(v.begin(), v.end());
    return v.empty() ? 0.0f : v[std::min(v.size() - 1, static_cast<size_t>(share * static_cast<float>(v.size())))];
}

const V kPlace{0.0f, 1.0f, -0.4f};
Q Level() { return Look({0, 0, -1}, {0, -1, 0}); }        // the arm held out, its palm down
Q Raised() { return Look({0, 1, 0}, {0, 0, -1}); }

struct Named {
    const char* name;
    Way way;
    float seconds, still;
};
std::vector<Named> Ways() {
    const Q level = Level(), raised = Raised();
    std::vector<Named> w;
    w.push_back({"hanging", [=](float) { return Pose{kPlace, level}; }, 2.0f, 0.0f});
    w.push_back({"raised, then lowered", [=](float t) { return Pose{kPlace, Between(raised, level, Ease(t / 0.25f))}; }, 4.0f, 0.25f});
    w.push_back({"moved 50 cm and stopped", [=](float t) { return Pose{kPlace + V{0.5f * Ease(t / 0.5f), 0, 0}, level}; }, 4.0f, 0.5f});
    w.push_back({"shaken 5 Hz across", [=](float t) { return Pose{kPlace + V{t < 2 ? 0.16f * std::sin(31.4159f * t) : 0.0f, 0, 0}, level}; }, 5.0f, 2.0f});
    w.push_back({"shaken 5 Hz up and down", [=](float t) { return Pose{kPlace + V{0, t < 2 ? 0.16f * std::sin(31.4159f * t) : 0.0f, 0}, level}; }, 5.0f, 2.0f});
    w.push_back({"wrist turned 4 Hz, 70 deg", [=](float t) { return Pose{kPlace, cuffswing::About({0, 0, -1}, t < 2 ? 1.2f * std::sin(25.1327f * t) : 0.0f) * level}; }, 5.0f, 2.0f});
    w.push_back({"a throw", [=](float t) {
                     const float u = t < 0.4f ? 0.0f : t < 0.7f ? Ease((t - 0.4f) / 0.3f) : 1.0f;
                     return Pose{kPlace + V{0.1f * u, 0.35f * (1 - u), -0.75f * u}, cuffswing::About({1, 0, 0}, 1.6f - 2.6f * u) * level};
                 }, 4.0f, 0.7f});
    w.push_back({"wrist spun 2 turns in 1 s", [=](float t) { return Pose{kPlace, cuffswing::About({0, 0, -1}, (t < 1 ? t : 1.0f) * 12.56637f) * level}; }, 5.0f, 1.0f});
    w.push_back({"level to raised", [=](float t) { return Pose{kPlace + V{0, 0.3f * Ease((t - 0.3f) / 0.4f), 0}, Between(level, raised, Ease((t - 0.3f) / 0.4f))}; }, 4.0f, 0.7f});
    w.push_back({"palm down to palm up", [=](float t) { return Pose{kPlace, cuffswing::About({0, 0, -1}, 3.14159f * Ease((t - 0.3f) / 0.4f)) * level}; }, 4.0f, 0.7f});
    return w;
}
// A made-up way: turns and moves of several speeds at once, still at the end.
Way MadeUp(uint32_t seed, float still) {
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> u(-1.0f, 1.0f);
    struct Part {
        V move, axis;
        float rate, phase, turn;
    };
    std::vector<Part> parts(4);
    for (int i = 0; i < 4; ++i) {
        const float rate = 0.6f + 1.4f * static_cast<float>(i) + 0.5f * u(rng);
        const float big = 0.28f / (1.0f + 1.6f * static_cast<float>(i));
        parts[i] = {{big * u(rng), big * u(rng), big * u(rng)}, {u(rng), u(rng), u(rng)}, rate, 3.14159f * u(rng), 1.6f * u(rng) / (1.0f + 0.9f * static_cast<float>(i))};
    }
    const Q base = Unit(Q{u(rng), u(rng), u(rng), u(rng)});
    return [=](float t) {
        const float n = std::min(t, still), keep = 1.0f - Ease((n - still + 0.4f) / 0.4f) * 1.0f;
        Pose p{kPlace, base};
        for (const Part& a : parts) {
            const float s = std::sin(6.28319f * a.rate * n + a.phase) * keep;
            p.at = p.at + a.move * s;
            p.turn = cuffswing::About(a.axis, a.turn * s) * p.turn;
        }
        return p;
    };
}

void Movement() {
    char line[320];
    // c3: hung straight.
    {
        cuffswing::Swing s;
        cuffswing::Drawn d;
        float m[12];
        // (The forearm level and the palm's way along the pull, so the chain leaves the eye straight out: the pose that needs no bend.)
        Matrix({kPlace, Look({0, 0, -1}, V{cuffswing::kOutward.x, -cuffswing::kOutward.y, 0} * -1.0f)}, m);
        cuffswing::Shape straight;
        const V out = cuffswing::kOutward * (1.0f / Length(cuffswing::kOutward));
        for (V& w : straight.way)
            w = out;
        straight.cuff = cuffswing::FromAxes(Cross(out * -1.0f, V{0, 0, 1}), out * -1.0f, V{0, 0, 1});
        cuffswing::Pieces(straight, d);
        float most = 0.0f;
        for (int b = 1; b < cuffpart::kPieces; ++b)
            for (const float x : {0.03f, 0.0f, -0.17f})
                for (const float z : {-0.05f, 0.06f}) {
                    const float p[3] = {x, 0.005f, z};
                    float a[3], c[3];
                    cuffpart::Apply(d.piece[0], p, a);
                    cuffpart::Apply(d.piece[b], p, c);
                    most = std::max(most, std::sqrt((a[0] - c[0]) * (a[0] - c[0]) + (a[1] - c[1]) * (a[1] - c[1]) + (a[2] - c[2]) * (a[2] - c[2])));
                }
        std::snprintf(line, sizeof(line), "hung straight, the five pieces go by one matrix, the prop's own bind pose (the most any is off: %.4f mm)", most * 1000.0f);
        Check(most < 0.0001f, "c3", line);
        const float top[3] = {cuffpart::kAt[0], 0, 0};
        float a[3];
        cuffpart::Apply(d.piece[cuffpart::kLinkRing], top, a);
        Check(std::fabs(a[0] - cuffpart::kEye[0]) + std::fabs(a[1] - cuffpart::kEye[1]) + std::fabs(a[2] - cuffpart::kEye[2]) < 1e-5f, "c3", "the first link's top is in the ring's eye");
        float det = 0.0f;
        const float* q = d.piece[cuffpart::kArm];
        det = q[0] * (q[5] * q[10] - q[6] * q[9]) - q[1] * (q[4] * q[10] - q[6] * q[8]) + q[2] * (q[4] * q[9] - q[5] * q[8]);
        Check(det > 0.999f && det < 1.001f, "c3", "a turn, never a mirror");
        s.Run(m, 0.0f, nullptr, 0, d);
        Check(d.shown && s.Have(), "c3", "the first picture has it, hung down");
    }
    // c5: the named ways.
    std::vector<float> us;
    for (const float hz : {45.0f, 72.0f, 90.0f, 120.0f}) {
        for (const Named& n : Ways()) {
            Set set;
            set.hz = hz, set.seconds = n.seconds, set.stillFrom = n.still;
            const Run r = Go(n.way, set);
            us.insert(us.end(), r.us.begin(), r.us.end());
            std::snprintf(line, sizeof(line), "%-26s %3.0f Hz: stretch worked %.2f%%, drawn %.3f%%; deepest %.2f mm (worked %.1f); turn %.0f rad/s, end %.1f m/s; at rest %.2f s after; held %d (%d running)",
                          n.name, hz, r.stretch * 100, r.drawnStretch * 100, r.deep * 1000, r.worked * 1000, r.spin, r.fast, r.rest, r.held, r.heldMost);
            const bool ok = r.bad == 0 && r.afresh == 0 && r.stretch < 0.05f && r.drawnStretch < 0.005f && r.deep <= 0.00205f && r.rest <= 1.5f;
            Check(ok, "c5", line);
        }
        Set gun;
        gun.hz = hz, gun.seconds = 4.0f, gun.stillFrom = 1.0f, gun.gunAt = 1.0f;
        const Run g = Go([](float) { return Pose{kPlace, Level()}; }, gun);
        std::snprintf(line, sizeof(line), "%-26s %3.0f Hz: deepest %.1f mm, turn %.1f rad/s, end %.2f m/s, at rest %.2f s after", "a gun there at once", hz, g.deep * 1000, g.spin, g.fast, g.rest);
        Check(g.bad == 0 && g.spin < 5.0f && g.rest <= 1.5f, "c5", line);
        std::mt19937 rng(3);
        std::uniform_real_distribution<float> u(-0.5f, 0.5f);
        Set set;
        set.hz = hz, set.seconds = 6.0f, set.stillFrom = 1.0f;
        const Run t = Go([&](float at) {
            const Pose p{kPlace + V{u(rng) * 0.0006f + 0.002f * std::sin(at * 9), u(rng) * 0.0006f + 0.0015f * std::sin(at * 6.1f), u(rng) * 0.0006f}, cuffswing::About({u(rng), u(rng), u(rng)}, 0.0015f) * Level()};
            return p;
        }, set);
        std::snprintf(line, sizeof(line), "%-26s %3.0f Hz: end %.2f m/s at most, turn %.1f rad/s", "a held-still hand's tremor", hz, t.fast, t.spin);
        Check(t.bad == 0 && t.fast < 0.25f, "c5", line);
    }
    // ... and the made-up ones.
    {
        int bad = 0, late = 0, late45 = 0, n = 0, held = 0, frames = 0, heldMost = 0;
        float stretch = 0, drawn = 0, deep = 0, rest = 0;
        uint32_t worst = 0;
        const float rates[4] = {45, 72, 90, 120};
        for (uint32_t seed = 1; seed <= 500; ++seed) {
            Set set;
            set.hz = rates[seed & 3], set.seconds = 4.2f, set.stillFrom = 2.5f;
            const Run r = Go(MadeUp(seed, 2.5f), set);
            us.insert(us.end(), r.us.begin(), r.us.end());
            ++n, bad += r.bad + r.afresh, frames += r.frames, held += r.held;
            heldMost = std::max(heldMost, r.heldMost);
            stretch = std::max(stretch, r.stretch), drawn = std::max(drawn, r.drawnStretch);
            if (r.deep > deep)
                deep = r.deep, worst = seed;
            if (r.rest > 1.5f)
                ++(set.hz < 50 ? late45 : late);
            rest = std::max(rest, r.rest);
        }
        std::snprintf(line, sizeof(line), "%d made-up ways, %d pictures: stretch worked %.2f%%, drawn %.3f%%; deepest %.2f mm (seed %u); held near the last clear pose in %d (%d running at most)", n, frames,
                      stretch * 100, drawn * 100, deep * 1000, worst, held, heldMost);
        Check(bad == 0 && drawn < 0.005f && deep <= 0.00205f, "c5", line);
        std::snprintf(line, sizeof(line), "... at rest within 1.5 s of the hand at 72, 90 and 120 a second (%d of them later); at 45, half the headset's pictures, %d of 125 later, the latest %.2f s", late, late45, rest);
        Check(late == 0 && late45 <= 2 && rest < 1.8f, "c5", line);
    }
    // c11: what it costs.
    std::snprintf(line, sizeof(line), "a picture's movement: %.1f us as a rule, 95 in 100 under %.1f, 99 under %.1f (%zu pictures, moving hands)", Of(us, 0.5f), Of(us, 0.95f), Of(us, 0.99f), us.size());
    Check(Of(us, 0.5f) < 40.0f && Of(us, 0.95f) < 80.0f, "c11", line);
    {
        Set set;
        set.hz = 90, set.seconds = 6, set.stillFrom = 0;
        Run r = Go([](float) { return Pose{kPlace, Level()}; }, set);
        r.us.erase(r.us.begin(), r.us.begin() + 270);
        std::snprintf(line, sizeof(line), "... asleep: %.2f us", Of(r.us, 0.5f));
        cuffswing::Swing s;
        cuffswing::Drawn d;
        cuffwords::Clinks c;
        float m[12], hit = 0.0f;
        int heard = 0;
        Matrix({kPlace, Level()}, m);
        for (int i = 0; i < 900; ++i) {
            s.Run(m, i ? 1.0f / 90 : 0.0f, nullptr, 0, d);
            hit = std::max(hit, s.told.clink), heard += c.Hears(s.told.clink, s.told.carried, 1000ull + static_cast<unsigned long long>(i) * 11);
        }
        char still[128];
        std::snprintf(still, sizeof(still), "a still hand's cuff clinks never (10 s: %d, its hardest touch %.2f m/s)", heard, hit);
        Check(heard == 0, "c8", still);
        Check(Of(r.us, 0.5f) < 3.0f, "c11", line);
    }
}

void Breaks() {
    char line[256];
    const auto check = [&](const char* what, const Run& r, float rest = 1.5f) {
        std::snprintf(line, sizeof(line), "%s: drawn stretch %.3f%%, deepest %.2f mm, end %.1f m/s, at rest %.2f s after", what, r.drawnStretch * 100, r.deep * 1000, r.fast, r.rest);
        Check(r.bad == 0 && r.afresh == 0 && r.drawnStretch < 0.005f && r.deep <= 0.00205f && r.rest <= rest, "c6", line);
    };
    const Q level = Level();
    Set set;
    set.gapAt = 1.0f, set.gap = 0.2f;
    check("a 200 ms hitch, the hand 60 cm on", Go([=](float t) { return Pose{kPlace + V{t < 1 ? 0 : 0.6f, 0, 0}, level}; }, set));
    check("a hitch and the arm turned 90 degrees", Go([=](float t) { return Pose{kPlace, t < 1 ? level : cuffswing::About({0, 1, 0}, 1.5708f) * level}; }, set), 1.6f);
    set.gap = 0.0f;
    check("a picture of no time", Go([=](float) { return Pose{kPlace, level}; }, set));
    set.gap = -1.0f;
    check("a picture before the last", Go([=](float) { return Pose{kPlace, level}; }, set));
    set.gap = 5.0f;
    check("a load of 5 s, the arm elsewhere", Go([=](float t) { return Pose{kPlace + V{t < 1 ? 0 : 40.0f, 0, 3}, t < 1 ? level : Raised()}; }, set), 1.6f);
    set.gapAt = -1;
    check("a cut of 3 m and 150 degrees in one picture", Go([=](float t) { return Pose{kPlace + V{t < 1 ? 0 : 3.0f, 0, 0}, t < 1 ? level : cuffswing::About({0, 1, 0}, 2.6f) * level}; }, set), 1.6f);
    // Lost and found elsewhere: no picture stepped between, the gap the next one's.
    for (const float lost : {0.1f, 1.0f, 10.0f}) {
        cuffswing::Swing s;
        cuffswing::Drawn d;
        float m[12];
        bool ok = true;
        for (int i = 0; i < 200; ++i) {
            const bool after = i >= 90;
            Matrix({kPlace + V{after ? 0.3f : 0.0f, 0, 0}, after ? Between(level, Raised(), 0.5f) : level}, m);
            s.Run(m, i == 0 ? 0.0f : i == 90 ? lost : 1.0f / 90, nullptr, 0, d);
            ok = ok && d.shown && s.Deep(s.Shown(), true) <= 0.00205f && s.told.spin < 25.0f;
            for (int b = 0; b < cuffpart::kPieces; ++b)
                ok = ok && cuffpart::Rigid(d.piece[b]);
        }
        std::snprintf(line, sizeof(line), "lost for %.1f s and found 30 cm on, 45 degrees turned: carried along, nothing thrown", lost);
        Check(ok, "c6", line);
    }
    // Numbers that are none: not drawn, and hung again after.
    {
        cuffswing::Swing s;
        cuffswing::Drawn d;
        float m[12];
        Matrix({kPlace, level}, m);
        s.Run(m, 0.0f, nullptr, 0, d);
        const bool before = d.shown;
        float bad[12];
        std::memcpy(bad, m, sizeof(bad));
        bad[5] = NAN;
        s.Run(bad, 0.011f, nullptr, 0, d);
        const bool during = d.shown;
        s.Run(m, 0.011f, nullptr, 0, d);
        Check(before && !during && d.shown && cuffpart::Rigid(d.piece[3]), "c6", "a place that is no number: not drawn that picture, hung again after");
        cuffswing::Plane nan[1] = {{{NAN, 0, 0}, {0, 1, 0}, true}};
        s.Run(m, 0.011f, nan, 1, d);
        s.Run(m, 0.011f, nullptr, 0, d);
        Check(d.shown && cuffpart::Rigid(d.piece[3]), "c6", "a gun's place that is no number: still whole");
    }
}

// The arm turned slowly and steadily under the hanging cuff: where the cuff's far end is seen in the room, from the eye it hangs from. The most it goes in one
// picture more than in the one before (a jump), and the most it goes while the movement says it sleeps.
struct Slow {
    float jump = 0.0f, asleep = 0.0f, deep = 0.0f;
    int slept = 0, woke = 0, frames = 0;
};
Slow SlowTurn(V axis, float degrees, float hz, Q from, bool gun) {
    cuffswing::Swing s;
    cuffswing::Drawn d;
    Slow r;
    V last{}, before{};
    bool was = false;
    for (int i = 0; static_cast<float>(i) / hz < 14.0f; ++i) {
        const float t = static_cast<float>(i) / hz, turned = std::max(0.0f, t - 2.0f) * degrees / kDeg;
        float m[12];
        Matrix({kPlace, cuffswing::About(axis, turned) * from}, m);
        cuffswing::Plane side[1] = {{{0.0f, -0.10f, -0.02f}, {0.0f, 0.6f, 0.8f}, true}};
        s.Run(m, i ? 1.0f / hz : 0.0f, side, gun ? 1 : 0, d);
        const float tipIn[3] = {-0.14f, 0.0f, 0.0f};
        float eye[3], arm[3], tip[3];
        cuffpart::Apply(d.piece[cuffpart::kCheek], tipIn, arm);
        cuffpart::Apply(m, arm, tip);
        cuffpart::Apply(m, cuffpart::kEye, eye);
        const V now{tip[0] - eye[0], tip[1] - eye[1], tip[2] - eye[2]}, step = now - last;
        if (t > 1.9f) {
            r.jump = std::max(r.jump, Length(step - before)), r.deep = std::max(r.deep, s.told.deep), ++r.frames;
            if (s.told.asleep && was)
                r.asleep = std::max(r.asleep, Length(step));
            r.slept += s.told.asleep, r.woke += was && !s.told.asleep;
        }
        was = s.told.asleep, before = step, last = now;
    }
    return r;
}
void SlowTurns() {
    char line[320];
    const V level{0, 0, -1};
    const struct {
        const char* name;
        V axis;
        Q from;
        bool gun;
    } ways[] = {{"rolled about itself, the palm down", level, Level(), false}, {"raised from level", {1, 0, 0}, Level(), false}, {"turned about the way up", {0, 1, 0}, Level(), false},
                {"rolled, the palm up", level, cuffswing::About(level, 3.14159f) * Level(), false}, {"lowered from upright", {1, 0, 0}, Raised(), false}, {"rolled against the gun's side", level, Level(), true}};
    for (const auto& w : ways) {
        Slow all;
        for (const float hz : {72.0f, 90.0f})
            for (const float degrees : {1.0f, 3.0f, 6.0f, 10.0f, -3.0f, -6.0f}) {
                const Slow r = SlowTurn(w.axis, degrees, hz, w.from, w.gun);
                all.jump = std::max(all.jump, r.jump), all.asleep = std::max(all.asleep, r.asleep), all.deep = std::max(all.deep, r.deep);
                all.slept += r.slept, all.woke += r.woke, all.frames += r.frames;
            }
        std::snprintf(line, sizeof(line), "%s at 1 to 10 degrees a second: no jump of the cuff's far end past %.2f mm in a picture; asleep in %d of %d (woken %d times), never moving in the room by more than %.3f mm then; deepest %.2f mm", w.name,
                      all.jump * 1000, all.slept, all.frames, all.woke, all.asleep * 1000, all.deep * 1000);
        Check(all.jump < 0.0015f && all.asleep < 0.00005f && all.deep <= 0.00255f, "c5", line);
    }
}

// At rest it hangs plumb: 300 moves of the arm, its palm down, and stops, each a way and a speed of its own; by the chain's far end and by the cuff, from the way
// down (what lies on the arm or the ring leans as it lies). The steel's rubbing alone held it leaning in the air, 9 degrees as a rule and 22 at most.
void Plumb() {
    char line[320];
    for (const float hz : {72.0f, 90.0f}) {
        std::mt19937 rng(7);
        std::uniform_real_distribution<float> u(-1.0f, 1.0f);
        std::vector<float> chain, cuff;
        float rest = 0.0f;
        int lies = 0;
        for (int k = 0; k < 300; ++k) {
            const V go{u(rng) * 0.4f, u(rng) * 0.15f, u(rng) * 0.4f};
            const float over = 0.2f + 0.3f * std::fabs(u(rng));
            cuffswing::Swing s;
            cuffswing::Drawn d;
            V points[cuffswing::kPlanes], last{};
            float restAt = 0.0f;
            for (int i = 0; static_cast<float>(i) / hz < 4.0f; ++i) {
                const float t = static_cast<float>(i) / hz;
                float m[12];
                int count = 0;
                Matrix({kPlace + go * Ease((t - 0.5f) / over), Level()}, m);
                s.Run(m, i ? 1.0f / hz : 0.0f, nullptr, 0, d);
                s.Points(points, count);
                if (i && Length(points[3] - last) * hz > 0.02f)
                    restAt = t - 0.5f - over;
                last = points[3];
            }
            rest = std::max(rest, restAt);
            if (s.told.lies) {
                ++lies;
                continue;
            }
            const auto lean = [](V v) { return std::acos(std::clamp(-Unit(v).y, -1.0f, 1.0f)) * kDeg; };
            chain.push_back(lean(points[1]));
            cuff.push_back(lean(Turn(s.TurnNow() * s.Shown().cuff, cuffswing::kMiddle)));
        }
        std::snprintf(line, sizeof(line), "300 moves and stops, %2.0f Hz: at rest its chain leans %.1f degrees as a rule, %.1f at most, the cuff %.1f and %.1f (%d lying on the arm left out); at rest %.2f s after at most", hz, Of(chain, 0.5f), Of(chain, 1.0f),
                      Of(cuff, 0.5f), Of(cuff, 1.0f), lies, rest);
        Check(chain.size() > 250 && Of(chain, 0.95f) < 4.0f && Of(chain, 1.0f) < 7.0f && Of(cuff, 0.95f) < 6.0f && rest <= 1.5f, "c5", line);
    }
}

// The other hand put slowly through the hanging cuff from the side and held there, then taken away: the cuff goes before it, its own arm is still kept clear, and it
// hangs as before once the hand's gone. By its rim's points: the deepest any of them is in the hand's own round shapes.
void OtherHand() {
    char line[320];
    for (const float hz : {72.0f, 90.0f}) {
        cuffswing::Swing s, alone;
        cuffswing::Drawn d, d2;
        float arm[12], back[12], deepest = 0.0f, own = 0.0f, moved = 0.0f, after = 0.0f, spin = 0.0f, without = 0.0f;
        bool whole = true;
        Matrix({kPlace, Level()}, arm);
        cuffpart::Inverse(arm, back);
        const cuffswing::Shapes shapes;
        // (The left palm's bind place is this hand's across the body: put so its middle is beside the cuff's.)
        const V bind = shapes.handBind[8], middle{-bind.x, bind.y, bind.z};
        for (int i = 0; static_cast<float>(i) / hz < 7.0f; ++i) {
            const float t = static_cast<float>(i) / hz, in = Ease((t - 1.5f) / 0.8f) * (1.0f - Ease((t - 4.0f) / 0.5f));
            const V at = kPlace + V{-0.30f + 0.30f * in, -0.13f, 0.02f};
            const float left[12] = {1, 0, 0, at.x - middle.x, 0, 1, 0, at.y - middle.y, 0, 0, 1, at.z - middle.z};
            float other[12];
            cuffpart::Compose(back, left, other);
            s.SetOther(other), alone.SetOther(nullptr);
            s.Run(arm, i ? 1.0f / hz : 0.0f, nullptr, 0, d);
            alone.Run(arm, i ? 1.0f / hz : 0.0f, nullptr, 0, d2);
            own = std::max(own, s.Deep(s.Shown(), true)), spin = std::max(spin, s.told.spin);
            for (int b = 0; b < cuffpart::kPieces; ++b)
                whole = whole && cuffpart::Rigid(d.piece[b]);
            V points[cuffswing::kPlanes], free[cuffswing::kPlanes];
            int count = 0;
            s.Points(points, count);
            float eye[3];
            cuffpart::Apply(arm, cuffpart::kEye, eye);
            // (Its two flat rounds and the hand's balls, in the arm's own frame.)
            const auto in_ = [&](const cuffswing::Shape& shape) {
                float most = 0.0f;
                const V middle_ = cuffswing::EndsOf(shape).hole + Turn(shape.cuff, cuffswing::kMiddle), at0 = cuffswing::Arm().In({cuffpart::kEye[0], cuffpart::kEye[1], cuffpart::kEye[2]});
                for (int b = 0; b < cuffswing::kHandBalls; ++b)
                    for (int k = 0; k < 2; ++k) {
                        const V c = cuffswing::Arm().In(Placed(other, V{-shapes.handBind[b].x, shapes.handBind[b].y, shapes.handBind[b].z})) - at0;
                        const V l = Turn(cuffswing::Back(shape.cuff), c - middle_) + cuffswing::kMiddle - cuffswing::kDisc[k];
                        const float rho = std::sqrt(l.x * l.x + l.y * l.y), share = rho > cuffswing::kDiscRound[k] ? cuffswing::kDiscRound[k] / rho : 1.0f;
                        most = std::max(most, shapes.ball[b].r + cuffswing::kEdge - Length(l - V{l.x * share, l.y * share, 0.0f}));
                    }
                return most;
            };
            deepest = std::max(deepest, in_(s.Shown()));
            alone.Points(free, count);
            without = std::max(without, in_(alone.Shown()));
            float off = 0.0f;
            for (int k = 0; k < (t > 6.5f ? 2 : count); ++k)  // (after: the chain's own ends; the cuff may have turned about it, as steel does)
                off = std::max(off, Length(points[k] - free[k]));
            if (t > 2.3f && t < 4.0f)
                moved = std::max(moved, off);
            if (t > 6.5f)
                after = std::max(after, off);
        }
        std::snprintf(line, sizeof(line), "the other hand put through it, %2.0f Hz: pushed %.0f mm aside, the hand in it by %.1f mm at most (%.1f with none asked), the arm by %.2f, turn %.0f rad/s; let go, its chain %.1f mm from where it hung", hz,
                      moved * 1000, deepest * 1000, without * 1000, own * 1000, spin, after * 1000);
        Check(whole && moved > 0.02f && deepest < 0.004f && without > 0.005f && own <= 0.00205f && spin < 30.0f && after < 0.006f, "c13", line);
    }
}

// A scene's arm, the game's own as it sends it: the recorded arm of the train with whole metres put on it as the soldier goes, against the same without.
void GamesArm() {
    char line[320];
    using cuffseen::Whose;
    {
        Whose w;
        const bool scene = w.Takes(true, 5) && w.Takes(true, 6), play = w.Takes(false, 7), pass = !w.Takes(true, 7) && !w.Takes(true, 8), again = w.Takes(true, 9);
        w.chain = 9;
        const bool its = !w.Takes(true, 9) && !w.Takes(true, 10) && w.Takes(false, 10);
        Whose first;
        Check(scene && play && pass && again && its && first.Takes(true, 0), "c13",
              "a picture's arm is the mod's or the game's own: the game's in a scene, not beside the mod's (a pass it couldn't place) nor beside the game's own chain, handcuffs of its own");
    }
    const std::vector<Picture> all = Recorded(g_build + "\\survey\\AKS74u_partial_gloves.bin", 17991, 0);
    if (all.empty()) {
        Skip("c13", "no build\\survey\\AKS74u_partial_gloves.bin");
        return;
    }
    cuffswing::Swing with, without;
    cuffswing::Drawn a, b;
    cuffseen::Steady steady;
    float off = 0.0f, last = all[0].t;
    int hops = 0, carried = 0;
    float hop[3] = {};
    for (size_t i = 0; i < all.size(); ++i) {
        float m[12], n[12];
        std::memcpy(m, all[i].arms.data() + 20 * 12, sizeof(m));
        std::memcpy(n, m, sizeof(n));
        if (i % 37 == 36)
            hop[i / 37 % 3] += i % 2 ? 1.0f : -2.0f, ++hops;
        for (int k = 0; k < 3; ++k)
            m[k * 4 + 3] += hop[k];
        steady.Take(m);
        const float dt = i ? std::max(all[i].t - last, 0.0f) : 0.0f;
        with.Run(m, dt, nullptr, 0, a), without.Run(n, dt, nullptr, 0, b);
        last = all[i].t, carried += with.told.carried && !without.told.carried;
        for (int k = 0; k < cuffpart::kPieces; ++k)
            for (int e = 0; e < 12; ++e)
                off = std::max(off, std::fabs(a.piece[k][e] - b.piece[k][e]));
    }
    std::snprintf(line, sizeof(line), "the game's own arm, %zu pictures with %d hops of a metre or two in its bones' place: hung as with none (off by %.3f mm at most, carried whole for them %d times)", all.size(), hops, off * 1000.0f, carried);
    Check(hops > 5 && off < 0.0005f && carried == 0, "c13", line);
    // ... and hands that go fast, the wrist spun among them: nothing taken for a hop that is none (by the arm's own place: shaken so, no two swings stay alike).
    off = 0.0f, hops = 0;
    for (const Named& w : Ways()) {
        cuffseen::Steady clean;
        V apart;
        for (int i = 0; static_cast<float>(i) / 72.0f < w.seconds; ++i) {
            float m[12], n[12];
            Matrix(w.way(static_cast<float>(i) / 72.0f), n);
            std::memcpy(m, n, sizeof(m));
            m[3] += static_cast<float>(i / 20 % 3), m[11] -= static_cast<float>(i / 20), hops += i && i % 20 == 0;
            clean.Take(m);
            const V now{m[3] - n[3], m[7] - n[7], m[11] - n[11]};
            if (!i)
                apart = now;
            off = std::max(off, Length(now - apart));
        }
    }
    std::snprintf(line, sizeof(line), "... and hands thrown, shaken and spun, %d hops: the arm's way the same with them as without (off by %.4f mm at most)", hops, off * 1000.0f);
    Check(hops > 50 && off < 0.00001f, "c13", line);
}

// ---------------------------------------------------------------- when it shows, the piece's sums

void When() {
    using cuffpart::Asked;
    using cuffpart::Host;
    using cuffpart::Shows;
    Asked a;
    a.loaded = a.own = a.moved = a.wrist = true;
    a.host = Host::kRing;
    Check(Shows(a) == cuffpart::kIndices, "c8", "the train with a gun, the game's closed ring drawn: the chain and the open cuff on it");
    a.host = Host::kArms;
    Check(Shows(a) == 0, "c8", "the arms before that ring: nothing, the ring's own draw has it");
    a.host = Host::kArmsOnly;
    Check(Shows(a) == cuffpart::kAllIndices, "c8", "after the grapple, the game drawing no ring: the closed ring too");
    a.word = 2;
    Check(Shows(a) == 0, "c8", "... with \"cuff 2\" none there");
    a.host = Host::kRing;
    Check(Shows(a) == cuffpart::kIndices, "c8", "\"cuff 2\" with the game's ring: as ever");
    a.word = 0;
    Check(Shows(a) == 0, "c8", "\"cuff 0\": as the game has it");
    a.word = 1;
    for (bool Asked::*without : {&Asked::loaded, &Asked::own, &Asked::moved, &Asked::wrist}) {
        Asked b = a;
        b.*without = false;
        if (Shows(b) != 0) {
            Check(false, "c8", "nothing without the piece, the player's own bones, the arm the mod's, the right hand drawn");
            return;
        }
    }
    Check(true, "c8", "nothing without the piece, the player's own bones, the arm the mod's (never a scene of the game's own arms), the right hand drawn");
    float folded[12] = {}, turned[12] = {0, -1, 0, 1, 1, 0, 0, 2, 0, 0, 1, 3};
    Check(!cuffpart::Rigid(folded) && cuffpart::Rigid(turned), "c8", "a hand folded away has no wrist to hang it on");
    // The words: each alone, on its own line, "cuffclose" (Dima's gloves') never touched.
    char none[] = "cuffclose 1\ngrip 1\n", some[] = "  cuff 2\ncuffclose 0\ncuffsound 0\n\tcufflog\nmycuff 0";
    const cuffwords::Words w0 = cuffwords::TakeLines(none), w1 = cuffwords::TakeLines(some), w2 = cuffwords::TakeLines(nullptr);
    Check(w0.cuff == cuffpart::kDefault && w0.loud == cuffwords::kLoud && !w0.log && !std::strcmp(none, "cuffclose 1\ngrip 1\n") && w2.cuff == cuffpart::kDefault, "c8",
          "no line: on, its clinks quiet, no log; \"cuffclose\" is another's");
    char leave[] = "cuffscene 0\ncuffscene2 1\n", keep[] = "cuffscene 1\n";
    Check(w0.scenes && w2.scenes && w1.scenes && !cuffwords::TakeLines(leave).scenes && Has(leave, "cuffscene2 1\n") && !Has(leave, "cuffscene 0") && cuffwords::TakeLines(keep).scenes, "c8",
          "in the game's own scenes too, \"cuffscene 0\": none there");
    Check(cuffwords::MayClink("", 40) && !cuffwords::MayClink("", 0) && !cuffwords::MayClink("a scene", 40) && !cuffwords::MayClink(nullptr, 40), "c8",
          "its clinks sound in play (the gear's own answer there is an empty line, not none) and only there");
    Check(w1.cuff == 2 && w1.loud == 0 && w1.log && Has(some, "cuffclose 0\n") && Has(some, "\nmycuff 0") && !Has(some, "cuff 2") && !Has(some, "cufflog"), "c8",
          "\"cuff 2\", \"cuffsound 0\", \"cufflog\": taken out, no other line touched");
    // The clinks: none for a slow touch, few, never one clip twice running, none just after a jump.
    cuffwords::Clinks c;
    int heard = 0;
    float gain = 0, pitch = 0;
    const char* last = "";
    bool twice = false;
    for (unsigned long long t = 1000; t < 3000; t += 11)
        if (c.Hears(1.5f, false, t)) {
            const char* clip = c.Take(1.5f, t, gain, pitch);
            twice = twice || clip == last, last = clip, ++heard;
        }
    Check(heard >= 2 && heard <= 4 && !twice && gain > 0.3f && gain <= 1.0f && !c.Hears(0.2f, false, 9000) && !c.Hears(2.0f, true, 9000) && !c.Hears(2.0f, false, 9300) && c.Hears(2.0f, false, 9600), "c8",
          "its clinks: few, never one twice running, none for a slow touch or just after a jump");
}

// ---------------------------------------------------------------- the piece and its file

cuffpart::Piece g_piece;
bool g_havePiece = false;

std::string g_game;

// The game's folder as it was installed ("Install Dir"), where nobody said another.
std::wstring GameFolder() {
    if (!g_game.empty())
        return std::wstring(g_game.begin(), g_game.end());
    wchar_t dir[512] = {};
    DWORD size = sizeof(dir) - sizeof(wchar_t);
    if (RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\EA Games\\Battlefield 3", L"Install Dir", RRF_RT_REG_SZ | RRF_SUBKEY_WOW6432KEY, nullptr, dir, &size) != ERROR_SUCCESS)
        return {};
    std::wstring w = dir;
    while (!w.empty() && w.back() == L'\\')
        w.pop_back();
    return w;
}
bool WriteFileOf(const std::wstring& file, const std::vector<uint8_t>& bytes) {
    const HANDLE h = CreateFileW(file.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    DWORD wrote = 0;
    const bool ok = h != INVALID_HANDLE_VALUE && WriteFile(h, bytes.data(), static_cast<DWORD>(bytes.size()), &wrote, nullptr) && wrote == bytes.size();
    if (h != INVALID_HANDLE_VALUE)
        CloseHandle(h);
    return ok;
}
// The cut itself: from the game's own files the same as the piece that's kept; from a folder without them, or with damaged ones, nothing and why.
void CutChecks(const std::string& self) {
    const std::wstring here(self.begin(), self.end()), sounds = here + L"\\sounds", game = GameFolder();
    char line[320];
    if (game.empty() || GetFileAttributesW((game + L"\\Data\\cas.cat").c_str()) == INVALID_FILE_ATTRIBUTES) {
        Skip("c1", "Battlefield 3's own files weren't found (--game <folder>): the cut not tried on them");
    } else {
        cuffpart::Piece cut, kept;
        std::string why;
        bool missing = false;
        const auto t = std::chrono::steady_clock::now();
        const std::string no = cuffcut::Cut(game, cut);
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count();
        std::snprintf(line, sizeof(line), "cut from the game's own files in %.0f ms%s%s", ms, no.empty() ? "" : ": ", no.c_str());
        Check(no.empty(), "c1", line);
        if (no.empty()) {
            if (cuffdir::Read(cuffdir::File(here + L"\\parts"), kept, why, missing)) {
                bool same = true;
                for (int b = 0; b < cuffpart::kBlobs; ++b)
                    same = same && cut.blob[b] == kept.blob[b];
                Check(same, "c1", "... byte for byte the piece in build\\parts");
            }
            Check(!cuffdir::Keep(sounds, cut) && cuffdir::Read(cuffdir::File(here + L"\\parts"), kept, why, missing), "c1", "... and kept there");
        }
    }
    const std::wstring work = here + L"\\cufftest_work";
    cuffpart::Piece none;
    CreateDirectoryW(work.c_str(), nullptr);
    const std::string empty = cuffcut::Cut(work, none);
    // A catalogue that names the four, their bytes other ones.
    std::vector<uint8_t> cat(16), cas(4096, 0x5A);
    std::memcpy(cat.data(), "NyanNyanNyanNyan", 16);
    for (int i = 0; i < cuffcut::kChunks; ++i) {
        gamefiles::Key key;
        gamefiles::KeyFrom(cuffcut::kKeys[i], key);
        const uint32_t place[3] = {static_cast<uint32_t>(i) * 64, 64, 1};
        cat.insert(cat.end(), key.b, key.b + 20);
        cat.insert(cat.end(), reinterpret_cast<const uint8_t*>(place), reinterpret_cast<const uint8_t*>(place) + 12);
    }
    const std::wstring data = work + L"\\Data";
    CreateDirectoryW(data.c_str(), nullptr);
    WriteFileOf(data + L"\\cas.cat", cat), WriteFileOf(data + L"\\cas_01.cas", cas);
    const std::string damaged = cuffcut::Cut(work, none);
    DeleteFileW((data + L"\\cas_01.cas").c_str());
    const std::string gone = cuffcut::Cut(work, none);
    WriteFileOf(data + L"\\cas.cat", std::vector<uint8_t>(cat.begin(), cat.begin() + 48));
    const std::string one = cuffcut::Cut(work, none);
    DeleteFileW((data + L"\\cas.cat").c_str()), RemoveDirectoryW(data.c_str()), RemoveDirectoryW(work.c_str());
    std::snprintf(line, sizeof(line), "no game there (\"%s\"), its bytes otleftAt (\"%s\"), its archive gone, a key it doesn't have: nothing made, each said", empty.c_str(), damaged.c_str());
    Check(!empty.empty() && damaged.find("damaged") != std::string::npos && !gone.empty() && !one.empty() && none.blob[0].empty(), "c1", line);
}
void Piece(const std::string& self) {
    std::string why;
    bool missing = false;
    for (const std::string& folder : {self + "\\parts", g_build + "\\parts"}) {
        const std::wstring wide(folder.begin(), folder.end());
        if (g_havePiece)
            break;
        g_havePiece = cuffdir::Read(cuffdir::File(wide), g_piece, why, missing);
        if (!g_havePiece && !missing)
            Check(false, "c1", ("a cuff.bin that can't be read: " + why).c_str());
    }
    if (g_havePiece) {
        const std::vector<uint8_t>& v = g_piece.blob[cuffpart::kBlobVertices];
        std::vector<uint8_t> all, indices;
        Check(cuffpart::WithRing(v, g_piece.blob[cuffpart::kBlobIndices], all, indices), "c1",
              "the piece from the player's own files: 853 vertices, 3492 indices, five bones; the closed ring's 688 and 2772 after them");
        // Laid out as the arms': a normal and a tangent one long and across each other at 20 and 28, the texture's coordinates at 36.
        int off = 0;
        for (uint32_t i = 0; i < cuffpart::kAllVertices; ++i) {
            const uint8_t* p = all.data() + static_cast<size_t>(i) * 48;
            const V n = HalfV(p + 20), t = HalfV(p + 28);
            const float a = cuffpart::Half(p + 36), b = cuffpart::Half(p + 38);
            off += std::fabs(Length(n) - 1) > 0.02f || std::fabs(Length(t) - 1) > 0.02f || std::fabs(Dot(n, t)) > 0.1f || !(a > -0.05f && a < 1.05f && b > -0.05f && b < 1.05f) ||
                   p[11] >= cuffpart::kBones || p[15] != 255;
        }
        char line[160];
        std::snprintf(line, sizeof(line), "every vertex laid out as the arms' are, one bone each (%d that aren't)", off);
        Check(off == 0, "c1", line);
        const std::vector<uint8_t> file = cuffpart::Pack(g_piece, why);
        cuffpart::Piece again;
        bool same = cuffpart::Unpack(file, again, why);
        for (int b = 0; b < cuffpart::kBlobs; ++b)
            same = same && again.blob[b] == g_piece.blob[b];
        Check(same, "c2", "its file packed and unpacked the same");
        std::vector<uint8_t> bad = file;
        bad[5000] ^= 1;
        const bool changed = cuffpart::Unpack(bad, again, why);
        bad = file, bad.resize(file.size() - 9);
        const bool cut = cuffpart::Unpack(bad, again, why);
        bad = file, bad[4] = 9;
        const bool other = cuffpart::Unpack(bad, again, why);
        Check(!changed && !cut && !other && !cuffpart::Unpack({}, again, why), "c2", "a byte changed, cut short, another version, empty: refused");
    } else {
        Skip("c1 c2 c7 c9 c10", "no parts\\cuff.bin beside this program or in " + g_build + ", and none could be cut from the game's files (--game <folder>)");
    }
    // The other handcuffs' mesh, of as many indices: refused, as it is and cut to as many vertices.
    const Mesh other = LoadMesh(g_build + "\\mesh_3492_0_", 0, 3492);
    if (!other.ok) {
        Skip("c1", "no build\\mesh_3492_0_ (the game's own draw in The Great Destroyer)");
        return;
    }
    std::vector<uint8_t> out, first = other.vertices, indices(static_cast<size_t>(cuffpart::kIndices) * 2);
    std::memcpy(indices.data(), other.indices.data(), indices.size());
    std::string trimmed;
    const bool asIs = cuffpart::Relay(first, indices, 48, out, why);
    first.resize(static_cast<size_t>(cuffpart::kVertices) * 48);
    const bool cutToFit = cuffpart::Relay(first, indices, 48, out, trimmed);
    Check(!asIs && !cutToFit, "c1", ("the game's own handcuffs of The Great Destroyer (3492 indices too) refused: " + why + "; cut to as many vertices: " + trimmed).c_str());
}

// ---------------------------------------------------------------- against the game's own ring and arm

const char* const kTrain[2] = {"AKS74u_partial_gloves.bin", "UMP45_partial_gloves.bin"};  // recorded on the train, the arms and their ring with the gun

void RingChecks() {
    char line[320];
    const Mesh ring = LoadMesh(g_build + "\\mesh_2682_13371_", 13371, 2682);
    if (!ring.ok) {
        Skip("c4 c10", "no build\\mesh_2682_13371_");
        return;
    }
    // The eye's own vertices in the mesh: those round where the chain hangs.
    std::vector<const uint8_t*> eye;
    V rest;
    for (size_t v = 0; v < ring.vertices.size() / 48; ++v)
        if (const V p = HalfV(ring.vertices.data() + v * 48); Length(p - V{cuffpart::kEye[0], cuffpart::kEye[1], cuffpart::kEye[2]}) < 0.0085f)
            eye.push_back(ring.vertices.data() + v * 48), rest = rest + p;
    std::snprintf(line, sizeof(line), "the ring's eye has its vertices round it (%zu)", eye.size());
    Check(eye.size() >= 8, "c4", line);
    if (eye.size() < 8)
        return;
    rest = rest * (1.0f / static_cast<float>(eye.size()));
    for (const char* name : kTrain) {
        std::vector<float> with, alone, wrists;
        for (const Picture& p : Recorded(g_build + "\\survey\\" + name, 17991, 0)) {
            V at;
            for (const uint8_t* v : eye)
                at = at + Skinned(v, p.ring.data(), HalfV(v), false);
            at = at * (1.0f / static_cast<float>(eye.size()));
            const V blend = Placed(p.ring.data(), rest) * cuffpart::kEyeBone0 + Placed(p.ring.data() + 12, rest) * cuffpart::kEyeBone1;
            with.push_back(Length(at - blend) * 1000.0f), alone.push_back(Length(at - Placed(p.ring.data(), rest)) * 1000.0f);
            float wrist[12];
            const float* own = p.arms.data() + 20 * 12;
            wrists.push_back(cuffpart::RingWrist(p.ring.data(), p.ring.data(), own, wrist) ? Length(V{wrist[3] - own[3], wrist[7] - own[7], wrist[11] - own[11]}) * 1000.0f : 99.0f);
        }
        if (with.empty()) {
            Skip("c4", std::string("no build\\survey\\") + name);
            continue;
        }
        std::snprintf(line, sizeof(line), "%s, %zu pictures: the chain's top off the ring's eye by %.2f mm at most (by the wrist's bone alone: %.1f as a rule, %.1f at most)", name, with.size(), Of(with, 1.0f),
                      Of(alone, 0.5f), Of(alone, 1.0f));
        Check(Of(with, 1.0f) < 1.0f && Of(wrists, 1.0f) < 0.5f, "c4", line);
    }
    if (!g_havePiece)
        return;
    // Each vertex of the game's ring beside the prop's of the same place on the texture, closed by the two matrices.
    std::vector<float> off;
    const std::vector<uint8_t>& v = g_piece.blob[cuffpart::kBlobVertices];
    for (size_t i = 0; i < ring.vertices.size() / 48; ++i) {
        const uint8_t* p = ring.vertices.data() + i * 48;
        const float a = cuffpart::Half(p + 36), b = cuffpart::Half(p + 38);
        float best = 1e9f;
        for (uint32_t k = 0; k < cuffpart::kVertices; ++k) {
            const uint8_t* q = v.data() + static_cast<size_t>(k) * 48;
            if (q[11] < cuffpart::kArm || std::fabs(cuffpart::Half(q + 36) - a) > 0.0012f || std::fabs(cuffpart::Half(q + 38) - b) > 0.0012f)
                continue;
            best = std::min(best, Length(HalfV(p) - Placed(q[11] == cuffpart::kCheek ? cuffpart::kRingCheekPlace : cuffpart::kRingArmPlace, HalfV(q))));
        }
        if (best < 1e8f)
            off.push_back(best * 1000.0f);
    }
    std::snprintf(line, sizeof(line), "the closed ring the mod draws once the game has none: on the game's own within %.2f mm as a rule, 95 in 100 within %.2f (%zu of its %zu vertices found in the prop)", Of(off, 0.5f),
                  Of(off, 0.95f), off.size(), ring.vertices.size() / 48);
    Check(off.size() > 300 && Of(off, 0.95f) < 1.5f, "c10", line);
}

void HandChecks() {
    char line[320];
    const Mesh arm = LoadMesh(g_build + "\\mesh_18108_16053_", 16053, 18108);
    if (!arm.ok || !g_havePiece) {
        Skip("c7", arm.ok ? "no parts\\cuff.bin" : "no build\\mesh_18108_16053_");
        return;
    }
    std::vector<const uint8_t*> skin, left;  // (the left's: every fourth)
    for (size_t v = 0; v < arm.vertices.size() / 48; ++v)
        if (const uint8_t* p = arm.vertices.data() + v * 48; HalfV(p).x < 0.0f)
            skin.push_back(p);
        else if (v % 4 == 0)
            left.push_back(p);
    for (const char* name : {kTrain[0], kTrain[1], "M1014_partial.bin"}) {
        const std::vector<Picture> all = Recorded(g_build + "\\survey\\" + name, 17991, 0);
        if (all.empty()) {
            Skip("c7", std::string("no build\\survey\\") + name);
            continue;
        }
        cuffswing::Swing s;
        cuffswing::Drawn d;
        std::vector<float> deep;
        float balls = 0.0f, last = all[0].t, other = 10.0f;
        for (size_t i = 0; i < all.size(); ++i) {
            const float *wrist = all[i].arms.data() + 20 * 12, *palm = all[i].arms.data() + 15 * 12;
            float back[12], hand[12], leftHand[12];
            cuffpart::Inverse(wrist, back);
            cuffpart::Compose(back, palm, hand);
            cuffpart::Compose(back, all[i].arms.data() + 41 * 12, leftHand);
            s.SetHand(hand);
            s.SetOther(leftHand);
            s.Run(wrist, i ? std::max(all[i].t - last, 0.0f) : 0.0f, nullptr, 0, d);
            last = all[i].t;
            balls = std::max(balls, s.told.deep);
            if (i % 12)
                continue;
            std::vector<V> at(skin.size()), n(skin.size());
            for (size_t k = 0; k < skin.size(); ++k)
                at[k] = Skinned(skin[k], all[i].arms.data(), HalfV(skin[k]), false), n[k] = Unit(Skinned(skin[k], all[i].arms.data(), HalfV(skin[k] + 20), true));
            std::vector<V> leftAt(left.size());
            for (size_t k = 0; k < left.size(); ++k)
                leftAt[k] = Skinned(left[k], all[i].arms.data(), HalfV(left[k]), false);
            float most = 0.0f;
            for (uint32_t v = 0; v < cuffpart::kVertices; v += 5) {
                const uint8_t* q = g_piece.blob[cuffpart::kBlobVertices].data() + static_cast<size_t>(v) * 48;
                float m[12];
                cuffpart::Compose(wrist, d.piece[q[11]], m);
                const V p = Placed(m, HalfV(q));
                for (const V& h : leftAt)
                    other = std::min(other, Length(p - h));
                float close = 1e9f, in = 0.0f;
                for (size_t k = 0; k < at.size(); ++k)
                    if (const V e = p - at[k]; Dot(e, e) < close)
                        close = Dot(e, e), in = -Dot(e, n[k]);
                if (close < 0.0004f)
                    most = std::max(most, in);
            }
            deep.push_back(most * 1000.0f);
        }
        std::snprintf(line, sizeof(line), "%s, %zu pictures of the game's own arm: chain and cuff in the arm's skin by %.1f mm as a rule, %.1f at most (in the round shapes they're kept out of: %.1f)", name, all.size(),
                      Of(deep, 0.5f), Of(deep, 1.0f), balls * 1000.0f);
        Check(Of(deep, 1.0f) < 6.0f && balls <= 0.00205f, "c7", line);
        std::snprintf(line, sizeof(line), "... and through its whole reload the left hand, its magazine's, passes the cuff no nearer than %.1f cm", other * 100.0f);
        Check(other > 0.01f, "c7", line);
    }
}

// ---------------------------------------------------------------- the gun it bumps

void GunChecks() {
    char line[320];
    // A box, a gun's size, beside the hanging cuff: stood in it at once, and swung against.
    const auto box = [](const float* p, float& d, float* n) {
        const float half[3] = {0.03f, 0.10f, 0.35f};
        float q[3];
        for (int i = 0; i < 3; ++i)
            q[i] = std::fabs(p[i]) - half[i];
        const int k = q[0] > q[1] ? (q[0] > q[2] ? 0 : 2) : (q[1] > q[2] ? 1 : 2);
        const float o[3] = {std::max(q[0], 0.0f), std::max(q[1], 0.0f), std::max(q[2], 0.0f)};
        const float l = std::sqrt(o[0] * o[0] + o[1] * o[1] + o[2] * o[2]);
        d = l > 0.0f ? l : q[k];
        if (n)
            for (int i = 0; i < 3; ++i)
                n[i] = (l > 0.0f ? o[i] / l : i == k ? 1.0f : 0.0f) * (p[i] < 0.0f ? -1.0f : 1.0f);
        return true;
    };
    for (const float hz : {72.0f, 90.0f, 120.0f}) {
        cuffswing::Swing s;
        cuffswing::Drawn d;
        float most = 0.0f, late = 0.0f, spin = 0.0f, arm[12], last[12];
        bool whole = true;
        int met = 0;
        const float dt = 1.0f / hz;
        for (int i = 0; static_cast<float>(i) * dt < 5.0f; ++i) {
            const float t = static_cast<float>(i) * dt;
            // (A second still, then the hand with the gun swung side to side for two, then still.)
            const V at = kPlace + V{t > 1 && t < 3 ? 0.08f * std::sin((t - 1) * 9.42478f) : 0.0f, 0, 0};
            Matrix({at, Level()}, arm);
            const float gun[12] = {1, 0, 0, at.x - 0.075f, 0, 1, 0, at.y - 0.12f, 0, 0, 1, at.z + 0.05f};
            cuffswing::Plane planes[cuffswing::kPlanes];
            const int n = i ? cuffgun::Planes(s, last, gun, [&](const float* p, float& e) { return box(p, e, nullptr); }, box, planes) : 0;
            s.Run(arm, i ? dt : 0.0f, planes, n, d);
            met += n > 0, spin = std::max(spin, s.told.spin);
            std::memcpy(last, arm, sizeof(last));
            V points[cuffswing::kPlanes];
            int count = 0;
            s.Points(points, count);
            float eye[3], back[12];
            cuffpart::Apply(arm, cuffpart::kEye, eye);
            cuffpart::Inverse(gun, back);
            for (int k = 0; k < count; ++k) {
                const V p = Placed(back, V{eye[0], eye[1], eye[2]} + points[k]);
                const float q[3] = {p.x, p.y, p.z};
                float e = 0.0f;
                box(q, e, nullptr);
                most = std::max(most, -e), late = t > 4 ? std::max(late, -e) : late;
            }
            for (int b = 0; b < cuffpart::kPieces; ++b)
                whole = whole && cuffpart::Rigid(d.piece[b]);
        }
        std::snprintf(line, sizeof(line), "a flat-sided gun beside it, still and swung, %3.0f Hz: met in %d pictures, its points in it by %.1f mm at most, %.1f at rest; turn %.0f rad/s", hz, met, most * 1000.0f, late * 1000.0f, spin);
        Check(whole && met > 0 && late < 0.004f && most < 0.025f && spin < 41.0f, "c12", line);
    }
    const std::wstring folder(g_build.begin(), g_build.end());
    gunshape::SetFolder((folder + L"\\guns\\").c_str());
    const struct {
        const char *name, *file;
        int32_t count, start;
        size_t frame;  // its frame's bone
    } guns[3] = {{"aks74u", kTrain[0], 17991, 0, 2}, {"ump45", kTrain[1], 19314, 234, 2}, {"m1014", "M1014_partial.bin", 13377, 0, 3}};
    for (const auto& g : guns) {
        const std::vector<Picture> all = Recorded(g_build + "\\survey\\" + g.file, g.count, g.start);
        if (all.empty() || !gunshape::Use(g.name)) {
            Skip("c12", std::string("no build\\guns\\") + g.name + ".bin or no recording of it");
            continue;
        }
        cuffswing::Swing s;
        cuffswing::Drawn d;
        std::vector<float> us;
        float last[12] = {}, most = 0.0f;
        int met = 0, pictures = 0;
        for (size_t i = 0; i < all.size(); ++i) {
            if (all[i].gun.size() < g.frame * 12 + 12)
                continue;
            const float *arm = all[i].arms.data() + 20 * 12, *gun = all[i].gun.data() + g.frame * 12;  // (the frame's bone, the shape's own space)
            cuffswing::Plane planes[cuffswing::kPlanes];
            ULONG64 begin = 0, end = 0;
            QueryThreadCycleTime(GetCurrentThread(), &begin);
            const int n = pictures ? cuffgun::Planes(s, last, gun, [](const float* p, float& e) { return gunshape::Distance(p, e); }, [](const float* p, float& e, float* w) { return gunshape::Distance(p, e, w); }, planes) : 0;
            QueryThreadCycleTime(GetCurrentThread(), &end);
            us.push_back(static_cast<float>(static_cast<double>(end - begin) / CyclesPerUs()));
            s.Run(arm, pictures ? std::max(all[i].t - all[i - 1].t, 0.0f) : 0.0f, planes, n, d);
            std::memcpy(last, arm, sizeof(last));
            met += n > 0, ++pictures;
            most = std::max(most, s.told.deep);
        }
        std::snprintf(line, sizeof(line), "%s held and reloaded, %d pictures: the cuff within a centimetre of the gun in %d, in it by %.1f mm at most; looked for in %.1f us, 95 in 100 under %.1f", g.name, pictures, met, most * 1000.0f, Of(us, 0.5f), Of(us, 0.95f));
        Check(pictures > 100 && most <= 0.0041f, "c12", line);
        // Over its sights: the line from 40 cm behind them (the eye's side) to a metre before, along the gun's top; the gun held up, down and canted, the cuff hung.
        if (!g_havePiece)
            continue;
        const Picture* held = nullptr;
        for (const Picture& pic : all)
            if (!held && pic.gun.size() >= g.frame * 12 + 12)
                held = &pic;
        float top = -1.0f, across = 10.0f, worstPitch = 0.0f, worstCant = 0.0f;
        for (float z = -0.6f; z < 0.4f; z += 0.01f)
            for (float y = 0.0f; y < 0.25f; y += 0.004f) {
                const float at[3] = {0.0f, y, z};
                float e = 1.0f;
                if (gunshape::Distance(at, e) && e < 0.0f)
                    top = std::max(top, y);
            }
        float back[12], arm[12];
        cuffpart::Inverse(held->gun.data() + g.frame * 12, back);
        cuffpart::Compose(back, held->arms.data() + 20 * 12, arm);  // (the forearm in the gun's own space)
        const std::vector<uint8_t>& v = g_piece.blob[cuffpart::kBlobVertices];
        int poses = 0;
        for (float pitch = -75.0f; pitch <= 75.0f; pitch += 15.0f)
            for (float cant = -60.0f; cant <= 60.0f; cant += 15.0f) {
                const float a = pitch * 0.0174533f, b = cant * 0.0174533f, ca = std::cos(a), sa = std::sin(a), cb = std::cos(b), sb = std::sin(b);
                const float gun[12] = {cb, -sb, 0, 0, ca * sb, ca * cb, -sa, 1.4f, sa * sb, sa * cb, ca, 0};
                float forearm[12];
                cuffpart::Compose(gun, arm, forearm);
                cuffswing::Swing hung;
                cuffswing::Drawn d2;
                cuffswing::Plane near2[cuffswing::kPlanes];
                for (int i = 0; i < 120; ++i) {
                    const int n = i ? cuffgun::Planes(hung, forearm, gun, [](const float* p, float& e) { return gunshape::Distance(p, e); }, [](const float* p, float& e, float* w) { return gunshape::Distance(p, e, w); }, near2) : 0;
                    hung.Run(forearm, i ? 1.0f / 72 : 0.0f, near2, n, d2);
                }
                float toGun[12];
                cuffpart::Inverse(gun, toGun);
                ++poses;
                for (uint32_t i = 0; i < cuffpart::kVertices; i += 3) {
                    const uint8_t* q = v.data() + static_cast<size_t>(i) * 48;
                    const V at = Placed(toGun, Placed(forearm, Placed(d2.piece[q[11]], HalfV(q))));
                    if (at.z > 0.6f || at.z < -1.0f)
                        continue;
                    const float off = std::sqrt(at.x * at.x + (at.y - top) * (at.y - top));
                    if (off < across)
                        across = off, worstPitch = pitch, worstCant = cant;
                }
            }
        std::snprintf(line, sizeof(line), "%s at the eye, 75 degrees up and down, canted 60 to each side (%d ways): the cuff hung no nearer its sights' line than %.1f cm (%.0f up, canted %.0f)", g.name, poses, across * 100.0f, worstPitch, worstCant);
        Check(top > 0.0f && across > 0.04f, "c12", line);
    }
}

// The train pistol: its three boxes against its own mesh with its pieces home, and its hold as the hand has it (skin.cpp's DrawBarePistol, the right palm in its
// frame) with the wrist as straight as at rest and as bent as on the train's short gun: the cuff clear of it and of its sights' line.
void PistolChecks() {
    char line[320];
    const std::string vb = ReadFile(g_build + "\\mesh_11970_0_vb0.bin"), ib = ReadFile(g_build + "\\mesh_11970_0_ib.bin"), bones = ReadFile(g_build + "\\mesh_11970_0_bones.bin");
    if (vb.empty() || ib.size() < 11970 * 2 || bones.size() < 240) {
        Skip("c12", "no build\\mesh_11970_0_ (the train pistol)");
    } else {
        float back[12];
        cuffpart::Inverse(reinterpret_cast<const float*>(bones.data()) + 36, back);
        std::vector<float> out;
        float reach[3][2] = {{9, -9}, {9, -9}, {9, -9}};
        for (int i = 0; i < 11970; ++i) {
            const uint8_t* v = reinterpret_cast<const uint8_t*>(vb.data()) + static_cast<size_t>(reinterpret_cast<const uint16_t*>(ib.data())[i]) * 48;
            const V p = Placed(back, Skinned(v, reinterpret_cast<const float*>(bones.data()), HalfV(v), false));
            const float at[3] = {p.x, p.y, p.z};
            float e = 0.0f;
            cuffgun::Pistol(at, e);
            out.push_back(e * 1000.0f);
            for (int k = 0; k < 3; ++k)
                reach[k][0] = std::min(reach[k][0], at[k]), reach[k][1] = std::max(reach[k][1], at[k]);
        }
        float over = 0.0f;  // the boxes past the mesh's own ends
        for (const cuffgun::Box& b : cuffgun::kPistol)
            for (int k = 0; k < 3; ++k)
                over = std::max({over, reach[k][0] - b.low[k], b.high[k] - reach[k][1]});
        std::snprintf(line, sizeof(line), "the train pistol's three boxes: 95 in 100 of its mesh's corners in them or within %.1f mm, the furthest %.1f mm out; the boxes past its ends by %.1f mm at most", std::max(0.0f, Of(out, 0.95f)), Of(out, 1.0f), over * 1000.0f);
        Check(Of(out, 0.95f) < 2.0f && Of(out, 1.0f) < 8.0f && over < 0.002f, "c12", line);
    }
    {
        const float in[3] = {0.0f, 0.05f, 0.1f}, above[3] = {0.0f, 0.078f, 0.1f}, left[3] = {0.0275f, 0.05f, 0.1f}, far_[3] = {0.0f, 0.3f, 0.1f};
        float d[4], n[3][3];
        const bool near_ = cuffgun::Pistol(in, d[0], n[0]) && cuffgun::Pistol(above, d[1], n[1]) && cuffgun::Pistol(left, d[2], n[2]) && !cuffgun::Pistol(far_, d[3]);
        Check(near_ && std::fabs(d[0] + 0.0175f) < 1e-5f && std::fabs(d[1] - 0.010f) < 1e-5f && n[1][1] > 0.999f && std::fabs(d[2] - 0.010f) < 1e-5f && n[2][0] > 0.999f, "c12", "... how far from them and which way out: in, over, beside, away");
    }
    const std::vector<Picture> all = Recorded(g_build + "\\survey\\" + kTrain[0], 17991, 0);
    if (all.empty() || !g_havePiece) {
        Skip("c12", "no recording of a bent wrist, or no piece: the pistol's hold not tried");
        return;
    }
    constexpr float kHold[12] = {0.32383f, -0.93555f, -0.14136f, 1.18636f, 0.71319f, 0.14262f, 0.68577f, 0.04766f, -0.62155f, -0.32352f, 0.71374f, -0.06254f};  // (skin.cpp's kFitHold)
    const auto near_ = [](const float* p, float& e) { return cuffgun::Pistol(p, e); };
    const auto out = [](const float* p, float& e, float* n) { return cuffgun::Pistol(p, e, n); };
    for (const bool bent : {false, true}) {
        float hand[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0}, back[12], arm[12];
        if (bent) {
            cuffpart::Inverse(all[0].arms.data() + 20 * 12, back);
            cuffpart::Compose(back, all[0].arms.data() + 15 * 12, hand);
        }
        cuffpart::Inverse(hand, back);
        cuffpart::Compose(kHold, back, arm);
        float across = 10.0f, most = 0.0f, worstPitch = 0.0f, worstCant = 0.0f;
        int poses = 0, met = 0;
        std::vector<std::array<float, 4>> each;
        for (float pitch = -75.0f; pitch <= 75.0f; pitch += 15.0f)
            for (float cant = -60.0f; cant <= 60.0f; cant += 15.0f) {
                float in = 0.0f, sights = 10.0f;
                const float a = pitch * 0.0174533f, b = cant * 0.0174533f, ca = std::cos(a), sa = std::sin(a), cb = std::cos(b), sb = std::sin(b);
                float gun[12] = {cb, -sb, 0, 0, ca * sb, ca * cb, -sa, 1.4f, sa * sb, sa * cb, ca, 0}, forearm[12], last[12] = {}, toGun[12];
                cuffswing::Swing s;
                cuffswing::Drawn d;
                cuffswing::Plane planes[cuffswing::kPlanes];
                for (int i = 0; i < 200; ++i) {
                    gun[3] = i > 40 && i < 120 ? 0.09f * std::sin(static_cast<float>(i - 40) * 0.157f) : 0.0f;  // (swung side to side, then held)
                    cuffpart::Compose(gun, arm, forearm);
                    const int n = i ? cuffgun::Planes(s, last, gun, near_, out, planes) : 0;
                    s.SetHand(hand);
                    s.Run(forearm, i ? 1.0f / 72 : 0.0f, planes, n, d);
                    std::memcpy(last, forearm, sizeof(last));
                    met += n > 0;
                }
                cuffpart::Inverse(gun, toGun);
                ++poses;
                for (uint32_t i = 0; i < cuffpart::kVertices; i += 3) {
                    const uint8_t* q = g_piece.blob[cuffpart::kBlobVertices].data() + static_cast<size_t>(i) * 48;
                    const V at = Placed(toGun, Placed(forearm, Placed(d.piece[q[11]], HalfV(q))));
                    const float p[3] = {at.x, at.y, at.z};
                    float e = 0.0f;
                    if (cuffgun::Pistol(p, e))
                        most = std::max(most, -e), in = std::max(in, -e);
                    if (at.z > 0.6f || at.z < -1.0f)
                        continue;
                    const float off = std::sqrt(at.x * at.x + (at.y - 0.0705f) * (at.y - 0.0705f));
                    sights = std::min(sights, off);
                    if (off < across)
                        across = off, worstPitch = pitch, worstCant = cant;
                }
                each.push_back({pitch, cant, in, sights});
            }
        if (std::getenv("CUFFWAYS"))
            for (const auto& w : each)
                std::printf("  pitch %.0f cant %.0f in %.1f mm sights %.1f cm\n", w[0], w[1], w[2] * 1000, w[3] * 100);
        // (Aimed: up to 45 degrees up or down. Pointed at the ceiling with a straight wrist the cuff falls back on the grip and may straddle it: said, not promised.)
        float aimed = 0.0f, aimedAcross = 10.0f;
        int in = 0;
        for (const auto& w : each) {
            in += w[2] > 0.004f;
            if (std::fabs(w[0]) < 50.0f)
                aimed = std::max(aimed, w[2]), aimedAcross = std::min(aimedAcross, w[3]);
        }
        std::snprintf(line, sizeof(line), "the pistol in the hand, the wrist %s, swung and held, 45 degrees up and down, canted 60 to each side: the cuff at rest in it by %.1f mm at most, no nearer its sights' line than %.1f cm; to 75 degrees, %d ways: deeper than 4 mm in %d, %.1f at most, "
                      "the line %.1f cm (%.0f up, canted %.0f); within a centimetre of it in %d pictures",
                      bent ? "as bent as on the short gun" : "straight", aimed * 1000.0f, aimedAcross * 100.0f, poses, in, most * 1000.0f, across * 100.0f, worstPitch, worstCant, met);
        Check(aimed < 0.0035f && aimedAcross > 0.05f && in <= 6, "c12", line);
    }
}

// ---------------------------------------------------------------- the game's side as written

void Written(const std::string& self) {
    const std::string src = self + "\\..\\src\\", run = streetrec::ReadText(src + "cuffrun.cpp"), hands = streetrec::ReadText(src + "hands.cpp"), skin = streetrec::ReadText(src + "skin.cpp");
    if (run.empty() || hands.empty() || skin.empty()) {
        Skip("c14", "no src beside this program's folder");
        return;
    }
    const auto part = [](const std::string& s, const char* from, const char* to) {
        const size_t a = s.find(from), b = a == std::string::npos ? a : s.find(to, a);
        return b == std::string::npos ? std::string() : s.substr(a, b - a);
    };
    const std::string ready = part(run, "bool Ready(", "\n}\n");
    const size_t lock = ready.find("std::lock_guard lock(g_makeMutex);"), again = ready.find("now != kRead)\n        return now == kReady;"), make = ready.find("cuffdraw::Make("), store = ready.find("g_state.store(");
    Check(lock != std::string::npos && again != std::string::npos && lock < again && again < make && make < store && store != std::string::npos && Has(ready, "    if (state == kReady)\n        return true;\n") && ready.find("kReady") < lock, "c14",
          "its buffers made once, by one of the threads the game draws on: asked again under the lock, none taken once they're there");
    const std::string read = part(run, "void ReadPiece() {", "\n}\n"), want = part(run, "void WantPiece() {", "\n}\n");
    Check(Has(read, "try {\n        MakePiece();\n    } catch (const std::exception& e)") && Has(want, "try {\n        std::thread(ReadPiece).detach();\n    } catch (const std::exception& e)") && Has(ready, "} catch (const std::exception& e)"), "c14",
          "no memory for its piece, no thread to read it on: no cuff and a line, never the game's end");
    Check(Has(run, "cuffwords::MayClink(gearsounds::NotInPlay(), loud)") && !Has(run, "!gearsounds::NotInPlay()") && Has(run, "pitch, true);  // (soft"), "c14", "its clinks asked for in play, soft: the gear's own rustles go on");
    Check(Has(part(skin, "        eyetonerun::ReadWords(\"\");", "looselook::ReadWords(\"\");"), "        cuffrun::ReadWords(nullptr);"), "c14", "no weapon.txt: its words as with no line");
    Check(Has(hands, "const bool cuffGun = t.gun && !t.stowed && !gunAsleep && (heldGun || smawKept || skin::RifleInHand()) && shapeLoaded &&") &&
              Has(hands, "pistolHeld ? t.pistolPose : !cuffGun ? nullptr : launcherHeld ? t.launcherPose : t.gunPose, pistolHeld);"),
          "c14", "the gun it bumps is one that's in the hands (none with them empty), the train pistol by its own boxes");
    Check(Has(run, "if (GetTickCount64() - g_seenAt.load(std::memory_order_relaxed) > 250 || g_word.load(std::memory_order_relaxed) <= 0) {\n        LetGo();") && Has(run, "> 250)\n        g_now.drawn.shown = false;") &&
              Has(run, "g_picture.games != n.games)\n            return;"),
          "c14", "after a scene, a load, the word off and on: never drawn as it hung before");
    const std::string hook = part(skin, "        HostLying(which, ctx);  // (the gun the game draws", "        return;\n");
    Check(Has(hook, "PlayersOwn(t_upload.bytes)") && Has(hook, "cuffrun::NoteGames(") && Has(hook, "hangCuff();"), "c14", "a scene's arm, the player's own as the game sends it: the cuff on it, right after its own draw");
}

// ---------------------------------------------------------------- the draw

void DrawChecks() {
    if (!g_havePiece) {
        Skip("c9", "no parts\\cuff.bin");
        return;
    }
    Card card;
    if (!card.Make(256, 256)) {
        Skip("c9", "no software graphics card");
        return;
    }
    char line[256];
    ID3DBlob* code = nullptr;
    std::string why;
    Check(SUCCEEDED(cuffdraw::Compile(&code, why)), "c9", ("its steel's shader compiles " + why).c_str());
    cuffdraw::Made made;
    Check(cuffdraw::Make(card.device, g_piece, code, made, why) == S_OK && made.Whole() && made.Steel(), "c9", ("its buffers, its three textures in all ten sizes and its shader made " + why).c_str());
    if (!made.Steel())
        return;
    // The host: one triangle of no size (so every pixel there is the piece's).
    Mesh host;
    host.vertices.assign(3 * 48, 0), host.indices = {0, 1, 2};
    for (size_t i = 0; i < 3; ++i)
        host.vertices[i * 48 + 15] = 255;
    float arm[12], bones[cuffpart::kBones][12];
    Matrix({{0, 0, 0}, Level()}, arm);
    cuffswing::Swing s;
    cuffswing::Drawn d;
    s.Run(arm, 0, nullptr, 0, d);
    cuffpart::Palette(arm, d.piece, nullptr, bones[0]);
    const Camera cam({0.35f, 0.1f, 0.25f}, {0, -0.08f, 0.03f}, 50);
    const float eye[3] = {cam.eye.x, cam.eye.y, cam.eye.z}, tint[8] = {0.5f, 0.4f, 0.3f, 0, 0.4f, 0.04f, 0.007843f, 0};
    const std::vector<uint8_t> block = BlockOf(arm, 1);
    int pixels[2] = {};
    for (int own = 0; own < 2; ++own) {
        card.Begin(cam.toScreen, eye);
        card.Game(host, false, block, nullptr, tint);
        const Bound before(card.ctx);
        const bool drawn = cuffdraw::Draw(card.ctx, made, own ? cuffpart::kAllIndices : cuffpart::kIndices, bones, block.data(), block.size(), 60, card.Drawer(block));
        const Bound after(card.ctx);
        const std::vector<float> more = card.Read(2);
        for (size_t i = 2; i < more.size(); i += 4)
            pixels[own] += std::fabs(more[i] - (own ? 0.011765f : 0.007843f)) < 0.0005f;
        if (own)
            std::snprintf(line, sizeof(line), "on the arms alone: the closed ring too (%d pixels to %d), in the ring's own steel; the arms' skin, buffers and textures bound again after", pixels[0], pixels[1]);
        else
            std::snprintf(line, sizeof(line), "on the ring's draw: there (%d pixels), by the ring's own shader and textures; the ring's buffers bound again after", pixels[0]);
        Check(drawn && before == after && pixels[own] > (own ? pixels[0] : 500), "c9", line);
    }
    {
        const std::vector<float> n = card.Read(0), c = card.Read(1), m = card.Read(2);
        int bad = 0, steel = 0;
        for (size_t i = 0; i < m.size(); i += 4) {
            if (std::fabs(m[i + 2] - 0.011765f) > 0.0005f)
                continue;
            ++steel;
            const V v{n[i] * 2 - 1, n[i + 1] * 2 - 1, n[i + 2] * 2 - 1};
            bad += std::fabs(Length(v) - 1) > 0.02f || !(c[i + 3] >= 0 && c[i + 3] <= 1.001f) || !(c[i] >= 0 && c[i] < 0.9f);
        }
        std::snprintf(line, sizeof(line), "what its steel writes for the game's lighting: normals one long, colours in their range, in all %d of its pixels", steel);
        Check(steel > 0 && bad == 0, "c9", line);
    }
    // A pass without a pixel shader: its depth alone, none brought. A host laid out otherwise, or a block too short: not drawn, nothing touched.
    card.Begin(cam.toScreen, eye);
    card.Game(host, false, block, nullptr, tint);
    card.ctx->PSSetShader(nullptr, nullptr, 0);
    const Bound before(card.ctx);
    const bool depth = cuffdraw::Draw(card.ctx, made, cuffpart::kAllIndices, bones, block.data(), block.size(), 60, card.Drawer(block));
    Check(depth && before == Bound(card.ctx) && !before.ps, "c9", "a depth pass: drawn with no pixel shader, none left bound");
    ID3D11Buffer* vb = before.vb;
    UINT stride = 16;
    const UINT zero = 0;
    card.ctx->IASetVertexBuffers(0, 1, &vb, &stride, &zero);
    {
        const Bound other(card.ctx);
        bool asked = false;
        const bool drawn = cuffdraw::Draw(card.ctx, made, cuffpart::kIndices, bones, block.data(), block.size(), 60, [&](uint32_t, const uint8_t*) { return asked = true; });
        Check(!drawn && !asked && other == Bound(card.ctx) && !cuffdraw::Draw(card.ctx, made, cuffpart::kIndices, bones, block.data(), 100, 60, card.Drawer(block)), "c9",
              "a draw whose vertices are laid out otherwise, or whose bones are too few: left alone, nothing bound changed");
    }
    stride = 48;
    card.ctx->IASetVertexBuffers(0, 1, &vb, &stride, &zero);
    bool right = false;
    cuffdraw::Draw(card.ctx, made, cuffpart::kIndices, bones, block.data(), block.size(), 60, [&](uint32_t n, const uint8_t* b) {
        right = n == cuffpart::kIndices && !std::memcmp(b, bones, sizeof(bones)) && b[7 * 48] == 0 && b[59 * 48 + 47] == 0 && b[60 * 48] == 0x5A && b[kBlock - 1] == 0x5A;
        return true;
    });
    Check(right, "c9", "its block: its own bones, the game's numbers after them left as sent");
    if (code)
        code->Release();
    made.Release();
}

// ---------------------------------------------------------------- the pictures

struct Scene {
    float arm[12] = {};        // the forearm: the bind space -> the room
    std::vector<float> hand;   // the arm's own bones on it (52)
    cuffswing::Drawn cuff;
    const Mesh* gun = nullptr;
    std::vector<uint8_t> gunBlock;
    bool gameRing = true;      // the ring by the game's own vertices and bones, else the mod's
};
void Shoot(Card& card, const cuffdraw::Made& made, const Mesh& armMesh, const Mesh& ringMesh, ID3D11ShaderResourceView* skin, const Scene& s, const Camera& cam, const std::string& file) {
    const float eye[3] = {cam.eye.x, cam.eye.y, cam.eye.z};
    card.Begin(cam.toScreen, eye);
    const float flesh[8] = {0.42f, 0.27f, 0.20f, skin ? 1.0f : 0.0f, 0.42f, 0.035f, 0.007843f, 0}, metal[8] = {0.045f, 0.045f, 0.05f, 0, 0.5f, 0.12f, 0.011765f, 0};
    if (s.gun)
        card.Game(*s.gun, true, s.gunBlock, nullptr, metal);
    const std::vector<uint8_t> armBlock = BlockOf(s.hand.data(), 52);
    card.Game(armMesh, false, armBlock, skin, flesh);
    float bones[cuffpart::kBones][12];
    if (s.gameRing) {
        // (The ring's own shader isn't here: the piece's steel, made after it, on the game's own vertices and bones. Then the piece on that draw.)
        std::vector<float> ring(4 * 12);
        const int from[4] = {20, 23, 15, 24};
        for (size_t k = 0; k < 4; ++k)
            std::memcpy(ring.data() + k * 12, s.hand.data() + static_cast<size_t>(from[k]) * 12, 48);
        const std::vector<uint8_t> ringBlock = BlockOf(ring.data(), 4);
        float at[3];
        cuffpart::RingEye(ring.data(), at);
        cuffpart::Palette(s.arm, s.cuff.piece, at, bones[0]);
        card.ctx->PSSetShader(made.shader, nullptr, 0);
        card.Game(ringMesh, false, ringBlock, made.steel[0], flesh, made.steel);
        cuffdraw::Draw(card.ctx, made, cuffpart::kIndices, bones, ringBlock.data(), ringBlock.size(), 60, card.Drawer(ringBlock));
    } else {
        cuffpart::Palette(s.arm, s.cuff.piece, nullptr, bones[0]);
        cuffdraw::Draw(card.ctx, made, cuffpart::kAllIndices, bones, armBlock.data(), armBlock.size(), 60, card.Drawer(armBlock));
    }
    Develop(card, cam, file);
}

void Pictures(const std::string& folder, const std::string& skinFile) {
    const Mesh arm = LoadMesh(g_build + "\\mesh_18108_16053_", 16053, 18108), ring = LoadMesh(g_build + "\\mesh_2682_13371_", 13371, 2682), gun = LoadMesh(g_build + "\\mesh_17991_0_", 0, 17991);
    const std::vector<Picture> held = Recorded(g_build + "\\survey\\" + kTrain[0], 17991, 0);
    Card card;
    if (!g_havePiece || !arm.ok || !ring.ok || !gun.ok || held.empty() || !card.Make(1920, 1920)) {
        std::printf("no pictures: %s\n", !g_havePiece ? "no cuff.bin" : "a mesh, a recording or the software graphics card isn't there");
        return;
    }
    ID3DBlob* code = nullptr;
    std::string why;
    cuffdraw::Made made;
    if (FAILED(cuffdraw::Compile(&code, why)) || cuffdraw::Make(card.device, g_piece, code, made, why) != S_OK) {
        std::printf("no pictures: %s\n", why.c_str());
        return;
    }
    ID3D11ShaderResourceView* skin = card.Skin(ReadFile(skinFile), 2048);
    // The hand as the game has it round a grip, on a forearm of its own.
    const float* wrist = held[0].arms.data() + 20 * 12;
    float back[12], palm[12];
    cuffpart::Inverse(wrist, back);
    cuffpart::Compose(back, held[0].arms.data() + 15 * 12, palm);
    const auto handOn = [&](const float* at, bool straight) {
        std::vector<float> b(52 * 12, 0.0f);
        for (size_t k = 0; k < 52; ++k) {
            if (k >= 26) {
                b[k * 12 + 7] = -50.0f;  // (the left arm: nowhere)
            } else if (straight && k >= 20) {
                std::memcpy(b.data() + k * 12, at, 48);
            } else {
                float local[12];
                cuffpart::Compose(back, held[0].arms.data() + k * 12, local);
                cuffpart::Compose(at, local, b.data() + k * 12);
            }
        }
        return b;
    };
    const auto shoot = [&](const Way& way, float at, const V& from, const V& to, float fov, const char* name, bool gameRing) {
        cuffswing::Swing s;
        s.SetHand(palm);
        Scene scene;
        const float dt = 1.0f / 90;
        for (int i = 0; static_cast<float>(i) * dt <= at + 1e-4f; ++i) {
            Matrix(way(static_cast<float>(i) * dt), scene.arm);
            s.Run(scene.arm, i ? dt : 0.0f, nullptr, 0, scene.cuff);
        }
        scene.hand = handOn(scene.arm, true);
        scene.gameRing = gameRing;
        const V w = way(at).at;
        Shoot(card, made, arm, ring, skin, scene, Camera(w + from, w + to, fov), folder + "\\cuff_" + name + ".bmp");
    };
    const V place{0.16f, -0.30f, -0.38f};
    const Q level = Look({-0.15f, 0.12f, -1}, {-1, -0.35f, 0}), raised = Look({0.05f, 1, -0.25f}, {-0.3f, 0, -1});
    const Way still = [=](float) { return Pose{place, level}; };
    const V side{-0.40f, 0.04f, -0.22f}, ahead{-0.34f, 0.05f, -0.50f};
    shoot(still, 3, place * -1.0f, {0, -0.03f, 0}, 42, "1_eyes", true);
    shoot(still, 3, side, {0, -0.09f, 0.03f}, 40, "2_side", true);
    const Way sweep = [=](float t) { return Pose{place + V{0.13f * std::sin(t * 7.5f), 0.02f * std::sin(t * 15), 0}, level}; };
    shoot(sweep, 2.30f, ahead, {0, -0.09f, 0.02f}, 34, "3_swing", true);
    shoot(sweep, 2.72f, ahead, {0, -0.09f, 0.02f}, 34, "4_swing", true);
    const Way up = [=](float t) { return Pose{place + V{0, 0.25f * Ease(t / 0.4f), 0}, Between(level, raised, Ease(t / 0.4f))}; };
    shoot(up, 3, {-0.52f, 0.10f, 0.12f}, {0, -0.06f, 0}, 38, "5_raised", true);
    shoot(still, 3, side, {0, -0.09f, 0.03f}, 40, "7_after_the_grapple", false);
    // With a gun: the hold recorded on the train, the game's own arm, ring and gun.
    cuffswing::Swing s;
    s.SetHand(palm);
    Scene scene;
    std::memcpy(scene.arm, wrist, 48);
    for (int i = 0; i < 200; ++i)
        s.Run(scene.arm, i ? 1.0f / 90 : 0.0f, nullptr, 0, scene.cuff);
    scene.hand = handOn(scene.arm, false);
    scene.gun = &gun;
    scene.gunBlock = BlockOf(held[0].gun.data(), 6);
    const V w = Placed(wrist, cuffswing::Arm().at);
    Shoot(card, made, arm, ring, skin, scene, Camera(w + V{0.45f, 0.10f, -0.30f}, w + V{0, -0.02f, 0.06f}, 52), folder + "\\cuff_6_gun.bmp");
    Shoot(card, made, arm, ring, skin, scene, Camera(w + V{-0.45f, 0.10f, -0.30f}, w + V{0, -0.02f, 0.06f}, 52), folder + "\\cuff_6b_gun.bmp");
}

}  // namespace

int main(int argc, char** argv) {
    std::string pictures, skin;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--pictures") && i + 1 < argc)
            pictures = argv[++i];
        else if (!std::strcmp(argv[i], "--skin") && i + 1 < argc)
            skin = argv[++i];
        else if (!std::strcmp(argv[i], "--game") && i + 1 < argc)
            g_game = argv[++i];
        else
            g_build = argv[i];
    }
    char self[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, self, MAX_PATH);
    std::string here = self;
    here.resize(here.find_last_of('\\'));
    if (pictures.empty())
        CutChecks(here);
    Piece(here);
    if (!pictures.empty()) {
        Pictures(pictures, skin);
        return 0;
    }
    When();
    Movement();
    SlowTurns();
    Plumb();
    Breaks();
    OtherHand();
    GamesArm();
    RingChecks();
    HandChecks();
    GunChecks();
    PistolChecks();
    DrawChecks();
    Written(here);
    return Totals("cufftest");
}
