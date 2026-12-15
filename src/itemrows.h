#pragma once
// The kit's items seen on the body in 3D (#55, the owner 2026-12-02; BF4-VR's src/stereo/extra_mesh captured::knife and ::grenade): the knife on the
// left chest and the M67 on the right, drawn from their own draws kept while the game had them in hand (skin.cpp KeepItemDraw: the game's draw drawn
// with the game's own palette, noted for gunhost), hosted at their place while another weapon is out (hands.cpp HangStep, skin::SetHang's
// kHangKnife and kHangGrenade). No game calls and no logs.
//
// Each row as the bench measured it (2026-12-15, US Assault on MP_Subway, `learnguns 1`: the learner's "too short for a gun" line names the draw and
// its frame bone): the knife (Weapons/XP2_Knife_RazorBlade, slot 7, key 6) draw 4182 from 1920, every one of its 1198 vertices on palette bone 0,
// 0.345 m long along its y (from -0.260 to 0.085: the blade towards -y, the grip at the bone); the M67 (slot 6, key 5) draw 7065 from 0, 1630 of its
// 2013 vertices on bone 0, 0.104 m along y. A knife of another blueprint (the default Weapons/Knife) has no row yet: it hangs nowhere till measured.

#include <cstdint>
#include <cstring>

namespace itemrows {

struct Row {
    const char* nameHas;  // in the slot's blueprint name (the client Lua's slots line)
    uint32_t count;       // its draw: indices, and from where (its kind for gunhost, as a gun's body's index count)
    uint32_t start;
    int frameBone;        // the palette bone its vertices go with: its frame, rigid
    int place;            // skin::SetHang's place (2 kHangKnife, 3 kHangGrenade)
    const char* what;     // the log's
};

inline constexpr Row kRows[] = {
    {"Knife_RazorBlade", 4182, 1920, 0, 2, "the knife"},
    {"/M67/", 7065, 0, 0, 3, "the M67"},
};
inline constexpr int kCount = static_cast<int>(sizeof(kRows) / sizeof(kRows[0]));

// The row whose blueprint a slot's name is; null none (or no name).
inline const Row* ByName(const char* name) {
    if (!name || !*name)
        return nullptr;
    for (const Row& r : kRows)
        if (std::strstr(name, r.nameHas))
            return &r;
    return nullptr;
}

// The row whose draw this is; null none.
inline const Row* ByDraw(uint32_t count, uint32_t start) {
    for (const Row& r : kRows)
        if (r.count == count && r.start == start)
            return &r;
    return nullptr;
}

// The kit's slot whose weapon hangs at place (the first whose name has that place's row), -1 none; row: that row, or null.
template <std::size_t N>
inline int SlotFor(int place, const char (*names)[N], int slots, const Row** row = nullptr) {
    if (row)
        *row = nullptr;
    for (int s = 0; s < slots; ++s)
        if (const Row* r = ByName(names[s]); r && r->place == place) {
            if (row)
                *row = r;
            return s;
        }
    return -1;
}

// "Never two" (the review of e9c2900): a hung item isn't hosted in a frame the game drew it in the player's own first person, nor the frame after
// (the slots line lags the game's draw at a switch, as the guns' g_heldAtKind rule has it). drawnKind and drawnFrame: the last such draw's (0: none);
// frameNow: the frame being drawn (skin.cpp's g_frameSerial, wrapping).
inline bool HangAllowed(uint32_t hangKind, uint32_t drawnKind, uint32_t drawnFrame, uint32_t frameNow) {
    return hangKind && !(drawnKind == hangKind && frameNow - drawnFrame <= 1);
}

// An item's frame at its place (hostrules::BodyRoom's hang: the body's frame x to the side, y up, z back): upright as the game holds it upright, its
// frame bone at the place, flat to the chest (its thin z along the body's z). The knife's blade points down, the M67 stands on its base.
inline void ItemHang(float* out) {
    const float r[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    std::memcpy(out, r, sizeof(r));
}

}  // namespace itemrows
