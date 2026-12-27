// The look walked to from the soldier's own weapon and the view held over every hand-over (src/aimback.h, header only, as aim.cpp, xr_runtime.cpp and
// camera.cpp run it with weapon.txt "aimback 1"), without the game. Each check prints PASS, FAIL or SKIP; the exit code is the number failed.
//   b1  the word: 0, 1, 2, alone, its line taken out of the text and no other touched, none and no file the default, a word it's inside of not it
//   b2  the walk on a made soldier: the weapon in hand's slot and the others', the second list pointer, a weapon switch; the slot with its pitch 0 as a scene
//       leaves it found (the reason 56 of the scene ends in the logs waited a second)
//   b3  every refusal: another soldier's component, a freed weapon, a broken link, a vehicle under it, no weapon yet, one with no aiming, angles not set, junk
//   b4  the game's own code in both builds has every step of the walk (build\bf3_mem.exe, build\bf3_mem_20261210_update.exe; SKIP without them)
//   b5  the logged scene ends of 2026-12-17 played: each one's state at its end, the look taken on the first frame of play
//   b6  a load's new soldier (his own facing, his first moments), a wait for a weapon, a walk the game's camera never follows given up, the AT4's 4 s
//   b7  a scripted turn's end: at once when the game lets the look go, 1.5 s while it holds it or without the walk
//   b8  the alley before Vladimir's death and the other ends, picture by picture (viewturn.h's own turn, pictures built ahead or not): the body shown never
//       moves with the word on; with it off it jumps (the fault, made here); a real cut shown; the stick's turn kept in a held picture
//   b9  the walk where the head looks from the first frame after a scene (walkturn.h)
//   b11 the game taking the look over, Comrades' pictures of 2026-12-22: gone over to its camera, no jump
//   b12 a scene that begins straight from play (item 84): its first picture where the last one was
//   b13 the same, picture by picture: the owner's own flick to the left at the archway (27 degrees) and ours of 2026-12-22: no jump
//   b14 the same from the game with the gun 25 degrees left of the look: no swing out and back
//   b10 the wiring as the sources have it, and all of it behind the word
// Usage: aimbacktest [<folder with the two images>]   (its own folder by default)

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "../src/aimback.h"
#include "../src/aimrules.h"
#include "../src/viewturn.h"
#include "../src/walkturn.h"

