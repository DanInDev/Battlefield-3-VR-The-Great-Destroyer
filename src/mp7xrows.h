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

}  // namespace mp7xrows
