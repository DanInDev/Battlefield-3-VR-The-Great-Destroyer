#pragma once
// The tank missions' other seats running (crewseats.h has the rules and why; weapon.txt "droneseat", "quietseat", and their lines under "tanklog 1"): Thunder
// Run's drone on the flat screen, Fear No Evil's seat inside the turret, every change between seats, and a seat no rule knows said once. The seat inside is one
// of tankrun's (tankrun::Driving() holds there); the drone is one for every gate that asks it too, its picture and its controls are here and podrun.cpp's.

#include <atomic>
#include <cstdint>

#include "crewseats.h"

namespace crewrun {

extern std::atomic<int> g_seat;    // crewseats::Seat, now
extern std::atomic<bool> g_waits;  // its controls wait (a change, a scene)

inline crewseats::Seat SeatNow() { return static_cast<crewseats::Seat>(g_seat.load(std::memory_order_relaxed)); }
inline bool Drone() { return SeatNow() == crewseats::Seat::kDrone; }
// The driver's own controls work now (tankrun's Press and Sticks). Off the driver's seat never.
inline bool Drives() { return SeatNow() == crewseats::Seat::kDriver && !g_waits.load(std::memory_order_relaxed); }

// tankrun::Frame's kind: the driver's as it told it, else the seat inside the turret. The render thread, each frame he's in a vehicle or was a moment ago.
tankseat::Kind Tank(tankseat::Kind driver, const mountgun::SeatRead& read, bool known, double now);
// Each frame, from mountseat::Frame after tankrun's: this frame's read of the seat, the vehicle's NameSid and address, whether another rule knows this seat
// (a gun's row, the jet's).
void Frame(const mountgun::SeatRead& read, const char* sid, uint32_t vehicle, bool elsewhere, double now);
// What these seats hold quiet beyond the tank's own list (tankrun::Quiet asks it). Any thread.
bool Quiet(mountgun::What w);

// Each Sync (input.cpp), before the buttons' mappings: the seconds now (any clock of its own), this frame's triggers, grips and sticks. Listens: whether
// they're wanted at all.
bool Listens();
void Controls(double now, float rightTrigger, float leftTrigger, float leftGrip, float rightGrip, float leftX, float leftY, float rightX, float rightY);
// The right stick as the drone's (input.cpp's TankSticks): true in the drone's seat, and nothing is the tank's then.
bool DroneSticks(float rightX, float rightY);
// On foot again with a trigger, or the right stick, still held from the seat: the fire, the turn rest till it's let go.
bool FireHeld();
bool TurnHeld();
// Everything let go, each frame of it (the game's window behind another: the drone's stick turns on through the pad then, as the walk does; sticks: that
// too, no session).
void Release(bool sticks);

// weapon.txt: Word true for a line of these words (skin.cpp's reader, before the tank's own); WordsRead with the file read, or none there.
bool Word(const char* line);
void WordsRead();

}  // namespace crewrun