namespace {

int g_checks = 0, g_failed = 0;
void Check(bool ok, const char* id, const std::string& what) {
    ++g_checks;
    g_failed += !ok;
    std::printf("%-4s %s  %s\n", id, ok ? "PASS" : "FAIL", what.c_str());
}
std::string F(const char* f, ...) {
    char text[1024];
    va_list a;
    va_start(a, f);
    std::vsnprintf(text, sizeof(text), f, a);
    va_end(a);
    return text;
}
constexpr float kDeg = aimback::kDeg;

// ---- b1 ----
void Word() {
    using aimback::ReadWord;
    const int standard = aimback::kOnByDefault ? 1 : 0;
    const auto read = [](const char* text, std::string* left = nullptr) {
        std::vector<char> copy(text, text + std::strlen(text) + 1);
        ReadWord(copy.data());
        if (left)
            *left = copy.data();
        return aimback::g_word.load();
    };
    std::string left;
    const bool values = read("aimback 1") == 1 && read("aimback 0") == 0 && read("aimback 2\r\n") == 2 && read("aimback") == 1 && read("aimback\r\nlookresume 0\r\n") == 1 &&
                        read("  aimback 1\r\n") == 1;
    const bool none = read("aimslots 1\n") == standard && read("") == standard && (ReadWord(nullptr), aimback::g_word.load() == standard);
    const bool inside = read("noaimback 1\n") == standard && read("aimbacks 1\n") == standard && read("aimback 7\n") == standard;
    read("standin 0\r\naimback 1\r\naimslots 0 1\r\n", &left);
    const bool out = left == "standin 0\r\n          \naimslots 0 1\r\n";
    read("aimback 1\naimback 0\nwatch", &left);
    const bool twice = aimback::g_word.load() == 0 && left == "         \n         \nwatch";
    Check(values && none && inside && out && twice, "b1",
          F("the word's values %d, the default with none and no file %d, a word it's inside of %d, its line alone taken out %d, the last of two %d", values, none, inside, out, twice));
    ReadWord(nullptr);
}

// ---- A made soldier (the places the walk goes by) ----
struct Memory {
    std::map<uint32_t, uint32_t> words;
    std::map<uint32_t, bool> gone;  // pages (4 KB) that can't be read
    int reads = 0;
    void Put(uint32_t at, uint32_t v) { words[at] = v; }
    void Put(uint32_t at, float v) {
        uint32_t b;
        std::memcpy(&b, &v, 4);
        words[at] = b;
    }
    bool Read(uintptr_t at, void* out, size_t size) {
        ++reads;
        if (gone.count(static_cast<uint32_t>(at) >> 12))
            return false;
        uint8_t* o = static_cast<uint8_t*>(out);
        for (size_t i = 0; i < size; ++i) {
            const uint32_t a = static_cast<uint32_t>(at + i);
            const auto w = words.find(a & ~3u);
            o[i] = w == words.end() ? 0 : static_cast<uint8_t>(w->second >> (8 * (a & 3)));
        }
        return true;
    }
};
constexpr uint32_t kSoldier = 0x10000000, kParts = 0x11000000, kList = 0x12000000;
struct Soldier {
    Memory m;
    uint32_t at = kSoldier, parts = kParts, list = kList;
    int count = 0;
    static uint32_t Weapon(uint32_t list, int k) { return list + 0x10000 * (k + 1); }
    static uint32_t Slot(uint32_t list, int k) { return Weapon(list, k) + 0x3000; }
    explicit Soldier(int weapons = 4, uint32_t shift = 0) : at(kSoldier + shift), parts(kParts + shift), list(kList + shift), count(weapons) {
        m.Put(at + 0x35C, parts);
        m.Put(parts + 0xB8, at);
        m.Put(parts + 0xBC, list);
        m.Put(parts + 0xC0, list + 4 * weapons);
        m.Put(parts + 0xD4, parts + 0x800);
        m.Put(parts + 0xD8, parts + 0x900);
        m.Put(parts + 0x904, 2u);
        for (int k = 0; k < weapons; ++k) {
            const uint32_t w = Weapon(list, k), sim = w + 0x1000, data = w + 0x2000, slot = Slot(list, k), owner = w + 0x4000;
            m.Put(list + 4 * k, w);
            m.Put(w + 0x144, sim);
            m.Put(sim, data), m.Put(sim + 4, owner), m.Put(sim + 8, slot);
            m.Put(owner, at);
            m.Put(data + 0x10, data + 0x40);
            m.Put(slot, data + 0x40);
            m.Put(slot + 0xC, 1.7127f), m.Put(slot + 0x18, -0.0549f);
        }
    }
    void Hand(int k) { m.Put(parts + 0x804, static_cast<uint32_t>(k)); }
    void Look(float yaw, float pitch) {
        for (int k = 0; k < count; ++k)
            m.Put(Slot(list, k) + 0xC, yaw), m.Put(Slot(list, k) + 0x18, pitch);
    }
    aimback::Place Walk() {
        return aimback::Walk(at, [&](uintptr_t a, void* o, size_t n) { return m.Read(a, o, n); });
    }
};

void Walks() {
    using aimback::Why;
    Soldier s;
    s.Hand(0);
    aimback::Place p = s.Walk();
    const int reads = s.m.reads;
    const bool first = p.why == Why::kFound && p.yaw == Soldier::Slot(kList, 0) + 0xC && p.weapon == Soldier::Weapon(kList, 0) && p.others == 3 && p.atYaw == 1.7127f &&
                       p.atPitch == -0.0549f && p.forced == 0;
    bool others = true;
    for (int k = 0; k < p.others; ++k)
        others = others && p.other[k] == Soldier::Slot(kList, k + 1) + 0xC;
    s.Hand(3);
    p = s.Walk();
    const bool switched = p.why == Why::kFound && p.yaw == Soldier::Slot(kList, 3) + 0xC && p.others == 3 && p.other[0] == Soldier::Slot(kList, 0) + 0xC;
    const bool whose = p.number == 3 && p.NumberOf(Soldier::Slot(kList, 1) + 0xC) == 1 && p.NumberOf(p.yaw) == 3 && p.NumberOf(p.yaw + 4) == -1 && p.NumberOf(0) == -1;
    aimback::Cost cost;
    int said = 0;
    for (int k = 0; k < 5000; ++k)
        if (cost.Note(2.0, 1000 + k))
            ++said, cost.Said(1000 + k);
    s.m.Put(kParts + 0xC, 0x0400u);  // (the byte at +0xD: bit 4)
    p = s.Walk();
    const bool second = p.why == Why::kFound && p.yaw == Soldier::Slot(kList, 2) + 0xC;
    s.m.Put(kParts + 0xC, 0u);
    s.Look(2.0f, 0.0f);
    s.m.Put(kParts + 0x390, 2u);
    p = s.Walk();
    const bool level = p.why == Why::kFound && p.atPitch == 0.0f && p.forced == 2;
    s.m.Put(kList + 4, 0u);  // (an empty place in the list, a knife with no aiming)
    s.m.Put(Soldier::Weapon(kList, 2) + 0x144, 0u);
    p = s.Walk();
    const bool sparse = p.why == Why::kFound && p.others == 1;
    Check(whose && said == 1, "b2", F("whose slot a copy is of told by its place in the list %d; the walk's time said %d time(s) in 5000 walks", whose, said));
    Check(first && others && switched && second && level && sparse, "b2",
          F("the hand's slot %d, the others' %d, after a switch %d, by the second pointer %d, a pitch of 0 from a scene %d, an empty place and a weapon with no aiming skipped %d; "
            "%d reads for 4 weapons",
            first, others, switched, second, level, sparse, reads));

    // b3
    int wrong = 0, asked = 0;
    std::string which;
    const auto refused = [&](const char* name, Why want, auto&& change) {
        Soldier t;
        t.Hand(1);
        change(t);
        const Why got = t.Walk().why;
        ++asked;
        if (got != want)
            ++wrong, which += F(" [%s: %s]", name, aimback::Say(got));
    };
    const uint32_t w = Soldier::Weapon(kList, 1), slot = Soldier::Slot(kList, 1);
    refused("no soldier", Why::kNoSoldier, [](Soldier& t) { t.at = 0; });
    refused("unreadable soldier", Why::kNoWeapons, [](Soldier& t) { t.m.gone[(kSoldier + 0x35C) >> 12] = true; });
    refused("a vehicle", Why::kNoWeapons, [](Soldier& t) { t.m.Put(kSoldier + 0x35C, 0u); });
    refused("another's component", Why::kNoWeapons, [](Soldier& t) { t.m.Put(kParts + 0xB8, kSoldier + 0x100); });
    refused("no list", Why::kNoneInHand, [](Soldier& t) { t.m.Put(kParts + 0xBC, 0u), t.m.Put(kParts + 0xC0, 0u); });
    refused("a list too long", Why::kNoneInHand, [](Soldier& t) { t.m.Put(kParts + 0xC0, kList + 4000); });
    refused("a place past the list", Why::kNoneInHand, [](Soldier& t) { t.Hand(9); });
    refused("an empty hand", Why::kNoneInHand, [](Soldier& t) { t.m.Put(kList + 4, 0u); });
    refused("no aiming", Why::kNoAim, [&](Soldier& t) { t.m.Put(w + 0x144, 0u); });
    refused("a freed weapon", Why::kNoAim, [&](Soldier& t) { t.m.gone[(w + 0x144) >> 12] = true; });
    refused("another's weapon", Why::kNotOurs, [&](Soldier& t) { t.m.Put(w + 0x4000, kSoldier + 0x100); });
    refused("another's slot", Why::kNotOurs, [&](Soldier& t) { t.m.Put(slot, 0x12345678u); });
    refused("a freed slot", Why::kNotOurs, [&](Soldier& t) { t.m.gone[slot >> 12] = true; });
    refused("on a vehicle", Why::kAttached, [&](Soldier& t) { t.m.Put(slot + 4, 0x13000000u), t.m.Put(0x13000020u, 1u); });
    refused("on a vehicle, junk", Why::kAttached, [&](Soldier& t) { t.m.Put(slot + 4, 0x13000000u), t.m.Put(0x13000020u, 1u), t.Look(1.0f, 40.0f); });
    refused("not set", Why::kNotSet, [](Soldier& t) { t.Look(0.0f, 0.0f); });
    refused("not a number", Why::kNoAngles, [](Soldier& t) { t.Look(NAN, 0.0f); });
    refused("junk", Why::kNoAngles, [](Soldier& t) { t.Look(1.0f, 40.0f); });
    refused("attached, let go", Why::kFound, [&](Soldier& t) { t.m.Put(slot + 4, 0x13000000u); });
    Check(wrong == 0, "b3", F("%d soldiers with one thing changed each: %d answered wrong%s", asked, wrong, which.c_str()));
}

// ---- r1 to r3: on something that moves, both angles 0, another weapon ----
void Rides() {
    using aimback::Go;
    using aimback::Place;
    using aimback::Why;
    // r1: a train's roof. The slot walked to, relative to the train, handed over once with the camera's pitch on it; never twice for the same soldier and train.
    const uint32_t kTrain = 0x13000000u;
    const auto ride = [&](Soldier& s, uint32_t train) {
        for (int k = 0; k < 4; ++k)
            s.m.Put(Soldier::Slot(kList, k) + 4, train);
        s.m.Put(train + 0x20, 1u);
    };
    Soldier s(4);
    s.Hand(1), s.Look(1.0f, 0.05f);
    ride(s, kTrain);
    const Place p = s.Walk();
    const bool walked = p.why == Why::kAttached && p.yaw == Soldier::Slot(kList, 1) + 0xC && p.on == kTrain && p.others == 3 && p.atYaw == 1.0f;
    aimback::Now n;
    n.soldier = s.at, n.now = 100000;
    aimback::Ride r;
    bool take = false;
    int waits = 0;
    Go go = Go::kWait;
    for (; go == Go::kWait && !take && waits < 100; ++waits, n.now += 14) {  // (no camera, then one still the scene's, then its own)
        n.haveCamera = waits >= 5, n.cameraYaw = 2.5f, n.cameraPitch = waits >= 9 ? 0.06f : -0.6f;
        go = r.Step(p, false, n, take);
    }
    const bool taken = take && go == Go::kWait && waits == 10;
    const Go again = r.Step(p, false, n, take);  // (let go by its checks: searched for)
    const bool once = again == Go::kSearch && !take;
    ride(s, kTrain + 0x1000);
    r.Step(s.Walk(), false, n, take);
    const bool another = take;
    r.Scene();
    r.Step(s.Walk(), true, n, take);
    const bool held = !take;
    r.Step(s.Walk(), false, n, take);
    const bool scene = take;
    aimback::Ride never;
    n.cameraPitch = 0.6f;
    int asked = 0;
    for (go = Go::kWait; go == Go::kWait && asked < 100; ++asked, n.now += 14)
        go = never.Step(p, false, n, take);
    const bool off = go == Go::kSearch && !take && asked >= 20 && asked <= 24;
    Soldier foot(4);
    foot.Hand(1);
    aimback::Ride none;
    const bool onFoot = none.Step(foot.Walk(), false, n, take) == Go::kSearch && !take;
    aimback::Follow f;
    const bool follow = f.Step(p, n) == Go::kSearch;
    Check(walked && taken && once && another && held && scene && off && onFoot && follow, "r1",
          F("on a train: the slot walked to %d, taken in the first picture with its camera %d (%d waits), once %d, another train's %d, after a scene %d, never beside a held one %d, "
            "with its camera elsewhere searched for after %d pictures %d, on foot not its %d %d",
            walked, taken, waits, once, another, scene, held, asked, off, onFoot, follow));

    // r2: both angles exactly 0: waited for with a new soldier, the look with an old one the camera agrees with, waited for and searched for otherwise.
    Soldier z(4);
    z.Hand(0);
    aimback::Follow g;
    aimback::Now m;
    m.soldier = z.at, m.serial = 3, m.haveCamera = true, m.cameraYaw = 0.05f, m.cameraPitch = 0.0f;
    z.Look(0.0f, 0.0f);
    int born = 0;
    for (m.now = 100000; g.Step(z.Walk(), m) == Go::kWait && born < 200; ++born)
        m.now += 14;
    m.now += 14;
    const bool kept = g.Step(z.Walk(), m) == Go::kTake;
    m.cameraYaw = 1.4f;
    m.now += 14;
    const bool elsewhere = g.Step(z.Walk(), m) == Go::kWait;
    const Place level = z.Walk();
    Check(born >= 107 && born <= 109 && kept && elsewhere && level.why == Why::kNotSet && level.others == 3, "r2",
          F("both angles 0: a new soldier's waited for %d pictures of 14 ms, then the look, the camera there too, %d; the camera elsewhere not %d", born, kept, elsewhere));

    // r3: another weapon in his hands: a jump of the look is put back for 400 ms, not while the game holds the look, not at a scene's end.
    Soldier w(4);
    w.Hand(0), w.Look(1.0f, 0.1f);
    aimback::Follow h;
    aimback::Now q;
    q.soldier = w.at, q.serial = 3, q.haveCamera = true, q.cameraYaw = 1.0f, q.cameraPitch = 0.1f;
    int before = 0, after = 0;
    for (q.now = 100000; q.now < 103000; q.now += 14)
        h.Step(w.Walk(), q), before += h.Switched(q.now);
    w.Hand(2);
    for (const uint64_t to = q.now + 1000; q.now < to; q.now += 14)
        h.Step(w.Walk(), q), after += h.Switched(q.now);
    w.Hand(0);
    w.m.Put(kParts + 0x390, 2u);
    h.Step(w.Walk(), q);
    const bool game = !h.Switched(q.now);
    w.m.Put(kParts + 0x390, 0u);
    h.Scene(q.now += 14);
    w.Hand(3);
    h.Step(w.Walk(), q);
    const bool end = h.taken && !h.Switched(q.now);
    Check(before == 0 && after == 29 && game && end, "r3",
          F("a switch: %d pictures before, %d of 14 ms after it put back; not the game's own hold %d, nor a scene's end %d", before, after, game, end));

    // r3b: a scene that turns him within those 400 ms is seen: only the look the new slot had is the change's own.
    Soldier v(4);
    v.Hand(0), v.Look(1.0f, 0.1f);
    v.m.Put(Soldier::Slot(v.list, 2) + 0xC, 2.5f);  // (nobody wrote that one since)
    aimback::Follow k;
    q.now = 200000, q.soldier = v.at;
    for (const uint64_t to = q.now + 3000; q.now < to; q.now += 14)
        k.Step(v.Walk(), q);
    v.Hand(2);
    k.Step(v.Walk(), q);
    const bool own = k.SwitchJump(2.5f, q.now) && k.SwitchJump(2.51f, q.now + 33) && !k.SwitchJump(2.5f, q.now + aimback::kSwitch);
    const auto told = [&](bool armed, bool before) {  // the game turns him from 1.0 by 20 degrees a frame, from 42 ms after the change
        aimrules::JumpWatch w;
        for (int n = 1; n <= 40; ++n) {
            const uint64_t at = q.now + 28 + 14 * n;
            const float look = 1.0f + 0.35f * static_cast<float>(n);
            const bool excused = before ? k.Switched(at) : k.SwitchJump(look, at);
            if (aimrules::JudgeJump(w, excused ? 0.0f : 0.35f, armed, true, at) == aimrules::Jump::kScripted)
                return n;
        }
        return -1;
    };
    const int armed = told(true, false), empty = told(false, false), armedWas = told(true, true), emptyWas = told(false, true);
    Check(own && armed == 4 && empty == 1 && armedWas > 25 && emptyWas > 25, "r3b",
          F("the new slot's own look excused %d; a scene's turn 42 ms after a change told by frame %d with a gun, %d without (all of the 400 ms excused: %d and %d)", own, armed, empty,
            armedWas, emptyWas));
}

// ---- b4: the code ----
void Code(const std::string& folder) {
    struct Pattern {
        const char* what;
        const char* bytes;  // "." any
        int most;
    };
    static const Pattern kPatterns[] = {
        {"the weapon in hand: +0xD bit 4, +0xD8 or +0xD4, the list +0xBC to +0xC0",
         "56 8b f1 f6 46 0d 04 74 08 8b 8e d8 00 00 00 eb 06 8b 8e d4 00 00 00 85 c9 75 04 33 c0 eb 05 e8 . . . . 8b 8e c0 00 00 00 2b 8e bc 00 00 00 c1 f9 02 3b c1 72", 2},
        {"its number: +4", "8b 41 04 c3", 1 << 20},
        {"its aiming: +0x144", "8b 81 44 01 00 00 c3", 100},
        {"the soldier's yaw through +0x35C", "8b 8f 5c 03 00 00 85 c9 74 . e8 . . . . 8b f0 85 f6 74 . 8b ce e8 . . . . 85 c0 74 . 8b ce e8", 10},
        {"the slot read at a tick: +8, +0xC, +0x18", "8b 43 08 d9 40 0c d9 5b 0c d9 40 18 d9 5b 10", 1},
        {"the slot made: its data's word, what it's attached to", "89 38 89 58 04 89 58 08 f3 0f 11 40 0c", 1},
        {"the owner's soldier: +4, its first word", "8b 43 04 8b 08 8b 89 68 02 00 00 e8", 1},
        {"the game's hold on the look let go: +0x390", "c7 81 90 03 00 00 00 00 00 00 c3", 1},
        {"the game's hold and its transform", "8b 86 90 03 00 00 0f 28 86 70 03 00 00", 1},
        {"every other weapon's made a copy: +0xBC to +0xC0", "8b be bc 00 00 00 8b b6 c0 00 00 00 3b fe", 1},
    };
    for (const char* name : {"bf3_mem.exe", "bf3_mem_20261210_update.exe"}) {
        std::ifstream f(folder + name, std::ios::binary);
        if (!f) {
            std::printf("b4   SKIP  %s not in %s\n", name, folder.c_str());
            continue;
        }
        const std::vector<uint8_t> image((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        const size_t end = std::min<size_t>(image.size(), 0x1c5e000);
        int missing = 0;
        std::string list;
        for (const Pattern& p : kPatterns) {
            std::vector<int> want;
            std::istringstream in(p.bytes);
            for (std::string b; in >> b;)
                want.push_back(b == "." ? -1 : std::stoi(b, nullptr, 16));
            int found = 0;
            for (size_t at = 0x1000; at + want.size() <= end; ++at) {
                if (image[at] != want[0])
                    continue;
                size_t k = 1;
                while (k < want.size() && (want[k] < 0 || image[at + k] == want[k]))
                    ++k;
                found += k == want.size();
            }
            if (!found || found > p.most)
                ++missing, list += F(" [%s: %d places]", p.what, found);
        }
        Check(missing == 0, "b4", F("%s: %d of 10 steps of the walk not in its code as read%s", name, missing, list.c_str()));
    }
}

// ---- b5: the ends in the log ----
void Ends() {
    // build\logs\bf3vr_1217_owner_last_before_pimax.log: the scene's end, how long the look took to be found again, and how the end left things.
    struct End {
        const char* at;
        int ms;
        enum How { kZeroPitch, kOtherGun, kHandOnView, kViewOff, kNewSoldier, kNoGunYet } how;
    };
    static const End kEnds[] = {
        {"09:54:21.119", 920, End::kZeroPitch},    {"09:54:38.117", 3904, End::kOtherGun},  {"09:58:49.581", 1769, End::kNewSoldier}, {"09:59:28.206", 2009, End::kViewOff},
        {"10:02:47.934", 5523, End::kNewSoldier},  {"10:03:05.836", 1293, End::kOtherGun},  {"10:07:03.689", 903, End::kZeroPitch},   {"10:07:22.591", 4143, End::kOtherGun},
        {"10:12:00.529", 10275, End::kNewSoldier}, {"10:18:35.554", 1301, End::kZeroPitch}, {"10:19:18.007", 959, End::kViewOff},     {"10:22:15.744", 3403, End::kZeroPitch},
        {"10:55:13.091", 900, End::kZeroPitch},    {"10:55:37.856", 8057, End::kZeroPitch}, {"10:56:04.694", 1699, End::kZeroPitch},  {"10:56:18.074", 973, End::kHandOnView},
        {"10:59:07.640", 2306, End::kZeroPitch},   {"(a gun given 200 ms on)", 0, End::kNoGunYet},
    };
    int late = 0, before = 0, n = 0;
    std::string list;
    for (const End& e : kEnds) {
        aimback::Follow f;
        Soldier s;
        s.Hand(0);
        uint64_t t = 100000;
        aimback::Now now;
        now.haveCamera = true, now.cameraYaw = 1.7127f, now.cameraPitch = -0.0549f, now.serial = 7;
        const auto step = [&](Soldier& who) {
            now.now = t += 14;
            now.soldier = who.at;
            const aimback::Go go = f.Step(who.Walk(), now);
            now.lookedLast = now.wrote = go == aimback::Go::kTake;
            now.wroteYaw = 1.7127f, now.wrotePitch = -0.0549f;
            return go;
        };
        for (int k = 0; k < 200; ++k)
            step(s);
        for (int k = 0; k < 300; ++k)
            f.Scene(t += 14);
        now.lookedLast = now.wrote = false;
        Soldier other(4, 0x400000);
        other.Hand(0);
        Soldier* who = &s;
        switch (e.how) {
        case End::kZeroPitch: s.Look(1.7127f, 0.0f); break;
        case End::kOtherGun: s.Hand(2); break;
        case End::kHandOnView: break;
        case End::kViewOff: now.cameraYaw = 1.2f; break;  // (the camera still coming back from the scene)
        case End::kNewSoldier: who = &other, now.serial = 8; break;
        case End::kNoGunYet: s.m.Put(kParts + 0xD4, 0u); break;
        }
        const uint64_t end = t + 14;
        aimback::Go go = step(*who);
        while (go != aimback::Go::kTake && t - end < 5000) {
            if (e.how == End::kNoGunYet && t - end >= 200)
                s.m.Put(kParts + 0xD4, kParts + 0x800);
            go = step(*who);
        }
        const int ms = static_cast<int>(t - end), allowed = e.how == End::kNoGunYet ? 224 : 0;
        ++n;
        before += e.ms;
        if (ms > allowed)
            ++late, list += F(" [%s: %d ms]", e.at, ms);
    }
    Check(late == 0, "b5", F("%d scene ends (17 of the log, %.1f s each before): %d not on the first frame of play%s", n, before / 17000.0f, late, list.c_str()));
}

// ---- b6, b7 ----
void Rules() {
    using aimback::Go;
    Soldier a, b(4, 0x400000);
    a.Hand(0), b.Hand(0);
    b.Look(4.0f, 0.1f);
    aimback::Follow f;
    aimback::Now n;
    n.now = 50000, n.soldier = a.at, n.serial = 1, n.haveCamera = true, n.cameraYaw = 1.7127f, n.cameraPitch = -0.0549f;
    const bool start = f.Step(a.Walk(), n) == Go::kTake && f.first && !f.newFacing;
    n.lookedLast = true;
    n.now += 14;
    const bool on = f.Step(a.Walk(), n) == Go::kTake && !f.first;
    // A load while the look went on: nobody for a while, then him with the camera still the old one's, then his.
    n.soldier = 0, n.now += 14;
    const bool nobody = f.Step(aimback::Place{}, n) == Go::kSearch;
    n.soldier = b.at, n.now += 1000;
    const bool waits = f.Step(b.Walk(), n) == Go::kWait;
    n.cameraYaw = 4.0f, n.cameraPitch = 0.1f, n.now += 28;
    const bool faces = f.Step(b.Walk(), n) == Go::kTake && f.first && f.newFacing && f.Young(n.now) && !f.Young(n.now + 1500);
    n.serial = 2, n.now += 14;  // (his serial counted a moment later: still him)
    const bool same = f.Step(b.Walk(), n) == Go::kTake && !f.first;
    n.serial = 3, n.now += 5000;  // (another life at the same address)
    const bool again = f.Step(b.Walk(), n) == Go::kTake && f.first && f.newFacing;
    aimback::Follow g = f;
    n.soldier = a.at, n.haveCamera = false, n.now += 5000;
    bool noCamera = g.Step(a.Walk(), n) == Go::kWait;
    n.now += 310;
    noCamera = noCamera && g.Step(a.Walk(), n) == Go::kTake && g.newFacing;
    Check(start && on && nobody && waits && faces && same && again && noCamera, "b6",
          F("the first soldier %d %d, nobody %d, a new one waits for his camera %d, his own facing taken %d, one soldier though counted late %d, a new life at the same address %d, "
            "no camera 0.3 s %d",
            start, on, nobody, waits, faces, same, again, noCamera));

    // Never followed: given up after 2 s (4 with the AT4), not a moment of it, nor while the game holds the look; the next scene tries it again.
    const auto off = [&](bool at4, uint32_t forced, int offFor) {
        Soldier s;
        s.Hand(0);
        s.m.Put(kParts + 0x390, forced);
        aimback::Follow h;
        aimback::Now o;
        o.now = 1000, o.soldier = s.at, o.serial = 1, o.haveCamera = true, o.cameraYaw = 1.7127f, o.cameraPitch = -0.0549f, o.at4 = at4;
        h.Step(s.Walk(), o);
        o.lookedLast = o.wrote = true;
        o.wrotePitch = -0.0549f;
        for (int ms = 0; ms < 6000; ms += 14) {
            o.now += 14;
            o.wroteYaw = ms < offFor ? 2.3f : 1.7127f;
            if (h.Step(s.Walk(), o) == Go::kSearch) {
                const bool stays = h.Step(s.Walk(), o) == Go::kSearch;
                h.Scene(o.now);
                o.wrote = false;
                return stays && h.Step(s.Walk(), o) == Go::kTake ? ms : -2;
            }
        }
        return -1;
    };
    const int never = off(false, 0, 99999), at4 = off(true, 0, 99999), moment = off(false, 0, 1900), held = off(false, 2, 99999);
    // Behind the game's own menu (aim.cpp takes nothing for written there) the camera follows nothing for as long as it is up: the look isn't given up for it, nor for
    // the first 1.9 s after it. (Written on behind the menu, as till 2026-12-22, it was gone after 2 s and the mouse steered.)
    const auto paused = [&](bool counted) {
        Soldier s;
        s.Hand(0);
        aimback::Follow h;
        aimback::Now p;
        p.now = 1000, p.soldier = s.at, p.serial = 1, p.haveCamera = true, p.cameraYaw = 1.7127f, p.cameraPitch = -0.0549f;
        h.Step(s.Walk(), p);
        p.lookedLast = p.wrote = true;
        p.wrotePitch = -0.0549f;
        for (int ms = 0; ms < 60000; ms += 14) {
            p.now += 14;
            p.wrote = ms >= 40000 || counted;
            p.wroteYaw = ms < 41900 ? 2.3f : 1.7127f;
            if (h.Step(s.Walk(), p) != Go::kTake)
                return ms;
        }
        return -1;
    };
    const int behindMenu = paused(false), asBefore = paused(true);
    // No weapon for good: the search has it after 3 s, as before.
    Soldier bare;
    bare.m.Put(kParts + 0xD4, 0u);
    aimback::Follow w;
    aimback::Now o;
    o.now = 1000, o.soldier = bare.at;
    int waited = 0;
    while (w.Step(bare.Walk(), o) == Go::kWait && waited < 9000)
        o.now += 14, waited += 14;
    Check(never >= 2000 && never < 2050 && at4 >= 4000 && at4 < 4050 && moment == -1 && held == -1 && waited >= 3000 && waited < 3050 && behindMenu == -1 && asBefore >= 2000 &&
              asBefore < 2050, "b6",
          F("the camera never on it: the search asked after %d ms, %d with the AT4; off 1.9 s %d, held by the game %d (-1: never asked); no weapon: after %d ms; 40 s behind the "
            "game's menu and 1.9 s more: %d (counted there, as before: after %d ms)", never, at4, moment, held, waited, behindMenu, asBefore));

    aimback::Follow q;
    q.taken = q.turnHeld = true;
    const uint64_t free = aimback::Quiet(q, 1500), fight = aimback::Quiet(q, 1500, true);
    q.forced = 2;
    const uint64_t holding = aimback::Quiet(q, 1500);
    q.taken = false, q.forced = 0;
    Check(free == aimback::kQuiet && free <= 150 && holding == 1500 && fight == 1500 && aimback::Quiet(q, 1500) == 1500, "b7",
          F("the head aims %d ms after the last move of a scripted turn the game held the look in (4 of its ticks), %d while it holds it, %d in a fist fight, 1500 without the walk",
            static_cast<int>(free), static_cast<int>(holding), static_cast<int>(fight)));

    // Turns by the word itself: the hold (ms from the turn's start, as BackStep reads it) against the wait 200 ms into the turn's own pause at 2000.
    const auto wait = [&](int heldFrom, int heldTo) {
        Soldier s;
        s.Hand(0);
        aimback::Follow h;
        aimback::Now o;
        o.soldier = s.at, o.serial = 1, o.haveCamera = true, o.cameraYaw = 1.7127f, o.cameraPitch = -0.0549f;
        for (int ms = -3000; ms <= 2200; ms += 14) {
            o.now = static_cast<uint64_t>(100000 + ms);
            s.m.Put(kParts + 0x390, ms >= heldFrom && ms < heldTo ? 2u : 0u);
            h.Step(s.Walk(), o);
            if (ms > -14 && ms <= 0)
                h.TurnBegins(o.now);
        }
        return static_cast<int>(aimback::Quiet(h, 1500));
    };
    const int never2 = wait(0, 0), whole = wait(-100, 1990), late = wait(300, 1500), before = wait(-250, -50), old = wait(-2900, -2000), still = wait(-100, 9999);
    Check(never2 == 1500 && whole == 150 && late == 150 && before == 150 && old == 1500 && still == 1500, "b7",
          F("a pause in a turn the game never held the look in is no end of it: %d ms waited; held through it %d, from its middle %d, just before it %d, 2 s before it %d, still held %d", never2,
            whole, late, before, old, still));
}

// ---- b8: the pictures ----
struct Play {
    bool on = true;         // "aimback 1"
    float back = 25.0f;     // degrees the player's camera comes back from the scene's
    float away = 0.0f;      // ... metres
    int oldOwn = 1;         // the old way: frames without a look at the end (no fresh weapon camera), then the mouse's
    int gapAt = 0, gap = 0;  // frames without a look later in play
    float stick = 0.0f;     // degrees a frame through all of play
    int ahead = 0;          // pictures built before the one shown (a PC that builds one ahead)
    float headYaw = 20.0f;
};
struct Shown {
    float jump = 0.0f;     // the body's largest step from one picture to the next, the stick's turn taken off (degrees)
    float walkOff = 0.0f;  // the walk's line off the head's in play (degrees), from the first frame of play
};
Shown Run(const Play& p) {
    constexpr int kScene = 40, kFrames = 160;
    constexpr float kRoom = 1.1f;
    const float head = p.headYaw * kDeg, hand = head - 12.0f * kDeg;
    aimback::SceneEnd end;
    aimback::LookHold hold;
    camera::ViewTurn published{};
    published.head[1] = std::sin(head / 2), published.head[3] = std::cos(head / 2);
    published.lookSign = -1.0f;
    bool sceneHeld = false;
    float slot = kRoom + p.back * kDeg, cameraYaw = slot;
    float sBody = 0.0f, sHeld = 0.0f, handYaw = 0.0f, base = 0.0f, turned = 0.0f, last = 0.0f;
    bool haveBody = false, going = false, haveLast = false;
    int mode = -1, run = 0;
    Shown out;
    struct Built {
        bool scripted;
        float body, camera, taken;
    };
    std::vector<Built> built;
    for (int f = 0; f < kFrames; ++f) {
        const uint64_t now = 1000 + 14 * f;
        // The build: the game's camera, turned by the turn published last.
        const bool scripted = f < kScene;
        float m[16] = {};
        const float yaw = scripted ? kRoom : cameraYaw;
        const float s = std::sin(yaw), c = std::cos(yaw);
        m[0] = -c, m[2] = -s, m[5] = 1.0f, m[8] = s, m[10] = -c, m[15] = 1.0f;
        m[12] = scripted ? 0.0f : p.away;
        camera::ViewTurn turn = published;
        viewturn::Level level{};
        const float place[3] = {m[12], m[13], m[14]};
        if (p.on && !scripted) {
            turn.controllerYaw = end.Player(static_cast<uint32_t>(f), yaw, place, turn.controllerYaw, turn.haveLook, now);
            sceneHeld = end.held;
        }
        const float taken = viewturn::Turn(m, turn, scripted, 1, false, level, nullptr, scripted ? head : 0.0f);  // (the scene shown where the head faced)
        if (p.on && scripted)
            end.Scripted(static_cast<uint32_t>(f), yaw + taken, place, now);
        built.push_back({scripted, std::atan2(m[8], -m[10]) + head, yaw, taken});
        // The picture shown, p.ahead builds back.
        const int at = f - p.ahead;
        if (at < 0)
            continue;
        const Built& b = built[at];
        const float stick = b.scripted ? 0.0f : p.stick * kDeg;
        if (haveLast) {
            const float step = std::fabs(aimback::Gap(b.body, last)) / kDeg;
            out.jump = std::max(out.jump, step - (b.scripted ? 0.0f : std::fabs(p.stick)));
        }
        last = b.body, haveLast = true;
        // xr_runtime.cpp's frame: the newest build's camera and yaw taken out, the scene's run by the picture shown.
        run = b.scripted ? run + 1 : 0;
        const bool cutscene = run >= 3;
        if (mode == 1) {
            if (p.on && sceneHeld)
                sHeld = built.back().taken;
            sBody = built.back().camera + sHeld, haveBody = true;
        }
        const int play = at - kScene;
        const bool gone = p.gap && play >= p.gapAt && play < p.gapAt + p.gap;
        const bool canLook = !b.scripted && (p.on || play >= p.oldOwn) && !gone;
        bool look = false;
        float lookYaw = 0.0f;
        if (canLook) {
            if (!going)
                base = haveBody ? sBody : slot + hand, turned = 0.0f;
            going = true;
            turned += stick;
            lookYaw = base - (hand + turned);
            handYaw = hand;
            look = true;
        } else {
            going = false;
        }
        const float view = handYaw;
        if (p.on && hold.Step(!cutscene && !b.scripted, look, mode == 0, haveBody, 5, now)) {
            look = true;
            lookYaw = sBody - stick - view;
        }
        if (look) {
            sBody = lookYaw + view, mode = 0;
        } else {
            if (mode != 1)
                sHeld = mode < 0 ? view : built.back().taken;
            if (cutscene)
                sHeld = built.back().taken;
            sBody = built.back().camera + sHeld;
            mode = 1;
        }
        haveBody = true;
        // The walk (walkturn.h) against the head's line, in play.
        if (canLook && p.on) {
            walkturn::Frame w;
            w.head = head, w.look = w.written = true, w.hand = view, w.held = sHeld, w.haveBody = true, w.body = sBody;
            out.walkOff = std::max(out.walkOff, walkturn::Apart(walkturn::WalkLine(lookYaw, walkturn::Turn(w)), walkturn::HeadLine(sBody, head)) / kDeg);
        }
        // The game: its tick (every second frame) reads the slot; with no look written it is still turning the soldier back.
        if (canLook)
            slot = lookYaw;
        else if (!b.scripted)
            slot -= 1.7f * kDeg;
        if (f & 1)
            cameraYaw = slot;
        published.haveLook = look, published.lookYaw = lookYaw, published.currentYaw = view, published.controllerYaw = sHeld;
    }
    return out;
}
void Pictures() {
    Play p;
    const Shown now = Run(p);
    p.on = false;
    const Shown was = Run(p);
    Check(now.jump < 0.05f && was.jump > 20.0f, "b8",
          F("a scene's end with the player's camera 25 degrees off it: the picture's largest step %.2f degrees with the word on, %.1f with it off", now.jump, was.jump));
    float most = 0.0f, walk = 0.0f;
    int runs = 0;
    for (float back : {-55.0f, -15.3f, 0.0f, 3.0f, 37.0f, 59.0f})
        for (int ahead : {0, 1, 2})
            for (float headYaw : {-100.0f, 0.0f, 20.0f, 170.0f}) {
                Play q;
                q.back = back, q.ahead = ahead, q.headYaw = headYaw;
                const Shown r = Run(q);
                most = std::max(most, r.jump), walk = std::max(walk, r.walkOff);
                ++runs;
            }
    Check(most < 0.05f, "b8", F("%d ends (the camera 0 to 59 degrees off, 0 to 2 pictures built ahead, the head anywhere): the largest step %.3f degrees", runs, most));
    // A frame without a look in play, and ten; with the stick turning.
    Play g;
    g.gapAt = 30, g.gap = 1;
    const float one = Run(g).jump;
    g.gap = 10, g.stick = 1.5f;
    const float ten = Run(g).jump;
    g.on = false, g.stick = 0.0f, g.back = 0.0f, g.oldOwn = 0;  // (the gap alone: nothing at the scene's end)
    const float old = Run(g).jump;
    Check(one < 0.05f && ten < 0.05f && old > 1.0f, "b8",
          F("frames of play with no look written: one %.2f degrees, ten with the stick turning %.2f; ten with the word off %.1f", one, ten, old));
    Play c;
    c.back = 90.0f;
    const float turn = Run(c).jump;
    c.back = 10.0f, c.away = 4.0f;
    const float moved = Run(c).jump;
    Check(turn > 88.0f && turn < 92.0f && moved > 9.0f && moved < 11.0f, "b8", F("a cut shown as the game makes it: 90 degrees off %.1f, 10 off and 4 m away %.1f", turn, moved));
    aimback::LookHold h;
    h.Step(true, true, false, true, 5, 1000);
    const bool held = h.Step(true, false, true, true, 5, 1014), still = h.Step(true, false, true, true, 5, 1500), over = !h.Step(true, false, true, true, 5, 2100),
               stays = !h.Step(true, false, false, true, 5, 2114);
    h.Step(true, true, false, true, 5, 3000);
    const bool other = !h.Step(true, false, true, true, 6, 3014);
    h.Step(true, true, false, true, 5, 4000);
    const bool scene = !h.Step(false, false, true, true, 5, 4014) && !h.Step(true, false, false, true, 5, 4028);
    Check(held && still && over && stays && other && scene, "b8",
          F("the hold: a frame %d, half a second %d, let go after a second %d and not begun again %d, never for a new soldier %d nor over a scene or a scripted turn %d", held, still,
            over, stays, other, scene));
    // A long frame just as the scene ends, a scene long gone, a vehicle's seat.
    const auto ends = [](uint32_t builds, uint64_t after, bool seat, int& said) {
        const float here[3] = {};
        aimback::SceneEnd e;
        e.Scripted(100, 0.5f, here, 1000);
        const float yaw = e.Player(100 + builds, 0.5f + 20.0f * kDeg, here, 0.0f, false, 1000 + after, seat);
        said = e.said;
        const bool again = e.Player(101 + builds, 0.5f + 20.0f * kDeg, here, 0.0f, false, 1014 + after, seat) == yaw && !e.said;
        return again ? yaw / kDeg : 999.0f;
    };
    int said[5] = {};
    const float stall = ends(1, 300, false, said[0]), stalled = ends(1, 900, false, said[1]), gone = ends(1, 1200, false, said[2]), apart = ends(20, 300, false, said[3]),
                seat = ends(1, 14, true, said[4]);
    Check(std::fabs(stall + 20.0f) < 0.01f && std::fabs(stalled + 20.0f) < 0.01f && gone == 0.0f && apart == 0.0f && seat == 0.0f && said[0] == 1 && said[1] == 1 && said[2] == 3 &&
              said[3] == 3 && said[4] == 4, "b8",
          F("a frame of 300 ms at a scene's end: %.1f degrees taken back, 900 ms %.1f; 1.2 s %.1f, 20 pictures and 300 ms %.1f, in a vehicle's seat %.1f, each said once (%d %d %d %d %d)", stall,
            stalled, gone, apart, seat, said[0], said[1], said[2], said[3], said[4]));
    Check(walk < 0.05f, "b9", F("the walk's line off the head's from the first frame of play after those %d ends: %.3f degrees at most", runs, walk));
}

// ---- b11: the game takes the look over ----
// The pictures of Comrades, 2026-12-22 00:15:11.713 to 12.4 ("aimback 1", viewlog; the hand and the head at 0, 129.69 written): the camera of each, the scene's
// from .883. gap: degrees more between the written yaw and the camera from the start on. hand: the gun's yaw off the head's (taken out of the turn's pictures, the
// scene's have the head's); sceneFrom: the scene's first picture. What each showed against the camera's own turn: the most in one picture.
// What a picture moved that neither standing still nor the camera's own turn explains (degrees): the smaller of the two where both go one way, else 0. (A picture that
// stands while the camera comes to it doesn't jump.)
float Jump(float moved, float own) {
    return moved * (moved - own) > 0.0f ? std::min(std::fabs(moved), std::fabs(moved - own)) : 0.0f;
}
float Take(bool on, float gap, int ahead, float& endOff, bool& flagged, float hand = 0.0f, int sceneFrom = 7) {
    static const struct { int ms; float yaw; } kLog[] = {{0, 134.42f}, {27, 136.73f}, {44, 140.04f}, {58, 143.41f}, {106, 147.00f}, {120, 154.10f}, {157, 161.42f},
        {170, 165.84f}, {184, 169.49f}, {200, 172.17f}, {217, 176.49f}, {234, 180.70f}, {248, 185.16f}, {266, 189.01f}, {284, 193.34f}};
    constexpr float kWritten = 129.69f;
    aimback::TakeOver over;
    std::vector<float> outs{hand * kDeg};
    float last = 0.0f, lastYaw = 0.0f, most = 0.0f;
    const int n = static_cast<int>(std::size(kLog));
    flagged = false;
    for (int f = 0; f < std::max(n, sceneFrom) + 60; ++f) {
        const uint64_t ms = 5000 + (f < n ? kLog[f].ms : kLog[n - 1].ms + 14 * (f - n + 1));
        const float yaw = (f < n ? kLog[f].yaw : kLog[n - 1].yaw) + gap;
        const bool look = f < 2, scripted = f >= sceneFrom;
        const float place[3] = {0.1f * f, 0.0f, 0.0f};
        float body = 0.0f;
        for (int eye = 0; eye < 2; ++eye) {
            const float published = scripted ? 0.0f : outs[outs.size() > static_cast<size_t>(ahead) ? outs.size() - 1 - ahead : 0];
            float taken = look ? (kWritten - yaw) * kDeg : published;
            if (on)
                taken = over.Step(100 + f, yaw * kDeg, place, taken, look, scripted, ms + eye);
            body = yaw + taken / kDeg;
            if (on)
                over.Shown(100 + f, body * kDeg, yaw * kDeg, place, look, ms + eye);
            if (eye)
                outs.push_back(on && !look && !scripted && over.easing ? taken : look ? hand * kDeg : published);  // (xr_runtime.cpp: the hand's yaw, or what was taken while flagged)
            else if (f)
                most = std::max(most, Jump(aimback::Gap((body - last) * kDeg, 0.0f) / kDeg, look ? 0.0f : aimback::Gap((yaw - lastYaw) * kDeg, 0.0f) / kDeg));
        }
        flagged |= over.easing;
        endOff = std::fabs(aimback::Gap(body * kDeg, yaw * kDeg)) / kDeg;
        last = body, lastYaw = yaw;
    }
    return most;
}
void TakesOver() {
    float end = 0.0f, endWas = 0.0f, most = 0.0f, mostEnd = 0.0f;
    bool flagged = false;
    const float now = Take(true, 0.0f, 0, end, flagged), was = Take(false, 0.0f, 0, endWas, flagged);
    Check(now < 1.5f && was > 6.9f && end < 0.01f, "b11",
          F("Comrades 00:15:11.757 replayed: beyond the camera's own turn a picture moved %.2f degrees at most with the word on, %.2f off; on the game's camera at the end (%.3f off)", now, was, end));
    int runs = 0;
    for (float gap = -45.0f; gap <= 45.0f; gap += 5.0f)
        for (int ahead = 0; ahead < 3; ++ahead) {
            const float step = Take(true, gap, ahead, end, flagged);
            most = std::max(most, step / std::max(1.0f, std::fabs(gap + 7.04f))), mostEnd = std::max(mostEnd, end), ++runs;
        }
    Check(most < 0.19f && mostEnd < 0.01f, "b11", F("%d more, the camera to 52 degrees off, 0 to 2 pictures built ahead: at most %.2f of the gap in one picture (the longest 48 ms), %.3f degrees off at the end", runs, most, mostEnd));
    // The gun off the look (the owner's 25 degrees): the turn's pictures have the hand's yaw taken out, the scene's the head's. The scene from the turn's first
    // picture to long after it was gone over to.
    const float his = Take(true, -25.0f, 0, end, flagged, 25.0f), hisWas = Take(false, -25.0f, 0, endWas, flagged, 25.0f);
    float ofIt = 0.0f, ofItEnd = 0.0f;
    int starts = 0;
    for (float hand = -45.0f; hand <= 45.0f; hand += 15.0f)
        for (int from : {2, 3, 4, 7, 11, 20, 45, 80})
            for (int ahead = 0; ahead < 3; ++ahead) {
                const float step = Take(true, -hand, ahead, end, flagged, hand, from);
                ofIt = std::max(ofIt, step / std::max(1.0f, std::fabs(hand) + 7.04f)), ofItEnd = std::max(ofItEnd, end), ++starts;
            }
    Check(his < 1.0f && hisWas > 20.0f && ofIt < 0.19f && ofItEnd < 0.01f, "b11",
          F("the same with the gun 25 degrees off the look, the scene a moment after the turn: %.2f degrees at most in a picture, %.2f with the word off; %d more (to 45 degrees, the scene 0 to "
            "1.2 s after the turn): at most %.2f of it, %.3f degrees off at the end", his, hisWas, starts, ofIt, ofItEnd));
    // A cut, a stale picture, the look back at once.
    const float here[3] = {}, there[3] = {4.0f, 0.0f, 0.0f};
    const auto first = [&](float cameraYaw, const float* where, uint64_t after, uint64_t* late = nullptr) {
        aimback::TakeOver o;
        o.Shown(1, 0.0f, 0.2f, here, true, 1000);
        const float taken = o.Step(2, cameraYaw, where, 0.0f, false, false, 1000 + after);
        if (late)
            *late = o.late;
        return taken;
    };
    uint64_t tooLate = 0, stalled = 0;
    aimback::TakeOver o;
    o.Shown(1, 0.0f, 0.2f, here, true, 1000);
    const bool held = std::fabs(o.Step(2, 0.2f, here, 0.0f, false, false, 1014) + 0.2f) < 1e-5f;
    const bool back = o.Step(3, 0.2f, here, -0.2f, true, false, 1028) == -0.2f && !o.easing;
    Check(held && back && first(0.2f, there, 14) == 0.0f && first(1.6f, here, 14) == 0.0f && first(0.2f, here, 1200, &tooLate) == 0.0f && tooLate == 1200 &&
              std::fabs(first(0.2f, here, 400, &stalled) + 0.2f) < 1e-5f && !stalled, "b11",
          "the first picture where the last was, the look back at once; a cut away, a turn past 60 degrees and a picture 1.2 s old shown as the game makes them, one long frame not");
    // A frame of 350 ms in the middle of it: a tenth of a second of it at most in that picture.
    aimback::TakeOver s;
    s.Shown(1, 0.0f, 20.0f * kDeg, here, true, 1000);
    float was2 = 0.0f, longest = 0.0f, last = 0.0f;
    uint64_t ms = 1000;
    for (uint32_t build = 2; build < 90; ++build) {
        ms += build == 12 ? 350 : 14;
        last = 20.0f + s.Step(build, 20.0f * kDeg, here, 0.0f, false, false, ms) / kDeg;
        s.Shown(build, last * kDeg, 20.0f * kDeg, here, false, ms);
        longest = std::max(longest, std::fabs(last - was2)), was2 = last;
    }
    Check(longest < 7.6f && std::fabs(last - 20.0f) < 0.01f, "b11", F("a frame of 350 ms while 20 degrees go in: %.1f degrees in it at most, all in at the end (%.1f)", longest, last));
}

// ---- b13: a scene whose first picture is the scripted camera's (Vladimir's death at the archway: the owner's "slight flick to the left that activates the cutscene") ----
// The pictures of two starts, the hand and the head at 0: ours of 2026-12-22 00:32:00.771 to 01.531 ("aimback 1", viewlog), the owner's own of 2026-12-17 10:58:13.035 to
// .801 (read off his film, 30 pictures a second). ms and the game's camera; the first `looks` with the look written at `written`, the rest the scene's, straight ahead at 0.
// The largest step of one picture, degrees.
struct Shot { int ms; float yaw; };
float SceneTake(const Shot* log, int n, int looks, const float* written, bool on, float& endOff) {
    aimback::TakeOver over;
    float last = 0.0f, most = 0.0f;
    for (int f = 0; f < n; ++f) {
        const uint64_t ms = 5000 + log[f].ms;
        const bool look = f < looks;
        const float place[3] = {0.03f * f, 0.0f, 0.0f};
        float body = 0.0f;
        for (int eye = 0; eye < 2; ++eye) {
            float taken = look ? aimback::Gap(written[f] * kDeg, log[f].yaw * kDeg) : 0.0f;
            if (on)
                taken = over.Step(100 + f, log[f].yaw * kDeg, place, taken, look, !look, ms + eye);
            body = log[f].yaw + taken / kDeg;
            if (on)
                over.Shown(100 + f, body * kDeg, log[f].yaw * kDeg, place, look, ms + eye);
        }
        if (f)
            most = std::max(most, std::fabs(aimback::Gap(body * kDeg, last * kDeg)) / kDeg);
        last = body;
        endOff = std::fabs(aimback::Gap(body * kDeg, log[f].yaw * kDeg)) / kDeg;
    }
    return most;
}
void SceneTakes() {
    static const Shot kOurs[] = {{0, -98.04f}, {18, -98.08f}, {34, -98.08f}, {51, -98.06f}, {71, -97.96f}, {91, -97.78f}, {109, -97.55f}, {124, -97.30f},
        {148, -97.01f}, {168, -96.70f}, {191, -96.38f}, {238, -96.06f}, {255, -95.88f}, {273, -95.80f}, {294, -95.72f}, {313, -95.67f}, {334, -95.61f},
        {351, -95.54f}, {433, -95.47f}, {517, -95.22f}, {534, -95.13f}, {583, -95.14f}, {609, -95.20f}, {630, -95.23f}, {656, -95.24f}, {691, -95.28f},
        {715, -95.32f}, {760, -95.33f}};
    static const Shot kOwners[] = {{0, -115.30f}, {33, -115.30f}, {66, -115.30f}, {100, -115.30f}, {133, -114.70f}, {166, -113.08f}, {200, -111.22f},
        {233, -109.73f}, {266, -108.01f}, {300, -106.26f}, {333, -105.15f}, {366, -104.48f}, {400, -102.91f}, {433, -100.63f}, {466, -99.94f},
        {500, -99.48f}, {533, -98.56f}, {566, -97.17f}, {600, -96.47f}, {633, -96.00f}, {666, -95.77f}, {700, -95.30f}, {733, -94.84f}, {766, -94.84f}};
    static const float kOursWritten[] = {266.69f, 266.69f, 266.69f, 266.69f}, kOwnersWritten[] = {272.17f, 272.63f, 272.86f, 272.63f};
    constexpr int kOurLooks = static_cast<int>(std::size(kOursWritten)), kOwnerLooks = static_cast<int>(std::size(kOwnersWritten));
    float end = 0.0f, endWas = 0.0f, endOwner = 0.0f, endOwnerWas = 0.0f;
    const float now = SceneTake(kOurs, static_cast<int>(std::size(kOurs)), kOurLooks, kOursWritten, true, end);
    const float was = SceneTake(kOurs, static_cast<int>(std::size(kOurs)), kOurLooks, kOursWritten, false, endWas);
    Check(now < 1.0f && was > 4.5f && end < 0.01f, "b13",
          F("Comrades 00:32:00.842 replayed: the scene's first picture and those after moved %.2f degrees at most in one with the word on, %.2f off; on the scene's camera at the end (%.3f off)", now, was, end));
    const float owner = SceneTake(kOwners, static_cast<int>(std::size(kOwners)), kOwnerLooks, kOwnersWritten, true, endOwner);
    const float ownerWas = SceneTake(kOwners, static_cast<int>(std::size(kOwners)), kOwnerLooks, kOwnersWritten, false, endOwnerWas);
    Check(owner < 3.0f && ownerWas > 26.0f && endOwner < 0.01f, "b13",
          F("the owner's own start of 2026-12-17: %.2f degrees at most in a picture (33 ms) with the word on, %.2f as he saw it; on the scene's camera at the end (%.3f off)", owner, ownerWas, endOwner));
}

// ---- b12: a scene that begins straight from play (item 84) ----
// Vladimir's death. Run 3 of 2026-12-22 (00:32:00.805 to .01.401, "aimback 1", viewlog, the hand and the head at 0): its log's own numbers. And the owner's size: the
// view 27.3 degrees left in one picture at 30 a second, read off his recording of 2026-12-17, the camera's yaws estimates from it. The picture's step beyond the
// camera's own turn: the first scene picture's and the most.
struct Began {
    float first = 0.0f, most = 0.0f, end = 0.0f;
};
struct Yaw {
    int ms;
    float camera;
};
template <size_t N>
Began Begins(bool on, const Yaw (&log)[N], int playing, float shownBefore) {
    aimback::TakeOver over;
    Began out;
    float last = shownBefore, lastYaw = log[0].camera;
    for (int f = 0; f < static_cast<int>(N) + 60; ++f) {
        const bool past = f >= static_cast<int>(N), look = f < playing;
        const float yaw = past ? log[N - 1].camera : log[f].camera;
        const uint64_t ms = 9000 + (past ? log[N - 1].ms + 14 * (f - static_cast<int>(N) + 1) : log[f].ms);
        const float place[3] = {0.04f * std::min(f, static_cast<int>(N)), 0.0f, 0.0f};
        float body = 0.0f;
        for (int eye = 0; eye < 2; ++eye) {
            float taken = look ? (shownBefore - yaw) * kDeg : 0.0f;  // (0: the scene's straight ahead, where the head faces)
            if (on) {
                taken = over.Step(500 + f, yaw * kDeg, place, taken, look, !look, ms + eye);
                over.Shown(500 + f, yaw * kDeg + taken, yaw * kDeg, place, look, ms + eye);
            }
            body = yaw + taken / kDeg;
        }
        const float step = Jump(body - last, look ? 0.0f : yaw - lastYaw);
        if (f == playing)
            out.first = step;
        out.most = std::max(out.most, step);
        out.end = std::fabs(body - yaw);
        last = body, lastYaw = yaw;
    }
    return out;
}
void SceneBegins() {
    static const Yaw kRun3[] = {{0, -98.08f}, {17, -98.06f}, {37, -97.96f}, {57, -97.78f}, {75, -97.55f}, {90, -97.30f}, {114, -97.01f}, {134, -96.70f}, {157, -96.38f},
        {204, -96.06f}, {221, -95.88f}, {239, -95.80f}, {260, -95.72f}, {279, -95.67f}, {300, -95.61f}, {317, -95.54f}, {399, -95.47f}, {483, -95.22f}, {500, -95.13f},
        {549, -95.14f}, {575, -95.20f}, {596, -95.23f}};
    static const Yaw kOwner[] = {{0, -115.30f}, {33, -115.30f}, {67, -114.70f}, {100, -113.08f}, {133, -111.22f}, {167, -109.73f}, {200, -108.01f}, {233, -106.26f},
        {267, -105.15f}, {300, -104.48f}, {333, -102.91f}, {367, -100.63f}, {400, -99.94f}, {433, -99.48f}, {467, -98.56f}, {500, -97.17f}, {533, -96.47f}, {567, -96.00f},
        {600, -95.77f}, {633, -95.30f}, {667, -94.84f}};
    const Began run = Begins(true, kRun3, 2, -93.31f), runWas = Begins(false, kRun3, 2, -93.31f);
    const Began his = Begins(true, kOwner, 2, -87.37f), hisWas = Begins(false, kOwner, 2, -87.37f);
    Check(run.first < 0.5f && run.most < 1.1f && run.end < 0.01f && runWas.first > 4.5f, "b12",
          F("Vladimir's death begun (00:32:00.842 replayed): beyond the camera's own turn the scene's first picture moved %.2f degrees and any %.2f at most, %.2f with the word off", run.first,
            run.most, runWas.first));
    Check(his.first < 0.5f && his.most < 2.4f && his.end < 0.01f && hisWas.first > 27.0f, "b12",
          F("the owner's size (his recording, 30 pictures a second): the first %.2f degrees, any %.2f at most, %.2f with the word off", his.first, his.most, hisWas.first));
}

// ---- b14: the owner's side in the game ----
// 2026-12-22 02:02:45.999 to 46.613 (build 6c5f3cc, "viewlog", the pretend headset worn, the gun 25 degrees left of the look): the scene's camera begins 23 degrees left of
// the view and turns toward it. How far right of play's last picture the view goes, and how much it turns more than it need.
void HisSide() {
    struct Shot {
        int ms;
        float yaw;
    };
    static const Shot kLog[] = {{0, -115.65f}, {89, -113.35f}, {145, -109.02f}, {201, -105.99f}, {265, -103.17f}, {292, -100.52f}, {339, -99.44f}, {366, -97.81f},
        {414, -97.09f}, {450, -96.07f}, {484, -95.57f}, {511, -95.43f}, {574, -95.21f}, {597, -95.29f}, {614, -95.31f}};
    constexpr int kShots = static_cast<int>(std::size(kLog));
    constexpr float kShown = -92.21f;
    aimback::TakeOver over;
    float last = kShown, right = 0.0f, turned = 0.0f;
    for (int f = 0; f < kShots + 10; ++f) {
        const Shot& s = kLog[std::min(f, kShots - 1)];
        const uint64_t ms = 7000 + s.ms + 14 * std::max(0, f - kShots + 1);
        const float place[3] = {0.08f * std::min(f, kShots), 0.0f, 0.0f};
        float body = 0.0f;
        for (int eye = 0; eye < 2; ++eye) {
            const float taken = over.Step(700 + f, s.yaw * kDeg, place, f ? 0.0f : (kShown - s.yaw) * kDeg, !f, f > 0, ms + eye);
            body = s.yaw + taken / kDeg;
            over.Shown(700 + f, body * kDeg, s.yaw * kDeg, place, !f, ms + eye);
        }
        turned += std::fabs(body - last), right = std::max(right, body - kShown), last = body;
    }
    const float more = turned - std::fabs(last - kShown);
    Check(right < 0.5f && more < 2.0f, "b14",
          F("Comrades 02:02:46.088 replayed, the gun 25 degrees left of the look: the view goes %.1f degrees right on its way %.1f to the left, turning %.1f more than it need", right, kShown - last, more));
}

// ---- b10 ----
bool Slurp(const std::string& path, std::string& out) {
    std::ifstream f(path, std::ios::binary);
    if (!f)
        return false;
    std::stringstream s;
    s << f.rdbuf();
    out.clear();
    for (char c : s.str())
        if (c != '\r')
            out += c;
    return true;
}
// The first picture of play after a scene whose camera leaned (Comrades' car ride, 2026-12-22: pitch -2.5, roll -2.3): the player's camera comes back with the
// same lean and no look yet. Held where the scene was shown it must stand level, as the scene did: the head alone in it.
void Leans() {
    constexpr float kBody = 3.15f * kDeg;
    float worstYaw = 0.0f, worstPitch = 0.0f, worstRoll = 0.0f, was = 0.0f;
    for (int pitch = -20; pitch <= 20; pitch += 5)
        for (int roll = -10; roll <= 10; roll += 5)
            for (int off = -40; off <= 40; off += 20) {
                const float yaw = kBody + off * kDeg, p = (pitch - 2.5f) * kDeg, r = (roll - 2.3f) * kDeg;
                // Right-handed rows as the game's: back from yaw and pitch, then rolled about it.
                const float back[3] = {std::sin(yaw) * std::cos(p), -std::sin(p), -std::cos(yaw) * std::cos(p)};
                const float level[3] = {-std::cos(yaw), 0.0f, -std::sin(yaw)};
                const float up[3] = {back[1] * level[2] - back[2] * level[1], back[2] * level[0] - back[0] * level[2], back[0] * level[1] - back[1] * level[0]};
                float m[16] = {};
                for (int i = 0; i < 3; ++i)
                    m[i] = level[i] * std::cos(r) + up[i] * std::sin(r), m[4 + i] = up[i] * std::cos(r) - level[i] * std::sin(r), m[8 + i] = back[i];
                m[15] = 1.0f;
                float leans[16];
                std::memcpy(leans, m, sizeof(leans));
                camera::ViewTurn turn{};
                turn.head[3] = 1.0f, turn.lookSign = -1.0f;
                turn.controllerYaw = aimback::Gap(kBody, yaw);
                viewturn::Level state{};
                viewturn::Turn(leans, turn, false, 1, false, state);
                float a = 0.0f, b = 0.0f;
                viewturn::PitchRoll(leans, a, b);
                if (off == 0 && pitch == 0 && roll == 0)
                    was = std::fabs(b) / kDeg;
                camera::ViewTurn held = turn;
                held.lookYaw = kBody, held.currentYaw = 0.0f;
                viewturn::PureRows(m, held);
                viewturn::PitchRoll(m, a, b);
                worstYaw = std::max(worstYaw, std::fabs(aimback::Gap(std::atan2(m[8], -m[10]), kBody)) / kDeg);
                worstPitch = std::max(worstPitch, std::fabs(a) / kDeg), worstRoll = std::max(worstRoll, std::fabs(b) / kDeg);
            }
    Check(was > 2.0f && worstYaw < 0.01f && worstPitch < 0.01f && worstRoll < 0.01f, "b15",
          F("the first picture after a scene whose camera leaned stands level where the scene was shown: %.3f degrees off it, %.3f up or down, %.3f over at most in 225 "
            "cases (as it was: the world %.1f degrees over in the ride's own)",
            worstYaw, worstPitch, worstRoll, was));
}

void Wiring(const std::string& self) {
    std::string aim, runtime, cam, skin;
    const auto source = [&](const char* name, std::string& out) { return Slurp(self + "..\\src\\" + name, out) || Slurp(std::string("src\\") + name, out); };
    if (!source("aim.cpp", aim) || !source("xr_runtime.cpp", runtime) || !source("camera.cpp", cam) || !source("skin.cpp", skin)) {
        std::printf("b10  SKIP  the sources not beside the build folder nor in the working folder\n");
        return;
    }
    const auto times = [](const std::string& in, const char* what) {
        int n = 0;
        for (size_t at = in.find(what); at != std::string::npos; at = in.find(what, at + 1))
            ++n;
        return n;
    };
    const struct {
        const std::string* in;
        const char* text;
    } want[] = {  // (the calls that prove each hook there, no whole conditions: other work edits those)
        {&aim, "BackStep(soldier, now, yawAddress)"},
        {&aim, "g_resume.held && BackReady()"},
        {&aim, "g_back.Scene("},
        {&aim, "g_back.TurnBegins("},
        {&aim, "aimback::Quiet("},
        {&aim, "g_ride.Step("},
        {&aim, "g_ride.Scene("},
        {&aim, "g_back.SwitchJump("},
        {&aim, "!aimrules::InHandOver(g_jumps, now) && !menustate::Up();"},      // behind the game's own menu: the walk's look not doubted,
        {&aim, "g_mouseSoldier = god::PlayerClientSoldier();"},                    // whoever has the look is no new soldier to mouse aim at its first loss,
        {&aim, "if (matching || menu)"},                                          // nor a found one,
        {&aim, "!g_searching.load() && !menustate::Up() && ("},                   // no search begun,
        {&aim, "in.mi.dx = in.mi.dy = 0;  // (the mouse is the game's menu's"},   // and the mouse left to the menu's pointer
        {&runtime, "s_lookHold.Step("},
        {&runtime, "aimback::g_sceneHeld.load("},
        {&cam, "s_sceneEnd.Player("},
        {&cam, "s_sceneEnd.Scripted("},
        {&cam, "held.lookYaw = s_sceneEnd.body, held.currentYaw = 0.0f;"},
        {&aim, "if (!why && aimback::On())"},
        {&cam, "s_takeOver.Step("},
        {&cam, "s_takeOver.Shown("},
        {&cam, "aimback::g_sceneHeld.store("},
        {&skin, "aim::ReadBackWord(text);"},
        {&skin, "aim::ReadBackWord(nullptr);"},
    };
    int wrong = 0;
    for (const auto& w : want)
        if (times(*w.in, w.text) != 1)
            ++wrong, std::printf("     not once: %s\n", w.text);
    const size_t read = skin.find("aim::ReadBackWord(text);"), chain = skin.find("for (char* line = text; line && *line;)");
    Check(wrong == 0 && read != std::string::npos && read < chain, "b10",
          F("the walk, the scenes and the scripted turns told, the pictures' holds, the word read before the lines are split: %d of %d calls not there once", wrong,
            static_cast<int>(std::size(want))));
}

}  // namespace

int main(int argc, char** argv) {
    char path[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string self(path);
    self.resize(self.find_last_of("\\/") + 1);
    std::string folder = argc > 1 ? argv[1] : self;
    if (!folder.empty() && folder.back() != '\\' && folder.back() != '/')
        folder += '\\';
    Word();
    Walks();
    Rides();
    Code(folder);
    Ends();
    Rules();
    Pictures();
    TakesOver();
    SceneTakes();
    SceneBegins();
    HisSide();
    Leans();
    Wiring(self);
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed;
}
