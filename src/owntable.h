#pragma once
// An object of another library's given a table of functions of its own: a copy of the one every object of its kind shares, with one function ours. The shared one stays as it was, for the
// program's other objects of the kind and for whoever reads in it where the real functions are (d3d11_hook.cpp HookTable: why; tools/overlaytest.cpp o49d).

#include <windows.h>

#include <cstring>

namespace owntable {

constexpr SIZE_T kBefore = 4;  // words kept from before the table (some compilers keep one there)
constexpr SIZE_T kMost = 256;  // functions kept from it on: how many it has isn't told (a swap chain's about 60), what lies behind them is never called
constexpr SIZE_T kLeast = 41;  // IDXGISwapChain4's: fewer can be read, and it isn't done

// How many words can be read from `at` on, up to kMost.
inline SIZE_T Readable(const void* const* at) {
    const char* const from = reinterpret_cast<const char*>(at);
    const char* to = from;
    while (static_cast<SIZE_T>(to - from) < kMost * sizeof(void*)) {
        MEMORY_BASIC_INFORMATION mb{};
        if (!VirtualQuery(to, &mb, sizeof mb) || mb.State != MEM_COMMIT || (mb.Protect & (PAGE_NOACCESS | PAGE_GUARD | PAGE_EXECUTE)))
            break;
        to = static_cast<const char*>(mb.BaseAddress) + mb.RegionSize;
    }
    const SIZE_T words = static_cast<SIZE_T>(to - from) / sizeof(void*);
    return words < kMost ? words : kMost;
}

// The copy, with ours in slot; held: what stood there. Null: it can't be read or kept. It stays for good (an object may look into it till the program's end).
inline void** Make(void** shared, int slot, void* ours, void*& held) {
    const SIZE_T after = Readable(shared);
    SIZE_T before = (reinterpret_cast<UINT_PTR>(shared) & 0xFFF) / sizeof(void*);  // (of the same page: as readable as the table)
    before = before < kBefore ? before : kBefore;
    if (after < kLeast || slot < 0 || static_cast<SIZE_T>(slot) >= after)
        return nullptr;
    void** const block = static_cast<void**>(VirtualAlloc(nullptr, (kBefore + kMost) * sizeof(void*), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!block)
        return nullptr;
    void** const own = block + kBefore;
    std::memcpy(own - before, shared - before, (before + after) * sizeof(void*));
    held = own[slot];
    own[slot] = ours;
    return own;
}

// The object looks into this table from now on.
inline void Give(void* object, void** table) {
    InterlockedExchangePointer(static_cast<void* volatile*>(object), table);
}

}  // namespace owntable
