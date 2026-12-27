#pragma once

namespace leverhook {
struct Hooks;  // (leverhook.h: a side knob hooked by the index finger)
}

#include "magpick.h"
#include "turnbolt.h"
#include <cmath>

namespace handmag {

// The guns with no magazine button: a paddle behind the well (the AK family, the SVD, the SKS, the G3, the SG553, the AS Val...; the user,
// 2026-11-05: "any gun that doesn't have an eject button... needs to have the magazine of the gun removed by hand"). X does nothing to them. Two ways:
//   - Casual: "the player can grab the magazine in the gun and pull it out". A fresh squeeze of the left grip with the hand on the seated magazine takes it; it rocks forward about its
//     front hook as the hand pulls it down and comes free in the hand. Let go of, it falls, or goes back if let go at the shoulder.
//   - Afghan: "grabbing a magazine and flicking out the magazine that's inserted already into the gun". A fresh magazine taken over the left shoulder with the old one still in, its front corner
//     knocked into the old one's back as the hand sweeps forward: the old one flies off forward, tumbling (the AN-94's own reload, measured: docs/research), and the fresh one goes in. The magazines have to
//     touch and it takes force (the user, 2026-11-05: "I want those magazines to touch", "more force into it"): gently, the old one gives a little and the fresh one stops against it.
// A magazine with the well empty goes home by itself as soon as it's near, whichever way it comes, gun up at the eye or not (the user, 2026-11-05: "a lot more magnetic and snappier", and for reloading while
// aiming: "I clip through. So try to make that magnetic as well").
// The side lever (the user's video, 2026-11-05: "either like this or like this", a fist reaching over the top with the back of the hand showing, or from below with the fingers showing):
// the left trigger or grip near its knob closes the fist on it, with the wrist as the real hand has it, so either grip is simply how the hand comes in; or, for a lever that hardly stands off the gun, the hand as the game's
// own reload has it on the lever (leverHold). Back with the hand, let go, it springs home and chambers a round if the magazine has any.
// Everything here is taken and held by either the left grip or the left trigger (the user, 2026-11-05: "embed both").
// Either hand (the owner, 2026-11-19, the M249 held by its front with the left and the right on its lever: "that needs to be a basic mechanic where you can
// hold a gun by any barrel ... and still pull whatever lever with whichever hand"): the module serves one hand at a time, the hand at work (Frame::side,
// hands.cpp's: the hand not holding the gun, by its pistol grip or its front alone), the hand it has something of kept until it's done (BusySide). The
// right glove's bind space is the left's mirror image across x = 0, so the right's hand's middle, palm, fist and pinch are the left's x negated, and its
// holds the left's fitted tables mirrored about the part's own middle (a magazine's is the gun's; a box off it, its own); a lever off the gun's middle (the
// AK's, the M240's and M249's on its right, the G3's and UMP-45's on its left) is taken by the right by tables of its own (rightLever, sidelever.h: the
// left's reach it from the gun's other side), on a gun with none yet as a fist with the real wrist, a handle on the middle (the M16's, the M4's, the Mk11's
// T) by the left's table mirrored, or by its own where the gun has one (the MP7's T; the G36C's, folded out to the right's side); a box off the middle taken on
// the gun by the right is held as the hand took it. Side 0 with no palm given is the left exactly as before, bit for bit. (The review of fc010e2: a
// grip's squeeze is the front's by the hand's middle or by its palm, Frame::palm, either hand; the right's place on a belt fed gun's lid is over its
// handle, so there the lid yields to the handle as each is held, the fist on the knob; Claims gives the claiming part's distance, for the regrip's
// nearest-wins.)
// Pure: no game calls and no logs, as pouch.cpp. hands.cpp tells the game.

// A belt fed gun (the M240; the user, 2026-11-05: "Open up the flap, take out the box, and then insert a new box... I don't want a bullet rail. I need to drag that bullet rail into its position. And then when it's there, close the
// flap, and then bolt"): its lid up by the hand on its back end; its box out by the hand, with the lid up; a new box goes home by itself near its seat, its belt hanging out of it; the belt taken by the hand and
// brought to the feed, which takes it near there; the lid shut by the hand; then the lever. As the game's own reload has them (docs/research/other-guns.md).
struct BeltGun {
    float lidHinge[2];   // y, z on the frame: the lid turns about x through here
    float lidOpen;       // radians all the way up
    float lidGrab[3];    // where the hand takes it, with it shut
    const float* lidHold;  // the hand on it (tools/magfit.cpp), as a lever's
    const float (*lidFingers)[12];
    // The belt's five bones on the frame, hanging out of a new box and lying in the feed, as the game has them (src/magposes/m240_belt.h). In the hand, between the thumb and the pointer ("I want him actually holding the bullet rail"),
    // its end is where the hand has it and the rest a curve from there back to the box.
    const float (*hanging)[12];
    const float (*laid)[12];
    float pinch[3];        // what the hand holds, in the gloves' bind space
    const float (*pinchFingers)[12];
    float feed[3];         // the belt's end lying in the feed, on the frame
    float anchor[3];       // where it comes out of the box: the belt in the hand bows out to this side of the gun
    float pieces[5][4];    // each piece of it in its own bone's space: x, y of its end nearer the feed, x, y of its end nearer the box
    float pieceZ;          // the middle of its rounds along z, in those spaces
    // Where weapon.txt "heldtest 7"'s scripted hand pinches it, hanging out of a new box, on the frame (the M240's as filmed); none: its first piece's
    // free end as it hangs (HangingTip).
    float testTip[3] = {};
    // What rides its lid (lidride.h: a draw of its own the game skins to the lid's bone, a sight on the cover's rail) turned up with it as the hand lifts
    // it (skin.cpp DrawHeldPart): the M249's. Not the M240's yet: as it was approved, bit for bit, until a film shows its riders (its recordings have
    // draws with its lid's bone among theirs: tools/m249test.cpp w6).
    bool carries = false;
    // A sight on the cover's own mount, which rides it as its own bone does (lidride::OnMount, with carries): that bone's place in the cover's bone,
    // its axes the cover's (the bridge M249's ACOG, measured 2026-11-19: m249rows::kSightMount). None: only a draw skinned to the cover's very bone.
    const float* mount = nullptr;
    // Its belt's bones numbered from the box: bone 4 the piece in the feed, bone 0 the one into the box (the PKP's, fed from the gun's right). Every table
    // here is by the belt draw's bones as ever (hanging, laid, pieces); only which of them is the free end and which goes into the box turns round
    // (BeltOrder). None: bone 0 in the feed (the M240's and the M249's, bit for bit as before).
    bool reversed = false;
    // How far along its lid from lidGrab the fitted hand goes with the real one (metres): as far as its fingers were fitted to it (the PKP's widens from there on to
    // the feed's cover, the little finger in it). A hand further along still takes the lid within the usual reach of there. 0: to just short of its hinge (the
    // M240's and the M249's, bit for bit as before).
    float lidSlideMost = 0.0f;
    // How many pieces its belt draw has: the M240's, the M249's and the PKP's five; the M60E4's four (m60rows.h: its belt 2832/0 has bones 0 to 3). The
    // tables keep five rows each; past this many they're never read (BeltInHand, NearBelt, BeltOrder).
    int pieceCount = 5;
};
// The belt's piece counted from its free end (0: the one in the feed, the one the hand pinches; 4: the one into the box) that a bone of its draw is, and
// the bone a piece is (the same turn both ways).
inline int BeltOrder(const BeltGun& b, int index) {
    return b.reversed ? b.pieceCount - 1 - index : index;
}
// The belt's free end hanging out of a new box, on the frame: its free end's piece's end nearer the feed, as hanging has it.
inline void HangingTip(const BeltGun& b, float* out) {
    const int tip = BeltOrder(b, 0);
    const float p[3] = {b.pieces[tip][0], b.pieces[tip][1], b.pieceZ};
    const float* m = b.hanging[tip];
    for (int i = 0; i < 3; ++i)
        out[i] = m[i * 4] * p[0] + m[i * 4 + 1] * p[1] + m[i * 4 + 2] * p[2] + m[i * 4 + 3];
}

// A box that comes off and goes on the way its own reload moves it (the M249's pouch, the review of 2026-11-18: its own reload slides it 8 cm to the
// gun's left with under 1 cm of drop, then takes it left and down; a fresh one comes back in from the left at the seat's height, turned 5.5 degrees
// about the gun's length, and settles). The owner's rule: the game's own animation first. Rows (src/magposes/<gun>_way.h, tools/boxway.cpp from the
// gun's own empty reload): {how far along, then the box on the gun's frame from its seat (3x4)}.
//   off: from the seat (the first row), by metres its grab point has come along the way: the hand's pull is followed along it (the nearest point of the
//        way to how far the hand has come since it took the box, looked for from where the box is, the box going along it no faster than the hand moves:
//        never leaping to another part of it), the box drawn there, and free once it's come `free` along; the hand 8 cm off the way first (straight down,
//        or steeply down) leaves it in, whatever the pull. The rows go on past `free` as the game's own way goes on (left and down), never past the last.
//   on: from where a fresh one starts in (by its seat, at its height, turned as the game's comes in) to the seat (the last row), by seconds of the
//        game's own. The magnet takes a fresh one whose top comes near where it is in the first row, and brings it there, then home along the rest.
// None (the M240's, every other gun's): off straight down or rocked off a hook, home up into the well, as before.
struct BoxWay {
    const float (*off)[13];
    int offCount;
    float free;
    const float (*on)[13];
    int onCount;
};

// A hand on a lever: the left glove's, from the gun's frame with the lever at rest to the gloves' bind space, and the glove's bones (the left's layout).
constexpr int kBoltTurned = 8;  // (Gun::boltTurned)
struct LeverHand {
    const float* hold = nullptr;
    const float (*fingers)[12] = nullptr;
};

// In the gun's frame bone's space (x left, y up, z to the muzzle), with its magazine seated.
struct Gun {
    float top[3];        // the seated magazine's top middle
    float grab[3];       // its middle: where the hand takes it
    float paddle[3];     // the release behind the well
    float hook[3];       // its front hook, the top's front corner: what it rocks about, and what touches an old one
    float mouth;         // the top's place along the well's line (y, from home) at the receiver's underside
    float lever[3];      // the side lever's knob
    float leverTravel;   // as far back as it goes
    float rockIn;        // radians it's turned, bottom forward, as it comes into the well
    float handOffset[3]; // the magazine's place from the M416's where the hand holds it (pouch.cpp's hold), for a gun not fitted yet
    // The hand fitted round this gun's own magazine (magposes.h, tools/magfit.cpp): the magazine in the glove, from the gun's frame with it seated to the gloves' bind space, and the glove's bones.
    const float* hold = nullptr;
    const float (*fingers)[12] = nullptr;
    // A magazine button (the M16, the M4, the KH2002...): X drops the magazine, as the M416's; the hand can take it too, straight down the well (the user, 2026-11-05: "let's also implement being able to take out the
    // magazine with our hand"); a fresh one can't knock it out. A fresh one still comes from over the left shoulder, and the lever is its charging handle.
    bool button = false;
    // Nothing a fresh one could knock out (the M240's box).
    bool noKnock = false;
    // The seated magazine's back edge, for a gun that can have it knocked out: {y, z} on the frame at its top, its middle, its bottom.
    float back[3][2] = {};
    // The hand on the side lever as the game's own reload has it (tools/magfit.cpp): from the gun's frame with the lever at rest to the gloves' bind space, and the glove's bones. Null: a fist with the real wrist.
    const float* leverHold = nullptr;
    const float (*leverFingers)[12] = nullptr;
    // A bolt that locks back on an empty magazine, as the M416's (the M16, the M4): the glove on the release on the receiver's left side, or the handle, sends it home (hands.cpp, reload.cpp's Slapped).
    bool boltCatch = false;
    float release[3] = {};
    // A handle that swings out to be drawn (the G3's, far forward on its left): this many radians about the gun's y, through this place (x, z on the frame), then back along the gun; the hand's table is on it swung out.
    // That's the left hand's way. One that lies folded on the gun's middle (the G36C's, whose real one folds out to either side) swings out to the side of
    // the hand that takes it: for the right the other way, the mirror image (SwingSide). One with its hinge on the gun's side (the G3's) has one way out.
    float leverSwing = 0.0f;
    float leverPivot[2] = {};
    // A lever the game doesn't move as the gun fires (the RPK's: the user, 2026-11-05: "I didn't see the lever like open and close"): this far back and home with each shot.
    float kickLever = 0.0f;
    const BeltGun* belt = nullptr;
    // The hand on the lever from below, fitted (tools/magfit.cpp "under"), a fist round it with the palm up: the user, 2026-11-05: "let's have an under and over lever pull"; which, by which way the palm faces as it's taken. Null: leverHold whichever way; with no
    // leverHold either, a fist with the real wrist, which is both already.
    const float* leverUnderHold = nullptr;
    const float (*leverUnderFingers)[12] = nullptr;
    // A magazine with no button in a deep, straight well (the UMP-45's; its own reload draws it straight down 22 cm): the hand slides it down the well until its top is out of it (mouth), as a
    // button gun's goes by hand, not rocked off a hook. X still does nothing: there's no button to press.
    bool straight = false;
    // A handle that's turned up into a notch at the back of its travel and stays there, the bolt held open, until it's knocked down (the UMP-45's, the HK way: its own empty reload draws it back
    // 8.3 cm, turns it 52 degrees up and leaves it there while the magazine is changed, then knocks it down): this many radians about the gun's z, through this place (x, y on the frame); in the
    // notch it rests this far back. By hand: drawn back most of the way and the hand lifted, it goes into the notch and out of the hand; a hand coming down on it there, or taking it again, knocks
    // it out and the bolt goes home. Let go of without the lift it springs home, as any lever. 0: no notch.
    float leverNotch = 0.0f;
    float leverNotchAxis[2] = {};
    float leverNotchBack = 0.0f;
    // A box off and on along its own reload's way (BoxWay above). None: as every gun before it.
    const BoxWay* way = nullptr;
    // A wide box taken anywhere along it (the M249's pouch, 19 cm across the gun; the review of 2026-11-18: "a hand on the middle or right of the pouch
    // gets nothing"): the hand's middle measured from the nearest point of the line from grab, along the gun's x, to grabTo (its far end), not from grab
    // alone. Taken within kGrabReach of grab, the hand goes on the box as the table holds it there (the game's own place on it); further along, it's held
    // where the hand took it, as the hand is (the glove carried with it along its way, in the hand after as it was taken: the second review of 2026-11-18,
    // the glove had been drawn on the game's own place 20 to 30 cm from the real hand). The pull is the hand's own move from where it took it. By its far
    // end, under a side lever's knob, the nearer of the two is taken, the box only by a hand below its top whose palm isn't up as a hand going for the
    // lever from under it has it.
    bool wide = false;
    float grabTo = 0.0f;
    // A raked well (a pistol's grip: the M1911's, 16 degrees, its magazine's top forward of its bottom): this many radians about the frame's x from the
    // frame to the well's own frame, whose y is the well's line. Every place above (top, grab, paddle, hook, lever, release, back) is then on the well's
    // frame, and the module works on it as on any straight well: hands.cpp gives it the gun's pose turned so (WellPose) and turns what it gives back
    // (FrameFromWell, RockOnFrame, OnFrame). The lever is drawn along the well's z, this much off the frame's: a pull straight back reaches its travel
    // cos(wellTurn) as far (0.96 on the M1911). 0: the frame's y, every gun before it, bit for bit.
    float wellTurn = 0.0f;
    // A slide held open on its stop with the gun run dry (a pistol's: boltCatch): the lever drawn this far back while dry, as the game shows it. 0: none
    // (the rifles: their bolt isn't the lever).
    float leverLock = 0.0f;
    // A magazine taken seated by its floorplate (a pistol's: the grip round all of it but the floorplate, the M1911's 1.4 cm): the hand drawn so (from the
    // frame to the bind space, as hold; on a raked well's frame turned as hold is) with these fingers while the magazine slides down the well, then, its
    // top out, eased over kPinchHandover onto the carry (hold and fingers) as the magazine eases into the hand. Null: the carry from the take on.
    const float* seatedHold = nullptr;
    // Its magazine inside the pistol grip but for its floorplate, held by that plate as the carry (the MP7's, #117): only taken from below the plate, as
    // a pistol's (OnMagazine), since its take sits at the grip's foot where the other hand wraps the grip in a two-handed hold.
    bool inGrip = false;
    const float (*seatedFingers)[12] = nullptr;
    // A fresh one pushed in as a pistol's is (the campaign's train M9's, pistolmag.cpp): caught, the hand drawn on it goes over from the carry to the
    // flat base (the floorplate on the palm, the fingers up the grip) as it glides onto the well's line, turning about the floorplate's middle (base,
    // on the well's frame as top), then over the last of its way home onto the push (the palm centred under it). Each from the frame to the bind space,
    // as hold, with its fingers. Null: the carry the whole way, as every gun before it.
    const float* flatHold = nullptr;
    const float (*flatFingers)[12] = nullptr;
    const float* pushHold = nullptr;
    const float (*pushFingers)[12] = nullptr;
    float base[3] = {};
    // The magazine standing on the palm by its floor plate (the owner, 2026-12-09 evening: "the bottom of the magazine is on his palm ... using the
    // palm of his hand as like a stabilizer"; a second grip beside hold): the plate on the palm's middle, the palm under it facing up the magazine's
    // axis, the thumb up its left side and the fingers up its right round its lower part, the forearm from behind and below (tools/magfit.cpp "base",
    // src/magposes/<gun>_base.h): from the gun's frame with it seated to the gloves' bind space, and the glove's bones. With the base grip on
    // (SetBaseGrip: weapon.txt "magbase 1"; off without the line again since 0.1.23, on by default in 0.1.22) a fresh one from the belly is held so, and the seated one
    // so when the hand closes on it turned as this grip has it (its palm's way and its heading, BaseShare) under its plate (BaseTakes). Null: none, hold
    // alone as before, whether the grip is on or off.
    const float* baseHold = nullptr;
    const float (*baseFingers)[12] = nullptr;
    // The floor plate's middle on the frame with the magazine seated (the fit's, k<Gun>BasePlate beside the tables). Null: the seated one is never
    // taken by its base (a fresh one still is).
    const float* basePlate = nullptr;
    // A bullpup's (the L85A2's, 2026-12-20): its magazine behind the pistol grip, the handguard 27 cm ahead of it. A hand taking the seated one may be this
    // far forward of its middle below the well, where every other gun's handguard starts at kGrabForward (4.5 cm): its own reload's hand closes round the
    // magazine from in front, its middle 6.1 cm ahead of it. 0: kGrabForward, every gun before it.
    float grabForward = 0.0f;
    // A magazine its own reload's hand pinches by its base, the palm up (the PDW-R's and the PP-2000's, 2026-12-23: 0.95 and 0.93 up, the hand's middle
    // 1.8 cm under grab): a palm-up hand takes it from this far under grab, where every other gun's must be kGrabLow (2.5 cm) under it, or it's taken as
    // on its way to the front grip and its own fitted hand never took it. 0: kGrabLow, every gun before it.
    float grabLow = 0.0f;
    // A long magazine (an Extended Mag, #78): its foot this much lower than the one grab was measured on. A hand that much further down is on it too. 0: every
    // other gun's reach.
    float longer = 0.0f;
    // A magazine taken close under its handle (the PP-19's: its reload's hand, palm up under the tube, is 10 cm from the knob on the receiver's side, and the
    // handle is asked first): a hand below the magazine's top takes the nearer of the two. false: the handle first, every gun before it.
    bool nearer = false;
    // A front grip that is the handle, slid FORWARD (the MK3A1's; its own reload): leverTravel is forward, lever the hand's place on it at rest. The trigger
    // alone takes it, a squeeze there being the front hold. Slid out with nothing to chamber (Frame::slideDrops) it lets the drum go (Result::slideDrop) and
    // stays out, the gun not firing, till a drum is in: then it goes home by itself. Slid with a fresh drum in and the chamber empty it chambers a round, as
    // any handle, as it's let go of.
    bool foreslide = false;
    // A fitted hand over a side handle and none from under it (leverUnderHold null): taken with the palm up it's a fist with the real wrist, not the fitted
    // hand turned over from where the real one is.
    bool leverUnderFist = false;
    // A gun whose own reload never draws its handle (the MP7's: its empty reload, recorded 2026-12-12, puts the fresh one in and fires, no handle and no
    // release): run dry, a fresh one home by hand chambers a round (hands.cpp's seat), no lever wanted; its handle still chambers if it's drawn.
    bool seatChambers = false;
    // A magazine only its button lets out (the train's M9, trainpistol.h: X): the seated one is never taken by the hand.
    bool buttonOnly = false;
    // The hand that brings a fresh magazine home, where it isn't the one that carries it (the M9's: the index up its front would go into the grip): from
    // hold and fingers to these on its way to the mouth, these all the way in (Result::home). Null: hold and fingers all the way, every other gun.
    const float* homeHold = nullptr;
    const float (*homeFingers)[12] = nullptr;
    // A slide its stop holds this far back on an empty magazine (the M9's): a hand taking it run dry has it from there. 0: every other gun.
    float slideLock = 0.0f;
    // The right hand's own on the lever, [0] over the top, [1] from below (by the way its palm faces as it's taken, as leverUnderHold): each the left hand
    // that is its mirror image, on this gun mirrored across its middle (LeverHoldFor mirrors it back), fitted with the right glove itself, whose mesh isn't
    // the left's mirrored (the levers off the gun's middle: sidelever.h). [1] none: [0] whichever way; [0] none: the left's mirrored on a handle on the
    // gun's middle, a fist with its real wrist on one off it.
    LeverHand rightLever[2] = {};
    // A side knob hooked by the index finger, over the top or from below by how the hand comes in (leverhook.h; the SCAR-H's, src/scarhhook.h: the owner,
    // 2026-12-09, "over or underhand depending on how it's being pulled ... the fist level feels a bit awkward and sometimes hovers over the lever"),
    // with weapon.txt "scarhhook 1" (SetHooks): a fresh squeeze with a hook's crook near its place on the knob, turned no more than kTakeCap past its box,
    // takes that hook (the hand drawn on it, its fingers the hook's table, the knob drawn with the real crook); one the lever's own reach
    // alone takes, the nearer hook too (hookLoose), never the fist. Off: exactly as before. Never with leverSwing or leverNotch (a straight handle).
    const leverhook::Hooks* leverHooks = nullptr;
    // Its other fitted holds on its magazine, one of them on in hold's and fingers' place while weapon.txt says so (magpick.h; the F2000's by its base,
    // f2000base.h). None: hold alone.
    const magpick::Pick* picks = nullptr;
    int pickCount = 0;
    // The fingers while the magazine is clear of the gun, where the ones it goes in with (fingers) stand off it for the gun's sake (magclose.h: the MP7's): fingers within
    // carryOpen of its seat (m), these from carryShut on. Null: fingers all the way.
    const float (*carryFingers)[12] = nullptr;
    float carryOpen = 0.0f, carryShut = 0.0f;
    // The seated magazine is taken where hold has the hand, too (holdtake.h: a hand round its front edge). False: about grab alone.
    bool takeByHold = false;
    // A turn bolt in the lever's place (the M40A5, the SV-98, the M98B: turnbolt.h, whose module this one runs): turned up, drawn back, pushed home and
    // turned down by the hand, staying where it's let go of. lever is its knob home and turned down, leverTravel its whole way back, leverNotchAxis the
    // bore's line it turns about (leverNotch 0: that notch isn't this). leverHold, leverUnderHold and rightLever[0] are the hands on it turned down;
    // boltTurned ([0] the left's over the top, [1] the right's, kept as rightLever's, [2] the left's from under) the same hands with it turned up by an
    // eighth of its way, two, to all of it (kBoltTurned of them), still home: a knob turning in the fingers. Null: no bolt, every other gun as ever.
    const turnbolt::Gun* bolt = nullptr;
    const LeverHand* boltTurned[3] = {};
};

// A bolt catch with a release to slap (the M4's, the M27's ...): its place set. The SVD's catch has none (svdrows.h, 2026-12-20): its bolt held open on
// an empty magazine goes home only by its handle drawn and let go, as the real one's.
constexpr bool HasRelease(const Gun& gun) { return gun.boltCatch && (gun.release[0] != 0.0f || gun.release[1] != 0.0f || gun.release[2] != 0.0f); }
// A row with its right hands on its lever (skin.cpp's positional rows, as WithBase).
constexpr Gun WithRight(Gun gun, const LeverHand (&hands)[2]) {
    gun.rightLever[0] = hands[0];
    gun.rightLever[1] = hands[1];
    return gun;
}
// A row with its base grip (skin.cpp's positional rows: the row as it was, these three added).
constexpr Gun WithBase(Gun gun, const float* hold, const float (*fingers)[12], const float* plate) {
    gun.baseHold = hold;
    gun.baseFingers = fingers;
    gun.basePlate = plate;
    return gun;
}

// The well's frame from the frame (both 3x4 rows: rotation | translation, into the view's space): the frame turned wellTurn about its x.
inline void WellPose(const Gun& gun, const float* framePose, float* out) {
    for (int i = 0; i < 12; ++i)
        out[i] = framePose[i];
    if (gun.wellTurn == 0.0f)
        return;
    const float c = std::cos(gun.wellTurn), s = std::sin(gun.wellTurn);
    for (int r = 0; r < 3; ++r) {  // columns y and z turned: y' = c y + s z, z' = -s y + c z
        const float y = framePose[r * 4 + 1], z = framePose[r * 4 + 2];
        out[r * 4 + 1] = c * y + s * z;
        out[r * 4 + 2] = -s * y + c * z;
    }
}
// Back: where the frame would be for this pose of the well's frame (a magazine's pose with it seated).
inline void FrameFromWell(const Gun& gun, const float* wellPose, float* out) {
    Gun back = gun;
    back.wellTurn = -gun.wellTurn;
    WellPose(back, wellPose, out);
}
// A point on the well's frame onto the frame.
inline void OnFrame(const Gun& gun, const float* inWell, float* out) {
    const float c = std::cos(gun.wellTurn), s = std::sin(gun.wellTurn);
    out[0] = inWell[0];
    out[1] = gun.wellTurn == 0.0f ? inWell[1] : c * inWell[1] - s * inWell[2];
    out[2] = gun.wellTurn == 0.0f ? inWell[2] : s * inWell[1] + c * inWell[2];
}
// A move of the magazine from its seat on the well's frame (Result::oldRock) as the same move on the frame: turn * rock * turn back.
inline void RockOnFrame(const Gun& gun, const float* rock, float* out) {
    for (int i = 0; i < 12; ++i)
        out[i] = rock[i];
    if (gun.wellTurn == 0.0f)
        return;
    const float c = std::cos(gun.wellTurn), s = std::sin(gun.wellTurn);
    const float t[9] = {1, 0, 0, 0, c, -s, 0, s, c};  // the well's axes on the frame (columns)
    float a[12];
    for (int r = 0; r < 3; ++r)  // t * rock
        for (int k = 0; k < 4; ++k)
            a[r * 4 + k] = t[r * 3] * rock[k] + t[r * 3 + 1] * rock[4 + k] + t[r * 3 + 2] * rock[8 + k];
    for (int r = 0; r < 3; ++r)  // ... * t transposed (the translation column stays)
        for (int k = 0; k < 3; ++k)
            out[r * 4 + k] = a[r * 4] * t[k * 3] + a[r * 4 + 1] * t[k * 3 + 1] + a[r * 4 + 2] * t[k * 3 + 2];
    for (int r = 0; r < 3; ++r)
        out[r * 4 + 3] = a[r * 4 + 3];
}

struct Frame {
    float dt = 0.0f;
    const Gun* gun = nullptr;  // such a gun in hand
    bool gunTracked = true;    // gunPose is this frame's
    float gunPose[12] = {};    // the gun's frame bone into the view's space
    // Whose hand everything below is (0 the left, as before; 1 the right): the hand at work. Fed the other side while the last one has something of the
    // gun's, that is let go of as when the gun leaves the hands (its events that hand's: Result::side), and the new one's grip and trigger count once
    // they've been under 0.4.
    int side = 0;
    bool left = false;         // that hand this frame (the name from when only the left was fed)
    float glove[12] = {};      // its glove as its controller holds it (that glove's bind space into the view's: the right's is the left's mirror image)
    float gripRoom[3] = {};    // its grip point in the room: the hand's speed
    float squeeze = 0.0f, trigger = 0.0f;  // its grip and trigger, 0-1: either takes hold
    float frontGrip[3] = {};   // where that hand holds this gun at its front, on its frame: a squeeze nearer that than the lever is the front grip's
    // That hand's palm as the front grip's own take measures it (hands.cpp's LauncherSupport: the glove's palm point, g_leftAnchor, the right's x negated;
    // the view's space). With it a grip's squeeze is the front's when the palm or the hand's middle is nearer the front's place (frontGrip: where the game's
    // own hand has its middle there) than the hand's middle is to the lever or the lid, however the hand came onto the front (the review of fc010e2: a
    // right hand on the UMP-45's front with its palm on the game's place had its middle 8.8 cm up the gun's left side, nearer the handle, which it took,
    // and the gun fell as the left let go). None: the hand's middle alone, as before. Also the point a seated magazine pulled out by its base eases into
    // the hand about, as the glove eases off it (the review of 46d93e4; none: g_leftAnchor as shipped, the right's x negated).
    bool havePalm = false;
    float palm[3] = {};
    bool shoulder = false;     // a fresh squeeze of that hand reached the ammunition's zone (pouch::Result::reached)
    bool atShoulder = false;   // the hand where a let go puts a magazine back
    bool wellEmpty = false;    // its magazine is out
    bool spare = false;        // rounds left for another
    bool dry = false;          // run dry, its slide on its stop (only a gun with Gun::slideLock asks)
    bool outEmpty = false;     // the one last pulled out had no rounds in it: it isn't taken home before it has been well away (emptymag.h)
    bool handFree = true;      // not on the front grip, not lining the glove up
    // Free hands: the gun has left the hands (loose has it, or it flies into a hand from the ground): a magazine in the hand is let go of (it falls, or
    // goes back at the shoulder), never cancelled; the seated one, the lever, the lid and the belt stay on the gun as they are.
    bool dropHeld = false;
    bool slideDrops = false;  // Gun::foreslide: sliding it out now lets the drum go (one is in, and no round of it waits to be chambered)
    bool fullStroke = false;  // together mode (#72): a lever chambers only near the end of its travel (kFullStroke), as the real bolt has to clear the magazine
    float leverRest = 0.0f;   // ... how far back it's held open now (Gun::leverLock while run dry), 0 home: the hand's pull is counted from there
    // weapon.txt "tosscatch 1": the gun is in neither hand (gunTracked false) and the magazine stays in this one, or is caught by it (pouch.h's Frame::carried).
    bool carried = false;
    int boltRounds = -1;       // a turn bolt's gun: the rounds in its seated magazine (-1 none seated)
};

// As much of its travel as a lever with Frame::fullStroke has to come back to: short of it, it rides home and feeds nothing (as far as a notch asks). One
// held open on its stop (Frame::leverRest) is most of the way there or past it (the SVD's 0.835, the pistols' about 0.9): what's left of the way, and at least
// kOffStop, takes it off the stop.
constexpr float kFullStroke = 0.85f, kOffStop = 0.01f;
inline float FullPull(float travel, float rest) {
    const float left = travel * kFullStroke - rest;
    return rest > 0.0f && left < kOffStop ? kOffStop : left;
}

struct Result {
    int side = 0;               // whose hand the glove, fingers, fist, holding and events are (Frame::side; the last hand's on the frame it's let go of)
    bool mag = false;           // a magazine to draw: magPose, where the gun's frame would be with it seated
    float magPose[12] = {};
    bool hideSeated = false;    // the gun's own not drawn: the hand is rocking it out
    float glove[12] = {};       // that side's glove on the magazine or the lever ...
    float gloveBlend = 0.0f;    // ... blended in by this much from where the hand is
    float home = 0.0f;          // going home by itself: how far the hand is over to Gun::homeHold and homeFingers (0 to 1; 0 a gun with none)
    float carry = 0.0f;         // how far its fingers are over to Gun::carryFingers (0 to 1, by how far it is from its seat: magclose.h; 0 a gun with none)
    bool holding = false;       // a magazine in the hand: busy
    bool fist = false;          // the fingers closed on the lever
    const float (*leverFingers)[12] = nullptr;  // ... these: the hand as the game has it on the lever (the left glove's layout, for either side)
    float leverBack = 0.0f;     // how far back the lever is drawn (m)
    float leverSwing = 0.0f;    // how far a handle that swings out is swung out (radians, about the gun's y: past 0 the gun's own way, under it the right hand's: SwingSide)
    bool spentSqueeze = false;  // this squeeze is used: not the front grip's as well
    bool oldRocked = false;     // the seated one gives a little under a fresh one: drawn at oldRock from its seat, in the gun's space
    float oldRock[12] = {};
    // Events this frame.
    bool took = false;        // a fresh magazine from over the shoulder
    bool grabbed = false;     // the seated one taken hold of
    bool toGrip = false;      // ... and the hand went on to the gun instead: the squeeze is the front grip's after all
    bool pulledOut = false;   // ... and pulled free: it's in the hand, the gun is told
    bool touched = false;     // a fresh one against the old one, too gently to knock it out: at hitSpeed
    bool flicked = false;     // knocked out by the fresh one, at hitSpeed: it flies at flickVelocity (the view's space)
    float hitSpeed = 0.0f;    // m/s along the gun
    float flickVelocity[3] = {};
    bool caught = false;      // near the well with it empty: on its way home by itself
    bool stays = false;       // ... an empty one just pulled out would have gone so: it stays in the hand (emptymag.h; said once for each)
    bool seated = false;      // home: the game is told
    bool letGo = false;       // let go of: it falls from where it was drawn last ...
    float dropVelocity[3] = {};  // ... at the hand's speed then (the room, m/s, at most 3)
    bool putBack = false;     // let go of at the shoulder
    bool cancelled = false;   // gone without a fall (the gun went, the hand was lost a second, another went in)
    bool slideDrop = false;   // Gun::foreslide: slid out, the drum let go of: it falls
    bool slideHome = false;   // ... and home again, a drum in
    bool leverTaken = false;  // the fist closed on the lever
    bool leverMoving = false; // ... it's come back far enough to be heard
    bool charged = false;     // ... drawn far enough and let go: a round chambered
    float leverPulled = 0.0f; // with leverLet: how far it was drawn
    bool leverLet = false;    // let go of
    // A handle with a notch (Gun::leverNotch).
    float leverNotch = 0.0f;  // how far it's turned up into it (radians)
    bool leverHeld = false;   // it rests in its notch: the bolt held open, nothing fires
    bool notched = false;     // it's gone into its notch (and out of the hand)
    bool knocked = false;     // it's been knocked down out of it: the bolt goes home, a round chambered if the magazine has any
    const char* note = "";    // why a squeeze took nothing
    // A fresh squeeze near the seated magazine left for the front grip: where the hand was from its middle, and how far up the palm faced (for tuning).
    bool leftForGrip = false;
    float squeezeFrom[3] = {};
    float palmUp = 0.0f;
    bool lidFirst = false;      // ... and it would have taken a belt fed gun's box: only the shut lid kept it in
    // A belt fed gun.
    float lid = 0.0f;           // how far up its lid is (radians)
    bool beltDrawn = false;     // its belt's not lying as the game has it: these, on the frame
    float beltBones[5][12] = {};
    bool beltReady = true;      // it can feed: the belt laid, the lid shut, a box in
    bool lidTaken = false;      // the hand on the lid
    bool lidUp = false;         // it's reached the top
    bool lidShut = false;       // it's come down
    bool beltTaken = false;     // the hand on the belt
    bool beltLaid = false;      // in the feed
    bool beltLet = false;       // let go of before it's in
    // The base grip (Gun::baseHold): the magazine in this hand is held by its base, from its take until it's home, let go of or gone (every took,
    // grabbed and holding frame of it; the fingers are Gun::baseFingers then). baseShare: at the take of the seated one, how near the hand was turned to
    // the base grip's turn (BaseShare: 1 its palm and its heading as the base grip's, 0 its palm as the middle grip's faces or its forearm from the
    // muzzle's side; with the hand under the plate the split chooses); -1 a fresh one from the belly, a gun with no base grip to measure, or one whose
    // seated magazine is never taken by its base (BaseOnPull false). The take's measures beside it, for the log (-1 where baseShare is): how far the
    // palm faced off the base grip's and the heading was off its (degrees), and how far the hand's middle was from where the base grip has it (metres).
    bool byBase = false;
    float baseShare = 0.0f;
    float basePalmOff = -1.0f;
    float baseHeadingOff = -1.0f;
    float baseApart = -1.0f;
    // A knob hooked by the index finger (Gun::leverHooks, hooks on).
    int leverHook = 0;            // the hook the hand is on (leverhook::Kind: 1 over the top, 2 from below; 0 none: the fist or the table): with leverTaken
                                  // the one taken, while held, at the let-go the one let go of, and while the glove's held slid off the post after it
    bool hookMissed = false;      // with a fresh squeeze: a hook was in reach but turned more than leverhook::kTakeCap past its box, and nothing took it
    bool hookLoose = false;       // with leverTaken: the hook given a hand in the lever's own reach only (further off or more turned than the hook's own)
    float hookOff = 0.0f;         // ... the hook taken (or missed): its real crook's distance from its place on the knob (m)
    float hookAt[3] = {};         // ... that on the gun's frame (the real crook less its place: x the gun's left, y up, z to the muzzle)
    float hookTurn = 0.0f;        // ... the turn left over past its box (degrees)
    float hookOtherOff = -1.0f;   // ... the other hook's the same (-1: this hand hasn't that hook)
    float hookOtherTurn = -1.0f;
    float hookAngles[3] = {};     // the drawn turn about the knob this frame (roll, tilt, yaw: degrees, in its box)
    // With leverLet from a hook: over the hold, each turn's least and most drawn (roll, tilt, yaw), the most turn left over past the box (degrees), the
    // real crook's farthest from the drawn one (m), the frames the drawn turn was at an edge of its box, and the frames held.
    float hookSpan[3][2] = {};
    float hookWorst = 0.0f;
    float hookFar = 0.0f;
    int hookEdge = 0;
    int hookFrames = 0;
    // A turn bolt's (Gun::bolt): the bolt now and what it did this frame (leverBack and leverNotch are where to draw it). Its take and let go are here
    // and in leverTaken; leverLet and charged stay false.
    turnbolt::Result bolt;
};

Result Update(const Frame& f);

// The gun's own fitted fingers a hand is drawn with (hands.cpp's, the left's and the right's each its own; tools/leverfingerstest.cpp runs it): the
// table they're eased onto (the left glove's layout, as Result::leverFingers) and how far, 0 the hand's own fingers, 1 the table's.
struct FittedFingers {
    const float (*table)[12] = nullptr;
    float share = 0.0f;
};
// Each frame after Update, for each hand. r: this frame's Result; mine: it's this hand's (Result::side); magazine: the gun's fitted magazine table
// (Gun::fingers; null, none); other: another module's table this hand is on this frame (the left's on the Stinger's aerial, flap.h's; null, none). At once
// onto the magazine's as it's taken or the seated one grabbed (or the hand closing goes through it), eased onto it while it's held, and onto the
// lever's, the lid's or the belt's pinch while the hand is on them; eased out from the table it was on once it's let go of. The magazine's is the hand's
// table only while that hand has the magazine (the review of 84654d7: a lever let go of had its fingers eased out from the magazine's, a tip moving up
// to 12 cm in the let-go's one frame, 6 from the lever's own, for either hand on a lever it has a table for; the lid and the belt's pinch alike; and
// the other hand's magazine had taken this hand's table too).
inline void EaseFingers(FittedFingers& h, const Result& r, bool mine, const float (*magazine)[12], const float (*other)[12]) {
    if (mine && magazine && (r.took || r.grabbed || r.holding))
        h.table = magazine;
    if (mine && r.leverFingers)
        h.table = r.leverFingers;
    if (other)
        h.table = other;
    h.share = mine && magazine && (r.took || r.grabbed)
                  ? 1.0f
                  : h.share + (((mine && magazine && r.holding) || (mine && r.leverFingers) || other ? 1.0f : 0.0f) - h.share) * 0.35f;
}

// A fresh squeeze of this glove (side's) now would be this gun's (its seated magazine, its lever over or under, its lid, its belt), as Update would take
// it: the regrip leaves it alone (FreeHands' claim). The module at work with the other hand: none of this one's. Pure: nothing changes. palm: the caller's
// palm point on the glove (the front grip's measure, as Update's Frame::palm, when Update was last given one). apart (given): how far the part that claims
// it is from the hand, as Update measures it (the hand's middle from the lever's knob, the lid, the seated magazine, the handle in its notch; the belt's
// pinch from the belt; 0 for a hand the module already has something in), for the regrip's nearest-wins (grasp.h's HandIn::claimFrom: a hand nearer
// its own pistol grip than that regrips instead; the review of fc010e2).
bool Claims(const Gun& gun, const float* gunPose, const float* glove, const float* palm, int side = 0, float* apart = nullptr);
// How near this glove (side's) is to what a fresh pull of its trigger would take of this gun now, as Update measures and reaches it: its handle (or the
// handle in its notch), its seated magazine, its lid, its belt; the nearest. 1e9: a pull would take nothing. Pure (lighthands.inl: whose a pull is).
float TriggerNear(const Gun& gun, const float* gunPose, const float* glove, int side);
// A magazine is in the hand, on its way into the well, or being rocked out.
// A handle's knob as it rests in its notch, on the frame (Gun::leverNotch; swung out as well, a handle that swings).
void NotchKnob(const Gun& gun, float* knob);

bool Holding();
bool BeltHeld();  // its belt between a hand's thumb and finger, or on its way into the feed from it
// The hand the module has something of the gun's in (a magazine, the seated one, the lever, the lid, the belt): 0, 1; -1 none. hands.cpp feeds it that hand
// until it's done.
int BusySide();
// Gone without a fall.
void Clear();
// A belt fed gun as it's left by the game's own reload or at a new life: the belt laid, the lid shut. A handle in its notch likewise: home.
void BeltReset();
// The magazine in the left glove (pouch.cpp's, moved by the gun's handOffset): from the gun's frame with it seated to the gloves' bind space. Side 1: in the
// right glove, the left's mirrored about the magazine's own middle (MirrorHold). base: by its base (Gun::baseHold) where the gun has one.
void HoldFor(const Gun& gun, float* hold, int side = 0, bool base = false);
// Where that side's glove is to hold a magazine at magPose (tests).
void GloveFor(const Gun& gun, const float* magPose, float* glove, int side = 0, bool base = false);
// weapon.txt "magbase" (off without the line again since 0.1.23, the owner 2026-12-11: "it needs more work", for the polishing stage; on by default
// in 0.1.22 only; "magbase 1" on; skin.cpp's read sets it at the first frame, off here till then): a fresh magazine from the belly held standing on the palm by its floor plate,
// the seated one so when the hand closes on it turned as that grip has it, under its plate, and by its middle otherwise (split: BaseShare at or past
// which the turn is the base grip's; 0.5: the palm about 56 degrees off the base grip's, the heading about 81). Off: held only the old way, bit for bit.
// Only a gun with a base table (Gun::baseHold) is ever held so: every other one, on or off, as before. Read at a take; a magazine already in the hand
// keeps its grip.
void SetBaseGrip(bool on, float split = 0.5f);
bool BaseGripOn();
float BaseGripSplit();
// The magazine in the hand (or on its way home from it, or being drawn off the gun by it) is held by its base (tests, the scripted hand of heldtest).
bool BaseHeld();
// A fresh one from the belly would be held by its base now: the switch on and the gun with a base table (not a box: wide, with a way, or a belt).
bool BaseFromBelly(const Gun& gun);
// The seated one may be taken by its base on this gun now (the owner's rule, 2026-12-09: the grip as it was is kept; the review of int-1209):
// BaseFromBelly, a floor plate, and the two grips told apart by the hand's turn, a hand turned as the middle grip was fitted getting the middle grip
// (its share, BaseShare's measure of the left's fitted middle hold, under one half, the split as shipped). True on every gun with the grip as fitted
// (the middle grip's palm on the magazine's side, the base grip's under its plate: the share 0); false, the seated one taken by its middle wherever
// the hand closes, exactly as with magbase 0 (BaseShare -1, BaseTakes false), for a table fitted otherwise. The same for either hand. Pure.
bool BaseOnPull(const Gun& gun);
// How near a glove (side's) is turned to the base grip's turn on the seated magazine, for the split: the lesser of two shares, the way its palm faces
// against the way the base grip's palm faces (up the magazine's axis: 1 within 30 degrees of it, 0 at 75 or more off it, between by the cosine;
// handmag.cpp's kBaseTurnLeast and kBaseTurnMost), and its heading, its turn about the palm's normal (the way the forearm comes from) against the base
// grip's (1 within 60 degrees, 0 at 100 or more: kBaseHeadingLeast and kBaseHeadingMost; the review of 46d93e4, a palm up under the plate had been
// taken by its base at any heading, the forearm from the muzzle's side too). -1: nothing to measure (magbase off, no base tables or no plate) or never
// by its base on this gun (BaseOnPull false). Pure.
float BaseShare(const Gun& gun, const float* gunInverse, const float* glove, int side = 0);
// The base grip's take of the seated magazine (besides the middle grip's, OnMagazine, as before; and before it: a take this says yes to is by its
// base): only on a gun where BaseOnPull, the hand turned as the base grip has it (share, BaseShare, at or past the split, and above 0 whatever the
// split) and its middle (onGun, on the gun's frame) within 6 cm of where the base grip has it, under the floor plate (handmag.cpp's kBaseReach).
// apart: how far it is from there. Pure.
bool BaseTakes(const Gun& gun, const float* onGun, float share, int side, float* apart = nullptr);
// A hold of the left glove's (a part's frame to its bind space) as the right glove's mirror image, mirrored about the part's own middle, x = middle on the
// part's frame: S hold Mc (S = diag(-1, 1, 1), Mc the frame's mirror across x = middle); middle 0: S hold S, elements 1, 2, 3, 4 and 8 negated (pouch.cpp's).
void MirrorHold(const float* hold, float middle, float* out);
// The x on the gun's frame a part of it is mirrored about for the right hand: the seated magazine's (or box's) own middle (grab's, a wide box's half way to
// grabTo); and whether that's off the gun's middle (a box hung on its side: the M240's).
float PartMiddle(const Gun& gun);
bool OffMiddle(float middle);
// Which way a handle that swings out (Gun::leverSwing) goes for that side's hand: 1 the gun's own way, the left hand's; -1 the mirror image, for the right
// on a handle folded on the gun's middle (the G36C's). 1 for the right on a handle off it (the G3's: its hinge is on the gun's side, and the right's own
// table is round it there), and on a gun whose handle doesn't swing.
float SwingSide(const Gun& gun, int side);
// The side's own table on the lever (over, or from below when under and the gun has one), and its fingers: the left's as fitted; the right's its own
// (rightLever) mirrored where the gun has one, else the left's
// mirrored for a lever on the gun's middle; none (a fist with the real wrist) for the right on a lever off it. mirrored: room for the right's table.
// A fitted table's hold (Gun::seatedHold, flatHold, pushHold) as HoldFor's: turned onto a raked well's frame, the right's mirrored.
void TableHoldFor(const Gun& gun, const float* table, float* hold, int side);
const float* LeverHoldFor(const Gun& gun, int side, bool under, float* mirrored, const float (**fingers)[12]);
// The point a fist closes round, in that side's glove's bind space (a knob taken with no table goes there): the film rounds' places (freeplaces.cpp).
void FistPoint(int side, float* out);
// weapon.txt, to tune them with the user in the headset: how fast a fresh one has to hit the old one to knock it out (m/s along the gun), how near the well a magazine goes home by itself (m, its top from the well's
// mouth), how long it takes (s).
void SetKnockSpeed(float metresPerSecond);
void SetMagnetReach(float metres);
void SetFlyTime(float seconds);
// weapon.txt "scarhhook": a knob's hooks (Gun::leverHooks) taken, or not: the fist, as before (at start: leverhook::kOnByDefault).
void SetHooks(bool on);
bool HooksOn();

}
