#pragma once

#include <cstring>

#include "gp30hand.h"
#include "m320.h"

// The GP-30 under the AEK-971, AK-74M and AN-94 by hand (#39, #78): m320.h's module, given the launcher turned end for end. Nothing on it opens: a round goes in at the
// MUZZLE, base first, straight down the barrel to its catch, and the whole round leaves with the shot (no case). So once it's fired the belly gives a round, and "in at
// the barrel's back end" for the M320 is "in at the muzzle" here (Frame::muzzle: always open while it's empty, nothing to swing, a round home held by its catch).
// The round is told in the M320's round's own space with the nose where that one's base is, so the count, the hands, the fall and the glove are the same code; the
// hands on it are the game's own (gp30hand.h): the round held by its nose, its base out of the palm toward the muzzle, and the left hand on its grip. Measured on our server on 2026-12-25 (tools/dumps of 6666/0, its reload
// recorded): one mesh, bone 0 the round, bone 1 the launcher. Engine-free: tools/gp30test.cpp.
namespace gp30 {

// The draws: colour and depth, both with bone 0 the round, bone 1 the launcher's body.
inline constexpr unsigned kIndices = 6666, kColourStart = 0, kDepthStart = 6666;
inline constexpr int kRoundBone = 0, kBodyBone = 1;
// The round on its own bone: its axis at y, its base's face and its nose; seated, its bone on the body's. The body's front face.
inline constexpr float kRoundAxisY = -0.0485f, kRoundBaseZ = 0.2671f, kRoundNoseZ = 0.3835f;
inline constexpr float kSeat[3] = {0.0f, 0.018f, 0.622f};
inline constexpr float kMuzzleZ = 0.9971f;

// The space the hands know the launcher's grip in (the M416's body's, hands.cpp's M320Space), on the GP-30's body: laid so its trigger is where the M320's is
// under the finger (0 -0.098 0.574 there; 0 -0.037 0.820 here).
inline constexpr float kSpaceOnBody[12] = {1, 0, 0, 0.0f, 0, 1, 0, 0.061f, 0, 0, 1, 0.246f};

// The M320's round's bone from this one's: turned about y, the axes on each other, the nose at that one's base.
inline constexpr float kM320BaseZ = 0.2795f, kM320AxisX = 0.0003f, kM320AxisY = -0.0584f;
inline constexpr float kRoundOnM320[12] = {-1, 0, 0, kM320AxisX, 0, 1, 0, kM320AxisY - kRoundAxisY, 0, 0, -1, kM320BaseZ + kRoundNoseZ};

// The module's gun (the M416's body with the M320 shut) on the hands' space: the M320's round at rest there (0.015 0.023 0.231) is this one seated.
inline constexpr float kM320Rest[3] = {0.015f, 0.023f, 0.231f};
inline constexpr float kModule[12] = {-1, 0, 0, kM320Rest[0] + kRoundOnM320[3] + kSeat[0] - kSpaceOnBody[3],
                                      0, 1, 0, kSeat[1] - kM320Rest[1] - kRoundOnM320[7] - kSpaceOnBody[7],
                                      0, 0, -1, kM320Rest[2] + kRoundOnM320[11] + kSeat[2] - kSpaceOnBody[11]};

inline void Compose(const float* a, const float* b, float* out) {
    float r[12];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 4; ++j)
            r[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j];
        r[i * 4 + 3] += a[i * 4 + 3];
    }
    std::memcpy(out, r, sizeof(r));
}

// The frame hands.cpp made for the launcher in its space, for the module.
inline void In(m320::Frame& f) {
    Compose(f.gunPose, kModule, f.gunPose);
    Compose(f.gunRoom, kModule, f.gunRoom);
    f.muzzle = true;
}
// What the module says on the gun, back in the hands' space.
inline void Out(m320::Result& r) {
    Compose(kModule, r.gloveOnGun, r.gloveOnGun);
    Compose(kModule, r.roundOnGun, r.roundOnGun);
}
// The round's place in the hand (gp30hand.h) as the module takes it, from the M320's round's bone.
inline void HeldRound(float* out) {
    // kRoundOnM320 turned back: the same turn, its shift through it.
    const float back[12] = {-1, 0, 0, kRoundOnM320[3], 0, 1, 0, -kRoundOnM320[7], 0, 0, -1, kRoundOnM320[11]};
    Compose(kRoundInGlove, back, out);
}
// The game's left hand on its grip, in the hands' space.
inline void Grip(float (*bones)[12]) {
    const float back[12] = {1, 0, 0, -kSpaceOnBody[3], 0, 1, 0, -kSpaceOnBody[7], 0, 0, 1, -kSpaceOnBody[11]};
    for (int b = 0; b < 23; ++b)
        Compose(back, kGripOnBody[b], bones[b]);
}
// The round's bone as drawn, from where the module has it (either space, or the hand's).
inline void RoundBone(const float* asM320, float* out) { Compose(asM320, kRoundOnM320, out); }

}  // namespace gp30
