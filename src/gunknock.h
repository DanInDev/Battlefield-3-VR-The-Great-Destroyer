#pragma once
// The held gun knocks on what it hits (weapon.txt "gunknock 0/1 [log] [volume]", on without a line): a wall, a floor, a crate touched by the gun in the
// hands, or by a hand with a magazine or the knife in it, sounds once, with the game's own recordings (what is let go of lands with the same: a gun
// dropped on that ground, a gun's own metal, its plastic), and taps once in the hand that holds it. A hard hit loud, a light touch soft; leaned on it,
// pushed at it or slid along it: nothing more. Asked for by the owner on 2026-12-22, for every ground alike. docs/research/gun-knocks.md.
//
// What touches is told by the solid world's own rays (solid.h: no ray of this one's but one across the face, for what it's of), from where the hands really
// have the gun: so him walking counts, and it needn't be held out of the wall by anyone. Pure (tools/gunknocktest.cpp); src/gunknock.cpp is the game's side.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

#include "brass.h"
#include "solid.h"

namespace gunknock {

constexpr bool kOnByDefault = true;        // "gunknock" without a line
constexpr bool kLandsByDefault = true;     // "landground": what's let go of lands with the sound of what is there

// ---------------------------------------------------------------- the words
struct Words {
    bool on = kOnByDefault, log = false, lands = kLandsByDefault;
    float volume = 1.0f;
};
inline bool Taken(const char* line) {
    return line && (brass::Word(line, "gunknock") || brass::Word(line, "landground"));
}
// weapon.txt's whole text ("" or null: none). "gunknock 1", "gunknock 1 log", "gunknock 1 log 0.7", "gunknock 1 0.7".
inline Words Read(const char* text) {
    Words w;
    for (const char* at = text ? text : ""; *at;) {
        char line[96] = {};
        const char* end = std::strchr(at, '\n');
        const size_t length = end ? static_cast<size_t>(end - at) : std::strlen(at);
        std::memcpy(line, at, std::min(length, sizeof(line) - 1));
        const char* rest = nullptr;
        if (brass::Word(line, "gunknock", &rest)) {
            int on = 1;
            char a[2][16] = {};
            const int got = sscanf_s(rest, "%d %15s %15s", &on, a[0], static_cast<unsigned>(sizeof(a[0])), a[1], static_cast<unsigned>(sizeof(a[1])));
            if (got >= 1) {
                const bool lands = w.lands;
                w = Words{};
                w.lands = lands;
                w.on = on != 0;
                for (int k = 0; k + 1 < got; ++k) {
                    char* past = nullptr;
                    const float v = std::strtof(a[k], &past);
                    if (std::strcmp(a[k], "log") == 0)
                        w.log = true;
                    else if (past != a[k] && !*past && std::isfinite(v))
                        w.volume = std::clamp(v, 0.0f, 3.0f);
                }
            }
        } else if (brass::Word(line, "landground", &rest)) {
            if (int on = 1; sscanf_s(rest, "%d", &on) == 1)
                w.lands = on != 0;
        }
        if (!end)
            break;
        at = end + 1;
    }
    return w;
}

// ---------------------------------------------------------------- what touches
constexpr float kLeave = 0.010f;     // m: a touch lasts till it's this far off again (a hand's tremble)
constexpr double kFree = 0.10;       // s off a face, seen off it, and it may knock on it again ...
constexpr float kAgain = 0.6f;       // m/s ... or it hits it with this, off it for any moment
constexpr double kApart = 0.10;      // s between two knocks of one thing
constexpr double kApartMore = 0.25;  // ... while it lies on something already
constexpr float kLeast = 0.08f;      // m/s: slower than this it's laid on it, no knock
constexpr float kLeastMore = 0.25f;  // ... while it lies on something already (slid from one thing onto the next)
constexpr double kLost = 0.25;       // s without a word from the rays: nothing's known, and what it touches after that made no knock
constexpr int kFaces = 8, kTouches = 2 + solid::kProbes + 6;

// One place where the thing is at, or near, a face: gap, how far off it (0 and less: at it, or it would be in it); toward, how fast it goes at it (m/s).
struct Touch {
    float at[3] = {}, normal[3] = {};  // the world
    float gap = 0.0f, toward = 0.0f;
    bool silent = false;               // it's far in already: come to some other way than through that face
    bool soldier = false;
    bool beside = false;               // come at it from beside, over its edge (DeepIn)
    int what = 0, material = -1;
};
// What the rays say this frame of one thing (the gun, a hand with something in it). known: they were asked, and nothing keeps it from touching things.
struct Seen {
    bool known = false;  // (false: a load, a scene, a seat, another gun: all forgotten)
    bool answered = false;
    bool held = false;   // the solid world holds it out of something: what it touched it touches still, whatever the rays met this frame
    int n = 0;
    Touch touch[kTouches];
    void Add(const Touch& t) {
        if (n < kTouches && solid::Fine(t.at, 3) && solid::Fine(t.normal, 3) && std::isfinite(t.gap) && std::isfinite(t.toward))
            touch[n++] = t;
    }
};

struct Knock {
    Touch touch;
    float speed = 0.0f;
};

// One thing's touches, from frame to frame.
class Track {
public:
    void Forget() { *this = Track{}; }
    // True: it knocks now, on that. now: seconds.
    bool Step(double now, const Seen& s, Knock& out) {
        if (!s.known) {
            Forget();
            return false;
        }
        if (s.answered)
            heardAt_ = now;
        else if (now - heardAt_ > kLost)
            Forget();
        if (!s.answered && !s.held)
            return false;
        // (The first word after nothing was known: what it's at then, it was at.)
        const bool first = !settled_;
        settled_ = settled_ || s.answered;
        bool lying = false;  // it's on something from the frame before
        for (const Face& f : faces_)
            lying = lying || (f.have && !f.off);
        bool knocks = false;
        for (int i = 0; i < s.n; ++i) {
            const Touch& t = s.touch[i];
            Face* f = Find(t);
            if (t.gap > (f ? kLeave : 0.0f)) {
                if (f)
                    f->clear = true;  // (its own ray sees it free of that one, whatever else holds it: a muzzle off the wall, the magazine on the table)
                continue;
            }
            // (Its stock just at the height of a low wall's top, its magazine swung into the side of that: the same face, but a knock.)
            const bool new_ = !f || (f->off && (now - f->last > kFree || t.toward >= kAgain)) || (t.beside && !t.silent && !f->beside);
            if (!f)
                f = Room();
            f->beside = t.beside || (f->beside && !new_);
            f->have = f->on = true, f->off = false, f->last = now;
            std::memcpy(f->at, t.at, sizeof(f->at));
            std::memcpy(f->normal, t.normal, sizeof(f->normal));
            if (first || t.silent || !new_ || t.toward < (lying ? kLeastMore : kLeast) || now - knockedAt_ < (lying ? kApartMore : kApart))
                continue;
            if (!knocks || t.toward > out.speed)
                out.touch = t, out.speed = t.toward;
            knocks = true;
        }
        for (Face& f : faces_) {
            if (f.have && !f.on && !f.off && s.held && !f.clear)
                f.last = now;
            else if (f.have && !f.on)
                f.off = true;
            f.on = f.clear = false;
            if (f.have && now - f.last > 1.0)
                f = Face{};
        }
        if (knocks)
            knockedAt_ = now;
        return knocks;
    }
    bool Touching() const {
        for (const Face& f : faces_)
            if (f.have && !f.off)
                return true;
        return false;
    }

private:
    struct Face {
        bool have = false;
        float at[3] = {}, normal[3] = {};
        double last = 0.0;             // when it was last touched
        bool on = false, off = false;  // touched this frame; seen free of it since
        bool clear = false;            // ... seen free of it by a ray this frame
        bool beside = false;           // ... by a part of it from beside
    } faces_[kFaces];
    double heardAt_ = -1e9, knockedAt_ = -1e9;
    bool settled_ = false;

