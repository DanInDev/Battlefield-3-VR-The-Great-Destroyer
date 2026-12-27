#pragma once
// Untracked hands hidden: a hand whose controller isn't tracked isn't drawn, nor the gun it holds, nor what's in it; only what's drawn changes.
// Pure, header only: hands.cpp fills In each frame from what it has worked out already, tools/unseentest.cpp runs it on made-up frames.
// The grace is the controllers' own: input.cpp holds a controller that stops reading at its last pose for half a second, and tracked stays
// true through it, so a blink never hides a hand; the frame it reads again the hand is drawn again.
// On without a line since 2026-12-23 (kOnByDefault); weapon.txt "unseenhands 0" turns it off. For the stand-in's films alone (nobody in the headset): "unseenhands 2"
// has the left hand's controller lost, 3 the right's, 4 both, the rest as 1.
// The other things a hand can hold go by their own rules, the word on or off: a grenade, a claymore, C4, its clacker and the carried mortar are drawn only on a
// glove that's drawn (skin.cpp M67PartsNow, DrawCharge; m224hold::Carrier), so they go with the hidden hand; a grenade is back at the chest 0.25 s after its
// hand is lost (grenade.h lostMost: before the hand is hidden), a charge or the clacker after 1.5 s (chargerules.h kUnseenMost), nothing thrown or used up.
// Known: with the session not focused (SteamVR's dashboard up) input.cpp has no hands at all, with no half second first, so both hands and the gun go at
// once and come back at once: a player in the dashboard has the runtime's own hands there, so it's left so.

#include <atomic>

