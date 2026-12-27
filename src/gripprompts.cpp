#include "gripprompts_run.h"

#include <windows.h>
#include <MinHook.h>
#include <intrin.h>

#include <atomic>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <utility>

#include "camera.h"
#include "cardplay_run.h"
#include "controlwords_run.h"
#include "gamebuild.h"
#include "gripicon_run.h"
#include "gripprompts.h"
#include "hands.h"
#include "input.h"
#include "jetlookrun.h"
#include "log.h"
#include "pickups.h"

namespace {

using namespace gripprompts;

using TagFn = uintptr_t(__fastcall*)(void* self, void* edx, uint32_t w0, uint32_t w1, uint32_t w2, uint32_t w3, uint32_t w4, uint32_t w5, uint32_t w6, uint32_t w7,
                                     uint32_t w8, uint32_t w9, uint32_t w10, uint32_t w11);
using NameFn = GameString*(__cdecl*)(GameString* out, void* list);
using HintFn = GameString*(__fastcall*)(void* self, void* edx, GameString* out, int action);
using DataFn = uintptr_t(__fastcall*)(void* self, void* edx, uint32_t key, const char* text, uint32_t a, uint32_t b);
using TranslateFn = uintptr_t(__fastcall*)(void* self, void* edx, const wchar_t** record);
using ResultFn = void(__fastcall*)(void* record, void* edx, const wchar_t* text, int length);

TagFn g_tag = nullptr;
NameFn g_name = nullptr;
HintFn g_hint = nullptr;
DataFn g_data = nullptr;
TranslateFn g_translate = nullptr;
ResultFn g_result = nullptr;

std::atomic<int> g_mode{kOnByDefault ? 1 : 0};
std::atomic<uint32_t> g_answers{0};  // (gripprompts::Pack; 0: the words stay the game's)
std::atomic<uint32_t> g_icon{0};     // the same for the icon the mod draws (gripicon.h), whatever the words are; both 0: every hook passes straight through
std::atomic<bool> g_keys{false};     // weapon.txt has a "gripprompts 0" of its own: the words stay the game's with the icon on too
bool g_tried = false, g_hooked = false;

// The world prompt being made on this thread, for its one ask of the key's name.
std::atomic<DWORD> g_tagThread{0};
Tag g_tagNow;
// The quick-time event's box (gripprompts::PackBox; 0: none up, or not the grips').
std::atomic<uint64_t> g_box{0};

// Whether the grips answer what the game awaits now (gripprompts.h's NextBox).
bool QteLive() { return input::QteAnyLive() || input::InCutscene(); }

// Each prompt said once; with "gripprompts 2" each time one comes up (not asked for half a second before), those left as they are too. Any thread.
void Say(const char* where, uint32_t kind, int action, const char* was, const char* now) {
    const bool every = g_mode.load(std::memory_order_relaxed) >= 2;
    if (!now && !every)
        return;
    static std::mutex s_mutex;
    static struct {
        uint32_t what;
        uint64_t asked;
    } s_said[64] = {};
    static int s_count = 0;
    uint32_t h = 5381;
    for (const char* p : {where, was, now ? now : "-"})
        for (; *p; ++p)
            h = h * 33 + static_cast<uint8_t>(*p);
    h = (h * 33 + kind) * 33 + static_cast<uint32_t>(action);
    const uint64_t tick = GetTickCount64();
    {
        std::lock_guard lock(s_mutex);
        int i = 0;
        while (i < s_count && s_said[i].what != h)
            ++i;
        if (i == s_count && s_count == 64)
            return;
        const bool fresh = i == s_count, again = !fresh && every && tick - s_said[i].asked > 500;  // (the game asks every frame a prompt is up)
        s_said[i] = {h, tick};
        s_count += fresh;
        if (!fresh && !again)
            return;
    }
    Log("Grip prompts: %s (kind 0x%02X, action %d): \"%s\" %s%s%s%s", where, kind, action, was, now ? "reads \"" : "left as the game has it", now ? now : "",
        now ? "\"" : "", every ? "" : " (said once)");
}

// A use point's action, kind and reach, from its data; false: not to be read.
bool ReadPoint(uint32_t entity, Tag& t) {
    __try {
        const uint32_t data = entity ? *reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(entity + kDataAt)) : 0;
        if (!data)
            return false;
        t.action = *reinterpret_cast<const int*>(static_cast<uintptr_t>(data + kActionAt));
        t.kind = *reinterpret_cast<const int*>(static_cast<uintptr_t>(data + kKindAt));
        t.radius = *reinterpret_cast<const float*>(static_cast<uintptr_t>(data + kRadiusAt));
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        t.action = -1;
        return false;
    }
}

// The key's name just written by the game, over it the word for it.
void Reword(const char* where, uint32_t kind, int action, const char* word, GameString* s) {
    if (!s || !s->begin || s->end <= s->begin)
        return;  // (no key on it)
    char was[32] = {};
    strncpy_s(was, s->begin, _TRUNCATE);
    const bool done = word && Overwrite(*s, word);
    Say(where, kind, action, was, done ? word : nullptr);
}

