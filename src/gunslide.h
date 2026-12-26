#pragma once
// The gun at whatever it meets, him standing, walking, sprinting, turning, crawling (solid.h's StepGun asks it; weapon.txt "solidwalk 0": as before it). It never goes into a thing, however he
// moves, and it's never held by one a moment after the way is free. Pure, solid.h's own: tools/slideguntest.cpp walks it through doors, round pillars and between cars.
//
// Each picture afresh from his shoulder: what stands between the shoulder and the hand has the hand on its near side, what stands between the hand and the muzzle the gun. The way out is the
// least of: back along the barrel (or out along the face, met at a slant), or aside past an edge near by, whatever the depth. Nothing remembers a wall: a face counts a tenth of a second after
// the last ray that met it, and is dropped at once when a ray goes through where it should be. So the free way is taken the picture it's there.
//
// Why it holds at a run: a face is a place in the world, so an answer two pictures old is still right to the millimetre; only a new face or an edge is learnt late. So the rays are cast from
// where the gun will be when they're back (kLeads), a second one from further on (kSweep) says what comes, and round every face met four short rays from outside, just behind it, back toward
// where it was met find its edges before the barrel is there. And the gun is judged where the soldier will be in the picture it's drawn in, one on from the last (Ahead).
//
// A rifle is longer than a door is wide. Where there's no place for all of it, the barrel and the hand have theirs, and its stock is in the thing behind it (Bare).
//
// What's carried from one picture to the next: the faces' places (a tenth of a second), and, where one way out gives place to another further off, the way over to it (kOver seconds, round the
// thing, not through it).

#include <algorithm>

#include "solid.h"

