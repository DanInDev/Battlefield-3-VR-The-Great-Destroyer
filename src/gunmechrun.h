#pragma once
// gunmech.h's rules following the gun in hand in the game (#72's bench part, the first slice; gunmechshadow.h does the work). It writes nothing to
// the game: "Gunmech:" lines in bf3vr.log say the gun met, its last round, a reload, and where the rules and the mod's count part. Render thread.

namespace gunmechrun {

// Once a frame, at the end of ammo::Update: the gun in hand and its count (ammo::Get).
void Frame();

// What the hands did, said by ammo.cpp as it does it (before its count is written: the next Frame reads the count that follows).
void MagazineOut();
void MagazineIn();

// weapon.txt "gunmech": say the gun in hand's state; "gunmech drill": walk a copy of it through an empty reload in the rules, a line a step.
enum class Ask { kNone, kSay, kDrill };
void Asked(Ask what);

}  // namespace gunmechrun
