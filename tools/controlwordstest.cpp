// Every prompt and tip of the campaign names its VR control (src/controlwords.h, as src/controlwords.cpp and the hooks of src/gripprompts.cpp run it;
// weapon.txt "controlwords"), without the game:
//   w1  weapon.txt's word: no line, 0, 1, 2, no number, two of them, inside another word; its lines blanked out, every other left as it was; off by default
//   w2  every prompt in the world of the levels' own data (tools/controlwords_rows.h): its word, HOLD or PRESS before it
//   w3  every tip's row likewise; the tank's and the jet's tips also a moment before the seat is told
//   w4  the table against the mod's own controls: jetseat.h's and tankseat.h's buttons pressed one by one, the prompt of what each does names it
//   w5  the settings: without the mod's hands, grenades by hand, guns, use or a free grip's click by hand; the words of gripprompts.h kept where they're right
//   w6  the controllers: a profile's family, no profile the last one; every word there, capitals and spaces, no key's name; no A on foot, no D-pad or View
//   w7  what isn't known left alone: other actions, prompts without a key, flags, the co-op's, ids that aren't ours; the text id alone never changes a word
//       but the two that are listed
//   w8  the player's own keys: the game's name of any key, one letter long or none, never asked for; a string whole or not
//   w9  the loading screen's sentences: the English ones, each controller's; another language's, another id's left alone
//   w10 nothing asked of the memory for a prompt's word, and its cost
//   w11 the places in both builds against their images: as read, each function's return; one byte of each changed, or a build not known: refused
//   w12 the wiring in src\skin.cpp, src\gripprompts.cpp and src\input.cpp: read before the lines, every way in behind the word (off: the game's own text)
//   w13 docs\research\prompt-words.md: every prompt and tip has its row there with its word
//   w14 a tip that asks for one gun: Y held raises that very one from any other, with two guns or three; not once it's up, nor once the tip has gone
//   w15 the quick-time box on SPACE: the right stick's click where play's own jump alone is awaited (The Great Destroyer's train), GRIP everywhere else
//   w16 the game's own tips once each on a PC (src\tipsonce.h): every text of them listed, the campaign played twice, what the game waits for always there,
//       what is on no control never, a row not listed as the game has it; the hook: dropped before the game builds it, kept as shown once it has
//   w17 its word, and the file of what's been shown: back as written, a later build's or a broken one read for what is known in it
// Usage: controlwordstest [folder of the images]   (from the project folder; the images: build\bf3_mem.exe, build\bf3_mem_20261210_update.exe, SKIP without)
// The exit code is the number of failed checks.

#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <string>
#include <vector>

#include "../src/controlwords.h"
#include "../src/jetseat.h"
#include "../src/mountgun.h"
#include "../src/slotkeys.h"
#include "../src/tankseat.h"
#include "../src/tipsonce.h"

namespace cw = controlwords;
namespace gp = gripprompts;
#include "controlwords_rows.h"

static size_t g_asked = 0;  // memory asked for (w10)
void* operator new(size_t n) {
    ++g_asked;
    if (void* p = std::malloc(n ? n : 1))
        return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, size_t) noexcept { std::free(p); }

namespace {

int g_failed = 0, g_counted = 0, g_skipped = 0;

void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-3s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted;
    g_failed += !pass;
}

bool Read(const std::string& path, std::vector<uint8_t>& out) {
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "rb") != 0 || !f)
        return false;
    std::fseek(f, 0, SEEK_END);
    const long size = std::ftell(f);
    std::fseek(f, 0, SEEK_SET);
    out.resize(size > 0 ? static_cast<size_t>(size) : 0);
    const bool ok = !out.empty() && std::fread(out.data(), 1, out.size(), f) == out.size();
    std::fclose(f);
    return ok;
}
std::string Text(const char* path) {
    std::vector<uint8_t> bytes;
    std::string s;
    if (Read(path, bytes))
        for (uint8_t b : bytes)
            if (b != '\r')
                s += static_cast<char>(b);
    return s;
}

bool Same(const char* a, const char* b) { return a == b || (a && b && std::strcmp(a, b) == 0); }
const char* Shown(const char* w) { return w ? w : "as it is"; }

gp::Answers All() {
    gp::Answers a;
    a.on = a.quickTime = a.use = a.anywhere = a.guns = a.tap = a.onFoot = true;
    return a;
}
gp::Tag Use(int action, float hold, float radius, int kind = 0) {
    gp::Tag t;
    t.icon = gp::kIconUse, t.action = action, t.hold = hold > 0.0f, t.kind = kind, t.radius = radius;
    return t;
}
constexpr cw::Family kTouch = cw::Family::kTouch;

void Words() {
    const struct {
        const char* text;
        int mode;
        const char* left;
    } cases[] = {
        {"", 1, ""},
        {"scarh 1\nmp7 1\n", 1, "scarh 1\nmp7 1\n"},
        {"controlwords 0", 0, "              "},
        {"controlwords 1", 1, "              "},
        {"controlwords 2\r\nmp7 0\r\n", 2, "               \nmp7 0\r\n"},
        {"controlwords", 1, "            "},
        {"controlwords\nmp7 1\n", 1, "            \nmp7 1\n"},
        {"mp7 1\n  controlwords\t0\nqte 2\n", 0, "mp7 1\n                \nqte 2\n"},
        {"controlwords 1\ncontrolwords 0\n", 0, "              \n              \n"},
        {"controlwords 0\ncontrolwords 1\n", 1, "              \n              \n"},
        {"mycontrolwords 0\n", 1, "mycontrolwords 0\n"},
        {"controlwords2 0\n", 1, "controlwords2 0\n"},
        {"gripprompts 0\n", 1, "gripprompts 0\n"},
    };
    int wrong = 0;
    for (const auto& c : cases) {
        char text[128];
        strcpy_s(text, c.text);
        const int mode = cw::TakeLines(text);
        if (mode != c.mode || std::strcmp(text, c.left) != 0) {
            ++wrong;
            std::printf("    \"%s\" is %d and leaves \"%s\", wanted %d\n", c.text, mode, text, c.mode);
        }
    }
    Report("w1", "weapon.txt's word, its lines taken out; on by default (2026-12-23)", wrong == 0 && cw::kOnByDefault && cw::TakeLines(nullptr) == 1, "%d of %zu texts wrong", wrong,
           sizeof(cases) / sizeof(cases[0]));
}

