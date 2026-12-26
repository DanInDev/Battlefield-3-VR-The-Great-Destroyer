#pragma once
// The player's own hands at a mounted gun (weapon.txt "turrethands", a repair of 2026-12-23, on without its line; 0: as before; docs/research/mounted_gun.md 20.2):
// a hand that doesn't hold the gun is his own, at its controller, from the first picture in the seat on; one that takes its handle closes on it in a tenth of
// a second; one that lets go goes back to its controller as softly; never one of the game's hands left on a handle.
//
// Pure (tools/turrettest.cpp). Run by src/roofrun.cpp (Place) and src/skin.cpp (DrawRoofArms).

#include <cmath>
#include <cstdint>
#include <cstring>

#include "seathands.h"

namespace turrethands {

// On foot the soldier's own arms are drawn with this in the stencil's reference. At a vehicle's gun the game draws the same arms with another (2 in the jet's
// back seat, 2026-12-18, docs/research/jet-hands.md 1), and till now only the first was taken for his: so at the roof gun the player's own hands were never drawn
// at all, and both of the game's stayed closed on the handles (2026-12-22: "0 seen" in every one of 629 seconds). There the draw's own key, its
// palette near the arms' space's origin and its view tell it, as the pilot's arms are told; the reference tells nothing.
constexpr unsigned kFootStencil = 32;
inline bool OwnArms(unsigned stencil, bool on) { return on || stencil == kFootStencil; }

constexpr float kClose = 0.10f;  // s
// (Letting go went in one picture, 10 cm and more from the handle to the controller: the films of 2026-12-23.)
inline float CloseStep(float closed, bool holds, float dt) {
    const float step = (dt > 0.0f ? dt : 0.0f) / kClose;
    return holds ? std::fmin(1.0f, closed + step) : std::fmax(0.0f, closed - step);
}

// roofgun::ArmBones with each hand between his own (closed 0) and the game's on its handle (1): every point of it goes straight from the one to the other. One whose
// controller isn't seen is the game's while it holds the gun, else folded away with the body (seathands::BodyFold: never onto the eye).
inline bool ArmBones(const seathands::Hands& h, const float closed[2], const float* toDraw, const uint8_t* bones, int count, const float* palette, float (*out)[12]) {
    const seathands::Folds folds = seathands::FoldsOf(h);
    float at[3];
    seathands::BodyFold(h, toDraw, at);
    for (int k = 0; k < count; ++k) {
        const seathands::Part part = seathands::PartOf(bones[k]);
        const float on = part.side < 0 ? 0.0f : closed[part.side];
        const float* game = palette + 12 * k;
        if (part.side < 0 || (!h.seen[part.side] && !(on > 0.0f))) {
            seathands::Collapse(out[k], at);
        } else if (on >= 1.0f || !h.seen[part.side]) {
            std::memcpy(out[k], game, 12 * sizeof(float));
        } else {
            float bone[12];
            seathands::Place(h, folds, part, bone);
            seathands::Compose(toDraw, bone, out[k]);
            const float t = on * on * (3.0f - 2.0f * on);
            for (int i = 0; on > 0.0f && i < 12; ++i)
                out[k][i] += (game[i] - out[k][i]) * t;
        }
        if (!seathands::Finite(out[k], 12))
            return false;
    }
    return true;
}

// A draw with none of his hands made for it (made: some were, this frame or the two before): the game's arms as they are when the mod's hands are switched off
// (Insert), as anywhere else then; with them on only what holds the gun is drawn, never the game's hands in the place of his.
inline bool GamesArms(bool made, bool word, bool modsHands) { return !made && (!word || !modsHands); }

// Why a draw of the arms was left the game's (the log's).
enum class Left : int { kPalette, kFar, kStencil, kScene, kNoHands, kNoView, kCount };
inline const char* LeftName(Left l) {
    static const char* const k[] = {"its bones not kept whole", "its bones far from the arms' space", "another number in the stencil", "a scene of the game's",
                                    "no hands made this frame", "its view not read"};
    const int i = static_cast<int>(l);
    return k[i >= 0 && i < static_cast<int>(Left::kCount) ? i : 0];
}

}  // namespace turrethands
