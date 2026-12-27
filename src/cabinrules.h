#pragma once

// What happens in the tank's cabin (docs/research/tank-cabin.md): out of the sight's full view and in again by both grips on the monitor, the seat, the hands
// on the two sticks, the sticks' lean by the thumbsticks or by the hands' own motion, the toy dinosaur. Pure: no game, no Direct3D, no headset; cabinrun.cpp
// feeds it once a frame. Offline test: cabinrulestest.

#include "cabinplaces.h"
#include "cabinspace.h"
#include "cabintypes.h"

namespace cabinrules {

enum class Show : int {
    kFull = 0,   // the sight's full view, as without the cabin: nothing of the cabin is drawn
    kSliding,    // between the two, held by both grips or gliding to one end
    kSeat,       // in the seat
};

struct Controller {
    bool tracked = false;
    cabin::Pose grip;                    // OpenXR's grip pose, ROOM SPACE
    float squeeze = 0.0f, trigger = 0.0f;  // 0..1
    float stickX = 0.0f, stickY = 0.0f;  // the thumbstick, right and up positive
    bool thumb = false;                  // the thumb lies on the stick or a button (a controller that can't tell: true while the stick is moved)
};

struct In {
    double seconds = 0.0;
    float step = 0.0f;                   // since the last frame, seconds
    // He sits at the tank's sight and the level is being played (no scene, no menu, no load, the headset worn). False: the full view, everything let go, but
    // where he was is kept, for a menu or a pause. (A scene, a load, the seat left, killed: the caller calls Fresh, and he begins in the full view.)
    bool driving = false;
    bool ready = false;                  // the cabin can be drawn
    bool recentred = false;              // the room was recentred since the last frame
    bool motion = false;                 // VR SETTINGS, TANK CONTROLS: by motion
    int glide = 0;                       // 1: to the seat, 2: to the full view, by itself in 1.5 s, no hands needed (a test's word); 0: nothing. Begins as it changes
    cabin::Pose head;                    // the middle between the eyes, ROOM SPACE
    Controller hand[2];
    const cabinspace::Space* space = nullptr;  // the steel; null: none known, nothing stops anything
};

struct Buzz {
    float strength = 0.0f, seconds = 0.0f;
};

struct Out {
    Show show = Show::kFull;
    cabin::Pose cabinFromRoom;           // a room place into the cabin's space (never turned)
    float follow = 1.0f;                 // 1: the game's camera turns and moves with the head as in the full view; 0: straight ahead along the sight
    // Filled here: flat, over, shownRight, shownUp, stick, pulled, toy, toyShown, hand, head, dim. The rest (eye, outside, blip, ...) is the caller's.
    cabin::Frame frame;
    bool ownsGrips = false;              // the grips do something in here: nothing else of the mod's may take them
    // What the tank gets: x right, y ahead, -1..1; the triggers 0..1 (0 while that hand holds the monitor or the toy).
    float drive[2] = {}, turn[2] = {};
    float fire = 0.0f, zoom = 0.0f;
    Buzz buzz[2];
    const char* say = nullptr;           // a line for the log, once, as something changes
};

// ---- What is kept from frame to frame: plain data, set whole by Fresh, nobody else's business.

// Where something was over the last moments, for how fast it goes.
struct Trail {
    static constexpr int kMost = 32;
    double when[kMost] = {};
    cabin::Pose at[kMost];
    int count = 0, last = -1;
};

// One hand.
struct Palm {
    // The controller as last read whole (a dropout or broken numbers: what was known before).
    cabin::Pose room;
    bool known = false;                  // it has been seen since Fresh
    bool seen = false, seenBefore = false;  // in this frame, in the one before
    cabin::V3 moved;                     // since the frame before (nothing where the tracking leapt)
    float unseen = 1.0e6f;               // seconds since it was last seen
    float broken = 0.0f;                 // seconds its numbers have been broken
    float squeeze = 0.0f, trigger = 0.0f, stickX = 0.0f, stickY = 0.0f;
    bool thumb = false;
    Trail trail;                         // in the room
    float pace = 0.0f;                   // metres a second
    float still = 0.0f, quiet = 0.0f;    // seconds it has hardly moved, and moved slowly
    // Its grip.
    bool read = false;                   // read once: what's closed from the first is no closing
    bool closed = false;
    float held = 0.0f, slack = 0.0f;     // seconds closed, and nearly open
    bool fresh = false;                  // closed just now and nothing taken with it yet
    bool beside = false;                 // ... beside the face, and there since
    bool used = false;                   // the cabin's own till it opens
    bool triggerWaits = false;           // its trigger counts again once let go
    // What it does.
    cabin::Hold hold = cabin::Hold::kStick;
    cabin::V3 offset;                    // the monitor: the hand from its handle as it took it
    bool busy = false;                   // beside the toy or the handle
    cabin::V3 rest;                      // where it lies in his lap, room space
    bool rests = false;                  // ... known
    // How it is drawn, cabin space.
    bool drawn = false;
    cabin::Pose shown, from;             // as last drawn, and as it was drawn when the hold changed
    float way = 1.0f, lasts = 0.15f;     // how far it is from there to the new hold, and the seconds that takes
    cabin::V3 turn;                      // ... and the turn between the two, the way round it began with
    cabin::Hold fingers = cabin::Hold::kStick;  // the hold the fingers are still in or already in
    float closing = 1.0f;                // ... and how far
    cabinspace::Ball ball;               // the free hand against the steel
    float stuck = 0.0f;                  // seconds it has been held back
    // Its stick.
    bool steers = false;                 // by the hand's own motion
    cabin::Pose steersFrom;              // the controller as its grip closed
    float lean[2] = {};                  // radians, right and away
};

// The toy.
struct Toy {
    enum class Is : int { kHome = 0, kHeld, kLoose, kLying, kAway } is = Is::kHome;  // kAway: out of sight, on its way back to its plate
    cabin::Pose at = cabinplaces::kToyHome;
    int by = 0;                          // the hand that holds it
    cabin::Pose taken;                   // its place in the palm as it was taken
    float held = 0.0f, lasts = 0.15f;    // seconds since, and the seconds from there into its own place in the hand
    cabin::Pose before;                  // where it stood till then
    Is was = Is::kHome;
    cabinspace::Ball ball;               // its middle against the steel while it is held
    Trail trail;                         // of its middle, cabin space
    cabin::V3 speed, spin;               // loose: of its middle, metres and radians a second
    float still = 0.0f, loose = 0.0f, lost = 0.0f;  // seconds
    cabin::Pose mark;                    // where it was so long ago
    float marked = 0.0f;
    bool hidden = false;                 // lying where he can't see it
};

struct State {
    double clock = 0.0;                  // the steps taken, summed
    cabin::Pose head;                    // as last read whole
    bool headKnown = false;
    bool roomMoved = false;              // a recentring not taken in yet
    Palm palm[2];
    Toy toy;

