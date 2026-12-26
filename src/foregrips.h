// A foregrip on a held gun: where the game's left hand takes the gun with it on, by the gun. The game draws every gun's foregrip from one mesh
// (weapons/accessories/foregrip/foregrip_1p_mesh: a draw of its own, 2178 indices from 0, its depth pass 2178 from 2178), rigid on the gun's skeleton bone
// 17 (Wep_Bipod1), all the while the kit has that unlock. The game's own hand is a fist round its post then, 4 to 8 cm off where it holds the same gun
// without one (the gun's row's left palm, skin.cpp's kHeldKinds): and the left glove on the gun is drawn as the game's own hand rests on it, so the glove
// was round the post while the player's hand was asked for at the bare fore-end, and the gloves went onto a gun drawn the first time only by the slower
// way (rigsettle.h: its quick one waits for the palms at the row's). So a row a gun, the foregrip found by its own draw on that gun (skin.cpp). Six of the
// GIGN's 26 guns in Comrades carry one (the G36C 2, the SG 553 4), and the upper office's AK-74M (docs/research/street-guns.md, 11). Pure, no game:
// tools/foregriptest.cpp holds it to the recordings of 2026-12-16 (build\survey\<G>_foregrip.bin).

#pragma once

#include <cmath>
#include <cstddef>
#include <iterator>

namespace foregrips {

inline constexpr unsigned kDraw[2] = {2178, 0}, kDepth[2] = {2178, 2178};
inline constexpr float kAtPlace = 0.01f;       // m its bone 0 may be off its row's place for its colour draw to be taken for it (AtPlace)
inline constexpr unsigned kDrawnWithin = 30;   // frames since its last draw it counts as on the gun (a gun changed for another forgets it at once)

struct Fitted {
    const char* gun;    // for the log
    unsigned gunBody;   // the gun's colour draw's index count (skin.cpp's HeldKind::bodyIndices)
    float bone[3];      // its bone 0 on the gun's frame, unturned: the same in every frame recorded
    float leftPalm[3];  // where the game's left palm rests on the gun with it on, on the frame (the medians of the recordings' still frames)
};

inline constexpr Fitted kFitted[] = {
    {"SG 553", 17937, {-0.0030f, -0.0162f, -0.2122f}, {0.0402f, -0.0472f, 0.5848f}},  // (SG553LB_foregrip.bin: the GIGN's, the long barrel's; the row's 4.3 cm off)
    {"G36C", 21105, {0.0033f, -0.0056f, -0.1954f}, {0.0402f, -0.0472f, 0.6048f}},     // (G36C_foregrip.bin: the row's 7.7 cm off)
    {"AK-74M", 21723, {0.0021f, -0.0016f, -0.2399f}, {0.0401f, -0.0467f, 0.5613f}},   // (AK74M_foregrip.bin: the upper office's; the row's 4.4 cm off)
};

// Its row on a gun (nullptr: none).
constexpr const Fitted* On(unsigned gunBody) {
    for (const Fitted& f : kFitted)
        if (f.gunBody == gunBody)
            return &f;
    return nullptr;
}
// A draw is its depth pass: no other model's has this count from this start in any recording kept. Its colour draw's count and start are other models' too
// (1 to 5 stray draws in seven of the older recordings, none with a depth pass like this one): that's the foregrip's only with its bone 0 at its place on
// the gun (AtPlace: `bone` the draw's bone 0 on the frame, a 3x4).
constexpr bool IsDepth(unsigned count, unsigned start, int base) {
    return base == 0 && count == kDepth[0] && start == kDepth[1];
}
constexpr bool IsColour(unsigned count, unsigned start, int base) {
    return base == 0 && count == kDraw[0] && start == kDraw[1];
}
inline bool AtPlace(const Fitted& f, const float* bone) {
    const float x = bone[3] - f.bone[0], y = bone[7] - f.bone[1], z = bone[11] - f.bone[2];
    return x * x + y * y + z * z <= kAtPlace * kAtPlace;  // (false for a place that isn't a number)
}

constexpr bool RowsFit() {
    for (size_t i = 0; i < std::size(kFitted); ++i)
        for (size_t j = i + 1; j < std::size(kFitted); ++j)
            if (kFitted[j].gunBody == kFitted[i].gunBody)
                return false;
    return true;
}
static_assert(RowsFit(), "one foregrip's row a gun");

}  // namespace foregrips
