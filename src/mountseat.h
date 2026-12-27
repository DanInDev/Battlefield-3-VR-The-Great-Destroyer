#pragma once
// The mounted gun in the game (docs/research/mounted_gun.md; the law in src/mountgun.h, the seat's reader in src/seatread.h): the seat read each frame
// once its reader is borne out, the gun told by its rows, the seat's one state that every gate reads.
//
// The reader's places are measured (Uprising's run of 2026-12-02, R3: the player's +0x3D0, +0x3D4, +0x3D8; src/seatread.h) and borne out by the game's
// own code at the first level: every frame says whether the player sits in a vehicle's seat whose vehicle he controls (his +0x3D8 the vehicle, as in the
// Humvee's gunner seat and the jet's). Two plain fixes read it (InVehicle, weapon.txt "seatfix": without the line in the Humvee's gunner seat alone, told by
// its vehicle's measured name; "seatfix 1" in every seat he controls, "seatfix 0" in none: docs/research/mounted_gun.md 12.1, 16.4, 17): no look search's
// nudges there (aim.cpp: a nudge there is the vehicle's memory, and moved the Humvee's camera 3.5-5.3 cm every 2 s), and the stance never read from the
// vehicle at the soldier's place (input.cpp: the stick's crouch and prone do nothing in such a seat; X is a vehicle's countermeasures). A seat where the
// player keeps his own soldier and gun (a ride's) is never such a seat.
//
// The gun steered by the hands (step 2, the Humvee's M2 from the run's rows; the truck's rows aren't measured) only with weapon.txt "mountgun 1": OFF by
// default, and then no seat is ever a gun's (Seated() false everywhere: every gate passes everything as before). Said once a run, with the first row a
// gun lacks.

#include "cockpit.h"
#include "mountgun.h"