void World() {
    int wrong = 0, words = 0;
    const cw::Has has;
    for (const WorldRow& r : kWorld) {
        const gp::Tag t = Use(r.action, r.hold, r.radius);
        gp::Answers a = All();
        a.onFoot = r.place == cw::Place::kFoot;
        const char* const word = cw::TagText(t, a, r.place, has, kTouch);
        const bool hold = cw::HoldShown(t, cw::TagControl(t, a, r.place, has), r.place);
        words += word != nullptr;
        if (!Same(word, r.word) || hold != r.holdShown || (r.action != 0x80 && !word)) {
            ++wrong;
            std::printf("    %s %s: %s%s, wanted %s%s\n", r.level, r.sid, hold ? "HOLD " : "", Shown(word), r.holdShown ? "HOLD " : "", Shown(r.word));
        }
    }
    Report("w2", "every prompt in the world of the campaign", wrong == 0, "%zu prompts, %d with a word, the others with no key; %d wrong", sizeof(kWorld) / sizeof(kWorld[0]), words,
           wrong);
}

void Tips() {
    int wrong = 0, words = 0, early = 0, earlyWrong = 0;
    const cw::Has has;
    for (const TipRow& r : kTips) {
        gp::Answers a = All();
        a.onFoot = r.place == cw::Place::kFoot;
        const char* const word = cw::HintText(r.action, r.sid, a, r.place, has, kTouch);
        words += word != nullptr;
        if (!Same(word, r.word) || (r.action != 0x80 && !word)) {
            ++wrong;
            std::printf("    %s %s: %s, wanted %s\n", r.level, r.sid, Shown(word), Shown(r.word));
        }
        if (r.place == cw::Place::kTank || r.place == cw::Place::kJetBack || r.place == cw::Place::kPod)
            for (cw::Place now : {cw::Place::kFoot, cw::Place::kSeat}) {
                ++early;
                a.onFoot = now == cw::Place::kFoot;
                if (const char* w = cw::HintText(r.action, r.sid, a, now, has, kTouch); !Same(w, r.word)) {
                    ++earlyWrong;
                    std::printf("    %s %s, asked %s: %s, wanted %s\n", r.level, r.sid, cw::PlaceName(now), Shown(w), Shown(r.word));
                }
            }
    }
    Report("w3", "every tip of the campaign", wrong == 0 && earlyWrong == 0, "%zu rows, %d with a word, the others with no key; %d wrong; %d asked before the seat is told, %d wrong",
           sizeof(kTips) / sizeof(kTips[0]), words, wrong, early, earlyWrong);
}

// The word a prompt of this action has in the place.
const char* At(cw::Place p, int action) { return cw::Word(cw::OnAction(p, action, cw::Has{}), kTouch); }

void Controls() {
    int wrong = 0, tried = 0;
    const auto want = [&](const char* control, cw::Place p, int action, bool does) {
        ++tried;
        if (!does || !Same(At(p, action), control)) {
            ++wrong;
            std::printf("    %s, action %d: the control %s %s; the prompt says %s\n", cw::PlaceName(p), action, control, does ? "does it" : "doesn't", Shown(At(p, action)));
        }
    };
    for (const jetseat::Kind kind : {jetseat::Kind::kBack, jetseat::Kind::kPod}) {
        const cw::Place p = cw::PlaceOf(static_cast<int>(kind), false, false, true, 0);
        const auto press = [&](const jetseat::ButtonsIn& in) {
            jetseat::Buttons b;
            jetseat::RouteButtons(b, kind, {});
            return jetseat::RouteButtons(b, kind, in);
        };
        jetseat::ButtonsIn in;
        in.rightTrigger = 1.0f;
        want("RIGHT TRIGGER", p, cw::kFire, press(in).fire);
        in = {}, in.leftTrigger = 1.0f;
        if (kind == jetseat::Kind::kBack)
            want("LEFT TRIGGER", p, cw::kFireCountermeasure, press(in).flares);
        else
            want("LEFT TRIGGER", p, cw::kZoom, press(in).zoom);
        in = {}, in.leftClick = true;
        if (kind == jetseat::Kind::kPod)
            want("LEFT STICK CLICK", p, cw::kToggleCamera, press(in).camera);
        in = {}, in.leftX = -1.0f;
        want("LEFT STICK LEFT", p, cw::kSelectWeapon1, press(in).weaponKey == 1);
        in = {}, in.leftX = 1.0f;
        want("LEFT STICK RIGHT", p, cw::kSelectWeapon2, press(in).weaponKey == 2);
        in = {}, in.leftY = -1.0f;
        want("LEFT STICK DOWN", p, cw::kSelectWeapon3, press(in).weaponKey == 3);
    }
    {
        const cw::Place p = cw::PlaceOf(0, true, false, true, 0);
        const auto press = [&](const tankseat::ButtonsIn& in) {
            tankseat::Buttons b;
            tankseat::RouteButtons(b, tankseat::Kind::kDriver, {}, 0.0);
            return tankseat::RouteButtons(b, tankseat::Kind::kDriver, in, 0.1);
        };
        tankseat::ButtonsIn in;
        in.rightTrigger = 1.0f;
        want("RIGHT TRIGGER", p, cw::kFire, press(in).fire);
        in = {}, in.leftTrigger = 1.0f;
        want("LEFT TRIGGER", p, cw::kZoom, press(in).zoom);
        cw::Has old;
        old.tankZoom = false;  // (weapon.txt tankzoom 0)
        wrong += cw::OnAction(p, cw::kZoom, old) != cw::kNothing || cw::OnAction(p, cw::kFireCountermeasure, old) != cw::kLeftTrigger || !press(in).smoke;
        in = {}, in.a = true;
        want("A", p, cw::kSelectWeapon1, press(in).change);
        want("A", p, cw::kSelectWeapon2, press(in).change);
        in = {}, in.leftClick = true;
        want("LEFT STICK CLICK", p, cw::kSprint, press(in).boost);
        in = {}, in.rightClick = true;
        want("RIGHT STICK CLICK", p, cw::kToggleCamera, press(in).thermal);
        tankseat::Buttons b;
        tankseat::RouteButtons(b, tankseat::Kind::kDriver, {}, 0.0);
        in = {}, in.x = true;
        tankseat::RouteButtons(b, tankseat::Kind::kDriver, in, 0.1);
        want("HOLD X", p, cw::kReload, tankseat::RouteButtons(b, tankseat::Kind::kDriver, in, 5.0).reload);
    }
    // A mounted gun's handles: what the seat holds quiet is on no control there.
    const struct {
        mountgun::What what;
        int action;
    } quiet[] = {{mountgun::kZoom, cw::kZoom}, {mountgun::kReloadKey, cw::kReload}, {mountgun::kStance, cw::kChangePose}, {mountgun::kStance, cw::kProne},
                 {mountgun::kCrouchKey, cw::kClutch}, {mountgun::kSprintKey, cw::kSprint}, {mountgun::kJump, cw::kJump}, {mountgun::kGrenadeKey, cw::kThrowGrenade},
                 {mountgun::kWeaponKeys, cw::kSelectWeapon1}, {mountgun::kWeaponKeys, cw::kSelectWeapon2}, {mountgun::kWeaponKeys, cw::kSwitchPrimaryWeapon}};
    for (const auto& q : quiet)
        want("NOT IN VR", cw::Place::kGun, q.action, mountgun::Quiet(mountgun::State::kGun, q.what));
    want("TRIGGER", cw::Place::kGun, cw::kFire, !mountgun::Quiet(mountgun::State::kGun, mountgun::kFire));
    want("Y", cw::Place::kGun, cw::kInteract, !mountgun::Quiet(mountgun::State::kGun, mountgun::kUse));
    Report("w4", "the jet's, the tank's and a mounted gun's own controls do what the prompts say", wrong == 0, "%d controls pressed, %d wrong", tried, wrong);
}

