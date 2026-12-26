// The small gun details (src/magrounds.h, src/chamberround.h, src/fireselect.h, src/gundetail.cpp), without the game:
//   m1  a half magazine out and in again holds what it held; put back at the belly and the full ones come first, it last, with what it held
//   m2  an empty one out and in again is empty; the run-dry gun's fresh one is full; the last rounds make a short one
//   m3  loaded + spare never changes: 200000 random steps of hands (out, in, belly, put back, dropped, knocked out, the button's drop) and shots on a
//       stand-in for the game's two counts, as ammo.cpp's Eject and Insert write them; each count in range
//   m4  the game's own doings: rounds given (a crate, a script), a new life, rounds taken away: the part-used ones forgotten or trimmed, never more in
//       them than the spare count has
//   m5  the word off, on in mid carry, off in mid carry: as before it
//   c1  the handle eased back: a round shown from 5 mm to home, drawn back with it, none with the chamber empty; a line at home only for a check, not
//       for a full draw
//   c2  the round's bone: the cartridge's middle lands at its place on the gun, turned with it, never further back than 4.5 cm; the rows' runs inside
//       their draws, each of whole triangles
//   c3  the rows against the game's meshes (build\mesh_*, where this folder or the main one has them; SKIP elsewhere): each run one cartridge, 7 to 15 mm
//       across and 4 to 8 cm long, its middle the row's, the colour's and the depth's the same points
//   f1  B tapped: one key a tap, let go within half a second; B held 0.7 s (the claymore) or 1.5 s (the pause menu) none
//   f2  its refusals, each by its reason; one mode only; a gun not in the table sent; a press begun with the word off none
//   f3  the modes' table: each gun's name one of the guns' table's (recoilguns.h), once
//   w1  weapon.txt's words: read alone, their values, each its default again without its line; the test's taps half a second apart
//   w2  the wiring as the sources have it (SKIP for sources not here): the words first in the reader's loop and reset without a file, the hands' events
//       before the magazine goes home, the key's release in ReleaseAll, nothing on by default
// Usage: gundetailtest   (from the project's folder; the exit code is the number of failed checks)

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <random>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "../src/chamberround.h"
#include "../src/fireselect.h"
#include "../src/gundetail.h"
#include "../src/log.h"
#include "../src/magrounds.h"
#include "../src/recoilguns.h"

std::vector<std::string> g_lines;
namespace logx {
void Write(const char* fmt, ...) {
    char text[1024];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    g_lines.push_back(text);
}
}  // namespace logx

namespace {

int g_failed = 0, g_counted = 0, g_skipped = 0;

void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-4s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted;
    g_failed += !pass;
}

void Skip(const char* id, const char* what, const char* why) {
    std::printf("%-4s %-5s %s | %s\n", id, "SKIP", what, why);
    ++g_skipped;
}

std::string ReadAll(const std::string& path) {
    std::string text;
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "rb") != 0 || !f)
        return text;
    std::vector<char> buffer(65536);
    for (size_t n; (n = std::fread(buffer.data(), 1, buffer.size(), f)) > 0;)
        text.append(buffer.data(), n);
    std::fclose(f);
    return text;
}

std::string Source(const char* path) {
    std::string out;
    for (const char c : ReadAll(path))
        if (c != '\r')
            out += c;
    return out;
}

// A gun as ammo.cpp keeps it: the mod's count (the round the gun keeps with it), the spare ones; Eject and Insert its writes, MagHand its hand's events.
struct Gun {
    int loaded = 31, spare = 120, capacity = 30;
    bool on = true, magIn = true;
    magrounds::Belt belt;
    magrounds::InHand hand;
    int outRounds = 0;
    bool holding = false;  // a magazine in the hand

