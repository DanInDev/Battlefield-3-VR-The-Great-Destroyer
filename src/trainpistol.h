#pragma once
// The train pistol as a held gun: the M9 (Weapons/M9/M9) the player has on the train of Semper Fidelis and of The Great Destroyer, taken, held in either
// hand or both, let go of, dropped, picked up, put away and reloaded by hand as every other gun is (docs/research/floor-guns.md). Its rows in one place:
// skin.cpp draws the gun by them (its kHeldKinds, HeldMagBones and kHeldEyes rows), hands.cpp and handmag.cpp work it, tools/trainpistoltest.cpp holds
// them to the gun's own mesh, its clips and the hands already fitted for it, so an edit here is an edit the test sees.
//
// weapon.txt "trainpistol 1" turns it on, "trainpistol 0" (or no line: kOnByDefault) leaves the train pistol the rig of its own it has had since
// 2026-10-31 (skin.cpp's DrawBarePistol, pistol.txt), in the right hand alone. Never run in the game yet: off till it has been.
//
// Places are on the gun's frame bone (palette entry 3, Wep_Root: the frame and grip): x to its left, y up, z to the muzzle, metres. The draw's palette
// (11970/0, vertices 48 bytes): 0 the magazine, 1 the hammer, 2 the trigger, 3 the frame, 4 the slide with the barrel's top and both sights; the depth pass
// (11970/11970) the same five in the same order. One buffer: 47880 index bytes, 254672 vertex bytes. MEASURED from the game's own files on 2026-12-21
// (its mesh, its blueprint and its animation clips), but for the hands, which are the train pistol's own (pistolposes.h), fitted and tried in the headset.

#include <atomic>
#include <cstddef>
#include <cstring>

#include "togetherpolicy.h"
#include "barehold.h"
#include "handmag.h"
#include "handpose.h"
#include "pistolposes.h"
#include "weaponwords.h"