void Settings() {
    int wrong = 0, tried = 0;
    const auto is = [&](const char* what, const char* now, const char* want) {
        ++tried;
        if (!Same(now, want)) {
            ++wrong;
            std::printf("    %s: %s, wanted %s\n", what, Shown(now), Shown(want));
        }
    };
    const cw::Place foot = cw::Place::kFoot;
    const cw::Has has;
    cw::Has none;
    none.hands = none.grenades = false;
    const gp::Answers all = All();
    gp::Answers a = all;
    is("the zoom without the mod's hands", cw::HintText(cw::kZoom, nullptr, all, foot, none, kTouch), "LEFT TRIGGER");
    is("a grenade without them by hand", cw::HintText(cw::kThrowGrenade, nullptr, all, foot, none, kTouch), "NOT IN VR");
    cw::Has light = has;
    light.light = true;
    is("the weapon's light on no control", cw::HintText(cw::kWeaponLight, nullptr, all, foot, has, kTouch), "NOT IN VR");
    is("... by the free hand (lightbutton)", cw::HintText(cw::kWeaponLight, nullptr, all, foot, light, kTouch), "TRIGGER AT LIGHT");
    is("... in a seat", cw::HintText(cw::kWeaponLight, nullptr, all, cw::Place::kSeat, light, kTouch), "NOT IN VR");
    is("the knife", cw::HintText(cw::kMeleeAttack, nullptr, all, foot, has, kTouch), "GRIP AT LEFT RIBS");
    a.use = false;
    is("a door without use by hand", cw::TagText(Use(cw::kInteract, 0, 2.0f), a, foot, has, kTouch), "Y");
    is("the RPG without it", cw::TagText(Use(cw::kReload, 0, 2.0f), a, foot, has, kTouch), "X");
    ++tried;
    if (const gp::Tag t = Use(cw::kReload, 0, 2.0f); !cw::HoldShown(t, cw::TagControl(t, a, foot, has), foot)) {
        ++wrong;
        std::printf("    the RPG without use by hand: X isn't said to be held\n");
    }
    a = all, a.guns = false;
    gp::Tag gun;
    gun.icon = gp::kIconGun, gun.hold = true;
    is("a gun on the ground", cw::TagText(gun, all, foot, has, kTouch), "GRIP");
    is("... not by hand", cw::TagText(gun, a, foot, has, kTouch), "X");
    is("the train's pick-up tip, not by hand", cw::HintText(cw::kReload, "ID_H_MES_SP_FINALE_HOLD_TO_PICKUP_WEAPON", a, foot, has, kTouch), "HOLD X");
    a = all, a.tap = false;
    gp::Tag car;
    car.icon = gp::kIconVehicle;
    is("a vehicle's way in", cw::TagText(car, all, foot, has, kTouch), "GRIP");
    is("... with no grip the interact key", cw::TagText(car, a, foot, has, kTouch), "Y");
    is("an interact tip with none", cw::HintText(cw::kInteract, nullptr, a, foot, has, kTouch), "Y");
    is("a use point out of a hand's reach", cw::TagText(Use(cw::kInteract, 0, 50.0f), all, foot, has, kTouch), "Y");
    is("the reload hint", cw::ReloadText(foot, has, kTouch), "X");
    is("... in a seat", cw::ReloadText(cw::Place::kSeat, has, kTouch), "X");
    is("... driving the tank, where only X held reloads", cw::ReloadText(cw::Place::kTank, has, kTouch), "HOLD X");
    is("... at a mounted gun, where X is quiet", cw::ReloadText(cw::Place::kGun, has, kTouch), "NOT IN VR");
    a = all, a.use = a.onFoot = false;  // (no use by hand: the key's own prompt)
    is("a reload prompt in the tank", cw::TagText(Use(cw::kReload, 0, 2.0f), a, cw::Place::kTank, has, kTouch), "X");
    ++tried;
    if (const gp::Tag t = Use(cw::kReload, 0, 2.0f); !cw::HoldShown(t, cw::TagControl(t, a, cw::Place::kTank, has), cw::Place::kTank)) {
        ++wrong;
        std::printf("    a reload prompt in the tank: X isn't said to be held\n");
    }
    is("a quick-time key", cw::HintText(0x3C, nullptr, all, foot, has, kTouch), "GRIP");
    a = all, a.quickTime = false;
    is("... with qte 0", cw::HintText(0x3C, nullptr, a, foot, has, kTouch), nullptr);
    is("the gun of a seat", cw::TagText(Use(cw::kFire, 0, 5.0f), all, cw::Place::kGun, has, kTouch), "TRIGGER");
    is("a prompt that wants the other gun's key", cw::TagText(Use(cw::kSelectWeapon2, 0, 5.0f), all, foot, has, kTouch), "Y");
    int places = 0;
    places += cw::PlaceOf(0, false, false, false, 1) != cw::Place::kFoot;
    places += cw::PlaceOf(0, false, false, false, -1) != cw::Place::kFoot;
    places += cw::PlaceOf(0, false, false, false, 0) != cw::Place::kSeat;
    places += cw::PlaceOf(0, false, false, true, 1) != cw::Place::kSeat;
    places += cw::PlaceOf(0, false, true, true, 0) != cw::Place::kGun;
    places += cw::PlaceOf(1, true, true, true, 0) != cw::Place::kJetBack;
    places += cw::PlaceOf(2, false, false, true, 0) != cw::Place::kPod;
    Report("w5", "the settings, and the places told apart", wrong == 0 && places == 0, "%d asked, %d wrong; %d of 7 places wrong", tried, wrong, places);
}

