#pragma once
// The arms on a mounted gun hung on the gun itself, draw by draw (weapon.txt "turrethang", a repair of 2026-12-23, on without its line; 0: where the game's own
// view has them; docs/research/mounted_gun.md 20.3).
//
// The game draws the gunner's arms in a space of whole metres round the weapon camera, by views of their own, the gun in the world. While the vehicle drives,
// a picture's arms and the view they are drawn with are now and then of two different moments, or a whole metre apart: both arms, their pose whole, are thrown
// beside the gun for that picture (one in five of a ride, 2026-12-23), and no rule about the view's eye can tell, the eye being right by itself. The
// draw itself has both: the bones, and the eye it is drawn for. So: where this draw shows the game's two palms from its own eye, put onto the gun by the
// picture's own build, is where they are seen on the gun. They sit on its handles, always the same. What that is off its usual place (the middle one of the
// last pictures) is taken off every bone alike, however far. No camera, no metre and no step of the game's is asked.
//
// And his upper arms: the game's gunner tips with his gun, the player doesn't. The muzzle well down, the game's shoulders and sleeves stand before the
// player's eyes. As they come near the eye each is drawn into its elbow, and the collars with the cloth between them to where his body folds (Retract).
//
// Pure (tools/turrettest.cpp). Run by src/roofrun.cpp's Place.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "roofgun.h"
#include "seathands.h"

