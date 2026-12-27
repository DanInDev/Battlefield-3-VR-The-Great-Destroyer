#pragma once
// Every bone of a soldier as the game draws him, out of the game's own memory (weapon.txt "solidmen": solidmen.h).
//
// knifebones.h's eight capsules of a man are filled each step from the whole pose he's drawn in, and that's where this reads it (bf3.exe 1.6.0.0, read 2026-12-23): the client's bone component's
// update (0x0104B490) calls 0x011C91F0 with the component + 0x10, which asks 0x011C3720 for each capsule's bone, and that 0x011C28B0:
//   component + 0x38: a byte, the pose is there (0x011C91F0 leaves at once without it)
//   component + 0x28: an array of 32 bytes a bone, the skeleton's own order: its place (three floats, a fourth its size), its turn (x y z w)
//   component + 0x44: an array of 8 bytes a capsule: the bone it's on
// Its places are the world's own and the first bone's is nought (seven men of Night Shift, 2026-12-24), or less the first bone's and that one the man's place: the sum is where the bone
// is either way.
// Trusted for a man only when each of his capsules has the bone its name says, near where the capsule is and along one of its axes (Trusted): any other build, another skeleton, a pose that
// isn't one, and he's the physics' body as before.
//
// Pure (the reader is given), header only. Test: tools/closementest.cpp.

#include <cmath>
#include <cstdint>
#include <cstring>

#include "knifebones.h"
#include "menshape.h"

