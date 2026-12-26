#pragma once
// The stab's addresses and functions (src/stabkill.h's Addr and kCode) as the 2026-12-10 update has them (Steam build 27127625, PE stamp 0x6B073CB0,
// build\bf3_mem_20261210_update.exe): each row the original build's row, mapped with tools\portmap.py (every one the same whole code, only the addresses in
// it moved). tools\stabkilltest.cpp proves them against that image. Included by stabkill.h only.

namespace stabkill::u1210 {

inline Addr GameAddr() {
    Addr a;
    a.soldierVt = 0x02199468;
    a.moduleVt = 0x0211C268;
    a.entities = 0x022C8D84;
    a.damage = 0x00E81CE0;
    a.giverMake = 0x00F3C700, a.giverPlayer = 0x00F3F6A0, a.giverEnd = 0x00F392F0;
    a.health = 0x00E7FA10, a.take = 0x00EBAD90, a.setTeam = 0x00EB1E30;
    a.give = 0x008FA4C0;
    a.stateTake = 0x008FFFA0;
    return a;
}

constexpr CodeRow kCode[] = {
    {0x00E81CE0, 85, 0xBB2B1A31A095CF4Eull, "the damage's way in"},
    {0x00E814B0, 76, 0xF26920B295ACEC4Eull, "its listeners asked"},
    {0x00E81500, 68, 0x6314D3DE5F37D0D8ull, "its listeners told"},
    {0x00F3C700, 37, 0xDB5D00BCB37736BFull, "the damage giver's making"},
    {0x00F3F6A0, 238, 0xCF3B5302074920E8ull, "the damage giver's player"},
    {0x00F392F0, 227, 0x3FDDA8805B4FBBC7ull, "the damage giver's end"},
    {0x00EBAD90, 117, 0x94A6D3B5A2FE6174ull, "the soldier's take-damage (slot 66)"},
    {0x008FA4C0, 479, 0x811C081DC1B0CFE4ull, "his health module's (slot 0: friendly fire, immortality)"},
    {0x008FFFA0, 119, 0x596B4EFC003FE282ull, "a living state's take-damage (slot 28)"},
    {0x008FDF00, 373, 0xC7F0A0A142680533ull, "the state's damage taken"},
    {0x007E3AB0, 364, 0x8D9FDE5F17B5D8FEull, "the health left by it"},
    {0x00EC96D0, 26, 0xCA6653AC51B3F8AFull, "a player's soldier (+0x3D8)"},
    {0x008F6560, 48, 0x8273FA1BF0F665C7ull, "whether he's immortal (soldier +0x544, the state's bytes)"},
    {0x007D8410, 25, 0xBC706EA2841DFD14ull, "a state's Immortal"},
    {0x007D8430, 6, 0xE1C8AC73C7C1177Cull, "a state's FakeImmortal"},
};
inline Table GameTable() {
    return {kCode, static_cast<int>(sizeof(kCode) / sizeof(kCode[0]))};
}

}  // namespace stabkill::u1210