    int Total() const { return loaded + spare; }
    void Eject() {
        const int kept = loaded >= 1 || spare >= 1 ? 1 : 0;  // (pickrules::StaysAtEject)
        outRounds = std::max(0, loaded - kept);
        spare += loaded - kept;
        loaded = kept;
        belt.spareSeen = spare;
        magIn = false;
    }
    void Insert() {
        int take = std::min(capacity, spare);
        if (on)
            take = magrounds::Seat(belt, hand, 1, spare, capacity);
        loaded += take;
        spare -= take;
        belt.spareSeen = spare;
        magIn = true;
        holding = false;
    }
    void PullOut() {
        Eject();
        if (on)
            hand = {1, outRounds};
        holding = true;
    }
    void TakeOne() {
        if (on)
            hand = {1, magrounds::Take(belt, spare, capacity).rounds};
        holding = true;
    }
    bool PutBack() {
        const bool kept = on && magrounds::PutBack(belt, spare, capacity, magrounds::RoundsOf(hand, 1));
        hand = {};
        holding = false;
        return kept;
    }
    void Gone() {
        hand = {};
        holding = false;
    }
    magrounds::Seen Look() { return on ? magrounds::See(belt, spare, std::max(0, magrounds::RoundsOf(hand, 1))) : magrounds::Seen::kNone; }
};