namespace trainpistol {

// Whose the train pistol is with no "trainpistol" line in weapon.txt: false the rig of its own, true a held gun. The ONE place it is set.
inline constexpr bool kOnByDefault = false;
inline std::atomic<bool> g_on{kOnByDefault};
// The M9 left to the game with the word on (hands.cpp: The Great Destroyer's car ride by weapon.txt "ridepistol 1", where the final run's words are built in):
// the rig of its own then, whose rounds and reload those words leave to the game.
inline std::atomic<bool> g_left{false};
inline bool On() { return g_on.load(std::memory_order_relaxed) && !g_left.load(std::memory_order_relaxed); }

// The word: Take at each line of weapon.txt, Apply at its end (and a fresh one applied with no weapon.txt), as nightwords.h's.
struct Words {
    bool on = kOnByDefault;
    bool Take(const char* line) {
        const char* at = weaponwords::WordAt(line, "trainpistol");
        if (!at)
            return false;
        for (at += std::strlen("trainpistol"); *at == ' ' || *at == '\t';)
            ++at;
        on = *at != '0';  // (the word alone: on)
        return true;
    }
    template <typename Say>
    void Apply(Say say) const {
        if (g_on.exchange(on, std::memory_order_relaxed) != on)
            say(on ? "Held gun: the train's M9 held and worked by the mod as every other gun (weapon.txt trainpistol 1: either hand or both, let go of and picked "
                     "up, its holster, its magazine and slide by hand: docs/research/floor-guns.md)"
                   : "Held gun: the train's M9 the train pistol's own rig, as before it (the right hand alone, pistol.txt: weapon.txt trainpistol 0, or no line: "
                     "the default)");
    }
};

// Its draws and their bones.
inline constexpr unsigned kBody = 11970, kBodyStart = 0, kDepth = 11970, kDepthStart = 11970;
inline constexpr unsigned kIndexBytes = 47880, kVertexBytes = 254672;
inline constexpr int kMagBone = 0, kHammerBone = 1, kTriggerBone = 2, kFrameBone = 3, kSlideBone = 4;
// Its depth pass while it's a held gun: drawn with it (barestate.h counts it as the body's, hidden with the arms on the controllers).
inline bool OwnDepth(unsigned count, unsigned start) { return On() && count == kDepth && start == kDepthStart; }
// The skeleton at rest on the frame: only moved, but for the magazine, raked with the grip (15.98 degrees, its bottom back).
inline constexpr float kHammerRest[3] = {0.0f, -0.0792f, 0.0028f}, kTriggerRest[3] = {0.0f, 0.08407f, -0.07379f}, kSlideRest[3] = {0.0f, -0.02376f, -0.29956f};
inline constexpr float kMagRest[12] = {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.96137f, -0.27524f, 0.13766f, 0.0f, 0.27524f, 0.96137f, -0.02470f};
inline constexpr float kBoxMin[3] = {-0.0132f, -0.2041f, 0.0743f}, kBoxMax[3] = {0.0130f, -0.0926f, 0.1298f};  // the magazine in its own vertices' space

inline constexpr const char* kShape = "m9";
inline constexpr const char* kName = "M9";
inline constexpr float kSpeed = 380.0f;  // m/s (its ShotConfigData's InitialSpeed)
// Its row in skin.cpp's ClearRifleSpread table (its GunSwayData's numbers are the MP-443's to the bit: swayown.h's twin entry tells them apart by speed).
inline constexpr size_t kSpreadRow = 26;
// Its place among skin.cpp's opt-in rows (HeldKind::optIn): clear of the street guns' and of the next guns' numbers.
inline constexpr int kOptIn = 90;

// Its sights stand on the slide, level: the front post's top (0 0.0705 0.2229), the rear ears' (y 0.0703, z 0.034). Its muzzle: the barrel's front.
inline constexpr float kSights[3] = {0.0f, 0.0705f, 0.2424f}, kMuzzle[3] = {0.0f, 0.0575f, 0.2424f};
// Its ejection port (its 1p shell effect's place, turned 45 degrees about y).
inline constexpr float kPort[3] = {-0.0055f, 0.0545f, 0.0974f};
// The game's zoomed eye on it (its zoom clip's camera: (0 0.0679 -0.4209), forward (0 0.0020 1)), 1.5 mm under the ears; the first of the gun on the line.
inline constexpr float kEyeZ = -0.4209f, kRearZ = 0.0339f;
// Where the palms rest on it: the game's idle clip's (-0.060 -0.058 -0.023) and (0.015 -0.063 0.027), moved off the grip as OpenGrip moves the hands (below):
// both round the grip, the left cupped under the right.
inline constexpr float kRightPalm[3] = {-0.0691f, -0.0560f, -0.0322f}, kLeftPalm[3] = {0.0442f, -0.0729f, 0.0249f};

// ---- Its magazine and slide by hand (handmag.h) ----
// The magazine's line down the grip (its rest's own y), and how far down it its top is clear of the grip's lip (pistolmag.h's mouth).
inline constexpr float kLineY = 0.96137f, kLineZ = 0.27524f, kMouth = 0.1108f;
// Off: straight down that line (X's drop falls so: its own clip, 21 cm of it straight). On: from just out of the lip, straight home, never turned
// (its own reload's fresh one: 18.0, 11.0, 3.9 and 0.65 cm down at 33 ms steps, on the line to the millimetre).
inline constexpr float kWayOff[][13] = {
    {0.0f, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0},
    {kMouth, 1, 0, 0, 0, 0, 1, 0, -kMouth * kLineY, 0, 0, 1, -kMouth* kLineZ},
};
inline constexpr float kWayOn[][13] = {
    {0.0f, 1, 0, 0, 0, 0, 1, 0, -kMouth * kLineY, 0, 0, 1, -kMouth* kLineZ},
    {kMouth, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0},
};
inline constexpr handmag::BoxWay kWay{kWayOff, 2, kMouth, kWayOn, 2};
inline constexpr float kTop[3] = {0.0f, 0.0205f, 0.0480f}, kPlate[3] = {0.0f, -0.0810f, 0.0235f}, kHook[3] = {0.0f, 0.0205f, 0.0520f};
inline constexpr float kButton[3] = {0.0140f, -0.0090f, 0.0620f};     // the magazine button, left side (X's drop)
inline constexpr float kSlideStop[3] = {0.0180f, 0.0350f, 0.0620f};   // its slide stop, left side: a slap there sends a slide held back home
// Where a hand takes the slide: over the middle of its serrations; how far it comes back (its fire clip's 45.8 mm, the mod's train pistol 45.7), and where
// it stands held on an empty magazine (its empty reload clip's 36.1 mm).
inline constexpr float kSlide[3] = {0.0f, 0.0600f, 0.0450f};
inline constexpr float kSlideTravel = 0.0457f, kSlideLock = 0.0361f;

// A rigid 3x4's inverse, at compile time.
struct Rigid {
    float m[12];
};
constexpr Rigid Inverse(const float (&a)[12]) {
    Rigid r{};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            r.m[i * 4 + j] = a[j * 4 + i];
        r.m[i * 4 + 3] = -(a[i] * a[3] + a[4 + i] * a[7] + a[8 + i] * a[11]);
    }
    return r;
}
// The hand over the slide: pistolposes.h's S1 (the owner, 2026-10-31: "great"), which gives the palm on the gun; handmag wants the gun in the palm.
inline constexpr Rigid kSlideHold = Inverse(pistolposes::kSlidePalm);

