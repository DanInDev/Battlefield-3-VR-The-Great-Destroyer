// Research for issue #66 (others' arms phasing on simulation frames): find where the game keeps another soldier's pose, so the
// code that builds the drawn pose from it can be found with a write watch (camera::SetResearchWatch). The bfvr-sync client writes
// a marker into one bone's local translation (set mark on); weapon.txt "posescan x y z" lists every place in the game's writable
// memory holding those three floats one after the other. Read only.
#include "posehunt.h"

#include "log.h"

#include <windows.h>

#include <cmath>
#include <cstdint>

namespace {

struct Wanted {
    float v[3];
};

bool Close(float a, float b) {
    return std::fabs(a - b) < 1e-4f;
}

// One region's matches logged; a page freed under the scan ends that region's (SEH, so no C++ objects in here).
void ScanRegion(const float* f, size_t n, const Wanted& want, uintptr_t start, size_t size, int& found) {
    __try {
        for (size_t i = 0; i + 2 < n && found < 24; ++i) {
            if (Close(f[i], want.v[0]) && Close(f[i + 1], want.v[1]) && Close(f[i + 2], want.v[2])) {
                ++found;
                Log("Pose scan: %08X (region %08X, %u KB)", static_cast<unsigned>(reinterpret_cast<uintptr_t>(f + i)),
                    static_cast<unsigned>(start), static_cast<unsigned>(size / 1024));
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}

DWORD WINAPI ScanThread(LPVOID param) {
    const Wanted want = *static_cast<Wanted*>(param);
    delete static_cast<Wanted*>(param);
    int found = 0;
    size_t scanned = 0;
    uintptr_t at = 0x10000;
    MEMORY_BASIC_INFORMATION mbi{};
    while (found < 24 && VirtualQuery(reinterpret_cast<void*>(at), &mbi, sizeof(mbi)) == sizeof(mbi)) {
        const uintptr_t start = reinterpret_cast<uintptr_t>(mbi.BaseAddress), size = mbi.RegionSize;
        const bool writable = mbi.State == MEM_COMMIT && !(mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) &&
                              (mbi.Protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE | PAGE_WRITECOPY));
        if (writable) {
            scanned += size;
            ScanRegion(reinterpret_cast<const float*>(start), size / sizeof(float), want, start, size, found);
        }
        if (start + size <= at)
            break;
        at = start + size;
    }
    Log("Pose scan: (%.4f %.4f %.4f) found %d times in %u MB", want.v[0], want.v[1], want.v[2], found,
        static_cast<unsigned>(scanned >> 20));
    return 0;
}

}  // namespace

namespace posehunt {

void Scan(float x, float y, float z) {
    auto* want = new Wanted{{x, y, z}};
    if (HANDLE t = CreateThread(nullptr, 0, ScanThread, want, 0, nullptr))
        CloseHandle(t);
    else
        delete want;
}

}  // namespace posehunt
