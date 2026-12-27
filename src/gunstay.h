#pragma once
// The gun on a top stays on it, however deep the hand is pushed through (solid.h's StepGun asks it, with gunslide.h; weapon.txt "solidwalk 0": without). A desk's top is a board on legs: from the
// shoulder a hand under it looks free, so gunslide.h, which goes by what's between the shoulder and the hand, let the gun slip off under it 10 to 27 cm in (seen in the game, 2026-12-23).
// Pure, solid.h's own: tools/deskguntest.cpp.
//
// What decides is where the gun was drawn the picture before. Whatever part of it was over a top then, and is under that now as the hands have it, with the top still between the two: the whole gun is
// that much higher, straight up over the hand. All the rest of it (its rays, what stops it, what it's pushed aside by) goes by the gun up there, as if the hands held it so (StepGun's own way with
// the floor). So it goes along the top with the hand, over its corners, and off it once no part of it is over the top any more: then down to the hand in gunslide.h's time for that (kOver).
//
// Where it's over a top: a ray down at the lowest place of each of its parts, from over the gun as it's drawn; between those (a rail, a board's end) one ray along under it, just below the top, from
// before its muzzle and from behind its stock in turn. A gun that came under a top from in front was never over it: nothing is known of that top here, and it's there as the hand has it.
// Nothing's remembered but where each part was drawn the last picture and what those rays last said.

#include "solid.h"

