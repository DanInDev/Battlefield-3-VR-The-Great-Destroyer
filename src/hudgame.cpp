#include "hudgame.h"

#include <windows.h>
#include <MinHook.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>

#include "ammo.h"
#include "camera.h"
#include "gamebuild.h"
#include "hudplace.h"
#include "hudplacerun.h"
#include "input.h"
#include "log.h"
#include "menustate.h"
#include "mountseat.h"
#include "nametagsrun.h"
#include "overlay.h"
#include "togetherpolicy.h"

namespace {

using namespace hudplace;

// (The answer in eax whole, as each left it: its callers look at al.)
using CountFn = uint32_t(__fastcall*)(void* self, void* edx, int slot, int* out, uint32_t onFoot);
using TagPlaceFn = uint32_t(__fastcall*)(void* self, void* edx, void* tag, float* xy, float* second, float* distance);
using TagFlyFn = uint32_t(__fastcall*)(void* tag, void* edx, float seconds, float* xy, int scale);

CountFn g_loaded = nullptr, g_spare = nullptr;
TagPlaceFn g_place = nullptr;
TagFlyFn g_fly = nullptr;

// Whether each pair answers or only passes through, whether the squad's names are left out; the tags' pixels to the layout (weapon.txt "hudtagfit").
std::atomic<bool> g_countOn{false}, g_tagsOn{false}, g_namesOut{false};
std::atomic<float> g_fit[4] = {1.0f, 1.0f, 0.0f, 0.0f};

// What the HUD was last told of a slot, for the log: the tick << 32 | the game's own << 16 | what was shown. 0 none.
constexpr int kSlots = 10;
std::atomic<uint64_t> g_told[2][kSlots] = {};

int Shown(int which, int slot, uint32_t onFoot, int game) {
    int loaded = -1, spare = -1;
    const bool known = ammo::HudRounds(slot, loaded, spare);
    const int shown = CountShown(true, (onFoot & 0xFF) != 0, true, game, known, which ? spare : loaded);
    if (slot >= 0 && slot < kSlots && known)
        g_told[which][slot].store(static_cast<uint64_t>(GetTickCount() | 1u) << 32 | static_cast<uint64_t>(std::clamp(game, 0, 0xFFFF)) << 16 |
                                      static_cast<uint64_t>(std::clamp(shown, 0, 0xFFFF)),
                                  std::memory_order_relaxed);
    return shown;
}

uint32_t __fastcall LoadedHook(void* self, void* edx, int slot, int* out, uint32_t onFoot) {
    const uint32_t r = g_loaded(self, edx, slot, out, onFoot);
    if ((r & 0xFF) && out && g_countOn.load(std::memory_order_relaxed))
        *out = Shown(0, slot, onFoot, *out);
    return r;
}

uint32_t __fastcall SpareHook(void* self, void* edx, int slot, int* out, uint32_t onFoot) {
    const uint32_t r = g_spare(self, edx, slot, out, onFoot);
    if ((r & 0xFF) && out && g_countOn.load(std::memory_order_relaxed))
        *out = Shown(1, slot, onFoot, *out);
    return r;
}

// The tag whose place was just worked out on this thread, till its way there is known: the updater asks for the two one after the other.
struct Pending {
    const void* tag = nullptr;
    bool ahead = false;
    bool name = false;  // a squad man's
    TagRead read;
};
thread_local Pending t_pending;

// The components the tags belong to, by the type of their data (hudplace.h), each looked at once; the types met, for the log.
struct Layer {
    uint32_t self = 0, vtable = 0, data = 0;
    bool names = false;
};
constexpr int kLayers = 16;
SRWLOCK g_typeLock = SRWLOCK_INIT;
char g_types[kLayers][48] = {};
int g_typeCount = 0;
std::atomic<uint32_t> g_namesPut{0};

bool LayerWords(const void* self, Layer& l) {
    __try {
        l.self = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(self));
        l.vtable = static_cast<const uint32_t*>(self)[0];
        l.data = static_cast<const uint32_t*>(self)[1];
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// Whether the tags of this component are the squad's names.
bool NamesOf(const void* self) {
    thread_local Layer t_layers[kLayers] = {};
    thread_local int t_next = 0;
    Layer l;
    if (!LayerWords(self, l))
        return false;
    for (const Layer& k : t_layers)
        if (k.self == l.self && k.vtable == l.vtable && k.data == l.data)
            return k.names;
    char type[48] = "";
    if (!TypeName([](uint32_t va, uint8_t* out, size_t n) { return camera::SafeRead(va, out, n); }, l.data, type, sizeof(type)))
        std::memcpy(type, "?", 2);
    l.names = IsNames(type);
    t_layers[t_next] = l;
    t_next = (t_next + 1) % kLayers;
    AcquireSRWLockExclusive(&g_typeLock);
    int i = 0;
    while (i < g_typeCount && std::strcmp(g_types[i], type) != 0)
        ++i;
    if (i == g_typeCount && g_typeCount < kLayers)
        std::memcpy(g_types[g_typeCount++], type, sizeof(type));
    ReleaseSRWLockExclusive(&g_typeLock);
    return l.names;
}

// Where the game keeps the address of what has the interface's rectangle (0 not known), and the rectangle and the tags' layer as last read, for the log.
std::atomic<uint32_t> g_rectAt{0};
std::atomic<uint64_t> g_rectSeen{0};  // (left, top, width, height: a word each)
std::atomic<uint32_t> g_layerSeen{0};

bool ReadTag(const void* self, const void* tag, TagRead& r) {
    __try {
        const auto* t = static_cast<const uint8_t*>(tag);
        const auto* s = static_cast<const uint8_t*>(self);
        if (t[kTagTarget] || t[kTagStill])
            return false;  // (a target's box, or one the game doesn't move)
        const auto* data = *reinterpret_cast<const uint8_t* const*>(s + 4);
        if (!data)
            return false;
        std::memcpy(r.matrix, t + kTagMatrix, sizeof(r.matrix));
        std::memcpy(&r.up, t + kTagUp, 4);
        r.edge = t[kTagEdge] != 0;
        std::memcpy(&r.wide, s + kLayerWide, 4), std::memcpy(&r.high, s + kLayerHigh, 4);
        std::memcpy(&r.across, data + kDataAcross, 4), std::memcpy(&r.down, data + kDataUp, 4);
        std::memcpy(&r.half, data + kDataHigh, 4), std::memcpy(&r.point, data + kDataPoint, 4);
        r.left = r.rectWide = r.rectHigh = 0.0f;
        const uint32_t global = g_rectAt.load(std::memory_order_relaxed);
        if (const auto* has = global ? *reinterpret_cast<const uint8_t* const*>(static_cast<uintptr_t>(global)) : nullptr) {
            uint16_t rect[4];
            std::memcpy(rect, has + kRectIn, sizeof(rect));
            r.left = rect[0], r.rectWide = rect[2], r.rectHigh = rect[3];
            uint64_t all;
            std::memcpy(&all, rect, sizeof(all));
            g_rectSeen.store(all, std::memory_order_relaxed);
            g_layerSeen.store(static_cast<uint32_t>(std::clamp(r.wide, 0.0f, 65535.0f)) << 16 | static_cast<uint32_t>(std::clamp(r.high, 0.0f, 65535.0f)), std::memory_order_relaxed);
        }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

uint32_t __fastcall PlaceHook(void* self, void* edx, void* tag, float* xy, float* second, float* distance) {
    const uint32_t r = g_place(self, edx, tag, xy, second, distance);
    Pending& p = t_pending;
    p.tag = nullptr;
    if (tag && g_tagsOn.load(std::memory_order_relaxed)) {
        p.name = NamesOf(self);
        p.ahead = (r & 0xFF) != 0;
        if (ReadTag(self, tag, p.read))
            p.tag = tag;
        else if (p.name)
            p.tag = tag, p.read = TagRead{};  // (left out all the same: nothing of what is read is needed for it)
    }
    return r;
}

uint32_t __fastcall FlyHook(void* tag, void* edx, float seconds, float* xy, int scale) {
    const uint32_t r = g_fly(tag, edx, seconds, xy, scale);
    Pending& p = t_pending;
    if (!p.tag || p.tag != tag || !xy)
        return r;
    p.tag = nullptr;
    if (!p.ahead && !(r & 0xFF))
        return r;  // (behind, and not on its way any more: the updater draws nothing of it)
    if (p.name && g_namesOut.load(std::memory_order_relaxed)) {
        // A squad man's name, left out: the updater's own copy of the place goes far off the picture. What the tag itself keeps isn't touched.
        xy[0] = OutAcross(p.read.rectWide > 0.0f ? p.read.rectWide : p.read.wide);
        g_namesPut.fetch_add(1, std::memory_order_relaxed);
        return r;
    }
    const float fit[4] = {g_fit[0].load(std::memory_order_relaxed), g_fit[1].load(std::memory_order_relaxed), g_fit[2].load(std::memory_order_relaxed),
                          g_fit[3].load(std::memory_order_relaxed)};
    Tag t;
    if (MakeTag(p.read, xy, fit, t)) {
        t.id = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(tag));
        t.at = GetTickCount();
        AddTag(t, p.read.rectWide > 0.0f ? p.read.rectWide : p.read.wide, p.read.rectHigh > 0.0f ? p.read.rectHigh : p.read.high);
    }
    return r;
}

struct Hooked {
    int place;
    void* hook;
    void** original;
};

// Two of the game's functions hooked, both or neither.
bool HookPair(unsigned places, const Hooked (&hooks)[2], const char* what, const char* else_) {
    const gamebuild::Build build = gamebuild::Current();
    uint32_t at = 0;
    if (const char* wrong = NotAsRead(build, places, [](uint32_t va, uint8_t* out, size_t n) { return camera::SafeRead(va, out, n); }, &at)) {
        Log("HUD place: the game's code isn't as read (%s, at %08X): %s not hooked, %s", wrong, at, what, else_);
        return false;
    }
    const auto target = [&](int place) { return reinterpret_cast<void*>(static_cast<uintptr_t>(At(build, place))); };
    const char* failed = nullptr;
    for (const Hooked& h : hooks)
        if (!failed && (MH_CreateHook(target(h.place), h.hook, h.original) != MH_OK || !*h.original))
            failed = kPlaces[h.place].what;
    for (const Hooked& h : hooks)
        if (!failed && MH_EnableHook(target(h.place)) != MH_OK)
            failed = kPlaces[h.place].what;
    if (failed) {
        for (const Hooked& h : hooks)
            MH_DisableHook(target(h.place));
        Log("HUD place: %s couldn't be hooked: %s not hooked, %s", failed, what, else_);
        return false;
    }
    Log("HUD place: %s hooked (at %08X and %08X)", what, At(build, hooks[0].place), At(build, hooks[1].place));
    return true;
}

// The log's lines on the count: a slot's first number that isn't the game's, and with "hudlog 1" each change of it.
void SayCount(bool each) {
    static uint32_t s_said[kSlots] = {};  // (the last said: loaded shown << 16 | the game's own; ~0 none)
    static bool s_first[kSlots] = {};
    const uint32_t now = GetTickCount();
    for (int slot = 0; slot < kSlots; ++slot) {
        const uint64_t loaded = g_told[0][slot].load(std::memory_order_relaxed), spare = g_told[1][slot].load(std::memory_order_relaxed);
        if (!loaded || now - static_cast<uint32_t>(loaded >> 32) > 1000)
            continue;
        const int shown = static_cast<int>(loaded & 0xFFFF), game = static_cast<int>(loaded >> 16 & 0xFFFF);
        const uint32_t packed = static_cast<uint32_t>(shown) << 16 | static_cast<uint32_t>(game);
        if (packed == s_said[slot] && s_first[slot])
            continue;
        if (!(each || (!s_first[slot] && shown != game)))
            continue;
        s_first[slot] = true, s_said[slot] = packed;
        Log("HUD count: slot %d shows %d, the game's %d; spare %d, the game's %d%s", slot, shown, game, spare ? static_cast<int>(spare & 0xFFFF) : -1,
            spare ? static_cast<int>(spare >> 16 & 0xFFFF) : -1, each ? "" : " (said once)");
    }
}

}  // namespace

namespace hudgame {

void OnPresent() {
    if (!togetherpolicy::On(togetherpolicy::Feature::kCampaignHud))  // (the campaign's alone: docs/UPSTREAM-SYNC.md)
        return;
    static bool s_was = false, s_countTried = false, s_countIn = false, s_tagsTried = false, s_tagsIn = false;
    const int wants = hudplace::Wants();
    if (!wants && !s_was)
        return;
    s_was = wants != 0;
    if (gamebuild::Known()) {
        if ((wants & kWantsCount) && !s_countTried) {
            s_countTried = true;
            const Hooked pair[2] = {{kLoadedAt, reinterpret_cast<void*>(&LoadedHook), reinterpret_cast<void**>(&g_loaded)},
                                    {kSpareAt, reinterpret_cast<void*>(&SpareHook), reinterpret_cast<void**>(&g_spare)}};
            s_countIn = HookPair(kCountPlaces, pair, "the HUD's rounds", "the game's own count shown");
        }
        if ((wants & kWantsTags) && !s_tagsTried) {
            s_tagsTried = true;
            const Hooked pair[2] = {{kTagPlaceAt, reinterpret_cast<void*>(&PlaceHook), reinterpret_cast<void**>(&g_place)},
                                    {kTagFlyAt, reinterpret_cast<void*>(&FlyHook), reinterpret_cast<void**>(&g_fly)}};
            s_tagsIn = HookPair(kTagPlaces, pair, "the world's tags", "the markers far away where the layout has them, the squad's names the game's own");
            if (uint32_t global = 0; s_tagsIn && camera::SafeRead(At(gamebuild::Current(), kRectAt) + kRectGlobal, &global, sizeof(global)))
                g_rectAt.store(global, std::memory_order_relaxed);
        }
    }
    const bool counts = s_countIn && (wants & kWantsCount), tags = s_tagsIn && (wants & kWantsTags);
    if (counts)
        ammo::PublishHud();
    g_countOn.store(counts, std::memory_order_relaxed);
    const Words w = CurrentWords();
    for (int i = 0; i < 4; ++i)
        g_fit[i].store(w.fit[i], std::memory_order_relaxed);
    const bool jet = mountseat::Jet() != jetseat::Kind::kNone;
    g_namesOut.store(tags && !Names(w) && !jet, std::memory_order_relaxed);
    g_tagsOn.store(tags, std::memory_order_relaxed);
    nametags::OnPresent(jet || !Draws(w) || w.markers <= 0 ? nametags::kAsBefore : Names(w) ? nametags::kShown : nametags::kLeftOut, overlay::HudInEyes(),
                        input::InCutscene(), w.log != 0);
    Play play;
    play.jet = jet;
    play.scene = input::InCutscene();
    play.onFoot = input::OnFoot() == 1;
    play.seatPlay = input::OnFoot() == 0 && !menustate::Up();
    play.qte = input::QteAnyLive();
    play.tagsRead = tags;
    SetPlay(play);
    if (counts)
        SayCount(w.log != 0);
    if (tags) {
        static int s_typesSaid = 0;
        char type[48] = "";
        AcquireSRWLockShared(&g_typeLock);
        if (s_typesSaid < g_typeCount)
            std::memcpy(type, g_types[s_typesSaid++], sizeof(type));
        ReleaseSRWLockShared(&g_typeLock);
        if (type[0])
            Log("HUD place: tags of the game's %s%s", type, !IsNames(type) ? "" : Names(w) ? ": the squad's names, shown" : ": the squad's names, left out (weapon.txt hudnames 0)");
        static ULONGLONG s_namesAt = 0;
        if (const ULONGLONG now = GetTickCount64(); w.log && now - s_namesAt >= 10000) {
            s_namesAt = now;
            if (const uint32_t put = g_namesPut.exchange(0, std::memory_order_relaxed))
                Log("HUD place: the squad's names left out %u times since the last such line", put);
        }
    }
    if (static uint64_t s_rect = 0; tags && g_rectSeen.load(std::memory_order_relaxed) != s_rect) {
        s_rect = g_rectSeen.load(std::memory_order_relaxed);
        const uint32_t layer = g_layerSeen.load(std::memory_order_relaxed);
        Log("HUD place: the game's interface is %ux%u from (%u, %u), its tags placed in a picture of %ux%u", static_cast<unsigned>(s_rect >> 32 & 0xFFFF),
            static_cast<unsigned>(s_rect >> 48), static_cast<unsigned>(s_rect & 0xFFFF), static_cast<unsigned>(s_rect >> 16 & 0xFFFF), layer >> 16, layer & 0xFFFF);
    }
}

}  // namespace hudgame
