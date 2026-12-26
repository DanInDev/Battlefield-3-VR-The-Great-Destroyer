#pragma once
// The pin hand at the ring of the M67 in the other hand (docs/research/grenade-hand.md), worked out from the two controllers: the glove as its controller
// holds it (the line-up: build\grip.txt), the M67 that glove holds (grenaderows.h kHold) and where its pull ring is, where a ring sits on the other hand's
// index, the finger relaxed or hooked (kRingOnIndex, kPinHand), and back: the glove that has its finger in that ring, the controller behind it.
//   - grenade.h's Update hooks and pulls by it: the finger drawn in the ring drawn (grenade::Hand's ring and finger; hands.cpp gives them). By the grip
//     point alone it didn't: with the owner's line-up the pin hand's grip point is 12.6 to 14.3 cm from the grenade's point as its finger is in the ring
//     (the built-in line-up's 8.6 to 10.2), out of pinReach's 12 (2026-12-16, measured on both meshes, either hand).
//   - freeplaces.cpp puts a film round's hands there by it (freetest.h's kHeldAt and kRing).
// Every place in whatever space the grip pose is in (the room). Pure, header only.

#include <cstring>

#include "grenadedraw.h"
#include "grenaderows.h"
#include "handpose.h"

namespace pinhand {

// side's glove (the gloves' bind space) on its controller: the left's line-up (hands.cpp's g_leftOffset: the bind space into the left grip's frame), the
// right's that mirrored.
inline void LineUpOf(const float* leftLineUp, int side, float* out) {
    if (side == 1)
        handpose::Mirror(leftLineUp, out);
    else if (out != leftLineUp)
        std::memcpy(out, leftLineUp, 12 * sizeof(float));
}
inline void Glove(const float* grip, const float* leftLineUp, int side, float* glove) {
    float lineUp[12];
    LineUpOf(leftLineUp, side, lineUp);
    grenadedraw::Compose(grip, lineUp, glove);
}
// The controller's grip pose behind a glove. False: the line-up has no inverse.
inline bool GripBehind(const float* glove, const float* leftLineUp, int side, float* grip) {
    float back[12];
    LineUpOf(leftLineUp, side, back);
    if (!grenadedraw::Invert(back, back))
        return false;
    grenadedraw::Compose(glove, back, grip);
    return true;
}

// The M67 a glove holds (its mesh into the glove's space), the left's turned over or upright; and the glove that holds one there.
inline void Held(const float* glove, int side, bool leftInverted, float* m67) {
    grenadedraw::Compose(glove, grenaderows::kHold[grenaderows::GripOf(side, leftInverted)], m67);
}
inline bool HeldBy(const float* m67, int side, bool leftInverted, float* glove) {
    float back[12];
    if (!grenadedraw::Invert(grenaderows::kHold[grenaderows::GripOf(side, leftInverted)], back))
        return false;
    grenadedraw::Compose(m67, back, glove);
    return true;
}
// Its pull ring's hole's middle, the pin in.
inline void RingOf(const float* m67, float at[3]) { grenadedraw::Transform(m67, grenaderows::kMesh.ringCentre, at); }

// A ring on side's index (skin: grenaderows::kMarines or kDima, the gloves drawn): the M67's mesh space, its pin and ring as they sit in the fuze, into
// that glove's bind space, the finger hooked (grenaderows.h kPinHand) or relaxed (the free glove's, its trigger let go).
inline void RingOnGlove(int side, int skin, bool hooked, float* out) {
    struct Index {
        float move[2][12];  // the left's last segment's (its bone 15): relaxed, hooked
        Index() {
            float bones[handpose::kBones][12];
            handpose::Fingers open;
            open.spread = 0.7f, open.slim = 1.0f;
            handpose::Pose(open, 1.0f, bones);
            std::memcpy(move[0], bones[15], sizeof(move[0]));
            handpose::PoseJoints(grenaderows::kPinHand, 1.0f, bones, 1.0f);
            std::memcpy(move[1], bones[15], sizeof(move[1]));
        }
    };
    static const Index kIndex;
    float move[12];
    std::memcpy(move, kIndex.move[hooked ? 1 : 0], sizeof(move));
    if (side == 1)
        handpose::Mirror(move, move);
    grenadedraw::Compose(move, grenaderows::kRingOnIndex[side == 1 ? 1 : 0][skin], out);
}
// ... its hole's middle with the glove where it is.
inline void FingerAt(const float* glove, int side, int skin, bool hooked, float at[3]) {
    float on[12], room[12];
    RingOnGlove(side, skin, hooked, on);
    grenadedraw::Compose(glove, on, room);
    RingOf(room, at);
}
// The glove with its hooked index in the ring of that M67 (the ring on the finger exactly where the fuze has it), the glove then turned about its hole's
// middle by turn (a rotation vector in the M67's mesh axes, degrees; the finger stays in it) and moved by shift (m, those axes: along the pin's it pulls).
inline bool GloveAtRing(const float* m67, int side, int skin, const float turn[3], const float shift[3], float* glove) {
    float on[12], by[12], held[3];
    RingOnGlove(side, skin, true, on);
    if (!grenadedraw::Invert(on, on))
        return false;
    const float* const middle = grenaderows::kMesh.ringCentre;
    grenadedraw::Identity(by);
    if (turn[0] != 0.0f || turn[1] != 0.0f || turn[2] != 0.0f)
        grenadedraw::SpinTurn(turn, 3.14159265f / 180.0f, by);
    grenadedraw::Turn(by, middle, held);
    for (int i = 0; i < 3; ++i)
        by[i * 4 + 3] = middle[i] - held[i] + shift[i];
    grenadedraw::Compose(by, on, on);  // (the glove in the M67's mesh space)
    grenadedraw::Compose(m67, on, glove);
    return true;
}

}  // namespace pinhand
