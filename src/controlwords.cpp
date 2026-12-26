#include "controlwords_run.h"

#include <windows.h>
#include <MinHook.h>

#include <atomic>
#include <cstdint>
#include <cstring>
#include <mutex>

#include "camera.h"
#include "cardplay_run.h"
#include "gamebuild.h"
#include "grenades.h"
#include "hands.h"
#include "input.h"
#include "log.h"
#include "mountseat.h"
#include "qtewatch.h"
#include "tankrun.h"
#include "tipsonce_run.h"
#if __has_include("finale.h")
#include "finale.h"  // weapon.txt "jumpgrips": either grip at the game's jump prompts
#endif
#if __has_include("lightbutton.h")
#include "lightbutton.h"  // weapon.txt "lightbutton": the weapon's light by the free hand's trigger
#endif

namespace {

using namespace controlwords;
using gripprompts::GameString;

static_assert(static_cast<int>(jetseat::Kind::kNone) == 0 && static_cast<int>(jetseat::Kind::kBack) == 1 && static_cast<int>(jetseat::Kind::kPod) == 2);

using TipFn = uintptr_t(__fastcall*)(void* self, void* edx, uint32_t w0, uint32_t w1);
using AssignFn = void*(__fastcall*)(GameString* s, void* edx, const char* begin, const char* end);

TipFn g_tip = nullptr;
AssignFn g_assign = nullptr;
uint32_t g_reloadReads = 0;  // where the reload hint's ask of the key's name returns to

std::atomic<int> g_mode{kOnByDefault ? 1 : 0};
std::atomic<bool> g_on{false};
std::atomic<int> g_family{static_cast<int>(Family::kTouch)};
std::atomic<uint32_t> g_has{0};  // (1 the mod's hands on, 2 grenades by hand, 4 the weapon's light by hand, 8 the tank's zoom)
std::atomic<bool> g_gripsJump{false};
std::atomic<uint64_t> g_tipAsks{0};  // the last tip that asked for one gun: when (GetTickCount64 ms) in its high 60 bits, its slot + 1 below (0: none yet)

// The tip being built on this thread: its data, the row whose key is asked next.
std::atomic<DWORD> g_tipThread{0};
uint32_t g_tipData = 0;
int g_tipRow = 0;

Family FamilyNow() { return static_cast<Family>(g_family.load(std::memory_order_relaxed)); }
Has HasNow() {
    const uint32_t v = g_has.load(std::memory_order_relaxed);
    return {(v & 1) != 0, (v & 2) != 0, (v & 4) != 0, (v & 8) != 0};
}
Place PlaceNow() {
    return PlaceOf(static_cast<int>(mountseat::Jet()), tankrun::Driving(), mountseat::Seated(), mountseat::InVehicle(), input::OnFoot());
}

// Each prompt said once a place (controlwords 2: those left as they are too). Any thread.
void Say(const char* what, const char* sid, int action, Place place, const char* was, const char* now) {
    if (!now && g_mode.load(std::memory_order_relaxed) < 2)
        return;
    static std::mutex s_mutex;
    static uint32_t s_said[160] = {};
    static int s_count = 0;
    uint32_t h = 5381;
    for (const char* p : {what, sid, was, now ? now : "-"})
        for (; *p; ++p)
            h = h * 33 + static_cast<uint8_t>(*p);
    h = (h * 33 + static_cast<uint32_t>(place)) * 33 + static_cast<uint32_t>(action);
    {
        std::lock_guard lock(s_mutex);
        for (int i = 0; i < s_count; ++i)
            if (s_said[i] == h)
                return;
        if (s_count >= 160)
            return;
        s_said[s_count++] = h;
    }
    Log("Control words: %s%s%s (action %d, %s): \"%s\" %s%s%s (said once)", what, *sid ? " " : "", sid, action, PlaceName(place), was,
        now ? "reads \"" : "left as the game has it", now ? now : "", now ? "\"" : "");
}

void CopyName(const GameString* s, char (&out)[40]) {
    out[0] = 0;
    if (s && s->begin && s->end > s->begin)
        strncpy_s(out, s->begin, _TRUNCATE);
}

// The mod's own strings for the words: made once as the places are hooked, never freed (OnName's answer is read before the next is asked for, and only
// read).
GameString g_strings[kControlCount][kFamilies] = {};
wchar_t g_stickClick[kFamilies][32] = {};  // (kRightStickClick's again, for the interface's translator: QteWords)
void MakeStrings() {
    for (int c = 0; c < kControlCount; ++c)
        for (int f = 0; f < kFamilies; ++f)
            if (const char* word = kWords[c][f]) {
                char* const begin = const_cast<char*>(word);
                g_strings[c][f] = {begin, begin + std::strlen(word), begin + std::strlen(word) + 1};
            }
    for (int f = 0; f < kFamilies; ++f)
        for (int i = 0; i < 31 && kWords[kRightStickClick][f][i]; ++i)
            g_stickClick[f][i] = static_cast<wchar_t>(kWords[kRightStickClick][f][i]);
}

// A prompt is remade as it moves: what was already said of it is one bit (by its kind, the place, its action, its control), looked up before anything else.
bool FirstTime(int what, Place place, int action, Control control) {
    static std::atomic<uint32_t> s_seen[4][kPlaceKinds][64] = {};
    static_assert(kControlCount <= 32 && kActionCount < 64);
    std::atomic<uint32_t>& seen = s_seen[what & 3][static_cast<int>(place)][action >= 0 && action < kActionCount ? action : 63];
    const uint32_t bit = 1u << control;
    return (seen.load(std::memory_order_relaxed) & bit) == 0 && (seen.fetch_or(bit, std::memory_order_relaxed) & bit) == 0;
}

// A tip's row as its own data has it: its text id and the action its key is asked by; false: no such row, or not to be read.
bool RowAt(uint32_t data, int row, int& action, char (&sid)[96]) {
    __try {
        const auto word = [](uint32_t at) { return *reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(at)); };
        uint32_t text = 0, its = 0;
        if (row == 0) {
            text = word(data + kTipSidAt), its = word(data + kTipInputAt);
        } else {
            const uint32_t rows = word(data + kTipRowsAt), n = static_cast<uint32_t>(row - 1);
            if (!rows || n >= kMostRows || n >= word(rows - 4))
                return false;
            text = word(rows + n * 8), its = word(rows + n * 8 + 4);
        }
        if (!text)
            return false;
        action = static_cast<int>(its);
        const char* from = reinterpret_cast<const char*>(static_cast<uintptr_t>(text));
        size_t i = 0;
        for (; i + 1 < sizeof(sid) && from[i]; ++i)
            sid[i] = from[i];
        sid[i] = 0;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        sid[0] = 0;
        return false;
    }
}

