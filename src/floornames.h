#pragma once
// Marble and tiles by the name of what lies there (docs/research/casings.md, "Which ground"). The game's own materials keep tiles, stone and marble with the concrete, so
// a casing in the bank's hall or the villa's kitchen sounded as on bare concrete; the user, 2026-12-22: "make sure it equates to whatever ground we're on, whether it's
// hard floor, pavement, marble, tiles, concrete". What tells them is what is drawn on them: read out of the campaign's own data (all 207 databases of its levels' surfaces,
// 4,213 meshes), these are the ones whose floor is a marble or a tiled one by the name of the surface ("floormarble_01", "bankvault_floorchecker", "floortiles_02",
// "toiletfloor_01", "lobbyfloor_01"). A mesh is told by its name as the running game has it (src/unseenwall.h NameOf). Only what the game calls concrete, or a hard floor
// not known better, is taken for the mesh's own: wood, carpet, metal in the same house stay what they are (brass.h GroundOf).
// Pure, header only.

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace floornames {

enum Is : uint8_t { kNone = 0, kMarble = 1, kTiles = 2 };  // (ground::SweepHit::floor)

struct Row {
    const char* name;  // lower case, without its "_mesh"; one that ends in '/': everything in there
    Is is;
};
inline constexpr Row kRows[] = {
    // Operation Guillotine's and Fear No Evil's bank: the hall, the vault with its checkers and ornaments; its toilets, the corridors.
    {"levels/sp_bank/architecture/bank_interior/bank_floor1", kMarble},
    {"levels/sp_bank/architecture/bank_interior/bank_floor1b", kMarble},
    {"levels/sp_bank/architecture/bank_interior/bank_floor1c", kMarble},
    {"levels/sp_bank/architecture/bank_interior/bank_lowpolyinside", kMarble},
    {"levels/sp_bank/architecture/bank_interior/bank_depositefloor", kMarble},
    {"levels/sp_bank/architecture/bank_interior/bank_depositeroom", kMarble},
    {"levels/sp_bank/architecture/bank_interior/bank_vaultlarge", kMarble},
    {"levels/sp_bank/architecture/bank_interior/bank_vaultroom", kMarble},
    {"levels/sp_bank/architecture/bank_interior/bank_vaultsmall", kMarble},
    {"levels/sp_bank/architecture/bank_interior/bank_b_toiletleft", kTiles},
    {"levels/sp_bank/architecture/bank_interior/bank_b_toiletright", kTiles},
    {"levels/sp_bank/architecture/corridor/corridor_03", kTiles},
    {"levels/sp_bank/architecture/corridor/corridor_04", kTiles},
    // Comrades: the stock exchange's lobby with its marble walls, its front of dressed stone and the stairs.
    {"levels/sp_paris/lobbysluice_001/lobby_01", kMarble},
    {"levels/sp_paris/lobbysluice_001/lobbysluice_001", kMarble},
    {"levels/sp_paris/lobbysluice_001/lobbysluice_001_b", kMarble},
    {"levels/sp_paris/financeinstitute/financeinstitute_01", kMarble},
    {"levels/sp_paris/financeinstitute/financeinstitute_01_stairs01", kMarble},
    // Operation Swordbreaker's cellar room, its school and Uprising's.
    {"levels/sp_earthquake/architecture/cellar/cellarroom", kTiles},
    {"levels/sp_earthquake/architecture/school/schoolbuilding_01", kTiles},
    {"levels/sp_earthquake/architecture/school/schoolbuilding_02", kTiles},
    // Night Shift's ruined house and its mall; Fear No Evil's office.
    {"levels/sp_sniper/architecture/building_destroyed_01/", kMarble},
    {"levels/sp_sniper/architecture/mall_01/mall_01", kTiles},
    {"levels/sp_sniper/architecture/mall_01/mall_01_ruin_part_01", kTiles},
    {"levels/sp_sniper/architecture/mall_01/mall_01_shell", kTiles},
    {"levels/sp_tank/props/buildinginterior_01/officeinterior", kTiles},
    // Kaffarov's: the gate's house, the pool's and the villa's four parts.
    {"levels/sp_villa/architecture/gatehouse_01", kTiles},
    {"levels/sp_villa/architecture/poolhouse_01", kTiles},
    {"levels/sp_villa/architecture/villa/villa_entrance", kTiles},
    {"levels/sp_villa/architecture/villa/villa_kitchen", kTiles},
    {"levels/sp_villa/architecture/villa/villa_masterbedroom", kTiles},
    {"levels/sp_villa/architecture/villa/villa_upperhouse", kTiles},
};

// A mesh's name as the game has it ("levels/sp_villa/architecture/villa/villa_kitchen_Mesh", in either case).
inline Is Of(const char* mesh) {
    char low[96];
    size_t n = 0;
    if (!mesh)
        return kNone;
    for (; mesh[n]; ++n) {
        if (n + 1 >= sizeof(low))
            return kNone;
        low[n] = mesh[n] >= 'A' && mesh[n] <= 'Z' ? static_cast<char>(mesh[n] + 32) : mesh[n];
    }
    if (n > 5 && std::memcmp(low + n - 5, "_mesh", 5) == 0)
        n -= 5;
    low[n] = 0;
    for (const Row& r : kRows) {
        const size_t k = std::strlen(r.name);
        if (r.name[k - 1] == '/' ? n > k && std::memcmp(low, r.name, k) == 0 : n == k && std::memcmp(low, r.name, k) == 0)
            return r.is;
    }
    return kNone;
}

}  // namespace floornames
