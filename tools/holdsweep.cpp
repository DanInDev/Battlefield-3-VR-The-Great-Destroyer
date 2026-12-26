// holdsweep: every fitted hand (src/magposes/*.h, sidelever.h's hooks) measured against what it holds and everything else of the gun that's drawn round it,
// at every place it's drawn at, by the exact skin both ways (holdsweep/check.h), on each real hand the game has for it: the Marines' gloves, Dima's hands
// and Blackburn's bare ones, the left and the right (the right's own skin, not the left's mirrored: up to 5 mm apart); and, with out=, one of them moved and
// turned on what it holds and its fingers bent by the least that makes it clean (holdsweep/fit.h), written as the same kind of header, its pictures beside it.
//
//   holdsweep <rows file> sweep <table out> [only=<start of an id, or =<the whole of it>>,...] [key=value ...]     tools/holdsweep/rows.txt: a line a hold
//   holdsweep <rows file> <id> [key=value ...]                          one of them: measured, its sets listed; out=<header> fits it
//   holdsweep <build> <header> <Name> <pull max mm> <pull step mm> <count> <start> <frame> <part bone> [key=value ...]     a line's own words
//   pose=<27 numbers>: the table with those joints and that place laid on it (write=<header> keeps it); stop=pics: only its pictures
//   pads=yes: how each finger lies on the part at rest, a line a finger, and nothing else (holdsweep/pads.h)
//   mix=<header>,<name>,<share>: its fingers so far over to that table's (src/magclose.h: a carrying hand on its way)
//   clear=<mm>,<y>,<z>: only with that point of the part at least so far off its seat (src/magclose.h: the MP7's carrying hand, another one than its seating one)
// (VCHECK_ADD=, _PART=, _PARTAT=, _ALSO=, _TURN=, _MOVE=, _SLIDE=, _HOLD=, _FINGERS= among the words, or in the environment; holdsweep/gun.h has rest=,
// hide=, carry=, way=, turns=, slides=. mirror=<x>: the right hand too, its hold the left's mirrored about that plane; side=right: a right hand alone, on
// the gun mirrored about its middle, as the right levers' tables are kept. hands=marine,dima,bare: those alone. opens=<x>: a front hand, its fingers opened for a light
// grip as well, by so much of what handpose::FittedBend has. gloves=, dimas=: their folders.)
#include <cstdio>
#include <set>
#include <sstream>
#include <windows.h>

#include "holdsweep/check.h"
#include "holdsweep/draw.h"
#include "holdsweep/fit.h"
#include "holdsweep/grids.h"
#include "holdsweep/gun.h"
#include "holdsweep/hand.h"
#include "holdsweep/mix.h"
#include "holdsweep/pads.h"
#include "holdsweep/write.h"
#include "m1014rows.h"
#include "sidelever.h"

static int SetNamed(const std::string& name) {
    for (int s = 0; s < kSets; ++s)
        if (name == kSetName[s])
            return s;
    return -1;
}
static int FingerNamed(const std::string& name) {
    for (int f = 0; f < 5; ++f)
        if (name == kFingerName[f])
            return f;
    return -1;
}
static void SayParams(const Params& p) {
    const double* v = p.v.data();
    std::printf("moved %.1f %.1f %.1f mm, turned %.1f %.1f %.1f; thumb base %.1f swung %.1f rolled %.1f, %.1f %.1f;", v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], v[8], v[9], v[10]);
    for (int f = 1; f < 5; ++f)
        std::printf(" %s %.1f %.1f %.1f (%.1f)", kFingerName[f], v[11 + (f - 1) * 4], v[12 + (f - 1) * 4], v[13 + (f - 1) * 4], v[14 + (f - 1) * 4]);
    std::printf("\n");
}
static void SayTerm(const Term& t) {
    std::printf("  cost %.2f: in %.2f touch %.2f cover %.2f palm/tip %.2f close %.2f bends %.2f limits %.2f fingers apart %.2f\n", t.total, t.in, t.touch, t.cover, t.palm, t.close, t.bends,
                t.limits, t.pair);
}

// How far the fingers are into each other, by their parts (mm): the glove as made, the table, now, and what's let.
static void SayPairs(const Fitter& f, const Params& now) {
    for (size_t w = 0; w < f.hands.size(); ++w) {
        Mats made, own, at;
        for (auto& m : made.m)
            std::memcpy(m, kIdentity, 48);
        f.MatsAt(Params{}, own), f.MatsAt(now, at);
        Fitter::Pair p[3][kGroups][kGroups];
        Fitter::PairsOf(f.hand[w], made.m, p[0]), Fitter::PairsOf(f.hand[w], own.m, p[1]), Fitter::PairsOf(f.hand[w], at.m, p[2]);
        std::printf("%s's fingers into each other (mm: as made / the table / now / let):", f.hands[w]->name.c_str());
        for (int a = 0; a < kGroups - 1; ++a)
            for (int b = a + 1; b < kGroups; ++b) {
                const float most = std::max({p[0][a][b].into, p[1][a][b].into, p[2][a][b].into});
                if (most < 0.0005f)
                    continue;
                char names[2][16];
                for (int k = 0; k < 2; ++k) {
                    const int g = k ? b : a;
                    if (g == 15)
                        std::snprintf(names[k], 16, "palm");
                    else
                        std::snprintf(names[k], 16, "%s-%d", kFingerName[g / 3], g % 3 + 1);
                }
                std::printf(" %s %s %.1f/%.1f/%.1f/%.1f;", names[0], names[1], std::max(0.0f, p[0][a][b].into) * 1000.0f, std::max(0.0f, p[1][a][b].into) * 1000.0f, std::max(0.0f, p[2][a][b].into) * 1000.0f,
                            f.hand[w].apart[a][b] * 1000.0f);
            }
        std::printf("\n");
    }
}

// The fingers into each other by the project's own measure (magbase.h's FingersInto: each finger's skin in each other's, beyond the glove as made; the base
// grips are held to 1 mm by it): the Marines' left glove, the right one by the table mirrored, and Dima's hand if his fingers' skins are whole tubes.
struct Fists {
    struct One {
        std::string name;
        std::vector<meshdump::GloveVertex> v;
        magbase::FingerSkins skins;
        bool right = false;
    };
    std::vector<One> hands;
    struct Worst {
        float mm = 0.0f;  // beyond the glove as made
        int hand = -1, a = 0, b = 0, aPart = 0, bPart = 0;
        // (the skin of the web, two knuckles' or roots', folds into itself in any closed hand: 6 mm more; one finger's by another's knuckle: 2.5; two
        // neighbours' first or middle parts, side by side: 1)
        float Past() const {
            return mm - (aPart < 1 && bPart < 1 ? 6.0f : aPart < 1 || bPart < 1 ? 2.5f : a > 0 && b > 0 && aPart <= 2 && bPart <= 2 && std::abs(a - b) == 1 ? 1.0f : 0.0f);
        }
    };
    void Load(const std::string& gloves, const std::vector<const HandMesh*>& on) {
        for (const HandMesh* h : on) {
            One d;
            d.name = h->name;
            std::vector<int> tris;
            if (h->name == "marine-R") {  // (that measure's own loading of it, which knows its fingers' sides)
                d.right = true;
                if (!magbase::LoadRightGlove(gloves, d.v, tris))
                    d.v.clear();
            } else if (h->side == 0) {
                d.v = h->v, tris = h->tris;
            }
            if (d.v.empty() || !magbase::BuildSkins(d.v, tris, d.right, d.skins))
                d.skins.ok = false;
            hands.push_back(d);  // (one a hand, in their order; one it can't measure says nothing)
        }
    }
    // Every pair of fingers past least mm, the deepest first.
    std::vector<Worst> Measure(const float (*bones)[12], float least) const {
        std::vector<Worst> out;
        std::vector<magbase::Into> in(hands.size());
        ParallelFor(hands.size(), [&](size_t h) {
            if (!hands[h].skins.ok)
                return;
            std::vector<float> posed;
            magbase::PoseByTable(hands[h].v, hands[h].right, bones, posed);
            magbase::FingersInto(hands[h].skins, posed, in[h]);
        });
        for (size_t h = 0; h < hands.size(); ++h)
            for (int a = 0; a < 5; ++a)
                for (int b = 0; b < 5; ++b)
                    if (a != b && in[h].mm[a][b] > least && in[h].mm[a][b] >= in[h].mm[b][a]) {
                        const Worst x{in[h].mm[a][b], static_cast<int>(h), a, b, in[h].gPart[a][b], in[h].fPart[a][b]};
                        if (x.Past() > least)
                            out.push_back(x);
                    }
        std::sort(out.begin(), out.end(), [](const Worst& x, const Worst& y) { return x.Past() > y.Past(); });
        return out;
    }
    void Say(const std::vector<Worst>& w) const {
        std::printf("its fingers into each other, mm beyond the glove as made:");
        for (const Worst& x : w)
            std::printf(" %s %s (%s) and %s (%s) %.1f;", hands[static_cast<size_t>(x.hand)].name.c_str(), magbase::FingerName(x.a), magbase::PartName(x.aPart), magbase::FingerName(x.b),
                        magbase::PartName(x.bPart), x.mm);
        std::printf("%s\n", w.empty() ? " none past it" : "");
    }
};