namespace gunhang {

using mountgun::V3;

// A direction of the gun's own axes (roofgun::InGun's) in the world.
inline V3 OutOfGun(const roofgun::Build& b, V3 v) { return roofgun::Unlevel(b.up, mountgun::Turn(b.gunYaw, mountgun::Tilt(b.gunPitch, v))); }

// A view build of the game's as a picture may have been made of it: the head's middle and its rows (right, up, back) in the world, the gun and its ring.
struct Picture {
    double head[3] = {};
    float rows[9] = {};
    roofgun::Build gun;
};
// The build a draw's picture was made of, by the rows it is drawn with: the one of the last few whose own they are (within kSameRows of each other the newest).
// turned: how far apart they are at that (the cosine): a view the game's own rows were left in is far off all of them.
constexpr float kSameRows = 1.2e-5f;  // (1 - cos of 0.28 degrees)
constexpr float kOwnRows = 6.1e-4f;   // (of 2 degrees)
inline int PictureOf(const Picture* newestFirst, int count, const float* rows, float& turned) {
    int at = -1;
    turned = 1e9f;
    for (int k = 0; k < count; ++k) {
        float apart = 0.0f;
        for (int r = 0; r < 3; ++r) {
            const float* a = rows + 3 * r;
            const float* b = newestFirst[k].rows + 3 * r;
            apart = std::fmax(apart, 1.0f - (a[0] * b[0] + a[1] * b[1] + a[2] * b[2]));
        }
        if (at < 0 || apart < turned - kSameRows)
            at = k, turned = apart;
    }
    return turned > kOwnRows && count > 0 ? 0 : at;  // (none's: the newest)
}
// Where a point of a draw's space is seen on the gun (its own axes, from its pivot), the draw's eye being the picture's (along: the eye from the head's middle).
inline V3 OnGun(const Picture& p, const mountgun::Geometry& g, float along, const float* point, const double* eye) {
    float world[3];
    for (int i = 0; i < 3; ++i)
        world[i] = static_cast<float>(p.head[i] + static_cast<double>(p.rows[i]) * along + (static_cast<double>(point[i]) - eye[i]));
    return roofgun::InGun(p.gun, g, V3{world[0], world[1], world[2]} - p.gun.axis);
}

constexpr float kBetween = 0.40f;  // m: the two palms are 20 cm apart on every handle; further, it's no pose of the gunner's (the seat's first pictures: a metre)
constexpr float kNear = 0.30f;     // m: a palm place further from the handles' middle than this is no usual one, whatever has been seen
constexpr float kGate = 0.12f;     // m: ... nor one this far from the usual one so far
constexpr int kKept = 31, kLeast = 9, kElsewhere = 90;
constexpr float kLeave = 0.008f, kWhole = 0.016f;  // m: below the first nothing is moved (the game's own small moves with the gun), from the second on all of it

inline float Middle(const float* v, int n) {
    float s[kKept];
    std::copy(v, v + n, s);
    std::nth_element(s, s + n / 2, s + n);
    return s[n / 2];
}

struct Hang {
    float kept[3][kKept] = {};
    int count = 0, next = 0, elsewhere = 0;
    V3 usual;                                // the palms' middle on the gun, as it usually is
    bool have = false;
    V3 from[2];                              // each side's elbow end of the forearm from the palms' middle, on the gun: the last gloves' draw
    bool haveFrom = false;
    // what was moved since last asked (the log)
    unsigned draws = 0, moved = 0, turned = 0;
    float most = 0.0f;
    unsigned allDraws = 0, allMoved = 0, allTurned = 0;  // ... in the whole seat
    float allMost = 0.0f;
};
inline void Learn(Hang& h, V3 palms, V3 handles) {
    if (!mountgun::Finite(palms))
        return;
    if (mountgun::Length(palms - handles) > kNear || (h.have && mountgun::Length(palms - h.usual) > kGate)) {
        // (Another place for a second and more, one in reach of the handles: the gun's pose is another now, learned afresh.)
        if (h.have && mountgun::Length(palms - handles) <= kNear && ++h.elsewhere > kElsewhere)
            h.count = h.next = h.elsewhere = 0, h.have = false;
        return;
    }
    h.elsewhere = 0;
    const float v[3] = {palms.x, palms.y, palms.z};
    for (int i = 0; i < 3; ++i)
        h.kept[i][h.next] = v[i];
    h.next = (h.next + 1) % kKept;
    h.count = std::min(h.count + 1, kKept);
    if (h.count >= kLeast)
        h.usual = V3{Middle(h.kept[0], h.count), Middle(h.kept[1], h.count), Middle(h.kept[2], h.count)}, h.have = true;
}
// Of a distance off the usual place, the part taken away.
inline float Share(float off) {
    const float t = mountgun::Clamp((off - kLeave) / (kWhole - kLeave), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// The forearms' elbow ends, by the first of these skeleton bones a row has.
inline int EntryOf(const uint8_t* bones, int count, int side) { return dimaarms::IndexIn(bones, count, side == 0 ? 47 : 121); }
inline constexpr float kElbow[2][3] = {{0.3728f, 1.2601f, -0.0125f}, {-0.3728f, 1.2601f, -0.0125f}};      // (armik.h's joints, the bind space)
inline constexpr float kShoulder[2][3] = {{0.1641f, 1.4745f, -0.0396f}, {-0.1641f, 1.4745f, -0.0396f}};

struct Moved {
    bool any = false;
    float by[3] = {};        // the draw's space (the world's axes)
    bool turn = false;       // the view isn't the picture's own: everything turned about its eye into it
    float rows[9] = {};      // (3x3)
};
// What this draw's bones are to be moved by. gloves: the gloves' own colour draw (its palette's entries dimaarms::kMarineGloves': the palms are measured there).
// along: this eye's from the head's middle; not known, only what is far off is moved, and nothing learned. turned: PictureOf's.
// learnOnly: the gloves' places learned from this draw, nothing of it moved or counted (Once).
inline Moved Find(Hang& h, const Picture& p, float turned, const mountgun::Geometry& g, float along, bool eyeKnown, const double* eye, const float* rows, const uint8_t* bones, int count,
                  bool gloves, const float* palette, bool learnOnly = false) {
    Moved out;
    if (!(p.gun.have && p.gun.gun))
        return out;
    const V3 handles = (g.handle[0] + g.handle[1]) * 0.5f;
    float at[2][3];
    bool use[2] = {true, true};
    if (gloves) {
        float between = 0.0f;
        for (int s = 0; s < 2; ++s)
            seathands::At(palette + 12 * (s == 0 ? 1 : 32), seathands::kPalm[s], at[s]);
        for (int i = 0; i < 3; ++i)
            between += (at[0][i] - at[1][i]) * (at[0][i] - at[1][i]);
        if (!(between <= kBetween * kBetween))
            return out;
    } else {
        for (int s = 0; s < 2; ++s) {
            const int e = EntryOf(bones, count, s);
            use[s] = e >= 0 && h.haveFrom;
            if (use[s])
                seathands::At(palette + 12 * e, kElbow[s], at[s]);
        }
        if (!use[0] && !use[1])
            return out;
    }
    const auto palmsBy = [&](float a) {
        V3 sum{};
        for (int s = 0; s < 2; ++s)
            if (use[s])
                sum = sum + OnGun(p, g, a, at[s], eye) - (gloves ? V3{} : h.from[s]);
        return sum * (use[0] && use[1] ? 0.5f : 1.0f);
    };
    V3 palms = palmsBy(along);
    if (!mountgun::Finite(palms))
        return out;
    const bool own = turned <= kOwnRows;
    if (h.have && own && mountgun::Length(palms - h.usual) > 0.03f)
        // (The eyes' order told wrong for once: seen from the other eye they are where they always are. Then nothing is off.)
        if (const V3 other = palmsBy(-along); mountgun::Length(other - h.usual) < 0.01f)
            palms = other, along = -along;
    if (gloves) {
        if (own && eyeKnown)
            Learn(h, palms, handles);
        // (the forearms' ends from them, for the rows without palms)
        for (int s = 0; s < 2; ++s) {
            float elbow[3];
            seathands::At(palette + 12 * EntryOf(dimaarms::kMarineGloves, 45, s), kElbow[s], elbow);
            h.from[s] = OnGun(p, g, along, elbow, eye) - palms;
        }
        h.haveFrom = mountgun::Finite(h.from[0]) && mountgun::Finite(h.from[1]);
    }
    if (learnOnly)
        return out;
    ++h.draws, ++h.allDraws;
    // Before the usual place is known: only what can be no place of theirs at all, onto the handles' own middle.
    const V3 to = h.have ? h.usual : handles;
    const float off = mountgun::Length(palms - to);
    const float share = !h.have || !eyeKnown ? (off > (h.have ? 0.10f : kNear) ? 1.0f : 0.0f) : Share(off);
    if (share > 0.0f) {
        const V3 by = OutOfGun(p.gun, (to - palms) * share);
        out.any = true;
        out.by[0] = by.x, out.by[1] = by.y, out.by[2] = by.z;
        ++h.moved, ++h.allMoved;
        h.most = std::fmax(h.most, off), h.allMost = std::fmax(h.allMost, off);
    }
    if (!own) {
        // The view the game's own, not the picture's: turned about its eye so that they stand on the screen as the picture's own rows would have them.
        out.any = out.turn = true;
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j)
                out.rows[3 * i + j] = rows[i] * p.rows[j] + rows[3 + i] * p.rows[3 + j] + rows[6 + i] * p.rows[6 + j];
        ++h.turned, ++h.allTurned;
    }
    return out;
}
// An eye's arms are several draws, their depth alone first and then their colour, and all of them are to be moved alike, bit for bit (weapon.txt "turretpair"): a hundredth of a
// millimetre between the two leaves every side of an arm behind its own depth, black. So what the first draw of a view is moved by, every later one of it is: whatever build has
// come since, and whether it is told by the palms (the gloves) or by the forearms' ends (the rest).
struct Kept {
    bool have = false;
    uint32_t frame = 0;
    double eye[3] = {};
    float rows[9] = {}, of = 0.0f;
    Moved moved;
    unsigned views = 0, again = 0;  // since last asked (the log)
};
// of: 0 where the view stands at its own eye. Two left as the game made them (seatdrive.h Follows; no place) are one camera, alike bit for bit: there the eye it's drawn for (EyeOffset), or the
// right eye's arms were moved as the left's, the eyes' whole distance beside the gun, for that one picture (2026-12-23, five of them filmed on three rides).
inline bool OfView(const Kept& k, uint32_t frame, const double* eye, const float* rows, float of = 0.0f) {
    return k.have && k.frame == frame && k.of == of && std::memcmp(k.eye, eye, sizeof(k.eye)) == 0 && std::memcmp(k.rows, rows, sizeof(k.rows)) == 0;
}
inline Moved Once(Hang& h, Kept& k, uint32_t frame, const Picture& p, float turned, const mountgun::Geometry& g, float along, bool eyeKnown, const double* eye, const float* rows,
                  const uint8_t* bones, int count, bool gloves, const float* palette, float of = 0.0f) {
    if (OfView(k, frame, eye, rows, of)) {
        ++k.again;
        if (gloves)
            Find(h, p, turned, g, along, eyeKnown, eye, rows, bones, count, true, palette, true);
        return k.moved;
    }
    k.have = true;
    k.frame = frame;
    std::memcpy(k.eye, eye, sizeof(k.eye));
    std::memcpy(k.rows, rows, sizeof(k.rows));
    k.of = of;
    k.moved = Find(h, p, turned, g, along, eyeKnown, eye, rows, bones, count, gloves, palette);
    ++k.views;
    return k.moved;
}
// Every bone of the draw's palette moved so.
inline void Apply(const Moved& m, const double* eye, int count, float* palette) {
    if (!m.any)
        return;
    for (int k = 0; k < count; ++k) {
        float* b = palette + 12 * k;
        for (int i = 0; i < 3; ++i)
            b[4 * i + 3] += m.by[i];
        if (!m.turn)
            continue;
        float r[12];
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 4; ++j) {
                r[4 * i + j] = 0.0f;
                for (int n = 0; n < 3; ++n)
                    r[4 * i + j] += m.rows[3 * i + n] * (b[4 * n + j] - (j == 3 ? static_cast<float>(eye[n]) : 0.0f));
                r[4 * i + j] += j == 3 ? static_cast<float>(eye[i]) : 0.0f;
            }
        std::memcpy(b, r, sizeof(r));
    }
}

// ------------------------------------------------------------------ the upper arms ------------------------------------------------------------------

constexpr float kArmGone = 0.17f, kArmWhole = 0.25f;  // m, the eye from the upper arm's middle line
constexpr float kCollarGone = 0.30f, kCollarWhole = 0.42f;  // m, ... from the line between his two shoulders (45 cm under it with the gun level)
inline float FromLine(const float* a, const float* b, const float* p) {
    float ab[3], ap[3], dot = 0.0f, len = 0.0f;
    for (int i = 0; i < 3; ++i)
        ab[i] = b[i] - a[i], ap[i] = p[i] - a[i], dot += ab[i] * ap[i], len += ab[i] * ab[i];
    const float t = len > 1e-8f ? mountgun::Clamp(dot / len, 0.0f, 1.0f) : 0.0f;
    float d = 0.0f;
    for (int i = 0; i < 3; ++i)
        d += (ap[i] - ab[i] * t) * (ap[i] - ab[i] * t);
    return std::sqrt(d);
}
// How much of an upper arm is drawn with the eye so far from it: 1 all of it, 0 none.
inline float ArmShare(float apart, float gone = kArmGone, float whole = kArmWhole) {
    const float t = mountgun::Clamp((apart - gone) / (whole - gone), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}
// A bone drawn onto a point: share of it left.
inline void DrawnTo(float* b, const float* point, float share) {
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            b[4 * i + j] *= share;
        b[4 * i + 3] = point[i] + (b[4 * i + 3] - point[i]) * share;
    }
}
// Each upper arm of the draw drawn into its elbow as far as the eye is near it, and both collars to where the body folds (fold: seathands::BodyFold) as far as the eye
// is near the line between the shoulders or an arm is drawn in. The cloth across his chest hangs on the two collars: drawn into the elbows with the arms it lay from
// sleeve to sleeve before the eyes, half of the view black with the muzzle down (the film of 2026-12-23 07:41). True: any was.
// leave: the sides seen to by another rule (heldarms.h), or null.
inline bool Retract(const double* eye, const float* fold, const uint8_t* bones, int count, float* palette, const bool* leave = nullptr) {
    const float e[3] = {static_cast<float>(eye[0]), static_cast<float>(eye[1]), static_cast<float>(eye[2])};
    bool any = false;
    float collars = 1.0f, ends[2][3] = {};
    int known = 0;
    for (int s = 0; s < 2; ++s) {
        if (leave && leave[s])
            continue;
        const int fore = dimaarms::IndexIn(bones, count, s == 0 ? 47 : 120);
        int upper = dimaarms::IndexIn(bones, count, s == 0 ? 45 : 118);
        if (upper < 0)
            upper = dimaarms::IndexIn(bones, count, s == 0 ? 46 : 119);
        if (fore < 0 || upper < 0)
            continue;
        float elbow[3], shoulder[3];
        seathands::At(palette + 12 * fore, kElbow[s], elbow);
        seathands::At(palette + 12 * upper, kShoulder[s], shoulder);
        const float share = ArmShare(FromLine(elbow, shoulder, e));
        std::memcpy(ends[s], shoulder, sizeof(shoulder)), ++known;
        collars = std::fmin(collars, share);
        if (share >= 1.0f)
            continue;
        any = true;
        for (int k = 0; k < count; ++k) {
            const seathands::Part part = seathands::PartOf(bones[k]);
            if (part.kind == seathands::Kind::kSleeve && part.side == s && part.part == 3)
                DrawnTo(palette + 12 * k, elbow, share);
        }
    }
    if (known == 2)
        collars = std::fmin(collars, ArmShare(FromLine(ends[0], ends[1], e), kCollarGone, kCollarWhole));
    for (int k = 0; collars < 1.0f && k < count; ++k)
        if (const seathands::Part part = seathands::PartOf(bones[k]); part.kind == seathands::Kind::kSleeve && part.part == 4)
            DrawnTo(palette + 12 * k, fold, collars), any = true;
    return any;
}

}  // namespace gunhang
