#pragma once

// Reads of the game's memory at an address that may be anything: a pointer gone stale, or a word that only looks like one (the look's search follows up
// to 200,000 of them each life: aim.cpp's Pairs). Nothing readable there: false. A guard page touched is armed again at once.
//
// Why the last: a thread's stack ends in guard pages (two on Windows 11), and Windows makes the stack deeper as its own thread touches them. A touch from
// any other thread switches a guard page off for good. With both off, the thread walks through them as plain memory, its stack never grows again, and its
// next deep call faults three pages under its limit. So the game died as the mission after Comrades began (2026-12-16 13:39:27, bf3.exe+F274F7: _chkstk,
// 115 KB asked for on a stack 92 KB deep so far; its dump's numbers made again to the byte by tools/guardreadtest.cpp's g2). It takes a search that met
// both pages and then a call deeper than that stack had ever been: rare, and at a load as a rule. ReadProcessMemory switches none off.
//
// Between the touch and the arming the stack's own thread may come by. It finds one plain page and the other still armed, and its stack grows there; the
// page armed behind it is touched as a live one and grows it again. But touched one after the other, as fast as the thread goes from the one to the other,
// the two can both be plain as it passes (g5 with a reader that did nothing else: 1 thread in 1,400 gone with the game's fault, 2026-12-16 16:40). So
// after a guard page touched, the next read in its part of memory asks Windows first and leaves the other alone. Header only, Windows only, any thread.

#include <windows.h>

#include <atomic>
#include <cstdint>
#include <cstring>

namespace guardread {

// Guard pages the mod's reads touched since the start: armed again, and not (the page gone meanwhile). The log's (dllmain.cpp).
inline std::atomic<uint32_t> g_armed{0}, g_left{0};

// The page armed again with the protection it has now (the touch took its guard alone). True too when another reader armed it first.
inline bool Arm(uintptr_t address) {
    void* const page = reinterpret_cast<void*>(address & ~static_cast<uintptr_t>(0xFFF));
    MEMORY_BASIC_INFORMATION m{};
    if (VirtualQuery(page, &m, sizeof(m)) != sizeof(m) || m.State != MEM_COMMIT || !m.Protect || (m.Protect & PAGE_NOACCESS))
        return false;
    DWORD was = 0;
    return (m.Protect & PAGE_GUARD) || VirtualProtect(page, 1, m.Protect | PAGE_GUARD, &was);
}

// The 64 KB blocks (a stack is made of whole ones) a guard page was touched in: each at its low bits, the last one there. None: 0.
constexpr size_t kBlocks = 256;
inline std::atomic<uintptr_t> g_touched[kBlocks]{};
inline bool Touched(uintptr_t address) {
    const uintptr_t block = address >> 16;
    return block && g_touched[block % kBlocks].load(std::memory_order_relaxed) == block;
}
// All of it there to be read, no guard page in it: asked, not touched.
inline bool Plain(uintptr_t address, size_t size) {
    const uintptr_t end = address + size;
    while (address < end) {
        MEMORY_BASIC_INFORMATION m{};
        if (VirtualQuery(reinterpret_cast<const void*>(address), &m, sizeof(m)) != sizeof(m) || m.State != MEM_COMMIT || !m.Protect ||
            (m.Protect & (PAGE_GUARD | PAGE_NOACCESS)))
            return false;
        const uintptr_t next = reinterpret_cast<uintptr_t>(m.BaseAddress) + m.RegionSize;
        if (next <= address)
            return false;
        address = next;
    }
    return true;
}

// A guarded read's filter: any fault ends the read, a guard page's after it's armed again (its second number is the address touched) and its block is
// kept, with the pages' next to it.
inline int Filter(const EXCEPTION_POINTERS* info) {
    const EXCEPTION_RECORD* e = info ? info->ExceptionRecord : nullptr;
    if (e && e->ExceptionCode == static_cast<DWORD>(EXCEPTION_GUARD_PAGE) && e->NumberParameters >= 2) {
        const uintptr_t at = static_cast<uintptr_t>(e->ExceptionInformation[1]);
        const uintptr_t blocks[3] = {(at - 0x2000) >> 16, at >> 16, (at + 0x2000) >> 16};
        for (const uintptr_t block : blocks)
            g_touched[block % kBlocks].store(block, std::memory_order_relaxed);
        (Arm(at) ? g_armed : g_left).fetch_add(1, std::memory_order_relaxed);
    }
    return EXCEPTION_EXECUTE_HANDLER;
}

inline bool Read(uintptr_t address, void* out, size_t size) {
    if ((Touched(address) || Touched(address + size - 1)) && !Plain(address, size))
        return false;
    __try {
        std::memcpy(out, reinterpret_cast<const void*>(address), size);
        return true;
    } __except (Filter(GetExceptionInformation())) {
        return false;
    }
}

}  // namespace guardread
