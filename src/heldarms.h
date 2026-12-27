#pragma once
// The arms of hands that hold a mounted gun, its muzzle well down (weapon.txt "turretarms", a repair of 2026-12-23, on without its line; 0: each upper arm
// drawn into its elbow as far as the picture's own eye is near it, gunhang.h, as before; docs/research/mounted_gun.md 20.9).
//
// The game's gunner tips with his gun, the player doesn't: with the muzzle down the game's shoulders rise to the player's eyes with the handles. Drawn into
// its elbow by each picture's own eye, an arm was whole in one eye and an open sleeve in the other (the film of 2026-12-23 08:11, 14 to 20 degrees down: the
// left sleeve open in the left eye, the right one in the right). So as the game's arm comes near the middle between his eyes it goes over into the one his
// own body has: the hand stays the game's on its handle, its arm is solved from it to the player's own shoulder (armik.h), as a free hand's is. Told from the
// middle between the eyes and once a frame, both eyes and every draw have the same arm; it stays whole and rigid all the way, its wrist on the hand.
//
// Pure (tools/heldarmstest.cpp). Run by src/roofrun.cpp's Place.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "armik.h"
#include "dimaarms.h"
#include "gunhang.h"
#include "seathands.h"

namespace heldarms {

// The player's own body as hands.cpp has it this frame, in the head's space: each shoulder's joint, the unit axes, the arms' own settings.
struct Body {
    bool have = false;
    float shoulder[2][3] = {};
    float left[3] = {}, up[3] = {}, back[3] = {};
    armik::Params params[2];
};

// m, the middle between the eyes from the game's upper arm (some 45 cm with the gun level): from the first on the arm goes over, at the second it's his own. (By
// the old rule the first sleeve stood open 14 degrees down, its arm 25 cm from that eye.)
constexpr float kGames = 0.40f, kOwn = 0.27f;
// A gun that goes further down than the Abrams' (the Humvee's: 34 degrees) lifts its gunner's shoulders past the player's eyes and over them: by the distance alone his arms were the game's
// again there, hung into the picture from above, their sleeves torn across the view to the chest below (the film of 2026-12-23 13:48). So the height of the game's shoulder tells too (m, up from
// the middle between the eyes): from the first on the arm goes over, at the second and anywhere above it is his own. The Abrams' lowest is where the distance had it his own before.
// m, his wrist from his own shoulder at the most. The two bones are 56 cm long together: a hand further off than that (the muzzle more than 22 degrees down, or 20 down in a swing, his body
// up to 35 degrees behind his head: pouch.cpp) had the elbow straight, and the sleeve, made for one bent by 36 degrees and turned with the hand, hung from it as a long smear with a point
// (the film of 2026-12-23 13:44:03). So the shoulder comes along from here on, as a man leans to what he holds: the elbow stays bent by 40 degrees.
constexpr float kReach = 0.525f;
constexpr float kHighFrom = -0.20f, kHighOwn = -0.10f;
constexpr uint32_t kGap = 10;  // frames without a draw: the arm begins afresh

// One arm from draw to draw. The game's skeleton is one for all draws of a picture, but not every draw has every bone: what one lacks is kept as the
// forearm's own bone has it (47 the left's, 121 the right's: every draw with a part of an arm has that one).
struct Arm {
    bool haveHand = false, haveShoulder = false;
    float hand[12] = {};     // the hand's own bone (50, 123), in the forearm's
    // ... and as the last picture left it: what every draw of this one goes by. (The body's depth pass comes first and lacks 123: told by the draw itself the
    // right arm's depth was a picture older than its colours, black in the first eye while the hand moved against its forearm.)
    bool haveHeld = false;
    float held[12] = {};
    float shoulder[3] = {};  // the game's shoulder joint, likewise
    float over = 0.0f;       // this frame's: 0 the game's arm .. 1 his own
    bool told = false;       // ... told
    armik::State was, now;   // the solver's, as the last frame left it and as this one does
};
struct Arms {
    Arm arm[2];
    uint32_t frame = 0;
    bool any = false;
};

inline bool Rigid(const float* m) {
    for (int i = 0; i < 3; ++i) {
        const float n = m[4 * i] * m[4 * i] + m[4 * i + 1] * m[4 * i + 1] + m[4 * i + 2] * m[4 * i + 2];
        if (!(n > 0.98f && n < 1.02f) || !std::isfinite(m[4 * i + 3]))
            return false;
    }
    return true;
}
inline void Inverse(const float* m, float* out) {  // (of a rigid placement)
    float r[12];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            r[4 * i + j] = m[4 * j + i];
        r[4 * i + 3] = -(m[i] * m[3] + m[4 + i] * m[7] + m[8 + i] * m[11]);
    }
    std::memcpy(out, r, sizeof(r));
}
// A turn between two of a bone (t: 0 the first, 1 the second), its translation left alone: its long axis goes straight round from the one's to the other's,
// and the turn about it alongside. So the parts of one forearm, each twisted its own way about one axis, stay on one axis all the way.
inline void Between(const float* a, const float* b, const float* axis, float t, float* out) {
    using namespace armik::detail;
    float ua[3], ub[3], round[3], u[3], pa[3], pb[3], q[3], none[3] = {};
    Rotate(a, axis, ua), Rotate(b, axis, ub);
    Normalize(ua), Normalize(ub);
    Cross(ua, ub, round);
    const float s = Normalize(round), angle = std::atan2(s, Dot(ua, ub));
    float ra[12], rb[12];
    std::memcpy(ra, a, sizeof(ra)), std::memcpy(rb, b, sizeof(rb));
    if (s > 1e-6f)
        TurnPlacement(ra, round, angle * t, none), TurnPlacement(rb, round, -angle * (1.0f - t), none);
    Rotate(ra, axis, u);
    Normalize(u);
    float across[3] = {axis[1], -axis[0], 0.0f};
    if (Normalize(across) < 1e-3f)
        across[0] = 1.0f, across[1] = across[2] = 0.0f;
    Rotate(ra, across, pa), Rotate(rb, across, pb);
    Cross(pa, pb, q);
    TurnPlacement(ra, u, std::atan2(Dot(q, u), Dot(pa, pb)) * t, none);
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            out[4 * i + j] = ra[4 * i + j];
}
// A bone placed so that a point of it (in the bind space) is there.
inline void PutAt(float* m, const float* bind, const float* there) {
    for (int i = 0; i < 3; ++i)
        m[4 * i + 3] = there[i] - (m[4 * i] * bind[0] + m[4 * i + 1] * bind[1] + m[4 * i + 2] * bind[2]);
}

