// Which eye each of a frame's first-person view uploads is for (skin.cpp NoteFirstPersonView; tools/eyeordertest.cpp).
// In play the game makes both eyes' first-person views from one camera, in one place (traced 2026-12-16: all eight of a frame at the same spot to 0.1 mm),
// so nothing in an upload tells its eye. What does is the frame itself: the game draws the first view's whole scene, puts its picture on the window, then
// the second view's (overlay.cpp counts the pictures as they go out, EyePicturesSoFar, or the right eye's couldn't go into the window's right half): an
// upload before the first picture is the left eye's, one between the two the right's. Till 2026-12-16 a frame's uploads were halved by the number the LAST
// frame had, right as long as a frame has as many as the one before and wrong for one frame whenever that changes (eight a frame with a gun drawn, four or
// six without: each gun switch, each grenade thrown): the arms and the gun drawn for the wrong eye, 6.3 cm off in one eye for 1/72 s (filmed 2026-12-16
// 22:19: the right eye's picture 12 after a throw had the arm where the left eye sees it).
#pragma once

#include <cstdint>

namespace eyeorder {

// By the last frame's number of uploads alone: its first half the left eye's. -1 with nothing to halve.
inline int ByHalves(uint32_t k, uint32_t lastCount) { return lastCount >= 2 && lastCount % 2 == 0 ? (k < lastCount / 2 ? 0 : 1) : -1; }

// The eye (0 the first view's, the left; 1 the second's, the right; -1 not known) of a frame's upload k (0 the first), the last frame having had lastCount.
// pictures: the eyes' pictures gone onto the window this frame so far; -1 where they aren't counted (views::RightEyeAtLeft false), the halves then.
// One after both pictures is no eye's scene's.
inline int Eye(int pictures, uint32_t k, uint32_t lastCount) {
    if (pictures < 0)
        return ByHalves(k, lastCount);
    return pictures < 2 ? pictures : -1;
}

}  // namespace eyeorder
