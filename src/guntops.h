#pragma once
// The whole gun on tops of every kind (weapon.txt "solidtops", on without a line; 0: as before it). gunstay.h knew a top under four places of the gun, by one ray at the lowest of each, so what hung
// lower between them, a grenade launcher under the barrel, went 10 to 15 cm into a crate; a gun off one desk fell before it was on the next; and a thing's edge was a step.
// Pure: floats in and out, nothing of the game's or of the mod's (solid.h takes it in, gunstay.h asks it; tools/guntopstest.cpp).
//
//   - THE GUN: how low it is a centimetre at a time along all its length, at both its sides and between (gunlowdata.h, made from the game's own meshes; where there's none, its body's points).
//   - THE TOPS: a few rays a picture straight down through it and a little ahead of it, where the least is known, and between what's a top and what isn't, till an edge is known to a centimetre.
//     What each met is kept, a place in the world, while the gun is near it, and gone at once when a later ray says otherwise.
//   - Two places of one height no further apart than kSlit are one top: a slit between two desks, two planks, two sandbags is glided over.
//   - An edge no higher than kRide is ridden over: the gun coming at it rises before it, no faster than kRise, and is over it as it's there. (Beside one, not coming at it, it lies as low as it can.)
//   - A top counts only where that part of the gun was drawn over it the picture before (or no lower than kRide under it, and the barrel over it): nothing put under a table is thrown up onto it.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <utility>