// The flat push its own reload ends with (pistolposes.h kSeated, "great"), off the grip: with the magazine home the ball of its thumb stood 11 mm in the grip's
// bottom, so the hand stands this far from there on the gun (metres) with its thumb this much opened (degrees at its root). Made once, at the start.
inline constexpr float kPushOff[3] = {0.0080f, -0.0020f, 0.0f}, kPushThumb[3] = {-24.0f, 0.0f, 0.0f};
struct Push {
    float hold[12], bones[handpose::kBones][12];
    Push() {
        std::memcpy(hold, pistolposes::kOnPalmSeated, sizeof(hold));
        for (int k = 0; k < 3; ++k)  // (the gun in the palm: moved the other way)
            hold[k * 4 + 3] -= hold[k * 4] * kPushOff[0] + hold[k * 4 + 1] * kPushOff[1] + hold[k * 4 + 2] * kPushOff[2];
        std::memcpy(bones, pistolposes::kSeated, sizeof(bones));
        handpose::BendFingerJoints(bones, 0, kPushThumb);
    }
};
inline Push g_push;

// The fresh magazine in the hand by the train pistol's own carry, G2 (the owner's pick, 2026-10-31: "G2 is definitely the way to go"); as it goes home by
// itself the hand goes over to that flat push, G2's index being up the magazine's front where the grip
// would be (handmag.h's homeHold). The one in the grip is never pulled out by the hand (buttonOnly): its plate is 2 cm from where the other hand
// holds the grip, and a real one stays till its button's pressed: X. Run dry its slide stands back (slideLock) till the hand or the stop sends it home.
inline constexpr handmag::Gun kMag{.top = {kTop[0], kTop[1], kTop[2]}, .grab = {kPlate[0], kPlate[1], kPlate[2]}, .paddle = {kButton[0], kButton[1], kButton[2]},
                                   .hook = {kHook[0], kHook[1], kHook[2]}, .mouth = -kMouth, .lever = {kSlide[0], kSlide[1], kSlide[2]}, .leverTravel = kSlideTravel,
                                   .rockIn = 0.0f, .handOffset = {0.0f, 0.0f, 0.0f}, .hold = pistolposes::kOnPalmG2, .fingers = pistolposes::kCarryG2,
                                   .button = true, .noKnock = true, .leverHold = kSlideHold.m, .leverFingers = pistolposes::kSlide, .boltCatch = true,
                                   .release = {kSlideStop[0], kSlideStop[1], kSlideStop[2]}, .way = &kWay, .buttonOnly = true,
                                   .homeHold = g_push.hold, .homeFingers = g_push.bones, .slideLock = kSlideLock};
inline constexpr const char* kReloadDoc = "docs/research/floor-guns.md, the M9's own reload clips and the train pistol's fitted hands";

// Whether this is its magazine's block (hands.cpp: the gun in hand is the M9, held as every other gun).
constexpr bool Is(const handmag::Gun* gun) { return gun == &kMag; }

// How far back its slide is drawn: by the hand that has it (back), or, run dry, no further forward than where its stop holds it.
constexpr float SlideBack(const handmag::Gun* gun, bool dry, float back) { return Is(gun) && dry && back < kSlideLock ? kSlideLock : back; }

// The trigger pulled with its slide held back (the train pistol's rule, liked in the headset): with rounds in the grip that pull sends the slide home and
// chambers one, the next one fires; with none it does nothing.
constexpr bool PullChambers(const handmag::Gun* gun, bool dry, bool magazineOut, int loaded) { return Is(gun) && dry && !magazineOut && loaded > 1; }

// Its count with nothing left anywhere (ammo.cpp's look at the game's count, each frame it's held). The car ride of The Great Destroyer gives the pistol its 15
// rounds only when it sees it EMPTY (docs/research/missions/destroyer.md 3.5), and the mod's hidden round and the one its stop keeps never showed it so: run dry
// there it stayed dry. So with its magazine in, run dry and no spare rounds, both come out of the game's count: it's at 0, as in the game (there is nothing the
// game could reload it from). Rounds that then come with still no spare ones are given, no reload to undo: they stay in the gun, both rounds back on top, so
// every one of them fires.
enum class Bare { kNone, kEmpty, kGiven };
constexpr int kHiddenAndKept = 2;  // (the hidden round, and the one the trigger's stop keeps: pickrules.h)
constexpr Bare SeeBare(int last, int raw, int spare, int hidden, bool magazineOut, bool asked) {
    return raw < 0 || spare != 0                                              ? Bare::kNone
           : hidden == 0 && last == 0 && raw > 0 && !asked                    ? Bare::kGiven
           : hidden > 0 && raw < kHiddenAndKept + 1 && (!magazineOut || raw == 0) ? Bare::kEmpty
                                                                              : Bare::kNone;
}