namespace menbones {

constexpr uint32_t kPoseAt = 0x28, kPoseIsAt = 0x38, kCapsuleBonesAt = 0x44, kPoseStep = 32, kNameAt = 0x20;
constexpr float kPartFar = 0.35f;  // m: a capsule from its own bone's place, at the most
constexpr int kHips = 4;

struct Named {
    const char* name;
    int bone;
};
inline constexpr Named kNamed[] = {{"Hips", 4},      {"Spine", 5},      {"Spine1", 6},      {"Spine2", 7},      {"Neck", 43},      {"Head", 45},      {"LeftArm", 9},   {"LeftForeArm", 11}, {"LeftHand", 14},
                                   {"RightArm", 121}, {"RightForeArm", 123}, {"RightHand", 126}, {"LeftUpLeg", 181}, {"LeftLeg", 183}, {"LeftFoot", 184}, {"RightUpLeg", 196}, {"RightLeg", 198},
                                   {"RightFoot", 199}};

struct Skeleton {
    float bone[menshape::kBones][8] = {};  // as the game has them
    // One bone in the world, less origin.
    menshape::Bone At(int b, const int* origin) const {
        const float* q = bone[b] + 4;
        const float s = 2.0f / (q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
        const float xx = q[0] * q[0] * s, yy = q[1] * q[1] * s, zz = q[2] * q[2] * s, xy = q[0] * q[1] * s, xz = q[0] * q[2] * s, yz = q[1] * q[2] * s, wx = q[3] * q[0] * s, wy = q[3] * q[1] * s,
                    wz = q[3] * q[2] * s;
        menshape::Bone o;
        const float row[9] = {1 - yy - zz, xy + wz, xz - wy, xy - wz, 1 - xx - zz, yz + wx, xz + wy, yz - wx, 1 - xx - yy};
        std::memcpy(o.at, row, sizeof(row));
        for (int i = 0; i < 3; ++i)
            o.at[9 + i] = (bone[0][i] - (origin ? static_cast<float>(origin[i]) : 0.0f)) + (b ? bone[b][i] : 0.0f);
        return o;
    }
    // (All of him within 3 m of his hips. Of nought, as it was till 2026-12-24, no man was ever taken: not a line of it in the log, the physics' body for everybody.)
    bool Sound() const {
        const float* hips = bone[kHips];
        for (const menshape::Stretch& s : menshape::kStretch) {
            const float* b = bone[s.bone];
            const float q = b[4] * b[4] + b[5] * b[5] + b[6] * b[6] + b[7] * b[7];
            if (!(q > 0.9f && q < 1.1f) || !(std::fabs(b[0] - hips[0]) < 3.0f && std::fabs(b[1] - hips[1]) < 3.0f && std::fabs(b[2] - hips[2]) < 3.0f) || !(b[3] > 0.5f && b[3] < 1.5f))
                return false;
        }
        for (int i = 0; i < 3; ++i)
            if (!std::isfinite(bone[0][i]) || !std::isfinite(hips[i]))
                return false;
        return true;
    }
};
template <class Reader>
bool Read(const Reader& read, uint32_t component, Skeleton& out) {
    uint8_t is = 0;
    const uint32_t pose = component ? poseread::Word(read, component + kPoseAt) : 0;
    return pose && read(component + kPoseIsAt, &is, 1) && is && read(pose, out.bone, sizeof(out.bone)) && out.Sound();
}
// Whether that pose is the one his capsules are made from. why: what isn't as it should be.
template <class Reader>
bool Trusted(const Reader& read, uint32_t component, const Skeleton& s, const char*& why) {
    using poseread::Word;
    const uint32_t data = Word(read, component + knifebones::kDataAt), skeleton = data ? Word(read, data + knifebones::kSkeletonAt) : 0;
    const uint32_t parts = skeleton ? Word(read, skeleton + knifebones::kPartsAt) : 0, capsules = Word(read, component + knifebones::kCapsulesAt), bones = Word(read, component + kCapsuleBonesAt);
    const uint32_t n = parts ? Word(read, parts - 4) : 0;
    why = "his capsules can't be read";
    if (!capsules || !bones || !n || n > 32)
        return false;
    int good = 0;
    for (uint32_t i = 0; i < n; ++i) {
        uint8_t hiLod = 0, capsule[knifebones::kHoldsAt + 1] = {};
        char name[24] = {};
        const uint32_t at = Word(read, parts + i * knifebones::kPartStep + kNameAt), bone = Word(read, bones + i * 8);
        if (!read(parts + i * knifebones::kPartStep + knifebones::kHiLodAt, &hiLod, 1) || !hiLod || !read(capsules + i * knifebones::kCapsuleStep, capsule, sizeof(capsule)) || !(capsule[knifebones::kHoldsAt] & 1))
            continue;
        if (!at || !read(at, name, sizeof(name) - 1))
            continue;
        const Named* is = nullptr;
        for (const Named& k : kNamed)
            is = std::strcmp(k.name, name) == 0 ? &k : is;
        if (!is)
            continue;
        why = "a capsule's bone isn't the one its name says";
        if (static_cast<int>(bone & 0xFF) != is->bone)
            return false;
        float row[16];
        std::memcpy(row, capsule, sizeof(row));
        const menshape::Bone b = s.At(is->bone, nullptr);
        const float d[3] = {row[12] - b.at[9], row[13] - b.at[10], row[14] - b.at[11]};
        why = "a capsule isn't at its bone's place";
        if (!(knifehit::Length(d) < kPartFar))
            return false;
        float along = 0.0f;
        for (int r = 0; r < 3; ++r)
            along = std::fmax(along, std::fabs(row[4] * b.at[r * 3] + row[5] * b.at[r * 3 + 1] + row[6] * b.at[r * 3 + 2]));
        why = "a capsule isn't along its bone";
        if (!(along > 0.97f))
            return false;
        ++good;
    }
    why = good >= 4 ? "" : "too few of his capsules hold";
    return good >= 4;
}

// Where a draw's first bone is in the world, by its matrix in the draw's upload (three rows of four: from the mesh at rest to the world) and which of kRest that bone is.
inline void PlaceOf(const float* m, int rest, float* out) {
    const float* p = menshape::kRest[rest].at + 9;
    for (int i = 0; i < 3; ++i)
        out[i] = m[i * 4] * p[0] + m[i * 4 + 1] * p[1] + m[i * 4 + 2] * p[2] + m[i * 4 + 3];
}

}  // namespace menbones
