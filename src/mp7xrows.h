#pragma once
// The MP7's extended magazine by hand (forty rounds: Night Shift's MP7 and Kaffarov's; mp7rows.h's kExt* are its draws and its box; weapon.txt "mp7x",
// on by default with the MP7: nightwords.h; docs/research/street-guns.md 4.13). Everything of the gun is mp7rows.h's kMag: the game seats this one at
// the very same place (build\survey\MP7X_partial.bin and MP7X_empty.bin against MP7R_*.bin: their seats the same to 0.1 mm), so its top, its hook, the
// well and the way through it are the regular one's. What differs is where the hand has it: 7.4 cm further down, at a base that stands straight under its
// curved length. Its hand is the regular one's own, finger for finger (the hold the owner liked on 2026-12-12), put on this base as it stands on the
// other: tools/mp7xtest.cpp holds it to both gloves and both hands on the two magazines' own meshes, and "mp7xtest --fit" made it.

#include "mp7rows.h"

namespace magposes {
#include "magposes/mp7x.h"
}  // namespace magposes

namespace mp7xrows {

inline constexpr int kRounds = 40;  // and one chambered: 41 as the game counts them (both recordings)
inline constexpr float kGrab[3] = {0.0f, -0.1766f, 0.3360f};  // its base's middle, seated, on the frame
constexpr handmag::Gun MagOf(handmag::Gun g) {
    for (int i = 0; i < 3; ++i)
        g.grab[i] = kGrab[i];
    g.hold = magposes::kMp7xHold;
    return g;
}
inline constexpr handmag::Gun kMag = MagOf(mp7rows::kMag);
static_assert(kMag.fingers == mp7rows::kMag.fingers && kMag.way == mp7rows::kMag.way && kMag.hold != mp7rows::kMag.hold && kMag.mouth == mp7rows::kMag.mouth,
              "the extended magazine: the regular one's hand and way, its own hold");

// Together mode's: off the gun straight on down once it's 6.5 cm out, not into the recorded one's fall. The recording is X's drop: past there the old one
// tumbles, its base swinging back 3 cm, and a hand drawing it out with its base swung a little forward (a wrist does) went the other way at 7.4 cm further
// down than the regular one's: 8 cm off that way before it was free, so it stayed in (tools/mp7xtest X6; longmags on the bench). The campaign's as the
// original has it.
inline constexpr float kWayOffTogether[8][13] = {
    {0.0000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.0154f, 1.00000f, 0.00015f, 0.00004f, 0.00026f, -0.00015f, 1.00000f, -0.00030f, -0.01524f, -0.00004f, 0.00030f, 1.00000f, 0.00096f},
    {0.0254f, 1.00000f, 0.00023f, 0.00004f, 0.00036f, -0.00023f, 1.00000f, -0.00026f, -0.02529f, -0.00004f, 0.00026f, 1.00000f, 0.00153f},
    {0.0352f, 1.00000f, 0.00022f, 0.00006f, 0.00043f, -0.00022f, 1.00000f, -0.00012f, -0.03510f, -0.00006f, 0.00012f, 1.00000f, 0.00180f},
    {0.0450f, 1.00000f, 0.00021f, 0.00008f, 0.00050f, -0.00021f, 1.00000f, 0.00002f, -0.04491f, -0.00008f, -0.00002f, 1.00000f, 0.00207f},
    {0.0547f, 1.00000f, 0.00009f, -0.00004f, 0.00072f, -0.00009f, 1.00000f, -0.00009f, -0.05465f, 0.00004f, 0.00009f, 1.00000f, 0.00166f},
    {0.0647f, 1.00000f, -0.00005f, -0.00020f, 0.00097f, 0.00005f, 1.00000f, -0.00027f, -0.06451f, 0.00020f, 0.00027f, 1.00000f, 0.00103f},
    {0.2647f, 1.00000f, -0.00005f, -0.00020f, 0.00097f, 0.00005f, 1.00000f, -0.00027f, -0.26451f, 0.00020f, 0.00027f, 1.00000f, 0.00103f},
};
inline constexpr handmag::BoxWay kWayTogether{kWayOffTogether, 8, mp7rows::kWay.free, mp7rows::kWay.on, mp7rows::kWay.onCount};
inline constexpr handmag::Gun kTogether = [] {
    handmag::Gun g = kMag;
    g.way = &kWayTogether;
    return g;
}();

}  // namespace mp7xrows
