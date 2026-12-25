// The line of a gun's own iron sights where its row's (skin.cpp's HeldKind::sights) is an optic's or its rail's top. Used while no sight of the table is on
// it: an optic looks along the gun at the row's line, the irons lower or higher and some of them tilted.
//
// MEASURED on the bench, 2026-12-25 (docs/research/mp-weapons.md, "Iron sights at the eye"): the game's zoomed eye (FOV 40, given with NoOptics) on the gun's
// frame, against guns whose lines were known. Heights to a millimetre. The view's tilt can carry 1.5 degrees that aren't the gun's (the known guns showed the
// same), so a tilt stands here only where it repeated and the picture down the sights shows it.
#pragma once

#include <cstddef>

namespace ironlines {

struct Irons {
    unsigned body;     // the gun's colour draw's index count (HeldKind::bodyIndices)
    const char* gun;
    float eye[3];      // the game's zoomed eye on the gun's frame (x left, y up, z to the muzzle)
    float fall;        // how far the line falls per metre toward the muzzle
    float up;          // that in degrees (HeldKind::up's sense)
    float muzzleZ;     // the row's sights' z
};

inline constexpr Irons kIrons[] = {
    {18435, "L85A2", {0.0f, 0.107f, 0.016f}, 0.0257f, 1.47f, 0.7354f},
    {14619, "ACR", {0.0f, 0.093f, 0.057f}, 0.0f, 0.0f, 0.9072f},
    {13392, "M27", {0.0f, 0.112f, 0.136f}, 0.0145f, 0.83f, 0.9546f},
    {25074, "M39", {0.0f, 0.092f, 0.204f}, 0.0f, 0.0f, 1.2627f},
    {12456, "Mk11", {-0.002f, 0.079f, 0.208f}, 0.0f, 0.0f, 1.004f},
    {25248, "M60", {-0.002f, 0.136f, 0.047f}, 0.0f, 0.0f, 1.0322f},
    {15012, "AS Val", {0.0f, 0.059f, 0.127f}, 0.0f, 0.0f, 0.905f},
};

// The gun's irons with nothing on it; nullptr: a sight is on it, or its row's line is its irons' already.
constexpr const Irons* On(unsigned body, bool sightOnIt) {
    if (!body || sightOnIt)
        return nullptr;
    for (const Irons& i : kIrons)
        if (i.body == body)
            return &i;
    return nullptr;
}

// The line at the muzzle's distance: where the bullets start (HeldKind::sights).
constexpr void AtMuzzle(const Irons& i, float* out) {
    out[0] = i.eye[0], out[1] = i.eye[1] - i.fall * (i.muzzleZ - i.eye[2]), out[2] = i.muzzleZ;
}

}  // namespace ironlines
