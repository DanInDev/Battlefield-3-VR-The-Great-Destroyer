#pragma once

// The tank's cabin (docs/research/tank-cabin.md): the plain data its parts hand each other. No logic, no game, no Direct3D but the picture's view.
//
//   cabinfile.h   the inside's meshes, textures and bones, cut from the player's own game files (cabinmake.cpp makes them, cabinfile.h holds them)
//   cabinrules.h  what happens: in and out by both grips, the seat, the sticks, the toy (pure, offline test cabinrulestest)
//   cabinhands.h  the gloves' and arms' bones for a hold (pure, offline test cabinhandstest)
//   cabindraw.h   the picture of one eye (Direct3D 11, offline test cabindrawtest makes pictures)
//   cabinrun.h    all of it in the running game: the headset's picture, the controllers, the game's own picture on the monitor
//
// CABIN SPACE, everywhere: OpenXR's axes in the tank's turret: metres, right-handed, x right, y up, -z towards the gun's muzzle; the origin is the tank
// mesh's own. The game's file has the mesh facing the other way (y up, z towards the muzzle): cabinmake.cpp turns it (half a turn about y, no mirror: the
// lettering on the panels reads right in cabin space, which is the proof asked for in its test).
// ROOM SPACE: OpenXR's as xr_runtime.cpp has it (g_space), recentred: -z is straight ahead.

#include <cstdint>

struct ID3D11ShaderResourceView;

namespace cabin {

struct V3 {
    float x = 0.0f, y = 0.0f, z = 0.0f;
};
struct Q4 {
    float x = 0.0f, y = 0.0f, z = 0.0f, w = 1.0f;
};
// A thing's place in a space: q turns the thing's own axes into the space's, p is its own origin there.
struct Pose {
    Q4 q;
    V3 p;
};

enum Side : int { kLeft = 0, kRight = 1 };

// How a hand is closed. The palm of a hold is where the hold puts it (cabinrules.h), not where the controller is.
enum class Hold : int {
    kOpen = 0,   // free: the player's own hand, its fingers by how far grip and trigger are pressed
    kStick,      // on its own stick, the index finger on the trigger
    kMonitor,    // on the monitor's own side of the frame (the left hand's on the left edge)
    kToy,        // round the toy dinosaur
};

struct Hand {
    bool shown = false;
    Pose palm;             // the controller's grip pose (OpenXR's) in cabin space; in a hold the grip pose that puts the hand on the thing
    Hold hold = Hold::kOpen;
    float closed = 0.0f;   // 0 the open hand to 1 the hold's own fingers
    float grip = 0.0f;     // 0..1, how far each is pressed
    float trigger = 0.0f;
    bool thumb = false;    // the thumb lies on the stick or a button
};

// One eye: its pose in cabin space, and the tangents of its field as the headset has it (left and down negative).
struct Eye {
    Pose pose;
    float left = -1.0f, right = 1.0f, up = 1.0f, down = -1.0f;
};

// The game's own picture of outside, one eye's. Its colours are display values (sRGB), as the headset would have got them.
struct Outside {
    ID3D11ShaderResourceView* view = nullptr;
    float u0 = 0.0f, v0 = 0.0f, u1 = 1.0f, v1 = 1.0f;       // its part of the texture
    Q4 turn;                                                // how its camera was turned from the sight's straight ahead (identity: not at all)
    float left = -1.0f, right = 1.0f, up = 1.0f, down = -1.0f;  // the tangents of the field it is told to the headset with
};

struct Blip {               // on the lower monitor's map
    float right = 0.0f, ahead = 0.0f;  // metres from the own tank, in the turret's straight ahead
    float heading = 0.0f;   // radians, right positive, 0 the own straight ahead
    enum Kind : int { kFriend = 0, kSquad = 1, kEnemy = 2, kGoal = 3 } kind = kFriend;
    bool vehicle = false;
};
constexpr int kMostBlips = 64;

// One frame, everything the drawing needs.
struct Frame {
    Eye eye[2];
    Outside outside[2];
    // The upper monitor's glass. flat 0: a window: each eye looks through it at the outside at life size, in the outside picture's own field. flat 1: a
    // picture on the glass, the same for both eyes (the left eye's): its middle is where the sight looks, half its width and height the tangents shown.
    float flat = 1.0f;
    float shownRight = 0.50f, shownUp = 0.375f;
    float lookUp = 0.0f, lookRight = 0.0f;   // radians: the flat picture's middle moved after the gun
    float stick[2][2] = {};                  // each stick's lean, radians: [side][0] to the right, [1] away from the player
    float pulled[2] = {};                    // each trigger, 0..1
    Pose toy;
    bool toyShown = false;
    Hand hand[2];
    Pose head;                               // the head in cabin space (the shoulders hang under it)
    float shake[3] = {};                     // metres, the whole cabin against the eyes (a shot, a hit)
    float flash = 0.0f;                      // 0..1: the light of a shot through the sight
    float dim = 0.0f;                        // 0..1: the cabin fades to black (1 black), the monitor with it
    float over = 0.0f;                       // 0..1: how much of the full view still lies over everything drawn (1: only the outside, as without the cabin)
    float alarm = 0.0f;                      // 0..1: the tank is hit or nearly lost: the lamps go out and the light is red
    float beat = -1.0f;                      // 0..1: how bright the red is at this moment; below 0: it beats by the clock
    Blip blip[kMostBlips];
    int blips = 0;
    float mapMetres = 300.0f;                // the map's reach from its middle to its upper edge
    float hull = 0.0f;                       // radians: the hull's straight ahead from the turret's (the tank's own mark on the map)
    float light = 1.0f;                      // how strongly the lamps light the cabin and the hands (the pictures on its screens and the day behind the blocks aren't touched)
    double seconds = 0.0;                    // a clock, for the lamps
};

}  // namespace cabin