void OneGun() {
    int tips = 0, wrong = 0, old = 0;
    for (const TipRow& r : kTips) {
        const int slot = r.place == cw::Place::kFoot ? cw::SlotOfTip(r.action) : -1;
        const bool named = Same(r.word, "HOLD Y") && r.action != cw::kSwitchPrimaryWeapon;  // (that one is the key that goes between the two)
        if (named != (slot >= 0)) {
            ++wrong;
            std::printf("    %s %s: slot %d for %s\n", r.level, r.sid, slot, Shown(r.word));
        }
        if (slot < 0)
            continue;
        ++tips;
        // From each other gun, by the rule Y held goes by without the tip: two guns, or three (the launcher in slot 5, another gun in slot 1).
        for (const int from : {0, 1, 5}) {
            if (from == slot)
                continue;
            for (const int launcher : {5, 1})  // (1: the gun in slot 1 a launcher too, Rock and a Hard Place's Stinger)
                old += slotkeys::SwapSlot(from, launcher, true, true) != slot;
            wrong += cw::TipPick(slot, 0, from) != slot || cw::TipPick(slot, 5000, from) != slot;  // (Y held from its last second on)
            wrong += cw::TipPick(slot, 60000, from) != -1;                                         // (long gone: as ever)
        }
        wrong += cw::TipPick(slot, 1000, slot) != -1;  // (up already: Y held goes on as ever)
    }
    wrong += cw::TipPick(-1, 0, 0) != -1;
    const bool plaza = slotkeys::SwapSlot(1, 5, true, true) == 0 && cw::TipPick(cw::SlotOfTip(cw::kSelectWeapon5), 700, 1) == 5;
    Report("w14", "a tip that asks for one gun: Y held raises it", wrong == 0 && tips > 0 && old > 0 && plaza,
           "%d tips, %d wrong; without this %d of the ways with three guns raise another gun first (Guillotine's plaza from the 870: %s)", tips, wrong, old,
           plaza ? "the M4A1, now the Javelin" : "NOT as thought");
}

void PlainJump() {
    const auto live = [](std::initializer_list<uint32_t> actions, qtelist::Status status = qtelist::Status::kOk) {
        qtelist::List l;
        l.status = status;
        for (uint32_t a : actions)
            l.at[l.count++].action = a;
        return l;
    };
    int wrong = 0, tried = 0;
    const auto is = [&](const char* what, cw::Control now, cw::Control want) {
        ++tried;
        if (now != want) {
            ++wrong;
            std::printf("    %s: %s, wanted %s\n", what, Shown(cw::Word(now, kTouch)), Shown(cw::Word(want, kTouch)));
        }
    };
    const cw::Control stick = cw::kRightStickClick, grip = cw::kGrip;
    {
        cw::JumpBox b;
        is("the train's jump (yaw and pitch always beside it)", cw::JumpWord(b, live({4, 5, 0x0C}), false, false, 1000), stick);
        is("... its success, the trigger gone", cw::JumpWord(b, live({4, 5}), false, false, 4000), stick);
        is("... the list not read just then", cw::JumpWord(b, live({}, qtelist::Status::kUnreadable), false, false, 5000), stick);
        is("the next box, a fight's", cw::JumpWord(b, live({4, 5, 0x40}), false, false, 9000), grip);
        is("... its success", cw::JumpWord(b, live({4, 5}), false, false, 9500), grip);
    }
    {
        cw::JumpBox b;
        is("the train's jump with the grips on it too (jumpgrips)", cw::JumpWord(b, live({4, 5, 0x0C}), false, true, 1000), grip);
        is("in a cutscene, where the grips answer it", cw::JumpWord(b, live({4, 5, 0x0C}), true, false, 2000), grip);
        is("play's jump beside a quick-time one", cw::JumpWord(b, live({0x0C, 0x40}), false, false, 3000), grip);
        is("... the other way round", cw::JumpWord(b, live({0x40, 0x0C}), false, false, 3000), grip);
        is("no list", cw::JumpWord(b, live({0x0C}, qtelist::Status::kUnreadable), false, false, 4000), grip);
        is("nothing awaited", cw::JumpWord(b, live({4, 5}), false, false, 5000), grip);
        is("another key's trigger", cw::JumpWord(b, live({0x23, 0x3C, 0x07}), false, false, 6000), grip);
        is("the jump", cw::JumpWord(b, live({0x0C}), false, false, 7000), stick);
        is("... long over", cw::JumpWord(b, live({}), false, false, 7000 + cw::kJumpBoxMs), grip);
    }
    Report("w15", "the quick-time box of a plain jump", wrong == 0, "%d boxes, %d wrong", tried, wrong);
}

// Each tip of the campaign: its rows' place in kTips, how many.
template <class F>
void EachTip(F&& f) {
    const int all = static_cast<int>(sizeof(kTips) / sizeof(kTips[0]));
    for (int i = 0, n = 0; i < all; i += n) {
        for (n = 1; i + n < all && kTips[i + n].row == n; ++n) {
        }
        f(i, n);
    }
}