namespace guntops {

inline constexpr bool kOnByDefault = true;
inline constexpr int kSamples = 192, kBins = 176, kAsks = 9, kAskedMost = 32;
inline constexpr int kAsksFew = 4;           // ... for a while after a fan whose time was spent: none at all, and at a walk it was over a slit before it knew of what's beyond it
inline constexpr int kAsksOwn = 5;           // ... by a gun whose outline isn't known: its body's points have their own rays beside these
inline constexpr float kBin = 0.01f;       // m: along the gun
inline constexpr float kSlit = 0.12f;      // m: a slit no wider than this, a top of the same height beyond it
inline constexpr float kSame = 0.012f;     // m: ... the same height
inline constexpr float kRide = 0.06f;      // m: an edge this high is ridden over
inline constexpr float kRideOwn = 0.02f;  // ... by a gun whose outline isn't known
inline constexpr float kRise = 1.5f;       // m/s: ... up so fast before it
inline constexpr float kAbout = 0.045f;    // m: a top goes on so far round where a ray met it, nothing else known; a ray that met nothing near: a little over half the way to that
inline constexpr float kFine = 0.009f;     // m: an edge known as closely as this
inline constexpr float kGap = 0.0012f;     // m: over it
inline constexpr float kLeadTime = 0.10f;  // seconds: the rays look so far ahead of it
inline constexpr float kStepMost = 2.0f;   // m/s: how fast it goes to what a ray has only now told of (2.8 cm in a picture at 72 a second)
inline constexpr float kAPicture = 0.027f; // m: ... or this in one picture, more of them a second
inline float Once(float seconds) { return std::fmax(kStepMost * seconds, kAPicture); }
inline constexpr unsigned long long kLain = 150;   // milliseconds: a part that lay on a top so lately lies on it again however deep it came in it meanwhile (a ray late, a slit)
inline constexpr float kLainSame = 0.04f;          // m: ... on one of that height
inline constexpr int kDoubts = 6;                  // places under it that nothing is known of, asked at once
inline constexpr float kPost = 0.20f, kPostAlong = 0.10f, kPostAside = 0.036f, kPostOwn = 0.008f;  // m: one so often along it; known by a ray that near, along it and to its sides (Note's own 3.5 cm: nearer, two such places would take each other's)
inline constexpr float kPostOn[] = {0.0f, 0.05f, 0.10f};  // m: on his way so far ahead of the side of it that goes first (a slit is no wider than kSlit), the first of them where that is a picture and a half on;
                                                          // all three for what held it highest, the first alone for the rest
inline constexpr float kAway = 0.01f;              // m: drawn further than this beside the hands' place, both places are asked of
inline constexpr unsigned long long kKept = 8000;  // milliseconds: a place where nothing is asked again; what it lies on is asked again eleven times a second

struct Sample {
    bool hit = false, floor = false;
    float at[3] = {}, slope[2] = {};  // where it met something (the world less the origin): not hit, where the ray ended
    float from = 0.0f, about = 0.0f;  // the height it began at; how far round it's the same
    bool edge = false;                // something that carries near by, and higher; or it carries, and what's near by is lower
    float limit = 0.0f;               // ... so near (kept as long as this is)
    unsigned long long seen = 0;
};
struct Bin {
    int n = 0;
    float x[4] = {}, y[3] = {};  // its right side, its lowest place from there to there, its left side: aside of the barrel's line, and how high (as the hands have it)
    short of[3] = {};            // ... which of the outline's points that is
};
struct Tops {
    bool on = false, was = false, near_ = false;
    int n = 0, asked = 0;
    unsigned turn = 0, idle = 0;
    Sample s[kSamples];
    Bin bin[kBins];
    int bins = 0;
    float first = 0.0f;                          // where the first of them begins, from the hand along the barrel (level)
    float grip[3] = {}, tip[3] = {}, level[3] = {};
    float drawn[12] = {};                        // the gun's space -> the world less the origin, as it was drawn the last picture
    float gripWas[3] = {}, tipWas[3] = {}, speed[2][3] = {};
    bool moved = false;
    float pic = 0.014f;                          // a picture's time
    float ride = kRide;                          // ... an edge so high, this gun
    float bore[2] = {};                          // its barrel's line in its own space (x, y: a shotgun's is 10 cm up, an MP7's at nothing)
    const float (*outline)[3] = nullptr;         // this picture's alone
    int outlined = 0;
    float lately[kAskedMost][3] = {};            // where rays were asked, and when
    unsigned long long latelyAt[kAskedMost] = {};
    int best = -1;                               // the top it lies on
    float doubt[kDoubts][2] = {};                // where it isn't known what's under it (the world less the origin): asked first
    int doubts = 0;
    bool lies[2] = {};                           // (all others; the floor he's on) ... and the place of it that does
    float lain[2][3] = {};
    float holds = -1.0f;                         // ... that of the first of them, along it from its first bin on
    unsigned long long now = 0, layAt = 0;       // this picture's time; when it lay on a top last (not the floor), how high that was, and how far under its barrel's line the part of it that did
    float layHigh = 0.0f, layDrop = 0.0f;
    float a[kSamples] = {}, x[kSamples] = {};    // each place's in the gun's own frame this picture: on from its first bin along it, aside of it
    short order[kSamples] = {};                  // ... by the first of those
    unsigned long long told[kAsks + 4] = {};     // each ray's answer taken last
};

inline void Forget(Tops& t) {
    t.n = 0, t.was = t.moved = t.near_ = false, t.best = -1, t.layAt = 0, t.holds = -1.0f;
}
// The origin is another: every place kept so much further.
inline void Shift(Tops& t, const float* by) {
    for (int i = 0; i < t.n; ++i) {
        for (int k = 0; k < 3; ++k)
            t.s[i].at[k] += by[k];
        t.s[i].from += by[1];
    }
    for (auto& p : t.lately)
        for (int k = 0; k < 3; ++k)
            p[k] += by[k];
    t.layHigh += by[1];
    for (int i = 0; i < t.doubts; ++i)
        t.doubt[i][0] += by[0], t.doubt[i][1] += by[2];
    for (int k = 0; k < 3; ++k)
        t.drawn[k * 4 + 3] += by[k], t.gripWas[k] += by[k], t.tipWas[k] += by[k];
}

// The gun as the hands have it this picture (pose: its space -> the world less the origin; bore: its x and y there; grip and tip on it, in the world), its outline in bins along it.
inline void Shape(Tops& t, const float* pose, const float (*outline)[3], int n, const float* bore, const float* grip, const float* tip, float dt) {
    t.outline = outline, t.outlined = n, t.bins = 0;
    t.bore[0] = bore[0], t.bore[1] = bore[1];
    t.pic = dt < 0.005f ? 0.005f : dt > 0.04f ? 0.04f : dt;
    std::memcpy(t.grip, grip, sizeof(t.grip)), std::memcpy(t.tip, tip, sizeof(t.tip));
    if (t.moved && dt > 1e-4f)
        for (int k = 0; k < 3; ++k) {  // (a leap is no speed)
            const float a = (grip[k] - t.gripWas[k]) / dt, b = (tip[k] - t.tipWas[k]) / dt;
            t.speed[0][k] += ((std::fabs(a) < 12.0f ? a : 0.0f) - t.speed[0][k]) * 0.6f, t.speed[1][k] += ((std::fabs(b) < 20.0f ? b : 0.0f) - t.speed[1][k]) * 0.6f;
        }
    std::memcpy(t.gripWas, grip, sizeof(t.gripWas)), std::memcpy(t.tipWas, tip, sizeof(t.tipWas));
    t.moved = true;
    float level[3] = {tip[0] - grip[0], 0.0f, tip[2] - grip[2]};
    const float reach = std::sqrt(level[0] * level[0] + level[2] * level[2]);
    if (reach > 0.02f) {
        level[0] /= reach, level[2] /= reach;
        std::memcpy(t.level, level, sizeof(level));
    } else if (t.level[0] == 0.0f && t.level[2] == 0.0f) {
        t.level[2] = -1.0f;
    }
    const float* const m = pose;
    // (Its own numbers: along = p.z * along[2] + ...: three products a point for each of along, aside and up.)
    float al[4], as[4];
    for (int c = 0; c < 4; ++c)
        al[c] = m[c] * t.level[0] + m[8 + c] * t.level[2], as[c] = m[c] * t.level[2] - m[8 + c] * t.level[0];
    al[3] -= grip[0] * t.level[0] + grip[2] * t.level[2], as[3] -= grip[0] * t.level[2] - grip[2] * t.level[0];
    float least = 1e9f, most = -1e9f;
    for (int i = 0; i < n; ++i) {
        const float* p = outline[i];
        const float a = al[0] * p[0] + al[1] * p[1] + al[2] * p[2] + al[3];
        least = a < least ? a : least, most = a > most ? a : most;
    }
    if (!(most - least < 3.0f))
        return;
    t.first = least;
    t.bins = static_cast<int>((most - least) / kBin) + 1;
    t.bins = t.bins > kBins ? kBins : t.bins;
    for (int i = 0; i < t.bins; ++i)
        t.bin[i].n = 0;
    for (int i = 0; i < n; ++i) {
        const float* p = outline[i];
        const float a = al[0] * p[0] + al[1] * p[1] + al[2] * p[2] + al[3], x = as[0] * p[0] + as[1] * p[1] + as[2] * p[2] + as[3], y = m[4] * p[0] + m[5] * p[1] + m[6] * p[2] + m[7];
        int k = static_cast<int>((a - least) / kBin);
        k = k < 0 ? 0 : k >= t.bins ? t.bins - 1 : k;
        Bin& b = t.bin[k];
        const short of = static_cast<short>(i);
        if (!b.n++) {
            for (int j = 0; j < 3; ++j)
                b.y[j] = y, b.of[j] = of;
            b.x[0] = b.x[1] = b.x[2] = b.x[3] = x;
            continue;
        }
        if (x < b.x[0] - 0.002f || (x < b.x[0] + 0.002f && y < b.y[0]))
            b.x[0] = x, b.y[0] = y, b.of[0] = of;
        if (x > b.x[3] + 0.002f || (x > b.x[3] - 0.002f && y < b.y[2]))
            b.x[3] = x, b.y[2] = y, b.of[2] = of;
        if (y < b.y[1] - 0.003f)
            b.x[1] = b.x[2] = x;
        else if (y < b.y[1] + 0.003f)
            b.x[1] = x < b.x[1] ? x : b.x[1], b.x[2] = x > b.x[2] ? x : b.x[2];
        if (y < b.y[1])
            b.y[1] = y, b.of[1] = of;
    }
}

inline float Along(const Tops& t, const float* at) { return (at[0] - t.grip[0]) * t.level[0] + (at[2] - t.grip[2]) * t.level[2]; }
inline float Aside(const Tops& t, const float* at) { return (at[0] - t.grip[0]) * t.level[2] - (at[2] - t.grip[2]) * t.level[0]; }

// What a ray straight down says: from there down to there, it met something that carries (hit) at that place with that normal, or nothing.
inline void Note(Tops& t, const float* from, const float* to, bool hit, const float* point, const float* normal, bool floor, unsigned long long seen) {
    const float* const at = hit ? point : to;
    if (!(std::fabs(at[0]) + std::fabs(at[1]) + std::fabs(at[2]) < 1e6f))
        return;
    int put = -1;
    bool gone = false;
    float goneAt = 0.0f;
    for (int i = 0; i < t.n;) {
        Sample& o = t.s[i];
        const float dx = o.at[0] - at[0], dz = o.at[2] - at[2], d = dx * dx + dz * dz;
        const bool same = o.hit == hit && (!hit || std::fabs(o.at[1] + o.slope[0] * -dx + o.slope[1] * -dz - at[1]) < kSame);
        // (Only what's between where it began and where it ended is told of.)
        const bool told = o.hit ? o.at[1] < from[1] - 0.003f && o.at[1] > to[1] + 0.003f : hit ? point[1] < o.from && point[1] > o.at[1] : true;
        if (o.seen > seen && d < 0.006f * 0.006f && same)
            return;
        // (An edge between the two, that near: both are true.)
        if (o.seen <= seen && (same ? d < 0.006f * 0.006f : told && d < 0.0005f * 0.0005f)) {
            // (What was there is gone: it broke, or was moved. All of it, what wasn't seen a moment ago.)
            if (o.hit && !same)
                gone = true, goneAt = o.at[1];
            t.s[i] = t.s[--t.n];
            continue;
        }
        // (One more of the same near by, no edge between it and what isn't: the old one's place is this one's.)
        const float room = o.edge ? 0.006f : 0.035f;  // (where there's nothing, and nothing near: a few are enough)
        if (same && d < room * room && o.seen <= seen && (put < 0 || o.seen < t.s[put].seen) && !(o.limit > 0.0f && o.limit < kAbout && o.limit * o.limit < d))
            put = i;
        ++i;
    }
    for (int i = 0; i < t.n && gone;) {
        const Sample& o = t.s[i];
        if (o.hit && o.seen + 120 < seen && std::fabs(o.at[1] - goneAt) < 0.05f && std::fabs(o.at[0] - at[0]) + std::fabs(o.at[2] - at[2]) < 0.60f)
            t.s[i] = t.s[--t.n], put = -1;
        else
            ++i;
    }
    if (put < 0 && t.n < kSamples)
        put = t.n++;
    if (put < 0) {
        // (No room: the oldest of those that say least, beside the gun, nothing there and nothing near; an edge's under it last. What was asked for a moment ago stays that long: Doubt's, 11 cm to its side, was the next one's room each time.)
        const auto worth = [&](const Sample& o) {
            const float a = Along(t, o.at) - t.first, x = Aside(t, o.at);
            const bool its = o.seen + 120 > seen || (a > -0.02f && a < static_cast<float>(t.bins) * kBin + 0.02f && std::fabs(x) < 0.05f);
            return o.seen + (o.edge ? 1500u : o.hit ? 500u : 0u) + (its ? 3000u : 0u);
        };
        put = 0;
        for (int i = 1; i < t.n; ++i)
            if (worth(t.s[i]) < worth(t.s[put]))
                put = i;
    }
    Sample& s = t.s[put];
    s = Sample{};
    s.hit = hit, s.floor = hit && floor, s.from = from[1], s.seen = seen, s.about = kAbout;
    std::memcpy(s.at, at, sizeof(s.at));
    if (hit && normal[1] > 0.5f)
        s.slope[0] = -normal[0] / normal[1], s.slope[1] = -normal[2] / normal[1];
}

// What's old is gone, or far from the gun; how far round each of the rest is the same.
// (push: how far from the hands it was drawn: what's round it there is kept as well.)
inline void Settle(Tops& t, unsigned long long now, const float* push = nullptr) {
    t.now = now;
    const float pa = push ? push[0] * t.level[0] + push[2] * t.level[2] : 0.0f, px = push ? push[0] * t.level[2] - push[2] * t.level[0] : 0.0f;
    const float ahead = pa > 0.0f ? pa : 0.0f, behind = pa < 0.0f ? -pa : 0.0f, right = px > 0.0f ? px : 0.0f, left = px < 0.0f ? -px : 0.0f;
    // (As far round it as it may go in what's left of that.)
    const float fast = std::sqrt(std::fmax(t.speed[0][0] * t.speed[0][0] + t.speed[0][2] * t.speed[0][2], t.speed[1][0] * t.speed[1][0] + t.speed[1][2] * t.speed[1][2]));
    const float round = 0.12f + (fast < 2.0f ? fast : 2.0f) * 0.12f;
    for (int i = 0; i < t.n;) {
        Sample& s = t.s[i];
        const float a = Along(t, s.at) - t.first, x = Aside(t, s.at);
        if (now > s.seen + kKept || a < -round - behind || a > static_cast<float>(t.bins) * kBin + round + ahead || x > round + 0.04f + right || x < -round - 0.04f - left) {
            s = t.s[--t.n];
            continue;
        }
        s.about = s.limit > 0.0f && s.limit < kAbout ? s.limit : kAbout, s.edge = s.limit > 0.0f;
        t.a[i] = a, t.x[i] = x, t.order[i] = static_cast<short>(i);
        ++i;
    }
    std::sort(t.order, t.order + t.n, [&](short p, short q) { return t.a[p] < t.a[q]; });
    for (int m = 0; m < t.n; ++m) {
        Sample& p = t.s[t.order[m]];
        const float a = t.a[t.order[m]], x = t.x[t.order[m]];
        for (int k = m + 1; k < t.n; ++k) {
            const int j = t.order[k];
            const float da = t.a[j] - a, dx = t.x[j] - x;
            if (da > 0.075f)
                break;
            const float d = da * da + dx * dx;
            if (d >= 0.075f * 0.075f)
                continue;
            Sample& q = t.s[j];
            // (The higher of them is what carries.)
            Sample &high = p.hit && (!q.hit || p.at[1] > q.at[1]) ? p : q, &low = &high == &p ? q : p;
            if (!high.hit || !(low.from > high.at[1] + 0.003f) || !(low.at[1] < high.at[1] + high.slope[0] * (low.at[0] - high.at[0]) + high.slope[1] * (low.at[2] - high.at[2]) - kSame))
                continue;
            low.edge = high.edge = true;
            if (d < high.about * high.about / (0.6f * 0.6f)) {
                const float to = 0.6f * std::sqrt(d);
                high.about = high.limit = to > 0.001f ? to : 0.001f;
            }
        }
    }
}

// How high the gun must be over where the hands have it (up: it's that much higher already) for the tops of one kind (the floor he's on; all others); where: the place that lies on it, plane: the top there.
inline float Need(Tops& t, bool floor, float up, float* where, float* plane, float* slope) {
    float need = 0.0f;
    t.best = -1, t.lies[floor] = false;
    if (!t.was || !t.outline)
        return 0.0f;
    const float reach = Along(t, t.tip), ahead[2] = {t.speed[0][0] * t.level[0] + t.speed[0][2] * t.level[2], t.speed[1][0] * t.level[0] + t.speed[1][2] * t.level[2]},
                aside[2] = {t.speed[0][0] * t.level[2] - t.speed[0][2] * t.level[0], t.speed[1][0] * t.level[2] - t.speed[1][2] * t.level[0]};
    const bool rises = t.speed[0][1] > 0.05f;
    // (What lay on a top just now, or hangs no lower than what did, isn't beside it, nor under it, as long as the barrel is over it: up out of it again.)
    const bool lay = !floor && t.layAt && t.now <= t.layAt + kLain;
    float drop = 0.0f, high = 0.0f, holds = -1.0f;  // (that of the place that lies on it now)
    // Whether that part of the gun was over a top so high, as it was drawn.
    const auto over = [&](int of, float h, float off, float about) {
        const float* const p = t.outline[of];
        const float *const m = t.drawn + 4, y = m[0] * p[0] + m[1] * p[1] + m[2] * p[2] + m[3];
        const float ga = p[2] * m[2] + m[3] + m[0] * t.bore[0] + m[1] * t.bore[1];  // (its barrel's line over that place)
        // (One no ray has met right there isn't ridden onto: beside a thing, coming up.)
        const bool is = h < ga && (h <= y + (rises && off > 0.004f - about ? 0.01f : t.ride) || (lay && ga - y <= t.layDrop + 0.01f && std::fabs(h - t.layHigh) <= kLainSame));
        if (is)
            drop = ga - y, high = h;
        return is;
    };
    // (The highest a top may be for each bin's three places, over()'s own: what's higher is done with at once.)
    static thread_local float cap[kBins][3], caps[kBins];
    for (int k = 0; k < t.bins; ++k) {
        caps[k] = -1e9f;
        for (int j = 0; j < 3 && t.bin[k].n; ++j) {
            const float* const p = t.outline[t.bin[k].of[j]];
            const float *const m = t.drawn + 4, y = m[0] * p[0] + m[1] * p[1] + m[2] * p[2] + m[3] + (t.ride > 0.01f ? t.ride : 0.01f), ga = p[2] * m[2] + m[3] + m[0] * t.bore[0] + m[1] * t.bore[1];
            const float again = lay && ga - y <= t.layDrop + 0.01f - (t.ride > 0.01f ? t.ride : 0.01f) && t.layHigh + kLainSame > y ? t.layHigh + kLainSame : y;
            cap[k][j] = again < ga ? again : ga, caps[k] = cap[k][j] > caps[k] ? cap[k][j] : caps[k];
        }
    }
    // A top at a height from there to there aside of the barrel's line, so far on from that bin along it, the same so far round: each of the bin's three places, its lowest and its sides.
    const auto at = [&](int k, float from, float to, float h, float on, float about, float slopeOn, float slopeAside, int i) {
        const Bin& b = t.bin[k];
        for (int j = 0; j < 3; ++j) {
            const int turn = j == 0 ? 1 : j == 1 ? 0 : 2;  // (its lowest first)
            const float y = b.y[turn];
            if (slopeOn == 0.0f && slopeAside == 0.0f && (h - y - up + kGap <= need || h > cap[k][turn]))
                continue;
            const float lo = turn == 0 ? b.x[0] : turn == 1 ? b.x[1] : b.x[3], hi = turn == 1 ? b.x[2] : lo;
            const float dx = lo > to ? lo - to : hi < from ? hi - from : 0.0f;
            const float apart = std::sqrt(on * on + dx * dx), off = apart - about;
            float H = h, less = 0.0f;
            if (off > 0.0f) {  // (before an edge: so much lower as it can still rise till it's there)
                const float share = reach > 0.05f ? (t.first + (static_cast<float>(k) + 0.5f) * kBin) / reach : 0.0f;
                const float toward = -(on * (ahead[0] + (ahead[1] - ahead[0]) * share) + dx * (aside[0] + (aside[1] - aside[0]) * share)) / apart;
                if (!(toward > 0.05f))
                    continue;
                less = off * kRise / toward;
                if (less > t.ride)
                    continue;
            }
            if (slopeOn != 0.0f || slopeAside != 0.0f)
                H += (slopeOn * on + slopeAside * dx) * (off > 0.0f ? about / (off + about) : 1.0f);
            const float more = H - less - y - up + kGap;
            if (more > need && over(b.of[turn], H, off, about)) {
                need = more, t.best = i, holds = (static_cast<float>(k) + 0.5f) * kBin;
                const float a = t.first + (static_cast<float>(k) + 0.5f) * kBin, x = lo > to ? lo : hi < from ? hi : lo > from ? lo : from < hi ? from : hi;
                where[0] = t.grip[0] + t.level[0] * a + t.level[2] * x, where[1] = y + up, where[2] = t.grip[2] + t.level[2] * a - t.level[0] * x;
            }
        }
    };
    struct Flat {
        float a, x, h;
        int i;
    } flat[kSamples];
    int n = 0;
    const float far_ = kAbout + 0.06f, end = static_cast<float>(t.bins) * kBin;
    for (int m = 0; m < t.n; ++m) {
        const int i = t.order[m];
        if (const Sample& s = t.s[i]; s.hit && s.floor == floor)
            flat[n++] = {t.a[i], t.x[i], s.at[1], i};
    }
    // (The gun's lowest from each bin on, as far as one place or two can reach: most of them say no more than is known already, and are done with at that.)
    constexpr int kWindow = static_cast<int>((kSlit + 2.0f * kAbout + 0.02f) / kBin) + 2;
    float lowest[kBins];
    for (int k = 0; k < t.bins; ++k) {
        lowest[k] = 1e9f;
        for (int d = k; d < k + kWindow && d < t.bins; ++d)
            lowest[k] = t.bin[d].n && t.bin[d].y[1] < lowest[k] ? t.bin[d].y[1] : lowest[k];
    }
    // Round each place a ray met it, and the rise before that.
    for (int i = 0; i < n; ++i) {
        const Flat& f = flat[i];
        const Sample& s = t.s[f.i];
        if (f.a < -far_ || f.a > end + far_)
            continue;
        int k0 = static_cast<int>((f.a - far_) / kBin), k1 = static_cast<int>((f.a + far_) / kBin);
        k0 = k0 < 0 ? 0 : k0, k1 = k1 >= t.bins ? t.bins - 1 : k1;
        const float sa = s.slope[0] * t.level[0] + s.slope[1] * t.level[2], sx = s.slope[0] * t.level[2] - s.slope[1] * t.level[0];
        if (sa == 0.0f && sx == 0.0f && (k0 >= t.bins || k1 - k0 < kWindow) && (k0 >= t.bins || f.h - lowest[k0] - up + kGap <= need))
            continue;
        for (int k = k0; k <= k1; ++k) {
            if (!t.bin[k].n || (sa == 0.0f && sx == 0.0f && s.at[1] > caps[k]))
                continue;
            float on = (static_cast<float>(k) + 0.5f) * kBin - f.a;
            on = on > 0.5f * kBin ? on - 0.5f * kBin : on < -0.5f * kBin ? on + 0.5f * kBin : 0.0f;
            at(k, f.x, f.x, s.at[1], on, s.about, sa, sx, f.i);
        }
    }
    // Between two of one height near each other: a slit is glided over.
    for (int i = 0; i < n; ++i) {
        const Flat* const p = &flat[i];
        const int first = p->a < 0.0f ? 0 : static_cast<int>(p->a / kBin);
        if (first >= t.bins)
            break;
        const float last = p->a + kSlit + 2.0f * kAbout;
        for (int j = i + 1; j < n; ++j) {
            const Flat* const q = &flat[j];
            if (q->a > last)
                break;
            const float highest = p->h > q->h ? p->h : q->h, da = q->a - p->a, dx = q->x - p->x, dh = p->h - q->h;
            constexpr float kFar = kSlit + 2.0f * kAbout;
            if (!(static_cast<int>(highest - lowest[first] - up + kGap > need) & static_cast<int>(da * da + dx * dx <= kFar * kFar) & static_cast<int>(dh * dh < 0.07f * 0.07f)))  // (one question of the three: most say no, in no order)
                continue;
            const float wide = kSlit + t.s[p->i].about + t.s[q->i].about;  // (from edge to edge)
            if (da * da + dx * dx > wide * wide || std::fabs(p->h - q->h) > kSame + 0.12f * std::fabs(da) + 0.12f * std::fabs(dx))
                continue;
            const Sample &S = t.s[p->i], &R = t.s[q->i];
            // (One top by its slope too: a step's edge isn't a slope.)
            if (std::fabs(p->h + S.slope[0] * (R.at[0] - S.at[0]) + S.slope[1] * (R.at[2] - S.at[2]) - q->h) > kSame)
                continue;
            const float about = S.about < R.about ? S.about : R.about, len = q->a - p->a;
            int k0 = static_cast<int>(p->a / kBin), k1 = static_cast<int>(q->a / kBin);
            if (p->a < 0.0f)
                k0 = 0;
            k1 = k1 >= t.bins ? t.bins - 1 : k1;
            for (int k = k0; k <= k1; ++k) {
                if (!t.bin[k].n || (p->h < q->h ? p->h : q->h) > caps[k] || highest - t.bin[k].y[1] - up + kGap <= need)
                    continue;
                // (The piece of the line between them that's in this bin, aside.)
                float u = len > 1e-4f ? (static_cast<float>(k) * kBin - p->a) / len : 0.0f, v = len > 1e-4f ? (static_cast<float>(k + 1) * kBin - p->a) / len : 1.0f;
                u = u < 0.0f ? 0.0f : u > 1.0f ? 1.0f : u, v = v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
                float xa = p->x + (q->x - p->x) * u, xb = p->x + (q->x - p->x) * v, ha = p->h + (q->h - p->h) * u, hb = p->h + (q->h - p->h) * v;
                if (xa > xb)
                    std::swap(xa, xb);
                at(k, xa, xb, ha > hb ? ha : hb, 0.0f, about, 0.0f, 0.0f, p->i);
            }
        }
    }
    t.lies[floor] = t.best >= 0;
    if (!floor && t.best >= 0)
        t.holds = holds;
    // (Its lowest that lay on that top: what hangs less low lies on it after that for a while, the lowest is still the one that did.)
    if (!floor && t.best >= 0 && (!lay || std::fabs(high - t.layHigh) > kLainSame || drop >= t.layDrop - 0.01f))
        t.layAt = t.now, t.layHigh = high, t.layDrop = drop;
    if (t.best >= 0) {
        std::memcpy(t.lain[floor], where, sizeof(t.lain[floor]));
        const Sample& s = t.s[t.best];
        std::memcpy(plane, s.at, sizeof(s.at)), std::memcpy(slope, s.slope, sizeof(s.slope));
    }
    return need;
}

// ... and where it was drawn as well, so far beside the hands' place (push, level): a thing at its side holds it back over one desk while his hand is past that desk's end already. The higher of the two;
// there no higher than it is (most): it's held, not lifted.
inline float NeedBoth(Tops& t, const float* push, float most, float up, float* where, float* plane, float* slope) {
    const float need = Need(t, false, up, where, plane, slope);
    if (!t.was || !(most > need) || !(push[0] * push[0] + push[2] * push[2] > kAway * kAway))
        return need;
    const float pa = push[0] * t.level[0] + push[2] * t.level[2], px = push[0] * t.level[2] - push[2] * t.level[0];
    const int best = t.best;
    const bool lies = t.lies[0];
    float lain[3], at[3], its[3], leans[2];
    std::memcpy(lain, t.lain[0], sizeof(lain));
    for (int i = 0; i < t.n; ++i)
        t.a[i] -= pa, t.x[i] -= px;
    const float there = std::fmin(Need(t, false, up, at, its, leans), most);
    for (int i = 0; i < t.n; ++i)
        t.a[i] += pa, t.x[i] += px;
    if (t.best < 0 || !(there > need)) {
        t.best = best, t.lies[0] = lies;
        std::memcpy(t.lain[0], lain, sizeof(lain));
        return need;
    }
    std::memcpy(where, at, sizeof(at)), std::memcpy(plane, its, sizeof(its)), std::memcpy(slope, leans, sizeof(leans));
    t.lain[0][0] += push[0], t.lain[0][2] += push[2];
    return there;
}
// What isn't known isn't free. The gun lay on a top (its plane: a place of it, its slope) and nothing known holds it there any more: is it known that there's nothing under it? One place every kPost along
// it, the lowest there, of what would come under that plane now and was over it as it was drawn: a ray that went down there, or met something, tells; where none did the gun stays as high as it was, and
// that's asked first (doubt). On his way it's what comes next that counts, so far as a slit is wide: over the slit itself all is known, and what's past it isn't. Returned: how high it must stay for those;
// 0 none. (Comrades' office, 2026-12-24: over the next desk before any ray had met that, 8 cm in it for two pictures.)
inline float Doubt(Tops& t, const float* plane, const float* slope, float up, float enough, float* where) {
    t.doubts = 0;
    if (!t.was || !t.outline)
        return 0.0f;
    float held = 0.0f;
    const int step = static_cast<int>(kPost / kBin);
    const float* const m = t.drawn + 4;
    const float reach = Along(t, t.tip);
    struct Post {
        float most, a, x, y, half;
        bool its;
    } post[kBins / 4 + 2];
    int posts = 0;
    // (And, as he goes along the desks, the very place that lay on it: a magazine's lowest may hang before their edge, where there's nothing to know, and its front corner be what lies on them. 2026-12-24, 15:56:43.
    //  Only then: walking back from a desk, or let down past its edge, the gun hung up to 11 cm over it for as long as that place wasn't known.)
    const float pace = std::sqrt(t.speed[0][0] * t.speed[0][0] + t.speed[0][2] * t.speed[0][2]);
    const bool sideways = pace > 0.15f && std::fabs(t.speed[0][0] * t.level[2] - t.speed[0][2] * t.level[0]) > 0.7f * pace;
    const int its = sideways && t.holds >= 0.0f ? static_cast<int>(t.holds / kBin) : -1;
    for (int from = its < 0 ? 0 : -step; from < t.bins; from += step) {
        float most = enough, x = 0.0f, a = 0.0f, y = 0.0f, half = 0.0f;
        bool any = false;
        for (int k = from < 0 ? its : from; k < (from < 0 ? its + 1 : from + step) && k < t.bins; ++k) {
            const Bin& b = t.bin[k];
            if (!b.n)
                continue;
            const float on = t.first + (static_cast<float>(k) + 0.5f) * kBin, mid = 0.5f * (b.x[1] + b.x[2]);
            const float px = t.grip[0] + t.level[0] * on + t.level[2] * mid, pz = t.grip[2] + t.level[2] * on - t.level[0] * mid;
            const float H = plane[1] + slope[0] * (px - plane[0]) + slope[1] * (pz - plane[2]), need = H - b.y[1] - up + kGap;
            if (need <= most)
                continue;
            const float *const p = t.outline[b.of[1]], drawn = m[0] * p[0] + m[1] * p[1] + m[2] * p[2] + m[3];
            if (drawn < H - 0.02f)  // (it wasn't over it)
                continue;
            most = need, any = true, x = mid, a = on - t.first, y = b.y[1], half = 0.5f * (b.x[2] - b.x[1]);
        }
        if (any && posts < static_cast<int>(sizeof(post) / sizeof(post[0])))
            post[posts++] = {most, a, x, y, half, from < 0};
    }
    std::sort(post, post + posts, [](const Post& p, const Post& q) { return p.most > q.most; });  // (what holds it highest first: known, it comes down as far as the next)
    for (int k = 0; k < posts; ++k) {
        const Post& p = post[k];
        const float share = reach > 0.05f ? std::fmin(std::fmax((t.first + p.a) / reach, 0.0f), 1.0f) : 0.0f;
        const float vx = t.speed[0][0] + (t.speed[1][0] - t.speed[0][0]) * share, vz = t.speed[0][2] + (t.speed[1][2] - t.speed[0][2]) * share, fast = std::sqrt(vx * vx + vz * vz);
        const bool goes = fast > 0.15f;
        const float on = goes ? (vx * t.level[0] + vz * t.level[2]) / fast : 0.0f, off = goes ? (vx * t.level[2] - vz * t.level[0]) / fast : 0.0f;  // (his way: along the gun, aside of it)
        const float along = std::fmax(kPostAlong, std::fabs(on) * fast * t.pic), aside = std::fmax(kPostAside, std::fabs(off) * fast * t.pic);  // (at a sprint a picture is 8 cm)
        const float own = std::fmax(kPostOwn, std::fabs(on) * fast * t.pic);
        bool open = false;
        for (int j = 0; j < (goes && (k == 0 || p.its) ? static_cast<int>(sizeof(kPostOn) / sizeof(kPostOn[0])) : 1); ++j) {
            const float far_ = !goes ? 0.0f : std::fmax(kPostOn[j], fast * 1.5f * t.pic), a = p.a + on * far_, x = p.x + off * (far_ + p.half);
            bool known = false;
            for (int i = 0; i < t.n && !known; ++i)
                known = std::fabs(t.a[i] - a) < (p.its ? own : along) && std::fabs(t.x[i] - x) < aside;
            if (known)
                continue;
            open = true;
            if (t.doubts < kDoubts)
                t.doubt[t.doubts][0] = t.grip[0] + t.level[0] * (a + t.first) + t.level[2] * x, t.doubt[t.doubts++][1] = t.grip[2] + t.level[2] * (a + t.first) - t.level[0] * x;
        }
        if (!open || held > 0.0f)
            continue;
        held = p.most, where[0] = t.grip[0] + t.level[0] * (p.a + t.first) + t.level[2] * p.x, where[1] = p.y + up, where[2] = t.grip[2] + t.level[2] * (p.a + t.first) - t.level[0] * p.x;
    }
    return held;
}

// Whether a place of a top is under the gun as it was drawn: its barrel's line over it.
inline bool Under(const Tops& t, const float* point) {
    if (!t.was || !(std::fabs(t.drawn[2]) + std::fabs(t.drawn[10]) > 0.1f))
        return false;
    const float *const m = t.drawn, x = m[3] + m[0] * t.bore[0] + m[1] * t.bore[1], z = m[11] + m[8] * t.bore[0] + m[9] * t.bore[1];  // (where that line begins)
    const float along = ((point[0] - x) * m[2] + (point[2] - z) * m[10]) / (m[2] * m[2] + m[10] * m[10]);
    return m[7] + m[4] * t.bore[0] + m[5] * t.bore[1] + m[6] * along > point[1];
}
// The height of the top that begins just behind a face (at a place on it, its way out): the front's own upper end. False: none known.
inline bool Behind(const Tops& t, const float* at, const float* out, float most, float& height) {
    float best = 1e9f;
    for (int i = 0; i < t.n; ++i) {
        const Sample& s = t.s[i];
        const float dx = s.at[0] - at[0], dz = s.at[2] - at[2], in = -(dx * out[0] + dz * out[2]), aside = std::fabs(dx * out[2] - dz * out[0]);
        if (s.hit && in > -0.01f && in < 0.05f && aside < 0.08f && s.at[1] > at[1] && s.at[1] < at[1] + most && in + aside < best)
            best = in + aside, height = s.at[1];
    }
    return best < 1.0f;
}
// A top known at a place of that height.
inline bool Known(const Tops& t, const float* point) {
    for (int i = 0; i < t.n; ++i) {
        const Sample& s = t.s[i];
        const float dx = point[0] - s.at[0], dz = point[2] - s.at[2];
        if (s.hit && dx * dx + dz * dz < 0.10f * 0.10f && std::fabs(s.at[1] + s.slope[0] * dx + s.slope[1] * dz - point[1]) < 0.02f)
            return true;
    }
    return false;
}

// Where it's drawn: pose, and so far from that.
inline void Drawn(Tops& t, const float* pose, const float* push) {
    std::memcpy(t.drawn, pose, sizeof(t.drawn));
    for (int k = 0; k < 3; ++k)
        t.drawn[k * 4 + 3] += push[k];
    t.was = true;
}

// The rays for the next pictures, most at the most: from, to. push: how far from the hands it's drawn.
inline int Asks(Tops& t, const float* push, unsigned long long now, int most, float (*from)[3], float (*to)[3]) {
    if (!t.outline || t.bins <= 0)
        return 0;
    const float reach = Along(t, t.tip), whole = static_cast<float>(t.bins) * kBin;
    const auto bore = [&](float a) { return t.grip[1] + (t.tip[1] - t.grip[1]) * (reach > 0.05f ? (a < 0.0f ? 0.0f : a > reach ? reach : a) / reach : 0.0f); };
    const auto binAt = [&](float a) {
        int k = static_cast<int>((a - t.first) / kBin);
        k = k < 0 ? 0 : k >= t.bins ? t.bins - 1 : k;
        for (int d = 0; d < 12 && !t.bin[k].n; ++d)
            k = k + 1 < t.bins ? k + 1 : k - 1;
        return k;
    };
    t.near_ = false;
    for (int i = 0; i < t.n && !t.near_; ++i)
        if (const Sample& s = t.s[i]; s.hit) {
            const Bin& b = t.bin[binAt(Along(t, s.at))];
            t.near_ = b.n && s.at[1] > b.y[1] + push[1] - 0.12f - (t.speed[0][1] < 0.0f ? -t.speed[0][1] * 0.12f : 0.0f);
        }
    int n = 0;
    most = most > kAsks ? kAsks : most;
    if (!t.near_ && most > 1 && std::fmin(t.speed[0][1], t.speed[1][1]) > -0.12f)  // (nothing near, and it isn't on its way down)
        most = ++t.idle % 4 ? 1 : 0;
    // (x: aside, in the world's own; the place as it'll be there: the gun's own way on. share: of the way from the hands' place to where it's drawn.)
    const auto ask = [&](float px, float pz, float share = 1.0f) {
        for (int i = 0; i < kAskedMost && n < most; ++i)
            if (now < t.latelyAt[i] + 60 && std::fabs(t.lately[i][0] - px) + std::fabs(t.lately[i][2] - pz) < 0.006f)
                return;
        if (n >= most)
            return;
        const float p[3] = {px, 0.0f, pz}, a = Along(t, p) - (push[0] * t.level[0] + push[2] * t.level[2]) * share;
        const Bin& b = t.bin[binAt(a)];
        if (!b.n)
            return;
        const float up = bore(a), low = b.y[1], down = t.speed[0][1] < t.speed[1][1] ? t.speed[0][1] : t.speed[1][1];
        from[n][0] = to[n][0] = px, from[n][2] = to[n][2] = pz;
        from[n][1] = (up > low + 0.03f ? up : low + 0.03f) + push[1] + 0.02f;
        to[n][1] = low + push[1] - 0.12f + (down < 0.0f ? (down < -3.0f ? -3.0f : down) * 0.15f : 0.0f);
        const int k = t.asked++ % kAskedMost;
        t.lately[k][0] = px, t.lately[k][2] = pz, t.latelyAt[k] = now;
        ++n;
    };
    // What isn't known at all, under the hands' place, and as it'll be there two pictures on (the answer is one late, or two).
    for (int i = 0; i < t.doubts; ++i)
        ask(t.doubt[i][0] + t.speed[0][0] * 2.0f * t.pic, t.doubt[i][1] + t.speed[0][2] * 2.0f * t.pic, 0.0f);
    // Right under the place that lies on something: is there anything?
    for (const int k : {0, 1}) {
        bool known = !t.lies[k] || n >= most;
        const float px = t.lain[k][0], pz = t.lain[k][2];
        for (int i = 0; i < t.n && !known; ++i)
            known = now < t.s[i].seen + 250 && std::fabs(t.s[i].at[0] - px) + std::fabs(t.s[i].at[2] - pz) < 0.004f;
        if (!known)
            ask(px, pz);
    }
    // The top it lies on, still there?
    if (t.best >= 0 && t.best < t.n && most > 2 && now > t.s[t.best].seen + 90)
        ask(t.s[t.best].at[0], t.s[t.best].at[2]);
    // Between what's a top and what isn't, right by the gun: the widest of what isn't known first.
    static thread_local struct Edge {
        float least, mx, mz;
    } edge[kSamples];
    int edges = 0;
        for (int m = 0; m < t.n && n < most - 2; ++m) {
            const Sample& s = t.s[t.order[m]];
            if (!s.hit)
                continue;
            const float a = t.first + t.a[t.order[m]] - push[0] * t.level[0] - push[2] * t.level[2], x = t.x[t.order[m]] - push[0] * t.level[2] + push[2] * t.level[0];
            const Bin& b = t.bin[binAt(a)];
            if (a < t.first - 0.08f || a > t.first + whole + 0.08f || x < b.x[0] - 0.05f || x > b.x[3] + 0.05f || s.at[1] < b.y[1] + push[1] - 0.10f)
                continue;
            float least = kSlit;
            const Sample* its = nullptr;
            for (int k = m, way = -1; way < 2; way += 2, k = m)
              for (k += way; k >= 0 && k < t.n && std::fabs(t.a[t.order[k]] - t.a[t.order[m]]) < least; k += way) {
                const Sample& o = t.s[t.order[k]];
                const float dx = o.at[0] - s.at[0], dz = o.at[2] - s.at[2], d = std::sqrt(dx * dx + dz * dz);
                if (d < least && o.from > s.at[1] + 0.003f && o.at[1] < s.at[1] + s.slope[0] * dx + s.slope[1] * dz - kSame)
                    least = d, its = &o;
            }
            if (!its || least <= kFine)
                continue;
            // (What's right by the place that lies on something first.)
            for (const int k : {0, 1})
                if (t.lies[k] && (s.at[0] - t.lain[k][0]) * (s.at[0] - t.lain[k][0]) + (s.at[2] - t.lain[k][2]) * (s.at[2] - t.lain[k][2]) < 0.05f * 0.05f)
                    least += 1.0f;
            edge[edges++] = {least, 0.5f * (s.at[0] + its->at[0]), 0.5f * (s.at[2] + its->at[2])};
        }
    for (int turn = 0; turn < 3 && n < most - 2; ++turn) {
        float widest = 0.0f;
        const Edge* A = nullptr;
        for (int e = 0; e < edges; ++e) {
            const float least = edge[e].least, mx = edge[e].mx, mz = edge[e].mz;
            if (least <= widest)
                continue;
            bool lately = false;
            for (int k = 0; k < kAskedMost; ++k)
                lately = lately || (now < t.latelyAt[k] + 60 && std::fabs(t.lately[k][0] - mx) + std::fabs(t.lately[k][2] - mz) < 0.006f);
            if (!lately)
                widest = least, A = &edge[e];
        }
        if (!A)
            break;
        ask(A->mx, A->mz);
    }
    float lowest = 1e9f;
    for (int k = 0; k < t.bins; ++k)
        lowest = t.bin[k].n && t.bin[k].y[1] < lowest ? t.bin[k].y[1] : lowest;
    // And where the least is known: of a few places each time the one furthest from what is. (Drawn beside the hands' place: there, here, and on the way.)
    const bool apart = push[0] * push[0] + push[2] * push[2] > kAway * kAway;
    for (int guard = 0; guard < 2 * kAsks && n < most; ++guard) {
        float best = -1.0f, bx = 0.0f, bz = 0.0f, bs = 1.0f;
        for (int c = 0; c < 5; ++c) {
            const unsigned h = t.turn++;
            const float u = std::fmod(static_cast<float>(h % 4096u) * 0.61803399f, 1.0f), v = std::fmod(static_cast<float>(h % 4096u) * 0.75487767f, 1.0f), when = std::fmod(static_cast<float>(h % 4096u) * 0.56984029f, 1.0f) * kLeadTime;
            const float a = t.first - 0.03f + u * (whole + 0.06f);
            const Bin& b = t.bin[binAt(a)];
            if (!b.n)
                continue;
            const float x = b.x[0] - 0.015f + v * (b.x[3] - b.x[0] + 0.03f), share = reach > 0.05f ? a / reach : 0.0f;
            const float part = !apart ? 1.0f : h % 3 == 0 ? 0.0f : h % 3 == 1 ? 1.0f : std::fmod(static_cast<float>(h % 4096u) * 0.32471796f, 1.0f);
            const float px = t.grip[0] + push[0] * part + t.level[0] * a + t.level[2] * x + (t.speed[0][0] + (t.speed[1][0] - t.speed[0][0]) * share) * when,
                        pz = t.grip[2] + push[2] * part + t.level[2] * a - t.level[0] * x + (t.speed[0][2] + (t.speed[1][2] - t.speed[0][2]) * share) * when;
            // (What hangs lowest meets a top first.)
            const float weighs = 1.0f + 6.0f * (lowest + 0.20f > b.y[1] ? lowest + 0.20f - b.y[1] : 0.0f);
            float least = 0.2f;
            for (int i = 0; i < t.n && least * weighs > best; ++i) {
                const float dx = t.s[i].at[0] - px, dz = t.s[i].at[2] - pz, d = std::sqrt(dx * dx + dz * dz) + static_cast<float>(now > t.s[i].seen ? now - t.s[i].seen : 0) * 0.00003f;
                least = d < least ? d : least;
            }
            for (int i = 0; i < kAskedMost && least * weighs > best; ++i)
                if (now < t.latelyAt[i] + 60) {
                    const float dx = t.lately[i][0] - px, dz = t.lately[i][2] - pz, d = std::sqrt(dx * dx + dz * dz);
                    least = d < least ? d : least;
                }
            least *= weighs;
            if (least > best)
                best = least, bx = px, bz = pz, bs = part;
        }
        if (best >= 0.0f)
            ask(bx, bz, bs);
    }
    return n;
}

}  // namespace guntops