struct Start {
    std::string name;
    Params p;
    unsigned seed = 1;
    float cost = 0.0f;
};

// A hand's bones and its place as a table keeps them: to five places, the place's own inverse (the hold) rounded and turned back.
static void Rounded(float bones[handpose::kBones][12], float place[12], float hold[12]) {
    for (int k = 0; k < handpose::kBones; ++k)
        for (int c = 0; c < 12; ++c)
            bones[k][c] = std::round(bones[k][c] * 1e5f) / 1e5f;
    InvertRigid(place, hold);
    for (int c = 0; c < 12; ++c)
        hold[c] = std::round(hold[c] * 1e5f) / 1e5f;
    InvertRigid(hold, place);
}

// A hook computed on its gun (sidelever.h, m1014rows.h): no header of its own to read.
struct Computed {
    const char* name;
    const float* hold;
    const float (*fingers)[12];
};
static const Computed kComputed[] = {
    {"an94-under", sidelever::kAn94Under.m, magposes::kBarLittleFingers},     {"rpk-over", sidelever::kRpkOver.m, magposes::kBarIndexFingers},
    {"rpk-under", sidelever::kRpkUnder.m, magposes::kBarLittleFingers},       {"aek971-over", sidelever::kAek971Over.m, magposes::kBarIndexFingers},
    {"aek971-under", sidelever::kAek971Under.m, magposes::kBarLittleFingers}, {"ak74-over", sidelever::kAk74Over.m, magposes::kBarIndexFingers},
    {"ak74-under", sidelever::kAk74Under.m, magposes::kBarLittleFingers},     {"aks74u-over", sidelever::kAks74uOver.m, magposes::kBarIndexFingers},
    {"aks74u-under", sidelever::kAks74uUnder.m, magposes::kBarLittleFingers}, {"ump45-over", sidelever::kUmp45Over.m, magposes::kBarLittleFingers},
    {"ump45-under", sidelever::kUmp45Under.m, magposes::kBarIndexFingers},    {"saiga12k-under", sidelever::kSaiga12kUnder.m, magposes::kBarLittleFingers},
    {"asval-over", sidelever::kAsValOver.m, magposes::kBarIndexFingers},      {"asval-under", sidelever::kAsValUnder.m, magposes::kBarLittleFingers},
    {"m1014-left-over", m1014rows::kLeftOver.m, magposes::kBarLittleFingers}, {"m1014-left-under", m1014rows::kLeftUnder.m, magposes::kBarIndexFingers},
    {"m1014-right-over", m1014rows::kRightOver.m, magposes::kBarIndexFingers}, {"m1014-right-under", m1014rows::kRightUnder.m, magposes::kBarLittleFingers},
};

// The six hands, loaded once.
struct AllHands {
    std::string gloves, dimas;
    HandMesh hand[kHands];
    bool there[kHands] = {};
    std::string missing;
    void Load(const std::string& g, const std::string& d) {
        gloves = g, dimas = d;
        for (int k = 0; k < kHands; ++k) {
            there[k] = LoadHandOf(gloves, dimas, k, hand[k]);
            if (!there[k])
                missing += (missing.empty() ? "" : ", ") + std::string(kHandName[k]);
        }
    }
};

// What the sweep keeps of one hold.
struct Swept {
    bool measured = false;
    std::string why;
    struct Hand {
        std::string name;
        float into = 0.0f, over = 0.0f;  // m: the deepest of its skin in the part or the gun, and of the part or the gun in it (its cuff apart)
        std::string intoWhat, overWhat;
        float cuff = 0.0f;
    };
    std::vector<Hand> hands;
    float most = 0.0f;
    size_t poses = 0;
};

static std::string SpotWhat(const Gun& g, const Spot& s) {
    return std::string(kWhat[s.what]) + (s.label >= 0 ? " (" + g.labels[static_cast<size_t>(s.label)] + ")" : "");
}

