#pragma once
// What this PC's player has been taught, for good. The owner, 2026-12-22: "it should all really be introduced in the first missions and then never should
// show up again, it's down to the player to remember". So a sign that teaches (a tip of the mod's, a tip of the game's own, the sign over a gun on the
// ground) asks Show before it comes, and Done once the player has done it: after that it never comes again on this PC.
//
// Kept as a few lines of text in the Windows user's own folder, %LOCALAPPDATA%\BF3 VR\taught.txt (soundsdir.h's UserRoot), so a new release unzipped into a
// new folder never brings a tip back. No folder to write: kept for this run alone, said once in the log. A line this version doesn't know stays in the file.
//
// weapon.txt: "tips 0" none of them at all; "tips 1", or no line, as built; "tips 2" as if nothing had been taught, and nothing written (for tests and films: each
// time the word is set anew it begins again); "tips again" everything new once more, once for each time the line is put there (the file remembers it was).
//
// Show answers from any thread without a lock; Done and Shown write the file on a thread of Windows' own. tools/taughttest.cpp runs all of it.

#include <cstdint>

namespace taught {

// One a sign. The names in the file are kNames' (taught.cpp): new ones go before kCount, none is ever renamed.
enum class Sign : uint8_t {
    // Semper Fidelis: the basics
    kRecenter, kWalk, kTurn, kHoldGun, kFire, kSecondHand, kMagazineOut, kFreshMagazine, kSlide, kCrouch, kStand, kProne, kJump, kSprint, kShoulders, kKnife,
    kFloorGun, kMenu,
    kGunSign,  // the sign over a gun on the ground (gripicon's)
    // where it first comes
    kGrenade, kLauncher, kUnderbarrel, kScopeZoom, kLight, kC4, kClaymore, kDesignator, kMortar, kGasMask, kMountedGun, kJetFire, kJetFlares, kJetTurn, kPodZoom,
    kPodFire, kTankDrive, kTankTurret, kTankFire,
    kLiftLid,
    kLadder,
    // the pictures of the player's own controller (cardplay.h): the tank's six controls, a mounted gun's two
    kCardTankDrive, kCardTankTurret, kCardTankFire, kCardTankZoom, kCardTankThermal, kCardTankGun, kCardGunHold, kCardGunFire, kCardTankBoost,
    kBolt,
    kCardTankSitBack, kCardTankSitIn,  // ... and the tank's cabin: out of the full view and in again
    kCount
};
constexpr int kSigns = static_cast<int>(Sign::kCount);
const char* Name(Sign s);

bool Show(Sign s);   // may it still be shown
void Done(Sign s);   // he has done it: never again
// It has been up its whole time and he didn't do it: once more at another moment, the second time taught as well ("it's down to the player to remember").
void Missed(Sign s);
void Forget();       // all of it new

// The game's own tips by their text id ("ID_H_MES_SP_..."), each as if it were a sign: shown once, and Done as it goes.
bool Show(const char* id);
void Done(const char* id);

// weapon.txt's whole text each time it's read, before its reader goes line by line (null: no file): the "tips" lines are taken out of it.
void ReadWords(char* text);
int Mode();

// For its test: another folder (null: the user's own), everything read anew from it; and the writing waited for.
void Open(const wchar_t* folder);
void Settle();

}  // namespace taught
