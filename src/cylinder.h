#pragma once

// A revolver's cylinder by hand (the .44 Magnum's, taurus44rows.h: its rig measured from its dump and the game's own reload, 2026-12-20): what the hands do
// and what the cylinder does, pure: no game calls and no logs (tools\cylindertest.cpp runs it on scripted frames). Each frame hands_cylinder.inl gives a
// Frame and turns the Result into the count (`ejected`: ammo's 'out', the rounds left in it back to the pouch; `loaded`: 'in'), sounds and the drawing.
//   - The latch: the gun hand's thumb on the release (its controller's button, Frame::releaseHeld) frees the crane while the cylinder is home. It latches
//     again by itself the moment the cylinder comes home with the release let go, and only latched does the hammer fall (Result::outOfBattery).
//   - The crane swings out to the gun's left about its hinge, at most Gun::open. Freed, it moves as a hinge would: the cylinder's weight under gravity and
//     the gun's own moves (a wrist flick throws it out, a flick the other way back in), its pivot's friction holding it where it is otherwise (it stays
//     out with the gun held level; tipped to the gun's left it falls open, to its right it falls home). The other hand takes it by a squeeze on it and
//     turns it about the hinge as it moves, or pushes it, the hand's middle and fingertips: a cylinder they would go into moves away from them.
//   - The ejector rod, on the open crane: pushed back (the gun's -z) by the other hand, at most Gun::rodTravel; Gun::rodEject of it throws every case and
//     round out (ejected), once till the cylinder is loaded again. It springs home.
//   - The speedloader, from the belly like all the ammo (a fresh squeeze of the other hand inside the belly's egg) when every chamber is empty and
//     rounds are left: carried by its knob (loaderposes.h). On the open cylinder's axis, its rounds towards the cylinder (within 20 degrees), its middle
//     within 1.2 cm of the axis and up to 3 cm short of its seat, it goes onto the axis and rides it with the hand; pushed on to its seat and
//     Gun::loaderPush past it, it lets its rounds go: loaded (the hand keeps the empty loader). Pulled back 4 cm off its seat, or 3 cm off the axis, it
//     comes off into the hand again. Let go of at the belly it goes back (an empty one too); anywhere else it falls.
//   - Shots: each round fired turns the cylinder a chamber (60 degrees on) and leaves a case in its chamber.
//   - Either hand: the one at work is whichever doesn't hold the gun (Frame::gunHand); the right's hold is the left's mirrored.
//
// Spaces, as shellload.h's. Matrices are three rows: rotation | translation. The gun's: its frame bone (x to the gun's left, y up, z to the muzzle, metres).
// The view's: the eye at the origin, x right, y up, z back. The room's: y up. A glove's matrix takes the gloves' bind space into the view's. The
// speedloader's: its own bone's (draw 7032's bone 4), its bind space.
namespace cylinder {

struct Gun {
    float hinge[2];         // the crane's hinge: an axis along z through this (x y)
    float open;             // radians: the swing out at its stop (about -z: the cylinder to the gun's left)
    float axis[2];          // the cylinder's axis (x y), home
    float rear, front;      // its faces' z
    float radius;           // its outer radius
    float middleZ;          // its middle along its axis
    int chambers;
    float rodTip[3];        // the ejector rod's tip, home
    float rodTravel;        // its way back
    float rodEject;         // ... and how much of it throws the cases clear
    float loaderSeat;       // the speedloader's middle when its rounds sit in the chambers: this far behind the cylinder's middle on its axis
    float loaderPush;       // ... and this much further on lets them go
    float loaderMiddle[3];  // the speedloader's middle on its own bone
    // One that breaks open at the top (the MP412 Rex's, mp412rows.h): the barrel and the cylinder tip down together about a pin across the gun, an axis
    // along x through hinge, (y z) then; `open` with the muzzle down. No rod: its extractor throws every round and case out as it opens. It falls open by
    // its own weight, about `weight` (y z), once its latch is let go of; a hand takes it anywhere from the cylinder's rear to barrelEnd, or pushes it home.
    bool breaks = false;
    float weight[2] = {};
    float barrelEnd = 0.0f;
    const char* name = ".44";  // the log's
};
extern const Gun kTaurus44, kMp412;

// One hand as hands.cpp has it this frame.
struct HandIn {
    bool tracked = false;
    float glove[12] = {};                  // the glove as its controller holds it: the gloves' bind space into the view's
    float gripRoom[3] = {};                // its controller's grip point in the room (the belly is measured from it)
    float squeeze = 0.0f, trigger = 0.0f;  // either takes hold
    bool busy = false;                     // holding something else: it takes nothing here
    int touches = 0;                       // what pushes the crane and the rod: the hand's middle and its fingertips, the view's space
    float touch[4][3] = {};
    bool forceBelly = false;               // tests: the belly counted as reached wherever the hand is
};

struct Frame {
    float dt = 0.0f;
    bool active = false;       // the revolver in hand, its cylinder by hand on. Out of use for under 0.2 s everything is kept; longer, the loader in hand falls
    const Gun* gun = nullptr;
    bool gunTracked = true;
    float gunPose[12] = {};    // the gun's frame into the view's
    float headPose[12] = {};   // the view's space into the room's
    HandIn hand[2];            // [0] the left, [1] the right
    int gunHand = 1;           // the hand holding the gun: never the one at work
    bool releaseHeld = false;  // the gun hand's thumb on the cylinder release
    float neck[3] = {};        // the body as pouch::BodyFrame places it, in the room
    float yaw = 0.0f;
    bool haveBody = false;
    // The gun as the count has it.
    int loaded = 0;            // live rounds in the cylinder
    int spare = 0;             // rounds left in the pouch
    bool gameReload = false;   // the game's own reload runs (X held): the cylinder is the game's meanwhile, and home, full and empty of cases after it
};

enum class Loader { kNone = 0, kInHand = 1, kOnCylinder = 2 };

struct Result {
    bool active = false;          // the module has the cylinder this frame (false: as the game draws it)
    // ---- Drawn (on the gun's frame: CraneMove, CylinderMove, RodMove) ----
    float swing = 0.0f;           // radians out
    float spin = 0.0f;            // the cylinder's own turn about its axis (radians, about -z), a chamber's 60 degrees a shot
    float rod = 0.0f;             // the ejector rod this far back
    bool latched = true;
    bool outOfBattery = false;    // not latched: the hammer falls on nothing
    Loader loader = Loader::kNone;
    float loaderOnGun[12] = {};   // kOnCylinder: its bone on the gun's frame
    float loaderInGlove[12] = {}; // kInHand: its bone in the hand at work's glove (drawn at the glove as finally drawn times this)
    float loaderView[12] = {};    // ... and in the view
    bool loaderFull = false;      // its rounds still in it
    bool chambersFull = false;    // open with rounds or cases in its chambers (drawn there where they're a draw of their own: the MP412's)
    // ---- The hand at work ----
    int side = 0;
    float gloveOnGun[12] = {};    // its glove on the gun (riding the loader on the cylinder) ...
    float gloveBlend = 0.0f;      // ... blended in by this much
    const float (*fingers)[12] = nullptr;  // the knob's pinch (the left glove's layout), in by fingersShare
    float fingersShare = 0.0f;
    bool holding = false;         // the hand at work is busy here (the loader, the crane)
    bool spentSqueeze = false;
    // ---- Events ----
    bool released = false;        // the latch let go of the crane
    bool swungOut = false;        // the crane reached its stop out
    bool closed = false;          // ... home, latched
    bool ejected = false;         // the rod threw the cases and rounds out: ammo 'out'
    int ejectedLive = 0, ejectedCases = 0;
    bool took = false;            // a speedloader from the belly
    bool onCylinder = false;      // onto the axis
    bool offCylinder = false;
    bool loaded = false;          // its rounds into the chambers: ammo 'in'
    int loadedRounds = 0;
    bool putBack = false;         // let go of at the belly
    bool letGo = false;           // let go of anywhere else: it falls
    float dropView[12] = {};      // its bone in the view as it goes
    float dropVelocityRoom[3] = {};
    bool squeezed = false;        // a fresh squeeze at the belly that took nothing (the log's): why
    const char* note = "";
    const char* state = "";
    int cases = 0;                // spent cases in the chambers
};

Result Update(const Frame& f);
// Home, latched, nothing in the hands, no cases (a new life, the hands turned on).
void Clear();
bool Holding();
// The fitted hold (loaderposes.h): the loader's bone in the left glove's bind space, and its fingers. Before the first Update.
void SetHold(const float* loaderInGlove, const float (*fingers)[12]);

// The moving parts on the gun's frame: each a 3x4 taking the part's place home (on the frame) to where it is.
void CraneMove(const Gun& gun, float swing, float* out);               // the crane and everything on it
void CylinderMove(const Gun& gun, float swing, float spin, float* out);  // ... the cylinder turned about its own axis too
void RodMove(const Gun& gun, float swing, float rod, float* out);      // ... the rod drawn back along it
// A place home on what swings (the frame's), where it is with it out this far.
void PlaceAt(const Gun& gun, float swing, const float* home, float* out);
// Which way a place on its axis goes as it opens (home, on the frame; m a radian).
void WayOut(const Gun& gun, float z, float* out);
// The cylinder's axis (x y) and middle with the crane out this far (a crane's alone: a broken barrel's axis isn't along the gun).
void AxisAt(const Gun& gun, float swing, float* xy);
// The speedloader's bone on the gun's frame, its middle on the cylinder's axis at z (the crane out this far).
void LoaderOnAxis(const Gun& gun, float swing, float z, float* out);
// The glove of this side that holds the loader whose bone is at loaderView (the view's space), as the hold has it.
void GloveFor(int side, const float* loaderView, float* glove);
extern const float kHandInGlove[3];  // the hand's middle in the left glove's bind space (shellload's)

}  // namespace cylinder
