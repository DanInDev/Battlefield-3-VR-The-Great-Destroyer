#pragma once

// What the kit carries, in 3D on the body from a run's first spawn (the owner, 2026-12-27: no cycling through the kit): each item's kept draws saved to
// items\<its blueprint>.item beside the DLL once it has been put away on the body, and made again from there the first time a later run's kit has it
// (gunhostdisk.h has the file). An item never drawn yet shows from the first time it's put away, as before. [together] saved_items 0: neither.
//
// One thread of its own does the reading and writing; the present's thread only copies on the card (OnPresent). Any thread may call the rest.

#include <cstdint>

struct IDXGISwapChain;

namespace itemcache {

// Before the game makes its device: the folder, and the file its shaders' bytecode goes in (shadercode.h).
void Install();
void OnPresent(IDXGISwapChain* swap);

// weapon.txt "saveditems 0": none read or written till it's 1 again (what hangs already stays).
void SetOn(bool on);

// The item put away on the body, its draws as they stay there: saved if there's no save of it, or a lesser one (gunhost::Better). Once a hang.
void PutAway(uint32_t kind, const char* name, int place, const float* palm);

struct Item {
    uint32_t kind = 0;
    int place = -1;
    float palm[3] = {};
};
// name's save, made again and ready to be hung; false: none, or not yet (asked for: ask again next frame).
bool Take(const char* name, Item& out);
// A save asked for by Take still being read (the kit sweep waits: it would press keys for items about to be there).
bool Reading();

}  // namespace itemcache
