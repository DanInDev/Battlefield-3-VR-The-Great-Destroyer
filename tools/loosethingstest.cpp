// A hand by the small things the game itself moves (src/loosethings.h, weapon.txt "loosegrab 1"): which of what moves is one, by the game's own box round it;
// whose a place is; and the made-up world of tools/palmworld.h with a chair in it: the hand by it is as it's held, no palm laid on it, and never in it.
// Usage: loosethingstest. The exit code is the number of failed checks.

#include <windows.h>

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#include "palmworld.h"

using namespace palmworld;

namespace {

int g_failed = 0, g_checks = 0;
void Check(const char* name, bool ok, const char* format, ...) {
    char text[512];
    va_list a;
    va_start(a, format);
    vsnprintf(text, sizeof(text), format, a);
    va_end(a);
    ++g_checks, g_failed += !ok;
    std::printf("%s %s: %s\n", ok ? "  ok " : "FAIL ", name, text);
}

bool Small(float x, float y, float z) {
    const float low[3] = {-x / 2, 0, -z / 2}, high[3] = {x / 2, y, z / 2};
    return loosethings::Small(low, high);
}

constexpr uint32_t kChair = 77;
// A chair of the world's boxes, its seat's middle at (0 0 0): what moves, of a chair's material.
void Chair(World& w, loosethings::Known& known, float speed) {
    std::vector<Shape> parts;
    parts.push_back(BoxAt(0, -0.02f, 0, 0.21f, 0.02f, 0.21f));           // the seat, its top at 0
    parts.push_back(BoxAt(0, 0.22f, 0.195f, 0.21f, 0.22f, 0.015f));      // the back
    for (int i = 0; i < 4; ++i)
        parts.push_back(BoxAt(i & 1 ? 0.19f : -0.19f, -0.25f, i & 2 ? 0.19f : -0.19f, 0.015f, 0.21f, 0.015f));
    for (Shape& s : parts) {
        s.what = ground::kMoving, s.entity = kChair, s.material = 12113, s.velocity[0] = speed;
        w.of.push_back(s);
    }
    loosethings::Thing& t = known.For(kChair);
    t.entity = kChair, t.at = 1;
    const float low[3] = {-0.21f, -0.46f, -0.21f}, high[3] = {0.21f, 0.44f, 0.21f};
    std::memcpy(t.low, low, 12), std::memcpy(t.high, high, 12);
}

struct Seen {
    float lay = 0.0f, turned = 0.0f, bent = 0.0f, in = 0.0f, off = 0.0f, came = 0.0f, gap = 0.0f;
};
float Turned(const float* a, const float* b) {  // between two places' turns, degrees
    float t = 0.0f;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            t += a[i * 4 + j] * b[i * 4 + j];
    return std::acos(solid::Within(0.5f * (t - 1.0f), -1.0f, 1.0f)) / palmflat::kDeg;
}
// The hand from away down to `to` in 0.6 s, then 1 s there; what's seen in that second.
Seen Run(bool word, bool right, const float* from, const float* to, const float* facing, const float* fingers, float speed) {
    Player p;
    loosethings::Known known;
    Chair(p.world, known, speed);
    p.right = right, p.skin = &palmflat::kSkins[right ? 1 : 0];
    p.slides = true;
    p.loose = word ? &known : nullptr;
    RealHand r;
    std::memcpy(r.facing, facing, 12), std::memcpy(r.fingers, fingers, 12);
    Relaxed(r, 0.12f);
    p.fixedShoulder = true;
    p.shoulder[0] = 0.05f, p.shoulder[1] = 0.75f, p.shoulder[2] = -0.55f;
    Seen s;
    Frame f;
    for (int i = 0; i < 115; ++i) {
        const float k = solid::Smooth(0.0f, 43.0f, static_cast<float>(i)), was = solid::Smooth(0.0f, 43.0f, static_cast<float>(i - 1));
        for (int j = 0; j < 3; ++j)
            r.palm[j] = from[j] + (to[j] - from[j]) * k, r.velocity[j] = (to[j] - from[j]) * (k - was) / p.dt;
        known.of[0].pose[12] = speed * p.world.seconds;
        p.Go(r, f);
        if (i < 50)
            continue;
        const Close c = CloseOf(p.world, *p.skin, f.glove, f.bones);
        s.lay = std::fmax(s.lay, p.hand.lay), s.turned = std::fmax(s.turned, Turned(f.glove, f.in.glove)), s.in = std::fmax(s.in, c.deepest);
        float gap = c.palm;
        for (const float g : c.finger)
            gap = std::fmin(gap, g);
        s.came = std::fmax(s.came, gap);
        if (i >= 70)  // (it has been there a third of a second)
            s.gap = std::fmax(s.gap, gap);
        for (int b = 0; b < handpose::kBones; ++b)
            s.bent = std::fmax(s.bent, Turned(f.bones[b], r.bones[b]));
        float d[3];
        solid::Place(f.glove, p.skin->centre, d);
        Less(d, r.palm, d);
        s.off = std::fmax(s.off, Length(d));
    }
    return s;
}

std::string File(const char* name) {
    std::ifstream f(name, std::ios::binary);
    std::stringstream s;
    s << f.rdbuf();
    std::string t = s.str(), o;
    for (char c : t)
        if (c != '\r')
            o += c;
    return o;
}

}  // namespace

