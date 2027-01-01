// Others' VR poses kept through the animation (issue #66). The bfvr-sync client writes a VR player's arms, gun and head into his
// soldier's local pose each frame (SetLocalTransform), with a scale of 1.0001 as a tag (invisible). On a simulation frame the
// game's animation then puts its own pose back, and the drawn pose is built from that before any Lua hook runs again: the arms
// phased in and out on one frame in four (docs/TOGETHER.md). The animation's last step for one character is 0x00520740 (VU's
// client, which is BF3's own image at 0x400000): it copies the blended animation into the character's local pose, one
// QuatTransform (translation + scale, rotation; 0x20 bytes) per bone, at [pose object + 0xFC], for byte [job + 0x24] bones.
// Found 2026-12-14 by a marker written from Lua (posehunt.h) and a write watch on it (camera::SetResearchWatch): the game's
// only writer of that array was 0x005207CD's store. Hooked here: before the copy, the bones carrying the tag are remembered;
// after it, the ones the animation overwrote are put back, tagged 1.0002 (so a value we put back is never taken for a fresh
// write of Lua's: what Lua stops writing falls back to the animation after kFreshMs). Together mode only.
#include "remotepose.h"

#include "camera.h"
#include "log.h"
#include "togetherpolicy.h"

#include <windows.h>

#include <MinHook.h>

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <mutex>
#include <unordered_map>

namespace {

constexpr uintptr_t kCopyAt = 0x00520740;
// push ebp; mov ebp, esp; and esp, -16; sub esp, 1E4h; push ebx; push esi; mov esi, [ebp+0Ch] (as read from VU's client).
constexpr uint8_t kCopyStart[] = {0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0, 0x81, 0xEC, 0xE4, 0x01, 0x00, 0x00, 0x53, 0x56, 0x8B, 0x75};
constexpr uintptr_t kPoseArray = 0xFC;  // pose object: its local pose array
constexpr uintptr_t kBoneCount = 0x24;  // job: the bones copied (a byte)
constexpr float kTagFresh = 1.0001f, kTagKept = 1.0002f;
constexpr ULONGLONG kFreshMs = 250;

bool Tagged(float scale, float tag) {
    return std::fabs(scale - tag) < 0.00003f;
}

struct Kept {
    float v[256][8];
    ULONGLONG at[256];
};

using CopyFn = void(__cdecl*)(void* job, uint8_t* pose);
CopyFn g_original = nullptr;
std::mutex g_mutex;
std::unordered_map<uintptr_t, std::unique_ptr<Kept>> g_kept;  // by pose array
std::atomic<long> g_calls{0}, g_tagged{0}, g_restored{0};
std::atomic<bool> g_on{true};
std::atomic<int> g_lastCount{0};
char g_lastTagged[160] = {};  // (the last tagged copy's bones, for the log; written under g_mutex)
bool g_tried = false, g_hooked = false;

// Research (weapon.txt "posewho 1", #24): every pose copied in the last second, once a second: whose is a seated soldier's.
struct Seen {
    uintptr_t job, bones;
    int count;
    long copies;
    ULONGLONG taggedAt;
    float neck[4], head[4];
};
std::atomic<bool> g_who{false};
std::unordered_map<uintptr_t, Seen> g_seen;  // by bone array; under g_mutex

void NoteSeen(void* job, uint8_t* pose, const float* bones, int count, bool tagged, ULONGLONG now) {
    std::lock_guard lock(g_mutex);
    Seen& s = g_seen[reinterpret_cast<uintptr_t>(bones)];  // (the pose and the job are on the worker's stack)
    s.job = reinterpret_cast<uintptr_t>(job), s.bones = reinterpret_cast<uintptr_t>(pose), s.count = count, ++s.copies;
    if (tagged)
        s.taggedAt = now;
    if (count > 45) {
        std::memcpy(s.neck, bones + 8 * 43 + 4, sizeof(s.neck));
        std::memcpy(s.head, bones + 8 * 45 + 4, sizeof(s.head));
    }
}

void SayWho(ULONGLONG now) {
    std::lock_guard lock(g_mutex);
    for (auto it = g_seen.begin(); it != g_seen.end();) {
        Seen& s = it->second;
        if (!s.copies) {
            it = g_seen.erase(it);
            continue;
        }
        Log("Pose who: bones %08X job %08X pose %08X count %d copies %ld tagged %s head %.3f %.3f %.3f %.3f neck %.3f %.3f %.3f %.3f",
            static_cast<unsigned>(it->first), static_cast<unsigned>(s.job), static_cast<unsigned>(s.bones), s.count, s.copies,
            s.taggedAt && now - s.taggedAt < 1500 ? "now" : s.taggedAt ? "before" : "never", s.head[0], s.head[1], s.head[2], s.head[3], s.neck[0],
            s.neck[1], s.neck[2], s.neck[3]);
        s.copies = 0;
        ++it;
    }
}

void __cdecl CopyHook(void* job, uint8_t* pose) {
    if (!g_on.load(std::memory_order_relaxed)) {
        g_original(job, pose);
        return;
    }
    g_calls.fetch_add(1, std::memory_order_relaxed);
    const int count = *(reinterpret_cast<uint8_t*>(job) + kBoneCount);
    float* bones = *reinterpret_cast<float**>(pose + kPoseArray);
    if (!bones || count <= 0) {
        g_original(job, pose);
        return;
    }
    const ULONGLONG now = GetTickCount64();
    bool known = false;
    long tagged = 0;
    {
        std::lock_guard lock(g_mutex);
        auto found = g_kept.find(reinterpret_cast<uintptr_t>(bones));
        for (int i = 0; i < count; ++i) {
            const float* b = bones + 8 * i;
            if (!Tagged(b[3], kTagFresh))
                continue;
            if (found == g_kept.end()) {
                auto made = std::make_unique<Kept>();
                std::memset(made->at, 0, sizeof(made->at));
                found = g_kept.emplace(reinterpret_cast<uintptr_t>(bones), std::move(made)).first;
            }
            std::memcpy(found->second->v[i], b, sizeof(float) * 8);
            found->second->at[i] = now;
            if (tagged == 0)
                g_lastTagged[0] = 0;
            const size_t used = std::strlen(g_lastTagged);
            if (used + 6 < sizeof(g_lastTagged))
                std::snprintf(g_lastTagged + used, sizeof(g_lastTagged) - used, " %d", i);
            ++tagged;
        }
        if (tagged)
            g_lastCount = count;
        known = found != g_kept.end();
    }
    g_original(job, pose);
    if (g_who.load(std::memory_order_relaxed))
        NoteSeen(job, pose, bones, count, tagged != 0, now);
    if (!known)
        return;
    g_tagged.fetch_add(tagged, std::memory_order_relaxed);
    long restored = 0;
    std::lock_guard lock(g_mutex);
    const auto still = g_kept.find(reinterpret_cast<uintptr_t>(bones));  // (looked up again: OnFrame, another thread, may have dropped it meanwhile)
    if (still == g_kept.end())
        return;
    const Kept* kept = still->second.get();
    for (int i = 0; i < count; ++i) {
        if (!kept->at[i] || now - kept->at[i] > kFreshMs)
            continue;
        float* b = bones + 8 * i;
        if (Tagged(b[3], kTagFresh))
            continue;
        std::memcpy(b, kept->v[i], sizeof(float) * 8);
        b[3] = kTagKept;
        ++restored;
    }
    g_restored.fetch_add(restored, std::memory_order_relaxed);
}

void Install() {
    g_tried = true;
    if (togetherpolicy::Current() != togetherpolicy::Mode::kTogether)
        return;
#if defined(_M_IX86)
    uint8_t now[sizeof(kCopyStart)] = {};
    if (!camera::SafeRead(kCopyAt, now, sizeof(now)) || std::memcmp(now, kCopyStart, sizeof(now)) != 0) {
        Log("Remote poses: the animation's copy at %08X isn't as read: not hooked", static_cast<unsigned>(kCopyAt));
        return;
    }
    if (MH_CreateHook(reinterpret_cast<void*>(kCopyAt), reinterpret_cast<void*>(&CopyHook), reinterpret_cast<void**>(&g_original)) != MH_OK ||
        MH_EnableHook(reinterpret_cast<void*>(kCopyAt)) != MH_OK) {
        Log("Remote poses: hooking %08X failed", static_cast<unsigned>(kCopyAt));
        return;
    }
    g_hooked = true;
    Log("Remote poses: the animation's copy hooked (%08X): others' tagged bones kept through it", static_cast<unsigned>(kCopyAt));
#endif
}

}  // namespace

