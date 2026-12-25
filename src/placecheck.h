#pragma once

// Why the game takes or refuses a spot for a placed gadget (the radio beacon, the T-UGS, the mortar; #97): weapon.txt "placelog 1" hooks the client's own
// check (ClientVehicleDeployWeapon's) and logs what each one found. And the place itself: let go of by hand, the check is asked for the hand's place
// (the player's own game asked for one 25 cm ahead of the feet, though our server stands the thing where the hand was). Nothing's hooked till one's asked for.
namespace placecheck {

void SetLog(bool on);

// A gadget just let go of there (m along the soldier's own left and forward, from the feet): the game's checks in the next 1.5 s, one a frame while it's out,
// are asked for that place, or for the nearest that has room (within 50 cm). Our server alone decides by its own check, which knows no man's room: so the
// answer is waited for before the throw is sent.
// room: a man's room is asked for where it will stand (the radio beacon: someone spawns there), in place of the game's own asking for it round the player.
void Aim(float left, float ahead, bool room);
enum class Answer { kNone, kThere, kElsewhere, kRefused };
// What the game said to it, once: room there, only at left/ahead beside it, or none. kNone: not asked yet.
Answer Answered(float& left, float& ahead);

}