uintptr_t __fastcall TagHook(void* self, void* edx, uint32_t w0, uint32_t w1, uint32_t w2, uint32_t w3, uint32_t w4, uint32_t w5, uint32_t w6, uint32_t w7, uint32_t w8,
                             uint32_t w9, uint32_t w10, uint32_t w11) {
    jetlookrun::NotePrompt(w2, w6 == kIconUse ? w4 : w3);  // (the jet's two looks before the takeoff: jetlook.h)
    const uint32_t icon = g_icon.load(std::memory_order_relaxed);
    if (!g_answers.load(std::memory_order_relaxed) && !icon && !cardplay::On())
        return g_tag(self, edx, w0, w1, w2, w3, w4, w5, w6, w7, w8, w9, w10, w11);
    Tag t;
    t.icon = w6, t.hold = (w10 & 0xFF) != 0;
    if (t.icon == kIconUse)
        ReadPoint(w0, t);
    g_tagNow = t;
    w10 = controlwords::TagHold(t, w10, g_answers.load(std::memory_order_relaxed));
    if (cardplay::TakesPrompt(w2, t.icon == kIconUse ? w4 : w3, t.action, false))
        return 0;  // (the picture of his own controller for this very step stands there: cardplay.h)
    if (gripicon::TakeTag(t, icon, self, w0, w1, w2, t.icon == kIconUse ? w4 : w3, w5, w9, (w10 & 0xFF) != 0))
        return 0;  // (the mod's own icon stands there: the game's tag, not asked for, goes off its screen by itself)
    if (cardplay::TakesPrompt(w2, t.icon == kIconUse ? w4 : w3, t.action, true))
        return 0;
    g_tagThread.store(GetCurrentThreadId(), std::memory_order_release);
    const uintptr_t r = g_tag(self, edx, w0, w1, w2, w3, w4, w5, w6, w7, w8, w9, w10, w11);
    g_tagThread.store(0, std::memory_order_release);
    return r;
}

GameString* __cdecl NameHook(GameString* out, void* list) {
    GameString* const s = g_name(out, list);
    if (controlwords::On()) {
        const bool tag = g_tagThread.load(std::memory_order_acquire) == GetCurrentThreadId();
        if (GameString* const word = controlwords::OnName(tag ? &g_tagNow : nullptr, _ReturnAddress(), s, g_answers.load(std::memory_order_relaxed)))
            return word;
    }
    if (g_tagThread.load(std::memory_order_acquire) == GetCurrentThreadId()) {  // (the ammo's reload hint and the hint rows ask here too: not theirs)
        const Tag t = g_tagNow;
        Reword(t.hold ? "a prompt to hold" : "a prompt", t.icon, t.action, TagWord(t, Unpack(g_answers.load(std::memory_order_relaxed))), s);
    }
    return s;
}

GameString* __fastcall HintHook(void* self, void* edx, GameString* out, int action) {
    GameString* const s = g_hint(self, edx, out, action);
    gripicon::NoteHint(action);
    if (controlwords::On())
        controlwords::OnHint(action, s, g_answers.load(std::memory_order_relaxed));
    else if (const uint32_t answers = g_answers.load(std::memory_order_relaxed))
        Reword("a hint row", 0, action, HintWord(action, Unpack(answers)), s);
    return s;
}

uintptr_t __fastcall DataHook(void* self, void* edx, uint32_t key, const char* text, uint32_t a, uint32_t b) {
    if (key == kQteKey && text) {
        const char* const given = text;
        const uint32_t answers = g_answers.load(std::memory_order_relaxed);
        const Qte q = OnQte(text, Unpack(answers));
        const Box box = NextBox(UnpackBox(g_box.load(std::memory_order_acquire)), q, QteLive(), GetTickCount64());
        g_box.store(PackBox(box), std::memory_order_release);  // (before the interface has the text)
        if (answers)
            Say("a quick-time event", 0, -1, text, box.grip ? kGrip : nullptr);
        if (q.text && box.grip)
            text = q.text;
        if (gripicon::TakeEvent(given, g_icon.load(std::memory_order_relaxed))) {
            text = "Reset";  // (the mod's own icon shows it: the game's clip hides itself)
            g_box.store(0, std::memory_order_release);
        }
    }
    return g_data(self, edx, key, text, a, b);
}

uintptr_t __fastcall TranslateHook(void* self, void* edx, const wchar_t** record) {
    // (+0x10: the interface's translating on; off, the game's own does nothing.)
    if (uint64_t v = g_box.load(std::memory_order_acquire); v && record && *reinterpret_cast<const uint32_t*>(static_cast<const uint8_t*>(self) + 0x10)) {
        Box box = UnpackBox(v);
        if (AnswerName(box, record[0], QteLive(), GetTickCount64())) {
            g_box.compare_exchange_strong(v, PackBox(box), std::memory_order_acq_rel);  // (a text come meanwhile stands)
            g_result(record, nullptr, controlwords::QteWords(record[0], kGripWide), -1);
            return 0;
        }
    }
    if (const controlwords::Sentence* const sentence = controlwords::Asked(record)) {
        const uintptr_t r = g_translate(self, edx, record);
        if (const wchar_t* words = controlwords::Says(*sentence, record, g_answers.load(std::memory_order_relaxed)))
            g_result(record, nullptr, words, -1);
        return r;
    }
    return g_translate(self, edx, record);
}

