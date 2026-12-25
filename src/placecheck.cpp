#include "placecheck.h"

#include <windows.h>
#include <MinHook.h>

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <mutex>

#include "camera.h"
#include "gamebuild.h"
#include "log.h"
#include "placespot.h"

namespace {

// Read in vu_mem.exe, 2026-12-25 (docs/research/server-grenade.md). The check (thiscall: the world, the shot's start, the thing to be placed, the ground's
// point out, a byte "ground found" out, the soldier's transform; ret 18h), in order: a ray down for the ground (its rules at self+4: the ray's length +18h,
// the flatness +1Ch, a preview +20h, clear sky +21h), the ground's steepness, then boxes that must touch nothing (the overlap test, cdecl: the world, the
// box, its place, how many things it touched out, a filter).
constexpr gamebuild::Va kCheckAt = 0x00704C10, kOverlapAt = 0x005C6C20;
constexpr uint8_t kCheckStart[] = {0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0, 0x81, 0xEC, 0xF4, 0x01, 0x00, 0x00, 0x53, 0x56, 0x57, 0x8B};
constexpr uint8_t kOverlapStart[] = {0x83, 0xEC, 0x08, 0x8B, 0x4C, 0x24, 0x0C, 0x8B, 0x44, 0x24, 0x1C, 0x53, 0x8B, 0x5C, 0x24, 0x1C};

std::atomic<bool> g_on{false};
bool g_hooked = false, g_failed = false;

constexpr ULONGLONG kAimMs = 1500;
struct Aimed {
    ULONGLONG until = 0;
    placespot::Spot at;
    bool room = false, asked = false;
    placecheck::Answer answer = placecheck::Answer::kNone;
};
std::mutex g_aimLock;
Aimed g_aimed;

#if defined(_M_IX86)
using CheckFn = bool(__fastcall*)(void*, void*, void*, const float*, void*, float*, uint8_t*, const float*);
using OverlapFn = bool(__cdecl*)(void*, void*, const float*, int*, void*);
CheckFn g_check = nullptr;
OverlapFn g_overlap = nullptr;
thread_local bool t_inside = false;
thread_local const float* t_roomGround = nullptr;  // a man's room asked for on that ground, on t_roomAxes' turn (the soldier's transform)
thread_local const float* t_roomAxes = nullptr;
thread_local int t_roomTouched = 0;
thread_local int t_boxes = 0;
thread_local int t_touched = 0;
char t_tried[160] = {};
thread_local float t_place[16] = {}, t_box[8] = {};
ULONGLONG g_last = 0;
int g_lastAnswer = -1;

bool __cdecl OverlapHook(void* world, void* box, const float* place, int* touched, void* filter) {
    const bool done = g_overlap(world, box, place, touched, filter);
    if (t_roomGround && filter) {
        // (inside the check, at its second box test: that one's filter, on the check's stack, leaves the player's own body out; the first has none and
        // touched it, 2026-12-25. A place the game takes always comes by the second)
        alignas(16) float room[8] = {-0.35f, 0.2f, -0.35f, 0.0f, 0.35f, 2.0f, 0.35f, 0.0f};  // (the beacon's own, as the game's other check asks for it)
        alignas(16) float at[16];
        std::memcpy(at, t_roomAxes, sizeof(at));
        for (int k = 0; k < 3; ++k)
            at[12 + k] = t_roomGround[k];
        at[13] += (room[1] + room[5]) * 0.5f;  // (the place is the box's middle: only its size is read from the box)
        t_roomGround = nullptr;
        if (!g_overlap(world, room, at, &t_roomTouched, filter))
            t_roomTouched = -1;
    }
    if (t_inside) {
        ++t_boxes;
        std::memcpy(t_place, place, sizeof(t_place));
        std::memcpy(t_box, box, sizeof(t_box));
        t_touched = done ? *touched : -1;
        if (t_touched > 0) {
            // The same box moved along the soldier's own axes (its place's rows: left, up, forward): what it touches there.
            constexpr float kMoves[][2] = {{0.0f, 0.25f}, {0.0f, 0.5f}, {0.0f, 0.75f}, {0.0f, 1.0f}, {0.6f, 0.0f}, {-0.6f, 0.0f}, {0.0f, -0.25f}, {0.0f, -1.0f}};
            int at = 0;
            for (const auto& m : kMoves) {
                alignas(16) float moved[16];
                std::memcpy(moved, place, sizeof(moved));
                for (int k = 0; k < 3; ++k)
                    moved[12 + k] += moved[k] * m[0] + moved[8 + k] * m[1];
                int n = 0;
                g_overlap(world, box, moved, &n, filter);
                at += sprintf_s(t_tried + at, sizeof(t_tried) - at, " %+.2f/%+.2f:%d", m[0], m[1], n);
            }
        }
    }
    return done;
}

// The game's check at start; room: with its box round the player left out (its preview word on for the while: the game's own data, this thread's to read),
// and a man's room at the place itself asked for instead.
bool Ask(void* self, void* world, const float* start, void* thing, float* ground, uint8_t* found, const float* soldier, bool room) {
    if (!room)
        return g_check(self, nullptr, world, start, thing, ground, found, soldier);
    uint8_t* preview = *reinterpret_cast<uint8_t**>(reinterpret_cast<uintptr_t>(self) + 4) + 0x20;
    const uint8_t was = *preview;
    *preview = 1;
    t_roomGround = ground, t_roomAxes = soldier, t_roomTouched = 0;
    const bool yes = g_check(self, nullptr, world, start, thing, ground, found, soldier);
    t_roomGround = nullptr;
    *preview = was;
    return yes && !t_roomTouched;
}

bool __fastcall CheckHook(void* self, void*, void* world, const float* start, void* thing, float* ground, uint8_t* found, const float* soldier) {
    alignas(16) float at[4];
    bool room = false;
    {
        std::lock_guard<std::mutex> lock(g_aimLock);
        if (GetTickCount64() < g_aimed.until) {
            std::memcpy(at, start, sizeof(at));
            const auto place = [&](const placespot::Spot& s) {
                float w[3];
                placespot::World(soldier, s, w);
                at[0] = w[0], at[2] = w[2];  // (the height stays the shot's)
            };
            place(g_aimed.at);
            start = at;
            room = g_aimed.room;
            if (!g_aimed.asked) {
                g_aimed.asked = true;
                const auto free = [&](const placespot::Spot& s) {
                    place(s);
                    return Ask(self, world, at, thing, ground, found, soldier, room);
                };
                placespot::Spot other;
                if (free(g_aimed.at)) {
                    g_aimed.answer = placecheck::Answer::kThere;
                } else if (placespot::Nearest(g_aimed.at, free, other)) {
                    g_aimed.answer = placecheck::Answer::kElsewhere;
                    g_aimed.at = other;
                } else {
                    g_aimed.answer = placecheck::Answer::kRefused;
                }
                if (g_on) {
                    // (what stands round the hand: a line a row, ahead to behind, left to right, 25 cm apart: . room, # something there, - no ground for it)
                    for (int row = 4; row >= -2; --row) {
                        char line[16] = {};
                        for (int col = 0; col < 9; ++col) {
                            t_roomTouched = 0;
                            line[col] = free({g_aimed.at.left + (4 - col) * 0.25f, g_aimed.at.ahead + row * 0.25f}) ? '.' : t_roomTouched ? '#' : '-';
                        }
                        Log("Place check: room %+.2f ahead of the place: %s", row * 0.25f, line);
                    }
                }
                place(g_aimed.at);
                *found = 0;
            }
        }
    }
    if (!g_on)
        return Ask(self, world, start, thing, ground, found, soldier, room);
    t_inside = true;
    t_boxes = 0;
    t_touched = 0;
    t_tried[0] = 0;
    const bool yes = Ask(self, world, start, thing, ground, found, soldier, room);
    t_inside = false;
    // (each frame while a preview shows: once a second, or when the answer turns)
    const ULONGLONG now = GetTickCount64();
    if (yes == (g_lastAnswer == 1) && g_lastAnswer >= 0 && now - g_last < 1000)
        return yes;
    g_last = now;
    g_lastAnswer = yes;
    const float* feet = soldier + 12;
    const char* why = yes ? "takes it" : !thing ? "refused: nothing to place" : !*found ? "refused: no ground below the start" :
                      t_touched > 0 ? "refused: something in the way" : t_boxes ? "refused: the box test failed" : "refused: the ground is too steep, or not ground";
    Log("Place check: the game %s; start (%.2f %.2f %.2f) from the feet, the ground %.2f from them; boxes tried %d, touched %d; the box moved left/ahead:%s", why, start[0] - feet[0],
        start[1] - feet[1], start[2] - feet[2], *found ? ground[1] - feet[1] : NAN, t_boxes, t_touched, t_tried);
    if (t_boxes)
        Log("Place check: the box asked for: its place (%.2f %.2f %.2f) from the feet, forward (%.2f %.2f %.2f); (%.2f %.2f %.2f) and (%.2f %.2f %.2f); feet (%.2f %.2f %.2f), forward (%.2f %.2f %.2f)",
            t_place[12] - feet[0], t_place[13] - feet[1], t_place[14] - feet[2], t_place[8], t_place[9], t_place[10], t_box[0], t_box[1], t_box[2], t_box[4],
            t_box[5], t_box[6], feet[0], feet[1], feet[2], soldier[8], soldier[9], soldier[10]);
    return yes;
}
#endif

bool SameCode(const gamebuild::Va& at, const uint8_t* code, size_t size) {
    uint8_t now[16];
    return size <= sizeof(now) && camera::SafeRead(at, now, size) && gamebuild::Same(gamebuild::Key(at), code, now, size);
}

void Hook() {
    if (g_hooked || g_failed)
        return;
    g_failed = true;
#if defined(_M_IX86)
    if (!SameCode(kCheckAt, kCheckStart, sizeof(kCheckStart)) || !SameCode(kOverlapAt, kOverlapStart, sizeof(kOverlapStart))) {
        Log("Place check: the game's code isn't as read: not hooked");
        return;
    }
    if (MH_CreateHook(gamebuild::Ptr(kCheckAt), reinterpret_cast<void*>(&CheckHook), reinterpret_cast<void**>(&g_check)) != MH_OK ||
        MH_CreateHook(gamebuild::Ptr(kOverlapAt), reinterpret_cast<void*>(&OverlapHook), reinterpret_cast<void**>(&g_overlap)) != MH_OK ||
        MH_EnableHook(gamebuild::Ptr(kOverlapAt)) != MH_OK || MH_EnableHook(gamebuild::Ptr(kCheckAt)) != MH_OK) {
        MH_DisableHook(gamebuild::Ptr(kCheckAt));
        MH_DisableHook(gamebuild::Ptr(kOverlapAt));
        Log("Place check: couldn't be hooked");
        return;
    }
    g_hooked = true;
    g_failed = false;
    Log("Place check: hooked; each check of a spot is logged");
#endif
}

}  // namespace

namespace placecheck {

void SetLog(bool on) {
    if (on)
        Hook();
    g_on = on;
}

void Aim(float left, float ahead, bool room) {
    Hook();
    std::lock_guard<std::mutex> lock(g_aimLock);
    g_aimed = Aimed{};
    g_aimed.at = {left, ahead};
    g_aimed.room = room;
    g_aimed.until = GetTickCount64() + kAimMs;
}

Answer Answered(float& left, float& ahead) {
    std::lock_guard<std::mutex> lock(g_aimLock);
    const Answer a = g_aimed.answer;
    g_aimed.answer = Answer::kNone;
    if (a == Answer::kElsewhere)
        left = g_aimed.at.left, ahead = g_aimed.at.ahead;
    return a;
}

}