int main() {
    // ---- Which are ----
    Check("L1", Small(0.7f, 1.5f, 0.7f) && Small(0.45f, 0.9f, 0.5f) && Small(0.6f, 1.7f, 0.6f) && Small(0.3f, 0.2f, 0.2f), "a camera on its tripod, a chair, a work light, a box: small things");
    Check("L2", !Small(1.0f, 2.1f, 0.1f) && !Small(1.9f, 1.4f, 4.7f) && !Small(1.6f, 1.2f, 1.3f), "a door, a car, a skip of rubbish: not");
    {
        const float zero[3] = {}, big[3] = {FLT_MAX, FLT_MAX, FLT_MAX}, low[3] = {-FLT_MAX, -FLT_MAX, -FLT_MAX}, nan[3] = {NAN, 1, 1};
        const float back[3] = {-1, -1, -1};
        Check("L3", !loosethings::Small(zero, zero) && !loosethings::Small(low, big) && !loosethings::Small(zero, nan) && !loosethings::Small(zero, back), "no box, one without end, one that's no number, one inside out: not");
    }
    // ---- Whose a place is ----
    {
        loosethings::Known k;
        loosethings::Thing& t = k.For(5);
        t.entity = 5, t.at = 10;
        const float low[3] = {-0.2f, -0.45f, -0.2f}, high[3] = {0.2f, 0.45f, 0.2f};
        std::memcpy(t.low, low, 12), std::memcpy(t.high, high, 12);
        // (Turned a quarter about up, at (40 72 -129).)
        const float pose[16] = {0, 0, -1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 40, 72, -129, 1};
        std::memcpy(t.pose, pose, sizeof(pose));
        const int origin[3] = {40, 72, -130};
        const float on[3] = {0.21f, 0.3f, 1.1f}, off[3] = {0.21f, 0.65f, 1.1f}, by[3] = {0.40f, 0.0f, 1.0f};
        Check("L4", loosethings::Placed(t.pose) && loosethings::Under(&k, on, origin) && !loosethings::Under(&k, off, origin) && !loosethings::Under(&k, by, origin) && !loosethings::Under(nullptr, on, origin),
              "a place on it is its, one 20 cm over it or beside it isn't; with the word off nothing is");
        float bent[16];
        std::memcpy(bent, pose, sizeof(bent));
        bent[5] = 0.5f;
        Check("L5", !loosethings::Placed(bent), "what's no turn is no place");
        for (uint32_t i = 1; i <= 12; ++i) {
            loosethings::Thing& o = k.For(100 + i);
            o = loosethings::Thing{};
            o.entity = 100 + i, o.at = 100 + i;
        }
        int n = 0;
        bool newest = true;
        for (const loosethings::Thing& o : k.of)
            n += o.entity != 0, newest = newest && o.entity >= 105;
        Check("L6", n == loosethings::kMost && newest, "more of them than it keeps: the ones met last (%d)", n);
    }
    // ---- The hand by a chair ----
    struct Way {
        const char* name;
        float from[3], to[3], facing[3], fingers[3], speed;
    };
    const Way ways[] = {
        {"down on the seat, tilted", {0.0f, 0.30f, -0.05f}, {0.0f, -0.01f, -0.05f}, {0.3f, -0.9f, 0.25f}, {0.0f, 0.2f, 1.0f}, 0.0f},
        {"at the back's edge", {0.0f, 0.75f, 0.10f}, {0.0f, 0.44f, 0.16f}, {0.0f, -0.9f, 0.3f}, {0.0f, 0.3f, 1.0f}, 0.0f},
        {"on the seat of one pushed along", {0.0f, 0.30f, -0.05f}, {0.10f, -0.01f, -0.05f}, {0.3f, -0.9f, 0.25f}, {0.0f, 0.2f, 1.0f}, 0.12f},
        {"at a leg", {-0.19f, -0.25f, -0.60f}, {-0.19f, -0.25f, -0.215f}, {0.25f, 0.0f, 1.0f}, {0.0f, 1.0f, 0.2f}, 0.0f},
    };
    for (const Way& w : ways)
        for (int right = 0; right < 2 && !palmskinfile::Missing("loosethingstest"); ++right) {
            const Seen a = Run(false, right != 0, w.from, w.to, w.facing, w.fingers, w.speed), b = Run(true, right != 0, w.from, w.to, w.facing, w.fingers, w.speed);
            Check("H1", b.lay == 0.0f && b.turned < 0.3f && b.bent < 0.3f, "%s, the %s hand: as it's held (laid %.2f, turned %.1f degrees, its fingers %.1f; with the word off %.2f, %.1f, %.1f)", w.name,
                  right ? "right" : "left", static_cast<double>(b.lay), static_cast<double>(b.turned), static_cast<double>(b.bent), static_cast<double>(a.lay), static_cast<double>(a.turned), static_cast<double>(a.bent));
            Check("H2", b.in < 0.0015f && b.gap < 0.0015f && b.came < 0.025f && b.off < 0.13f, "... and not in it: %.2f mm at the most, nor off it (%.2f mm; in the third of a second it comes, before its rays know where an edge is, %.1f), %.1f cm from the hand", static_cast<double>(b.in * 1000.0f), static_cast<double>(b.gap * 1000.0f), static_cast<double>(b.came * 1000.0f), static_cast<double>(b.off * 100.0f));
        }
    // ---- The wiring ----
    if (const std::string flat = File("src/palmflat.h"), run = File("src/palmflatrun.cpp"), own = File("src/loosethingsrun.cpp"); flat.empty() || run.empty() || own.empty()) {
        std::printf("SKIP  W: src isn't here\n");
    } else {
        Check("W1", flat.find("in.ride.what == ground::kMoving && loosethings::Under(in.loose, in.ride.p, in.origin))\n        in.ride.thin = true;") != std::string::npos, "palmflat.h: by one of these as by a bar");
        Check("W2", run.find("loosethingsrun::Answered(a);") != std::string::npos && run.find("loosethingsrun::Near(f.now)") != std::string::npos && run.find("p.loose = loose;") != std::string::npos, "palmflatrun.cpp: it's told of the rays and tells the hands");
        Check("W3", own.find("if (!toygrabrun::Things())\n        return;") != std::string::npos && own.find("SafeWrite") == std::string::npos, "loosethingsrun.cpp: with \"loosegrab 1\" alone, and it only reads");
    }
    std::printf("loosethingstest: %d of %d checks failed\n", g_failed, g_checks);
    palmskinfile::Count("loosethingstest", g_checks, g_failed);
    return g_failed;
}
