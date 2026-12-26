#pragma once
// The places free hands' film rounds 4-9 put a scripted hand (freetest.h's Where kinds from kHandle on, and
// any step moved from one place to another), for either side: the right's are the left's tables mirrored;
// round 13's places on the body (kBodyAt, kLauncherAt), the same for either hand; and rounds 16-19's, the M67's
// hands (kHeldAt, kRing: pinhand.h).
// Pure: hands.cpp's RunFreeTest gives it this frame's state in a Scene, and tools/grasptest.cpp runs the
// same rounds on the same places without the game.

#include "freetest.h"

namespace freeplaces {

struct Scene {   // hands.cpp's state this frame, everything the places go by (rows: rotation | translation)
    float headPose[12] = {};          // the view's space into the room's
    bool haveGun = false;
    float gunRoom[12] = {};           // the rifle as drawn last frame: its model space into the room's (g_lastGunRoom)
    float standInHead[12] = {};       // the stand-in's right grip in the head's space (the left's turn: its handpose::Mirror)
    float lineUp[12] = {};            // the left glove's line-up, the gloves' bind space into the left grip's frame (g_leftOffset; the right's: its Mirror)
    float leftAnchor[3] = {};         // the left glove's palm point in the bind space (g_leftAnchor; the right's: x negated)
    bool haveBody = false;
    float neck[3] = {};               // pouch::BodyFrame: the neck point (room) and the body's heading (radians)
    float yaw = 0.0f;
    bool haveM320Grip = false;
    float m320Grip[12] = {};          // skin::GameLeftGripM320's bone 0: the game's left glove on the launcher's grip (the bind space into the rifle's model space)
    bool haveRound[2] = {};
    float roundInGlove[2][12] = {};   // each side's round in its glove as the launcher module last had it (g_lastRoundInGloveBy)
    bool haveLauncher = false;
    float launcher[3] = {};           // the launcher's holster place's middle from the neck point (body axes) as holsters.txt has it, for kLauncherAt
                                      // (holster::EggOf(holster::LauncherPlace(s), s).mid); none given: holster.h's default, the back of the neck's
    // Round 14: the held gun's lever (handmag.h's Gun: its knob on the gun's frame at rest, its travel; a tube shotgun's: its bolt handle, shellload.h) and
    // the fist's point in the left glove's bind space (handmag's; the right's x negated). None (the M416, a gun with neither): kLeverOver and
    // kLeverUnder not now.
    bool haveLever = false;
    float lever[3] = {};
    float leverTravel = 0.0f;
    float boltLift = 0.0f, boltAxis[2] = {};  // a turn bolt's (turnbolt.h; radians, the bore's line): over the top it's turned up and drawn back along
                                              // that way, from below pushed home and turned down again. 0: a lever, straight back both times
    float fistInGlove[3] = {};
    // Rounds 16-19: the gloves drawn (grenaderows::kMarines or kDima: a ring sits on each one's index its own way), whether the left holds its M67 turned
    // over, and each hand's grip pose this frame (the room), once it's placed: kRing goes by the hand that holds the M67, so that one is placed first
    // (PlacedFirst).
    int gloves = 0;
    bool leftInverted = true;
    bool haveGrip[2] = {};
    float grip[2][12] = {};
    // Round 20: the glove (that side's, on the gun's frame) holding the held tube shotgun's shell, along its loading port's way or (port) on its line
    // into the ejection port: shellload::TestGlove for the gun in hand. None (any other gun): kShell and kShellPort not now.
    bool (*shellGlove)(bool port, float along, int side, float* gloveOnGun) = nullptr;
};

bool Handles(freetest::Where where);  // kHandle and every kind after it (kFront and before: RunFreeTest's own, unless a step has a from)
// Which side's hand is placed first: the other one's when a hand is at the ring of the M67 it holds (kRing, or on its way from it); else the left's.
inline int PlacedFirst(const freetest::Step steps[2]) {
    return steps[0].where == freetest::Where::kRing || steps[0].from == freetest::Where::kRing ? 1 : 0;
}

// The controller's grip pose (the room) for side's hand at step's place (where at along, its shift or its body place, from at fromAlong or fromBody
// by blend). False: not now (no rifle drawn, no body frame, the launcher's grip not learned, no round in that glove, the other hand not placed yet for
// kRing, a number not finite): the hand stays where it was.
bool Grip(const Scene& scene, const freetest::Step& step, int side, float grip[12]);

}  // namespace freeplaces