void Magazines() {
    {
        Gun g;
        g.loaded = 13;  // twelve in the magazine and the one the gun keeps
        const int total = g.Total();
        g.PullOut();
        g.Look();
        const int out = g.hand.rounds, chamber = g.loaded;
        g.Insert();
        const bool same = out == 12 && chamber == 1 && g.loaded == 13 && g.Total() == total;
        g.PullOut();
        const bool kept = g.PutBack();
        g.Look();
        int full = 0;
        while (full < 10) {  // taken in turn, each one's rounds gone from the spare ones (fired)
            g.TakeOne();
            if (g.hand.rounds != 30)
                break;
            ++full;
            g.Gone();
            g.spare -= 30, g.belt.spareSeen = g.spare;
        }
        Report("m1", "a half magazine keeps its rounds: out and in, 12; at the belly it comes after the full ones, with its 12",
               same && kept && full == 4 && g.hand.rounds == 12 && g.belt.partials == 0, "out with %d, back in the same; %d full ones first, then one of %d", out, full,
               g.hand.rounds);
    }
    {
        Gun g;
        g.loaded = 1;
        g.PullOut();
        const int empty = g.hand.rounds;
        g.Insert();
        const int backIn = g.loaded;
        g.PullOut();
        const bool kept = g.PutBack();
        g.TakeOne();
        const int fresh = g.hand.rounds;
        g.Insert();
        const int full = g.loaded;
        g.Eject();
        g.spare = 7, g.belt.spareSeen = 7;
        g.TakeOne();
        const int last = g.hand.rounds;
        g.Insert();
        Report("m2", "an empty one stays empty and isn't kept; a fresh one full; the last rounds a short one",
               empty == 0 && backIn == 1 && !kept && fresh == 30 && full == 31 && last == 7 && g.loaded == 8 && g.spare == 0,
               "%d in the empty one, %d loaded with it in; %d fresh, %d loaded; the last %d", empty, backIn, fresh, full, last);
    }
    {
        std::mt19937 rng(20261221);
        int bad = 0, worst = 0, steps = 0, halves = 0;
        for (int run = 0; run < 200; ++run) {
            Gun g;
            g.capacity = 5 + static_cast<int>(rng() % 60);
            g.loaded = 1 + static_cast<int>(rng() % (g.capacity + 1));
            g.spare = static_cast<int>(rng() % 900);
            for (int i = 0; i < 1000; ++i, ++steps) {
                if (g.spare < 40 && !g.holding) {  // (a crate)
                    g.spare += 400;
                    g.Look();
                }
                const int before = g.Total();
                int fired = 0;
                switch (rng() % 8) {
                case 0:
                    if (g.magIn && !g.holding)
                        g.PullOut();
                    break;
                case 1:
                    if (!g.holding && g.spare > 0)
                        g.TakeOne();
                    break;
                case 2:
                    if (g.holding && !g.magIn) {
                        halves += g.hand.rounds > 0 && g.hand.rounds < g.capacity;
                        g.Insert();
                    }
                    break;
                case 3:
                    if (g.holding)
                        g.PutBack();
                    break;
                case 4:
                    if (g.holding && rng() % 4 == 0)
                        g.Gone();
                    break;
                case 5:  // knocked out by the fresh one, and that one home
                    if (g.holding && g.magIn) {
                        g.Eject();
                        g.Insert();
                    }
                    break;
                case 6:  // the button
                    if (g.magIn && rng() % 4 == 0)
                        g.Eject();
                    break;
                default:
                    fired = rng() % 2 ? 0 : std::min<int>(rng() % 12, std::max(0, g.loaded - 1));
                    g.loaded -= g.magIn ? fired : (fired = 0);
                    break;
                }
                g.Look();
                const int held = g.holding ? std::max(0, g.hand.rounds) : 0;
                bad += g.Total() != before - fired || g.loaded < 0 || g.spare < 0 || g.loaded > g.capacity + 1 || magrounds::InPartials(g.belt) + held > g.spare;
                worst = std::max(worst, g.belt.partials);
            }
        }
        Report("m3", "loaded + spare the same after every step but for the shots, each in range, never more at the belly and in the hand than there is",
               bad == 0 && halves > 500 && worst >= 5 && worst <= magrounds::kMostPartials, "%d steps, %d wrong; %d part-used ones pushed home, %d at the belly at most", steps, bad,
               halves, worst);
    }
    {
        const auto withHalves = [] {
            Gun g;
            for (int i = 0; i < 3; ++i) {
                g.loaded = 11 + i * 5;  // 10, 15 and 20 in them
                g.PullOut();
                g.PutBack();
                g.TakeOne();
                g.Insert();
            }
            g.Look();
            return g;
        };
        Gun crate = withHalves(), taken = withHalves(), held = withHalves();
        const int had = crate.belt.partials, in = magrounds::InPartials(crate.belt);
        crate.spare += 90;
        const bool given = crate.Look() == magrounds::Seen::kGiven && crate.belt.partials == 0;
        crate.TakeOne();
        taken.spare = 25;
        const bool fewer = taken.Look() == magrounds::Seen::kFewer && taken.belt.partials == 1 && taken.belt.partial[0] == 20;
        held.TakeOne();  // 30 in the hand; then the spare count falls to 32
        held.spare = 32;
        held.Look();
        const bool room = magrounds::InPartials(held.belt) + held.hand.rounds <= 32;
        held.loaded = 1;
        held.spare = 10;  // (fewer than the hand's own: it can't bring more than there is)
        held.Insert();
        magrounds::Belt odd;
        const magrounds::Taken none = magrounds::Take(odd, 0, 30);
        Report("m4", "rounds given: full ones again; taken away: the emptiest go; never more home than the spare count has",
               had == 3 && in == 45 && given && crate.hand.rounds == 30 && fewer && room && held.spare == 0 && held.loaded == 11 && none.rounds == 0,
               "%d part-used with %d; after a crate %d in the next; 25 left: %d kept with %d; the hand's 30 with 10 left: %d loaded, %d spare", had, in, crate.hand.rounds,
               taken.belt.partials, magrounds::InPartials(taken.belt), held.loaded, held.spare);
    }
    {
        Gun off;
        off.on = false;
        off.loaded = 13;
        off.PullOut();
        off.Insert();
        Gun late;
        late.on = false;
        late.loaded = 13;
        late.PullOut();
        late.on = true;  // on with one in the hand: its rounds not known, one from the belly
        late.Insert();
        Gun early;
        early.loaded = 13;
        early.PullOut();
        early.on = false;
        early.Insert();
        Report("m5", "off: a magazine in is as full as the spare ones make it; on or off in mid carry the same", off.loaded == 31 && late.loaded == 31 && early.loaded == 31,
               "%d, %d, %d loaded", off.loaded, late.loaded, early.loaded);
    }
}

// ---- the chamber ----

const char* DumpFolder() {
    static const char* const kPlaces[] = {"build\\", "..\\..\\..\\build\\"};
    for (const char* p : kPlaces)
        if (GetFileAttributesA((std::string(p) + "mesh_16188_0_ib.bin").c_str()) != INVALID_FILE_ATTRIBUTES)
            return p;
    return nullptr;
}

float Half(uint16_t h) {
    const int e = (h >> 10) & 31, m = h & 1023;
    const float v = e == 0 ? std::ldexp(static_cast<float>(m), -24) : std::ldexp(static_cast<float>(m + 1024), e - 25);
    return h & 0x8000 ? -v : v;
}

