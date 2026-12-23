#pragma once
// Every multiplayer gun and sidearm as the real one (#82): its traits for the rules (gunmech.h, #81) and what the hands need (the handle, the
// catch's spot), from the class issues' tables: #73 assault, #74 carbines, #75 LMGs, #76 snipers, #77 shotguns and PDWs, #79 sidearms (each
// row there with its sources: docs/research/weapons-catalog.md 4.2-4.4 for the families). Mapped from the real guns, not yet from the drawn
// models (the class issues' "mapped" status): `checked` false where the class issue's row has a "?", and there the model wins once it is seen.
// Named by the menu's name; the game's blueprint is matched later (the M16A3 draws `M16A4`, the G17C draws `Glock18`: #44). No capacity: the
// game's own count. Tested by tools/gunfactstest.cpp.

#include <string_view>
#include <vector>

#include "gunmech.h"

namespace gunfacts {

enum class Kit { kAssault, kCarbine, kLmg, kSniper, kShotgun, kPdw, kSidearm };

// The handle the support hand works (the class issues' letters a-l).
enum class Handle {
    kRearT,     // (a) the AR's T at the back, still while firing
    kAkRight,   // (c) on the bolt carrier, right side, moves with each shot
    kOpRod,     // (d) the M14's and SVD's, right, moves with each shot, held back on an empty magazine
    kHkNotch,   // (e) front left in a tube, locked back in its notch and slapped down
    kSide,      // (f) a side handle or knob (left or right), still unless `moves`
    kTop,       // (g) on top, under a carry handle or folding (G36, the bullpups' hooks)
    kBelt,      // (h) a belt-fed's: pulled once to cock the open bolt
    kTurnBolt,  // (i)
    kPump,      // (j) the fore-end
    kSlide,     // (k) a pistol's slide
    kDrumKey,   // (l) the DAO-12's winding key
    kNone,      // a revolver's
};

// Where the bolt catch (bolt release) is pressed, if the gun has one.
enum class Catch {
    kNone,           // no hold-open, or no catch: the handle sends the bolt home (`byHandle`)
    kLeft,           // the AR's paddle on the left of the receiver
    kTriggerGuard,   // the G36's lever inside the trigger guard
    kBehindMagwell,  // the bullpups' button behind the magazine (AUG, MTAR-21)
    kTopLeft,        // the SA80's button on top, left
    kUnderPort,      // the M1014's button under the ejection port
    kThumb,          // the MP7's, by the trigger hand's thumb
    kSlideStop,      // a pistol's slide stop
};

struct Gun {
    std::string_view name;
    Kit kit;
    gunmech::Traits traits;  // feed, release, hold-open, open bolt, cycle, (capacity unset: 0), drop-free
    Handle handle;
    bool moves;           // the handle moves with each shot: the hand keeps off it while firing
    bool left;            // the handle (or the bullpup's ejection) on the left
    Catch catchSpot;
    bool byHandle;        // holds open, and only the handle sends the bolt home (SVD, M39 EMR, SKS, QBU-88)
    bool bullpup;
    bool checked;         // no "?" in the class issue's row
    std::string_view note;
};

namespace detail {
using gunmech::Cycle;
using gunmech::Feed;
using gunmech::Release;
constexpr gunmech::Traits T(Feed f, Release r, bool holdOpen, bool dropFree, Cycle c = Cycle::kNone, bool openBolt = false) {
    return {f, r, holdOpen, openBolt, c, 0, dropFree};
}
}  // namespace detail

inline const std::vector<Gun>& All() {
    using namespace detail;
    using K = Kit;
    using H = Handle;
    using C = Catch;
    static const std::vector<Gun> guns = {
        // ---- #73 assault rifles ----
        {"M16A3", K::kAssault, T(Feed::kBox, Release::kButton, true, true), H::kRearT, false, false, C::kLeft, false, false, true, "draws the M16A4 blueprint"},
        {"M416", K::kAssault, T(Feed::kBox, Release::kButton, true, true), H::kRearT, false, false, C::kLeft, false, false, true, "the reference gun"},
        {"AEK-971", K::kAssault, T(Feed::kRock, Release::kPaddle, false, false), H::kAkRight, true, false, C::kNone, false, false, true, ""},
        {"M16A4", K::kAssault, T(Feed::kBox, Release::kButton, true, true), H::kRearT, false, false, C::kLeft, false, false, true, "burst and semi"},
        {"F2000", K::kAssault, T(Feed::kBox, Release::kButton, false, false), H::kSide, false, true, C::kNone, false, true, true,
         "not drop-free; forward ejection"},
        {"AN-94", K::kAssault, T(Feed::kRock, Release::kPaddle, false, false), H::kAkRight, true, false, C::kNone, false, false, true,
         "magazine canted to the right"},
        {"G3A3", K::kAssault, T(Feed::kBox, Release::kButton, false, true), H::kHkNotch, false, true, C::kNone, false, false, true,
         "paddle and button; the HK slap"},
        {"KH2002", K::kAssault, T(Feed::kBox, Release::kButton, false, true), H::kTop, false, false, C::kNone, false, true, true,
         "the hook under the carry handle"},
        {"AK-74M", K::kAssault, T(Feed::kRock, Release::kPaddle, false, false), H::kAkRight, true, false, C::kNone, false, false, true,
         "the selector lever over the handle's path"},
        {"FAMAS", K::kAssault, T(Feed::kBox, Release::kButton, false, true), H::kTop, false, false, C::kNone, false, true, false,
         "the handle inside the carry handle"},
        {"L85A2", K::kAssault, T(Feed::kBox, Release::kButton, true, true), H::kSide, true, false, C::kTopLeft, false, true, false, "right-handed only"},
        {"SCAR-L", K::kAssault, T(Feed::kBox, Release::kButton, true, true), H::kSide, true, true, C::kLeft, false, false, true, ""},
        {"AUG A3", K::kAssault, T(Feed::kBox, Release::kButton, true, true), H::kSide, true, true, C::kBehindMagwell, false, true, false,
         "progressive trigger"},
        // ---- #74 carbines ----
        {"G36C", K::kCarbine, T(Feed::kBox, Release::kPaddle, true, true), H::kTop, false, false, C::kTriggerGuard, false, false, true,
         "rocked a little; the catch in the trigger guard"},
        {"AKS-74u", K::kCarbine, T(Feed::kRock, Release::kPaddle, false, false), H::kAkRight, true, false, C::kNone, false, false, true, ""},
        {"M4A1", K::kCarbine, T(Feed::kBox, Release::kButton, true, true), H::kRearT, false, false, C::kLeft, false, false, true,
         "its empty reload thumbs the catch"},
        {"SG553", K::kCarbine, T(Feed::kBox, Release::kPaddle, true, true), H::kAkRight, true, false, C::kLeft, false, false, true,
         "ambidextrous paddle; the release slapped on the left"},
        {"G53", K::kCarbine, T(Feed::kBox, Release::kButton, false, true), H::kHkNotch, false, true, C::kNone, false, false, true, "the HK slap"},
        {"QBZ-95B", K::kCarbine, T(Feed::kBox, Release::kPaddle, false, true), H::kTop, false, false, C::kNone, false, true, false,
         "the hand reaches into the carry handle"},
        {"ACW-R", K::kCarbine, T(Feed::kBox, Release::kButton, true, true), H::kSide, false, true, C::kLeft, false, false, false, "Magpul ACR"},
        {"MTAR-21", K::kCarbine, T(Feed::kBox, Release::kPaddle, true, true), H::kSide, false, true, C::kBehindMagwell, false, true, true,
         "little room for the support hand"},
        {"SCAR-H", K::kCarbine, T(Feed::kBox, Release::kButton, true, true), H::kSide, true, true, C::kLeft, false, false, true, "20 rounds"},
        {"M4", K::kCarbine, T(Feed::kBox, Release::kButton, true, true), H::kRearT, false, false, C::kLeft, false, false, true, "starts in burst"},
        {"A-91", K::kCarbine, T(Feed::kRock, Release::kPaddle, false, false), H::kSide, false, false, C::kNone, false, true, false,
         "AK-74 magazines behind the grip; forward ejection"},
        // ---- #75 light machine guns ----
        {"M249", K::kLmg, T(Feed::kBelt, Release::kLever, false, true, Cycle::kNone, true), H::kBelt, false, false, C::kNone, false, false, true,
         "200 in multiplayer"},
        {"PKP Pecheneg", K::kLmg, T(Feed::kBelt, Release::kLever, false, true, Cycle::kNone, true), H::kBelt, false, false, C::kNone, false, false,
         true, "fed from the right"},
        {"M240B", K::kLmg, T(Feed::kBelt, Release::kLever, false, true, Cycle::kNone, true), H::kBelt, false, false, C::kNone, false, false, true,
         "fed from the left"},
        {"RPK-74M", K::kLmg, T(Feed::kRock, Release::kPaddle, false, false), H::kAkRight, true, false, C::kNone, false, false, true,
         "closed bolt, 45 rounds"},
        {"M60E4", K::kLmg, T(Feed::kBelt, Release::kLever, false, true, Cycle::kNone, true), H::kBelt, false, false, C::kNone, false, false, false,
         ""},
        {"Type 88 LMG", K::kLmg, T(Feed::kBelt, Release::kLever, false, true, Cycle::kNone, true), H::kBelt, false, false, C::kNone, false, false,
         false, "box below"},
        {"QBB-95", K::kLmg, T(Feed::kDrum, Release::kPaddle, false, true), H::kTop, false, false, C::kNone, false, true, false,
         "a drum, held from below"},
        {"MG36", K::kLmg, T(Feed::kDrum, Release::kPaddle, true, true), H::kTop, false, false, C::kTriggerGuard, false, false, false,
         "the C-Mag held by the middle"},
        {"L86A2", K::kLmg, T(Feed::kBox, Release::kButton, true, true), H::kSide, true, false, C::kTopLeft, false, true, false, "right-handed only"},
        {"LSAT", K::kLmg, T(Feed::kBelt, Release::kLever, false, true, Cycle::kNone, true), H::kBelt, false, false, C::kNone, false, false, false,
         "its handle on the right, as the game's own model has it (lsatrows.h)"},
        {"M27 IAR", K::kLmg, T(Feed::kBox, Release::kButton, true, true), H::kRearT, false, false, C::kLeft, false, false, true, "AR controls"},
        // ---- #76 sniper rifles ----
        {"SVD", K::kSniper, T(Feed::kRock, Release::kPaddle, true, false), H::kOpRod, true, false, C::kNone, true, false, true,
         "held open by the follower, sent home by the handle"},
        {"MK11 Mod 0", K::kSniper, T(Feed::kBox, Release::kButton, true, true), H::kRearT, false, false, C::kLeft, false, false, true, ""},
        {"M40A5", K::kSniper, T(Feed::kBox, Release::kPaddle, false, true, Cycle::kBolt), H::kTurnBolt, false, false, C::kNone, false, false, false,
         "Straight Pull Bolt?"},
        {"QBU-88", K::kSniper, T(Feed::kBox, Release::kPaddle, true, true), H::kSide, true, false, C::kNone, true, true, false,
         "check the handle against the model"},
        {"L96", K::kSniper, T(Feed::kBox, Release::kPaddle, false, true, Cycle::kBolt), H::kTurnBolt, false, false, C::kNone, false, false, false,
         "60-degree lift"},
        {"M417", K::kSniper, T(Feed::kBox, Release::kButton, true, true), H::kRearT, false, false, C::kLeft, false, false, true, "AR-10 controls"},
        {"JNG-90", K::kSniper, T(Feed::kBox, Release::kButton, false, true, Cycle::kBolt), H::kTurnBolt, false, false, C::kNone, false, false, false,
         "release not known"},
        {"SV98", K::kSniper, T(Feed::kBox, Release::kButton, false, true, Cycle::kBolt), H::kTurnBolt, false, false, C::kNone, false, false, false,
         "release not found"},
        {"SKS", K::kSniper, T(Feed::kBox, Release::kPaddle, true, true), H::kSide, true, false, C::kNone, true, false, false,
         "BF3's has a detachable box"},
        {"M98B", K::kSniper, T(Feed::kBox, Release::kPaddle, false, true, Cycle::kBolt), H::kTurnBolt, false, false, C::kNone, false, false, false, ""},
        {"M39 EMR", K::kSniper, T(Feed::kRock, Release::kPaddle, true, false), H::kOpRod, true, false, C::kNone, true, false, true,
         "the op-rod moves with each shot"},
        // ---- #77 shotguns and PDWs ----
        {"M1014", K::kShotgun, T(Feed::kTube, Release::kLever, true, true), H::kSide, true, false, C::kUnderPort, false, false, true,
         "an empty gun loaded through the port"},
        {"Saiga 12K", K::kShotgun, T(Feed::kRock, Release::kPaddle, false, false), H::kAkRight, true, false, C::kNone, false, false, true, ""},
        {"870MCS", K::kShotgun, T(Feed::kTube, Release::kLever, false, true, Cycle::kPump), H::kPump, false, false, C::kNone, false, false, false,
         "no hold-open (the real 870: the action closes on an empty tube; #77's \"pump stays back\" is the game's animation, to see); "
         "the slide release behind the trigger guard"},
        {"DAO-12", K::kShotgun, T(Feed::kCylinder, Release::kLever, false, true, Cycle::kDoubleAction), H::kDrumKey, false, false, C::kNone, false,
         false, true, "shell by shell through a gate: gunmech's cylinder takes a speedloader"},
        {"USAS-12", K::kShotgun, T(Feed::kBox, Release::kButton, false, true), H::kSide, false, true, C::kNone, false, false, false,
         "hold-open to check"},
        {"MK3A1", K::kShotgun, T(Feed::kDrum, Release::kPaddle, false, true), H::kSide, false, false, C::kNone, false, true, false,
         "its front grip slid forward lets the drum go; once more chambers (mk3a1rows.h)"},
        {"SPAS-12", K::kShotgun, T(Feed::kTube, Release::kLever, false, true, Cycle::kPump), H::kPump, false, false, C::kNone, false, false, false,
         "pump in BF3?"},
        {"UMP-45", K::kPdw, T(Feed::kBox, Release::kPaddle, true, true), H::kHkNotch, false, true, C::kLeft, false, false, true,
         "the real UMP locks back on empty, released by the lever on the left; the game also locks the handle in its notch"},
        {"PP-2000", K::kPdw, T(Feed::kBox, Release::kButton, false, true), H::kTop, true, false, C::kNone, false, false, false, "magazine in the grip"},
        {"PDW-R", K::kPdw, T(Feed::kBox, Release::kButton, false, true), H::kSide, false, false, C::kNone, false, true, true, ""},
        {"P90", K::kPdw, T(Feed::kTop, Release::kPull, false, false), H::kSide, false, false, C::kNone, false, true, true,
         "the rounds turn 90 degrees"},
        {"MP7", K::kPdw, T(Feed::kBox, Release::kPaddle, true, true), H::kRearT, false, false, C::kThumb, false, false, false,
         "magazine in the grip"},
        {"AS VAL", K::kPdw, T(Feed::kRock, Release::kPaddle, false, false), H::kAkRight, true, false, C::kNone, false, false, true,
         "no barrel attachments"},
        {"PP-19", K::kPdw, T(Feed::kRock, Release::kPaddle, false, false), H::kAkRight, true, false, C::kNone, false, false, false,
         "helical magazine under the handguard: hooked at the front, latched at the rear (rocked in like an AK's)"},
        {"M5K", K::kPdw, T(Feed::kBox, Release::kButton, false, true), H::kHkNotch, false, true, C::kNone, false, false, false, "no stock"},
        // ---- #79 sidearms ----
        {"M1911", K::kSidearm, T(Feed::kBox, Release::kButton, true, true), H::kSlide, false, false, C::kSlideStop, false, false, true, "7+1"},
        {"M9", K::kSidearm, T(Feed::kBox, Release::kButton, true, true), H::kSlide, false, false, C::kSlideStop, false, false, true, "decocker"},
        {"G17C", K::kSidearm, T(Feed::kBox, Release::kButton, true, true), H::kSlide, false, false, C::kSlideStop, false, false, true,
         "draws the Glock18 blueprint"},
        {"MP443", K::kSidearm, T(Feed::kBox, Release::kButton, true, true), H::kSlide, false, false, C::kSlideStop, false, false, false, "17+1"},
        {"G18", K::kSidearm, T(Feed::kBox, Release::kButton, true, true), H::kSlide, false, false, C::kSlideStop, false, false, true, "full auto"},
        {".44 Magnum", K::kSidearm, T(Feed::kCylinder, Release::kLever, false, true, Cycle::kDoubleAction), H::kNone, false, false, C::kNone, false,
         false, false, "swing-out cylinder, ejector rod"},
        {"93R", K::kSidearm, T(Feed::kBox, Release::kButton, true, true), H::kSlide, false, false, C::kSlideStop, false, false, true,
         "3-round burst; folding front grip"},
        {"MP412 Rex", K::kSidearm, T(Feed::kCylinder, Release::kLever, false, true, Cycle::kDoubleAction), H::kNone, false, false, C::kNone, false,
         false, false, "top-break: the extractor throws all six"},
    };
    return guns;
}

// The traits gunmech takes for the gun: its row's, with no catch to press where the handle alone sends the bolt home.
inline gunmech::Traits TraitsOf(const Gun& g) {
    gunmech::Traits t = g.traits;
    t.boltCatch = !g.byHandle;
    t.hammerSpur = g.handle != Handle::kDrumKey;  // the DAO-12: double action only (#84)
    return t;
}

// The gun by its menu name; nullptr for none.
inline const Gun* Find(std::string_view name) {
    for (const Gun& g : All())
        if (g.name == name)
            return &g;
    return nullptr;
}

}  // namespace gunfacts
