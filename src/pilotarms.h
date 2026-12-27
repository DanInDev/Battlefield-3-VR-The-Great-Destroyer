#pragma once
// The pilot's own first-person arms on Going Hunting (Levels/SP_Jet), characters/arms/arms1p_femalepilot/arms1p_femalepilot_Mesh: which draws they are and
// which bone of the first-person skeleton each entry of their palettes is, from the mesh itself (gamesounds --mesh: every section of its first LOD, the key
// the draw's index count and first index, the list the section's own). The keys are the draws the game was seen to make in the back seat in free flight,
// each for each eye every frame (build\logs\bf3vr_1218_jetv1_pilot.log, 13:02:49 to 13:03:01; docs/research/jet-hands.md): the depth pass's two, then the
// colour's three. Header only: skin.cpp's DrawPilotArms puts them on the player's hands (seathands.h), tools/pilotarmstest.cpp checks the tables against
// the mesh's files.

#include <cstdint>

namespace pilotarms {

// The legs, the chest and its collar. (8: the spine between the hips' 7 and the chest's 9; 80 and 81: the neck and the head; all three the body's.)
inline constexpr uint8_t kSuitBones[] = {31, 32, 16, 17, 18, 19, 33, 6, 41, 40, 39, 9, 117, 8, 7, 44, 118, 119, 46, 80, 45, 81, 29, 30, 15, 14, 36, 21};
inline constexpr uint8_t kSuitEmpty[] = {5, 8, 9, 10};  // (entries no vertex uses)
// The sleeves, shoulder to wrist, and both gloves: the draw the hands are seen by.
inline constexpr uint8_t kGlovesBones[] = {46, 44,  9,   117, 45,  77,  47,  48,  49,  50,  119, 118, 150, 120, 121, 122, 123, 52, 67,
                                           68, 53,  137, 132, 127, 54,  58,  63,  62,  57,  69,  70,  65,  64,  72,  73,  59,  74, 60,
                                           55, 140, 125, 141, 126, 131, 136, 130, 135, 142, 143, 138, 145, 146, 147, 133, 128};
// The harness on the chest and the thighs.
inline constexpr uint8_t kHarnessBones[] = {6, 7, 8, 9, 30, 29, 15, 14};
inline constexpr uint8_t kHarnessEmpty[] = {2, 3};
// The depth pass: the body with the left arm and hand whole, then the rest of both hands and the right arm.
inline constexpr uint8_t kBodyDepthBones[] = {6,  7,  8,  9,  14, 15, 16, 17, 18, 19, 21, 29, 30, 31, 32, 33,  36,  39,  40,  41,  44,  45,  46,  47,  48,  49,  50, 52,
                                              53, 54, 55, 57, 58, 59, 62, 63, 67, 68, 69, 72, 73, 77, 80, 81, 117, 118, 119, 120, 121, 122, 123, 127, 132, 137, 150};
inline constexpr uint8_t kBodyDepthEmpty[] = {9, 17, 18, 19, 51, 52, 53};
inline constexpr uint8_t kHandsDepthBones[] = {57,  58,  59,  60,  62,  63,  64,  65,  67,  68,  69,  70,  72,  73,  74,  118, 119, 120, 121, 122, 123,
                                               125, 126, 127, 128, 130, 131, 132, 133, 135, 136, 137, 138, 140, 141, 142, 143, 145, 146, 147, 150};

struct Draw {
    uint32_t count, start;  // its index count and first index (base vertex 0)
    const char* what;
    const uint8_t* bones;
    int boneCount;
    const uint8_t* empty;
    int emptyCount;
    bool depth;  // of the depth pass
};
inline constexpr Draw kDraws[] = {
    {15939, 0, "the legs and chest", kSuitBones, 28, kSuitEmpty, 4, false},
    {18390, 15939, "the sleeves and gloves", kGlovesBones, 55, nullptr, 0, false},
    {9822, 34329, "the harness", kHarnessBones, 8, kHarnessEmpty, 2, false},
    {37773, 44151, "the body's depth pass", kBodyDepthBones, 55, kBodyDepthEmpty, 7, true},
    {6378, 81924, "the hands' depth pass", kHandsDepthBones, 41, nullptr, 0, true},
};
constexpr int kDrawCount = static_cast<int>(sizeof(kDraws) / sizeof(kDraws[0]));
constexpr int kGloves = 1;  // the draw with both palms
static_assert(sizeof(kSuitBones) == 28 && sizeof(kGlovesBones) == 55 && sizeof(kHarnessBones) == 8 && sizeof(kBodyDepthBones) == 55 && sizeof(kHandsDepthBones) == 41);

// Which of her draws this is, -1 none (asked for every indexed draw of the game's: the count first).
constexpr int DrawOf(uint32_t count, uint32_t start, int32_t base) {
    for (int i = 0; i < kDrawCount; ++i)
        if (kDraws[i].count == count && kDraws[i].start == start && base == 0)
            return i;
    return -1;
}
constexpr bool Empty(const Draw& d, int entry) {
    for (int i = 0; i < d.emptyCount; ++i)
        if (d.empty[i] == entry)
            return true;
    return false;
}

}  // namespace pilotarms
