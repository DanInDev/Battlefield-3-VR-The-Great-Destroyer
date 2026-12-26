#pragma once

// The run's first grenade made ready before it's taken (the owner, 2026-12-17, of the first take's hitch: "I want everything to be instant"). The
// M67's kit (m67kit.h) is made on the mod's own thread and adopted at the game's start, but the card met its draws only at the run's first take: there
// the driver bound and linked each draw's shaders and states for the first time, and the mod made its own objects for them on that drawing thread
// (gunhost's palette buffer of the thread, the rasterizer state without the near cut, the relaxed depth test); that frame was the run's longest (the
// owner's run of 2026-12-17, 08:47:52: 4.1 ms more in the hand-over, three frames over), every later take as quick as any frame.
//
// So while it's owed, each pass the hands are drawn in with nothing of the grenade to draw (the latch empty) has the M67's kept draws drawn once, right
// after the arms' own draw as the grenade's are, at all-zero bones (skin.cpp's PrimeGrenade): every vertex at one point, nothing on the screen (a part
// folded away is drawn so: hostrules::BonesPalette), each draw bound and drawn in its own kind of pass and eye, its depth after its colour as the
// grenade's own (hostrules::DepthAfterColour). The first take then only draws.
//
// Owed (skin.cpp's PrimeAtPresent) at each adoption of the kit's draws (m67kit::Adoptions: the game's start, another device, weapon.txt "lyinghost 0"),
// at each new soldier (a level, a checkpoint, a new life: the card may have let go of what it held through the load), and as it's let on (grenades.txt
// showing the hold, weapon.txt "grenadewarm"). Drawn only with a kept M67 to draw, the hands on for kSettleFrames and the mod's arms drawn that many
// frames running (ArmsRun: the hands stay handed through a scene, a seat or a ride while the arms aren't the mod's, so their being on alone would let it
// be drawn on the very frame the arms come back), outside the scope's view; once in each pass (Claim: its frame, view and pass), never claiming that pass
// for the grenade (its first-wins) nor told to the kit as its first grenade drawn. Over (Ends) once every eye it met in the grenade's kind of pass had its
// colour and its depth drawn, or after kMostFrames frames tried; a grenade taken first ends it (the take's own draw was the first). weapon.txt
// "grenadewarm 0": never owed, the first take as before. Pure: no Direct3D, no clock, no log (tools/m67kittest.cpp p1-p9, and k25-k26 on WARP).

#include <cstdint>

#include "hostrules.h"

namespace m67prime {

constexpr uint32_t kSettleFrames = 36;    // the hands on, and the mod's arms drawn, this many frames before it's drawn (half a second at 72 Hz)
constexpr uint32_t kMostFrames = 10;      // frames it's tried in at most (an eye whose depth never comes: over without it)
constexpr uint32_t kNever = 0xFFFFFFFFu;  // Settled's from: the hands not on; ArmsRun's at: the arms never drawn

// Whether the hands have been on long enough: from, the frame they came on (skin.cpp's g_frameSerial; kNever: not on); frame, now. A frame read before
// from was written (another thread's): not yet.
inline bool Settled(uint32_t from, uint32_t frame) {
    return from != kNever && static_cast<int32_t>(frame - from) >= static_cast<int32_t>(kSettleFrames);
}

// The frames running the mod's arms have been drawn in, counted once a frame at Present: run, the count so far; at, the frame they were last drawn in
// (skin.cpp's PrimeGrenade stamps it from the drawing threads, a frame behind the count or two at most; kNever: never); frame, now. One more while at is
// that recent, else 0 again (a scene, a seat or a ride the hands stayed handed through), kept at kSettleFrames: drawn only at kSettleFrames, so never on
// the frame the arms come back nor just after it.
inline uint32_t ArmsRun(uint32_t run, uint32_t at, uint32_t frame) {
    if (at == kNever || static_cast<int32_t>(frame - at) > 2)
        return 0;
    return run < kSettleFrames ? run + 1 : run;
}

enum class End : int {
    kNone = 0,   // not over (or not owed)
    kDone = 1,   // every eye met had its colour and its depth drawn
    kPart = 2,   // kMostFrames frames tried without that
    kTaken = 3,  // a grenade taken first
};

struct Run {
    bool owed = false;
    const char* why = "";           // what it was owed for (a string that lasts)
    uint32_t frames = 0, last = 0;  // frames it was tried in, and the latest
    bool seen[3] = {};              // by eye (hostrules::EyeIndex): met in the grenade's kind of pass ...
    bool colour[3] = {};            // ... its colour drawn there
    bool depth[3] = {};             // ... its depth drawn there
    int passes = 0;                 // passes it drew in
    double ms = 0.0;                // the time its drawing took, all told
    bool taken = false;             // a grenade taken while it was owed
    hostrules::Once once;           // the passes met

    // Owed anew: everything of the last forgotten.
    void Owe(const char* reason) {
        *this = Run{};
        owed = true;
        why = reason ? reason : "";
    }
    // Whether to draw in this pass: owed, nothing taken, the pass met first in its frame and view (noted).
    bool Claim(const hostrules::PassKey& key) {
        if (!owed || taken || !key.pass || !once.First(key))
            return false;
        if (!frames || key.frame != last) {
            ++frames;
            last = key.frame;
        }
        return true;
    }
    // What a claimed pass drew: kept, the grenade's kept draws of its kind of pass (gunhost::HostOut's: none, not the grenade's kind of pass); draws, drawn
    // there (a depth pass before its eye's colour: none); took, ms.
    void Note(int eye, bool colourPass, int kept, int draws, double took) {
        ms += took;
        if (kept <= 0)
            return;
        const int e = hostrules::EyeIndex(eye);
        seen[e] = true;
        if (draws <= 0)
            return;
        ++passes;
        if (colourPass)
            colour[e] = true;
        else
            depth[e] = true;
    }
    // A grenade in the hand while it's owed.
    void Taken() {
        if (owed)
            taken = true;
    }
    End Ends() const {
        if (!owed)
            return End::kNone;
        if (taken)
            return End::kTaken;
        bool any = false, all = true;
        for (int e = 0; e < 3; ++e)
            if (seen[e]) {
                any = true;
                all = all && colour[e] && depth[e];
            }
        if (any && all)
            return End::kDone;
        return frames >= kMostFrames ? End::kPart : End::kNone;
    }
};

}  // namespace m67prime