void TipsOnce() {
    const cw::Has has;
    int wrong = 0;
    const auto bad = [&](bool is, const char* what, const char* sid) {
        if (is) {
            ++wrong;
            std::printf("    %s: %s\n", sid, what);
        }
    };
    for (const TipRow& r : kTips)
        bad(!tipsonce::TextOf(r.sid), "not in the table", r.sid);
    for (const tipsonce::Text& t : tipsonce::kTexts) {
        bool there = false;
        for (const TipRow& r : kTips)
            there |= Same(r.sid, t.sid);
        bad(!there, "no tip of the campaign's", t.sid);
        bad(t.lesson && *t.lesson && !tipsonce::BitOf(t.lesson), "a lesson with no bit", t.sid);
    }
    const auto ask = [&](int first, int n, uint64_t seen, bool early, bool own = false) {
        tipsonce::Row rows[tipsonce::kMostRows];
        for (int i = 0; i < n; ++i) {
            const TipRow& r = kTips[first + i];
            rows[i] = {r.sid, cw::HintControl(r.action, r.sid, gp::Answers{}, early ? cw::Place::kFoot : r.place, has) == cw::kNothing};
        }
        return tipsonce::Decide(rows, n, seen, own);
    };
    // The campaign's tips one after another on a new PC, then all of it again.
    uint64_t seen = 0;
    int tips = 0, first = 0, again = 0, stay = 0, never = 0, basic = 0;
    EachTip([&](int at, int n) {
        const tipsonce::Verdict v = ask(at, n, seen, false), e = ask(at, n, seen, true);
        const char* const sid = kTips[at].sid;
        bad(v.show != e.show || v.teaches != e.teaches, "another answer before the seat is told", sid);
        ++tips, first += v.show, never += v.why == tipsonce::Why::kNoControl, stay += v.why == tipsonce::Why::kStays;
        const tipsonce::Verdict own = ask(at, n, 0, false, true);
        basic += own.why == tipsonce::Why::kBasic;
        bad((ask(at, n, 0, false).why == tipsonce::Why::kBasic) != Same(sid, "ID_H_INT_SP_EARTHQUAKE2_CROUCH"), "a basic thing in a later mission", sid);
        bad(own.why == tipsonce::Why::kBasic && (own.show || std::strstr(kTips[at].level, "SP_New_York") != nullptr), "the first mission's own tip", sid);
        bad(v.show != (v.why == tipsonce::Why::kNew || v.why == tipsonce::Why::kStays), "shown for no reason", sid);
        bad((v.why == tipsonce::Why::kNew) != (v.teaches != 0), "teaches nothing, or it isn't said", sid);
        bad((v.why == tipsonce::Why::kNoControl) != (n == 1 && Same(kTips[at].word, "NOT IN VR")), "what it asks is on no control", sid);
        seen |= v.teaches;
        bad(v.why == tipsonce::Why::kNew && ask(at, n, seen, false).show, "again at once", sid);
    });
    EachTip([&](int at, int n) {
        const tipsonce::Verdict v = ask(at, n, seen, false);
        // (the same by another keeper that knows each lesson by its first text's id: taught.h)
        tipsonce::Row rows[tipsonce::kMostRows];
        for (int i = 0; i < n; ++i)
            rows[i] = {kTips[at + i].sid, false};
        const uint64_t lessons = tipsonce::LessonsOf(rows, n);
        uint64_t named = 0;
        bad(tipsonce::SeenBy(lessons, [&](const char* id) { return named |= tipsonce::BitOf(tipsonce::TextOf(id)->lesson), true; }) != lessons || named != lessons,
            "another keeper's names", kTips[at].sid);
        again += v.show;
        const char* const sid = kTips[at].sid;
        const bool waits = Same(sid, "ID_H_MES_SP_EARTHQUAKE2_REPEAT") || Same(sid, "ID_H_MES_SP_TANK_LASER_DESIGNATOR") ||
                           Same(sid, "ID_H_MES_SP_VALLEY_RESUPPLY_AT_AMMUNITION_DEPOT");
        bad(v.show != waits, waits ? "gone though the mission waits for it" : "shown a second time", sid);
    });
    const auto lesson = [](const char* sid) { return tipsonce::BitOf(tipsonce::TextOf(sid)->lesson); };
    const tipsonce::Row windows{"ID_H_MES_SP_EARTHQUAKE_SPRINT_PAST_WINDOWS", false}, zoom{"ID_H_MES_SP_TANK_TOGGLE_ZOOM", true},
        boost{"ID_H_MES_SP_TANK_BOOST_SPEED", false}, heading{"ID_H_MES_SP_NEW_YORK_WEAPON_CONTROLS", false}, other{"ID_H_MES_COOP_010_WAIT_FOR_YOUR_TEAMMATE", false};
    bad(tipsonce::Decide(&windows, 1, lesson("ID_H_MES_SP_EARTHQUAKE_TO_SPRINT"), false).show, "the same lesson in other words", windows.sid);
    const tipsonce::Row two[] = {zoom, boost}, unknown[] = {windows, other};
    bad(!tipsonce::Decide(two, 2, 0, true).show || tipsonce::Decide(two, 2, 0, true).teaches != lesson(boost.sid), "a row on no control beside a new one", boost.sid);
    bad(tipsonce::Decide(two, 2, lesson(boost.sid), true).show, "a row on no control beside a known one", zoom.sid);
    bad(!tipsonce::Decide(unknown, 2, ~0ull, true).show || !tipsonce::Decide(&other, 1, ~0ull, true).show, "a text not listed", other.sid);
    bad(!tipsonce::Decide(&heading, 1, ~0ull, true).show || !tipsonce::Decide(nullptr, 0, ~0ull, true).show, "nothing to go by: as the game has it", heading.sid);
    Report("w16", "the game's own tips once each on a PC", wrong == 0 && tips > 0 && first > again && again == stay,
           "%d tips, %d wrong: the campaign's first time %d of them shown (%d never, on no control), its second %d, each one the mission waits for; with the mod's own tips %d basic ones left to the first mission", tips, wrong, first,
           never, again, basic);
}

void TipsKept() {
    int wrong = 0;
    const auto word = [&](const char* text, int want) {
        char t[128];
        strcpy_s(t, text);
        wrong += tipsonce::TakeLines(t) != want || std::strstr(t, "tipsonce") != nullptr || std::strlen(t) != std::strlen(text);
    };
    word("", 1), word("controlwords 1\r\n", 1), word("tipsonce 0", 0), word("tipsonce 1\r\n", 1), word("a 1\r\ntipsonce 2\r\nb 2\r\n", 2), word("tipsonce", 1),
        word("tipsonce 0\ntipsonce 1\n", 1);
    wrong += tipsonce::TakeLines(nullptr) != tipsonce::kDefault;
    char out[tipsonce::kMostText];
    uint64_t all = 0;
    int lessons = 0;
    for (const tipsonce::Text& t : tipsonce::kTexts) {
        const uint64_t bit = tipsonce::BitOf(t.lesson);
        lessons += bit && !(all & bit);
        all |= bit;
        wrong += bit && tipsonce::Parse(out, tipsonce::Write(bit, out)) != bit;
    }
    const size_t whole = tipsonce::Write(~0ull, out);
    wrong += tipsonce::Parse(out, whole) != all || whole > sizeof(out) || tipsonce::Parse(out, tipsonce::Write(0, out)) != 0;
    int cut = 0;
    tipsonce::Write(~0ull, out);
    for (size_t n = 0; n <= whole; ++n)
        cut += (tipsonce::Parse(out, n) & ~all) != 0;
    const char later[] = "# another head\ncrouch\nsomething of a later build's that is a good deal longer than any line of ours\njet flares  \r\n\n\0\xff\nsprint";
    wrong += tipsonce::Parse(later, sizeof(later) - 1) != (tipsonce::BitOf("crouch") | tipsonce::BitOf("jet flares") | tipsonce::BitOf("sprint"));
    wrong += tipsonce::Parse(nullptr, 9) != 0;
    // The hook: off, the game's own first of all; dropped before the game builds the tip, kept as shown only once it has, its gun asked for all the same.
    const std::string own = Text("src\\controlwords.cpp");
    const size_t hook = own.find("uintptr_t __fastcall TipHook("), off = own.find("return g_tip(self, edx, w0, w1);", hook), no = own.find("return tipsonce::kDropped;", hook),
                 built = own.find("const uintptr_t r = g_tip(", hook), kept = own.find("if (static_cast<uint32_t>(r) != tipsonce::kDropped)\n        tipsonce::Shown(teaches);", hook),
                 none = std::string::npos;
    const bool wired = hook != none && off != none && no != none && built != none && kept != none && off < no && no < built && built < kept &&
                       own.find("    for (int i = 0; i < n; ++i)\n        NoteAsk(actions[i], place);") != none && own.find("    tipsonce::ReadText(text);") != none &&
                       own.find("    tipsonce::Load();") != none;
    Report("w17", "its word, its file, its place in the hook", wrong == 0 && cut == 0 && wired, "%d wrong; %d lessons in %zu bytes, cut anywhere %d wrong; the hook %s", wrong,
           lessons, whole, cut, wired ? "as thought" : "NOT as thought");
}