// ... of the row whose key is asked by this very action.
bool ReadRow(uint32_t data, int row, int action, char (&sid)[96]) {
    int its = -1;
    if (RowAt(data, row, its, sid) && its == action)
        return true;
    sid[0] = 0;
    return false;
}

uint32_t TipData(uint32_t message) {
    __try {
        return message ? *reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(message + kTipDataAt)) : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

// A tip on foot asks for one gun: Y held goes to it (TipSlot).
void NoteAsk(int action, Place place) {
    if (const int slot = place == Place::kFoot ? SlotOfTip(action) : -1; slot >= 0)
        g_tipAsks.store(static_cast<uint64_t>(GetTickCount64()) << 4 | static_cast<uint64_t>(slot + 1), std::memory_order_relaxed);
}

// Whether the tip about to be built is shown (tipsonce.h). One that isn't still asks for its gun: what Y held does never goes by what is on the screen.
bool TipShows(uint32_t data, uint64_t& teaches) {
    char sids[tipsonce::kMostRows][96];
    int actions[tipsonce::kMostRows];
    tipsonce::Row rows[tipsonce::kMostRows];
    static_assert(tipsonce::kMostRows == static_cast<int>(kMostRows) + 1);
    const Place place = PlaceNow();
    int n = 0;
    for (; n < tipsonce::kMostRows && RowAt(data, n, actions[n], sids[n]); ++n)
        rows[n] = {sids[n], HintControl(actions[n], sids[n], gripprompts::Answers{}, place, HasNow()) == kNothing};
    const tipsonce::Verdict v = tipsonce::Ask(rows, n);
    teaches = v.teaches;
    if (v.show)
        return true;
    for (int i = 0; i < n; ++i)
        NoteAsk(actions[i], place);
    Log("Control words: the tip %s (%d row%s, %s) isn't shown: %s", sids[0], n, n == 1 ? "" : "s", PlaceName(place),
        v.why == tipsonce::Why::kNoControl ? "what it asks for is on no control in VR"
        : v.why == tipsonce::Why::kBasic   ? "the first mission teaches it"
                                           : "what it teaches was shown once on this PC (weapon.txt tipsonce 0: every time)");
    return false;
}

// The tip about to be built is one of the controller pictures' (cardplay.h): it isn't shown, its cards come instead, once each as it would have.
constexpr uint32_t kCardsHaveIt = tipsonce::kDropped;
bool CardsTake(uint32_t data) {
    if (!cardplay::On() || !data)
        return false;  // (asked only with "controlwords" on: with it off every tip is the game's own, each time)
    char sids[tipsonce::kMostRows][96];
    const char* ids[tipsonce::kMostRows];
    int actions[tipsonce::kMostRows], n = 0;
    for (; n < tipsonce::kMostRows && RowAt(data, n, actions[n], sids[n]); ++n)
        ids[n] = sids[n];
    if (!cardplay::TakesTip(ids, n))
        return false;
    if (const int lessons = cardplay::AskLessons(ids, n); lessons >= 0)
        return lessons > 0;  // (he knows them all: as any tip shown before)
    uint64_t teaches = 0;
    if (TipShows(data, teaches)) {
        for (int i = 0; i < n; ++i)
            NoteAsk(actions[i], PlaceNow());
        cardplay::ShowTip(ids, n, teaches);  // (kept as shown once its card is seen)
    }
    return true;
}

uintptr_t __fastcall TipHook(void* self, void* edx, uint32_t w0, uint32_t w1) {
    if (!On())
        cardplay::NoteGameTip();  // (the game's own line stands there: no card over it)
    if (!g_on.load(std::memory_order_relaxed))
        return g_tip(self, edx, w0, w1);
    const uint32_t data = TipData(w1);
    if (CardsTake(data))
        return kCardsHaveIt;
    uint64_t teaches = 0;
    if (data && !TipShows(data, teaches))
        return tipsonce::kDropped;  // (as the game answers with its own hints off)
    g_tipData = data;
    g_tipRow = 0;
    g_tipThread.store(GetCurrentThreadId(), std::memory_order_release);
    const uintptr_t r = g_tip(self, edx, w0, w1);
    g_tipThread.store(0, std::memory_order_release);
    if (static_cast<uint32_t>(r) != tipsonce::kDropped)
        tipsonce::Shown(teaches);
    if (static_cast<uint32_t>(r) != tipsonce::kDropped)
        cardplay::NoteGameTip();
    return r;
}

void Hook() {
    const gamebuild::Build build = gamebuild::Current();
    uint32_t at = 0;
    if (const char* what = NotAsRead(build, [](uint32_t va, uint8_t* out, size_t n) { return camera::SafeRead(va, out, n); }, &at)) {
        Log("Control words: the game's code isn't as read (%s, at %08X): the prompts and tips keep the game's keys", what, at);
        return;
    }
    void* const tip = reinterpret_cast<void*>(static_cast<uintptr_t>(At(build, kTipAt)));
    MakeStrings();
    tipsonce::Load();
    g_assign = reinterpret_cast<AssignFn>(static_cast<uintptr_t>(At(build, kAssignAt)));
    g_reloadReads = At(build, kReloadReadsAt);
    if (MH_CreateHook(tip, reinterpret_cast<void*>(&TipHook), reinterpret_cast<void**>(&g_tip)) != MH_OK || !g_tip || MH_EnableHook(tip) != MH_OK) {
        MH_DisableHook(tip);
        g_assign = nullptr;
        Log("Control words: %s couldn't be hooked: the prompts and tips keep the game's keys", kPlaces[kTipAt].what);
    }
}

}  // namespace