using P3 = std::tuple<float, float, float>;

void Chamber() {
    {
        chamberround::Ease s;
        int shown = 0, lets = 0, wrong = 0;
        float saidMost = 0.0f;
        const auto run = [&](float to, bool chambered, bool on) {
            shown = lets = 0;
            for (int i = 0; i <= 40; ++i) {
                const float back = to * (i <= 20 ? i / 20.0f : (40 - i) / 20.0f);
                const chamberround::Eased e = chamberround::Step(s, back, 0.045f, chambered, on);
                shown += e.shown;
                wrong += e.shown && (e.back != back || back <= chamberround::kHome);
                if (e.let)
                    ++lets, saidMost = e.most;
            }
        };
        run(0.02f, true, true);
        const bool eased = shown > 20 && lets == 1 && std::fabs(saidMost - 0.02f) < 1e-6f;
        const int easedShown = shown;
        run(0.02f, false, true);
        const bool dry = shown == 0 && lets == 1;
        run(0.07f, true, true);
        const bool full = shown > 25 && lets == 0;
        run(0.004f, true, true);
        const bool touch = shown == 0 && lets == 0;
        run(0.02f, true, false);
        const bool off = shown == 0 && lets == 0;
        Report("c1", "the handle eased 20 mm: a round till it's home, one line; none with the chamber empty; a full draw no check; 4 mm nothing; off nothing",
               eased && dry && full && touch && off && !wrong && chamberround::Chambered(1, false) && !chamberround::Chambered(1, true) && !chamberround::Chambered(0, false),
               "%d of 41 frames shown, let go at %.0f mm; %d wrong", easedShown, saidMost * 1000.0f, wrong);
    }
    {
        int bad = 0, rows = 0;
        float farthest = 0.0f;
        const float gun[12] = {0, 0, 1, 5.0f, 0, 1, 0, 1.5f, -1, 0, 0, -3.0f};  // (turned a quarter)
        for (const chamberround::Row& r : chamberround::kRows) {
            ++rows;
            const float test[3] = {0.001f, 0.002f, 0.003f};
            for (const float back : {0.0f, 0.02f, 0.2f}) {
                float bone[12];
                chamberround::Bone(r, gun, back, test, bone);
                const float at[3] = {r.port[0] + r.place[0] + test[0], r.port[1] + r.place[1] + test[1],
                                     r.port[2] + r.place[2] + test[2] - std::fmin(back, chamberround::kMostBack)};
                for (int i = 0; i < 3; ++i) {
                    const float got = bone[i * 4] * r.middle[0] + bone[i * 4 + 1] * r.middle[1] + bone[i * 4 + 2] * r.middle[2] + bone[i * 4 + 3];
                    const float want = gun[i * 4] * at[0] + gun[i * 4 + 1] * at[1] + gun[i * 4 + 2] * at[2] + gun[i * 4 + 3];
                    farthest = std::fmax(farthest, std::fabs(got - want));
                }
            }
            const chamberround::Part colour = chamberround::PartOf(r, r.roundsCount, r.roundsStart), depth = chamberround::PartOf(r, r.depthCount, r.depthStart);
            const chamberround::Part other = chamberround::PartOf(r, r.roundsCount + 3, r.roundsStart);
            bad += colour.count != r.count || depth.count != r.count || other.count || colour.start < r.roundsStart ||
                   colour.start + colour.count > r.roundsStart + r.roundsCount || depth.start < r.depthStart || depth.start + depth.count > r.depthStart + r.depthCount ||
                   r.count % 3 || r.first % 3 || r.depthFirst % 3 || colour.bone != r.bone || depth.bone != r.depthBone || chamberround::Of(r.shape) != &r;
        }
        // Drawn where the port is a hole, and wherever the test's own offset asks for it.
        int open = 0;
        const float none[3] = {}, some[3] = {0.0f, 0.0f, 0.001f};
        for (const chamberround::Row& r : chamberround::kRows) {
            open += r.open;
            bad += chamberround::Seen(r, none) != r.open || chamberround::Seen(r, nullptr) != r.open || !chamberround::Seen(r, some);
        }
        bad += open != 7;
        Report("c2", "the round's middle at its place on the gun, turned with it, 4.5 cm back at most; the runs inside their draws",
               !bad && farthest < 1e-5f && !chamberround::Of("g3a3") && !chamberround::Of(nullptr), "%d rows, %d wrong, %.6f m off at most", rows, bad, farthest);
    }
    const char* build = DumpFolder();
    if (!build) {
        Skip("c3", "the rows against the game's meshes", "no mesh dumps here");
        return;
    }
    // One dump of a gun has its whole index and vertex buffers: the colour pass's vertices (48 bytes each) first, the depth pass's (16 bytes) at the end.
    // The rounds' own vertices are found by their points in the depth run.
    int rows = 0, bad = 0, missing = 0;
    std::string missed;
    for (const chamberround::Row& r : chamberround::kRows) {
        std::string ib, vb;
        WIN32_FIND_DATAA found;
        for (const char* in : {"mesh_*_ib.bin", "gun_ib.bin", "gamemesh\\f2000_1p_mesh\\mesh_*_ib.bin",
                               "worktree_leftovers_1217\\asvalmag-1209\\build\\dumps\\mesh_*_ib.bin"}) {
            const std::string mask = std::string(build) + in, folder = mask.substr(0, mask.rfind('\\') + 1);
            const HANDLE h = FindFirstFileA(mask.c_str(), &found);
            if (h == INVALID_HANDLE_VALUE)
                continue;
            do {
                if (ib.empty() && found.nFileSizeLow == r.depthCount * 4) {
                    const std::string name = folder + found.cFileName;
                    ib = ReadAll(name);
                    vb = ReadAll(name.substr(0, name.size() - 6) + "vb0.bin");
                }
            } while (FindNextFileA(h, &found));
            FindClose(h);
        }
        if (ib.size() != r.depthCount * 4 || vb.empty()) {
            ++missing;
            missed += std::string(" ") + r.shape;
            continue;
        }
        ++rows;
        const auto* index = reinterpret_cast<const uint16_t*>(ib.data());
        const auto at = [&](size_t offset) {
            const auto* p = reinterpret_cast<const uint16_t*>(vb.data() + offset);
            return P3{Half(p[0]), Half(p[1]), Half(p[2])};
        };
        const unsigned depthVerts = *std::max_element(index + r.depthStart, index + r.depthStart + r.depthCount) + 1u;
        const size_t depthAt = vb.size() - depthVerts * 16;
        std::vector<P3> depth;
        for (unsigned i = 0; i < r.count; ++i)
            depth.push_back(at(depthAt + index[r.depthStart + r.depthFirst + i] * 16));
        float lo[3] = {9, 9, 9}, hi[3] = {-9, -9, -9};
        for (const P3& p : depth) {
            const float v[3] = {std::get<0>(p), std::get<1>(p), std::get<2>(p)};
            for (int k = 0; k < 3; ++k)
                lo[k] = std::fmin(lo[k], v[k]), hi[k] = std::fmax(hi[k], v[k]);
        }
        float off = 0.0f;
        for (int k = 0; k < 3; ++k)
            off = std::fmax(off, std::fabs((lo[k] + hi[k]) / 2 - r.middle[k]));
        const std::set<P3> points(depth.begin(), depth.end());
        bool colour = false;
        for (size_t o = 0; o < depthAt && !colour; o += 48) {
            colour = true;
            std::set<P3> own;
            for (unsigned i = 0; i < r.count && colour; ++i) {
                const size_t v = o + index[r.roundsStart + r.first + i] * 48u;
                colour = v + 48 <= depthAt && points.count(at(v));
                if (colour)
                    own.insert(at(v));
            }
            colour = colour && own == points;
        }
        // The bore: the middle of the barrel's front end, the last 6 mm of the body's own vertices (its bone the one most have; less and
        // the F2000's is one prong of its flash hider, more and the AS Val's has its front sight; the AN-94's brake is a draw
        // of its own and its mesh ends in the barrel's lug, 1.5 mm off the barrel's middle).
        int onBone[256] = {}, body = 0;
        for (unsigned v = 0; v < depthVerts; ++v)
            ++onBone[static_cast<uint8_t>(vb[depthAt + v * 16 + 8])];
        for (int k = 0; k < 256; ++k)
            body = onBone[k] > onBone[body] ? k : body;
        float front = -9.0f, from[2] = {9, 9}, to[2] = {-9, -9};
        for (const float back : {0.0f, 0.006f})  // (its foremost first, then what is within 6 mm of it)
            for (unsigned v = 0; v < depthVerts; ++v) {
                if (static_cast<uint8_t>(vb[depthAt + v * 16 + 8]) != body)
                    continue;
                const P3 p = at(depthAt + v * 16);
                if (back == 0.0f)
                    front = std::fmax(front, std::get<2>(p));
                else if (std::get<2>(p) > front - back)
                    from[0] = std::fmin(from[0], std::get<0>(p)), to[0] = std::fmax(to[0], std::get<0>(p)), from[1] = std::fmin(from[1], std::get<1>(p)),
                    to[1] = std::fmax(to[1], std::get<1>(p));
            }
        const float aside = std::hypot((from[0] + to[0]) / 2 - r.port[0] - r.place[0], (from[1] + to[1]) / 2 - r.port[1] - r.place[1]);
        const float across = hi[0] - lo[0], tall = hi[1] - lo[1], length = hi[2] - lo[2];
        const bool ok = colour && off < 0.0002f && across > 0.007f && across < 0.0145f && tall > 0.007f && tall < 0.016f && length > 0.04f && length < 0.08f && aside < 0.0045f;
        bad += !ok;
        std::printf("     %-7s %s: %.1f by %.1f mm, %.1f long, its middle %.2f mm off the row's, the colour's run %s; in the port %.1f mm off the bore's line\n", r.shape, ok ? "one cartridge" : "WRONG",
                    across * 1000.0f, tall * 1000.0f, length * 1000.0f, off * 1000.0f, colour ? "the same points" : "not found", aside * 1000.0f);
    }
    Report("c3", "the rows' runs in the game's meshes: one cartridge each, the same in both passes, its middle the row's; in the port on the bore's line", rows > 0 && bad == 0,
           "%d rows checked, %d wrong; %d without a dump%s", rows, bad, missing, missed.c_str());
}