namespace mountseat {

// Each frame on the render thread (xr_runtime.cpp, before input::WatchPose), the headset on or not.
void Frame();

// The seat's state now. Any thread.
mountgun::State State();
// In a gun's seat (its climb-in or the gun): the single state the gates read. False whenever the seat isn't a gun's: on foot, in any other seat, the
// reader not borne out, the gun's rows not all measured, weapon.txt "mountgun 1" not given.
bool Seated();
// What the seat holds quiet now (mountgun::Quiet on this state). Any thread.
bool Quiet(mountgun::What w);
// The plain fixes' question (mountgun::FixSeat on weapon.txt's "seatfix"): the player sits in a vehicle's seat and controls that vehicle (the reader
// borne out: his +0x3D0 holds a ClientVehicleEntity and his +0x3D8, the soldier's place, is that vehicle; a read missed a moment holds it 0.25 s), and
// it's a seat the switch is on in: without its line one told by its vehicle's measured name (the Humvee's gunner seat), with "seatfix 1" any such seat.
// False with "seatfix 0", in any other seat without the line (Swordbreaker's truck, Going Hunting's jet, Thunder Run's tank: as before), on foot, in a
// seat where he keeps his own soldier (a ride with his own gun: the look and the stance as on foot), and while the reader isn't borne out (another
// bf3.exe): as before. Any thread.
bool InVehicle();
// In a vehicle's seat, any, where a camera that looks like a cutscene's is the seat's own (cockpit::CameraIsTheSeats). Any thread.
bool CameraIsTheSeats();
// At a transport helicopter's door gun (cockpit::DoorSide), its side known.
bool AtDoor();
// The player sits in a vehicle's first seat and controls it: its driver, its pilot. Any thread.
bool Drives();

// The seat he sits in, whoever controls the vehicle: 0 its first (the driver's); -1 on foot, or not known for 0.25 s. Any thread.
int SeatIndex();

// With weapon.txt "seatarms 1" (ON by default since 2026-12-02, "seatarms 0" off: docs/research/mounted_gun.md 14, 16): the player sits in a vehicle's
// seat he controls (as InVehicle asks, the reader borne out, whatever seatfix says) that is told by its vehicle's measured name (the Humvee's M2:
// mountgun::ArmsSeat; "seatarms 1 any": any seat he controls, a test), where the game draws the gunner's own first-person arms from one place for both
// eyes: skin.cpp moves their views to each eye's own place (1), or works it out and says it with nothing moved ("seatarms 2"). 0: off ("seatarms 0", on
// foot, a ride where he keeps his own soldier, a seat not told by its name without "any", the reader not borne out): as before. Any thread.
int ArmsMode();

// The cockpit the player sits in (cockpit.h: entry 0 of a vehicle he controls, told by its name; a read missed a moment holds it 0.25 s): kNone on foot,
// in any other seat, or with it off (bf3vr.ini "[vehicles] cockpit", weapon.txt "cockpit N" over it). InVehicle is true in one. Any thread.
cockpit::Kind Cockpit();
// ... and its steering wheel, if measured (cockpit::WheelOf); -1 none. Any thread.
int WheelIndex();  // ... in a pilot's seat the drawn sticks' (cockpit::StickIndex)
// The vehicle whose body the picture keeps to (cockpit::KeepsToHull): its body's own turn, right, up and back, as read this frame; false: not read (then the game's camera).
// Render thread.
bool Hull(float (&rows)[9]);
// The same read this moment, for the picture the game is about to build: Hull's were up to three frames behind the drawn jeep, now one, now three, and
// a curve trembled (2026-12-26). false: rows untouched. Any thread.
bool HullNow(float (&rows)[9]);
// How much of the vehicle's pitch and roll the picture leaves out, percent: bf3vr.ini "[vehicles] level_horizon", weapon.txt "horizon N" over it (-1: no line).
int LevelHorizon();
void SetLevelHorizon(int percent);
// How dark the view's edge gets while the vehicle turns, percent: "[vehicles] dark_edge", weapon.txt "darkedge N" over it (-1: no line).
int DarkEdge();
void SetDarkEdge(int percent);
// weapon.txt "cockpit N": 1 on, 0 off, -1 (no line) as bf3vr.ini has it.
void SetCockpit(int mode);
// The ride (cockpit::StepRide), each frame on the headset's thread before the view is made; again: a recenter. The one input.cpp takes the hands' places by.
const cockpit::Ride& StepRide(bool riding, bool again, float headYaw, const float head[3], bool tracked);
const cockpit::Ride& RideNow();
// Where the head looks in the vehicle's axes (cockpit::LookInHull), noted as the view is made and taken by the frame's next CockpitStep, on the same thread.
// False: not lately.
void NoteLook(cockpit::Aim look);
bool Look(cockpit::Aim& look);

// The right stick's turn this frame while seated (input::TakeTurn's: radians, left positive; xr_runtime.cpp): the body's turn about the ring's axis
// (mountgun::SeatTurn) for the seat's view. Never the mouse's (mountgun::StickDirect).
void NoteStickTurn(float radians);

// On the gun (weapon.txt "mountgun 1"), each frame on the headset's thread after the stick's turn is noted (xr_runtime.cpp's view): the body's turn, the
// hands on the handles, the gun's target and the game's turret steered to it by the mouse (mountgun::SeatAngleSteer). head: the eyes' midpoint in the
// room (headKnown: tracked); cutscene: the game draws from a scripted camera now (then nothing of the seat's: the scene's rules). Out: the seat's own
// view, on while on the gun: the body's yaw (the game's sense, radians) and the eye (the world): the picture is drawn from there, turned by the head,
// never with the game's camera that swings with the gun (mounted_gun.md 4.2).
struct View {
    bool on = false;
    float bodyYaw = 0.0f;
    float eye[3] = {};
};
View SeatView(const float head[3], bool headKnown, bool cutscene);

// The fire while seated (input.cpp's fire mapping): either trigger pulled, its grip squeezed (step 1's hold of a handle); mountgun::FireStep. Render thread.
// The seat's test (weapon.txt "mounttest N fire") gives its own grips and trigger meanwhile.
bool FireDown(const float trigger[2], const float squeeze[2]);

// weapon.txt (skin.cpp's reader): "mountgun 1" the gun steered by the hands (off without the line); "seatfix 1" the plain fixes in every seat the player
// controls (InVehicle; without the line in the Humvee's gunner seat alone, mountgun::FixSeats::kNamed; "seatfix 0" off); "seatarms 1" the gunner's arms
// for each eye (ArmsMode; 2 said only; "any" after it: in any seat the player controls, else
// only one told by its vehicle's measured name; ON without the line in that seat, "seatarms 0" off); "mountlog N" N seconds of a line a frame on
// the gun; "mountturn N" the stick's turn in the seat, degrees a second (mountgun::kSeatTurnMost without it); "mounttest N [fire]" N seconds of
// scripted hands on the gun (the films' and the game session's: both grips held, the gun swept 25 degrees each way and 8 up and down, "fire" the right
// trigger pulled twice): only on the gun, only with the stand-in on and neither controller tracked (refused, or cut short, otherwise: never under a
// player's hands), asked again once on the gun (one asked off it is dropped), a read while it runs leaving its end as it was, its line taken away
// (StartTest 0) stopping it. Any thread.
void SetGun(bool on);
void SetSeatFix(mountgun::FixSeats which);
void SetSeatArms(int mode, bool anySeat);
void SetLog(float seconds);
void SetTurnMost(float degreesPerSecond);
void StartTest(float seconds, bool fire);

}  // namespace mountseat