void Controllers() {
    const struct {
        const char* path;
        bool known;
        cw::Family family;
    } cases[] = {
        {"/interaction_profiles/oculus/touch_controller", true, cw::Family::kTouch},
        {"/interaction_profiles/hp/mixed_reality_controller", true, cw::Family::kTouch},
        {"/interaction_profiles/valve/index_controller", true, cw::Family::kIndex},
        {"/interaction_profiles/valve/frame_controller", true, cw::Family::kFrame},
        {"/interaction_profiles/microsoft/motion_controller", true, cw::Family::kMixed},
        {"/interaction_profiles/htc/vive_controller", true, cw::Family::kVive},
        {"/interaction_profiles/htc/vive_cosmos_controller", true, cw::Family::kTouch},
        {"(none)", false, cw::Family::kIndex},
        {"", false, cw::Family::kIndex},
        {nullptr, false, cw::Family::kIndex},
    };
    int wrong = 0;
    for (const auto& c : cases) {
        cw::Family f = cw::Family::kIndex;
        const bool known = cw::FamilyOf(c.path, f);
        wrong += known != c.known || f != c.family;
    }
    int bad = 0, count = 0;
    size_t longest = 0;
    static const char* const kKeys[] = {"SPACE", "SHIFT", "CTRL", "ALT", "TAB", "ENTER", "ESC", "MOUSE", "LMB", "RMB", "BUTTON", "WASD", "KEY", "D-PAD", "VIEW", "NUM"};
    for (int c = 1; c < cw::kControlCount; ++c)
        for (int f = 0; f < cw::kFamilies; ++f) {
            const char* const w = cw::kWords[c][f];
            ++count;
            bool ok = w && *w;
            for (const char* p = w; ok && *p; ++p)
                ok = (*p >= 'A' && *p <= 'Z') || *p == ' ';
            for (const char* key : kKeys)
                ok = ok && !std::strstr(w, key);
            ok = ok && std::strncmp(w, "ID_", 3) != 0;
            if (w && std::strlen(w) > longest)
                longest = std::strlen(w);
            if (!ok) {
                ++bad;
                std::printf("    control %d, %s: \"%s\"\n", c, cw::FamilyName(static_cast<cw::Family>(f)), w ? w : "(none)");
            }
        }
    int a = 0;  // (a jump is only the right stick's click, and A does nothing on foot)
    for (int action = 0; action < cw::kActionCount; ++action)
        a += cw::OnAction(cw::Place::kFoot, action, cw::Has{}) == cw::kA;
    a += cw::OnAction(cw::Place::kFoot, cw::kJump, cw::Has{}) != cw::kRightStickClick;
    Report("w6", "each controller's names", wrong == 0 && bad == 0 && a == 0 && longest < 128, "%d of %zu profiles wrong; %d of %d words bad, the longest %zu letters; A on foot or another jump: %d",
           wrong, sizeof(cases) / sizeof(cases[0]), bad, count, longest, a);
}

void Unknown() {
    int wrong = 0, tried = 0;
    const cw::Has has;
    const gp::Answers all = All();
    const auto alone = [&](const char* what, const char* now) {
        ++tried;
        if (now) {
            ++wrong;
            std::printf("    %s: %s, wanted left alone\n", what, now);
        }
    };
    for (int p = 0; p < cw::kPlaceKinds; ++p) {
        const cw::Place place = static_cast<cw::Place>(p);
        for (int action : {-1, 0x42, 0x80, 0x7FFFFFFF, 1000}) {
            alone("an action not known, a tip's", cw::HintText(action, "ID_H_MES_SP_TANK_THROTTLE", all, place, has, kTouch));
            alone("... a prompt's", cw::TagText(Use(action, 0, 2.0f), all, place, has, kTouch));
        }
        alone("a flag", cw::TagText(Use(cw::kFire, 0, 2.0f, usepoint::kFlagKind), all, place, has, kTouch));
        for (uint32_t icon : {0u, 0x77u, 0x78u, 0xFFFFFFFFu}) {
            gp::Tag t = Use(cw::kInteract, 0, 2.0f);
            t.icon = icon;
            alone("an icon not known (the co-op's with it)", cw::TagText(t, all, place, has, kTouch));
        }
    }
    alone("the map on foot", cw::HintText(46, nullptr, all, cw::Place::kFoot, has, kTouch));
    alone("the commo rose", cw::HintText(58, nullptr, all, cw::Place::kFoot, has, kTouch));
    // A text id that isn't one of ours: the action's own word, as with none.
    int by = 0;
    for (const char* sid : {"", "ID_H_MES_SP_FINALE_FIRE2", "id_h_mes_sp_finale_fire", "FIRE", "\xC3\xA9", "ID_H_MES_SP_BANK_HOLD_AIM_ON_TARGET_TO_LOCK_ON"})
        for (int action = 0; action < 0x42; ++action)
            by += !Same(cw::HintText(action, sid, all, cw::Place::kFoot, has, kTouch), cw::HintText(action, nullptr, all, cw::Place::kFoot, has, kTouch));
    by += Same(cw::HintText(cw::kZoom, "ID_H_MES_SP_FINALE_FIRE", all, cw::Place::kFoot, has, kTouch), cw::HintText(cw::kZoom, nullptr, all, cw::Place::kFoot, has, kTouch));
    by += !Same(cw::HintText(cw::kFire, "ID_H_MES_SP_FINALE_FIRE", all, cw::Place::kFoot, has, kTouch), "TRIGGER");
    Report("w7", "what isn't known stays", wrong == 0 && by == 0, "%d asked, %d wrong; %d words changed by an id that isn't listed", tried, wrong, by);
}