// ---- the fire selector ----

void Selector() {
    using namespace fireselect;
    const auto press = [](State& s, unsigned long long ms, In in) {
        int keys = 0, taps = 0;
        Why why = Why::kNone;
        for (unsigned long long t = 0; t <= ms + 40; t += 14) {
            in.nowMs = 1000 + t;
            in.b = t < ms;
            const Out o = Step(s, in);
            keys += o.press, taps += o.tap;
            if (o.tap)
                why = o.why;
        }
        return std::tuple<int, int, Why>{keys, taps, why};
    };
    In good;
    good.on = good.gunInHand = true;
    good.modes = kAuto | kSingle;
    {
        State s;
        const int keys = std::get<0>(press(s, 120, good)), held7 = std::get<1>(press(s, 760, good)), held15 = std::get<1>(press(s, 1600, good)),
                  again = std::get<0>(press(s, 200, good));
        State off;
        In o = good;
        o.on = false;
        const int none = std::get<1>(press(off, 120, o));
        Report("f1", "B tapped: one key; held 0.76 s or 1.6 s none; tapped again one; off none", keys == 1 && !held7 && !held15 && again == 1 && !none, "%d, %d, %d, %d, off %d", keys,
               held7, held15, again, none);
    }
    {
        int right = 0;
        const auto refused = [&](void (*change)(In&), Why want) {
            State s;
            In in = good;
            change(in);
            const auto [keys, taps, why] = press(s, 120, in);
            right += !keys && taps == 1 && why == want && *WhyWord(want);
        };
        refused([](In& i) { i.slotKeys = true; }, Why::kSlotKeys);
        refused([](In& i) { i.scripted = true; }, Why::kScripted);
        refused([](In& i) { i.fight = true; }, Why::kFight);
        refused([](In& i) { i.busy = true; }, Why::kBusy);
        refused([](In& i) { i.gunInHand = false; }, Why::kNoGun);
        refused([](In& i) { i.modes = kSingle; }, Why::kOneMode);
        State s;
        In unknown = good;
        unknown.modes = 0;
        const int sent = std::get<0>(press(s, 120, unknown));
        // Pressed with the word off, let go with it on: no tap. Everything let go from outside in mid press: no tap.
        State mid;
        In in = good;
        in.nowMs = 1000, in.b = true, in.on = false;
        Step(mid, in);
        in.nowMs = 1100, in.b = false, in.on = true;
        const bool late = Step(mid, in).tap;
        in.nowMs = 2000, in.b = true;
        Step(mid, in);
        Stop(mid);
        in.nowMs = 2100, in.b = false;
        const bool stopped = Step(mid, in).tap;
        in.nowMs = 3000, in.tapNow = true;
        const Out test = Step(mid, in);
        Report("f2", "each refusal by its reason; a gun not in the table sent; no tap begun with the word off or cut off; a test's tap as B's",
               right == 6 && sent == 1 && !late && !stopped && test.press, "%d of 6, %d sent", right, sent);
    }
    {
        int unknown = 0, twice = 0, multi = 0;
        std::set<std::string> seen;
        for (const Modes& m : kModes) {
            unknown += recoilguns::ByName(m.gun) == nullptr;
            twice += !seen.insert(m.gun).second;
            multi += !OneMode(m.modes);
        }
        int without = 0;
        std::string names;
        for (const recoilguns::Row& r : recoilguns::kRows)
            if (!ModesOf(r.name))
                ++without, names += std::string(" ") + r.name + ",";
        char text[80];
        Report("f3", "the modes' guns are the guns' table's, once each",
               !unknown && !twice && multi == 22 && std::string(fireselect::Words(ModesOf("AN-94"), text, sizeof(text))) == "auto, single, 2-round burst",
               "%d rows, %d with more than one mode, %d unknown, %d twice; %d of the table's without a row (sent all the same):%s", static_cast<int>(std::size(kModes)), multi,
               unknown, twice, without, names.c_str());
    }
}

