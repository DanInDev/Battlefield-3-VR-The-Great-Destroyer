// The infrared signal's check in the game (signalscope.h): found by its numbers on a thread of its own, its ZoomLevel 0 while an eye is at the scope.
#include "signalscope.h"

#include <windows.h>

#include <atomic>
#include <vector>

#include "aim.h"
#include "camera.h"
#include "log.h"
#include "scanthread.h"
#include "skin.h"

namespace signalscope {
namespace {

std::atomic<uintptr_t> g_place{0};  // the check's transform; 0 not found
bool g_given = false;               // its ZoomLevel reads 0 by us (the input's thread, as all below)
Seek g_seek;
Pulse g_pulse;
int g_loaded = -1;  // the rounds as last read
int g_saidGiven = 0;
unsigned long long g_checkedAt = 0;

// The check read again at its place: whether it's still there, and where its ZoomLevel is.
bool Still(uintptr_t place, int& zoomAt) {
    float f[kFloats];
    if (!place || !camera::SafeRead(place, f, sizeof(f)))
        return false;
    zoomAt = ZoomAt(f, true);
    return zoomAt >= 0;
}

// The game's committed PAGE_READWRITE memory and no other, as skin.cpp's own scans (what a Map hands out on AMD's cards is PAGE_WRITECOMBINE or
// PAGE_NOCACHE beside it: left out), read a copy at a time.
DWORD WINAPI Find(LPVOID) {
    ScanThread scanning(skin::Scans());  // (skin.cpp's count: one scan of the game's memory at a time, whoever's)
    const ULONGLONG began = GetTickCount64();
    const HANDLE self = GetCurrentProcess();
    std::vector<float> chunk(256 * 1024);
    const SIZE_T bytes = chunk.size() * sizeof(float);
    const auto own = reinterpret_cast<uintptr_t>(chunk.data());
    std::vector<uintptr_t> found;
    MEMORY_BASIC_INFORMATION info;
    for (uintptr_t at = 0x10000; VirtualQuery(reinterpret_cast<LPCVOID>(at), &info, sizeof(info)) == sizeof(info);) {
        const uintptr_t end = reinterpret_cast<uintptr_t>(info.BaseAddress) + info.RegionSize;
        if (info.State == MEM_COMMIT && info.Protect == PAGE_READWRITE)
            for (uintptr_t from = reinterpret_cast<uintptr_t>(info.BaseAddress); from + kFloats * sizeof(float) <= end;) {
                const SIZE_T want = end - from < bytes ? end - from : bytes;
                SIZE_T got = 0;
                if (!ReadProcessMemory(self, reinterpret_cast<LPCVOID>(from), chunk.data(), want, &got) || got < kFloats * sizeof(float))
                    break;
                const size_t places = Places(got / sizeof(float));
                for (size_t i = 0; i < places; ++i) {
                    if (!(std::fabs(chunk[i + 12] - kLight[0]) < kSame) || ZoomAt(&chunk[i], true) < 0)
                        continue;
                    const uintptr_t place = from + i * sizeof(float);
                    if ((place < own || place >= own + bytes) && found.size() < 8)
                        found.push_back(place);
                }
                if (got < want || want < bytes)
                    break;
                from += places * sizeof(float);
            }
        if (end <= at)
            break;
        at = end;
    }
    scanning.Foreground();
    if (found.size() == 1) {
        g_place.store(found[0], std::memory_order_release);
        Log("Signal: the infrared light's check found, %llu ms: with an eye at the M40A5's scope it asks for no zoom", GetTickCount64() - began);
    } else {
        Log("Signal: the infrared light's check %s (%zu places, %llu ms): the game's own zoom is pressed 0.7 s with the scope on the light",
            found.empty() ? "not found" : "not told apart: left alone", found.size(), GetTickCount64() - began);
    }
    return 0;
}

void Give(bool give) {
    if (give == g_given)
        return;
    const uintptr_t place = g_place.load(std::memory_order_acquire);
    int zoomAt = 0;
    if (!Still(place, zoomAt)) {
        if (place)
            g_place.store(0, std::memory_order_release);  // (another level or life: nothing there is ours any more)
        g_given = false;
        return;
    }
    const uint32_t level = give ? 0 : 1;
    if (WriteProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(place + zoomAt * sizeof(float)), &level, sizeof(level), nullptr)) {
        g_given = give;
        if (g_saidGiven < 4 && ++g_saidGiven <= 4)  // (each eye up to the scope and off it: the first two alone)
            Log("Signal: the infrared light's check %s", give ? "asks for no zoom now: an eye at the M40A5's scope" : "as the game has it again: the eye off the scope");
    }
}

}  // namespace

bool Frame(bool scope, int loaded, unsigned long long now) {
    float eye[3];
    const bool nest = skin::GameEyeWorld(eye) && AtNest(eye);
    if (g_place.load(std::memory_order_acquire) && now - g_checkedAt >= 1000) {
        g_checkedAt = now;
        int zoomAt = 0;
        if (!Still(g_place.load(std::memory_order_acquire), zoomAt))
            g_place.store(0, std::memory_order_release), g_given = false;
    }
    const bool found = g_place.load(std::memory_order_acquire) != 0;
    if (Look(g_seek, nest, found || skin::Scans().load(std::memory_order_acquire) > 0, now)) {  // (another scan under way, a gun's or this one: asked again next frame)
        skin::Scans().fetch_add(1, std::memory_order_acq_rel);  // (ScanThread counts it down)
        if (const HANDLE thread = CreateThread(nullptr, 0, Find, nullptr, 0, nullptr))
            CloseHandle(thread);
        else
            skin::Scans().fetch_sub(1, std::memory_order_acq_rel);
    }
    float yaw = 0.0f, pitch = 0.0f;
    const bool on = scope && nest && aim::LastWritten(yaw, pitch) && OnLight(eye, yaw, pitch, kAngle - 1.0f);
    const bool was = g_pulse.Now(now);
    const bool zoom = g_pulse.Zoom(on, found, now, on && AtLamp(eye, yaw, pitch), Shot(g_loaded, loaded));
    if (zoom && !was)
        Log("Signal: the scope on the infrared light %.1f s: the game's own zoom 0.7 s (its check %s, press %d; past %d, one each %.0f s)", static_cast<double>(now - g_pulse.since) / 1000.0,
            found ? "found" : "not found", g_pulse.count, Pulse::kQuick, static_cast<double>(Pulse::kSlowMs) / 1000.0);
    Give(scope && nest && !zoom);  // (as the game has it while its own zoom is pressed)
    return zoom;
}

void Idle() {
    if (g_given)
        Give(false);
    g_pulse.since = g_pulse.until = 0;
}

bool Pressing(unsigned long long now) { return g_pulse.Now(now); }

}  // namespace signalscope