// vanilla="<its recording>|<from ms>|<to ms>": the game's own left hand on the part in its own reload, where it's steadiest on it in that stretch
// (tools/magfit.cpp's "vanilla", without closing its fingers); vanillaright=: a reload the game does with its right hand, mirrored across the gun's middle.
// The part is the row's bone (recbone=<n>: a spare one the reload brings), or a draw of its own (VCHECK_PART) recorded in the same frames.
static bool GamesHand(const Words& w, const std::vector<std::string>& pos, const Gun&, float* hold, float (*fingers)[12], std::string& what) {
    const bool right = w.Has("vanillaright");
    const std::vector<std::string> bits = SplitAt(w.Get(right ? "vanillaright" : "vanilla"), '|');
    if (bits.size() < 3)
        return what = "vanilla=<recording>|<from ms>|<to ms>", false;
    const int count = std::atoi(pos[5].c_str()), start = std::atoi(pos[6].c_str()), frame = std::atoi(pos[7].c_str()), from = std::atoi(bits[1].c_str()), to = std::atoi(bits[2].c_str());
    int partCount = count, partStart = start, part = std::atoi(pos[8].c_str());
    if (const char* own = Env("VCHECK_PART"))
        std::sscanf(own, "%d@%d %d", &partCount, &partStart, &part);
    const int recorded = w.Has("recbone") ? std::atoi(w.Get("recbone").c_str()) : part;
    const auto body = meshdump::ReadAll(pos[0] + "\\mesh_" + pos[5] + "_" + pos[6] + "_bones.bin"),
               held = meshdump::ReadAll(pos[0] + "\\mesh_" + std::to_string(partCount) + "_" + std::to_string(partStart) + "_bones.bin");
    if (body.size() < 48u * static_cast<size_t>(frame + 1) || held.size() < 48u * static_cast<size_t>(part + 1))
        return what = "no bones of the gun's dump", false;
    float seat[12], rest[12];
    InvertRigid(reinterpret_cast<const float*>(body.data()) + frame * 12, seat);
    Mul(seat, reinterpret_cast<const float*>(held.data()) + part * 12, seat);
    InvertRigid(seat, rest);
    struct Seen {
        int ms, frame, nth;
        std::vector<float> bones;
    };
    std::vector<Seen> bodies, parts, gloves;
    std::ifstream f(bits[0], std::ios::binary);
    if (!f)
        return what = "no recording " + bits[0], false;
    int head[8], at = -1, nth[3] = {};
    std::vector<float> bones;
    while (f.read(reinterpret_cast<char*>(head), 32)) {
        if (head[7] <= 0 || head[7] > 64)
            break;
        bones.resize(static_cast<size_t>(head[7]) * 12);
        if (!f.read(reinterpret_cast<char*>(bones.data()), head[7] * 48))
            break;
        if (head[1] != at)
            at = head[1], nth[0] = nth[1] = nth[2] = 0;
        const bool isBody = head[0] == count && head[3] == start, isPart = head[0] == partCount && head[3] == partStart, isGlove = head[0] == 13755 && head[3] == 15051;
        if (isBody)
            bodies.push_back({head[6], head[1], nth[0]++, bones});
        if (isPart)
            parts.push_back({head[6], head[1], nth[1]++, bones});
        if (isGlove)
            gloves.push_back({head[6], head[1], nth[2]++, bones});
    }
    struct Held {
        int ms;
        float hold[12], fingers[handpose::kBones][12];
    };
    std::vector<Held> all;
    size_t b = 0, g = 0;
    for (const Seen& p : parts) {
        while (b + 1 < bodies.size() && (bodies[b].frame < p.frame || (bodies[b].frame == p.frame && bodies[b].nth < p.nth)))
            ++b;
        while (g + 1 < gloves.size() && (gloves[g].frame < p.frame || (gloves[g].frame == p.frame && gloves[g].nth < p.nth)))
            ++g;
        if (p.ms < from || p.ms > to || gloves.empty() || gloves[g].frame != p.frame || gloves[g].nth != p.nth || p.bones.size() < static_cast<size_t>(recorded + 1) * 12)
            continue;
        Held h;
        h.ms = p.ms;
        float pose[12], inverse[12];
        Mul(&p.bones[static_cast<size_t>(recorded) * 12], rest, pose);  // (the gun's frame at rest, carried as the part is)
        const std::vector<float>& hand = gloves[g].bones;
        if (right) {
            if (bodies.empty() || bodies[b].frame != p.frame || hand.size() < static_cast<size_t>(handpose::kRightFirst + handpose::kRightBones) * 12)
                continue;
            float gunInverse[12], rightHold[12], own[handpose::kRightBones][12];
            InvertRigid(&bodies[b].bones[static_cast<size_t>(frame) * 12], gunInverse);
            Mul(gunInverse, pose, pose);
            for (int r = 0; r < handpose::kRightBones; ++r)
                Mul(gunInverse, &hand[static_cast<size_t>(handpose::kRightFirst + r) * 12], own[r]);
            InvertRigid(own[handpose::kRightOfLeft[1] - handpose::kRightFirst], inverse);
            Mul(inverse, pose, rightHold);
            for (int r = 0; r < handpose::kRightBones; ++r)
                Mul(inverse, own[r], own[r]);
            handpose::Mirror(rightHold, h.hold);
            handpose::RightToLeft(own, h.fingers);
        } else {
            InvertRigid(&hand[12], inverse);
            Mul(inverse, pose, h.hold);
            for (int k = 0; k < handpose::kBones; ++k)
                Mul(inverse, &hand[static_cast<size_t>(k) * 12], h.fingers[k]);
        }
        all.push_back(h);
    }
    size_t best = 0;
    float least = 1e9f;
    for (size_t i = 6; i + 6 < all.size(); ++i) {
        float d = 0.0f;
        for (int k = 0; k < 12; ++k)
            d += std::fabs(all[i - 6].hold[k] - all[i + 6].hold[k]);
        if (d < least)
            least = d, best = i;
    }
    if (all.empty())
        return what = "the recording has no such stretch with the part and the gloves", false;
    std::memcpy(hold, all[best].hold, 48), std::memcpy(fingers, all[best].fingers, sizeof(all[best].fingers));
    char said[160];
    std::snprintf(said, sizeof(said), "the game's own hand at %d ms of %s (%zu frames, the steadiest: %.4f)", all[best].ms, bits[0].substr(bits[0].find_last_of('\\') + 1).c_str(), all.size(), least);
    what = said;
    return true;
}