void Keys() {
    // The rules are never given the key's name: here what the game may have written, and the word over it, in its room or by the game's own assign.
    int wrong = 0, inPlace = 0, assigned = 0;
    for (const char* name : {"ID_IDK_E", "ID_IDK_LeftShift", "ID_IDB_Button_1", "ID_IDB_MouseMovement", "ID_IDB_MouseWheel", "1", "5", "", "ID_IDK_Space"}) {
        char room[64] = {};
        strcpy_s(room, name);
        gp::GameString s{room, room + std::strlen(name), room + std::strlen(name) + 1};
        const char* const word = cw::HintText(cw::kSprint, nullptr, All(), cw::Place::kFoot, cw::Has{}, kTouch);
        wrong += !cw::Whole(s);
        if (gp::Overwrite(s, word)) {
            ++inPlace;
            wrong += std::strcmp(room, word) != 0 || std::strlen(word) > std::strlen(name);
        } else {
            ++assigned;
            wrong += std::strcmp(room, name) != 0;  // (nothing written: the game's assign is asked)
        }
    }
    char b[4] = "ab";
    int broken = 0;
    broken += cw::Whole({nullptr, nullptr, nullptr});
    broken += cw::Whole({b, nullptr, b + 3});
    broken += cw::Whole({b + 2, b, b + 3});
    broken += cw::Whole({b, b + 2, b + 2});
    broken += cw::Whole({b, b + 2, b + 5000});
    broken += !cw::Whole({b, b, b + 1});
    Report("w8", "whatever key the player has there", wrong == 0 && broken == 0 && inPlace > 0 && assigned > 0,
           "%d names written over in place, %d by the game's own assign, %d wrong; %d of 6 strings told wrong", inPlace, assigned, wrong, broken);
}

void Sentences() {
    int wrong = 0, tried = 0;
    const auto is = [&](const wchar_t* id, const wchar_t* found, cw::Family f, bool guns, const wchar_t* want) {
        ++tried;
        gp::Answers a = All();
        a.guns = guns;
        const cw::Sentence* const s = cw::SentenceOf(id);
        const wchar_t* const now = s ? cw::SentenceText(*s, found, a, f) : nullptr;
        if (!(now == want || cw::SameWide(now, want))) {
            ++wrong;
            std::printf("    %ls: \"%ls\", wanted \"%ls\"\n", id ? id : L"(none)", now ? now : L"as it is", want ? want : L"as it is");
        }
    };
    const wchar_t* const equip = L"Equip weapons by walking close to them and holding RELOAD.";
    const wchar_t* const pause = L"You can always press Pause to access your objectives menu for more information.";
    const wchar_t* const pause2 = L"You can always press pause to access your objectives menu for more information.";
    const wchar_t* const b = L"You can always hold B to access your objectives menu for more information.";
    is(L"ID_M_HINT_SP10", equip, kTouch, true, L"Equip weapons by walking close to them and squeezing the grip.");
    is(L"ID_M_HINT_SP10", equip, kTouch, false, nullptr);
    is(L"ID_M_HINT_SP16", pause, kTouch, true, b);
    is(L"ID_M_HINT_SPQB03", pause2, kTouch, true, b);
    is(L"ID_M_HINT_SPQB03", pause2, cw::Family::kFrame, true, b);
    is(L"ID_M_HINT_SP16", pause, cw::Family::kIndex, true, L"You can always hold the right B to access your objectives menu for more information.");
    is(L"ID_M_HINT_SP16", pause, cw::Family::kMixed, true, nullptr);
    is(L"ID_M_HINT_SP16", pause, cw::Family::kVive, true, nullptr);
    is(L"ID_M_HINT_SP16", pause2, kTouch, true, nullptr);
    is(L"ID_M_HINT_SP16", L"Vous pouvez toujours appuyer sur Pause.", kTouch, true, nullptr);
    is(L"ID_M_HINT_SP16", L"", kTouch, true, nullptr);
    is(L"ID_M_HINT_SP16", nullptr, kTouch, true, nullptr);
    for (const wchar_t* id : {L"ID_M_HINT_SP1", L"ID_M_HINT_SP100", L"ID_M_HINT_SP11", L"ID_M_HINT_GN16", L"ID_M_BACK", L"ID_M_H", L"ID", L"", L"GRIP", L"id_m_hint_sp10"})
        is(id, equip, kTouch, true, nullptr);
    is(nullptr, equip, kTouch, true, nullptr);
    Report("w9", "the loading screen's sentences", wrong == 0, "%d asked, %d wrong", tried, wrong);
}

void Cost() {
    const cw::Has has;
    const gp::Answers all = All();
    const size_t before = g_asked;
    size_t letters = 0;
    constexpr int kTimes = 200000;
    const auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < kTimes; ++i) {
        const WorldRow& r = kWorld[static_cast<size_t>(i) % (sizeof(kWorld) / sizeof(kWorld[0]))];
        const gp::Tag t = Use(r.action, r.hold, r.radius);
        const cw::Control c = cw::TagControl(t, all, r.place, has);
        letters += cw::HoldShown(t, c, r.place);
        if (const char* w = cw::Word(cw::AfterHold(c), kTouch))
            letters += static_cast<size_t>(w[0]);
        letters += cw::SentenceOf(L"ID_IDK_E") != nullptr;
    }
    const double ns = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - start).count() / kTimes;
    Report("w10", "a prompt's word: no memory asked for, no search", g_asked == before && letters > 0 && ns < 5000.0, "%zu askings of the memory in %d prompts, %.0f ns each",
           g_asked - before, kTimes, ns);
}

void Places(const std::string& folder) {
    const struct {
        gamebuild::Build build;
        const char* file;
        const char* name;
    } images[] = {{gamebuild::kOriginal, "bf3_mem.exe", "the original build"}, {gamebuild::kUpdate1210, "bf3_mem_20261210_update.exe", "the 2026-12-10 update"}};
    for (const auto& i : images) {
        std::vector<uint8_t> bytes;
        if (!Read(folder + "\\" + i.file, bytes)) {
            std::printf("w11 SKIP  no %s\\%s here: %s's places not checked\n", folder.c_str(), i.file, i.name);
            ++g_skipped;
            continue;
        }
        const auto offset = [](uint32_t va) { return static_cast<size_t>(va) - 0x400000u; };
        const auto read = [&](uint32_t va, uint8_t* out, size_t n) {
            if (va < 0x400000u || offset(va) + n > bytes.size())
                return false;
            std::memcpy(out, bytes.data() + offset(va), n);
            return true;
        };
        uint32_t at = 0;
        const char* const what = cw::NotAsRead(i.build, read, &at);
        const uint32_t where = at;
        int let = 0;  // (one byte of each place turned: refused, each by its own name)
        for (int p = 0; p < cw::kPlaceCount; ++p) {
            uint8_t& byte = bytes[offset(cw::At(i.build, p))];
            byte ^= 0xFF;
            const char* const said = cw::NotAsRead(i.build, read);
            let += !said || std::strcmp(said, cw::kPlaces[p].what) != 0;
            byte ^= 0xFF;
        }
        for (const gp::Call& c : cw::kCalls) {
            uint8_t& byte = bytes[offset(gp::At(i.build, c.old, c.now)) + 1];
            byte ^= 0xFF;
            let += cw::NotAsRead(i.build, read) == nullptr;
            byte ^= 0xFF;
        }
        // Each function's return: the words the hook and the call have it take off the stack.
        const auto returns = [&](uint32_t from, uint32_t to, uint16_t words) {
            int seen = 0;
            for (uint32_t va = from; va + 2 < to; ++va)
                if (bytes[offset(va)] == 0xC2 && bytes[offset(va) + 1] == (words & 0xFF) && bytes[offset(va) + 2] == words >> 8)
                    ++seen;
            return seen;
        };
        const uint32_t tipAt = cw::At(i.build, cw::kTipAt), assignAt = cw::At(i.build, cw::kAssignAt);
        const int tip = returns(tipAt, tipAt + 0x300, 8), assign = returns(assignAt, assignAt + 0x78, 8);
        Report("w11", i.name, !what && let == 0 && tip > 0 && assign == 2, "%s%s (the last looked at %08X); %d changed bytes let through; the tip's returns of 8: %d, the assign's: %d",
               what ? "not as read: " : "every place as read", what ? what : "", where, let, tip, assign);
    }
    Report("w11", "a build not known is refused", cw::NotAsRead(gamebuild::kUnknown, [](uint32_t, uint8_t*, size_t) { return true; }) != nullptr, "no address for it");
}

