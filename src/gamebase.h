#pragma once

// Where Battlefield 3's code is in this process. The mod's addresses are bf3.exe's: most are written absolute (bf3.exe has no
// relocations and always loads at 0x400000), some as offsets from its base. In the campaign bf3.exe is the process's own program, so
// GetModuleHandleW(nullptr) was its base. Under Venice Unleashed the program is vu.exe and where BF3's image sits is not known yet
// (bf3-vr docs/VR-TOGETHER.md, gate G1): Base() asks for a module named bf3.exe first, then takes the program's, and Expected() says
// whether that base is the one the absolute addresses were read at. Pick() is the rule alone, for tools/togethertest.cpp.

#include <cstdint>

namespace gamebase {

constexpr uintptr_t kImageBase = 0x400000;  // bf3.exe's preferred and only base (no .reloc)

// named: the base of a module called bf3.exe (0: none); program: the process's own program's base.
constexpr uintptr_t Pick(uintptr_t named, uintptr_t program) { return named ? named : program; }

}  // namespace gamebase

#ifdef _WIN32
#include <windows.h>

namespace gamebase {

inline uintptr_t Base() {
    static const uintptr_t base = Pick(reinterpret_cast<uintptr_t>(GetModuleHandleW(L"bf3.exe")),
                                       reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)));
    return base;
}

// False when BF3's image isn't where the absolute addresses were read: every hook would land in the wrong place, so the mod stays off.
inline bool Expected() { return Base() == kImageBase; }

}  // namespace gamebase
#endif