namespace solid {

inline constexpr float kStayStep = 0.02f;    // a part drawn no further under a top than this was over it
inline constexpr float kStayUnder = 0.012f;  // the ray along: so far under the top
inline constexpr float kStayPast = 0.06f;    // ... from so far past the gun's ends
inline constexpr float kStayNear = 0.12f;    // ... asked with the gun no higher over it than this
inline constexpr unsigned kStayLooks = 8;    // the places along the barrel looked down at, nothing near
inline constexpr float kStayWide = 0.018f;   // ... or that far from the last place it was met under that part
inline constexpr float kStayFlank = 0.045f;  // ... sideways as far as its hull reaches there, and no further than this
inline constexpr float kStayFront = 0.30f;   // what's met no further below the top than this ends at it: the board's front, a drawer's
inline constexpr float kStayArm = 1.15f;     // the hand on the gun up there no further from the shoulder than this: he fell, or went down a floor
inline constexpr float kStaySame = 0.04f;    // m: the same top
inline constexpr float kStayEdge = 0.01f;    // a part of it is off the top that far past its edge: clear of the board's front then
inline constexpr int kTopsLeave = 1, kTopsLeaveHand = 6, kTopsLeast = 3;  // rays: left of a fan for the hands; ... for each free one at something; the tops' own in any case
inline constexpr float kStayDoubt = 0.07f;   // seconds: the gun held on by that rule alone
inline constexpr unsigned long long kStayKept = 600;  // milliseconds: no word of it for so long
inline constexpr unsigned long long kStayUnsure = 150;  // milliseconds: nothing known under it, it stays up so long at the most
inline constexpr unsigned long long kStayOff = 150;  // milliseconds: come off it, that top is none of gunslide.h's for so long (it goes past the top's edge on its way down)

// The height of a plane at a place (the world less room.origin).
inline float PlaneAt(const World& w, const Stay::Plane& p, const float* at) {
    return p.at[1] - static_cast<float>(w.room.origin[1]) + p.slope[0] * (at[0] + static_cast<float>(w.room.origin[0]) - p.at[0]) + p.slope[1] * (at[2] + static_cast<float>(w.room.origin[2]) - p.at[2]);
}
inline Stay::Plane PlaneOf(const World& w, const float* point, const float* normal, unsigned long long at) {
    Stay::Plane p;
    p.have = true, p.seen = at;
    for (int i = 0; i < 3; ++i)
        p.at[i] = point[i] + static_cast<float>(w.room.origin[i]);
    SlopeOf(normal, p.slope);
    return p;
}
// Whether what a ray met is a top the gun is kept on here, or came off just now: none of gunslide.h's.
inline bool OnStay(const World& w, const float* point, const float* normal, unsigned long long now) {
    const Stay& s = w.slide.stay;
    if (s.whole && !s.beside && (s.have || (s.off && now - s.off <= kStayOff)) && normal[1] > kFaceUp && guntops::Known(s.tops, point) && guntops::Under(s.tops, point))
        return true;
    if (!(normal[1] > kFaceUp) || s.beside || !(s.have || (s.off && now - s.off <= kStayOff)))
        return false;
    bool same = s.top.have && std::fabs(PlaneAt(w, s.top, point) - point[1]) < kStaySame;
    for (const Stay::Plane& p : s.under)
        same = same || (p.have && std::fabs(PlaneAt(w, p, point) - point[1]) < kStaySame);
    return same || (s.tops.on && guntops::Known(s.tops, point));
}

// What's right below a top known, its board's front, a drawer's, ends at it: the gun past its edge goes down before that, not back from it as from a wall.
inline void StayEdges(World& w, unsigned long long now) {
    const Stay& s = w.slide.stay;
    const Stay::Plane& top = s.top;
    for (Patch& p : w.slide.patch) {  // (the whole gun's tops: every front that ends at one)
        if (!s.whole || s.beside || !(s.have || (s.off && now - s.off <= kStayOff)) || !Fresh(p, now) || p.soldier || std::fabs(p.normal[1]) > 0.5f || p.side[2].known == 2)
            continue;
        float at[3], high;
        for (int i = 0; i < 3; ++i)
            at[i] = p.at[i] - static_cast<float>(w.room.origin[i]);
        if (!guntops::Behind(s.tops, at, p.normal, kStayFront, high) || p.span[2] > high - at[1] + 0.01f)
            continue;
        p.side[2].known = 2, p.side[2].to = (high - at[1]) / std::fmax(p.dir[1][1], 0.5f);
        for (int i = 0; i < 3; ++i)
            p.side[2].corner[i] = p.at[i] + (i == 1 ? high - at[1] : 0.0f), p.side[2].normal[i] = i == 1 ? 1.0f : 0.0f;
    }
    if (s.beside || !(s.have || (s.off && now - s.off <= kStayOff)))
        return;
    for (Patch& p : w.slide.patch) {
        if (!top.have || !Fresh(p, now) || p.soldier || std::fabs(p.normal[1]) > 0.5f || p.side[2].known)
            continue;
        float at[3];
        for (int i = 0; i < 3; ++i)
            at[i] = p.at[i] - static_cast<float>(w.room.origin[i]);
        const float to = PlaneAt(w, top, at) - at[1];
        if (!(to > 0.0f && to < kStayFront) || p.span[2] > to + 0.01f)
            continue;
        p.side[2].known = 2, p.side[2].to = to / std::fmax(p.dir[1][1], 0.5f);
        for (int i = 0; i < 3; ++i)
            p.side[2].corner[i] = p.at[i] + (i == 1 ? to : 0.0f), p.side[2].normal[i] = i == 1 ? 1.0f : 0.0f;
    }
}

// The gun's own places for this, its floor's lift in them: the lowest of each part, how far on from the hand each is along the gun (level), its barrel over that.
struct StayGun {
    int n = 0;
    float low[kProbes][3] = {}, on[kProbes] = {};
    const float (*points)[Probe::kMost][3] = nullptr;
    const Probe* part = nullptr;
    const float *grip = nullptr, *tip = nullptr;
    float level[3] = {}, reach = 0.0f, back = 0.0f;  // along it, level; its muzzle's and its stock's place on that
};
// How much higher the gun has to be for what's known of the tops under it now.
inline float StayNeed(const World& w, const StayGun& g, int& by, float* where) {
    const Stay& s = w.slide.stay;
    float need = 0.0f;
    const auto more = [&](float n, int k, const float* at) {
        if (n > need)
            need = n, by = k, std::memcpy(where, at, 3 * sizeof(float));
    };
    for (int k = 0; k < g.n; ++k) {
        const Stay::Plane& p = s.under[k];
        if (!p.have)
            continue;
        const float rayAt[3] = {p.at[0] - static_cast<float>(w.room.origin[0]), 0.0f, p.at[2] - static_cast<float>(w.room.origin[2])};
        // (The rest of the part as near its lowest place as that: over the same thing.)
        for (int i = 0; i < g.part[k].n && i < Probe::kMost; ++i)
            if (const float* const at = g.points[k][i]; std::hypot(at[0] - g.low[k][0], at[2] - g.low[k][2]) <= 0.05f)
                more(PlaneAt(w, p, at) - at[1] + kPlaceSkin, k, at);
        more(PlaneAt(w, p, g.low[k]) - g.low[k][1] + kPlaceSkin, k, g.low[k]);
        if (std::hypot(g.tip[0] - rayAt[0], g.tip[2] - rayAt[2]) <= kPatchTop)
            more(PlaneAt(w, p, g.tip) - g.tip[1] + kSkin, k, g.tip);
    }
    // Between its parts: the top's two ends under it, one from before and one from behind it.
    // (None met from one side, asked: the ray began in the top itself, which reaches past that end of the gun.)
    if (s.top.have && s.end[0].seen && s.end[1].seen && (s.end[0].have || s.end[1].have) && g.reach > 0.05f) {
        const auto along = [&](const Stay::Plane& e) {
            return (e.at[0] - static_cast<float>(w.room.origin[0]) - g.grip[0]) * g.level[0] + (e.at[2] - static_cast<float>(w.room.origin[2]) - g.grip[2]) * g.level[2];
        };
        const float last = s.end[0].have ? along(s.end[0]) + kStayEdge : g.reach, first = s.end[1].have ? along(s.end[1]) - kStayEdge : g.back;
        if (first < last) {
            const auto bore = [&](float on) { return g.grip[1] + (g.tip[1] - g.grip[1]) * on / g.reach; };
            const auto need_ = [&](float on, float under, int k) {
                const float at[3] = {g.grip[0] + g.level[0] * on, 0.0f, g.grip[2] + g.level[2] * on};
                more(PlaneAt(w, s.top, at) - (bore(on) - under) + kPlaceSkin, k, at);
            };
            // (Between two parts the gun is as thick as the thinner of them: a magazine is a step, not a slope.)
            for (int k = 0; k < g.n; ++k) {
                const float under = bore(g.on[k]) - g.low[k][1];
                for (int i = 0; i < g.part[k].n && i < Probe::kMost; ++i) {
                    const float* const at = g.points[k][i];
                    const float on = (at[0] - g.grip[0]) * g.level[0] + (at[2] - g.grip[2]) * g.level[2];
                    if (on >= first && on <= last)
                        more(PlaneAt(w, s.top, at) - at[1] + kPlaceSkin, k, at);
                }
                int next = -1;
                for (int j = 0; j < g.n; ++j)
                    if (g.on[j] > g.on[k] && (next < 0 || g.on[j] < g.on[next]))
                        next = j;
                const float from = std::fmax(first, g.on[k]), to = std::fmin(last, next < 0 ? g.reach : g.on[next]);
                if (from < to) {
                    const float thin = std::fmin(under, next < 0 ? kSkin : bore(g.on[next]) - g.low[next][1]);
                    need_(from, thin, k), need_(to, thin, k);
                }
            }
        }
    }
    return need;
}

// The height of its bore as it was drawn the last picture, over a place.
inline float Bore(const Stay& s, const StayGun& g, const float* at) {
    const float on = ((at[0] - s.line[0][0]) * g.level[0] + (at[2] - s.line[0][2]) * g.level[2]) / std::fmax(g.reach, 0.05f);
    return s.line[0][1] + (s.line[1][1] - s.line[0][1]) * Within(on, 0.0f, 1.0f);
}

// The whole gun's tops (guntops.h): what the rays say of them, and what the floor he's on asks of all of it.
inline void TopsKnown(World& w, const Switches& s, const FrameIn& in, bool onFloor, const float* pose, const float* grip, const float* tip) {
    guntops::Tops& t = w.slide.stay.tops;
    t.on = s.whole && !(in.prone && in.aligned > 0.5f);  // (lying, an eye at its sights: nothing of this takes it from the eye, a kerb he crawls up to neither)
    w.slide.stay.whole = t.on;
    if (!t.on) {
        w.slide.stay.floored = -1.0f;  // (what the hand did meanwhile isn't known: no limit goes by it)
        if (t.n || t.was)
            t = guntops::Tops{};
        return;
    }
    if (float by[3] = {static_cast<float>(w.slide.stay.origin[0] - w.room.origin[0]), static_cast<float>(w.slide.stay.origin[1] - w.room.origin[1]), static_cast<float>(w.slide.stay.origin[2] - w.room.origin[2])};
        w.slide.stay.was && (by[0] != 0.0f || by[1] != 0.0f || by[2] != 0.0f))
        guntops::Shift(t, by);
    static float own[kProbes * Probe::kMost + 32][3];
    const float(*low)[3] = in.low;
    int n = in.lows;
    if (!low || n < 1) {  // (no outline of it: its parts' points, and its barrel)
        n = 0;
        for (int k = 0; k < in.probes && k < kProbes; ++k)
            for (int i = 0; i < in.probe[k].n && i < Probe::kMost; ++i)
                std::memcpy(own[n++], in.probe[k].points[i], sizeof(own[0]));
        for (int i = 0; i < 32; ++i, ++n)
            own[n][0] = in.tip[0], own[n][1] = in.tip[1] - 0.012f, own[n][2] = in.grip[2] + (in.tip[2] - in.grip[2]) * (static_cast<float>(i) + 0.5f) / 32.0f;
        low = own;
    }
    t.ride = in.low ? guntops::kRide : guntops::kRideOwn;
    guntops::Shape(t, pose, low, n, in.tip, grip, tip, in.dt);
    for (int k = kUnder; k <= kTopLast; k = k == kUnderLast ? static_cast<int>(kTop0) : k + 1)
        if (const Ray r = Now(w, k, in.now); r.have && (r.hit || !r.shot) && r.at != t.told[k - (k >= kTop0 ? kTop0 - kProbes : kUnder)]) {
            t.told[k - (k >= kTop0 ? kTop0 - kProbes : kUnder)] = r.at;
            guntops::Note(t, r.from, r.to, r.hit && r.normal[1] > kFaceUp, r.point, r.normal, onFloor && r.hit && OnFloor(w, r.point, r.normal), r.at);
        }
    guntops::Settle(t, in.now, w.slide.stay.was ? w.slide.stay.by_ : nullptr);
    float where[3], plane[3], slope[2];
    if (onFloor)
        w.gunNeed = std::fmax(w.gunNeed, guntops::Need(t, true, 0.0f, where, plane, slope));
    // (A kerb come to: the floor's lift changes by no more in a picture than the hand itself moved, and that much.)
    w.slide.spent = 0.0f;
    if (const Stay& y = w.slide.stay; onFloor && y.was && y.floored >= 0.0f) {
        const float moved[2] = {grip[1] + static_cast<float>(w.room.origin[1]) - y.held[0], tip[1] + static_cast<float>(w.room.origin[1]) - y.held[1]}, once = guntops::Once(Seconds(in.dt));
        const float least = y.floored - std::fmax(moved[0], moved[1]) - once, most = y.floored - std::fmin(moved[0], moved[1]) + once, now = std::fmin(w.gunNeed, kFloorMost);
        if (const float to = now < least && y.floored > 0.0f ? least : now > most ? most : now; std::fabs(to - now) < 0.5f)
            w.gunNeed = std::fmax(to, 0.0f), w.slide.spent = std::fabs(to - now) > 0.0f ? once : 0.0f;
    }
    w.slide.stay.held[0] = grip[1] + static_cast<float>(w.room.origin[1]), w.slide.stay.held[1] = tip[1] + static_cast<float>(w.room.origin[1]);
    w.slide.stay.floored = onFloor ? std::fmin(w.gunNeed, kFloorMost) : 0.0f;
}

// Drops it: nothing's known of any top.
inline void StayLost(Stay& s) {
    for (Stay::Plane& p : s.under)
        p = Stay::Plane{};
    s.end[0] = s.end[1] = s.top = Stay::Plane{};
    s.was = false;
}

// The gun's own rays down are from here: down[k] (each part's place, solid.h's) and low[k] with it; grip and tip with the floor's lift; returned, how much higher the gun is.
inline float StayOn(World& w, const FrameIn& in, const Moving& m, bool onFloor, const float* pose, const float* grip, const float* tip, float lift, float (*down)[3][3], float* low) {
    Stay& s = w.slide.stay;
    // (Where it was drawn, less this picture's origin: he crossed a half metre, up a stair or getting up, and a gun under a desk was a metre higher than it, and thrown up onto it.)
    for (int i = 0; i < 3; ++i)
        if (const float by = static_cast<float>(s.origin[i] - w.room.origin[i]); by != 0.0f) {
            for (int k = 0; k < kProbes; ++k)
                s.drawn[k][i] += by;
            s.line[0][i] += by, s.line[1][i] += by;
            s.origin[i] = w.room.origin[i];
        }
    static float points[kProbes][Probe::kMost][3];
    StayGun g;
    g.part = in.probe, g.points = points, g.grip = grip, g.tip = tip;
    g.n = in.probes < kProbes ? in.probes : kProbes;
    g.level[0] = tip[0] - grip[0], g.level[2] = tip[2] - grip[2];
    g.reach = std::sqrt(g.level[0] * g.level[0] + g.level[2] * g.level[2]);
    for (float& v : g.level)
        v /= std::fmax(g.reach, 0.001f);
    for (int k = 0; k < g.n; ++k) {
        const Probe& p = in.probe[k];
        std::memcpy(g.low[k], down[k][0], sizeof(g.low[k]));
        g.low[k][1] = p.n > 0 ? FLT_MAX : g.low[k][1] + lift;
        for (int i = 0; i < p.n && i < Probe::kMost; ++i) {
            Place(pose, p.points[i], points[k][i]);
            points[k][i][1] += lift;
            if (points[k][i][1] < g.low[k][1])
                std::memcpy(g.low[k], points[k][i], sizeof(g.low[k]));
        }
        g.on[k] = (g.low[k][0] - grip[0]) * g.level[0] + (g.low[k][2] - grip[2]) * g.level[2];
        g.back = std::fmin(g.back, g.on[k]);
    }
    const bool had = s.have;
    // What it'd need now, on the very place that was on it the picture before: it moved, and turned, by so much since.
    int by = s.by;
    float before = 0.0f, where[3] = {};
    if (had) {
        const float t = Within(s.along, -0.5f, 1.5f);
        float moved[3];
        for (int i = 0; i < 3; ++i) {
            const float o = static_cast<float>(w.room.origin[i]);
            moved[i] = (grip[i] + o - s.ends[0][i]) * (1.0f - t) + (tip[i] + o - s.ends[1][i]) * t;
        }
        before = std::fmax(s.up - moved[1] + s.top.slope[0] * moved[0] + s.top.slope[1] * moved[2], 0.0f);
    }
    // What the rays say now.
    // (A top is a place in the world: a ray that met nothing says it isn't there, one that never came back says nothing.)
    const auto old = [&](unsigned long long seen) { return in.now > seen + kStayKept; };
    const auto top = [&](const Ray& r) { return r.hit && r.normal[1] > kFaceUp && !(onFloor && OnFloor(w, r.point, r.normal)); };
    bool near_ = false, all = g.n > 0;
    s.beside = false;
    const bool falls = s.fell && in.now - s.fell < 500;  // (let go of up there: through all of it, down to his hand)
    for (int k = 0; k < g.n; ++k) {
        Stay::Plane& p = s.under[k];
        const Ray r = Now(w, kUnder + k, in.now);
        if (!r.have) {
            if (p.have && (old(p.seen) || std::hypot(g.low[k][0] + static_cast<float>(w.room.origin[0]) - p.at[0], g.low[k][2] + static_cast<float>(w.room.origin[2]) - p.at[2]) > 0.20f))
                p = Stay::Plane{};
        } else if (top(r)) {
            near_ = near_ || !s.was || s.drawn[k][1] - PlaneAt(w, PlaneOf(w, r.point, r.normal, r.at), s.drawn[k]) < kStayNear;
            // (Asked at the lowest place of the part, not at its middle: what's under the middle says nothing of a magazine that's before the desk's edge.)
            const bool its = std::hypot(r.from[0] - g.low[k][0], r.from[2] - g.low[k][2]) <= std::hypot(r.from[0] - down[k][0][0], r.from[2] - down[k][0][2]) + 0.005f;
            const Stay::Plane q = PlaneOf(w, r.point, r.normal, r.at);
            if (its && s.was && !falls && s.drawn[k][1] >= PlaneAt(w, q, s.drawn[k]) - kStayStep)
                p = q;
            else if (p.have)
                p.seen = r.at;  // (something on it, higher: a box, the gun's side at it. What's under that is as it was)
            else if (!its && !s.top.have && s.was && !falls && Bore(s, g, r.point) > r.point[1] - kStayStep)
                s.top = q;      // (between its parts: a rail)
        } else if (!r.shot || r.hit) {
            // (The one it lies on is off the edge: how much of it is, the ray along tells first.)
            all = false;
            // (... and its metal is as wide as this to either side of that ray, past a board's end sideways.)
            const bool its = p.have && s.have && k == s.by;
            // (Sideways as far as its own hull reaches: 7 cm of its flank went down through the end of a desk at 144 pictures a second.)
            const float d[2] = {p.at[0] - static_cast<float>(w.room.origin[0]) - g.low[k][0], p.at[2] - static_cast<float>(w.room.origin[2]) - g.low[k][2]};
            const float aside = d[0] * g.level[2] - d[1] * g.level[0], to = aside < 0.0f ? -1.0f : 1.0f;
            float wide = kStayWide;
            for (int i = 0; i < g.part[k].n && i < Probe::kMost && its; ++i)
                wide = std::fmax(wide, std::fmin(((points[k][i][0] - g.low[k][0]) * g.level[2] - (points[k][i][2] - g.low[k][2]) * g.level[0]) * to + 0.004f, kStayFlank));
            if (its && std::fabs(d[0] * g.level[0] + d[1] * g.level[2]) <= kStayWide && std::fabs(aside) <= wide)
                p.seen = r.at;
            else if (!its || (s.end[0].seen && s.end[1].seen) || r.at > p.seen + 100)
                p = Stay::Plane{};
        }
        all = all && p.have;
        if (p.have && (!s.top.have || k == s.by || !s.under[s.by >= 0 && s.by < kProbes ? s.by : 0].have))
            s.top = p;
    }
    // (Its magazine in the side of what its stock is just over: all of it gunslide.h's.)
    for (int k = 0; k < g.n && s.was && s.top.have; ++k)
        if (const Ray r = Now(w, kUnder + k, in.now); r.have && top(r) && s.drawn[k][1] < PlaneAt(w, s.top, s.drawn[k]) - kStayStep && std::fabs(PlaneAt(w, s.top, r.point) - r.point[1]) < kStaySame &&
                                                      std::hypot(r.from[0] - g.low[k][0], r.from[2] - g.low[k][2]) < 0.05f)
            s.beside = true;
    // (None of its parts over it: a rail between them, met by one of gunslide.h's rays.)
    if (!s.top.have || old(s.top.seen)) {
        s.top = Stay::Plane{};
        for (const Patch& p : w.slide.patch) {
            if (!p.have || p.soldier || old(p.seen))
                continue;
            float at[3];
            // (... or its front was, and where that ends: a thin rail coming up at the barrel.)
            if (const Patch::Side& e = p.side[2]; std::fabs(p.normal[1]) < 0.5f && e.known == 2 && e.normal[1] > kFaceUp && s.was) {
                for (int i = 0; i < 3; ++i)
                    at[i] = e.corner[i] - static_cast<float>(w.room.origin[i]);
                if (Bore(s, g, at) > at[1] - kStayStep && !(onFloor && OnFloor(w, at, e.normal)))
                    s.top = PlaneOf(w, at, e.normal, p.seen);
                continue;
            }
            if (!(p.normal[1] > kFaceUp))
                continue;
            for (int i = 0; i < 3; ++i)
                at[i] = p.at[i] - static_cast<float>(w.room.origin[i]) + p.dir[0][i] * p.met[0] + p.dir[1][i] * p.met[1];
            if (!(onFloor && OnFloor(w, at, p.normal)))
                s.top = PlaneOf(w, at, p.normal, p.seen);
        }
    }
    if (const Ray r = Now(w, kStay, in.now); r.have) {
        const float way[3] = {r.to[0] - r.from[0], 0.0f, r.to[2] - r.from[2]};
        Stay::Plane& e = s.end[Dot(way, g.level) > 0.0f ? 1 : 0];
        if (r.hit && Dot(way, r.normal) < 0.0f && s.top.have && std::fabs(PlaneAt(w, s.top, r.point) - kStayUnder - r.point[1]) < kStaySame) {
            // (Its top was under the barrel there as that was drawn: not a desk's edge met from under it.)
            const float up[3] = {0.0f, 1.0f, 0.0f};
            if (s.was && !falls && (e.have || s.have || Bore(s, g, r.point) > PlaneAt(w, s.top, r.point)))
                e = PlaneOf(w, r.point, up, r.at);
            s.top.seen = r.at > s.top.seen ? r.at : s.top.seen;
        } else {
            e = Stay::Plane{}, e.seen = r.at;
        }
    }
    for (Stay::Plane& e : s.end)
        if (e.seen && old(e.seen))
            e = Stay::Plane{};
    float up = StayNeed(w, g, by, where);
    bool unsure = false;
    if (s.tops.on) {
        float at[3], plane[3], slope[2];
        const float all_ = falls ? 0.0f : guntops::NeedBoth(s.tops, s.by_, had ? before : 0.0f, lift, at, plane, slope);
        // (The rule of the four places as well: it holds the gun over a hole in what the rays have said, for a moment. And what all of the gun says goes.)
        s.doubt = in.low && up > all_ + 0.004f ? s.doubt + Seconds(in.dt) : 0.0f;
        if (s.doubt > kStayDoubt)
            up = all_;
        else if (in.low && up > all_ + 0.004f && !falls && (had || s.tops.speed[0][1] > -0.10f))
            up = std::fmax(all_, std::fmin(up, before));  // (holds, never lifts, but for a gun coming down onto something: past the folders' side one of the four met their top beside the gun, and it was 3 cm up for one picture)
        if (all_ > up) {
            up = all_, by = 0;
            const float on = (at[0] - grip[0]) * g.level[0] + (at[2] - grip[2]) * g.level[2];
            for (int k = 1; k < g.n; ++k)
                if (std::fabs(g.on[k] - on) < std::fabs(g.on[by] - on))
                    by = k;
            std::memcpy(where, at, sizeof(where));
            const float normal[3] = {-slope[0], 1.0f, -slope[1]};
            s.top = PlaneOf(w, plane, normal, s.tops.s[s.tops.best].seen);
        }
        // (Nothing known holds it there any more: what isn't known isn't free, guntops.h's Doubt.)
        s.tops.doubts = 0;
        const float level = grip[1] + static_cast<float>(w.room.origin[1]);
        if (!(had && up < before - 0.004f) || falls) {
            s.sure = in.now, s.free = false;
            for (int k = 3; k > 0; --k)
                s.firm[k] = had ? s.firm[k - 1] : level + up;
            s.firm[0] = level + up;
            // (Lying on it: what comes after it is looked for before its end is there.)
            if (up > 0.0f && !falls && s.top.have) {
                const float top[3] = {s.top.at[0] - static_cast<float>(w.room.origin[0]), s.top.at[1] - static_cast<float>(w.room.origin[1]), s.top.at[2] - static_cast<float>(w.room.origin[2])};
                guntops::Doubt(s.tops, top, s.top.slope, lift, up - 0.01f, at);
            }
        }
        else if (s.lay.have && !s.free && in.now <= s.sure + kStayUnsure) {
            const float lay[3] = {s.lay.at[0] - static_cast<float>(w.room.origin[0]), s.lay.at[1] - static_cast<float>(w.room.origin[1]), s.lay.at[2] - static_cast<float>(w.room.origin[2])};
            const float firm = std::fmin(std::fmin(s.firm[0], s.firm[1]), std::fmin(s.firm[2], s.firm[3])) - level;
            if (const float held = std::fmin(guntops::Doubt(s.tops, lay, s.lay.slope, lift, up, at), std::fmin(before, firm)); held > up) {
                up = held, s.top = s.lay, unsure = true;
                std::memcpy(where, at, sizeof(where));
                by = s.by >= 0 && s.by < g.n ? s.by : 0;
            } else {
                s.free = !s.tops.doubts;
            }
        }
        if (up <= (had ? guntops::kGap - 0.0002f : guntops::kGap))  // (that close over it, and not on it: his hand's own)
            up = 0.0f;
    }
    // (He dropped down a floor, the gun up there out of any arm's reach.)
    if (float shoulder[3], there[3] = {grip[0], grip[1] + up, grip[2]}; up > 0.3f && in.haveShoulder && Fine(in.shoulder, 3)) {
        Place(m.toWorld, in.shoulder, shoulder);
        // (... and further than his real hand is, that some player's own long reach alone takes nothing from.)
        if (const float far_ = Apart(shoulder, there); far_ > kStayArm && far_ > Apart(shoulder, grip) + 0.02f)
            StayLost(s), up = 0.0f, s.why = "further than his arm", s.fell = in.now;
    }
    if (!(up > 0.0f) || !std::isfinite(up))
        up = 0.0f;
    s.have = up > 0.0f;
    s.by = s.have ? by : -1;
    if (s.have && !unsure && s.top.have)
        s.lay = s.top;
    else if (!s.have)
        s.lay = Stay::Plane{};
    if (had && !s.have) {
        s.off = in.now;
        if (before <= 0.02f)
            s.why = "the hand has it over it again";
        else if (s.was)
            s.why = "past its edge, the way to the hand is free";
    }
    // From where it was drawn: what a new face, or none any more, changes at once is gunslide.h's way over, not a leap. (On it by an eye's old rule, solid.h's: that's this now.)
    Slide& o = w.slide;
    float leap = before - up;
    if (s.tops.on && had && s.have) {  // (the most of a picture at once, the rest in the next: an edge come to is no step)
        const float once = guntops::Once(Seconds(in.dt));
        const float all_ = leap;
        leap = leap > once ? leap - once : leap < -once ? leap + once : 0.0f;
        w.slide.spent = std::fmax(w.slide.spent, std::fabs(all_ - leap));
    }
    if (s.have && !had) {
        leap += w.rest.pushed;
        LetGo(w.rest, Why::kHolds), w.rest.latched = false;
        w.outLeft = 0.0f;
        s.since = in.now;
    }
    if ((had || s.have) && std::fabs(leap) > 0.0005f) {
        if (!o.have)
            o.have = true, o.left = 0.0f, o.drawn[0] = o.drawn[1] = o.drawn[2] = 0.0f;
        o.drawn[1] += leap;
        if (std::fabs(o.drawn[1]) < 0.0005f)
            o.drawn[1] = 0.0f;
    }
    if (s.have || had || s.whole)
        for (Patch& p : o.patch)
            if (float at[3]; p.have && !p.soldier) {
                for (int i = 0; i < 3; ++i)
                    at[i] = p.at[i] - static_cast<float>(w.room.origin[i]);
                if (OnStay(w, at, p.normal, in.now))
                    p = Patch{};
            }
    s.up = up;
    s.along = s.have ? ((where[0] - grip[0]) * g.level[0] + (where[2] - grip[2]) * g.level[2]) / std::fmax(g.reach, 0.05f) : 0.0f;
    for (int i = 0; i < 3; ++i)
        s.ends[0][i] = grip[i] + static_cast<float>(w.room.origin[i]), s.ends[1][i] = tip[i] + static_cast<float>(w.room.origin[i]);
    // Its rays down: at each part's lowest place, near a top.
    s.near_ = near_ || s.have || s.top.have;
    s.all = all;
    for (int k = 0; k < g.n; ++k) {
        std::memcpy(s.low[k], g.low[k], sizeof(s.low[k]));
        if (s.near_)
            down[k][0][0] = g.low[k][0], down[k][0][2] = g.low[k][2];
        down[k][0][1] += up, low[k] += up;
        // (Nothing near: the handguard's ray goes to and fro between the magazine and the muzzle, a rail coming up there is known before it's at the barrel.)
        if (!s.near_ && k == 0 && g.n > 1 && !(w.feet.have && g.low[k][1] - FeetPlane(w, g.low[k][0], g.low[k][2]) < 0.4f)) {
            const float on = std::fmin(0.16f + 0.05f * static_cast<float>(w.slide.pictures / static_cast<unsigned>(g.n) % kStayLooks), g.reach - 0.02f);
            down[k][0][0] = grip[0] + g.level[0] * on, down[k][0][2] = grip[2] + g.level[2] * on;
            down[k][2][1] = grip[1] + (tip[1] - grip[1]) * on / std::fmax(g.reach, 0.05f) - 0.30f;
        }
        // (One that stands high over the top by another's height meets it too.)
        if (s.top.have)
            down[k][2][1] = PlaneAt(w, s.top, g.low[k]) - 0.05f;
    }
    for (int i = 0; i < 3; ++i) {
        s.line[0][i] = grip[i], s.line[1][i] = tip[i];
        s.ask[0][i] = grip[i] + g.level[i] * (g.reach + kStayPast), s.ask[1][i] = grip[i] + g.level[i] * (g.back - kStayPast);
    }
    return up;
}
// Where it's drawn, all of it told: push, how far from the hands. And the one ray of its own.
inline void StayDrawn(World& w, const FrameIn& in, const float* push, const float* pose, float lift) {
    Stay& s = w.slide.stay;
    if (s.tops.on) {
        const float by[3] = {push[0], push[1] + lift, push[2]};
        guntops::Drawn(s.tops, pose, by);
        std::memcpy(s.by_, by, sizeof(by));
    }
    for (int k = 0; k < kProbes; ++k)
        for (int i = 0; i < 3; ++i)
            s.drawn[k][i] = s.low[k][i] + push[i];
    for (int e = 0; e < 2; ++e)
        for (int i = 0; i < 3; ++i)
            s.line[e][i] += push[i];
    std::memcpy(s.origin, w.room.origin, sizeof(s.origin));
    s.was = true;
    if (!(s.near_ || s.have || s.top.have) || s.all || !s.top.have)
        return;
    s.turn = 1 - s.turn;
    float a[3], b[3];
    for (int i = 0; i < 3; ++i)
        a[i] = s.ask[s.turn][i] + push[i], b[i] = s.ask[1 - s.turn][i] + push[i];
    a[1] = PlaneAt(w, s.top, a) - kStayUnder, b[1] = PlaneAt(w, s.top, b) - kStayUnder;
    Ask(w, kStay, a, b);
}

// The rays for the whole gun's tops: last of all the gun's, as many as there's room for (a fan has so many, and what doesn't fit isn't asked), a free hand's own at something left theirs.
inline void TopsAsks(World& w, const FrameIn& in) {
    Stay& s = w.slide.stay;
    if (!s.tops.on)
        return;
    int hands = kTopsLeave;
    for (int side = 0; side < 2; ++side)
        if (w.with[side] < 0.5f && !w.byFaces[side] && (w.hands[side].pushed > 0.0f || Now(w, kPalm0 + side, in.now).hit || Now(w, kAhead0 + side, in.now).hit))
            hands += kTopsLeaveHand;
    const bool spent = in.now < w.spentTill;
    if (spent && hands > kTopsLeave)  // (too little time for all of them: the hand's first)
        return;
    int most = spent ? guntops::kAsksFew : in.low ? guntops::kAsks : guntops::kAsksOwn;
    most = std::min(most, std::max(ground::kFanMost - w.asks - hands, kTopsLeast));
    float from[guntops::kAsks][3], to[guntops::kAsks][3];
    const int n = guntops::Asks(s.tops, s.by_, in.now, most, from, to);
    for (int k = 0; k < n; ++k)
        Ask(w, kTop0 + k, from[k], to[k]);
}

}  // namespace solid