void Wiring() {
    const std::string skin = Text("src\\skin.cpp"), grip = Text("src\\gripprompts.cpp"), input = Text("src\\input.cpp"), own = Text("src\\controlwords.cpp");
    if (skin.empty() || grip.empty() || input.empty() || own.empty()) {
        std::printf("w12 SKIP  no src here\n");
        ++g_skipped;
        return;
    }
    const size_t no = std::string::npos;
    const size_t fn = skin.find("void ReadWeaponSelection() {"), none = skin.find("controlwords::ReadText(nullptr);", fn), text = skin.find("controlwords::ReadText(text);", fn),
                 loop = skin.find("for (char* line = text; line && *line;)", fn);
    const bool reader = fn != no && none != no && text != no && loop != no && none < text && text < loop;
    // Every way in from the game's hooks is behind On() or gives back what it was given with it off.
    const auto has = [](const std::string& where, const char* what) { return where.find(what) != std::string::npos; };
    const bool name = has(grip, "    if (controlwords::On()) {\n        const bool tag"), hint = has(grip, "    if (controlwords::On())\n        controlwords::OnHint(");
    const bool hold = has(own, "    if (!On())\n        return hold;"), asked = has(own, "return On() && record ? SentenceOf(record[0]) : nullptr;");
    const bool tip = has(own, "    if (!g_on.load(std::memory_order_relaxed))\n        return g_tip(self, edx, w0, w1);");
    const bool turn = has(grip, "    controlwords::OnFrame(g_hooked);\n    if (g_hooked)\n        Collect();") && has(grip, "!controlwords::Wanted()) || !gamebuild::Known()");
    const bool profile = has(input, "controlwords::NoteProfile(name);");
    // The quick-time box asks for its word where it read GRIP; Y held asks for the tip's gun before its own rule, past the refusal of a gun on the ground.
    const bool box = has(grip, "g_result(record, nullptr, controlwords::QteWords(record[0], kGripWide), -1);") &&
                     has(own, "    if (!On() || !SameWide(key, L\"ID_IDK_Space\"))\n        return grip;");
    const size_t pick = input.find("void PickAsked(PickAsk ask) {"), ground = input.find("no weapon picked: %s is on the ground", pick),
                 gun = input.find("ask == PickAsk::kY ? controlwords::TipSlot(gameSlot) : -1; tip >= 0", pick), rule = input.find("slotkeys::SwapSlot(", pick);
    const bool y = pick != no && ground != no && gun != no && rule != no && ground < gun && gun < rule &&
                   has(own, "const uint64_t tip = On() ? g_tipAsks.load(std::memory_order_relaxed) : 0;\n    return tip ? ");
    Report("w12", "the wiring; off, each of the game's own calls passes as it was", reader && name && hint && hold && asked && tip && turn && profile && box && y,
           "the word read before the lines %s; names %s, tips %s and %s, hold %s, sentences %s; its turn %s; the controller's profile %s; the quick-time box %s; Y held %s",
           reader ? "yes" : "NO", name ? "yes" : "NO", hint ? "yes" : "NO", tip ? "yes" : "NO", hold ? "yes" : "NO", asked ? "yes" : "NO", turn ? "yes" : "NO",
           profile ? "yes" : "NO", box ? "yes" : "NO", y ? "yes" : "NO");
}

void Document() {
    const std::string doc = Text("docs\\research\\prompt-words.md");
    if (doc.empty()) {
        std::printf("w13 SKIP  no docs\\research\\prompt-words.md here\n");
        ++g_skipped;
        return;
    }
    // A line with the level's file, the text id and the box, for each row.
    const auto line = [&](const char* level, const char* sid, const std::string& box) {
        for (size_t at = 0; at < doc.size();) {
            size_t end = doc.find('\n', at);
            if (end == std::string::npos)
                end = doc.size();
            const std::string l = doc.substr(at, end - at);
            if (l.find(std::string("(") + level + ")") != std::string::npos && l.find(std::string("| ") + (*sid ? sid : "(none)") + " |") != std::string::npos &&
                l.size() >= box.size() && l.compare(l.size() - box.size(), box.size(), box) == 0)
                return true;
            at = end + 1;
        }
        return false;
    };
    int missing = 0;
    for (const WorldRow& r : kWorld)
        if (!line(r.level, r.sid, r.word ? std::string("| ") + (r.holdShown ? "HOLD" : "PRESS") + " **" + r.word + "** |" : "| no box |")) {
            ++missing;
            std::printf("    no row for %s %s\n", r.level, r.sid);
        }
    for (const TipRow& r : kTips)
        if (!line(r.level, r.sid, r.word ? std::string("| **") + r.word + "** |" : "| no box |")) {
            ++missing;
            std::printf("    no row for %s %s\n", r.level, r.sid);
        }
    int sentences = 0;
    for (const cw::Sentence& s : cw::kSentences) {
        std::string id;
        for (const wchar_t* p = s.id; *p; ++p)
            id += static_cast<char>(*p);
        sentences += doc.find(id) != std::string::npos;
    }
    Report("w13", "the document has every row", missing == 0 && sentences == 3, "%zu prompts and %zu tips, %d missing; %d of 3 sentences", sizeof(kWorld) / sizeof(kWorld[0]),
           sizeof(kTips) / sizeof(kTips[0]), missing, sentences);
}

}  // namespace

int main(int argc, char** argv) {
    Words();
    World();
    Tips();
    Controls();
    Settings();
    Controllers();
    Unknown();
    Keys();
    Sentences();
    Cost();
    Places(argc > 1 ? argv[1] : "build");
    Wiring();
    Document();
    OneGun();
    PlainJump();
    TipsOnce();
    TipsKept();
    std::printf("controlwordstest: %d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed;
}
