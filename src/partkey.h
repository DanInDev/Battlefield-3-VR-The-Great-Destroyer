#pragma once

#include <cstdint>

// A gun part placed as another draw is (skin.cpp's kGunPartDraws: the M416's ACOG's lens, cable, reticle, as its body 9273/12) is known by a small
// key alone: 12/0, 72/9285 ... Other guns' parts draw with the same keys in multiplayer: the laser's target pointer is 12/0 on the UMP-45, the PKP, the
// MK11 and the M40A5, none of which has an ACOG (issue #46, found by #28's loadout map). Taken for the ACOG's reticle, the laser's dot would be moved as
// the reticle is. So such a part is the row's only while the draw it's placed like was drawn in the last kFrames frames (it is drawn first, in an
// earlier pass of the same frame), as a held sight's parts already are (skin.cpp's SightPart, g_heldSightFrame). Header only: partkeytest.
namespace partkey {

constexpr uint32_t kFrames = 2;

// placedLike: the row names a draw it's placed like; bodySeen and bodyFrame: that draw was drawn, last in that frame (g_frameSerial); frameNow, this one.
// (A body frame past frameNow: another thread noted it as the frame turned over, read here with the frame before's number: drawn just now.)
inline bool Taken(bool placedLike, bool bodySeen, uint32_t bodyFrame, uint32_t frameNow) {
    return !placedLike || (bodySeen && (bodyFrame >= frameNow || frameNow - bodyFrame <= kFrames));
}

}  // namespace partkey