namespace unseen {

constexpr bool kOnByDefault = true;
inline std::atomic<int> g_mode{kOnByDefault ? 1 : 0};
inline void SetMode(int mode) { g_mode.store(mode < 0 || mode > 4 ? 0 : mode, std::memory_order_relaxed); }
inline int Mode() { return g_mode.load(std::memory_order_relaxed); }
// The word has this hand's controller lost (2 to 4): only ever with the stand-in's hands (the caller asks that too).
inline bool FilmLost(int side) {
    const int mode = Mode();
    return mode == 4 || (mode == 2 && side == 0) || (mode == 3 && side == 1);
}

struct In {
    bool on = true;                 // the word
    bool tracked[2] = {};           // its own controller's pose this frame (the input's half-second hold of a short loss included): 0 the left, 1 the right
    bool test[2] = {};              // a test drives it (freehands.txt's rounds, heldtest, rockettest, the Stinger's heldtest 8, pouch.txt's test, arms.txt's tests)
    // Kept as the game's own, today's drawing (both hands):
    bool scripted = false;          // a cutscene, a scripted moment, a QTE
    bool seated = false;            // the car ride's seated rifle
    bool gameReload = false;        // the game's own reload animation playing
    bool trainPistol = false;       // The Great Destroyer's train pistol and bare arms
    bool gameHolds = false;         // weapon.txt "launcherhands 0" with a launcher-pose gun in hand: held as the game holds it
    bool modGun = false;            // a gun the mod knows is in hand (none: the knife, a grenade, nothing)
    int holder = -1;                // the hand the gun in hand is held by (0, 1), -1 none: lying, flying from the ground, let go, or no pose of the mod's for it
    bool gunTracked = false;        // its pose this frame came from a hand: never hidden then
};

struct Out {
    bool hidden[2] = {};            // that hand drawn nowhere: glove, forearm, sleeve, and what's in it
    bool gun = false;               // the gun in hand drawn nowhere: its holder is hidden
    bool kept[2] = {};              // not the player's, but kept as the game's own (why says by what)
    const char* why = "";
};

inline Out Decide(const In& in) {
    Out o;
    bool notPlayers[2];
    for (int s = 0; s < 2; ++s)
        notPlayers[s] = !in.tracked[s] && !in.test[s];
    const char* keep = !in.on          ? "off"
                       : in.scripted   ? "a cutscene or scripted moment"
                       : in.seated     ? "the seated ride"
                       : in.gameReload ? "the game's own reload"
                       : in.trainPistol ? "the train pistol"
                       : in.gameHolds  ? "launcherhands 0"
                       : !in.modGun    ? "no gun of the mod's in hand"
                                       : nullptr;
    if (keep) {
        o.kept[0] = notPlayers[0], o.kept[1] = notPlayers[1];
        o.why = keep;
        return o;
    }
    o.hidden[0] = notPlayers[0];
    o.hidden[1] = notPlayers[1];
    o.gun = (in.holder == 0 || in.holder == 1) && o.hidden[in.holder] && !in.gunTracked;
    return o;
}

// What a hidden hand would have been drawn with this frame, by whose hand holds it (-1 nobody's).
struct Holding {
    int magazine = -1;    // the magazine drawn off the gun (HandTargets::mag)
    int grenade40 = -1;   // the grenade launcher's round (m320HandRound)
    int shell = -1;       // a shotgun's shell, the last of heldShells
    bool caseInHand = false;   // the launcher's case or rocket in the left hand itself (rocket::Result: holding and not onFrame) ...
    bool caseOnFrame = false;  // ... or on the launcher, wherever its reload has it (onFrame). Neither: it falls, and stays drawn
};

// The hands' targets (skin.h's HandTargets, or the test's own of the same names) with what Decide hid taken out. The gun goes as one put away does
// (stowed: every draw of it, its parts and its scope's picture leave it out, what lies about stays), so nothing new is needed in the draws but the
// game's own left hand not drawn in place of the hidden one (leftHidden), and its flash, smoke and casings kept where the hand last had it (gunUnseen:
// KeptMove; a gun put away can't fire, this one can). rightHidden: skin::kRightHidden.
template <class Targets>
void Apply(Targets& t, const Out& o, const Holding& h, int rightHidden) {
    const auto gone = [&o](int side) { return (side == 0 || side == 1) && o.hidden[side]; };
    if (o.hidden[0]) {
        t.left = false;
        t.leftHidden = true;
        t.arm[0] = t.bareArm[0] = false;
        t.rigLeftArm = false;
    }
    if (o.hidden[1]) {
        t.rightGlove = rightHidden;
        t.arm[1] = t.bareArm[1] = false;
    }
    if (gone(h.magazine) || (o.gun && h.magazine < 0))  // (nobody's: on its way into the hidden gun's well)
        t.mag = false;
    if (gone(h.grenade40))
        t.m320HandRound = false;
    if (gone(h.shell) && t.heldShells > 0)
        --t.heldShells;
    if (o.gun) {
        t.gunUnseen = !t.stowed;  // (put away at a place as well: that one's rule, as before)
        t.stowed = true;
        t.gun = t.gunDrawn = t.launcherDrawn = false;
        if (t.launcherCase == 3 || (t.launcherCase == 2 && h.caseOnFrame))
            t.launcherCase = 1;  // (on its frame: it goes with the launcher)
    }
    if (o.hidden[0] && t.launcherCase == 2 && h.caseInHand)
        t.launcherCase = 1;
}

// The move that takes the game's own gun to where the lost hand last had it, for this draw's frame of the game's gun: hold is the gun's place on that frame
// as last seen (frame^-1 * seen), so walking and turning on carry it along. Rows of 3x4, all of them rigid: out = frame * hold * frame^-1.
inline void KeptMove(const float* frame, const float* hold, const float* inverse, float* out) {
    const auto compose = [](const float* a, const float* b, float* c) {
        for (int r = 0; r < 3; ++r)
            for (int k = 0; k < 4; ++k)
                c[r * 4 + k] = a[r * 4] * b[k] + a[r * 4 + 1] * b[4 + k] + a[r * 4 + 2] * b[8 + k] + (k == 3 ? a[r * 4 + 3] : 0.0f);
    };
    float at[12];
    compose(frame, hold, at);
    compose(at, inverse, out);
}

}  // namespace unseen