// The arms of this draw's holding hands (closed above 0) gone over into the player's own as far as the game's are near his eyes. toDraw: the head's space into
// the draw's (seathands::ToDraw); middle: the middle between the eyes, in the draw's; frame: the picture shown (both eyes of it alike). own[side]: that arm is
// seen to here, and gunhang::Retract is to leave it; false: not known enough of it yet.
inline void Over(Arms& arms, const Body& body, const float closed[2], const float* toDraw, const float* middle, uint32_t frame, const uint8_t* bones, int count,
                 float* palette, bool own[2]) {
    using namespace seathands;
    own[0] = own[1] = false;
    if (!arms.any || frame != arms.frame) {
        const bool gap = !arms.any || frame - arms.frame > kGap;
        for (Arm& a : arms.arm) {
            a.was = gap ? armik::State{} : a.now;
            a.now = armik::State{};
            a.told = false;
            a.haveHeld = a.haveHand;
            std::memcpy(a.held, a.hand, sizeof(a.held));
        }
        arms.any = true, arms.frame = frame;
    }
    if (!body.have || !Rigid(toDraw))
        return;
    float toHead[12];
    Inverse(toDraw, toHead);
    for (int s = 0; s < 2; ++s) {
        Arm& a = arms.arm[s];
        const int fore = dimaarms::IndexIn(bones, count, s == 0 ? 47 : 121), root = dimaarms::IndexIn(bones, count, s == 0 ? 50 : 123);
        int upper = dimaarms::IndexIn(bones, count, s == 0 ? 45 : 118);
        if (upper < 0)
            upper = dimaarms::IndexIn(bones, count, s == 0 ? 46 : 119);
        if (!(closed[s] > 0.0f) || fore < 0 || !Rigid(palette + 12 * fore))
            continue;
        const float* const elbowBind = gunhang::kElbow[s];
        const float* const shoulderBind = gunhang::kShoulder[s];
        const float wristBind[3] = {s == 0 ? armik::kWrist[0] : -armik::kWrist[0], armik::kWrist[1], armik::kWrist[2]};
        // What this draw knows of the game's arm that another doesn't.
        float byFore[12], hand[12], games[12], elbowWas[3], shoulderWas[3];
        std::memcpy(games, palette + 12 * fore, sizeof(games));
        Inverse(games, byFore);
        if (root >= 0 && Rigid(palette + 12 * root)) {
            Compose(byFore, palette + 12 * root, a.hand);
            a.haveHand = true;
        }
        if (upper >= 0) {
            float at[3];
            At(palette + 12 * upper, shoulderBind, at);
            At(byFore, at, a.shoulder);
            a.haveShoulder = Finite(a.shoulder, 3);
        }
        At(games, elbowBind, elbowWas);
        if (!a.told && a.haveShoulder) {
            At(games, a.shoulder, shoulderWas);
            float up[3];
            armik::detail::Rotate(toDraw, body.up, up);
            const float high = up[0] * (shoulderWas[0] - middle[0]) + up[1] * (shoulderWas[1] - middle[1]) + up[2] * (shoulderWas[2] - middle[2]);
            a.over = std::max(1.0f - gunhang::ArmShare(gunhang::FromLine(elbowWas, shoulderWas, middle), kOwn, kGames), gunhang::ArmShare(high, kHighFrom, kHighOwn));
            a.told = true;
        }
        if (!a.told || !a.haveHeld)
            continue;
        own[s] = true;
        if (!(a.over > 0.0f))
            continue;  // (every bone as the game has it)
        // His own arm to that hand.
        float inHead[12], outward[3], brought[3], part[5][12];
        Compose(games, a.held, hand);
        Compose(toHead, hand, inHead);
        for (int i = 0; i < 3; ++i)
            outward[i] = s == 0 ? body.left[i] : -body.left[i];
        armik::State state = a.was;
        armik::Result r;
        float wristIn[3], from[3], way[3];
        At(inHead, wristBind, wristIn);
        for (int i = 0; i < 3; ++i)
            way[i] = body.shoulder[s][i] - wristIn[i];
        const float reach = std::sqrt(armik::detail::Dot(way, way));
        for (int i = 0; i < 3; ++i)
            from[i] = wristIn[i] + way[i] * (reach > kReach ? kReach / reach : 1.0f);
        armik::Solve(inHead, from, outward, body.up, body.back, s == 1, body.params[s], state, r);
        a.now = state;
        for (int k = 0; k < 3; ++k)
            Compose(toDraw, r.frame[k], part[k]);
        Compose(toDraw, r.upper, part[3]);
        for (int i = 0; i < 3; ++i)
            brought[i] = r.shoulder[i] - body.shoulder[s][i];
        const float keep = armik::CollarKeep(std::sqrt(armik::detail::Dot(brought, brought)));
        armik::Collar(body.left, body.up, body.back, r.shoulder, s == 1, 1.0f, part[4]);
        Compose(toDraw, part[4], part[4]);
        if (!Finite(part[0], 5 * 12)) {
            a.now = armik::State{};
            own[s] = false;
            continue;
        }
        // Between the two: the wrist where the hand is, from there each joint on the last one; what the game's own bones are off its joints goes with its share.
        const float t = a.over, still = 1.0f - t;
        const float foreAxis[3] = {wristBind[0] - elbowBind[0], wristBind[1] - elbowBind[1], wristBind[2] - elbowBind[2]};
        const float upperAxis[3] = {elbowBind[0] - shoulderBind[0], elbowBind[1] - shoulderBind[1], elbowBind[2] - shoulderBind[2]};
        const float collarAxis[3] = {s == 0 ? 1.0f : -1.0f, 0.0f, 0.0f};
        const auto joined = [&](const float* before, const float* bind, const float* jointWas, const float* joint, float* m) {
            float at[3], there[3];
            At(before, bind, at);
            for (int i = 0; i < 3; ++i)
                there[i] = joint[i] + (at[i] - jointWas[i]) * still;
            PutAt(m, bind, there);
        };
        float wrist[3], elbow[3], shoulder[3], turned[12];
        At(hand, wristBind, wrist);
        Between(games, part[s == 0 ? 0 : 1], foreAxis, t, turned);
        PutAt(turned, wristBind, wrist);
        At(turned, elbowBind, elbow);
        const bool whole = upper >= 0 && Rigid(palette + 12 * upper);
        if (whole) {
            At(palette + 12 * upper, shoulderBind, shoulderWas);
            Between(palette + 12 * upper, part[3], upperAxis, t, turned);
            PutAt(turned, elbowBind, elbow);
            At(turned, shoulderBind, shoulder);
        }
        for (int k = 0; k < count; ++k) {
            const Part p = PartOf(bones[k]);
            float* m = palette + 12 * k;
            if (p.side != s || p.part < 0 || !Rigid(m))
                continue;
            float was[12];
            std::memcpy(was, m, sizeof(was));
            if (p.part <= 2) {
                Between(was, part[p.part], foreAxis, t, m);
                if (bones[k] == 77 || bones[k] == 150)
                    joined(was, elbowBind, elbowWas, elbow, m);  // (the elbow's helper)
                else
                    joined(was, wristBind, wrist, wrist, m);
            } else if (p.part == 3) {
                Between(was, part[3], upperAxis, t, m);
                joined(was, elbowBind, elbowWas, elbow, m);
            } else if (whole) {
                Between(was, part[4], collarAxis, t, m);
                const float share = 1.0f + (keep - 1.0f) * t;  // (brought far along the collar draws in to its joint: armik::CollarKeep)
                for (int i = 0; i < 3; ++i)
                    for (int j = 0; j < 3; ++j)
                        m[4 * i + j] *= share;
                joined(was, shoulderBind, shoulderWas, shoulder, m);
            }
        }
    }
}

}  // namespace heldarms