static int Run(const std::vector<std::string>& pos, const Words& w, const AllHands& all, Swept* swept) {
    auto fail = [&](const std::string& what) {
        std::printf("%s\n", what.c_str());
        if (swept)
            swept->why = what;
        return 1;
    };
    const DWORD start = GetTickCount();
    Gun g;
    std::string why;
    if (!LoadGun(pos[0], std::atoi(pos[5].c_str()), std::atoi(pos[6].c_str()), std::atoi(pos[7].c_str()), std::atoi(pos[8].c_str()), w, g, why))
        return fail(why);
    const bool right = w.Has("mirror") || w.Get("side") == "right";
    const std::string gloves = all.gloves, which = w.Get("hands", "marine,dima,bare");
    std::vector<const HandMesh*> hands;
    for (int k = 0; k < kHands; ++k) {
        const std::string kind = std::string(kHandName[k]).substr(0, std::strlen(kHandName[k]) - 2);
        if (!all.there[k] || which.find(kind) == std::string::npos || (k % 2 == 1 && !right) || (k % 2 == 0 && w.Get("side") == "right") || (k % 2 == 1 && w.Get("side") == "left"))
            continue;
        hands.push_back(&all.hand[k]);
    }
    if (hands.empty())
        return fail("no hands");
    std::string text;
    const std::string holdName = Env("VCHECK_HOLD") ? Env("VCHECK_HOLD") : "k" + pos[2] + "Hold", fingersName = Env("VCHECK_FINGERS") ? Env("VCHECK_FINGERS") : "k" + pos[2] + "Fingers";
    Table t;
    float fingers[handpose::kBones][12];
    const Computed* computed = nullptr;
    for (const Computed& x : kComputed)
        if (pos[1] == std::string("computed:") + x.name)
            computed = &x;
    if (w.Has("vanilla") || w.Has("vanillaright")) {
        // (its own recorded hand, below: no table to read)
    } else if (computed) {
        std::memcpy(t.hold, computed->hold, 48), std::memcpy(fingers, computed->fingers, sizeof(fingers));
    } else {
        auto read = [](const std::string& file) {
            std::ifstream f(file, std::ios::binary);
            return std::string{std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
        };
        text = read(pos[1]);  // (fingersin=<header>: its fingers another table's, the shells' shared ones)
        if (!refit::ReadNumbers(text, holdName, t.hold, 12) || !refit::ReadNumbers(w.Has("fingersin") ? read(w.Get("fingersin")) : text, fingersName, &fingers[0][0], handpose::kBones * 12))
            return fail("no " + holdName + " and " + fingersName + " in " + pos[1]);
    }
    if (w.Has("vanilla") || w.Has("vanillaright")) {  // the hand as the game's own recorded reload has it, not a table's: nothing of it touched
        std::string what;
        if (!GamesHand(w, pos, g, t.hold, fingers, what))
            return fail(what);
        std::printf("%s\n", what.c_str());
    }
    if (w.Has("mix")) {
        const std::vector<std::string> to = SplitAt(w.Get("mix"), ',');
        float other[handpose::kBones][12];
        std::ifstream f(to.empty() ? "" : to[0], std::ios::binary);
        const std::string header{std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
        if (to.size() != 3 || !refit::ReadNumbers(header, to[1], &other[0][0], handpose::kBones * 12))
            return fail("mix=<header>,<name>,<share>");
        for (int b = 0; b < handpose::kBones; ++b) {
            float pivot[3], now[12];
            handpose::Pivot(b, pivot);
            BlendAbout(fingers[b], other[b], std::strtof(to[2].c_str(), nullptr), pivot, now);
            std::memcpy(fingers[b], now, sizeof(now));
        }
    }
    handpose::SkinTable(fingers, t.whole);
    InvertRigid(t.hold, t.place);
    if (w.Has("shift")) {  // shift="<x y z>": the hand moved on the gun (m), to begin a fit from another gun's hold of the same magazine
        const std::vector<float> n = Numbers(w.Get("shift"));
        for (size_t k = 0; k < 3 && k < n.size(); ++k)
            t.place[k * 4 + 3] += n[k];
        InvertRigid(t.place, t.hold);
    }
    g_plain = w.Has("plain");  // plain=yes: the pictures with the hand all one colour on a light ground
    if (w.Has("pose")) {  // pose=<27 numbers, or the first of them>: the table with these laid on it (fit.h's Params, as a fit's from= line has them), no search: a hand posed by eye
        static Fitter by;
        by.SetTable(t.whole, t.place);
        std::vector<float> at;
        PoseAll(*hands[0], t.whole, t.place, at);
        float n = 0.0f;
        for (float& x : by.pivot)
            x = 0.0f;
        for (size_t i = 0; i < hands[0]->v.size(); ++i)
            if (hands[0]->setOf[i] != 21) {
                n += 1.0f;
                for (int k = 0; k < 3; ++k)
                    by.pivot[k] += at[i * 3 + static_cast<size_t>(k)];
            }
        for (float& x : by.pivot)
            x /= n;
        Params p;
        const std::vector<float> given = Numbers(w.Get("pose"));
        for (size_t k = 0; k < given.size() && k < kParams; ++k)
            p.v[k] = given[k];
        by.Bones(p, t.whole), by.Place(p, t.place), Rounded(t.whole, t.place, t.hold);
        for (int k = 0; k < 5; ++k) {
            float now[3];
            Fitter::Flexion(t.whole, k, now);
            std::printf("  %s bent %.0f %.0f %.0f (%.0f %.0f %.0f before)\n", kFingerName[k], now[0], now[1], now[2], by.bent[k][0], by.bent[k][1], by.bent[k][2]);
        }
        if (w.Has("write"))
            WriteTable(w.Get("write"), holdName, fingersName, "// (posed by hand: tools\\holdsweep.cpp pose=)", w.Get("note", "Posed by hand."), t.hold, t.whole);
    }
    const float mirror = w.Num("mirror", 0.0f), pullMax = static_cast<float>(std::atof(pos[3].c_str())), pullStep = static_cast<float>(std::atof(pos[4].c_str()));
    std::vector<Pose> poses, fine;
    if (!MakePoses(w, pullMax, pullStep, false, poses, why) || !MakePoses(w, pullMax, pullStep, true, fine, why)) {
        return fail(why);
    }
    if (w.Has("clear")) {  // clear=<mm>,<y>,<z>: only the poses with that point of the part (its grab) so far off its seat: a hand that's another one near it
        const std::vector<float> c = Numbers(w.Get("clear"));
        if (c.size() != 3)
            return fail("clear=<mm>,<y>,<z>");
        for (std::vector<Pose>* l : {&poses, &fine})
            l->erase(std::remove_if(l->begin(), l->end(), [&](const Pose& p) {
                const float at[3] = {0.0f, c[1], c[2]};
                float to[3];
                ApplyM(p.part, at, to);
                return std::sqrt(to[0] * to[0] + (to[1] - at[1]) * (to[1] - at[1]) + (to[2] - at[2]) * (to[2] - at[2])) < c[0] * 0.001f;
            }), l->end());
        if (poses.empty() || fine.empty())
            return fail("clear=: no pose left");
    }
    g.poses = poses;
    const float step = w.Num("step", 1.0f) * 0.001f;
    const bool reverse = w.Get("reverse") != "no";
    const DWORD began = GetTickCount();
    auto seconds = [&]() { return static_cast<double>(GetTickCount() - began) * 0.001; };
    if (!w.Has("out")) {
        const std::vector<Pose>& at = w.Get("fine") == "yes" ? fine : poses;
        if (w.Get("pads") == "yes") {  // (how each finger lies on the part, no more: holdsweep/pads.h)
            SayPads(g, hands, t.whole, t.place, at, mirror);
            return 0;
        }
        if (w.Get("stop") == "pics" && w.Has("pics")) {  // (only looked at, nothing measured)
            Words plain = w;
            plain.m.erase("cuts"), plain.m.insert({"cuts", "0"});
            Pictures(g, hands, t, at, Checked{}, right, mirror, plain, w.Get("pics"), pos[2]);
            return 0;
        }
        Checked c = Check(g, hands, t.whole, t.place, right, mirror, at, step, reverse);
        for (int k = 1; k <= 5 && w.Num("opens", 0.0f) > 0.0f; ++k) {  // opens=<x>: a front hand's (fronthold.h's row): its fingers opened for a light grip too, as hands.cpp has them
            float opened[handpose::kBones][12], bend[5], whole[handpose::kBones][12];
            std::memcpy(opened, fingers, sizeof(opened));
            handpose::FittedBend(0.58f * (1.0f - static_cast<float>(k) / 5.0f), 0.0f, false, bend);
            for (float& d : bend)
                d *= w.Num("opens", 0.0f);
            handpose::BendFurther(opened, bend);
            handpose::SkinTable(opened, whole);
            const Checked o = Check(g, hands, whole, t.place, right, mirror, at, step, reverse);
            c.spots.insert(c.spots.end(), o.spots.begin(), o.spots.end());
            c.most = std::max(c.most, o.most), c.mostHand = std::max(c.mostHand, o.mostHand);
        }
        if (swept) {
            std::printf("  loaded in %.1f s, measured in %.1f s, %zu poses\n", static_cast<double>(began - start) * 0.001, seconds(), at.size());
            swept->measured = true, swept->most = c.most, swept->poses = at.size();
            swept->hands.resize(hands.size());
            for (size_t h = 0; h < hands.size(); ++h)
                swept->hands[h].name = hands[h]->name;
            for (const Spot& x : c.spots) {
                Swept::Hand& o = swept->hands[static_cast<size_t>(x.hand)];
                if (x.set == 21) {
                    o.cuff = std::max(o.cuff, x.d);
                    continue;
                }
                float& d = x.reverse ? o.over : o.into;
                if (x.d <= d)
                    continue;
                d = x.d;
                (x.reverse ? o.overWhat : o.intoWhat) =
                    std::string(kSetName[x.set]) + (x.reverse ? " by the " : " in the ") + SpotWhat(g, x) + (at[static_cast<size_t>(x.pose)].name.empty() ? "" : " at " + at[static_cast<size_t>(x.pose)].name);
            }
            return 0;
        }
        if (w.Get("quiet") != "yes")
            SaySets(hands, c, right);
        SayCheck(g, hands, at, c, w.Num("say", 1.2f));
        if (w.Get("cross") != "no") {
            Fists fists;
            fists.Load(gloves, hands);
            fists.Say(fists.Measure(t.whole, w.Num("cross", 1.0f)));
        }
        std::printf("%s: the most %.2f mm (%.2f without the cuff), %zu poses, %.1f s: %s\n", pos[2].c_str(), c.most * 1000.0f, c.mostHand * 1000.0f, at.size(), seconds(), c.most <= 0.0015f ? "CLEAN" : "CLIPS");
        if (w.Has("pics"))
            Pictures(g, hands, t, at, c, right, mirror, w, w.Get("pics"), pos[2]);
        return 0;
    }

    // ---- the fit
    const std::string out = w.Get("out");
    static Fitter fit;  // (one a run: too big for the stack)
    fit.gun = &g, fit.hands = hands;
    Table base0 = t;  // (the table, any finger no hand bends so laid as its neighbours)
    bool laid[5] = {};
    for (int k = 1; k < 5; ++k) {
        float was[3], now[3];
        if (w.Get("natural") != "no" && Fitter::Natural(base0.whole, k, w.Get("natural") == kFingerName[k], was, now))
            laid[k] = true, std::printf("the table's %s finger is bent %.0f %.0f %.0f, past what a hand's does: laid as the ones beside it, %.0f %.0f %.0f\n", kFingerName[k], was[0], was[1], was[2], now[0], now[1], now[2]);
    }
    {
        // The table's place to the letter of a turn and a move: some were written a little long (4 in 10000), which taken back and forth moves a hand 1.2 m
        // from its space's middle by a millimetre. Squared about the hand, which stays where it's drawn.
        const float middle[3] = {0.537f, 1.098f, 0.207f};
        float at[3], now[3], *m = base0.place;
        ApplyM(m, middle, at);
        meshdump::Normalize(m);  // (its first row)
        const float d = m[0] * m[4] + m[1] * m[5] + m[2] * m[6];
        for (int k = 0; k < 3; ++k)
            m[4 + k] -= d * m[k];
        meshdump::Normalize(m + 4);
        float third[3];
        Cross3(m, m + 4, third);
        std::memcpy(m + 8, third, 12);
        ApplyM(m, middle, now);
        for (int k = 0; k < 3; ++k)
            m[k * 4 + 3] += at[k] - now[k];
        InvertRigid(m, base0.hold);
    }
    fit.SetTable(base0.whole, base0.place);
    {
        std::vector<float> at;
        PoseAll(*hands[0], base0.whole, base0.place, at);
        int n = 0;
        for (float& x : fit.pivot)
            x = 0.0f;
        for (size_t i = 0; i < hands[0]->v.size(); ++i)
            if (hands[0]->setOf[i] != 21) {
                ++n;
                for (int k = 0; k < 3; ++k)
                    fit.pivot[k] += at[i * 3 + static_cast<size_t>(k)];
            }
        for (float& x : fit.pivot)
            x /= static_cast<float>(n);
    }
    float lo[3], hi[3];
    HandBox(hands, base0.whole, base0.place, w.Num("room", 30.0f) * 0.001f, lo, hi);
    const float cell = w.Num("grid", 1.0f) * 0.001f;  // (grid=2: rougher, over the poses alone, an eighth the work: what it misses the exact looks find)
    MakeGrids(fit, g, cell > 0.0015f ? poses : fine, right, mirror, lo, hi, cell);
    std::printf("the grids: %d x %d x %d over %zu poses%s, %.1f s\n", fit.all.n[0], fit.all.n[1], fit.all.n[2], fine.size(), right ? ", both hands" : "", seconds());
    const Checked before = Check(g, hands, t.whole, t.place, right, mirror, poses, w.Num("loopstep", 2.0f) * 0.001f, reverse);
    std::printf("as it was: the most %.2f mm\n", before.most * 1000.0f);
    SayCheck(g, hands, poses, before, 1.5f, 24);
    // What touched: each finger's part whose skin was under 2 mm from the part at rest, or in it.
    for (int s = 1; s <= 20; ++s)
        if ((s - 1) % 4 >= 1 && before.gapPart[0][static_cast<size_t>(s)] < 0.002f)
            fit.wants.touch[s] = 1.0f;
    for (const std::string& one : SplitAt(w.Get("touch"), ',')) {  // touch=none,<set>:<how dear>,...
        if (one == "none") {
            std::fill(fit.wants.touch, fit.wants.touch + kSets, 0.0f);
            continue;
        }
        const std::vector<std::string> bits = SplitAt(one, ':');
        const int s = bits.empty() ? -1 : SetNamed(bits[0]);
        if (s >= 0)
            fit.wants.touch[s] = bits.size() > 1 ? std::strtof(bits[1].c_str(), nullptr) : 1.0f;
    }
    for (const std::string& one : w.All("on")) {  // on=<set>:<the face's way out x y z>[ <from x y z> <to x y z>][:<how dear>]: that set's pad on that face of the part
        const std::vector<std::string> bits = SplitAt(one, ':');
        const int s = bits.empty() ? -1 : SetNamed(bits[0]);
        const std::vector<float> n = Numbers(bits.size() > 1 ? bits[1] : "");
        if (s >= 0 && (n.size() == 3 || n.size() == 9))
            fit.wants.on[s] = n, fit.wants.touch[s] = bits.size() > 2 ? std::strtof(bits[2].c_str(), nullptr) : 1.0f;
    }
    for (int k = 1; k < 5; ++k)
        if (laid[k] && w.Get("touch").find(std::string(kFingerName[k]) + "-1") == std::string::npos)
            fit.wants.touch[1 + k * 4 + 1] = 0.0f, fit.wants.touch[1 + k * 4 + 2] = fit.wants.touch[1 + k * 4 + 3] = 1.0f;
    std::printf("touching:");
    MakeFaces(fit, g, base0.whole, base0.place, poses, lo, hi);
    for (const std::string& one : SplitAt(w.Get("cover"), ',')) {  // cover=<finger>:<how dear>,...
        const std::vector<std::string> bits = SplitAt(one, ':');
        const int k = bits.empty() ? -1 : FingerNamed(bits[0]);
        if (k >= 0)
            fit.wants.cover[k] = bits.size() > 1 ? std::strtof(bits[1].c_str(), nullptr) : 1.0f;
    }
    if (w.Has("face")) {  // face=<normal x y z> <box from x y z> <to x y z>: where the fingers' pads lie on the part
        const std::vector<float> n = Numbers(w.Get("face"));
        if (n.size() == 9)
            FacePoints(g, &n[0], &n[3], &n[6], fit.facePoints);
        std::printf("the face the pads lie on: %zu places\n", fit.facePoints.size());
    }
    fit.wants.palmGap = w.Num("palmgap", 0.0f) * 0.001f;
    if (w.Has("tip")) {  // tip=<x> <y> <z> <within mm>: the index's tip
        const std::vector<float> n = Numbers(w.Get("tip"));
        if (n.size() == 4)
            for (int k = 0; k < 4; ++k)
                fit.wants.tipTo[k] = k == 3 ? n[3] * 0.001f : n[static_cast<size_t>(k)];
    }
    fit.wants.closeness = w.Num("close", 1.0f), fit.wants.angles = w.Num("angles", 1.0f);
    for (const std::string& one : SplitAt(w.Get("free"), ',')) {  // free=<finger>:<how dear its bends are>,...
        const std::vector<std::string> bits = SplitAt(one, ':');
        const int k = bits.empty() ? -1 : FingerNamed(bits[0]);
        if (k >= 0 && bits.size() > 1)
            fit.wants.fingerFree[k] = std::strtof(bits[1].c_str(), nullptr);
    }
    std::vector<int> use;
    const std::vector<float> fix = Numbers(w.Get("fix"));
    for (int k = 0; k < kParams; ++k)
        if (std::find(fix.begin(), fix.end(), static_cast<float>(k)) == fix.end())
            use.push_back(k);
    const float allow0 = w.Num("allow", 1.0f) * 0.001f;
    auto loosen = [&]() {
        for (int h = 0; h < kHands; ++h)
            for (int s = 0; s < kSets; ++s)
                fit.allowSkin[h][s] = fit.allowBall[h][s] = allow0;
    };
    loosen();
    const Params none;
    Fists fists;
    fists.Load(gloves, hands);
    const float cross = w.Num("cross", 1.0f);  // mm: the fingers into each other, beyond the glove as made
    std::vector<float> cap[kHands];  // each hand's: how far two parts' balls may be into each other, as that measure has it
    for (auto& c : cap)
        c.assign(static_cast<size_t>(kGroups * kGroups), 1.0f);
    auto make = [&](const Params& now, float spacing) {
        for (size_t h = 0; h < hands.size(); ++h)
            fit.MakeHand(h, now, spacing);
        fit.AllowPairs();
        for (size_t h = 0; h < hands.size(); ++h)
            for (int a = 0; a < kGroups; ++a)
                for (int c = 0; c < kGroups; ++c)
                    fit.hand[h].apart[a][c] = std::min(fit.hand[h].apart[a][c], cap[h][static_cast<size_t>(a * kGroups + c)]);
        fit.MakeMarks();
    };
    make(none, w.Num("spacing", 4.0f) * 0.001f);
    for (size_t h = 0; h < hands.size(); ++h)
        std::printf("%s: %zu points of skin, %zu balls; ", hands[h]->name.c_str(), fit.hand[h].skin.size(), fit.hand[h].balls.size());
    Term term;
    const DWORD t0 = GetTickCount();
    for (int k = 0; k < 20; ++k)
        fit.Look(none, &term);
    std::printf("%.1f ms a look\nthe table as it is:\n", (GetTickCount() - t0) / 20.0);
    SayTerm(term);
    SayPairs(fit, none);
    if (w.Get("stop") == "pairs")
        return 0;
    for (int k = 0; k < 5; ++k)
        std::printf("  %s bent %.0f %.0f %.0f (room %.0f..%.0f, %.0f..%.0f, %.0f..%.0f)", kFingerName[k], fit.bent[k][0], fit.bent[k][1], fit.bent[k][2], fit.low[k][0], fit.high[k][0], fit.low[k][1],
                    fit.high[k][1], fit.low[k][2], fit.high[k][2]);
    std::printf("\n");

    std::vector<Start> starts;
    if (w.Has("from")) {
        for (const std::string& one : w.All("from")) {  // from=<27 numbers, or the first of them>
            Start s;
            const std::vector<float> n = Numbers(one);
            for (size_t k = 0; k < n.size() && k < kParams; ++k)
                s.p.v[k] = n[k];
            s.name = one, s.seed = static_cast<unsigned>(starts.size() + 1);
            starts.push_back(s);
        }
    } else {
        float way[3];
        if (w.Has("along")) {  // along=<x y z>: the way the hand may go, reach=<mm>,... how far
            const std::vector<float> n = Numbers(w.Get("along"));
            for (int k = 0; k < 3; ++k)
                way[k] = n[static_cast<size_t>(k)];
            meshdump::Normalize(way);
        } else
            LongWay(g, way);
        for (float r : w.Has("reach") ? Numbers(w.Get("reach")) : std::vector<float>{0, 6, 12, 18, 24}) {
            Start s;
            for (int k = 0; k < 3; ++k)
                s.p.v[static_cast<size_t>(k)] = way[k] * r;
            char name[64];
            std::snprintf(name, sizeof(name), "%g mm along (%.2f %.2f %.2f)", r, way[0], way[1], way[2]);
            s.name = name, s.seed = static_cast<unsigned>(starts.size() + 1);
            starts.push_back(s);
        }
    }
    const size_t given = starts.size();
    for (int k = 1; k < static_cast<int>(w.Num("seeds", 2)); ++k)
        for (size_t i = 0; i < given; ++i) {
            Start s = starts[i];
            s.seed = static_cast<unsigned>(starts.size() + 101);
            starts.push_back(s);
        }
    const int threads = std::max(1, std::atoi(std::getenv("UNCLIP_THREADS") ? std::getenv("UNCLIP_THREADS") : "8"));
    auto together = [&](std::vector<Start>& list, double sigma, int hops) {
        std::atomic<size_t> next{0};
        std::vector<std::thread> pool;
        for (int k = 0; k < threads; ++k)
            pool.emplace_back([&]() {
                for (size_t i = next++; i < list.size(); i = next++)
                    list[i].cost = static_cast<float>(fit.Hop(list[i].p, use, hops, sigma, list[i].seed));
            });
        for (std::thread& x : pool)
            x.join();
        std::sort(list.begin(), list.end(), [](const Start& a, const Start& b) { return a.cost < b.cost; });
    };
    together(starts, w.Num("sigma", 1.0f), static_cast<int>(w.Num("hops", 40)));
    std::printf("%zu searches, %.1f s\n", starts.size(), seconds());
    for (size_t i = 0; i < starts.size() && i < static_cast<size_t>(w.Num("list", 8)); ++i) {
        std::printf(" %zu. %.2f from %s: ", i + 1, starts[i].cost, starts[i].name.c_str());
        SayParams(starts[i].p);
    }
    // The best that aren't each other's like (keep=), each finer.
    std::vector<Start> best;
    for (const Start& s : starts) {
        bool like = false;
        for (const Start& e : best) {
            double d = 0.0;
            for (size_t k = 0; k < kParams; ++k)
                d += (s.p.v[k] - e.p.v[k]) * (s.p.v[k] - e.p.v[k]) / (kScale[k] * kScale[k]);
            like = like || d < 4.0;
        }
        if (!like && best.size() < static_cast<size_t>(w.Num("keep", 1)))
            best.push_back(s);
    }
    if (w.Get("stop") == "search") {  // (only to see where the searches go: the best of them drawn, rough)
        for (size_t b = 0; b < best.size(); ++b) {
            Table x;
            fit.Bones(best[b].p, x.whole), fit.Place(best[b].p, x.place), InvertRigid(x.place, x.hold);
            const Checked c = Check(g, hands, x.whole, x.place, right, mirror, poses, 0.003f, false);
            fit.Look(best[b].p, &term);
            std::printf("%zu: about %.1f mm in; ", b + 1, c.most * 1000.0f), SayTerm(term);
            std::printf("from=");
            for (double v : best[b].p.v)
                std::printf("%.1f ", v);
            std::printf("\n");
            Words rough = w;
            rough.m.erase("at"), rough.m.insert({"at", "first"}), rough.m.insert({"cuts", "0"});
            Pictures(g, {hands[0]}, x, poses, c, false, mirror, rough, out.substr(0, out.rfind('.')) + "_s" + std::to_string(b + 1), pos[2] + " " + std::to_string(b + 1));
        }
        return 0;
    }
    Params done;
    float doneCost = 1e30f;
    for (size_t b = 0; b < best.size(); ++b) {
        loosen();
        for (auto& c : cap)
            std::fill(c.begin(), c.end(), 1.0f);
        fit.pins.clear();
        Params now = best[b].p, held = now;
        bool clean = false;
        float cost = 0.0f, heldMost = 1.0f, heldCost = 0.0f;
        for (int round = 0; round < static_cast<int>(w.Num("polish", 8)); ++round) {
            make(now, w.Num("finer", 2.0f) * 0.001f);
            std::vector<Start> list;
            for (int k = 0; k < threads; ++k) {
                Start s;
                s.p = now, s.seed = static_cast<unsigned>(1000 * (b + 1) + 100 * static_cast<size_t>(round) + static_cast<size_t>(k));
                list.push_back(s);
            }
            together(list, round == 0 ? 0.6 : round < 5 ? 0.25 : 0.1, round == 0 ? 8 : 4);
            now = list[0].p, cost = list[0].cost;
            // (looked at as it's written, to five places: what's checked is what's kept)
            float bones[handpose::kBones][12], place[12];
            {
                float hold[12];
                fit.Bones(now, bones), fit.Place(now, place);
                Rounded(bones, place, hold);
            }
            const bool loose = round < 2;
            Checked c = Check(g, hands, bones, place, right, mirror, poses, (loose ? w.Num("loopstep", 2.0f) : 1.0f) * 0.001f, reverse);
            fit.Look(now, &term);
            std::printf("polish %d.%d, %.1f s: exactly %.2f mm at most; ", static_cast<int>(b) + 1, round + 1, seconds(), c.most * 1000.0f), SayTerm(term);
            std::printf("  pose=");  // (so far: with pose= it's written and measured by itself)
            for (double v : now.v)
                std::printf("%.2f ", v);
            std::printf("\n");
            std::fflush(stdout);
            SayCheck(g, hands, poses, c, 1.45f, 6);
            const std::vector<Fists::Worst> crossed = fists.Measure(bones, cross - 0.1f);
            if (!crossed.empty()) {
                // So much less for those two parts' balls than they have now.
                Mats at;
                fit.MatsAt(now, at);
                static Fitter::Pair balls[kHands][kGroups][kGroups];
                for (size_t h = 0; h < hands.size(); ++h)
                    Fitter::PairsOf(fit.hand[h], at.m, balls[h]);
                for (const Fists::Worst& x : crossed) {
                    const size_t h = static_cast<size_t>(x.hand);
                    const int p = x.a * 3 + std::max(x.aPart, 1) - 1, q = x.b * 3 + std::max(x.bPart, 1) - 1, one = std::min(p, q), two = std::max(p, q);
                    const float most = std::max(balls[h][one][two].into - (x.Past() - cross + 0.2f) * 0.001f, -Fitter::kShort);
                    for (float* c : {&cap[h][static_cast<size_t>(one * kGroups + two)], &cap[h][static_cast<size_t>(two * kGroups + one)]})
                        *c = std::min(*c, most);
                }
            }
            const bool apart = crossed.empty() || crossed[0].Past() <= cross;
            if (!apart)
                std::printf("  "), fists.Say(crossed);
            const float aim = w.Num("aim", 1.42f) * 0.001f;
            if (c.most <= aim + 0.00003f && !loose && apart) {
                // Clean at these poses: at every one, then? The ones it isn't clean at are looked at from here on.
                c = Check(g, hands, bones, place, right, mirror, fine, 0.001f, reverse);
                if (c.most < heldMost)
                    held = now, heldMost = c.most, heldCost = cost;
                if (c.most <= aim + 0.00005f) {
                    clean = true;
                    break;
                }
                std::printf("  %.2f mm between them, at", c.most * 1000.0f);
                for (const Spot& s : c.spots) {
                    if (s.d <= aim)
                        continue;
                    const Pose& p = fine[static_cast<size_t>(s.pose)];
                    bool known = false;
                    for (const Pose& q : poses)
                        known = known || q.name == p.name;
                    if (!known)
                        poses.push_back(p), std::printf(" %s", p.name.c_str());
                }
                std::printf("\n");
                g.poses = poses;
            }
            // Each place past it (or nearly), kept for the descents to come.
            std::vector<PosedHand> posed(hands.size());
            for (size_t h = 0; h < hands.size(); ++h)
                BuildPosed(*hands[h], bones, place, posed[h]);
            for (const Spot& s : c.spots)
                if (s.d > aim - 0.0001f)
                    fit.AddPin(s, posed[static_cast<size_t>(s.hand)], aim - 0.00012f);
        }
        if (!clean && heldMost < 1.0f)  // (none with the room asked for: the best of those looked at everywhere)
            now = held, cost = heldCost;
        std::printf("%zu: %s, ", b + 1, clean ? "clean" : "NOT as clean as asked"), SayParams(now);
        SayPairs(fit, now);
        Table x;
        fit.Bones(now, x.whole), fit.Place(now, x.place);
        InvertRigid(x.place, x.hold);
        const std::string base = out.substr(0, out.rfind('.')) + (best.size() > 1 ? "_" + std::to_string(b + 1) : "");
        Rounded(x.whole, x.place, x.hold);  // (as it's written)
        const Checked c = Check(g, hands, x.whole, x.place, right, mirror, fine, 0.001f, reverse);
        fists.Say(fists.Measure(x.whole, cross));
        std::printf("as written, every pose: %.2f mm at most (%.2f without the cuff): %s\n", c.most * 1000.0f, c.mostHand * 1000.0f, c.most <= 0.0015f ? "CLEAN" : "CLIPS");
        SaySets(hands, c, right);
        SayCheck(g, hands, fine, c, 1.3f, 12);
        float gaps[16], middle[3];
        const float kMiddle[3] = {0.537f, 1.098f, 0.207f};
        FirstLine(g, *hands[0], x.whole, x.place, w.Get("gaps") == "both", gaps);
        ApplyM(x.place, kMiddle, middle);
        const size_t atTilt = text.find("tilt "), atYaw = text.find("yaw ");
        const float tilt = atTilt != std::string::npos ? std::strtof(text.c_str() + atTilt + 5, nullptr) : 0.0f, yaw = atYaw != std::string::npos ? std::strtof(text.c_str() + atYaw + 4, nullptr) : 0.0f;
        char first[512];
        std::snprintf(first, sizeof(first),
                      "// Fitted by tools\\magfit.cpp: y %.3f, slide %.3f, tilt %.0f, yaw %.0f. Each part's gap to the magazine in mm: palm %.1f; thumb %.1f %.1f %.1f; index %.1f %.1f %.1f; "
                      "middle %.1f %.1f %.1f; ring %.1f %.1f %.1f; little %.1f %.1f %.1f.",
                      middle[1], middle[2], tilt, yaw, gaps[0], gaps[1], gaps[2], gaps[3], gaps[4], gaps[5], gaps[6], gaps[7], gaps[8], gaps[9], gaps[10], gaps[11], gaps[12], gaps[13], gaps[14],
                      gaps[15]);
        std::printf("%s\n", first);
        std::string on;
        for (const HandMesh* h : hands)
            on += (on.empty() ? "" : ", ") + h->name;
        char deepest[256];
        std::snprintf(deepest, sizeof(deepest), " By tools\\holdsweep.cpp on %s, the hand in the gun and the gun in the hand at every place it's drawn at: the deepest anywhere %.2f mm.",
                      on.c_str(), c.most * 1000.0f);
        WriteTable(base + ".h", holdName, fingersName, first, w.Get("note", "Fitted again on 2026-12-21.") + deepest, x.hold, x.whole);
        Pictures(g, hands, x, fine, c, right, mirror, w, base, pos[2]);
        std::printf("wrote %s.h, %.1f s\n", base.c_str(), seconds());
        if (cost < doneCost)
            doneCost = cost, done = now;
    }
    std::printf("from=");
    for (double v : done.v)
        std::printf("%.3f ", v);
    std::printf("\n");
    return 0;
}

// A rows file's words: shell-like, "..." kept whole; $NAME a line "set NAME=value" above (or HOLDSWEEP_NAME in the environment, which wins).
struct Rows {
    std::map<std::string, std::string> set;
    std::vector<std::pair<std::string, std::vector<std::string>>> rows;
    static std::vector<std::string> Split(const std::string& line) {
        std::vector<std::string> out;
        std::string at;
        bool quoted = false, any = false;
        for (char c : line) {
            if (c == '"')
                quoted = !quoted, any = true;
            else if (!quoted && (c == ' ' || c == '\t' || c == '\r')) {
                if (any)
                    out.push_back(at);
                at.clear(), any = false;
            } else
                at += c, any = true;
        }
        if (any)
            out.push_back(at);
        return out;
    }
    std::string Fill(const std::string& word) const {
        std::string out;
        for (size_t i = 0; i < word.size(); ++i) {
            if (word[i] != '$') {
                out += word[i];
                continue;
            }
            size_t e = i + 1;
            while (e < word.size() && ((word[e] >= 'A' && word[e] <= 'Z') || (word[e] >= '0' && word[e] <= '9')))
                ++e;
            const auto it = set.find(word.substr(i + 1, e - i - 1));
            out += it == set.end() ? "" : it->second;
            i = e - 1;
        }
        return out;
    }
    bool Read(const std::string& file) {
        std::ifstream f(file);
        if (!f)
            return false;
        for (std::string line, whole; std::getline(f, line);) {
            while (!line.empty() && (line.back() == '\r' || line.back() == ' '))
                line.pop_back();
            if (!line.empty() && line.back() == '\\') {
                whole += line.substr(0, line.size() - 1) + " ";
                continue;
            }
            whole += line;
            const std::vector<std::string> bits = Split(whole);
            whole.clear();
            if (bits.empty() || bits[0][0] == '#')
                continue;
            if (bits[0] == "set" && bits.size() > 1) {
                std::string v = bits[1];
                for (size_t i = 2; i < bits.size(); ++i)  // (a list of words: kept apart by a mark no word has)
                    v += "\x1f" + bits[i];
                const size_t eq = v.find('=');
                const std::string name = v.substr(0, eq);
                const char* given = std::getenv(("HOLDSWEEP_" + name).c_str());
                set[name] = given && *given ? given : Fill(v.substr(eq + 1));
                continue;
            }
            std::vector<std::string> words;
            for (size_t i = 1; i < bits.size(); ++i) {
                std::string one = Fill(bits[i]);
                for (size_t p; (p = one.find('\x1f')) != std::string::npos; one = one.substr(p + 1))
                    words.push_back(one.substr(0, p));
                if (!one.empty())
                    words.push_back(one);
            }
            rows.push_back({bits[0], words});
        }
        return true;
    }
};

static void Sort(const std::vector<std::string>& from, std::vector<std::string>& pos, Words& w) {
    for (const std::string& a : from) {
        const size_t eq = a.find('=');
        if (pos.size() >= 3 && eq != std::string::npos)
            w.m.insert({a.substr(0, eq), a.substr(eq + 1)});
        else
            pos.push_back(a);
    }
}

int main(int argc, char** argv) {
    SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS);
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    std::vector<std::string> args(argv + 1, argv + argc);
    Rows rows;
    const bool listed = args.size() >= 2 && args[0].size() > 4 && args[0].substr(args[0].size() - 4) == ".txt";
    if (listed && !rows.Read(args[0])) {
        std::printf("no rows in %s\n", args[0].c_str());
        return 1;
    }
    if (listed && args[1] == "sweep" && args.size() >= 3) {
        std::vector<std::string> extra(args.begin() + 3, args.end()), none{"", "", ""};
        Words given;
        Sort(extra, none, given);
        AllHands all;
        all.Load(given.Get("gloves", rows.Fill("$GLOVES")), given.Get("dimas", rows.Fill("$DIMAS")));
        if (!all.missing.empty())
            std::printf("not there: %s\n", all.missing.c_str());
        const std::vector<std::string> only = SplitAt(given.Get("only"), ',');
        FILE* f = std::fopen(args[2].c_str(), "wb");
        if (!f)
            return 1;
        std::fprintf(f, "hold\thand\tits skin in (mm)\twhere\tthe gun in it (mm)\twhere\tcuff (mm)\tverdict at 1.5 mm\n");
        int clean = 0, clips = 0, unmeasured = 0;
        for (const auto& row : rows.rows) {
            bool in = only.empty();
            for (const std::string& o : only)
                in = in || (o[0] == '=' ? row.first == o.substr(1) : row.first.rfind(o, 0) == 0);
            if (!in)
                continue;
            std::vector<std::string> pos;
            Words w;
            Sort(row.second, pos, w);
            for (const auto& x : given.m)
                if (x.first != "only")
                    w.m.erase(x.first), w.m.insert(x);
            if (w.Has("table") && pos.size() == 9)
                pos[1] = w.Get("table");
            OwnEnv() = &w;
            Swept s;
            if (pos.size() == 9)
                Run(pos, w, all, &s);
            else
                s.why = "its line has " + std::to_string(pos.size()) + " words before its first key=value, not 9";
            OwnEnv() = nullptr;
            if (!s.measured) {
                ++unmeasured;
                std::fprintf(f, "%s\t-\t\t\t\t\t\tnot measured: %s\n", row.first.c_str(), s.why.c_str());
                std::fflush(f);
                continue;
            }
            bool all15 = true;
            for (const Swept::Hand& h : s.hands) {
                const float most = std::max(h.into, h.over);
                all15 = all15 && most <= 0.0015f;
                std::fprintf(f, "%s\t%s\t%.2f\t%s\t%.2f\t%s\t%.2f\t%s\n", row.first.c_str(), h.name.c_str(), h.into * 1000.0f, h.intoWhat.c_str(), h.over * 1000.0f, h.overWhat.c_str(),
                             h.cuff * 1000.0f, most <= 0.0015f ? "clean" : "CLIPS");
            }
            std::fflush(f);
            ++(all15 ? clean : clips);
            std::printf("== %s: %s, %.2f mm\n", row.first.c_str(), all15 ? "clean" : "CLIPS", s.most * 1000.0f);
        }
        std::fclose(f);
        std::printf("%d clean, %d clip, %d not measured\n", clean, clips, unmeasured);
        return 0;
    }
    std::vector<std::string> pos;
    Words w;
    if (listed) {
        const auto row = std::find_if(rows.rows.begin(), rows.rows.end(), [&](const auto& r) { return r.first == args[1]; });
        if (row == rows.rows.end()) {
            std::printf("no %s in %s\n", args[1].c_str(), args[0].c_str());
            return 1;
        }
        Words given;
        std::vector<std::string> none{"", "", ""};
        Sort(std::vector<std::string>(args.begin() + 2, args.end()), none, given);
        Sort(row->second, pos, w);
        for (const auto& x : given.m)
            w.m.erase(x.first);
        for (const auto& x : given.m)
            w.m.insert(x);
        if (w.Has("table"))
            pos[1] = w.Get("table");  // (another folder's header by the same name: a candidate)
    } else {
        Sort(args, pos, w);
    }
    if (pos.size() < 9) {
        std::printf("holdsweep <rows file> sweep <table out> | holdsweep <rows file> <id> [key=value ...] | holdsweep <build> <header> <Name> <pull max mm> <pull step mm> <count> <start> <frame> "
                    "<part bone> [key=value ...]\n");
        return 1;
    }
    OwnEnv() = &w;
    AllHands all;
    all.Load(w.Get("gloves", listed ? rows.Fill("$GLOVES") : pos[0]), w.Get("dimas", rows.Fill("$DIMAS")));
    if (!all.missing.empty())
        std::printf("not there: %s\n", all.missing.c_str());
    return Run(pos, w, all, nullptr);
}