namespace controlwords {

void ReadText(char* text) {
    g_mode.store(TakeLines(text), std::memory_order_relaxed);
    tipsonce::ReadText(text);
#if __has_include("finale.h")
    g_gripsJump.store(finale::ReadText(text).jumpGrips != 0, std::memory_order_relaxed);
#endif
}

void NoteProfile(const char* path) {
    if (Family f; FamilyOf(path, f))
        g_family.store(static_cast<int>(f), std::memory_order_relaxed);
}

bool Wanted() { return g_mode.load(std::memory_order_relaxed) != 0; }
bool On() { return g_on.load(std::memory_order_relaxed); }

void OnFrame(bool hooked) {
    static bool s_tried = false;
    if (!s_tried) {
        if (!Wanted() && !cardplay::On())
            return;
        s_tried = true;
        if (hooked)
            Hook();
        else
            Log("Control words: not on: the prompts' own places aren't hooked (the line above)");
    }
    if (!g_assign)
        return;
    uint32_t has = (hands::On() ? 1u : 0u) | (grenades::On() ? 2u : 0u) | (tankrun::ZoomWord() ? 8u : 0u);
#if __has_include("lightbutton.h")
    has |= lightbutton::Mode() > 0 ? 4u : 0u;
#endif
    g_has.store(has, std::memory_order_relaxed);
    static int s_family = -1;
    const bool now = Wanted(), was = g_on.exchange(now, std::memory_order_relaxed);
    const Family f = FamilyNow();
    if (now && (!was || s_family != static_cast<int>(f)))
        Log("Control words: on (weapon.txt controlwords %d): the campaign's prompts and tips name their VR control, by %s (X is \"%s\", Y \"%s\"); GRIP where the "
            "grips answer; one that asks for what the mod's table doesn't have keeps the game's key",
            g_mode.load(std::memory_order_relaxed), FamilyName(f), Word(kMagazine, f), Word(kUse, f));
    else if (!now && was)
        Log("Control words: off, the game's own keys in its prompts and tips again from the next one");
    s_family = now ? static_cast<int>(f) : -1;
}

uint32_t TagHold(const gripprompts::Tag& t, uint32_t hold, uint32_t answers) {
    if (!On())
        return hold;
    const Place place = PlaceNow();
    return (hold & ~0xFFu) | (HoldShown(t, TagControl(t, gripprompts::Unpack(answers), place, HasNow()), place) ? 1u : 0u);
}

GameString* OnName(const gripprompts::Tag* t, const void* caller, const GameString* game, uint32_t answers) {
    const bool reload = !t && static_cast<uint32_t>(reinterpret_cast<uintptr_t>(caller)) == g_reloadReads;
    if (!t && !reload)
        return nullptr;  // (a tip's row: OnHint's)
    const Place place = PlaceNow();
    const Family f = FamilyNow();
    const Control c = reload ? OnAction(place, kReload, HasNow()) : AfterHold(TagControl(*t, gripprompts::Unpack(answers), place, HasNow()));
    const char* const word = reload ? ReloadText(place, HasNow(), f) : Word(c, f);
    const int action = reload ? static_cast<int>(kReload) : t->action;
    if ((word || g_mode.load(std::memory_order_relaxed) >= 2) &&
        FirstTime(reload ? 0 : t->icon == gripprompts::kIconUse ? 1 : t->icon == gripprompts::kIconVehicle ? 2 : 3, place, action, c)) {
        char was[40];
        CopyName(game, was);
        Say(reload ? "the reload hint" : t->hold ? "a prompt to hold" : "a prompt", "", action, place, was, word);
    }
    return word ? &g_strings[c][static_cast<int>(f)] : nullptr;
}

void OnHint(int action, GameString* s, uint32_t answers) {
    char sid[96] = "";
    if (g_tipThread.load(std::memory_order_acquire) == GetCurrentThreadId())
        ReadRow(g_tipData, g_tipRow++, action, sid);
    const Place place = PlaceNow();
    if (sid[0])
        NoteAsk(action, place);
    if (!s || !Whole(*s))
        return;
    const char* const word = HintText(action, sid[0] ? sid : nullptr, gripprompts::Unpack(answers), place, HasNow(), FamilyNow());
    if (!word && action >= kActionCount)
        return;  // (a row with no key at all)
    char was[40];
    CopyName(s, was);
    if (word && !gripprompts::Overwrite(*s, word))
        g_assign(s, nullptr, word, word + std::strlen(word));  // (longer than the string's room, a digit's name, or the key taken away: none)
    Say("a tip", sid, action, place, was, word);
}

int TipSlot(int gameSlot) {
    const uint64_t tip = On() ? g_tipAsks.load(std::memory_order_relaxed) : 0;
    return tip ? TipPick(static_cast<int>(tip & 15) - 1, GetTickCount64() - (tip >> 4), gameSlot) : -1;
}

const wchar_t* QteWords(const wchar_t* key, const wchar_t* grip) {
    if (!On() || !SameWide(key, L"ID_IDK_Space"))
        return grip;
    static JumpBox s_box;
    qtelist::List live;
    qtewatch::Live(live);
    if (JumpWord(s_box, live, input::InCutscene(), g_gripsJump.load(std::memory_order_relaxed), GetTickCount64()) == kGrip)
        return grip;
    const int f = static_cast<int>(FamilyNow());
    Say("the box of a plain jump", "", kJump, PlaceNow(), "SPACE", kWords[kRightStickClick][f]);
    return g_stickClick[f];
}

const Sentence* Asked(const wchar_t* const* record) { return On() && record ? SentenceOf(record[0]) : nullptr; }

const wchar_t* Says(const Sentence& s, const wchar_t* const* record, uint32_t answers) {
    // The record: its text's id, a pointer to the buffer it's answered in, two words, whether it was answered (0142C9D0).
    const wchar_t* words = nullptr;
    __try {
        const auto* const r = reinterpret_cast<const uint8_t*>(record);
        if ((r[0x0C] & 1) == 0)
            return nullptr;
        const auto* const buffer = *reinterpret_cast<const wchar_t* const* const*>(r + 4);
        words = SentenceText(s, buffer ? *buffer : nullptr, gripprompts::Unpack(answers), FamilyNow());
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
    static std::atomic<const wchar_t*> s_said{nullptr};
    if (s_said.exchange(words, std::memory_order_relaxed) != words)
        Log("Control words: the loading screen's hint %ls %s", s.id, words ? "names the VR control" : "left as the game has it");
    return words;
}

}  // namespace controlwords
