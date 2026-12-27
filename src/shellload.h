#pragma once

// A tube shotgun's shells by hand: what the hands do (docs\research\shotgun-shells.md, section 2; the M1014 of Semper Fidelis, measured 2026-11-18 in
// build\survey\M1014_*). The counting is shotgunammo.h's (ammo.cpp runs it on the game's count); this is where the hands are and what they did, pure: no
// game calls and no logs (tools\shellloadtest.cpp runs it on scripted frames). Each frame hands.cpp gives a Frame and turns the Result into the count
// (one ammo::TubeLoadShell for `loaded`, TubePortLoad for `portDrop`, TubeBoltHome for `released` and `tugged`, TubeRack for `racked`), sounds, buzz and
// the drawing.
//   - A shell from the belly, like all the ammo: a fresh squeeze (grip or trigger) of the hand at work inside the belly's egg gives one, if the count
//     says one may be taken (a shell left there, and room for it: the tube, or the open bolt's port). Carried by its base end in the fingertip pinch
//     (shellposes.h). Let go of at the belly it goes back; anywhere else it falls (a loose shell: it costs nothing, it was never counted).
//   - The loading port, under the receiver: the shell's nose brought to its mouth, nose up or forward, goes onto the gun's own path (the game's own
//     reload's: up past the lifter, tilting forward, then along the tube: Gun::keyBase, keyTilt) and from then on moves only as the hand pushes it, the
//     hand riding it; no magnet. Its last centimetre and a half goes by itself (a finish): the latch's click, counted. It goes onto the way up to 3 cm
//     short of the mouth: there it is where the hand has it down the port's line. Pulled back 4.5 cm past the mouth it comes out into the hand, and goes
//     in again only after the hand has taken it 6 cm away. A full tube: it stops at the lifter with a knock and stays in the hand. (That is the M1014's,
//     the first build's. A gun may have a catch of its own, Gun::enterReach: the 870's, after the owner's first try, 2026-12-03, "a little hard getting
//     [the shells] in": the nose within 5 cm of the mouth, the shell turned up to 75 degrees from the way (50 to the side), never from over the receiver; caught at the
//     mouth (or where its nose already is in the port, at most 1 cm up: a push always takes it home; nor from the ejection port's side while that port
//     takes a shell) and pushed on by the hand's way along the port's line from there, whatever its angle in the hand; 2 cm in, it goes home by itself
//     at the game's own pace. Out again 4.5 cm back along the port's line or 6 cm across it. Its 5 cm ball does take a nose beside the receiver's
//     walls, nose down or under the port's front edge.)
//     Both are "shellcatch 0" now. By default every gun with its loading port given (Gun::port: the 870's, the M1014's) has the forgiving catch
//     (Frame::forgiving; the owner, 2026-12-09, "I kind of miss the mark sometimes"): a wider, deeper catch under the opening, drawn onto the way
//     gently, held on through wobbles and small pulls back, a shell let go of at the port sliding in, and never from beside the walls, under the
//     gun, the ejection port's side or through the gun (Gun::Port).
//   - The ejection port, on the gun's right side, only with the bolt held open on an empty chamber: the shell brought to it, nose forward, drops onto
//     the carrier and lies there (counted when the bolt takes it).
//   - The bolt release, the button under the port: a hand arriving on it, or poking it, with the bolt held open sends the bolt home (not for 0.3 s
//     after that hand dropped a shell into the port right above it).
//   - The bolt handle, on the bolt, on the right: taken by a fresh squeeze near its knob and drawn back with the hand. From home, drawn most of its
//     way and let go: racked (what is chambered is thrown out, the next fed). Held open already: a tug and let go sends it home. While it is held back
//     the gun is out of battery (no shot). The hand is drawn on the handle itself, wherever within reach it took it, and goes back with it: a hand
//     fitted on it for either side, over the top or from below as the palm is when it takes it (Gun::handleHand), as on every other gun's lever. A
//     hand where that one is drawn takes it too (its middle lies up to 9 cm from the knob).
//   - Either hand: the hand at work is whichever doesn't hold the gun (Frame::gunHand); the right's hold is the left's flipped. The ports and the
//     button are where they are on the gun for both.
//
// Spaces. Matrices are three rows: rotation | translation. The gun's: its frame bone: x to the gun's left, y up, z to the muzzle, metres. The view's:
// the eye at the origin, x right, y up, z back. The room's: y up. A glove's matrix takes the gloves' bind space into the view's. The shell's is its own
// draw's bone (the M1014's 450 from 13701: Gun::baseOnBone and noseOnBone are its base's and nose's middles there).
namespace shellload {

// A gun's places, on its frame.
struct Gun {
    float baseOnBone[3], noseOnBone[3];  // the shell's base's and nose's middles on the shell's own bone
    // The way in through the loading port, as the game's own reload moves the shell: the base's middle at each key, and how far its nose is tilted up
    // from the gun's z there (degrees, about x). The first: its nose at the mouth. The last: in the tube (drawn no more).
    int keys;
    float keyBase[8][3];
    float keyTilt[8];
    float latch;        // m of the way short of its end at which the latch has it: from there it goes home by itself
    float portBase[3];  // a shell lying in the ejection port on the carrier: its base's middle (its nose along +z)
    float portAt[3];    // where a shell in the hand is brought to for it: between the carrier and the port's opening
    float portReach;    // ... within this of it (the shell's middle), m
    float release[3];   // the bolt release button (releaseReach 0: none, the 870's)
    float releaseReach;
    float handle[3];    // the bolt handle's knob with the bolt home (handleReach 0: none, the 870's: its slide is pump.h's)
    float handleReach;
    float travel;       // the bolt's way back, m
    // The loading port's catch, the gun's own (none: the first build's, the M1014's, bit for bit). With enterReach: the shell's nose within it of the
    // way's first 3 cm goes onto the way, the shell turned at most acos(enterCos) from it there and 50 degrees to the gun's side, the nose never more
    // than 1.5 cm over it; onto the way at the mouth, or up the way only with the nose within 1.5 cm of it there (in the port already) and never within
    // 1 cm of catchAt (never home with no push); with the ejection port taking a shell, never a nose more than 1.2 cm to the gun's right of the mouth's
    // (that port's side); then pushed on by the nose's way along the port's line (the way's first stretch) since, out again 4.5 cm back along that
    // line or 6 cm across it, in again only enterReach + 3 cm from the mouth; pushed catchAt along the way it goes home by itself at `finish`. (Its
    // reach is a ball about the mouth: it does take a nose 2.7 cm beside either wall of the receiver, or 20 to 45 degrees nose down, or under the
    // port's front edge, and pushed 3 cm from there it loads: the forgiving catch's own rules below refuse those, shellloadtest T13b.)
    float enterReach = 0.0f;  // m (0: none of its own)
    float enterCos = 0.0f;
    float catchAt = 0.0f;     // m along the way (0: `latch` short of its end)
    float finish = 0.0f;      // m/s (0: the first build's 0.5)
    // The forgiving catch (Frame::forgiving, weapon.txt shellcatch; the owner, 2026-12-09: "The shotgun needs to be easier to reload. I kind of miss
    // the mark sometimes"): the loading port's opening in the receiver's underside, the receiver's walls, and where it goes home by itself. y 0: none
    // given, the gun's catch as above. Its rules (shellload.cpp, docs\research\r870.md section 10): the nose up to 5 cm under the opening, 3 cm
    // past its sides (outside the walls only 0.5 cm under the underside or more), 1.5 cm past its ends, or up the port within 1.5 cm of the way's own
    // nose at the place for its height (never pulled down onto the way; further up the way than a push needs, never on, but let go of there it slides
    // in); the shell within 75 degrees of the way, 50 to the side, 30 nose down, 10 past upright toward the stock, its base under the underside; drawn
    // onto the way from where the hand has it (never faster than 1 cm and 13 degrees a frame beyond the hand), its own roll kept; pushed on by the
    // hand's middle along the port's line while it keeps within 4 cm of its line up the way; caught 2 cm in (home by itself, counted, the hand free);
    // out only after 6 cm back, 10 cm away, a turn past 90 degrees or the glove drawn 25 cm from the hand, 3 frames; let go of on the way, or where it
    // would go on, it slides in.
    struct Port {
        float x0 = 0.0f, x1 = 0.0f;  // the opening's sides: x from its right edge to its left (the gun's x is to its left)
        float z0 = 0.0f, z1 = 0.0f;  // ... its back and front edges
        float y = 0.0f;              // ... the underside there (the carrier's plate at the mouth)
        float wall = 0.0f;           // the receiver's walls' outer faces: |x|
        float catchAt = 0.0f;        // m up the way: from there home by itself (counted as it's caught) ...
        float finish = 0.0f;         // ... at this pace, m/s
    };
    Port port{};
    // The bolt handle's fitted hands ([the left, the right][over the top, from below]): the gun's frame with the bolt home into the left glove's bind
    // space, and the left glove's fingers (handpose::kBones). The right's: a left hand's on the gun mirrored across its middle, mirrored back (as
    // handmag::Gun::rightLever). Which of the two is the palm's: up as it takes it, from below (the rifles' levers' rule, handmag.cpp). None: a fist
    // where the hand took the knob.
    struct HandleHand {
        const float* hold = nullptr;
        const float (*fingers)[12] = nullptr;
    };
    HandleHand handleHand[2][2] = {};
    // Its own hand on its shell (the 870's, from the game's own reload): the shell's bone in the left glove's bind space, and the glove's bones; the right's
    // is this mirrored. None: SetHold's, moved to its shell's base (the M1014's).
    const float* hold = nullptr;
    const float (*fingers)[12] = nullptr;
    // How far its nose is turned to the gun's left at each key (degrees, about y, after the tilt): the DAO-12's, whose gate takes it in from the right.
    float keyYaw[8] = {};
    // The hand on the way in keeps its own turn about the shell's line, as it came (a shell is round), instead of the fitted hold's: the DAO-12's gate is on
    // the gun's right, where a left hand held as fitted goes through the receiver and one from below doesn't.
    bool keepRoll = false;
};
extern const Gun kM1014;
// The shell's base's middle on its bone in the hold as it was fitted (SetHold: the M1014's shell, shellposes.h). Another gun's shell (the 870's: the same
// mesh 6.7 mm further back on its bone) is held by the same base: its bone in the glove is the hold's moved by the difference.
extern const float kHoldBase[3];

// A gun's own hand on its shell, fitted from its own reload (the 870's: r870rows.h kShellHold, weapon.txt "shell870"), held so instead of that pinch
// (SetOwnHold). On the way up the loading port this hand is drawn where it was measured clear of the gun: its roll about the shell's line the hand's own
// only within rollBy of roll (the game's own hand lies there), and the glove no further up the way than upTo (its fingers would meet the receiver past
// it; the shell goes on by itself), nor back down the port's line than downTo (its thumb would meet the trigger guard; the way lets go of it soon after).
// Pulled onto the way it turns first, where its shell went on, and is then brought up: turning at the port a finger would go through the gun's underside.
// Let go of there, or caught, the shell slides on out of its fingers, the hand on it till it's clear of them, and as long as the player's is pushed on up
// past it, into the gun: then it goes back to that, its fingers opening once it's away from the port.
// Another gun's own hand on this gun's shell (the owner, 2026-12-17: both shotguns' holds on both, shell by shell, "so it doesn't look the same every
// time"; shellmix.h): that hand as it was fitted on its own gun's shell (its fingers, its roll about the shell, how far the shell goes on out of them),
// lined up on this one's by lineUp, moved on it only where it would go into this gun; drawn no further up the way than this gun's catch, as its own row
// is. Measured on this gun. SetOwnHold's other: each new shell taken in it or in the gun's own by turns.
struct OwnHold {
    const Gun* gun;              // whose shell
    const float* shellInGlove;   // the shell's bone in the left glove's bind space (3x4); the right's is its mirror about the shell's own line
    const float (*fingers)[12];  // ... and the left's fingers (handpose::kBones), for either side as Result::fingers
    const float (*loose)[12];    // ... as the shell goes on out of them by itself: a little wider, its rim by them
    float roll[2];               // degrees the hand is rolled about the shell's line from the way's own turn there: the left's, the right's
    float rollBy;                // degrees either side of it
    float upTo;                  // m up the way (its catch, at the least: Gun::Port::catchAt)
    float clear;                 // m further up it: there the shell is out of its fingers, and they may open
    float downTo;                // m back down the port's line from the mouth: no further (pulled back on, the hand goes on alone till the way lets go of it)
    // Another gun's hand: the move that takes a point of this gun's shell (on its bone) to the same point of the shell it was fitted on, the two lined up by
    // their bases' middles and their lines (the meshes' own: the 870's shell is the M1014's 6.69 mm further back on its bone, 0.18 mm higher). 0: its own.
    float lineUp[3] = {};
};

// One hand as hands.cpp has it this frame.
struct HandIn {
    bool tracked = false;                  // its controller this frame (or a test's hand); a number not finite is taken as not
    float glove[12] = {};                  // the glove as its controller holds it: the gloves' bind space into the view's
    float gripRoom[3] = {};                // its controller's grip point in the room: where the belly is measured from, as pouch.cpp does
    float squeeze = 0.0f, trigger = 0.0f;  // its grip and trigger, 0-1: either takes hold
    bool busy = false;                     // holding something else (a front grip, another module's thing): it takes nothing here
    int touches = 0;                       // the glove's points that press the release, the view's space (none: the hand's middle)
    float touch[4][3] = {};
    bool forceBelly = false;               // tests: the belly counted as reached wherever the hand is
};

enum class Take { kYes = 0, kNoShells = 1, kFull = 2 };  // shotgunammo::Take's

struct Frame {
    float dt = 0.0f;
    bool active = false;         // the gun in hand, its shells by hand on. Out of use for under 0.2 s everything is kept; longer, what the hand has falls
    const Gun* gun = nullptr;
    bool gunTracked = true;      // gunPose is this frame's
    float gunPose[12] = {};      // the gun's frame into the view's
    float headPose[12] = {};     // the view's space into the room's
    HandIn hand[2];              // [0] the left, [1] the right
    int gunHand = 1;             // the hand holding the gun (its pistol grip, or its front alone): never the one at work
    float neck[3] = {};          // the body as pouch::BodyFrame places it, in the room
    float yaw = 0.0f;
    bool haveBody = false;
    // The gun as the count has it (ammo.cpp, shotgunammo.h).
    Take take = Take::kYes;      // may a hand take a shell from the belly now
    bool canLoad = false;        // a shell pushed up the tube now would go in (room, and a shell behind it)
    bool tubeFull = false;       // ... the tube is full
    bool portOpen = false;       // a shell laid into the ejection port now would lie there (the bolt held open, or the pump's action open with nothing
                                 // on its carrier; the chamber empty, none there)
    bool locked = false;         // the bolt held open (never the pump's: it has no hold)
    bool gameReload = false;     // the game's own reload is asked for (X held): nothing goes onto the loading path meanwhile
    bool forgiving = true;       // the forgiving catch, for a gun with Gun::port (weapon.txt "shellcatch 0": the catches as before it, bit for bit)
};

// Where a shell is against the loading port, for the log (the forgiving catch's events): on the gun's frame, its nose from the mouth (the nose's place
// at the way's start), from the opening, and its turn; and the first rule that refuses it there ("" when it would go in).
struct Near {
    float fromMouth = 0.0f;                   // m
    float left = 0.0f, up = 0.0f, ahead = 0.0f;  // ... along the gun's x (its left), y and z
    float under = 0.0f;                       // m under the opening's underside (negative: over it)
    float fromOpening = 0.0f;                 // m from the opening (what's over the underside counts by its sides alone)
    float offWay = 0.0f, aside = 0.0f, down = 0.0f;  // degrees: from the way at the mouth, to the gun's side, nose down (0: nose up)
    const char* why = "";
};

struct Result {
    bool active = false;              // the module has the gun's bolt and shells this frame (false: as the game draws them)
    // ---- Drawn ----
    float boltBack = 0.0f;            // the bolt group drawn this far back from home (m): held open, by the handle, or on its way home
    bool lineShell = false;           // a shell on the loading path: its bone on the gun's frame
    float shellOnGun[12] = {};
    bool handShell = false;           // a shell in the hand at work: its bone in the glove (drawn at the glove as finally drawn times this) and in the view
    float shellInGlove[12] = {};
    float shellView[12] = {};
    // ---- The hand at work ----
    int side = 0;
    float gloveOnGun[12] = {};        // its glove on the gun (riding the shell up the port, or on the handle) ...
    float gloveBlend = 0.0f;          // ... blended in by this much from where the hand is
    const float (*fingers)[12] = nullptr;  // the pinch (the left glove's layout, bones 0-22, for either side), in by fingersShare
    float fingersShare = 0.0f;
    const float (*handleFingers)[12] = nullptr;  // ... and the bolt handle's hand's (Gun::handleHand), over those by handleShare ...
    float handleShare = 0.0f, handleThumb = 0.0f;  // ... its thumb by this: let go of, it's kept as it lies there till the glove is off the handle
    bool fist = false;                // on a bolt handle with no hand of its gun's own there: a fist
    bool holding = false;             // the hand at work is busy here
    bool spentSqueeze = false;        // this frame's squeeze was used here
    bool handleHeld = false;          // the handle is held back: out of battery, no shot
    // ---- Events ----
    bool took = false;                // a shell from the belly
    bool putBack = false;             // let go of at the belly: back
    bool letGo = false;               // let go of anywhere else, or lost: it falls (drop*)
    float dropView[12] = {};          // its bone in the view's space as it goes
    float dropVelocityRoom[3] = {};   // its speed then (the room, m/s, at most 3)
    bool dropFromHand = false;        // from the hand (else from the loading port, where it was)
    bool entered = false;             // its nose into the loading port: on the path, pushed by the hand
    bool pulledOut = false;           // pulled back out before the latch (or the tube filled meanwhile)
    bool caught = false;              // past the latch: home by itself
    bool loaded = false;              // home in the tube: ammo::TubeLoadShell
    bool fullKnock = false;           // at the mouth with the tube full: it stops at the lifter
    bool portDrop = false;            // laid into the ejection port: ammo::TubePortLoad
    bool released = false;            // the release pressed with the bolt held open: ammo::TubeBoltHome
    bool handleTaken = false;
    bool handleBelow = false;         // ... from below (the palm up), else over the top
    bool handleLet = false;           // the handle let go of, drawn handlePulled m at its most
    float handlePulled = 0.0f;
    bool racked = false;              // ... from home, far enough: ammo::TubeRack
    bool tugged = false;              // ... held open, tugged: ammo::TubeBoltHome
    // A fresh squeeze at the belly that took nothing (for the log): where the grip point was from the neck (right, up, forward) and why.
    bool squeezed = false;
    float fromNeck[3] = {};
    const char* note = "";
    const char* state = "";
    // ---- The forgiving catch's ----
    bool slideShell = false;          // drawn: a shell going home by itself (let go of at the loading port, or caught): its bone on the gun's frame, in a
    float slideOnGun[12] = {};        // place of its own (another shell may be in the hand or on the way meanwhile); counted already
    // ... for the log (hands.cpp says them)
    bool forgiving = false;           // this frame's shell under the forgiving catch
    bool slidIn = false;              // let go of at the loading port (on the way, or where it would go on): it slides in by itself (loaded now; caught,
                                      // its click, as it passes the catch)
    bool letGoNear = false;           // a shell that falls (letGo) let go of near the port: the hand's nose within kLetGoNear of it
    bool fromWay = false;             // portDrop: brought from the loading port's way to the ejection port (the action open)
    int outWhy = 0;                   // pulledOut: 1 pulled back down the port's line, 2 taken away from the port, 3 turned round, 4 the glove drawn too far
                                      // from the hand (the note's two: 0)
    int tries = 0;                    // times this shell has gone onto the way (entered: 1 the first)
    float sinceTake = 0.0f;           // s since this shell was taken (entered, pulledOut, letGo, slidIn)
    float handSpeed = 0.0f;           // m/s, the hand's, on the gun
    float pullIn = 0.0f;              // entered: s its pull onto the way takes (a gun's own hand's: more by what it's pushed on while it turns)
    const OwnHold* hold = nullptr;    // the hand the shell in it is held in (no shell: the last one's): the gun's own, or by turns the other one
                                      // (SetOwnHold); null: the pinch
    float onWayFor = 0.0f;            // pulledOut, slidIn, letGo off the way: s it was on the way
    float pushed = 0.0f;              // ... m up the way it was (of catchAt)
    float pulledBack = 0.0f;          // ... m the hand's middle came back down the port's line from its furthest push
    float awayFrom = 0.0f;            // ... m the hand-moved nose was from the port
    int outFrames = 0;                // pulledOut: frames past the limit
    float turnedBy = 0.0f;            // pulledOut: degrees the shell was turned from how it went on (or its line from the way's)
    float glue = 0.0f;                // pulledOut, caught: m the glove drawn on the shell was from the hand's middle
    float gap = 0.0f, turn = 0.0f;    // pulledOut, caught, let go of on the way: the glove as drawn from the hand's own (m, degrees), eased back from there
    float grip = 0.0f, trigger = 0.0f;          // letGo, slidIn: the hand's grip and trigger at the let-go ...
    float gripMost = 0.0f, triggerMost = 0.0f;  // ... and their highest over the 0.3 s before
    float gloveStep = 0.0f, gloveStepTurn = 0.0f;  // the glove of the hand at work as drawn moved this much more than the hand this frame (m, degrees)
    Near at;                          // where the shell is (entered, pulledOut, letGo, slidIn)
    bool searching = false;           // a shell kept near the loading port kSearchFor without going on (once an approach): its nearest approach ...
    bool haveNearest = false;         // a shell that falls never having gone on since the take (or its last pull-out): its nearest approach ...
    Near nearest;
    float nearestAgo = 0.0f;          // ... s before
};

Result Update(const Frame& f);
// Nothing in the hands, the bolt as the count has it (a new life, the hands turned on).
void Clear();
// The hand at work is busy with it.
bool Holding();
// The fitted hold (shellposes.h): the shell's bone in the left glove's bind space, and its fingers. Before the first Update.
void SetHold(const float* shellInGlove, const float (*fingers)[12]);
// A gun's own hand on its shell, for that gun alone (null: every gun's shell in the pinch, as without it, bit for bit). Told any time; taken once no
// shell is in the hand and no glove eases off one. What it points at is kept, not copied.
// other (weapon.txt "shellmix", on without its line: shellmix.h): another hand on the same gun's shell, by turns with hold, shell by shell: the first
// shell taken after Clear (or after another gun's) in hold, the next in other, the next in hold again, whichever hand takes it, each kept from its take
// till it's home, dropped or put back. Null (or not for hold's gun): every shell in hold, as before it, bit for bit.
void SetOwnHold(const OwnHold* hold, const OwnHold* other = nullptr);

// The forgiving catch's rule alone (tests, the log): whether a shell whose bone is at shellOnGun (the gun's frame) goes onto the way there by its place
// and turn (not the count, a pull-out's wait or a full tube's knock), and where it is against the port.
bool Catches(const Gun& gun, const float* shellOnGun, bool portOpen, Near* near);

// weapon.txt "shelltest 5" (hands.cpp's scripted left hand with nobody in the headset; tools/shellloadtest.cpp T13o and T14o run this very round): the
// forgiving catch's own 10 s round at c seconds, for a gun with its port given: the shell's bone on the gun, the squeeze, the belly forced. A shell from
// straight under the loading port's opening to 3.5 cm under it, held, wobbled (1.5 cm across and 25 degrees of roll about the hand's middle, 3 Hz), let
// go of there at 5 s (it slides in); a second brought in level from the gun's left to beside the receiver's left wall, held, let go of there at 8.5 s
// (never on: it falls).
void CatchRound(const Gun& gun, float c, float* shellOnGun, float& squeeze, bool& belly);
// A shell brought to the ejection port nose first, as a hand has it clear of the gun: its line turned 45 degrees to the bore, its nose to the gun's left,
// its middle `out` m back along that line from where the port is reached for (Gun::portAt), the hand rolled about it so that its palm is to the gun (the
// same turn for the pinch and for a gun's own hand; measured: docs/research/m1014.md, section 7).
void ShellToPort(const Gun& gun, int side, float out, float* shellOnGun);
// weapon.txt "shelltest 2" (the same scripted hand; shellloadtest's r rows run it for either hand): a shell from the belly round the gun's right side and
// into the ejection port so, at c seconds (to 3.6): taken at 0.5, 16 cm out along its line at 2.0, in along it from there, laid in as the port takes it
// (Gun::portReach, at about 2.7), the hand stopped 3 mm past that and drawn back out along it from 3.1.
void PortRound(const Gun& gun, int side, float c, float* shellOnGun, float& squeeze, bool& belly);

// The shape, for tests and the drawing.
float PathLength(const Gun& gun);
// The shell's bone on the gun's frame u metres along the way in (clamped to it).
void ShellOnPath(const Gun& gun, float u, float* out);
// ... lying in the ejection port.
void ShellInPort(const Gun& gun, float* out);
// The shell so placed turned about its own line by roll (radians, in place); and the turn at which a left hand's shell brings the hand from under the gun
// rather than from its left (a scripted hand's, for Gun::keepRoll).
void RollShell(const Gun& gun, float roll, float* shell);
inline constexpr float kFromUnder = -80.0f * 3.14159265f / 180.0f;
// The glove of this side that holds a shell whose bone is at shellView (the view's space), as the hold has it (for the last gun Update had; the M1014's
// before any). A gun's own hold (SetOwnHold): rolled about the shell's line as the game's own hand is on the way (OwnHold::roll).
void GloveFor(int side, const float* shellView, float* glove);
// The glove of this side on the gun as its own hand on the bolt handle is drawn, the bolt home: over the top, or from below; and its fingers (the left's
// layout). False: the gun has none (Gun::handleHand).
bool HandleGlove(const Gun& gun, int side, bool below, float* gloveOnGun, const float (**fingers)[12] = nullptr);
// freehands.txt "test 20" (freetest.h's kShell and kShellPort; hands.cpp, tools/grasptest.cpp): the glove of this side on the gun holding a shell `along` m
// up its loading port's way (below 0: so far straight under the mouth), or (port) on ShellToPort's line, `along` m out.
bool TestGlove(const Gun& gun, bool port, float along, int side, float* gloveOnGun);
extern const float kHandInGlove[3];  // the hand's middle in the left glove's bind space (pouch.cpp's): the handle is reached for with it
extern const float kPalmInGlove[3];  // the way out of its palm there (pouch.cpp's, handmag.cpp's): from below or over the top

}  // namespace shellload