void Hook() {
    g_tried = true;
    const gamebuild::Build build = gamebuild::Current();
    uint32_t at = 0;
    if (const char* what = NotAsRead(build, [](uint32_t va, uint8_t* out, size_t n) { return camera::SafeRead(va, out, n); }, &at)) {
        Log("Grip prompts: the game's code isn't as read (%s, at %08X): nothing hooked, its prompts as they are", what, at);
        return;
    }
    const auto target = [&](int place) { return reinterpret_cast<void*>(static_cast<uintptr_t>(At(build, place))); };
    g_result = reinterpret_cast<ResultFn>(target(kResultAt));
    const struct {
        int place;
        void* hook;
        void** original;
    } hooks[] = {
        {kTagAt, reinterpret_cast<void*>(&TagHook), reinterpret_cast<void**>(&g_tag)},
        {kNameAt, reinterpret_cast<void*>(&NameHook), reinterpret_cast<void**>(&g_name)},
        {kHintAt, reinterpret_cast<void*>(&HintHook), reinterpret_cast<void**>(&g_hint)},
        {kDataSetAt, reinterpret_cast<void*>(&DataHook), reinterpret_cast<void**>(&g_data)},
        {kTranslateAt, reinterpret_cast<void*>(&TranslateHook), reinterpret_cast<void**>(&g_translate)},
    };
    const char* failed = nullptr;
    for (const auto& h : hooks)
        if (!failed && (MH_CreateHook(target(h.place), h.hook, h.original) != MH_OK || !*h.original))
            failed = kPlaces[h.place].what;
    for (const auto& h : hooks)
        if (!failed && MH_EnableHook(target(h.place)) != MH_OK)
            failed = kPlaces[h.place].what;
    if (failed) {
        for (const auto& h : hooks)
            MH_DisableHook(target(h.place));
        Log("Grip prompts: %s couldn't be hooked: the game's prompts as they are", failed);
        return;
    }
    g_hooked = true;
}

void Collect() {
    Answers a;
    const bool asked = g_mode.load(std::memory_order_relaxed) != 0 || controlwords::On(), words = asked || (gripicon::Words() && !g_keys.load(std::memory_order_relaxed));
    a.on = g_hooked && (words || gripicon::On());
    if (a.on) {
        const pickups::Tune t = pickups::Tuning();
        a.quickTime = input::QteVersion() != 0;
        a.use = hands::On() && pickups::UseByHandOn() && (pickups::UseCodeReady() || pickups::UseByKey());
        a.anywhere = !t.useReach;
        a.guns = t.byHand;
        a.tap = a.anywhere && pickups::UseByHandOn() && t.interactTap;
        a.onFoot = input::OnFoot() == 1;
        a.awake = hands::FreeAwake();
    }
    g_icon.store(a.on && gripicon::On() ? Pack(a) : 0, std::memory_order_relaxed);
    a.on = a.on && words;
    static bool s_forIcon = false;
    if (const bool forIcon = a.on && !asked; std::exchange(s_forIcon, forIcon) != forIcon && forIcon)
        Log("Grip prompts: no line of their own in weapon.txt: the words are the grip icon's, for the prompts it leaves to the game (\"gripprompts 0\" keeps the game's keys there)");
    const uint32_t now = a.on ? Pack(a) : 0, was = g_answers.exchange(now, std::memory_order_relaxed);
    if (((now ^ was) & ~(kOnFoot | kAwake)) == 0)
        return;
    if (!a.on)
        g_box.store(0, std::memory_order_release);
    if (!a.on)
        Log("Grip prompts: off, the game's own keys in its prompts again from the next one");
    else
        Log("Grip prompts: on (weapon.txt gripprompts %d%s): quick-time events %s, use prompts %s, guns on the ground %s, seats and hints on the interact key %s; the "
            "trigger's own TRIGGER",
            g_mode.load(std::memory_order_relaxed), controlwords::On() ? ", controlwords on" : "", a.quickTime ? "GRIP" : "as the game has them (qte 0)",
            a.use ? "GRIP" : "as the game has them (no use by hand)", a.guns ? "GRIP" : "as the game has them", a.tap ? "GRIP" : "as the game has them");
}

}  // namespace

namespace gripprompts {

void ReadText(const char* text) {
    g_mode.store(ModeOf(text), std::memory_order_relaxed);
    g_keys.store(text && ModeOf(text) == 0 && weaponwords::WordAt(text, "gripprompts"), std::memory_order_relaxed);
}

void OnFrame() {
    if (!g_tried && ((!g_mode.load(std::memory_order_relaxed) && !gripicon::On() && !cardplay::On() && !jetlook::g_on.load(std::memory_order_relaxed) && !controlwords::Wanted()) || !gamebuild::Known()))
        return;
    if (!g_tried)
        Hook();
    controlwords::OnFrame(g_hooked);
    if (g_hooked)
        Collect();
}

}  // namespace gripprompts
