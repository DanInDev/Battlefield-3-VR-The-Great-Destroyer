// The empty gun's dry click, the gear's rustle and the charging handle's missing clacks (src/gearrules.h, as src/gearsounds.cpp runs it), without the game
// and without a sound, on scripted pulls, hands and heads at 72 Hz:
//   w  weapon.txt's words: alone, 0, 1, a volume, its bounds, not a number; all off by default
//   d  the dry click: each kind of empty gun; never the pull that fired the last round, never with a round still chambered, never in a scene
//   l  the handle: a short draw's clack softer than a longer one's, none at a touch, none where the hands play the bolt's own; which clips the volume is of
//   t  a fresh magazine's soft touch: the AN-94's and the AEK-971's own strike, the others' by what their magazine is of
//   g  the gear: a hand reaching for each place rustles once; a hand resting or drifting there never, a full hand never; the head and the body still,
//      nothing for a minute of breathing; a lean and a turn once; a swing once; a recenter, a hand found again, a hitch none; walking, a stance's change
//      and sprinting quiet the body's; a scene none and none just after it; two minutes of wild waving never over five in seven seconds, never the same
//      take twice running, levels and pitches in their bounds
//   s  the sources: each clip the rules can name is cut by tools\gamesounds.cpp; the M416's mark is reload.cpp's; every existing sounds::Play plays at its
//      own level with the words off (from the project's folder)
// The exit code is the number of failed checks.

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <iterator>
#include <set>
#include <string>
#include <vector>

#include "../src/gearrules.h"

using namespace gearrules;