// ---- the words ----

void Words() {
    const auto read = [](std::vector<const char*> lines) {
        gundetail::BeginWords();
        int taken = 0;
        for (const char* l : lines)
            taken += gundetail::WeaponLine(l);
        gundetail::EndWords();
        return taken;
    };
    read({"fireselect 0"});
    const bool none = !gundetail::FireSelect();
    read({});
    const bool before = !gundetail::MagRounds() && !gundetail::ChamberCheck() && gundetail::FireSelect() && none;  // (the fire mode by a tap of B on with no line since 2026-12-23)
    const int taken = read({"magrounds 1", "chambercheck 1", "fireselect", "chambertest 20", "chamberplace 1 -2 3.5", "fireselecttest 2"});
    const bool on = taken == 6 && gundetail::MagRounds() && gundetail::ChamberCheck() && gundetail::FireSelect() && std::fabs(gundetail::TestBack() - 0.02f) < 1e-6f;
    const bool first = gundetail::TakeSelectTap(10000), soon = gundetail::TakeSelectTap(10300), second = gundetail::TakeSelectTap(10500), third = gundetail::TakeSelectTap(20000);
    const bool taps = first && !soon && second && !third;
    const int others = read({"magbase 1", "chamber 1", "mymagrounds 1", "fireselector 1", "slotkeys 1", "sound magrounds_x"});
    // What skin.cpp is told: an eased handle's round where the test moved it; an empty magazine without rounds.
    read({"magrounds 1", "chambercheck 1", "chamberplace 1 -2 3.5"});
    gundetail::Frame f;
    f.shape = f.name = "an94";
    f.counted = true, f.loaded = 20, f.back = 0.015f;
    gundetail::Step(f);
    float back = 0.0f, moved[3] = {};
    const bool shown = gundetail::RoundInPort(back, moved) && back == 0.015f && std::fabs(moved[1] + 0.002f) < 1e-6f && !gundetail::NoRounds(true) && !gundetail::NoRounds(false);
    f.back = 0.0f, f.loaded = 1;
    const size_t lines = g_lines.size();
    gundetail::Step(f);
    const bool home = !gundetail::RoundInPort(back, moved) && gundetail::NoRounds(false) && gundetail::NoRounds(true) && g_lines.size() == lines + 1;
    f.handRounds = 30;
    gundetail::Step(f);
    const bool fresh = !gundetail::NoRounds(true) && gundetail::NoRounds(false);
    f.magOut = true, f.handRounds = 0;
    gundetail::Step(f);
    const bool empty = gundetail::NoRounds(true) && !gundetail::NoRounds(false);
    read({});
    gundetail::Step(f);
    const bool off = !gundetail::MagRounds() && !gundetail::ChamberCheck() && gundetail::FireSelect() && gundetail::TestBack() == 0.0f && !gundetail::NoRounds(true) &&
                     !gundetail::RoundInPort(back, moved);
    Report("w1", "the words: off without a line (the fire mode on), on with it, off again without; other words left alone; what the drawing is told",
           before && on && taps && others == 0 && shown && home && fresh && empty && off, "%d taken, %d of others'; %d%d%d%d%d%d%d%d", taken, others, before, on, taps, shown, home,
           fresh, empty, off);
    for (const std::string& l : g_lines)
        std::printf("     %s\n", l.c_str());
}