namespace solid {

inline bool OnStay(const World& w, const float* point, const float* normal, unsigned long long now);  // gunstay.h's: a top the gun is kept on by itself
inline void StayEdges(World& w, unsigned long long now);  // ... and what's below that ends at it

inline constexpr float kBlunt = 0.2f;                         // two faces that meet at a blunt corner: their normals' product over this (78 degrees)
inline constexpr float kEdgeBehind = 0.012f;                  // the rays for an edge go so far behind the face (a board thicker than that has its edges found)
inline constexpr float kAside = kRound, kAsideArm = 0.35f;    // pushed aside past an edge no further off than this; ... the hand itself in the thing
inline constexpr float kAsideKept = 1.6f;                     // ... aside of it already, so many times as far
inline constexpr float kRunsIn = 2.5f;                        // ... run at so fast (m/s) only where a ray has seen it free
inline constexpr float kGoes = 0.8f;                          // ... and at this, however he goes: between two cars the gun went from the one into the next
inline constexpr float kSnaps = 0.17f;                        // radians the room turns in one picture: a step of the stick's own (VR SETTINGS, TURN: SNAP)
inline constexpr float kRuns = 3.8f;                          // m/s: ... he runs (the stick all the way forward is 3.3 to 3.6 in the game, his sprint 4.1 and more)
inline constexpr float kTurns = 2.4f;                         // radians a second: the gun turns, or he does, too fast to wait for anything
inline constexpr float kAsideOff = 0.02f;                     // ... the barrel's middle so far past it
inline constexpr float kOver = 0.10f;                         // from one way out to another, or back into his hands (seconds)
inline constexpr float kHome = 0.14f;                         // ... that, his hands free again, in no longer than this however far it is (seconds)
inline constexpr float kSlow = 3.0f, kFast = 6.5f;            // ... no slower and no faster than this (m/s, and his own): a long way round takes longer
inline constexpr float kAPicture = 0.041f;                        // m: ... nor further than this in one picture while he stands or walks along: more is seen as a leap
inline constexpr float kLeads = 2.0f, kSweeps = 5.0f;         // pictures ahead the barrel's own ray is cast, and the second one
inline constexpr float kSweepFrom = 0.3f;                     // m/s: slower than this there's no second one
inline constexpr int kExtras = 9;                             // rays a picture beside the barrel's and the arm's, at the most
inline constexpr int kHandExtras = 5;                         // ... with a free hand on something too: that one's rays have the room
inline constexpr int kIdleExtras = 2;                         // ... with nothing near (moving: one more)
inline constexpr int kFewExtras = 2;                          // ... after a fan whose time was spent, those that say how far it may go
inline constexpr float kBackRoom = 1.00f;                     // m: so far behind the hand it's looked for what it could be drawn back into
inline constexpr float kPlaceSkin = 0.002f;                   // the gap before its sides, its magazine, its stock (the barrel's own: kSkin)
inline constexpr float kSideFar = 0.14f, kLowPast = 0.05f;    // m: the rays out to its sides from the bore; ... past its lowest place
inline constexpr float kMenPast = 0.25f;                     // m: a man pushes the gun: looked so far past it for what's there
inline constexpr float kBodyRoom = 0.10f;                     // m: his shoulder is no nearer a wall than this for his own walking (his body's as thick)
inline constexpr float kLeadFar = 0.45f;                      // m: neither further on than this
inline constexpr float kStopWindow = 0.033f;                  // his way over so long (seconds) says he has stopped, before kMoveWindow does

// The room's own way (metres a second, radians a second) over the last kMoveWindow, at a place of it.
struct Going {
    float seconds = 0.0f, yaw = 0.0f;  // (0: not known)
    const Room::Sample* then = nullptr;
    float share = 1.0f;                // he stopped: so much of it still
};
inline Going GoingOf(const Room& r) {
    Going g;
    if (!r.have || !r.moving)
        return g;
    // (The newest sample is this picture's own: StepRoom puts it in last.)
    for (int k = 2; k <= r.count; ++k) {
        const Room::Sample& s = r.samples[(r.next - k + Room::kSamples) % Room::kSamples];
        // (Snapped round by the stick: that's no speed, what was before it says nothing.)
        if (std::fabs(Wrap(YawOf(r.samples[(r.next - k + 1 + Room::kSamples) % Room::kSamples].m) - YawOf(s.m))) > kSnaps)
            break;
        g.then = &s;
        g.seconds = static_cast<float>(r.time - s.at);
        if (g.seconds >= kMoveWindow)
            break;
    }
    if (!(g.seconds > 0.005f))
        return Going{};
    g.yaw = Wrap(YawOf(r.toWorld) - YawOf(g.then->m)) / g.seconds;
    // (Stopped by a wall, a stick let go: that way goes on being told for a few pictures after. So the last kStopWindow is looked at too: far less in that, and that's his way now. The game's 30 ticks
    // have at least one in it, so he's never taken for slower than he is by them.)
    for (int k = 2; k <= r.count; ++k) {
        const Room::Sample& s = r.samples[(r.next - k + Room::kSamples) % Room::kSamples];
        const float seconds = static_cast<float>(r.time - s.at);
        if (seconds < kStopWindow && k < r.count)
            continue;
        const auto way = [&](const Room::Sample& from, float in) {
            float d[3];
            for (int i = 0; i < 3; ++i)
                d[i] = (r.toWorld[i * 4 + 3] - from.m[i * 4 + 3]) + static_cast<float>(r.origin[i] - from.origin[i]);
            return Length(d) / in;
        };
        if (const float now = way(s, std::fmax(seconds, 0.001f)), over = way(*g.then, g.seconds); now < 0.6f * over)
            g.share = now / over;
        break;
    }
    return g;
}
inline void SpeedAt(const Room& r, const Going& g, const float* room, float* v) {
    v[0] = v[1] = v[2] = 0.0f;
    if (!g.then)
        return;
    float now[3], was[3];
    Place(r.toWorld, room, now);
    Place(g.then->m, room, was);
    for (int i = 0; i < 3; ++i)
        v[i] = ((now[i] - was[i]) + static_cast<float>(r.origin[i] - g.then->origin[i])) / g.seconds * g.share;
}
// The head's space -> the world as it'll be in the picture this frame makes: the last one's way, gone on for dt.
inline void Ahead(const Room& r, const Going& g, const float* headPose, const float* toWorld, float dt, float* out) {
    std::memcpy(out, toWorld, 12 * sizeof(float));
    if (!g.then)
        return;
    float head[3] = {headPose[3], headPose[7], headPose[11]}, v[3];
    SpeedAt(r, g, head, v);
    const float a = g.yaw * dt, c = std::cos(a), s = std::sin(a);
    for (int j = 0; j < 3; ++j) {
        const float x = toWorld[j], z = toWorld[8 + j];
        out[j] = c * x + s * z;
        out[8 + j] = c * z - s * x;
    }
    for (int i = 0; i < 3; ++i)
        out[i * 4 + 3] += v[i] * dt;
    if (!Fine(out, 12))
        std::memcpy(out, toWorld, 12 * sizeof(float));
}

inline void Cross(const float* a, const float* b, float* out) {
    const float r[3] = {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
    std::memcpy(out, r, sizeof(r));
}

// ---- The faces ----
// A face's own two ways: level along it, and up along it (a floor's or a ceiling's: any two).
inline void AlongFace(const float* n, float (*dir)[3]) {
    float across[3] = {n[2], 0.0f, -n[0]};
    if (const float size = std::sqrt(across[0] * across[0] + across[2] * across[2]); size > 0.2f)
        across[0] /= size, across[2] /= size;
    else
        across[0] = 1.0f, across[2] = 0.0f;
    std::memcpy(dir[0], across, sizeof(across));
    Cross(n, across, dir[1]);
    const float size = Length(dir[1]);
    for (float& d : dir[1])
        d /= size > 1e-4f ? size : 1.0f;
}
// How far a place (the world less room.origin) is from the face's own middle.
inline void FromFace(const World& w, const Patch& p, const float* at, float* d) {
    for (int i = 0; i < 3; ++i)
        d[i] = at[i] - (p.at[i] - static_cast<float>(w.room.origin[i]));
}
inline bool Fresh(const Patch& p, unsigned long long now) {
    return p.have && now <= p.seen + static_cast<unsigned long long>(kAgeMost * 1000.0f);
}
// The face a ray met, noted: -1 none to be had.
inline int Noted(World& w, const Ray& r, bool soldier, unsigned long long now) {
    int oldest = 0;
    for (int k = 0; k < Slide::kPatches; ++k) {
        Patch& p = w.slide.patch[k];
        if (!Fresh(p, now))
            p = Patch{};
        else if (float d[3]; p.soldier == soldier && Dot(p.normal, r.normal) > 0.985f) {
            FromFace(w, p, r.point, d);
            const float off = Dot(d, p.normal);
            // (Past an edge of it: another thing's in the same plane, a door's other jamb, the next post of a row.)
            bool past = false;
            for (int side = 0; side < 4; ++side)
                past = past || (p.side[side].known == 2 && (side & 1 ? -1.0f : 1.0f) * Dot(d, p.dir[side >> 1]) > p.side[side].to + 0.01f);
            if (std::fabs(off) < 0.03f && !past) {
                for (int side = 0; side < 4; ++side)
                    p.span[side] = std::fmax(p.span[side], (side & 1 ? -1.0f : 1.0f) * Dot(d, p.dir[side >> 1]));
                if (r.at >= p.seen) {
                    for (int i = 0; i < 3; ++i)
                        p.at[i] += p.normal[i] * off;  // (a thing that creeps: its face goes with it)
                    p.met[0] = Dot(d, p.dir[0]), p.met[1] = Dot(d, p.dir[1]);
                    p.hits += r.at > p.seen;
                    p.seen = r.at;
                }
                return k;
            }
        }
        if (w.slide.patch[k].seen < w.slide.patch[oldest].seen)
            oldest = k;
    }
    Patch& p = w.slide.patch[oldest];
    p = Patch{};
    p.have = true, p.soldier = soldier, p.seen = r.at, p.since = now;
    for (int i = 0; i < 3; ++i)
        p.at[i] = r.point[i] + static_cast<float>(w.room.origin[i]), p.normal[i] = r.normal[i];
    AlongFace(p.normal, p.dir);
    return oldest;
}
// How far the face is known to go on to one side (0, 1: along dir[0] and against it; 2, 3: dir[1]) from its middle, and slack where only a ray's own place is known.
inline float Reaches(const Patch& p, int side, float slack) {
    const Patch::Side& s = p.side[side];
    if (!p.hits && !s.known)
        return p.span[side] + 0.005f + std::fmin(slack, 0.0f) * 0.5f;  // (met this once, by a ray from where the gun's going: what's between here and there isn't known to be it)
    return s.known == 2 ? s.to + std::fmin(slack, 0.0f) * 0.2f : std::fmax(s.known == 1 ? s.to + 0.02f : -FLT_MAX, p.span[side] + kPatchGun + slack);
}
// Whether the line from a (before the face) to b goes into it: how far b is past it (from -skin), how squarely it's met, and how far along it that is (0 to 1).
struct Into {
    float depth = 0.0f, against = 0.0f, share = 0.0f;
};
inline bool GoesInto(const World& w, const Patch& p, const float* a, const float* b, float skin, float slack, Into& out) {
    float A[3], B[3];
    FromFace(w, p, a, A), FromFace(w, p, b, B);
    float front = Dot(A, p.normal);
    const float depth = -Dot(B, p.normal), length = Apart(a, b);
    if (!(front > 0.0f) && p.by == 0 && front > -(w.slide.gone * 1.5f + 0.01f))  // (it holds the gun: he stopped at it, and the hand's seen past it for this one picture)
        front = 0.001f;
    if (!(front > 0.0f) || !(depth > -skin) || !(length > 0.005f) || !(front + depth > 1e-4f * length))
        return false;
    const float share = front / (front + depth);  // (past 1: in the gap before the face)
    for (int k = 0; k < 4; ++k) {
        const float* const dir = p.dir[k >> 1];
        const float at = Dot(A, dir) + (Dot(B, dir) - Dot(A, dir)) * share;
        if ((k & 1 ? -at : at) > Reaches(p, k, slack))
            return false;
    }
    out.depth = depth, out.against = (front + depth) / length, out.share = share;
    return true;
}
// Whether a ray has been where the gun would be aside, and met nothing before its muzzle.
inline bool SeenFree(const World& w, const float* b, unsigned long long now) {
    for (const int tag : {static_cast<int>(kTried0), static_cast<int>(kTried0) + 1, static_cast<int>(kTried0) + 2, static_cast<int>(kBarrel), static_cast<int>(kSweep)}) {
        const Ray r = Now(w, tag, now);
        const float length = Apart(r.from, r.to);
        if (!r.have || !(length > 0.05f))
            continue;
        float dir[3], to[3];
        for (int i = 0; i < 3; ++i)
            dir[i] = (r.to[i] - r.from[i]) / length, to[i] = b[i] - r.from[i];
        const float along = Within(Dot(to, dir), 0.0f, length);
        float off = 0.0f;
        for (int i = 0; i < 3; ++i)
            off += (to[i] - dir[i] * along) * (to[i] - dir[i] * along);
        if (off < 0.04f * 0.04f && (!r.hit || Apart(r.from, r.point) > along))
            return true;
    }
    return false;
}
// A ray that went through where a face should be, and none of the same fan that met it: it isn't there (glass broken, a door opened, a car gone).
inline void Denied(World& w, const Ray& r, bool soldiers, unsigned long long now) {
    if (!r.have || r.hit || r.shot)  // (something's there, if not one to stop at yet: a soldier seen once)
        return;
    for (Patch& p : w.slide.patch)
        if (float from[3]; Fresh(p, now) && p.soldier == soldiers && r.at > p.seen) {
            FromFace(w, p, r.from, from);  // (begun before it, not in it: from in there nothing's met)
            if (Into in; Dot(from, p.normal) > 0.0f && GoesInto(w, p, r.from, r.to, -0.01f, -0.05f, in))
                p = Patch{};
        }
}
// The rays round the faces back: an edge, or that it goes on.
inline void Edges(World& w, unsigned long long now) {
    const Slide& o = w.slide;
    for (int k = 0; k < 4; ++k) {
        const Ray r = Now(w, kEdge0 + k, now);
        if (!r.have)
            continue;
        for (Patch& p : w.slide.patch) {
            float from[3], at[3];
            FromFace(w, p, r.from, from);
            if (!Fresh(p, now) || p.soldier || std::fabs(Dot(from, p.normal) + kEdgeBehind) > 0.006f)
                continue;
            Patch::Side& s = p.side[k];
            const float sign = k & 1 ? -1.0f : 1.0f;
            const float* const dir = p.dir[k >> 1];
            // (Asked round this one's own place, not another's in the same plane.)
            FromFace(w, p, r.to, at);
            if (std::fabs(Dot(at, p.dir[0]) - p.met[0]) > 0.30f + o.gone * 6.0f || std::fabs(Dot(at, p.dir[1]) - p.met[1]) > 0.30f + o.gone * 6.0f)
                continue;
            if (r.shot) {
                FromFace(w, p, r.point, at);
                if (!(r.normal[0] * dir[0] + r.normal[1] * dir[1] + r.normal[2] * dir[2] > 0.1f) && sign > 0.0f)
                    continue;
                if (!(-(r.normal[0] * dir[0] + r.normal[1] * dir[1] + r.normal[2] * dir[2]) > 0.1f) && sign < 0.0f)
                    continue;
                s.known = 2, s.to = sign * Dot(at, dir);
                for (int i = 0; i < 3; ++i)
                    s.corner[i] = r.point[i] + static_cast<float>(w.room.origin[i]) + p.normal[i] * kEdgeBehind;
                std::memcpy(s.normal, r.normal, sizeof(s.normal));
                // (A blunt corner, a post's of six sides: what's met there is the next face, and it's known before the gun is past the edge of this one. Else it was let go of there, 6 cm in the next
                // before a ray from the gun itself had met that. A top or a slope he stands on isn't noted here.)
                if (r.hit && r.normal[1] < kFaceUp && Dot(r.normal, p.normal) > kBlunt && Dot(r.normal, p.normal) < 0.985f)
                    Noted(w, r, false, now);
            } else if (const float to = sign * Dot(from, dir); s.known != 2 || to > s.to) {  // (short of an edge known: that's further on still)
                s.known = 1, s.to = s.known == 1 ? std::fmax(s.to, to) : to;
            }
            break;
        }
    }
}
// How far aside the gun (from a to b) goes to be past the face's edge on one side, and which way: false, no edge there, or none the gun can be past.
inline bool Beside(const World& w, const Patch& p, int side, const float* forward, const float* a, const float* b, float* way, float& by) {
    const Patch::Side& s = p.side[side];
    if (s.known != 2)
        return false;
    const float sign = side & 1 ? -1.0f : 1.0f;
    float edge[3];
    Cross(p.normal, s.normal, edge);
    std::memcpy(way, s.normal, sizeof(s.normal));
    if (Dot(forward, s.normal) >= 0.0f && Length(edge) > 0.1f) {  // (the barrel leaves the thing's side behind the edge: past the edge itself is enough)
        float m[3];
        Cross(edge, forward, m);
        if (const float n = Length(m); n > 0.1f) {
            const float turn = (Dot(m, p.dir[side >> 1]) * sign < 0.0f ? -1.0f : 1.0f) / n;
            for (int i = 0; i < 3; ++i)
                way[i] = m[i] * turn;
        }
    }
    float A[3], B[3];
    for (int i = 0; i < 3; ++i) {
        const float c = s.corner[i] - static_cast<float>(w.room.origin[i]);
        A[i] = c - a[i], B[i] = c - b[i];
    }
    by = std::fmax(std::fmax(Dot(way, A), Dot(way, B)) + kAsideOff, 0.0f);
    return Fine(way, 3) && by < 5.0f;
}

// ---- Out of what it's in ----
// The hand drawn through a face: on its way there from where it is; the hand itself in a thing: from its shoulder.
inline bool HandInto(const World& w, int k, const Moving& g, const float* push, float skin, Into& in) {
    const bool within = w.gripIn && g.arm;
    if (g.loose || (!within && Length(push) < 0.005f))
        return false;
    const float to[3] = {g.grip[0] + push[0], g.grip[1] + push[1], g.grip[2] + push[2]};
    return GoesInto(w, w.slide.patch[k], within ? g.shoulder : g.grip, to, skin, 0.0f, in);
}
// The gun's own places, its magazine's, its stock's, its sides', in a face: the deepest one, on its way there from the bore at the hand. (A top is theirs only where the gun rests by it.)
// (... and a top by a hair less than it goes on: let up over a low wall right before its front it isn't in the top of it.)
inline bool PlaceInto(const World& w, int k, const Moving& g, const float* push, float skin, Into& in, int& which) {
    const Patch& p = w.slide.patch[k];
    if (!(w.slide.deepest[k] - Dot(push, p.normal) > -skin) || (p.normal[1] > kFaceUp && !g.tops))
        return false;
    const float a[3] = {g.grip[0] + push[0], g.grip[1] + push[1], g.grip[2] + push[2]};
    bool any = false;
    for (int j = 0; j < g.places; ++j) {
        const float b[3] = {g.place[j][0] + push[0], g.place[j][1] + push[1], g.place[j][2] + push[2]};
        if (Into one; GoesInto(w, p, a, b, skin, p.normal[1] > kFaceUp ? -0.01f : 0.0f, one) && (!any || one.depth > in.depth))
            any = true, in = one, which = j;
    }
    return any;
}
// Whether the gun moved by so much is in none of the faces known, nor its hand drawn through one.
inline bool FreeAt(const World& w, const Moving& g, const float* push, unsigned long long now, float* reach = nullptr) {
    const float a[3] = {g.grip[0] + push[0], g.grip[1] + push[1], g.grip[2] + push[2]}, b[3] = {g.tip[0] + push[0], g.tip[1] + push[1], g.tip[2] + push[2]};
    bool free = true;
    for (int k = 0; k < Slide::kPatches; ++k) {
        Into in;
        if (!Fresh(w.slide.patch[k], now))
            continue;
        if (GoesInto(w, w.slide.patch[k], a, b, 0.0f, 0.0f, in)) {
            free = false;
            if (reach)
                *reach = std::fmax(*reach, (1.0f - std::fmin(in.share, 1.0f)) * Apart(a, b) + kSkin);
        } else if (int which = 0; HandInto(w, k, g, push, 0.0f, in) || PlaceInto(w, k, g, push, 0.0f, in, which)) {
            free = false;
        }
        if (!free && !reach)
            return false;
    }
    return free;
}
// How fast the gun turns (radians a second).
inline float Turning(const Moving& g) {
    return Apart(g.speed[0], g.speed[1]) / std::fmax(Apart(g.grip, g.tip), 0.1f);
}
// Out of everything known, from the push it has on. The gun's way out (least false): the one each face had the last picture if it's still about as short, so that it doesn't go to and fro
// between two alike. round: past an edge of it too, not only back. least: the shortest from where it is, for a gun that was free there the picture before.
inline bool OutOf(World& w, const Moving& g, unsigned long long now, bool least, bool round, float* push, float& depth) {
    Slide& o = w.slide;
    const float slack = o.gone * 1.5f;
    bool any = false;
    const auto out = [&](Patch& p, int k, const float* a, const float* b, float deep, float against, float aside, float* by, bool place = false) {
        float best[3];
        if (least || place) {
            for (int i = 0; i < 3; ++i)
                best[i] = p.normal[i] * (deep + (place ? kPlaceSkin : kSkin));
        } else {
            WayOut(g.forward, p.normal, deep + kSkin, against, best);
        }
        float cost = Length(best) * (!least && p.by == 0 ? 0.75f : 1.0f);
        int which = 0;
        for (int side = 0; side < 4 && round; ++side) {
            float way[3], off = 0.0f;
            const bool same = !least && p.by == 1 + side;
            if (!Beside(w, p, side, g.forward, a, b, way, off))
                continue;
            // (Up over it with its magazine too, not the barrel alone: whatever of the gun is past the face.)
            for (int j = 0; j < g.places && k == o.armAt; ++j) {
                float d[3], over = 0.0f;
                FromFace(w, p, g.place[j], d);
                for (int i = 0; i < 3; ++i)
                    d[i] += push[i], over += way[i] * (p.side[side].corner[i] - static_cast<float>(w.room.origin[i]) - g.place[j][i] - push[i]);
                if (Dot(d, p.normal) < 0.0f)
                    off = std::fmax(off, over + kPlaceSkin);
            }
            if (off > (aside + kAsideOff) * (same ? kAsideKept : 1.0f) || off * (same ? 0.75f : 1.0f) >= cost)
                continue;
            if (!least && !same && !p.soldier && (-Dot(g.speed[1], p.normal) > kRunsIn || (o.have && Length(g.speed[1]) > kGoes && Turning(g) < kTurns))) {
                float there[3], pushed[3];
                for (int i = 0; i < 3; ++i)
                    there[i] = b[i] + way[i] * off, pushed[i] = push[i] + way[i] * off;
                if (!SeenFree(w, there, now)) {
                    if (o.tried < Slide::kTries)
                        std::memcpy(o.tries[o.tried++], pushed, sizeof(pushed));
                    continue;
                }
            }
            cost = off * (same ? 0.75f : 1.0f), which = 1 + side;
            for (int i = 0; i < 3; ++i)
                best[i] = way[i] * off;
        }
        if (!least) {
            // (Its edges not known yet, and a long way back: a moment as it was, the answers are on their way.)
            if (!place && which == 0 && p.by < 0 && Length(best) > 0.06f && now - p.since < 50 && !p.soldier && (!p.side[0].known || !p.side[1].known || !p.side[2].known || !p.side[3].known))
                o.waits = true;
            p.by = which, p.used = now;
            o.held = k;
        }
        std::memcpy(by, best, sizeof(best));
    };
    if (o.armAt >= 0) {
        Patch& p = o.patch[o.armAt];
        float a[3], b[3], G[3], T[3], by[3];
        for (int i = 0; i < 3; ++i)
            a[i] = g.grip[i] + push[i], b[i] = g.tip[i] + push[i];
        FromFace(w, p, a, G), FromFace(w, p, b, T);
        const float deep = std::fmax(-Dot(G, p.normal), -Dot(T, p.normal));
        bool along = true;  // (moved aside past an edge of it already: out)
        for (int k = 0; k < 4 && least; ++k)
            along = along && !(p.side[k].known == 2 && (k & 1 ? -1.0f : 1.0f) * Dot(G, p.dir[k >> 1]) > p.side[k].to + 0.005f);
        if (deep > -kSkin && along) {
            out(p, o.armAt, a, b, deep, Within(-Dot(g.forward, p.normal), 0.0f, 1.0f), kAsideArm, by);
            for (int i = 0; i < 3; ++i)
                push[i] += by[i];
            depth = std::fmax(deep, 0.0f);
            any = true;
        }
    }
    for (int turn = 0; turn < 6; ++turn) {
        float a[3], b[3], by[3];
        for (int i = 0; i < 3; ++i)
            a[i] = g.grip[i] + push[i], b[i] = g.tip[i] + push[i];
        int nearest = -1;
        bool hand = false;
        Into in, first;
        const float skin = turn ? kSkin - 0.001f : kSkin;
        for (int k = 0; k < Slide::kPatches && !hand; ++k) {
            if (!Fresh(o.patch[k], now))
                continue;
            if (k != o.armAt && HandInto(w, k, g, push, skin, in))
                nearest = k, first = in, hand = true;
            else if (GoesInto(w, o.patch[k], a, b, skin, slack, in) && (nearest < 0 || in.share < first.share))
                nearest = k, first = in;
        }
        int place = -1;
        for (int k = 0; k < Slide::kPatches && nearest < 0; ++k)
            if (Fresh(o.patch[k], now) && PlaceInto(w, k, g, push, turn ? kPlaceSkin - 0.001f : kPlaceSkin, in, place))
                nearest = k, first = in;
        if (nearest < 0)
            break;
        if (place >= 0) {  // (the barrel's clear, but not the rest of the gun)
            if (!least)
                o.placeAt = place;
            for (int i = 0; i < 3; ++i)
                b[i] = g.place[place][i] + push[i];
            out(o.patch[nearest], nearest, a, b, first.depth, first.against, kAside, by, true);
        } else if (hand)  // (drawn back into something behind: off that, whatever's ahead goes by the next turn)
            for (int i = 0; i < 3; ++i)
                by[i] = o.patch[nearest].normal[i] * (first.depth + kSkin);
        else
            out(o.patch[nearest], nearest, a, b, first.depth, first.against, kAside, by);
        for (int i = 0; i < 3; ++i)
            push[i] += by[i];
        depth = std::fmax(depth, first.depth);
        any = true;
        if (!least && o.tried < Slide::kTries)
            std::memcpy(o.tries[o.tried++], push, 3 * sizeof(float));
    }
    return any;
}

// The barrel and the hand alone. A rifle is longer than a door is wide: held across one, or turned round in it, there's no place for all of it. Then the barrel stays out, whatever its stock and
// its magazine are in behind it.
// loose: wherever its hand is, too: on its way from one place to another it may be round a corner from that for a moment.
inline Moving Bare(const Moving& g, bool loose = false) {
    Moving m = g;
    m.places = 0, m.loose = loose;
    return m;
}

// ---- The way over from one way out to another ----
// Whether the straight way from one push to another is free, and how far back along the barrel would have it so.
inline bool FreeWay(const World& w, const Moving& g, const float* from, const float* to, unsigned long long now, float* reach = nullptr) {
    const int n = static_cast<int>(Within(Apart(from, to) / 0.03f, 1.0f, 20.0f)) + 1;
    bool free = true;
    if (g.loose) {  // (then the hand's own way there goes through nothing)
        float a[3], b[3];
        for (int i = 0; i < 3; ++i)
            a[i] = g.grip[i] + from[i], b[i] = g.grip[i] + to[i];
        for (const Patch& p : w.slide.patch)
            if (Into in; Fresh(p, now) && GoesInto(w, p, a, b, 0.0f, 0.0f, in))
                return false;
    }
    for (int k = 1; k < n && (free || reach); ++k) {
        const float at[3] = {from[0] + (to[0] - from[0]) * k / n, from[1] + (to[1] - from[1]) * k / n, from[2] + (to[2] - from[2]) * k / n};
        free = FreeAt(w, g, at, now, reach) && free;
    }
    return free;
}
// The gun from where it was drawn the last picture toward where it's to be: kOver for the whole way, round what's between. It's out of everything at each step: he moved since, so first it goes
// by the shortest way out of what that took it into.
inline void StepOver(World& w, const Moving& g, float dt, unsigned long long now, float* push) {
    Slide& o = w.slide;
    float at[3], target[3], none = 0.0f;
    std::memcpy(target, push, sizeof(target));
    // (A snap of the stick: where it was drawn is nowhere any more, the barrel stands otherwise in the room. There at once, by what's known, and by
    // what the first answers from there say.)
    const float yaw = YawOf(w.room.toWorld);
    if (o.haveYaw && std::fabs(Wrap(yaw - o.yaw)) > kSnaps)
        o.snapAt = now;
    if (o.have && o.snapAt && now - o.snapAt <= 100) {
        std::memcpy(at, target, sizeof(at));
        OutOf(w, g, now, true, true, at, none);  // (its stock, its magazine too)
        if (!FreeAt(w, Bare(g, true), at, now))
            std::memcpy(at, target, sizeof(at));
        std::memcpy(push, at, sizeof(at));
        std::memcpy(o.drawn, at, sizeof(at));
        std::memcpy(o.goal, at, sizeof(at));
        o.left = 0.0f, o.yaw = yaw;
        return;
    }
    o.yaw = yaw, o.haveYaw = true;
    if (!o.have) {
        for (int i = 0; i < 3; ++i)
            o.drawn[i] = o.waits ? 0.0f : push[i];
        std::memcpy(push, o.drawn, sizeof(o.drawn));
        o.have = !o.waits, o.left = 0.0f;
        return;
    }
    std::memcpy(at, o.drawn, sizeof(at));
    OutOf(w, g, now, true, true, at, none);
    const Moving bare = Bare(g, true);
    const float most = o.gone * 1.5f + 0.03f;
    bool within = false;
    if (!FreeAt(w, bare, at, now) || Apart(at, o.drawn) > most) {  // (its stock out of one thing put its barrel in another, or is itself a long way in)
        std::memcpy(at, o.drawn, sizeof(at));
        OutOf(w, bare, now, true, true, at, none);
    }
    if (o.waits)
        std::memcpy(target, at, sizeof(at));
    if (Apart(at, o.drawn) > most) {  // (deep in something nothing told of: out of it in a few pictures, not at once; from where it was drawn in the world, free the picture before)
        for (int i = 0; i < 3; ++i)
            at[i] = o.drawn[i] - g.speed[0][i] * dt;
        if (o.waits) {
            std::memcpy(push, at, sizeof(at));
            std::memcpy(o.drawn, at, sizeof(at));
            return;
        }
        if (!(o.left > 0.0f))
            o.since = now;
        within = dt > 0.018f;  // (few pictures a second: out of it goes before how far in one)
        o.left = std::fmin(o.left > 0.0f ? o.left : kOver, std::fmax(dt * 3.0f, 0.04f));
    }
    const float off = Apart(at, target);
    if (!Fine(at, 3) || (!(o.left > 0.0f) && off <= o.gone * 1.5f + 0.015f)) {
        std::memcpy(at, target, sizeof(at));
        o.left = 0.0f;
    } else {
        if (!(o.left > 0.0f))
            o.left = kOver, o.since = now;
        else if (Apart(target, o.goal) > o.gone * 1.5f + 0.05f)
            o.since = now;  // (to another place than the picture before)
        // The shortest free way: straight; to its side first, then along the barrel; along it, then to the side; or back as far as clears all between, across, and on.
        const float back[2] = {-Dot(at, g.forward), -Dot(target, g.forward)};
        // The hand itself in a thing's end: round that, by the shoulder's side of it.
        float way[5][3][3], reach = 0.0f, best = FLT_MAX;
        const int legs[5] = {0, 1, 1, 2, 2}, ways = o.armAt >= 0 ? 5 : 4;
        int pick = -1;
        const float deep = std::fmax(back[0], back[1]);
        for (int i = 0; i < 3; ++i) {
            const float side[2] = {at[i] + g.forward[i] * back[0], target[i] + g.forward[i] * back[1]};
            way[1][0][i] = side[1] - g.forward[i] * back[0];
            way[2][0][i] = side[0] - g.forward[i] * back[1];
            way[3][0][i] = side[0] - g.forward[i] * deep, way[3][1][i] = side[1] - g.forward[i] * deep;
        }
        FreeWay(w, g, way[3][0], way[3][1], now, &reach);
        for (int i = 0; i < 3; ++i)
            way[3][0][i] -= g.forward[i] * reach, way[3][1][i] -= g.forward[i] * reach;
        if (ways == 5) {
            const Patch& p = o.patch[o.armAt];
            for (int end = 0; end < 2; ++end) {
                const float* const from = end ? target : at;
                float a[3], b[3], A[3], B[3];
                for (int i = 0; i < 3; ++i)
                    a[i] = g.grip[i] + from[i], b[i] = g.tip[i] + from[i];
                FromFace(w, p, a, A), FromFace(w, p, b, B);
                const float out = std::fmax(-std::fmin(Dot(A, p.normal), Dot(B, p.normal)) + kSkin, 0.0f);
                for (int i = 0; i < 3; ++i)
                    way[4][end][i] = from[i] + p.normal[i] * out;
            }
        }
        // (No way for all of it: the shortest for the barrel and the hand.)
        for (int all = 1; all >= 0 && pick < 0; --all) {
            const Moving& its = all ? g : bare;
            for (int k = 0; k < ways; ++k) {
                std::memcpy(way[k][legs[k]], target, sizeof(target));
                float whole = 0.0f;
                bool free = true;
                const float* from = at;
                for (int leg = 0; leg <= legs[k]; ++leg) {
                    whole += Apart(from, way[k][leg]);
                    free = free && FreeWay(w, its, from, way[k][leg], now) && FreeAt(w, its, way[k][leg], now);
                    from = way[k][leg];
                }
                if (free && whole < best) {
                    best = whole, pick = k;
                    if (k == 0)
                        break;
                }
            }
        }
        const bool none_ = pick < 0;
        if (none_)
            pick = 0, best = off;
        // (In what's left of the time; a long way round, or one grown longer since it began, no faster than kFast, but for no longer than twice the time.)
        // (He stands or walks along: no further in a picture than kAPicture, and for as long as that takes. At a run, or turning, it's to be gone in time.)
        const float swing = (Turning(g) - kTurns) * 4.0f;
        const float quick = within ? 1.0f : Within(std::fmax(std::fmax(Length(g.speed[0]), Length(g.speed[1])) - kRuns, swing), 0.0f, 1.0f);
        // (Few pictures a second: as far as he goes himself in one, if that's more. Slower, it was still on the wrong side of a jamb as he had gone past it.)
        const float fast = std::fmin(kFast, std::fmax(kAPicture / std::fmax(dt, 0.001f), dt > 0.018f ? Length(g.speed[0]) : 0.0f));
        float top = fast + (kFast - fast) * quick;
        // (guntops.h: never more than that in a picture while he stands, his hand no faster than a metre a second.)
        const float hurry = Within((std::fmax(Length(g.speed[0]), Length(g.speed[1])) - 1.0f) * 3.0f, quick, 1.0f);
        // (But back past a post's edge, across and on, half a metre and more with no top in it, is as quick as ever: slower, what was known of the post was gone before the gun was past it, and it went home
        // through it.)
        const guntops::Tops& tops = w.slide.stay.tops;
        const auto rises = [&](const float* to) { return std::fabs(to[1] - g.forward[1] * Dot(to, g.forward)) > 0.01f; };
        const bool round = (pick == 1 || pick == 3) && best > 0.5f && !w.slide.stay.have && !(tops.layAt && now <= tops.layAt + 1000) && !rises(at) && !rises(target);
        const bool even = tops.on && hurry < 1.0f && !round, home = !none_ && pick == 0 && Length(target) < 0.003f;
        // (Into the hands, nothing between: all of it in kHome, a long way in longer steps.)
        if (home)
            top = std::fmax(top, std::fmin(best / std::fmax(kHome - static_cast<float>(now - o.since) * 0.001f, std::fmax(dt, 0.001f)), kFast));
        // (No way at all, and few pictures a second: not waited for as long, he goes 7 cm on in each.)
        const bool last = now - o.since >= static_cast<unsigned long long>(kOver * (none_ && dt > 0.018f ? 700.0f : 4000.0f - 2000.0f * quick));
        // (None at all: out of everything where it is, till one opens; for twice the time at the most, then it's there at once, never drawn on its way through the thing.)
        float go = last ? best : none_ && FreeAt(w, bare, at, now) ? 0.0f : std::fmin(Within(best / std::fmax(o.left, 0.001f), std::fmin(kSlow, top), top + Length(g.speed[0])) * dt, best);
        o.far_ = home && (o.far_ || best > guntops::kStepMost * kHome);  // (his hands free, and further off than that gets there in kHome: as before)
        if (even)
            go = std::fmin(go, std::fmax(o.far_ ? std::fmin(best / std::fmax(kHome - static_cast<float>(now - o.since) * 0.001f, dt), kFast) * dt : 0.0f, guntops::Once(dt) + std::fmax(kFast * dt - guntops::Once(dt), 0.0f) * hurry - o.spent));
        if (even && pick == 0 && go > 0.0f && at[1] < target[1])  // (up onto a thing from before it: up first, never across its edge)
            if (const float rise = std::fmin(go, target[1] - at[1]); rise > 0.0f)
                at[1] += rise, go -= rise;
        const float* from = at;
        float to[3];
        std::memcpy(to, at, sizeof(to));
        for (int leg = 0; leg <= legs[pick]; ++leg) {
            const float size = Apart(from, way[pick][leg]), share = size > 1e-5f ? std::fmin(go / size, 1.0f) : 1.0f;
            for (int i = 0; i < 3; ++i)
                to[i] = from[i] + (way[pick][leg][i] - from[i]) * share;
            go -= size;
            if (!(go > 0.0f))
                break;
            from = way[pick][leg];
        }
        std::memcpy(at, to, sizeof(at));
        o.left = Apart(at, target) < 0.002f ? 0.0f : std::fmax(o.left - dt, 0.0001f);
    }
    std::memcpy(o.goal, target, sizeof(target));
    std::memcpy(push, at, sizeof(at));
    std::memcpy(o.drawn, push, sizeof(o.drawn));
}

// ---- The gun, a picture ----
// push: how far it's to be moved from there. False: nothing's known (no answers).
inline bool SlideOut(World& w, const Moving& g, unsigned long long now, float* push, float& depth) {
    Slide& o = w.slide;
    push[0] = push[1] = push[2] = 0.0f;
    depth = 0.0f;
    o.waits = false, o.tried = 0;
    const Ray barrel = Now(w, kBarrel, now), sweep = Now(w, kSweep, now), arm = Now(w, kArmIn, now), body = Now(w, kBarrelBody, now), back = Now(w, kBehind, now);
    const auto note = [&](const Ray& r, bool soldier, int tag = -1) {
        const int k = r.have && r.hit && !(g.floor && OnFloor(w, r.point, r.normal)) && !OnStay(w, r.point, r.normal, now) ? Noted(w, r, soldier, now) : -1;
        if (k >= 0 && r.at >= o.patch[k].seen)
            o.patch[k].tag = tag;
        return k;
    };
    note(back, false);
    o.next = note(sweep, false);
    o.at = note(barrel, false);
    for (int k = 0; k < Slide::kTries; ++k) {
        const Ray r = Now(w, kTried0 + k, now);
        note(r, false, kTried0 + k);
        Denied(w, r, false, now);
    }
    if (g.soldiers)
        note(body, true);
    for (const int tag : {static_cast<int>(kLow), static_cast<int>(kLowNext), static_cast<int>(kSide), static_cast<int>(kMen0), static_cast<int>(kMen0) + 1, static_cast<int>(kMen0) + 2}) {
        const Ray r = Now(w, tag, now);
        note(r, false, tag);
        Denied(w, r, false, now);
    }
    if (g.tops)
        for (int k = 0; k < kProbes; ++k)
            if (const Ray r = Now(w, kUnder + k, now); r.have && r.hit && r.normal[1] > kFaceUp)
                note(r, false, kUnder + k);
    // The hand itself in something, by a face it went in through: it's held by whatever is between it and the shoulder till it's been seen free.
    o.armAt = -1;
    if (g.arm && arm.have) {
        Across a;
        const float slack = kPatchGun + o.gone * 2.0f;
        const bool top = arm.normal[1] > kFaceUp;  // (a table's: the hand let down through it, not one put under it)
        const bool in = arm.hit && (!top || g.tops) && !(g.floor && OnFloor(w, arm.point, arm.normal)) && Crosses(arm.point, arm.normal, g.shoulder, g.grip, slack, 0.0f, a);
        const int k = in ? Noted(w, arm, false, now) : -1;
        // (Walked or turned into it sideways, no face of it crossed by the hand that the arm's ray meets: the hand's in it if the ray back from it to the shoulder leaves nothing, or just there.)
        const Ray home = Now(w, kArmHome, now);
        const bool within = in && !top && a.depth > 0.01f && home.have && (!home.hit || Apart(home.point, arm.point) < 0.02f);
        w.gripIn = in && (w.gripIn || within || (k == o.held && o.have && w.gun.pushed > 0.0f) || CameThrough(w, 2, arm, 0.0f, g.grip, now));
        o.armAt = w.gripIn ? k : -1;
    } else if (!g.arm) {
        w.gripIn = false;
    }
    Denied(w, barrel, false, now), Denied(w, sweep, false, now), Denied(w, back, false, now), Denied(w, body, true, now);
    Edges(w, now), StayEdges(w, now);
    for (int k = 0; k < Slide::kPatches; ++k) {
        o.deepest[k] = -FLT_MAX;
        for (int j = 0; j < g.places && Fresh(o.patch[k], now); ++j) {
            float d[3];
            FromFace(w, o.patch[k], g.place[j], d);
            o.deepest[k] = std::fmax(o.deepest[k], -Dot(d, o.patch[k].normal));
        }
    }
    o.placeAt = -1;
    const bool any = OutOf(w, g, now, false, true, push, depth);
    if (any && !FreeAt(w, g, push, now)) {  // (aside of one thing in another, a room's corner: back, then)
        float other[3] = {}, deep = 0.0f;
        OutOf(w, g, now, false, false, other, deep);
        if (FreeAt(w, g, other, now)) {
            std::memcpy(push, other, sizeof(other));
        } else if (const Moving bare = Bare(g); g.places && !FreeAt(w, bare, push, now)) {  // (no place for all of it: one for its barrel)
            for (const bool aside : {true, false}) {
                float its[3] = {};
                OutOf(w, bare, now, false, aside, its, deep);
                if (FreeAt(w, bare, its, now)) {
                    std::memcpy(push, its, sizeof(its));
                    break;
                }
            }
        }
    }
    for (Patch& p : o.patch)
        if (p.used != now)
            p.by = -1;
    return any || barrel.have;
}

// Its two ends' ways: the soldier's, and the hands' in the room (evened over a few pictures).
inline void SlideMoving(World& w, const FrameIn& in, Moving& m) {
    Slide& o = w.slide;
    const Going g = GoingOf(w.room);
    const float dt = Seconds(in.dt);
    Ahead(w.room, g, in.headPose, w.toWorld, dt, m.toWorld);
    // (He runs up to a wall and stops: his way over the last kMoveWindow says he goes on for a few pictures. His shoulder never does, past a face known.)
    float stops[Slide::kPatches][3];
    int stopping = 0;
    for (int k = 0; k < Slide::kPatches && g.then && in.haveShoulder && Fine(in.shoulder, 3); ++k) {
        const Patch& p = o.patch[k];
        if (!Fresh(p, in.now) || p.soldier || std::fabs(p.normal[1]) > kFaceUp)
            continue;
        float is[3], will[3], at[3], next[3];
        Place(w.toWorld, in.shoulder, is), Place(m.toWorld, in.shoulder, will);
        FromFace(w, p, is, at), FromFace(w, p, will, next);
        const float front = Dot(at, p.normal), by = std::fmin(front, kBodyRoom) - Dot(next, p.normal);
        bool before = front > 0.0f && by > 0.0f;
        for (int side = 0; side < 4 && before; ++side)
            before = (side & 1 ? -1.0f : 1.0f) * Dot(next, p.dir[side >> 1]) <= Reaches(p, side, 0.0f);
        if (!before)
            continue;
        for (int i = 0; i < 3; ++i)
            m.toWorld[i * 4 + 3] += p.normal[i] * by;
        std::memcpy(stops[stopping++], p.normal, sizeof(p.normal));
    }
    float room[12], most = 0.0f;
    Then(in.headPose, in.gunPose, room);
    for (int e = 0; e < 2; ++e) {
        float at[3], own[3], by[3];
        Place(room, e ? in.tip : in.grip, at);
        for (int i = 0; i < 3; ++i) {
            const float v = o.haveEnds && dt > 1e-4f ? (at[i] - o.ends[e][i]) / dt : 0.0f;
            o.speed[e][i] += (v - o.speed[e][i]) * (o.haveEnds ? 0.4f : 1.0f);
            o.ends[e][i] = at[i];
        }
        Turn(w.room.toWorld, o.speed[e], own);
        SpeedAt(w.room, g, at, by);
        for (int k = 0; k < stopping; ++k)
            if (const float into = std::fmin(Dot(by, stops[k]), 0.0f); into < 0.0f)
                for (int i = 0; i < 3; ++i)
                    by[i] -= stops[k][i] * into;
        for (int i = 0; i < 3; ++i)
            m.speed[e][i] = own[i] + by[i];
        most = std::fmax(most, Length(m.speed[e]) * dt);
    }
    o.haveEnds = true;
    o.gone = most;
}

// The gun's own places: of each part (solidrun.cpp's: its hull's points) the lowest as it's held, the furthest to the left, the right, ahead and back.
inline void PlacesOf(const FrameIn& in, const float* pose, Moving& m) {
    float bore[3];
    Place(pose, in.grip, bore);
    const float by[3] = {m.grip[0] - bore[0], m.grip[1] - bore[1], m.grip[2] - bore[2]};  // (lifted already)
    m.places = 0;
    for (int k = 0; k < in.probes && k < kProbes; ++k) {
        const Probe& p = in.probe[k];
        const int n = p.n < 0 ? 0 : p.n > Probe::kMost ? Probe::kMost : p.n;
        int most[5] = {-1, -1, -1, -1, -1};
        const auto high = [&](int i) { return pose[4] * p.points[i][0] + pose[5] * p.points[i][1] + pose[6] * p.points[i][2]; };
        for (int i = 0; i < n; ++i) {
            if (!Fine(p.points[i], 3))
                continue;
            if (most[0] < 0 || high(i) < high(most[0]))
                most[0] = i;
            if (most[1] < 0 || p.points[i][0] < p.points[most[1]][0])
                most[1] = i;
            if (most[2] < 0 || p.points[i][0] > p.points[most[2]][0])
                most[2] = i;
            if (most[3] < 0 || p.points[i][2] > p.points[most[3]][2])
                most[3] = i;
            if (most[4] < 0 || p.points[i][2] < p.points[most[4]][2])
                most[4] = i;
        }
        for (int e = 0; e < 5; ++e) {
            bool again = most[e] < 0 || m.places >= Moving::kPlaces;
            for (int j = 0; j < e; ++j)
                again = again || most[j] == most[e];
            if (again)
                continue;
            float at[3];
            Place(pose, p.points[most[e]], at);
            for (int i = 0; i < 3; ++i)
                m.place[m.places][i] = at[i] + by[i];
            m.end[m.places++] = p.points[most[e]][2] > in.tip[2] - 0.05f;
        }
    }
}

inline void SlideGun(World& w, const Switches&, const FrameIn& in, Moving& m, Why shut, const float* pose, float* push) {
    Slide& o = w.slide;
    PlacesOf(in, pose, m);
    push[0] = push[1] = push[2] = 0.0f;
    float depth = 0.0f;
    const bool known = SlideOut(w, m, in.now, push, depth);
    w.gunDepth = depth;
    w.tally.deepest = std::fmax(w.tally.deepest, depth);
    if (shut != Why::kHolds && !(shut == Why::kNoAnswer && known)) {
        push[0] = push[1] = push[2] = 0.0f;
        LetGo(w.gun, shut);
        o.have = false, o.left = 0.0f;
        for (int i = 0; i < 3; ++i)
            o.drawn[i] = 0.0f;
        return;
    }
    // (With no room before the eye along its sights, only wall to aim at: down past the eye with as little of it as gets there.)
    const float back = -Dot(push, m.forward), room = in.roomToEyes >= 0.0f ? in.roomToEyes : 0.0f;
    if (back > room) {
        const float under[3] = {0.0f, -1.0f, 0.0f};
        float low[3];
        Turn(pose, under, low);
        const float by = std::fmin((back - room) * 2.0f, kGunDrop) / std::fmax(Length(low), 0.5f);
        for (int i = 0; i < 3; ++i)
            push[i] += low[i] * by;
    }
    if (!Fine(push, 3))
        push[0] = push[1] = push[2] = 0.0f;
    if (o.waits && o.held >= 0)
        o.patch[o.held].by = -1;
    StepOver(w, m, Seconds(in.dt), in.now, push);
    if (!(Length(push) > 0.0f)) {
        w.gun.ease = 1.0f, w.gun.pushed = 0.0f, w.gun.why = Why::kHolds;
        return;
    }
    const float share = EaseIn(w.gun, in.dt);
    for (int i = 0; i < 3; ++i)
        push[i] *= share;
    w.gun.pushed = Length(push);
    w.gun.why = Why::kHolds;
    w.gunBy = o.armAt >= 0 ? kArmIn : o.held >= 0 && o.patch[o.held].soldier ? kBarrelBody : kBarrel;
    if (w.gunBy == kBarrel && !w.rays[kBarrel].hit)  // (what the log names: the ray that met it)
        for (const int tag : {static_cast<int>(kLow), static_cast<int>(kLowNext), static_cast<int>(kSide), static_cast<int>(kTried0), static_cast<int>(kSweep)})
            if (w.rays[tag].hit) {
                w.gunBy = tag;
                break;
            }
}

// A man pushes the gun (solidmen.h; there: so far off the hands he has it): what else is there has to be known before it's in it, and stay known however he turns it about.
inline void MenAsks(World& w, const Moving& g, const float* there, unsigned long long now) {
    Slide& o = w.slide;
    const float mens = Length(o.men), mid[3] = {0.5f * (g.grip[0] + g.tip[0]), 0.5f * (g.grip[1] + g.tip[1]), 0.5f * (g.grip[2] + g.tip[2])};
    const int all = 3 + g.places;
    const auto at = [&](int k) { return k == 0 ? g.grip : k == 1 ? g.tip : k == 2 ? mid : g.place[k - 3]; };
    int first = 0;
    for (int k = 1; k < all; ++k)
        if (Dot(at(k), o.men) > Dot(at(first), o.men))
            first = k;
    for (const int turn : {0, 1}) {
        const float* const p = at(turn ? static_cast<int>(o.pictures % static_cast<unsigned>(all)) : first);
        float a[3], b[3];
        for (int i = 0; i < 3; ++i)
            a[i] = p[i] + o.drawn[i], b[i] = p[i] + there[i] + o.men[i] * kMenPast / mens;
        Ask(w, kMen0 + turn, a, b);
    }
    // The face nearest to the gun as he has it, asked again straight at it.
    const Patch* near_ = nullptr;
    const float* of = nullptr;
    float least = 0.20f;
    for (const Patch& p : o.patch)
        for (int k = 0; k < all && Fresh(p, now) && !p.soldier; ++k) {
            const float now_[3] = {at(k)[0] + there[0], at(k)[1] + there[1], at(k)[2] + there[2]};
            float d[3];
            FromFace(w, p, now_, d);
            if (const float off = std::fabs(Dot(d, p.normal)), up = Dot(d, p.dir[0]), over = Dot(d, p.dir[1]); off < least && up < Reaches(p, 0, 0.1f) && -up < Reaches(p, 1, 0.1f) && over < Reaches(p, 2, 0.1f) && -over < Reaches(p, 3, 0.1f))
                least = off, near_ = &p, of = at(k);
        }
    if (!near_)
        return;
    float d[3], a[3], b[3];
    const float is[3] = {of[0] + there[0], of[1] + there[1], of[2] + there[2]};
    FromFace(w, *near_, is, d);
    const float off = Dot(d, near_->normal);
    for (int i = 0; i < 3; ++i)
        a[i] = is[i] + near_->normal[i] * (0.10f - off), b[i] = is[i] - near_->normal[i] * (0.05f + off);
    Ask(w, kMen0 + 2, a, b);
}

// Whether that ray's answer is of the last two pictures or so.
inline bool Fresher(const World& w, int tag, unsigned long long now) { return w.rays[tag].have && now <= w.rays[tag].at + 20; }
// The rays for the next answers.
inline void SlideAsks(World& w, const FrameIn& in, const Moving& g) {
    Slide& o = w.slide;
    const float *const gripSpeed = g.speed[0], *const tipSpeed = g.speed[1], dt = Seconds(in.dt);
    const unsigned long long now = in.now;
    const auto lead = [&](const float* speed, float pictures, float* by) {
        for (int i = 0; i < 3; ++i)
            by[i] = speed[i] * dt * pictures;
        Clamped(by, kLeadFar);
    };
    // (From inside a thing a ray says nothing of it: its start stays on this side of every face known.)
    const auto fromAt = [&](const float* start, const float* by, float* at) {
        float share = 1.0f;
        for (const Patch& p : o.patch)
            if (float G[3]; Fresh(p, now) && !p.soldier) {
                FromFace(w, p, start, G);
                const float front = Dot(G, p.normal), go = -Dot(by, p.normal);
                if (front > 0.0f && go > 0.0f && front - go < 0.02f)
                    share = std::fmin(share, std::fmax(front - 0.02f, 0.0f) / go);
            }
        for (int i = 0; i < 3; ++i)
            at[i] = start[i] + by[i] * share;
        for (const Patch& p : o.patch)  // (he stopped at it, and is still told to go on for a picture or two: past the face that holds the gun by that)
            if (float G[3]; Fresh(p, now) && !p.soldier && p.used == now) {
                FromFace(w, p, at, G);
                if (const float front = Dot(G, p.normal); front < 0.02f && front > -(o.gone * (1.5f + kLeads) + 0.01f))
                    for (int i = 0; i < 3; ++i)
                        at[i] += p.normal[i] * (0.02f - front);
            }
    };
    const auto from = [&](const float* by, float* at) { fromAt(g.grip, by, at); };
    // Those beside the barrel's and the arm's: so many a picture, in turn (an answer counts a tenth of a second).
    struct Extra {
        int tag;
        float from[3], to[3];
    } extra[15];
    int extras = 0;
    const auto also = [&](int tag, const float* f, const float* t) {
        if (extras < 15) {
            extra[extras].tag = tag;
            std::memcpy(extra[extras].from, f, 3 * sizeof(float)), std::memcpy(extra[extras++].to, t, 3 * sizeof(float));
        }
    };
    float by[3], a[3], b[3];
    lead(gripSpeed, kLeads, by), from(by, a);
    lead(tipSpeed, kLeads, by);
    for (int i = 0; i < 3; ++i)
        b[i] = g.tip[i] + g.forward[i] * kReachPast + by[i];
    Ask(w, kBarrel, a, b);
    bool faces = false;
    for (const Patch& p : o.patch)
        faces = faces || (Fresh(p, now) && !p.soldier);
    const float speed = std::fmax(Length(gripSpeed), Length(tipSpeed));
    // (The game's thread had no time for them all: the arm's and one of the others by turns, and those only with something there or him moving.)
    o.idle = !faces && !w.gripIn && !(w.gun.pushed > 0.0f) && !(w.rest.pushed > 0.0f);
    ++o.pictures;
    const bool few = now < w.spentTill, some = !few || faces || w.gripIn || speed > kSweepFrom;
    if (g.arm && some && ((!few && !o.idle) || o.turn || w.gripIn)) {
        float way[3] = {g.grip[0] - g.shoulder[0], g.grip[1] - g.shoulder[1], g.grip[2] - g.shoulder[2]};
        const float length = Length(way);
        lead(gripSpeed, kLeads, by);
        for (int i = 0; i < 3; ++i)
            b[i] = g.grip[i] + way[i] / std::fmax(length, 0.05f) * kReachPast + by[i];
        float s[3], half[3];
        for (int i = 0; i < 3; ++i)
            half[i] = w.gripIn ? 0.0f : by[i] * 0.5f;
        fromAt(g.shoulder, half, s);  // (stopped at a wall at a run, his way still told for a picture or two)
        if (length > 0.05f) {
            Ask(w, kArmIn, s, b);
            if (const Ray r = Now(w, kArmIn, now); w.gripIn || (r.have && r.hit)) {
                for (int i = 0; i < 3; ++i)
                    a[i] = g.grip[i] + by[i];
                also(kArmHome, a, s);
            }
        }
    }
    // Where it's drawn instead, and where it would be but for a second thing: that's known only by looking.
    float seenAt[Slide::kTries][3];
    int looked = 0;
    const auto look = [&](const float* push) {
        bool same = Length(push) < 0.02f || looked >= Slide::kTries;
        for (int k = 0; k < looked && !same; ++k)
            same = Apart(push, seenAt[k]) < 0.02f;
        if (same)
            return;
        std::memcpy(seenAt[looked], push, sizeof(seenAt[0]));
        lead(gripSpeed, kLeads, by);
        for (int i = 0; i < 3; ++i)
            a[i] = g.grip[i] + push[i] + by[i];
        lead(tipSpeed, kLeads, by);
        for (int i = 0; i < 3; ++i)
            b[i] = g.tip[i] + push[i] + g.forward[i] * kReachPast + by[i];
        also(kTried0 + looked++, a, b);
    };
    if (Length(o.men) > 0.005f) {
        const float there[3] = {o.drawn[0] + o.men[0], o.drawn[1] + o.men[1], o.drawn[2] + o.men[2]};
        MenAsks(w, g, there, now);
        look(there);
    }
    if (o.tried)
        look(o.tries[0]), look(o.tries[o.tried - 1]);
    look(o.drawn);
    if (speed > kSweepFrom) {
        lead(gripSpeed, kSweeps, by), from(by, a);
        lead(tipSpeed, kSweeps, by);
        for (int i = 0; i < 3; ++i)
            b[i] = g.tip[i] + g.forward[i] * kReachPast + by[i];
        also(kSweep, a, b);
    }
    // Back along the barrel: whether there's room behind the hand to draw it back into.
    if (faces) {
        lead(gripSpeed, kLeads, by), from(by, a);
        for (int i = 0; i < 3; ++i)
            b[i] = a[i] - g.forward[i] * kBackRoom;
        also(kBehind, a, b);
    }
    // The gun's magazine, its stock, its handguard: the place of them that goes first where it's going, standing each in turn; and out to that side, or left and right.
    if (g.places) {
        const bool goes = speed > kSweepFrom;
        int low = o.placeAt < g.places ? o.placeAt : -1, next = -1;
        float first = -FLT_MAX;
        for (int j = 0; j < g.places; ++j) {
            const int k = (o.part + j) % g.places;
            const float from_[3] = {g.place[k][0] - g.grip[0], g.place[k][1] - g.grip[1], g.place[k][2] - g.grip[2]};
            const float along = Dot(from_, g.forward), at = Dot(gripSpeed, g.place[k]);
            if (g.end[k] || Dot(from_, from_) - along * along < 0.05f * 0.05f)
                continue;  // (the barrel's own, near enough)
            if (next < 0)
                next = k;
            if (goes && o.placeAt < 0 && at > first)
                low = k, first = at;
        }
        const auto reach = [&](int k, int tag, float pictures, bool drawn) {
            lead(gripSpeed, pictures, by), from(by, a);
            for (int i = 0; i < 3 && drawn; ++i)
                a[i] = g.grip[i] + o.drawn[i] + by[i], by[i] += o.drawn[i];
            float way[3] = {g.place[k][0] - g.grip[0], g.place[k][1] - g.grip[1], g.place[k][2] - g.grip[2]};
            const float length = std::fmax(Length(way), 0.02f);
            for (int i = 0; i < 3; ++i)
                b[i] = g.place[k][i] + way[i] / length * kLowPast + by[i];
            also(tag, a, b);
        };
        if (low >= 0)
            reach(low, kLow, goes && o.placeAt < 0 && (o.part & 1) ? kSweeps : kLeads, false);
        if (next >= 0)  // (moved: where it's drawn, what it was moved onto; the first of them says what the hands have it in)
            reach(next, kLowNext, kLeads, Length(o.drawn) > 0.05f);
        o.part = next >= 0 ? next + 1 : o.part + 1;
        lead(gripSpeed, goes && (o.turn & 1) ? kSweeps : kLeads, by), from(by, a);
        float side[3];
        const float up[3] = {0.0f, 1.0f, 0.0f};
        Cross(up, g.forward, side);
        if (const float size = Length(side); size > 0.2f) {
            const float sideways = Dot(gripSpeed, side);
            const float sign = (std::fabs(sideways) > kSweepFrom ? (sideways < 0.0f ? -1.0f : 1.0f) : o.turn & 1 ? -1.0f : 1.0f) / size, on = 0.3f * Apart(g.grip, g.tip);
            for (int i = 0; i < 3; ++i)
                a[i] += g.forward[i] * on, b[i] = a[i] + side[i] * sign * kSideFar;
            also(kSide, a, b);
        }
    }
    // Round one of the faces: the one whose edges are least known, else in turn.
    int which = -1, most = 0;
    for (const int k : {o.armAt, o.at, o.next, o.held}) {
        if (k < 0 || !Fresh(o.patch[k], now) || o.patch[k].soldier)
            continue;
        int unknown = 1;
        for (const Patch::Side& s : o.patch[k].side)
            unknown += (s.known == 0) * 8;
        unknown += o.asked != k;
        if (unknown > most)
            most = unknown, which = k;
    }
    o.asked = which;
    if (which >= 0) {
        const Patch& p = o.patch[which];
        const bool all = most > 2 || speed > kSweepFrom;
        const float far_ = which == o.armAt ? kAsideArm + 0.04f : kAside * kAsideKept + kAsideOff;
        for (int k = all ? 0 : o.turn * 2; k < (all ? 4 : o.turn * 2 + 2); ++k) {
            const float sign = k & 1 ? -1.0f : 1.0f;
            for (int i = 0; i < 3; ++i) {
                const float in_ = p.at[i] - static_cast<float>(w.room.origin[i]) + p.dir[0][i] * p.met[0] + p.dir[1][i] * p.met[1] - p.normal[i] * kEdgeBehind;
                a[i] = in_ + p.dir[k >> 1][i] * sign * far_, b[i] = in_;
            }
            also(kEdge0 + k, a, b);
        }
    }
    // (A free hand at something, him standing or on his way: its own rays, and what lies it flat there, have the room. By what its rays met: walking, solid.h's hand is let go of.)
    const auto hand = [&](int side) {
        return w.with[side] < 0.5f && !w.byFaces[side] && (w.hands[side].pushed > 0.0f || Now(w, kPalm0 + side, now).hit || Now(w, kAhead0 + side, now).hit);
    };
    const int most_ = std::min(extras, !few ? (!o.idle ? (hand(0) || hand(1) ? kHandExtras : kExtras) : speed > kSweepFrom ? kIdleExtras + 1 : kIdleExtras) : some && !o.turn ? 1 : 0);
    o.turn = 1 - o.turn;
    int first = -1;  // (few: the one that last met what holds the gun is asked every picture, whoever's turn it is)
    for (int k = 0; k < extras && few && first < 0; ++k)
        if (HoldsIt(w, extra[k].tag))
            first = k, Ask(w, extra[k].tag, extra[k].from, extra[k].to);
    // (... and on his way, or at a face whose edges aren't known: what says how far it may go. In turn each came up once in twenty pictures: 5 cm in the side of four folders for the whole 0.15 s, a desk's edge late.
    // The face's own edges first, the one on the side it came from before the others; then what's ahead and to that side.)
    int soon[kFewExtras] = {-1, -1};
    if (few && (faces || speed > kSweepFrom))
        for (int& s : soon) {
            float best = 0.0f;
            for (int k = 0; k < extras; ++k) {
                if (k == first || k == soon[0])
                    continue;
                float worth = 0.0f;
                if (const int edge = extra[k].tag - kEdge0; edge >= 0 && edge < 4 && which >= 0) {
                    const Patch& p = o.patch[which];
                    if (p.side[edge].known == 0)
                        worth = 3.0f - Dot(p.dir[edge >> 1], gripSpeed) * (edge & 1 ? -1.0f : 1.0f) / std::fmax(speed, 0.3f);
                } else if (extra[k].tag == kSweep || extra[k].tag == kSide) {
                    worth = speed > kSweepFrom ? (extra[k].tag == kSweep) == ((o.pictures & 1) != 0) ? 1.5f : 1.0f : 0.0f;
                }
                if (worth > best && !Fresher(w, extra[k].tag, now))
                    best = worth, s = k;
            }
            if (s >= 0)
                Ask(w, extra[s].tag, extra[s].from, extra[s].to);
        }
    for (int k = 0; k < most_; ++k)
        if (const int which_ = (o.first + k) % extras; which_ != first && which_ != soon[0] && which_ != soon[1])
            Ask(w, extra[which_].tag, extra[which_].from, extra[which_].to);
    o.first = most_ < extras ? (o.first + most_) % extras : 0;
}

}  // namespace solid