namespace {

int g_failed = 0, g_counted = 0;
void Check(const char* id, bool ok, const char* format, ...) {
    char text[512];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    printf("%-4s %s  %s\n", id, ok ? "PASS" : "FAIL", text);
    ++g_counted;
    g_failed += !ok;
}

void WordRows() {
    Words w;
    Check("w1", w.dry && kDryOnByDefault && w.gear == kOnByDefault && w.lever == kOnByDefault && !w.log && w.dryVolume == 1.0f,
          "without a line: the dry click on, the others %s, volume 1", kOnByDefault ? "on" : "off");
    struct Row {
        const char* rest;
        bool on;
        float volume;
    };
    bool ok = true;
    for (const Row& r : {Row{"", true, 1.0f}, Row{" 1", true, 1.0f}, Row{" 0", false, 1.0f}, Row{" 1 0.5", true, 0.5f}, Row{" 1 9", true, 3.0f}, Row{" 1 0", true, 0.0f},
                         Row{" 1 -2", true, 1.0f}, Row{" 1 nan", true, 1.0f}, Row{" 1 loud", true, 1.0f}, Row{" 0 2\r", false, 2.0f}}) {
        bool on = !r.on;
        float v = -1.0f;
        ReadWord(r.rest, on, v);
        if (on != r.on || v != r.volume)
            ok = false, printf("     \"%s\": %d %.2f\n", r.rest, on, v);
    }
    Check("w2", ok, "a word alone, 0, 1, with a volume (held to 0-3), a volume that is no number");
    {
        Words r;
        const bool taken = ReadLine("drysound 1 0.5", r) && ReadLine("gearsound 1", r) && ReadLine("  leversound 1 2\r", r) && ReadLine("gearlog 1", r);
        const bool read = r.dry && r.dryVolume == 0.5f && r.gear && r.gearVolume == 1.0f && r.lever && r.leverVolume == 2.0f && r.log;
        const Words was = r;
        const bool others = !ReadLine("sound bolt", r) && !ReadLine("sound dry_m320", r) && !ReadLine("nogearsound 0", r) && !ReadLine("", r) && !ReadLine(nullptr, r);
        Check("w4", taken && read && others && r == was, "a line of weapon.txt: each of the four words into its own number, any other line left alone");
    }
    Check("w3", std::fabs(Amplitude(0) - 1) < 1e-6f && std::fabs(Amplitude(-20) - 0.1f) < 1e-4f && Amplitude(-200) == Amplitude(-40) && Amplitude(90) == Amplitude(12) &&
                    Amplitude(NAN) == 1.0f, "decibels: 0, -20, held to -40 and 12, not a number");
}

void DryRows() {
    DryIn gun;
    gun.allowed = gun.fresh = gun.gun = true;
    gun.loaded = 20;
    auto with = [&](auto change) {
        DryIn in = gun;
        change(in);
        return DryClick(in);
    };
    Check("d1", !DryClick(gun), "a loaded gun (refused for something else): no click");
    Check("d2", with([](DryIn& i) { i.loaded = 1; }) && with([](DryIn& i) { i.loaded = 0; }), "its magazine run down to the mod's hidden round: a click");
    Check("d3", with([](DryIn& i) { i.chamberEmpty = true; }) && with([](DryIn& i) { i.chamberEmpty = true, i.magazineOut = true; }),
          "nothing chambered, its magazine in or out: a click");
    Check("d4", !with([](DryIn& i) { i.magazineOut = true; }) && !with([](DryIn& i) { i.magazineOut = true, i.loaded = 1; }),
          "its magazine out and a round still chambered: not empty, no click");
    Check("d5", !with([](DryIn& i) { i.loaded = -1; }), "its count not read: no click");
    Check("d6", !with([](DryIn& i) { i.loaded = 1, i.fresh = false; }), "the pull that fired the last round, still held: no click");
    Check("d7", !with([](DryIn& i) { i.loaded = 1, i.allowed = false; }), "in a scene, a seat, a menu: no click");
    DryIn tube;
    tube.allowed = tube.fresh = tube.launcher = true;
    Check("d8", DryClick(tube), "a launcher with nothing in it: a click");
    tube.fresh = false;
    Check("d9", !DryClick(tube), "... never the pull its rocket left by");
    DryIn none;
    none.allowed = none.fresh = none.chamberEmpty = true;
    Check("d10", !DryClick(none), "no gun the mod minds (a knife): no click");
    Words w;
    w.dry = false;
    const float off = DryGain(w);
    w.dry = true, w.dryVolume = 0.5f;
    Check("d11", off == 1.0f && std::fabs(DryGain(w) - 0.5f * Amplitude(kDryDb)) < 1e-6f && IsDry("dry_m320") && IsDry("dry_m1014") && IsDry("dry_r870") &&
                     !IsDry("dry") && !IsDry("draw_fim92") && !IsDry(nullptr),
          "the M320's and the shotguns' own clicks: as they were with drysound off, every other gun's level and volume with it on");
}

void LeverRows() {
    Check("l1", !std::isfinite(ShortClackDb(0.01f, false)) && !std::isfinite(ShortClackDb(0.05f, true)) && !std::isfinite(ShortClackDb(NAN, false)),
          "a touch of the handle, or a full draw (the hands' own clack): none");
    Check("l4", !std::isfinite(ShortClackDb(0.03f, false, true)) && !std::isfinite(ShortClackDb(0.2f, false, true)) && std::isfinite(ShortClackDb(0.03f, false, false)),
          "its bolt caught back: nothing springs home, none");
    const float a = ShortClackDb(0.025f, false), b = ShortClackDb(0.04f, false), c = ShortClackDb(0.2f, false);
    Check("l2", a < b && b < c && a >= -14.0f && c <= -6.0f, "a short draw's softer than a longer one's: %.1f, %.1f, %.1f dB", a, b, c);
    bool ok = true;
    for (const char* n : {"lever", "lever_an94", "bolt", "bolt_m16a4", "bolt_up_m98b", "lever_home_sg553", "notch_ump45", "pump_back_r870"})
        ok = ok && IsLever(n);
    for (const char* n : {"mag_in", "take", "dry", "pistol_slide", "rocket_lock", "boltgun", "sleeve_v0", ""})
        ok = ok && !IsLever(n);
    Check("l3", ok && !IsLever(nullptr), "the volume is of the handles', bolts', notch's and fore-end's clips alone");
}

void TouchRows() {
    auto is = [](const char* shape, const char* format, int takes) {
        const Clip c = TouchClip(shape);
        return !std::strcmp(c.format, format) && c.takes == takes;
    };
    Check("t1", is("an94", "mag_touch_an94", 1) && is("aek971", "mag_touch_aek971", 1), "the AN-94's and the AEK-971's own strike");
    Check("t2", is("ak74", "hit_plastic_v%d_loose", 6) && is("m249", "sleeve_v%d", 8) && is("g3a3", "hit_metal_v%d_loose", 5) && is(nullptr, "hit_metal_v%d_loose", 5),
          "a polymer magazine, a cloth pouch, a metal one, a gun not known");
}

constexpr double kDt = 1.0 / 72.0;
struct Play {
    double at;
    GearOut out;
};
// Runs a script from a hand resting on each knee: frames of `seconds`, each frame's in as `set` leaves it. What played (never what was kept quiet).
struct Run {
    Gear g;
    double now = 100.0;
    std::vector<Play> played;
    std::vector<std::string> quiet;
    GearIn rest;
    Run() {
        g.seed = 12345;
        rest.allowed = rest.body = true;
        const float left[3] = {-0.25f, -0.55f, 0.38f}, right[3] = {0.25f, -0.55f, 0.38f};
        for (int s = 0; s < 2; ++s)
            rest.hand[s].tracked = rest.hand[s].empty = true, std::memcpy(rest.hand[s].at, s ? right : left, sizeof(left));
        For(1.0, [](GearIn&, double) {});
    }
    void For(double seconds, const std::function<void(GearIn&, double)>& set) {
        const int n = static_cast<int>(seconds / kDt + 0.5);
        for (int i = 0; i < n; ++i) {
            GearIn in = rest;
            set(in, i * kDt);
            in.now = now += kDt;
            const GearOut o = Step(g, in);
            if (o.what != Rustle::kNone && !*o.quiet)
                played.push_back({now, o});
            else if (*o.quiet)
                quiet.push_back(o.quiet);
        }
    }
    // A hand moved in a straight line, eased, from where it rests to `to` over `over` s, and there till `stay` s more; then back alike.
    void Reach(int hand, const float* to, double over, double stay) {
        const float from[3] = {rest.hand[hand].at[0], rest.hand[hand].at[1], rest.hand[hand].at[2]};
        auto at = [&](GearIn& in, double share) {
            share = share < 0 ? 0 : share > 1 ? 1 : share;
            const float e = static_cast<float>(share * share * (3 - 2 * share));
            for (int i = 0; i < 3; ++i)
                in.hand[hand].at[i] = from[i] + (to[i] - from[i]) * e;
        };
        For(over + stay, [&](GearIn& in, double t) { at(in, t / over); });
        For(over, [&](GearIn& in, double t) { at(in, 1 - t / over); });
    }
    int Of(Rustle r) const {
        int n = 0;
        for (const Play& p : played)
            n += p.out.what == r;
        return n;
    }
};

void GearRows() {
    // g1: each place, by the hand of its side.
    for (int z = 0; z < kZones; ++z) {
        const Zone& zone = Zones()[z];
        const int hand = zone.egg.mid[0] < 0 ? 0 : 1;
        Run r;
        if (z == 2) {  // (the back of the neck: over the shoulder, as an arm goes, from beside the head; straight from the knee the line is through the chest)
            const float above[3] = {0.15f, 0.40f, 0.10f};
            std::memcpy(r.rest.hand[hand].at, above, sizeof(above));
            r.For(0.5, [](GearIn&, double) {});
        }
        r.Reach(hand, zone.egg.mid, 0.5, 1.0);
        char what[64] = "nothing";
        if (!r.played.empty())
            snprintf(what, sizeof(what), "%s %s, hand %d, %.1f dB", Word(r.played[0].out.what), r.played[0].out.place, r.played[0].out.hand, r.played[0].out.db);
        Check("g1", r.Of(Rustle::kReach) == 1 && !std::strcmp(r.played[0].out.place, zone.name) && r.played[0].out.hand == hand && r.played.size() <= 2,
              "a reach for %s: %d of a reach, %zu in all (%s)", zone.name, r.Of(Rustle::kReach), r.played.size(), what);
    }
    {
        Run r;
        r.Reach(1, Zones()[2].egg.mid, 0.5, 1.0);
        Check("g1", r.Of(Rustle::kReach) == 1 && r.played.size() == 1, "a reach past one place to another: one rustle, at the first (%zu)", r.played.size());
    }
    {
        Run r;
        const float* belly = Zones()[7].egg.mid;
        r.rest.hand[1].empty = false;
        r.Reach(1, belly, 0.6, 1.0);
        Check("g2", r.Of(Rustle::kReach) == 0, "a hand that holds something at the belly: no reach");
    }
    {
        Run r;
        r.Reach(0, Zones()[7].egg.mid, 3.0, 5.0);
        Check("g3", r.played.empty(), "a hand drifting to the belly over 3 s and resting there: nothing");
    }
    {
        Run r;
        r.For(60.0, [](GearIn& in, double t) {
            const float b = static_cast<float>(std::sin(t * 1.6));
            in.neck[1] = 0.006f * b, in.neck[2] = 0.012f * b, in.yaw = 0.05f * static_cast<float>(std::sin(t * 0.7));
            for (int s = 0; s < 2; ++s)
                in.hand[s].at[1] += 0.01f * b, in.hand[s].at[0] += 0.015f * static_cast<float>(std::sin(t * 2.3 + s));
        });
        Check("g4", r.played.empty() && r.quiet.empty(), "a minute of sitting and breathing: nothing");
    }
    {
        Run r;
        r.For(3.0, [](GearIn& in, double t) { in.neck[0] = 0.28f * static_cast<float>(t < 0.4 ? t / 0.4 : 1.0); });
        Check("g5", r.Of(Rustle::kBody) == 1 && r.played.size() == 1, "a lean of 28 cm in 0.4 s: %zu", r.played.size());
        Run u;
        u.For(3.0, [](GearIn& in, double t) { in.yaw = 1.4f * static_cast<float>(t < 0.6 ? t / 0.6 : 1.0); });
        Check("g6", u.Of(Rustle::kBody) == 1 && u.played.size() == 1, "a turn of 80 degrees in 0.6 s: %zu", u.played.size());
        Run d;
        d.For(3.0, [](GearIn& in, double t) { in.neck[1] = -0.4f * static_cast<float>(t < 0.5 ? t / 0.5 : 1.0); });
        Check("g7", d.played.empty(), "straight down 40 cm (the game's own crouch sounds): nothing");
    }
    {
        Run r;
        const float up[3] = {0.55f, 0.15f, 0.45f};
        r.rest.hand[1].empty = false;
        r.Reach(1, up, 0.35, 1.5);
        Check("g8", r.Of(Rustle::kSweep) >= 1 && r.Of(Rustle::kSweep) <= 2 && r.Of(Rustle::kReach) == 0, "a gun swung up 70 cm and brought down again: %d", r.Of(Rustle::kSweep));
    }
    {
        Run r;
        const float up[3] = {0.6f, 0.05f, 0.5f};
        r.Reach(1, up, 0.35, 1.5);
        Check("g8", r.Of(Rustle::kSweep) >= 1 && r.Of(Rustle::kSweep) <= 2 && r.Of(Rustle::kReach) == 0, "an empty hand swung out to nowhere: %d of a swing", r.Of(Rustle::kSweep));
    }
    {
        Run r;
        r.For(1.0, [](GearIn& in, double) { in.neck[0] = 1.5f, in.yaw = 2.0f; });
        r.For(1.0, [](GearIn& in, double) { in.neck[0] = 1.5f, in.yaw = 2.0f, in.hand[0].at[1] = 0.4f; });
        r.For(0.5, [](GearIn& in, double) { in.neck[0] = 1.5f, in.yaw = 2.0f, in.hand[0].tracked = false; });
        r.For(1.0, [](GearIn& in, double) { in.neck[0] = 1.5f, in.yaw = 2.0f, in.hand[0].at[2] = -0.2f; });
        r.now += 2.0;
        r.For(1.0, [](GearIn& in, double) { in.neck[0] = -1.0f; });
        Check("g9", r.played.empty(), "a recenter, a hand that jumps, a hand lost and found, a hitch of 2 s: nothing");
    }
    {
        auto lean = [](GearIn& in, double t) { in.neck[0] = 0.28f * static_cast<float>(t < 0.4 ? t / 0.4 : 1.0); };
        Run walk, sprint, clip;
        walk.For(2.0, [&](GearIn& in, double t) { lean(in, t), in.ownSound = true; });
        clip.For(2.0, [&](GearIn& in, double t) { lean(in, t), in.ownClip = true; });
        Check("g10", walk.played.empty() && !walk.quiet.empty() && clip.played.empty() && !clip.quiet.empty(),
              "a lean as the game's own steps rustle, or just after a clip of the mod's: kept quiet");
        walk.rest.ownSound = true;
        walk.Reach(0, Zones()[7].egg.mid, 0.5, 0.5);
        sprint.rest.sprint = true;
        sprint.Reach(0, Zones()[7].egg.mid, 0.5, 0.5);
        Check("g11", walk.Of(Rustle::kReach) == 1 && sprint.played.empty(), "a reach while walking is heard, while sprinting not");
    }
    {
        OwnSound o;
        o.Heard(100.0, false, 0, false);  // (the first stance seen counts as a change)
        const bool still = !o.Heard(102.0, false, 0, false);
        const bool jump = o.Heard(103.0, false, 0, true) && o.Heard(104.4, false, 0, false) && !o.Heard(104.6, false, 0, false);
        const bool walk = o.Heard(110.0, true, 0, false) && o.Heard(110.3, false, 0, false) && !o.Heard(110.5, false, 0, false);
        const bool stance = o.Heard(120.0, false, 1, false) && o.Heard(121.4, false, 1, false) && !o.Heard(121.6, false, 1, false);
        Check("g17", still && jump && walk && stance, "the game's own vest: 1.5 s from a jump and from a stance's change, 0.4 s after the stick, none standing still");
    }
    {
        Run r;
        r.rest.allowed = false;
        r.Reach(0, Zones()[7].egg.mid, 0.5, 0.5);
        r.For(1.0, [](GearIn& in, double t) { in.neck[0] = static_cast<float>(t); });
        const bool scene = r.played.empty();
        r.rest.allowed = true;
        r.For(0.4, [](GearIn& in, double t) { in.neck[0] = 1.2f * static_cast<float>(t), in.atEye = true; });
        Check("g12", scene && r.played.empty(), "a scene: nothing, nor in its first 0.4 s after");
    }
    {
        Run r;
        r.For(2.0, [](GearIn& in, double) { in.atEye = true; });
        const int once = r.Of(Rustle::kRaise);
        for (int i = 0; i < 40; ++i)  // a shaky hold at the edge: on and off every 0.1 s
            r.For(0.1, [&](GearIn& in, double) { in.atEye = i % 2 == 0; });
        const int shaky = r.Of(Rustle::kRaise);
        r.For(1.0, [](GearIn&, double) {});
        r.For(1.0, [](GearIn& in, double) { in.atEye = true; });
        Check("g13", once == 1 && shaky == 1 && r.Of(Rustle::kRaise) == 2, "the sights at the eye: once a raise (%d), none more for a shaky hold (%d), again at the next raise (%d)", once,
              shaky, r.Of(Rustle::kRaise));
    }
    {
        Run r;
        r.For(120.0, [](GearIn& in, double t) {
            for (int s = 0; s < 2; ++s) {
                in.hand[s].at[0] = (s ? 0.2f : -0.2f) + 0.3f * static_cast<float>(std::sin(t * 7 + s));
                in.hand[s].at[1] = -0.3f + 0.45f * static_cast<float>(std::sin(t * 5.3 + s * 2));
                in.hand[s].at[2] = 0.3f + 0.3f * static_cast<float>(std::cos(t * 6.1 + s));
            }
            in.neck[0] = 0.3f * static_cast<float>(std::sin(t * 4)), in.yaw = 1.2f * static_cast<float>(std::sin(t * 3));
            in.atEye = std::fmod(t, 1.7) < 0.5;
        });
        bool levels = true, takes = true;
        size_t most = 0;
        int last[3] = {-1, -1, -1};
        for (size_t i = 0; i < r.played.size(); ++i) {
            const GearOut& o = r.played[i].out;
            size_t n = 0;
            for (size_t k = i; k < r.played.size() && r.played[k].at - r.played[i].at < kMostOver - 1e-6; ++k)
                ++n;
            most = std::max(most, n);
            levels = levels && o.db >= -17.1f && o.db <= -5.2f && o.pitch >= 0.95f && o.pitch <= 1.05f && std::fabs(o.pan) <= 0.3f && o.take >= 0 && o.take < kTakes;
            int& was = last[o.what == Rustle::kBody ? 0 : o.what == Rustle::kRaise ? 1 : 2];
            takes = takes && o.take != was;
            was = o.take;
        }
        Check("g14", most <= static_cast<size_t>(kMost) && r.played.size() > 20, "two minutes of wild waving: %zu in all, never over %zu in %.0f s", r.played.size(), most, kMostOver);
        Check("g15", levels && takes, "... every level, pitch, pan and take in its bounds, never the same take twice running");
    }
    {
        Run r;
        r.For(1.0, [](GearIn& in, double t) {
            if (t > 0.3)
                in.hand[0].at[0] = NAN, in.neck[1] = INFINITY, in.yaw = NAN;
        });
        Check("g16", r.played.empty(), "numbers that are none: nothing");
    }
}

std::string Source(const char* path) {
    std::ifstream f(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(f), {});
}
void SourceRows() {
    const std::string cuts = Source("tools\\gamesounds.cpp"), reload = Source("src\\reload.cpp"), sounds = Source("src\\sounds.cpp"), handmag = Source("src\\handmag.cpp");
    if (cuts.empty() || reload.empty() || sounds.empty() || handmag.empty()) {
        Check("s1", false, "the sources aren't here (run it from the project's folder)");
        return;
    }
    std::string missing;
    auto generic = [&](const char* name) {
        if (cuts.find("{\"" + std::string(name) + "\", \"generic\"") == std::string::npos)
            missing += std::string(" ") + name;
    };
    generic("dry");
    for (Rustle r : {Rustle::kReach, Rustle::kBody, Rustle::kRaise})
        for (int i = 0; i < kTakes; ++i) {
            char name[32];
            snprintf(name, sizeof(name), Format(r), i);
            generic(name);
        }
    for (const char* shape : {"an94", "aek971"})
        if (cuts.find("{\"mag_touch\", \"" + std::string(shape) + "\"") == std::string::npos)
            missing += std::string(" mag_touch_") + shape;
    Check("s1", missing.empty(), "every clip the rules name has its cut in tools\\gamesounds.cpp%s%s", missing.empty() ? "" : "; missing:", missing.c_str());
    char mark[64];
    snprintf(mark, sizeof(mark), "kPullToCharge = %.3ff;", static_cast<double>(kM416ToCharge));
    Check("s2", reload.find(mark) != std::string::npos && reload.find("g_pull > 0.02f && !g_chargeSounded") != std::string::npos &&
                    handmag.find("kLeverHeard = 0.02f") != std::string::npos, "the M416's mark (%s) and what draw is heard are the hands' own", mark);
    Check("s3", sounds.find("PlayAt(name, pan, 1.0f, 1.0f);") != std::string::npos && sounds.find("g_leverGain{1.0f}") != std::string::npos,
          "every sound of before at its own level and speed");
}

}  // namespace

int main() {
    WordRows();
    DryRows();
    LeverRows();
    TouchRows();
    GearRows();
    SourceRows();
    printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
