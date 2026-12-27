#pragma once

// The hands on the things of the tank's cabin (docs/research/tank-cabin.md, "The hands"): where each thing lies in the hand that holds it, and how the fingers
// are closed on it. Numbers only, fitted and measured on the player's own meshes by tools/cabinholdfit.cpp, measured again by tools/cabinhandstest.cpp.
//
// The stick's and the handle's are the LEFT hand's: a thing's own axes into the left glove's bind space (3x4, rows: rotation | translation; metres), the
// fingers as handpose.h bends them. The right hand has the mirror image, on the mirror image of the thing (the right stick is the left one's, the handles are
// each other's). The toy isn't: each hand has its own, the right's into the right glove's bind space (its fingers in the left's layout, as all of them).

#include "handpose.h"

namespace cabinholds {

// How a free hand sits on its controller: the left glove's bind space into the grip pose's axes. It is hands.cpp's built-in g_leftOffset, where every tracked
// hand of the mod's sits (lined up 2026-10-30); a build\grip.txt has another, which the running game passes on (cabinhands::SetLineUp).
inline constexpr float kLineUp[12] = {-0.65114f, -0.68371f, -0.32949f, 1.15898f, -0.54118f, 0.72265f, -0.43004f, -0.39106f, 0.53211f, -0.10169f, -0.84054f, 0.02741f};

// The left stick (its foot at the origin, upright, cabin axes): the thumb on the back of its head beside the buttons, the index finger at the trigger under the
// head's front, the others round the shaft.
inline constexpr float kStickOn[12] = {-0.819395f, -0.465494f, -0.334525f, 0.557138f, -0.542769f, 0.442334f, 0.713962f, 1.023622f, -0.184374f, 0.766587f, -0.615102f, 0.174343f};
inline constexpr handpose::JointPose kStickFingers = {  // the trigger pulled
    {{1.8f, 51.2f, 13.3f}, {21.4f, 33.8f, 21.9f}, {28.8f, 48.3f, 42.2f}, {11.3f, 37.8f, 25.7f}}, {12.2f, 5.8f, 6.9f, -4.5f}, 0.0f, 8.0f, -16.2f, -8.2f, 4.5f, 5.4f};
inline constexpr handpose::JointPose kStickReady = {    // let go: the index finger 11 mm off it, all else the same
    {{-3.1f, 38.8f, 25.4f}, {21.4f, 33.8f, 21.9f}, {28.8f, 48.3f, 42.2f}, {11.3f, 37.8f, 25.7f}}, {8.5f, 5.8f, 6.9f, -4.5f}, 0.0f, 8.0f, -16.2f, -8.2f, 4.5f, 5.4f};

// The left grab handle of the upper monitor (its bar's middle at the origin, cabin axes): a fist closed on it, the bar deep in the palm, the four fingers right
// round it, the thumb round the other side over the fingers' ends.
inline constexpr float kHandleOn[12] = {-0.857944f, -0.268044f, -0.438275f, 0.507552f, -0.503128f, 0.265852f, 0.822305f, 1.075256f, -0.103898f, 0.925999f, -0.362947f, 0.258150f};
inline constexpr handpose::JointPose kHandleFingers = {
    {{16.3f, 98.7f, 6.0f}, {38.0f, 89.3f, 5.9f}, {34.3f, 100.0f, 5.9f}, {53.8f, 58.0f, 40.6f}}, {13.1f, -0.3f, -5.4f, -23.2f}, -25.7f, 27.1f, 50.5f, -2.4f, 5.7f, 34.0f};

// The toy (its foot's middle at the origin, y up, its nose to -z), by its stand, upright over the hand: the owner's own hold of it on foot (src/toyrows.h, the
// Marines' gloves), in the axes the file has the toy in (half a turn about y, its foot at 0). [the left hand, the right].
inline constexpr float kToyOn[2][12] = {
    {0.434901f, -0.678796f, 0.591689f, 0.488082f, 0.611642f, 0.704924f, 0.359134f, 1.034930f, -0.660875f, 0.205714f, 0.721752f, 0.252449f},
    {0.366176f, 0.758889f, -0.538519f, -0.496136f, -0.729134f, 0.593559f, 0.340664f, 1.031008f, 0.578169f, 0.267909f, 0.770679f, 0.250352f},
};
inline constexpr handpose::JointPose kToyFingers[2] = {  // (the right's thumb laid again on this copy of the toy: toyrows.h's was 1.5 mm in it)
    {{{36.7f, 52.7f, 33.5f}, {68.9f, 51.3f, 28.8f}, {53.1f, 57.8f, 38.9f}, {69.3f, 67.2f, 44.3f}}, {1.4f, 10.2f, -4.4f, -10.8f}, -9.4f, 45.3f, 0.6f, 13.1f, 13.0f, 16.2f},
    {{{28.0f, 50.8f, 31.7f}, {63.9f, 40.0f, 29.4f}, {54.2f, 57.5f, 38.8f}, {60.1f, 66.3f, 43.9f}}, {-0.9f, 4.6f, -4.3f, -12.7f}, -7.9f, 35.2f, 2.0f, 4.1f, 19.4f, -3.0f},
};

}  // namespace cabinholds
