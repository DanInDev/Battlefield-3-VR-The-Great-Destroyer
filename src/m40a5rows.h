#pragma once
// Night Shift's M40A5 as a held gun (weapon.txt "m40a5", on by default: kOnByDefault): the kit's own rifle and the two on the strike's roof, each with the
// level's night scope (U_M40A5_SP_SNIPER_NVG, 8.51 times) and its silencer. The M98B's kind of row (m98brows.h): drawn in the hands on the game's own
// palms, its scope's glass with a picture of its own, its bullets on the scope's line from the silencer's front; its bolt and its magazine by hand
// (bolt40.h; "bolt40 0": the game's own). What the player sees through the scope, and how the level's infrared signal is told of it
// without the game's zoom: signalscope.h, docs/research/night-shift.md.
//
// From the game's own files, NOT filmed: its mesh (weapons/m40a5/m40a5_1p_mesh), its blueprint, its clips (IdlePose for the palms, ZoomPose and the
// unlock's zoom offsets for the eye: the same reading gives 7 guns' measured palms to 1.5 mm and 14 measured eyes). On its frame bone (3): x to its left,
// y up, z to the muzzle, metres. Its palette: 0 the trigger, 1 the bolt with its handle, 2 the magazine, 3 the frame; the depth pass's 4 and 5 its rounds.

#include <atomic>
#include <cstddef>
#include <cstdio>

#include "irnvsight.h"
#include "weaponwords.h"

namespace m40a5rows {

inline constexpr bool kOnByDefault = true;  // (Night Shift alone carries it; as the game draws it the rifle hangs in the game's arms with no scope to look through)

inline constexpr unsigned kBody = 14127, kBodyStart = 0, kDepth = 16011;
inline constexpr unsigned kIndexBytes = 64044, kVertexBytes = 279936;
inline constexpr int kFrameBone = 3, kTriggerBone = 0, kBoltBone = 1, kMagBone = 2;
inline constexpr float kTriggerRest[3] = {0.0f, 0.0495f, 0.2396f};
inline constexpr unsigned kRounds[2] = {552, 14127}, kForeEnd[2] = {1332, 14679};  // its rounds; a piece round its fore-end, on the frame
inline constexpr unsigned kSilencer[2] = {1326, 0}, kSilencerDepth[2] = {1326, 1326};  // weapons/accessories/.../rifle_silencer_1p_mesh, a mesh of its own
inline constexpr const char* kShape = "m40a5";
// (The guns' scaffold, newguns.h, reads these of every gun's header.)
inline constexpr const char *kWord = "m40a5", *kName = "M40A5";
inline constexpr bool kMeasured = true;
inline constexpr int kRoundsChambered = 11;  // as the game counts them full, the one chambered in it

// Its opt-in number (skin.cpp's HeldKind::optIn: past the street guns' and the train's M9's) and its row in ClearRifleSpread's table, the last one.
inline constexpr int kOptIn = 91;  // (24 in the original; this fork's guns of multiplayer have 12 to 50, togetherpolicy.h ServerTriedRow)
inline constexpr size_t kSpreadRow = 27;
inline constexpr float kSpeed = 550.0f, kBareSpeed = 490.0f;  // with the level's scope and silencer; the plain gun's

// Its sights the night scope's line, level along z (its eyepiece 3.9 cm up in the scope's bone, the bone at (0 0.0645122 0.481088)); its muzzle the
// silencer's front; its port the opening in the receiver's right.
inline constexpr float kUp = 0.0f, kRight = 0.0f;
inline constexpr float kMuzzle[3] = {0.0f, 0.0427f, 1.4237f}, kBareMuzzle[3] = {0.0f, 0.0426f, 1.2061f};
inline constexpr float kSights[3] = {0.0f, 0.1035f, kMuzzle[2]};
inline constexpr float kPort[3] = {-0.020f, 0.041f, 0.492f};
inline constexpr float kSocket[3] = {0.0f, 0.0645122f, 0.481088f};

inline constexpr bool kPalmsMeasured = true, kEyeMeasured = true;
inline constexpr float kRightPalm[3] = {-0.0568f, -0.0793f, 0.2593f};  // (its IdlePose; the game's own hands)
inline constexpr float kLeftPalm[3] = {0.0009f, -0.0433f, 0.6398f};
inline constexpr float kEyeZ = 0.2259f, kRearZ = 0.420f;  // the zoomed eye at y 0.1044, 17 cm behind the glass; the rail's rear, 3.6 cm under the line
inline constexpr float kPower = irnvsight::PowerOn(kBody);
static_assert(kBody == irnvsight::kM40A5 && kPower > 8.0f && kSights[1] > kSocket[1] + irnvsight::kEyepiece[1] - 0.0005f &&
                  kSights[1] < kSocket[1] + irnvsight::kEyepiece[1] + 0.0005f,
              "the M40A5's line is its night scope's");

// ---- The word ----
inline std::atomic<bool> g_on{kOnByDefault};
inline bool On() { return g_on.load(std::memory_order_relaxed); }
struct Words {
    bool on = kOnByDefault;
    // "m40a5 0" the game's own rifle, as before; "m40a5" or "m40a5 1" the mod's (the word standing alone: never in a sound's name).
    bool Take(const char* line) {
        const char* at = weaponwords::WordAt(line, "m40a5");
        if (!at)
            return false;
        int n = 1;
        std::sscanf(at + 5, "%d", &n);
        on = n != 0;
        return true;
    }
    template <typename Say>
    void Apply(Say say) const {
        if (g_on.exchange(on, std::memory_order_relaxed) != on)
            say(on ? "Held gun: the M40A5 held by the mod (weapon.txt m40a5 1, or no line: the default): in the hands, its night scope's picture in its glass; "
                     "its bolt and its magazine by hand, or the game's own (weapon.txt bolt40)"
                   : "Held gun: the M40A5 the game's own (weapon.txt m40a5 0): in the game's arms, the other hand's trigger its zoom");
    }
};

}  // namespace m40a5rows
