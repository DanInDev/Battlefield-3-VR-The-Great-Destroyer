#pragma once

// Where things are in the tank's cabin: metres in CABIN SPACE (cabintypes.h), measured in the player's own game files' mesh of the tank
// (vehicles/m1a2/m1abrams_sp007_mesh). Numbers only, no piece of the mesh. tools/cabinmaketest.cpp measures them again on the file.

#include "cabintypes.h"

namespace cabinplaces {

using cabin::Pose;
using cabin::V3;

// A monitor's glass: its middle, and half of its width and height; it faces +z (the player), leaning back by `back` radians.
struct Glass {
    V3 middle;
    float right = 0.0f, up = 0.0f, back = 0.0f;
};
constexpr Glass kUpper = {{0.798f, 2.1329f, 0.0767f}, 0.135f, 0.0994f, 0.0f};
constexpr Glass kLower = {{0.798f, 1.8390f, 0.0773f}, 0.135f, 0.0994f, 0.0f};

// The two steel grab handles left and right of the upper monitor's glass (the mod's own, part of the "tank" mesh, material "Plate"): upright round bars,
// thick enough for a gloved fist to close on and so far before the panel (its front is at z 0.094) that the fingers go round behind them, each on two posts at
// its ends that stand on the bare panel between the keys' plates.
struct Handle {
    V3 middle;           // the bar's
    float up = 0.0f;     // half of its length
    float half = 0.0f;   // half of its thickness, in x and in z
};
constexpr Handle kHandle[2] = {{{0.650f, 2.150f, 0.153f}, 0.119f, 0.012f}, {{0.946f, 2.150f, 0.153f}, 0.119f, 0.012f}};
constexpr float kHandlePost = 0.014f;  // each post takes so much of the bar's end

// The eyes' middle in the seat, looking straight ahead (-z) at the upper monitor's middle.
constexpr V3 kSeatEye = {0.798f, 2.150f, 0.580f};

// The two control sticks (0 the left one, a mirrored copy; 1 the right one, the tank's own): the point each leans about, at the boot's foot, and the middle
// of its grip. Mirrored about the monitors' middle.
constexpr V3 kStickFoot[2] = {{0.6404f, 1.5947f, 0.2577f}, {0.9556f, 1.5947f, 0.2577f}};
constexpr V3 kStickGrip[2] = {{0.6404f, 1.6650f, 0.2600f}, {0.9556f, 1.6650f, 0.2600f}};
constexpr float kStickMost = 0.30f;  // radians it leans at the most

// The small steel plate over both rims of the gunner's sight's hood (the mod's own, part of the "tank" mesh in the file), and the toy's place on it: its
// foot's middle at p, turned to look at the player.
constexpr V3 kPlateLeast = {0.435f, 2.092f, 0.005f}, kPlateMost = {0.565f, 2.102f, 0.130f};
constexpr Pose kToyHome = {{0.0f, 0.9659f, 0.0f, -0.2588f}, {0.500f, 2.102f, 0.0675f}};

}  // namespace cabinplaces