void Wiring() {
    const std::string skin = Source("src\\skin.cpp"), hands = Source("src\\hands.cpp"), ammo = Source("src\\ammo.cpp"), input = Source("src\\input.cpp");
    if (skin.empty() || hands.empty() || ammo.empty() || input.empty()) {
        Skip("w2", "the wiring as the sources have it", "no sources here");
        return;
    }
    const auto after = [](const std::string& s, const char* a, const char* b, size_t within) {
        const size_t i = s.find(a), j = i == std::string::npos ? i : s.find(b, i);
        return j != std::string::npos && j - i < within;
    };
    const bool reader = after(skin, "gundetail::BeginWords();\n", "\n    for (char* line = text;", 20000) &&  // (the other words' readers between them)
                        after(skin, "\n    for (char* line = text;", "if (gundetail::WeaponLine(line))", 40000) &&
                        after(skin, "if (gundetail::WeaponLine(line))", "gundetail::EndWords();", 400000) &&
                        after(skin, "if (!GetFileAttributesExW(path, GetFileExInfoStandard, &info)) {", "gundetail::BeginWords(), gundetail::EndWords();", 20000);
    const bool pouch = after(hands, "ammo::MagHand(magazine.took", "if (magazine.seated)", 6000), held = after(hands, "ammo::MagHand(heldMag.took", "if (heldMag.seated)", 6000);
    const bool flick = after(hands, "if (heldMag.flicked)", "ammo::MagHand(heldMag.took", 600);
    const bool step = after(hands, "t.heldLeverBack = magGun", "StepGunDetails(magGun, t.heldLeverBack);", 8000);  // (other guns' steps may stand between them)
    const bool count = after(ammo, "g_guns.clear();", "g_magInHand = magrounds::InHand{};", 80) &&
                       after(ammo, "the game reloaded by itself: %d rounds loaded", "magrounds::Forget(gun.belt);", 500) &&
                       after(ammo, "gun.belt.spareSeen = spare;", "WriteInt(firing + kSpare, spare);", 60);
    const bool key = after(input, "void ReleaseAll(", "FireSelectUp(!GameHasFocus())", 9000) &&
                     after(input, "SlotKeysStep(down);\n", "FireSelectStep(down, mountseat::Quiet(mountgun::kWeaponKeys), false)", 4000);
    const bool off = !magrounds::kOnByDefault && !chamberround::kOnByDefault && fireselect::kOnByDefault;  // (the fire mode by a tap of B on since 2026-12-23)
    Report("w2", "the wiring: the reader's words, the hands' events before the magazine goes home, the resets, the key's release; the fire mode on by default, the other two off",
           reader && pouch && held && flick && step && count && key && off, "%d%d%d%d%d%d%d%d", reader, pouch, held, flick, step, count, key, off);
}

}  // namespace

int main() {
    Magazines();
    Chamber();
    Selector();
    Words();
    Wiring();
    std::printf("%d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed;
}
