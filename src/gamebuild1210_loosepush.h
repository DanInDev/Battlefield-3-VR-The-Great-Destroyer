#pragma once
// The loose things' addresses and functions (src/loosepush.h's Addr and kCode) as the 2026-12-10 update has them (Steam build 27127625, PE stamp 0x6B073CB0,
// build\bf3_mem_20261210_update.exe): each row the original build's row, mapped with tools\portmap.py (every one the same whole code, only the addresses in
// it moved). tools\loosepushtest.cpp proves them against that image. Included by loosepush.h only.

namespace loosepush::u1210 {

inline Addr GameAddr() {
    Addr a;
    a.serverThing = 0x0219DBD8, a.clientThing = 0x02177F40;
    a.physics = 0x02084218;
    a.serverWorld = 0x023809DC, a.serverWorldVt = 0x02193BE8;
    a.knock = 0x005C5DA0, a.speed = 0x005C5F70, a.turning = 0x005C5FF0;
    a.hit = 0x00F1FB10;
    return a;
}

constexpr CodeRow kCode[] = {
    {0x005C5DA0, 101, 0x4E33958FA0DD35D2ull, "a knock at a point of a thing"},
    {0x005C5F70, 124, 0x641EF5AB178FF2C2ull, "a thing's speed"},
    {0x005C5FF0, 124, 0x34E3BA37D7B97CE2ull, "a thing's turning"},
    {0x0162AC40, 111, 0x55CCB8ED291009A3ull, "a body woken"},
    {0x01646F20, 105, 0x05A0754E281B8395ull, "its island put among those awake"},
    {0x0162BB50, 86, 0x18E4CDBBF66FA829ull, "its resting count begun again"},
    {0x00F1FB10, 68, 0xAF6DB304724DA02Bull, "a bullet's push of a thing"},
};
inline Table GameTable() {
    return {kCode, static_cast<int>(sizeof(kCode) / sizeof(kCode[0]))};
}

}  // namespace loosepush::u1210