    Show show = Show::kFull;
    // The slide. cabin place = room place + shift + give.
    cabin::V3 shift;                     // the slide's and the recentring's
    cabin::V3 give, giving;              // what the steel at his head has moved the cabin, and how fast that is coming back, metres a second
    cabin::V3 lent;                      // the part of shift that was give as the slide began, taken out along its way (sideways and up)
    cabin::V3 eye;                       // the eyes' middle, the last free place
    float speed = 0.0f;                  // of shift.z, metres a second
    float seat = 0.0f;                   // shift.z in the seat
    float rim = 0.0f;                    // ... as far out as the hands may take it: the seat, or where the steel had him as they took hold
    float pulled = 0.0f;                 // shift.z as the hands have it, before the soft end and the smoothing
    float tug = 0.0f;                    // metres they have come nearer to him since they were last furthest off
    float steered = 0.0f;                // shift.z as the way sideways goes by it (its trembling left out)
    bool held = false;                   // both hands have the monitor
    bool been = false;                   // ... and he has been away from the glass
    bool fromFace = false;               // ... and took it in the full view, the hands beside the face: their way back there is the slide's own
    int home = 0;                        // held, but the last third goes by itself: 1 to the seat, -1 to the full view
    int going = 1;                       // which way the hands go, 1 out, -1 in, and where they turned to it, and the furthest they have been on it (pulled)
    float turned = 0.0f, furthest = 0.0f;
    float pace = 0.0f;                   // how fast, metres a second, out positive, over a tenth of a second
    int to = 0;                          // let go: where he glides, 1 the seat, -1 the full view
    bool seated = false;                 // he has reached the seat on this way
    bool ends = false;                   // at the end of the way in: his eyes over to the glass, if they are beside it
    cabin::V3 aside;                     // ... how fast that goes, metres a second
    float waits = 0.0f;                  // ... and for how many seconds
    int glideWas = 0, led = 0;           // In::glide, and the way it leads
    float ledFrom = 0.0f, ledFor = 0.0f;
    float follow = 1.0f, dim = 0.0f;

    bool resting = false;                // not driving, or nothing to draw
    bool sat = false;                    // ... and he was in the seat before that
    const char* say[4] = {};             // lines not said yet
};

State& Fresh(State& s);
void Step(State& s, const In& in, Out& out);

// A stick's frame as it leans: its foot, and one turn about the level axis across the lean (right, away: Frame::stick, radians).
cabin::Pose StickFrame(int side, const float lean[2]);

}  // namespace cabinrules