    // The face it's at already: much the same way up, and that point much in its plane (rough ground, a frame round a door: the same one).
    Face* Find(const Touch& t) {
        for (Face& f : faces_) {
            if (!f.have || solid::Dot(f.normal, t.normal) < 0.7f)
                continue;
            const float d[3] = {t.at[0] - f.at[0], t.at[1] - f.at[1], t.at[2] - f.at[2]};
            if (std::fmin(std::fabs(solid::Dot(d, f.normal)), std::fabs(solid::Dot(d, t.normal))) < 0.10f)
                return &f;
        }
        return nullptr;
    }
    Face* Room() {
        Face* oldest = faces_;
        for (Face& f : faces_) {
            if (!f.have)
                return &f;
            if (f.last < oldest->last)
                oldest = &f;
        }
        *oldest = Face{};
        return oldest;
    }
};

// ---------------------------------------------------------------- how fast
// Where a thing was in the last frames, for the speed of any point of it: its own way and his walk, the world's; of him going down or up (crouched, lain
// down, jumping) only a share, or the gun would crash onto the floor each time he lies down.
constexpr float kDownShare = 0.35f;
constexpr double kOver = 0.050;  // s: the speed over so long (the game's eye steps 30 times a second)
constexpr float kSnap = 15.0f;   // degrees the room turns in one picture: a step of the stick's own (VR SETTINGS, TURN: SNAP), no way anything went
class Way {
public:
    void Forget() { count_ = 0; }
    // pose: its space -> the world less origin; room: the room -> the same; head: the head's place in the room.
    void Keep(double now, const float* pose, const float* room, const float* head, const int* origin) {
        if (count_ && !(now > at_[newest_].when))
            return;
        const float yaw = solid::YawOf(room);
        if (count_ && std::fabs(solid::Wrap(yaw - at_[newest_].yaw)) > kSnap * solid::kPi / 180.0f)
            Forget();
        newest_ = (newest_ + 1) % kKept;
        One& o = at_[newest_];
        o.when = now, o.yaw = yaw;
        std::memcpy(o.pose, pose, sizeof(o.pose));
        std::memcpy(o.origin, origin, sizeof(o.origin));
        float up[3];
        solid::Place(room, head, up);
        o.up = up[1] - head[1];
        count_ = std::min(count_ + 1, static_cast<int>(kKept));
    }
    // The speed of its own point p (m/s, the world's axes): none till it has been seen for a moment.
    bool Speed(const float* p, float* out) const {
        out[0] = out[1] = out[2] = 0.0f;
        const One& now = at_[newest_];
        const One* then = nullptr;
        for (int k = 1; k < count_; ++k) {
            const One& o = at_[(newest_ - k + kKept) % kKept];
            if (now.when - o.when > 0.2)
                break;
            then = &o;
            if (now.when - o.when >= kOver)
                break;
        }
        if (!then || !(now.when - then->when > 0.004))
            return false;
        const float seconds = static_cast<float>(now.when - then->when);
        float a[3], b[3];
        solid::Place(now.pose, p, a);
        solid::Place(then->pose, p, b);
        for (int i = 0; i < 3; ++i)
            out[i] = (a[i] - b[i] + static_cast<float>(now.origin[i] - then->origin[i])) / seconds;
        out[1] -= (1.0f - kDownShare) * (now.up - then->up + static_cast<float>(now.origin[1] - then->origin[1])) / seconds;
        if (solid::Fine(out, 3) && solid::Length(out) < 15.0f)
            return true;
        out[0] = out[1] = out[2] = 0.0f;  // (put somewhere else)
        return false;
    }

private:
    static constexpr int kKept = 24;
    struct One {
        double when = 0.0;
        float pose[12] = {}, up = 0.0f, yaw = 0.0f;
        int origin[3] = {};
    } at_[kKept];
    int newest_ = 0, count_ = 0;
};

// ---------------------------------------------------------------- out of the solid world
constexpr float kDeepFirst = 0.08f;  // m: a face first met further in than this and what its speed makes: come to some other way (from beside, from under)
constexpr double kAhead = 0.05;      // s of its speed (an answer is one to three frames late)

// Of a part of it first met far in: come from beside that face, over its edge (a magazine swung at a low wall's corner, a desk's), as fast as it goes along it;
// slower, or the hand itself in there: silent.
inline void DeepIn(Touch& t, const float* v, const float* normal, bool gripIn) {
    if (t.gap >= -(kDeepFirst + std::fmax(t.toward, 0.0f) * static_cast<float>(kAhead)))
        return;
    const float off = solid::Dot(v, normal);
    const float side[3] = {v[0] - normal[0] * off, v[1] - normal[1] * off, v[2] - normal[2] * off};
    t.toward = solid::Length(side) * 0.8f;
    t.silent = t.toward < 0.4f || gripIn;
    t.beside = true;
}

#if __has_include("gunslide.h")  // (the faces the gun is kept out of by all of itself, not its barrel alone: the solid world's since the gun is solid while he walks)
constexpr float kPlaceNear = 0.15f;  // m: seen from so far off (what the face is of is asked then)
// Its stock, its magazine, its sides, at each of those faces: the place of it nearest to that one, or furthest in. (What it lies on has the rays down.)
inline void PlacesSeen(const solid::World& w, const solid::FrameIn& f, const float* pose, const float* grip, const Way& way, Seen& s) {
    float at[solid::kProbes][solid::Probe::kMost][3];
    bool placed = false;
    for (const solid::Patch& p : w.slide.patch) {
        if (!solid::Fresh(p, f.now) || p.normal[1] > solid::kFaceUp)
            continue;
        for (int k = 0; k < f.probes && k < solid::kProbes && !placed; ++k)
            for (int i = 0; i < f.probe[k].n && i < solid::Probe::kMost; ++i)
                solid::Place(pose, f.probe[k].points[i], at[k][i]);
        placed = true;
        Touch t;
        t.gap = 1e9f;
        const float* low = nullptr;
        for (int k = 0; k < f.probes && k < solid::kProbes; ++k)
            for (int i = 0; i < f.probe[k].n && i < solid::Probe::kMost; ++i) {
                float d[3];
                solid::FromFace(w, p, at[k][i], d);
                const float gap = solid::Dot(d, p.normal) - solid::kPlaceSkin;
                if (f.probe[k].points[i][2] > f.tip[2] - 0.05f)
                    continue;  // (its muzzle's end: the barrel's own ray is for that)
                if (solid::Into in; !(gap < t.gap) || gap > kPlaceNear || !solid::GoesInto(w, p, grip, at[k][i], kPlaceNear + solid::kPlaceSkin, 0.0f, in))
                    continue;
                t.gap = gap, low = f.probe[k].points[i];
                for (int j = 0; j < 3; ++j)
                    t.at[j] = at[k][i][j] - p.normal[j] * (gap + solid::kPlaceSkin) + static_cast<float>(w.room.origin[j]);
            }
        if (!low)
            continue;
        float v[3];
        t.toward = way.Speed(low, v) ? -solid::Dot(v, p.normal) : 0.0f;
        DeepIn(t, v, p.normal, w.gripIn);
        std::memcpy(t.normal, p.normal, sizeof(t.normal));
        t.soldier = p.soldier;
        s.Add(t);
    }
}
#endif

// The gun in the hands. way: its own (kept here).
inline Seen GunSeen(const solid::World& w, const solid::FrameIn& f, double now, Way& way) {
    Seen s;
    if (f.shut != solid::Why::kHolds || !w.room.have || !f.gun || w.gunId != f.gunId || !w.haveTip) {
        if (!w.waits)
            way.Forget();
        return s;
    }
    s.known = true;
    float pose[12], hands[12];  // (hands: as they have it, where the ground has turned it at the eye, proneaim.h: how fast, and how near its parts are)
    solid::Then(w.toWorld, f.gunPose, pose);
    solid::Then(w.toWorld, f.turned ? f.unturned : f.gunPose, hands);
    const float head[3] = {f.headPose[3], f.headPose[7], f.headPose[11]};
    way.Keep(now, hands, w.room.toWorld, head, w.room.origin);
    s.held = f.turned || w.gun.pushed > 0.0f || w.rest.pushed > 0.0f || w.lift[0] > 0.0f;
    float tip[3], grip[3], along[3];
    solid::Place(pose, f.tip, tip);
    solid::Place(pose, f.grip, grip);
    for (int i = 0; i < 3; ++i)
        along[i] = tip[i] - grip[i];
    const float length = solid::Length(along);
    if (!(length > 0.02f))
        return s;
    for (float& a : along)
        a /= length;
    const auto world = [&](const float* at, float* out) {
        for (int i = 0; i < 3; ++i)
            out[i] = at[i] + static_cast<float>(w.room.origin[i]);
    };
    // Its barrel, at what stands before it: the face its line goes through.
    const auto before = [&](const solid::Ray& r, bool soldier) {
        const float toHit[3] = {r.point[0] - grip[0], r.point[1] - grip[1], r.point[2] - grip[2]};
        const float on = solid::Dot(toHit, along);
        const float aside[3] = {toHit[0] - along[0] * on, toHit[1] - along[1] * on, toHit[2] - along[2] * on};
        if (solid::Length(aside) > 0.12f)
            return;  // (met where the barrel no longer is: the next answer's)
        Touch t;
        const float past[3] = {tip[0] - r.point[0], tip[1] - r.point[1], tip[2] - r.point[2]};
        t.gap = solid::Dot(past, r.normal) - solid::kSkin;
        float v[3];
        const bool moves = way.Speed(f.tip, v);
        t.toward = moves ? -solid::Dot(v, r.normal) : 0.0f;
        if (t.gap < -(kDeepFirst + std::fmax(t.toward, 0.0f) * static_cast<float>(kAhead))) {
            // (Its side swung against a post's or a doorway's edge: as fast as that part of the barrel goes across.)
            const float part[3] = {f.tip[0], f.tip[1], f.grip[2] + (f.tip[2] - f.grip[2]) * solid::Within(on / length, 0.0f, 1.0f)};
            const float across = way.Speed(part, v) ? solid::Dot(v, along) : 0.0f;
            const float side[3] = {v[0] - along[0] * across, v[1] - along[1] * across, v[2] - along[2] * across};
            t.toward = solid::Length(side) * 0.8f;
            t.silent = t.toward < 0.4f || w.gripIn || on < 0.0f;
        }
        world(r.point, t.at);
        std::memcpy(t.normal, r.normal, sizeof(t.normal));
        t.soldier = soldier, t.what = r.what, t.material = r.material;
        s.Add(t);
    };
    if (const solid::Ray r = solid::Now(w, solid::kBarrel, f.now); r.have) {
        s.answered = true;
        if (r.hit)
            before(r, false);
    }
    if (const solid::Ray r = solid::Now(w, solid::kBarrelBody, f.now); r.have && r.hit)
        before(r, true);
    // Its parts, on what is under them.
    for (int k = 0; k < f.probes && k < solid::kProbes; ++k) {
        const solid::Ray r = solid::Now(w, solid::kUnder + k, f.now);
        if (!r.have)
            continue;
        s.answered = true;
        if (!r.hit || !(r.normal[1] > solid::kFaceUp))
            continue;
        const solid::Probe& p = f.probe[k];
        Touch t;
        t.gap = 1e9f;
        int low = -1;
        for (int i = 0; i < p.n && i < solid::Probe::kMost; ++i) {
            float at[3], drawn[3];
            solid::Place(hands, p.points[i], at);
            solid::Place(pose, p.points[i], drawn);  // (the ray went down by the gun as it's drawn)
            const float d[3] = {at[0] - r.point[0], at[1] - r.point[1], at[2] - r.point[2]};
            if (std::hypot(drawn[0] - r.point[0], drawn[2] - r.point[2]) > 0.25f)
                continue;
            if (const float gap = solid::Dot(d, r.normal) - solid::kFloorSkin; gap < t.gap)
                t.gap = gap, low = i;
        }
        if (low < 0)
            continue;
        if (f.propped > 0.0f) {  // (his eye at the sights, lying: what's behind it, the stock, is let be in the ground, proneaim.h)
            float seen[3];
            solid::Place(f.gunPose, p.points[low], seen);
            if (seen[2] > 0.02f)
                continue;
        }
        float v[3];
        t.toward = way.Speed(p.points[low], v) ? -solid::Dot(v, r.normal) : 0.0f;
        DeepIn(t, v, r.normal, w.gripIn);
        if (w.slide.stay.have && !w.slide.stay.beside)  // (it lies on it, the hand alone is deep)
            t.silent = t.silent || t.beside;
        t.beside = t.beside && w.slide.stay.beside;
        world(r.point, t.at);
        std::memcpy(t.normal, r.normal, sizeof(t.normal));
        t.what = r.what, t.material = r.material;
        s.Add(t);
    }
#if __has_include("gunslide.h")
    PlacesSeen(w, f, pose, grip, way, s);
#endif
    return s;
}

// A hand with a magazine or the knife in it (holds), as the solid world stops it: palm, the head's space. While he walks or turns with the stick that stops no
// hand: then by where its own rays say the palm is.
constexpr float kHandOn = 0.08f;  // m: the closed hand with what's in it so far on from the palm, as those go
inline Seen HandSeen(const solid::World& w, const solid::FrameIn& f, int side, bool holds, const float* palm, double now, Way& way) {
    Seen s;
    if (f.shut != solid::Why::kHolds || !w.room.have || !holds || !solid::Fine(palm, 3)) {
        way.Forget();
        return s;
    }
    s.known = true;
    float at[3], pose[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    solid::Place(w.toWorld, palm, at);
    pose[3] = at[0], pose[7] = at[1], pose[11] = at[2];
    const float head[3] = {f.headPose[3], f.headPose[7], f.headPose[11]}, none[3] = {};
    way.Keep(now, pose, w.room.toWorld, head, w.room.origin);
    const solid::Contact& c = w.hands[side];
    const bool floor = w.lift[1 + side] > 0.0f && w.with[side] < 0.5f;
    s.held = c.pushed > 0.0f || floor;
    s.answered = c.why == solid::Why::kHolds || floor;
    for (const int tag : {solid::kPalm0 + side, solid::kAhead0 + side}) {
        const solid::Ray r = c.why == solid::Why::kMoving ? solid::Now(w, tag, f.now) : solid::Ray{};
        s.answered = s.answered || r.have;
        if (!r.have || !r.hit || solid::OnFloor(w, r.point, r.normal))
            continue;
        const float d[3] = {at[0] - r.point[0], at[1] - r.point[1], at[2] - r.point[2]}, off = solid::Dot(d, r.normal);
        if (solid::Dot(d, d) - off * off > 0.25f * 0.25f)
            continue;  // (met where the hand no longer is)
        Touch t;
        float v[3];
        t.gap = off - kHandOn;
        t.toward = way.Speed(none, v) ? -solid::Dot(v, r.normal) : 0.0f;
        t.silent = t.gap < -(kDeepFirst + std::fmax(t.toward, 0.0f) * static_cast<float>(kAhead));
        for (int i = 0; i < 3; ++i)
            t.at[i] = r.point[i] + static_cast<float>(w.room.origin[i]);
        std::memcpy(t.normal, r.normal, sizeof(t.normal));
        t.what = r.what, t.material = r.material;
        s.Add(t);
    }
    for (int k = 0; k < 2; ++k) {
        if (k == 0 ? !(c.pushed > 0.0f) : !floor)
            continue;
        const solid::Ray r = solid::Now(w, k == 0 ? w.handBy[side] : solid::kFloor0 + side, f.now);
        if (!r.have || !r.hit)
            continue;
        Touch t;
        float v[3];
        t.gap = -0.001f;
        t.toward = way.Speed(none, v) ? -solid::Dot(v, r.normal) : 0.0f;
        for (int i = 0; i < 3; ++i)
            t.at[i] = r.point[i] + static_cast<float>(w.room.origin[i]);
        std::memcpy(t.normal, r.normal, sizeof(t.normal));
        t.soldier = r.what == ground::kCharacter || r.what == ground::kBody;
        t.what = r.what, t.material = r.material;
        s.Add(t);
    }
    return s;
}

// ---------------------------------------------------------------- how it sounds
// A piece of one of the game's own recordings: from its first strike to before it falls over and strikes again (a gun let fall does; a held one doesn't).
// loud: that piece's loudest 50 ms, dB of full scale (measured on the clips as they're made).
struct Piece {
    const char* clip;
    float from, seconds, loud;
};
enum Family : int { kOnDirt, kOnGrass, kOnTarmac, kOnWood, kOnMetal, kOfMetal, kOfPlastic, kOfHeavy, kOfCloth, kFamilies };
constexpr int kPiecesMost = 7;
inline constexpr Piece kPieces[kFamilies][kPiecesMost] = {
    {{"land_dirt_v0_loose", 0.0f, 0.12f, -25.9f}, {"land_dirt_v1_loose", 0.0f, 0.115f, -26.3f}, {"land_dirt_v2_loose", 0.05f, 0.115f, -25.6f}, {"land_dirt_v3_loose", 0.09f, 0.145f, -24.1f}},
    {{"land_grass_v0_loose", 0.0f, 0.19f, -26.4f}, {"land_grass_v1_loose", 0.0f, 0.14f, -22.0f}, {"land_grass_v2_loose", 0.005f, 0.22f, -27.2f}, {"land_grass_v3_loose", 0.015f, 0.155f, -23.8f}},
    {{"land_tarmac_v0_loose", 0.06f, 0.20f, -28.1f}, {"land_tarmac_v2_loose", 0.05f, 0.18f, -27.0f}, {"land_tarmac_v3_loose", 0.01f, 0.155f, -26.1f}},  // (its take 1 strikes late and soft)
    {{"land_wood_v0_loose", 0.0f, 0.16f, -26.3f}, {"land_wood_v1_loose", 0.0f, 0.12f, -27.0f}, {"land_wood_v2_loose", 0.0f, 0.125f, -24.6f}, {"land_wood_v3_loose", 0.0f, 0.235f, -23.8f}},
    {{"land_metal_v0_loose", 0.0f, 0.215f, -22.0f}, {"land_metal_v1_loose", 0.0f, 0.19f, -21.2f}, {"land_metal_v2_loose", 0.0f, 0.165f, -21.8f}},
    {{"hit_metal_v0_loose", 0.005f, 0.35f, -21.7f}, {"hit_metal_v1_loose", 0.0f, 0.15f, -24.2f}, {"hit_metal_v2_loose", 0.02f, 0.21f, -17.5f}, {"hit_metal_v3_loose", 0.0f, 0.295f, -25.2f}, {"hit_metal_v4_loose", 0.0f, 0.35f, -22.3f}},
    {{"hit_plastic_v0_loose", 0.0f, 0.14f, -17.7f}, {"hit_plastic_v1_loose", 0.01f, 0.28f, -22.9f}, {"hit_plastic_v2_loose", 0.01f, 0.24f, -17.4f}, {"hit_plastic_v3_loose", 0.03f, 0.19f, -17.8f}, {"hit_plastic_v4_loose", 0.01f, 0.165f, -17.2f}, {"hit_plastic_v5_loose", 0.005f, 0.15f, -19.2f}},
    {{"hit_heavy_v0_loose", 0.0f, 0.35f, -18.8f}, {"hit_heavy_v1_loose", 0.0f, 0.35f, -18.5f}, {"hit_heavy_v2_loose", 0.0f, 0.35f, -17.4f}, {"hit_heavy_v3_loose", 0.01f, 0.35f, -18.2f}, {"hit_heavy_v4_loose", 0.0f, 0.35f, -17.9f}, {"hit_heavy_v5_loose", 0.0f, 0.35f, -17.5f}},
    {{"bag_v0_loose", 0.0f, 0.155f, -24.0f}, {"bag_v1_loose", 0.0f, 0.12f, -25.1f}, {"bag_v2_loose", 0.0f, 0.245f, -24.8f}, {"bag_v3_loose", 0.0f, 0.16f, -25.5f}, {"bag_v4_loose", 0.0f, 0.165f, -23.9f}, {"bag_v5_loose", 0.0f, 0.16f, -23.9f}, {"bag_v6_loose", 0.0f, 0.12f, -24.7f}},
};
inline int PiecesOf(int family) {
    int n = 0;
    while (n < kPiecesMost && kPieces[family][n].clip)
        ++n;
    return n;
}

// How each ground answers: the game's own gun on it, as loud beside the knock (dB) and at that pitch; and how much of what hits it is heard over that.
struct Answer {
    Family family;
    float db, pitch, body, bodyPitch;
    float tap;  // how hard it's felt
};
constexpr float kNone = -99.0f;
inline constexpr Answer kAnswers[brass::kGrounds] = {
    {kOnDirt, 0.0f, 1.0f, -15.0f, 0.95f, 0.75f},     // dirt: a thud, the gun hardly rattles
    {kOnDirt, 0.0f, 1.14f, -10.0f, 1.0f, 0.85f},     // gravel
    {kOnGrass, -1.0f, 1.0f, -20.0f, 0.95f, 0.65f},   // grass
    {kOnDirt, -3.0f, 0.88f, kNone, 1.0f, 0.65f},     // sand
    {kOnDirt, -5.0f, 0.85f, kNone, 1.0f, 0.6f},      // snow
    {kOnGrass, -6.0f, 0.86f, kNone, 1.0f, 0.6f},     // carpet, cloth, leaves
    {kOnTarmac, -1.5f, 0.95f, -2.0f, 0.97f, 1.0f},   // pavement, tarmac
    {kOnTarmac, -2.5f, 1.0f, 0.0f, 1.0f, 1.0f},      // concrete: the clank
    {kOnTarmac, -2.5f, 1.03f, 0.0f, 1.02f, 1.0f},    // hard, not known better
    {kOnTarmac, -4.0f, 1.20f, 0.0f, 1.14f, 1.0f},    // tiles: the brightest
    {kOnTarmac, -3.0f, 1.10f, 0.0f, 1.07f, 1.0f},    // marble
    {kOnWood, 0.0f, 1.0f, -8.0f, 0.94f, 0.9f},       // wood
    {kOnMetal, 0.0f, 1.0f, -3.0f, 1.0f, 1.0f},       // metal
    {kOnGrass, kNone, 1.0f, kNone, 1.0f, 0.0f},      // water: none
};

// What hits it.
enum Stuff : int { kGunMetal, kGunPlastic, kGunHeavy, kMagMetal, kMagPlastic, kMagCloth, kKnife, kStuffs };
struct Body {
    const char* name;
    Family family;
    float db, pitch;     // beside a gun's
    float ground;        // the ground's own answer to it, beside a gun's (a magazine is no gun let fall)
};
inline constexpr Body kBodies[kStuffs] = {
    {"the gun", kOfMetal, 0.0f, 1.0f, 0.0f},        {"the gun", kOfPlastic, 0.0f, 1.0f, 0.0f},       {"the gun", kOfHeavy, -1.0f, 1.0f, 0.0f},
    {"the magazine", kOfMetal, -3.0f, 1.22f, -9.0f}, {"the magazine", kOfPlastic, -3.0f, 1.15f, -9.0f}, {"the pouch", kOfCloth, -2.0f, 1.0f, kNone},
    {"the knife", kOfMetal, -4.0f, 1.50f, -12.0f},
};

// How loud, its loudest 50 ms in dB of full scale (the clips' own stand at -17 to -28: at full they're a dropped gun's; his footsteps in the game are about
// as loud as -23 to -12 here: casings.md's recordings): a touch at 0.2 m/s -35, 1 m/s -25, 3 m/s -18.
constexpr float kLoudest = -17.5f, kSoftest = -40.0f;
inline float LoudOf(float speed) {
    return solid::Within(-25.0f + 14.0f * std::log10(std::fmax(speed, 0.01f)), kSoftest, kLoudest);
}
constexpr float kOneClip = 0.4f;     // m/s: slower than this one recording alone sounds, the louder of the two
constexpr float kHear = 1.2f;        // m: as loud as that within this of the ear (a muzzle's way off), less past it (6 dB each time as far)

struct Part {
    const Piece* piece = nullptr;
    float gain = 0.0f, pitch = 1.0f, db = 0.0f;
};
struct Sound {
    int n = 0;
    Part part[2];
};
// Which takes: never the same one twice running.
struct Choice {
    brass::Random random;
    int last[kFamilies] = {-1, -1, -1, -1, -1, -1, -1, -1, -1};
};
inline Sound SoundOf(Stuff stuff, brass::Ground ground, float speed, float metres, float volume, Choice& c) {
    Sound s;
    if (!(volume > 0.0f) || !(speed > 0.0f))
        return s;
    const Answer& a = kAnswers[ground];
    const Body& b = kBodies[stuff];
    const float loud = LoudOf(speed) + 20.0f * std::log10(volume) - 20.0f * std::log10(std::fmax(metres, kHear) / kHear);
    // (A soft ground deadens it: a cloth pouch alone is its own sound on anything it's heard on.)
    const float of = a.body <= kNone ? kNone : b.family == kOfCloth ? b.db : a.body + b.db, on = b.ground <= kNone || a.db <= kNone ? kNone : a.db + b.ground;
    struct {
        Family family;
        float db, pitch;
    } want[2] = {{b.family, of, a.bodyPitch * b.pitch}, {a.family, on, a.pitch * (stuff >= kMagMetal ? 1.15f : 1.0f)}};
    if (want[1].db > want[0].db)
        std::swap(want[0], want[1]);
    for (int k = 0; k < 2; ++k) {
        const float db = loud + want[k].db;
        if (want[k].db <= kNone || db < kSoftest - 12.0f || (k == 1 && (speed < kOneClip || want[1].db < want[0].db - 12.0f)))
            continue;
        const int family = want[k].family, count = PiecesOf(family);
        int take = std::min(static_cast<int>(c.random.Next() * static_cast<float>(count)), count - 1);
        if (take == c.last[family])
            take = (take + 1) % count;
        c.last[family] = take;
        Part& p = s.part[s.n++];
        p.piece = &kPieces[family][take];
        p.db = db;
        p.gain = std::fmin(std::pow(10.0f, (db - p.piece->loud) / 20.0f), 1.6f);
        p.pitch = solid::Within(want[k].pitch * (0.96f + 0.08f * c.random.Next()), 0.5f, 2.0f);
    }
    return s;
}

// ---------------------------------------------------------------- how it feels: one short tap
struct Tap {
    float amplitude = 0.0f, seconds = 0.0f;
};
inline Tap TapOf(Stuff stuff, brass::Ground ground, float speed) {
    const float hard = solid::Within(speed / 3.0f, 0.0f, 1.0f);
    Tap t;
    t.amplitude = solid::Within((0.22f + 0.68f * std::sqrt(hard)) * kAnswers[ground].tap * (stuff >= kMagMetal ? 0.7f : 1.0f), 0.0f, 0.9f);
    t.seconds = 0.020f + 0.020f * hard;
    return t;
}

// What it's drawn against said by the words of the landings ("land_<ground>"): what a dropped gun or magazine sounds like on it.
inline const char* LandOn(brass::Ground ground) {
    switch (kAnswers[ground].family) {
    case kOnGrass: return "grass";
    case kOnTarmac: return "tarmac";
    case kOnWood: return "wood";
    case kOnMetal: return "metal";
    default: return "dirt";
    }
}
inline float LandPitch(brass::Ground ground) {
    return kAnswers[ground].pitch;
}

}  // namespace gunknock