namespace remotepose {

void OnFrame() {
    if (!g_tried)
        Install();
    if (!g_hooked)
        return;
    static ULONGLONG s_last = 0;
    const ULONGLONG now = GetTickCount64();
    if (now - s_last < 1000)
        return;
    s_last = now;
    if (g_who.load())
        SayWho(now);
    const long calls = g_calls.exchange(0), tagged = g_tagged.exchange(0), restored = g_restored.exchange(0);
    size_t poses = 0;
    char last[sizeof(g_lastTagged)] = {};
    {
        std::lock_guard lock(g_mutex);
        std::memcpy(last, g_lastTagged, sizeof(last));
        // (arrays not tagged for a while: forgotten, the game reuses the memory)
        for (auto it = g_kept.begin(); it != g_kept.end();) {
            bool fresh = false;
            for (ULONGLONG at : it->second->at)
                fresh |= at && now - at < 5000;
            it = fresh ? std::next(it) : g_kept.erase(it);
        }
        poses = g_kept.size();
    }
    if (tagged || restored)
        Log("Remote poses: %ld copies, %ld tagged bones seen, %ld put back over the animation, %zu poses kept%s; the last tagged copy, of %d "
            "bones:%s",
            calls, tagged, restored, poses, g_on.load() ? "" : " (off)", g_lastCount.load(), last);
}

void SetOn(bool on) {
    g_on = on;
    Log("Remote poses: %s", on ? "on" : "off (the animation's own pose drawn on simulation frames)");
}

void SetWho(bool on) {
    if (g_who.exchange(on) != on)
        Log("Pose who: %s", on ? "on" : "off");
}

}  // namespace remotepose