// Its sounds by hand: the train pistol's own three clips of its reloads (gamesounds.cpp's pistol_*), played for each kind hands.cpp asks for by a gun's
// shape; its slide drawn back has none of its own in the game's files: a light handle's (pistol_slide_back), as the rig has it. Null: another gun, or another kind.
inline const char* Clip(const char* shape, const char* kind) {
    // (Together mode's M9, multiplayer's, goes by the same shape and has clips of its own: m9rows.h.)
    if (!shape || std::strcmp(shape, kShape) != 0 || togetherpolicy::Current() == togetherpolicy::Mode::kTogether)
        return nullptr;
    return !std::strcmp(kind, "mag_out")  ? "pistol_mag_out"
           : !std::strcmp(kind, "mag_in") ? "pistol_mag_in"
           : !std::strcmp(kind, "bolt")   ? "pistol_slide"
           : !std::strcmp(kind, "lever")  ? "pistol_slide_back"
                                          : nullptr;
}

// ---- The hands round its grip ----
// The game's hands are posed for a pistol a sixth bigger than its M9 and lie in it: the right's palm 12 mm, its fingers up to 17, the left's palm, round it, 19
// (measured on the bare hands' mesh and the gun's own shape, its magazine in). Each hand is moved off the grip whole (10 and 30 mm, each turned 12 degrees: a
// move on its own palm's bone, the gloves' 32 and 1), the right's thumb over the left side and its index on the trigger, then each finger opened at its three joints (degrees, from the palm out; plus closes) till it lies on what it holds: the right's on
// the grip, the left's on the right's fingers and the grip. Found by tools/trainpistoltest.cpp --fit. On the game's own arms' palette in the gloves' numbers,
// before the hands are learned from it: both hands' holds (the left's alone on the grip is the right's mirrored) come out of it so.
inline constexpr float kMove[12] = {0.98478f, -0.06391f, -0.16164f, 0.08292f, 0.08188f, 0.99087f, 0.10708f, 0.04171f, 0.15332f, -0.11869f, 0.98102f, 0.21051f};
inline constexpr float kLeftMove[12] = {0.98061f, -0.04813f, -0.18996f, 0.11543f, 0.03244f, 0.99587f, -0.08482f, 0.03227f, 0.19326f, 0.07702f, 0.97812f, -0.17995f};
inline constexpr float kOpen[5][3] = {{39.0f, 13.0f, 41.0f}, {12.0f, -2.0f, -1.0f}, {-30.0f, -32.0f, -16.0f}, {-10.0f, -50.0f, -2.5f}, {0.5f, -41.0f, -25.0f}};
inline constexpr float kLeftOpen[5][3] = {{-15.0f, -1.0f, 0.0f}, {-36.0f, 2.0f, 3.5f}, {-8.0f, -25.0f, -15.5f}, {4.5f, -6.5f, -1.0f}, {0.5f, 22.0f, 18.0f}};
inline void OpenGrip(float (*gloves)[12]) {
    // (Every bone of the hand by one move: the palm's own, taken onto the hand's place.)
    const auto move = [gloves](int palm, int first, int bones, const float (&by)[12]) {
        float place[12], inverse[12], turned[12], whole[12], bone[12];
        std::memcpy(place, gloves[palm], sizeof(place));
        if (!barehold::detail::Invert(place, inverse))
            return;
        barehold::detail::Compose(place, by, turned), barehold::detail::Compose(turned, inverse, whole);
        for (int b = first; b < first + bones; ++b) {
            barehold::detail::Compose(whole, gloves[b], bone);
            std::memcpy(gloves[b], bone, sizeof(bone));
        }
    };
    move(32, handpose::kRightFirst, handpose::kRightBones, kMove);
    move(1, 0, handpose::kBones, kLeftMove);
    for (int f = 0; f < 5; ++f) {
        handpose::BendRightJoints(gloves, f, kOpen[f]);
        handpose::BendFingerJoints(gloves, f, kLeftOpen[f]);
    }
}

}  // namespace trainpistol
