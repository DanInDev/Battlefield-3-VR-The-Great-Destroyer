// The Great Destroyer past the train (src/finale.h, header only, as src/finalerun.cpp runs it), without the game:
//   1  the words of weapon.txt: each one's default with no line, its values, alone, inside other words, the last line's say
//   2  a trigger's level by its bus, on a made-up memory image: read, and every break in the way there; the first live trigger on an action
//   3  the gap between the cars: inside, at its edges, his feet, outside, a broken number
//   4  which jump a prompt or a trigger is: the window's by name and by place, the train's in the gap and out of it, his place not read, the credits', other
//      levels' by the word, a quick-time key or a fight up
//   4f to 4h  a scripted moment, where the game's play Jump is awaited by itself: still the gap's rule; the frame's keys by it; the right A beside it
//   5  scripted frames at 72 Hz through the grips' own step (qte.h's Step2), the game listening 30 times a second: the window by either grip, the train by
//      either grip in the gap alone, a grip held from before, a hand carrying a magazine, one jump a squeeze, the word at 0
//   6  the last fight's presses (Space, E, left button, E) and its mash (ten presses in its time): held; squeezed slowly, with and without "mashcarry"; a
//      frame not read; over as the prompt closes. Solomon's block (the right mouse button) by either grip
//   7  the climb by W: the stick seen by the game, not seen, not read, let go; the climb by the hands on a climb simulated as the game's (its time the sum
//      of the Throttle): up it hand over hand, never faster than the stick, a hand moved up never taking him down
//   8  the car ride: its beginning and its end; the M9's rounds as the game gives them, against the mod's count (pistolammo.h) as it was, and by each
//      value of its word: by itself ("ridepistol 2") the rounds come, while the game plays it nothing is done
//   9  a white-out: how much white goes over which eye, the tale of one for the log; the view after it; a fade to black
//   10 where src uses it, word for word (from the project's folder)
// The exit code is the number of failed checks.

#include <cstdarg>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include <string>

#include "../src/ejectkey.h"
#include "../src/finale.h"
#include "../src/pistolammo.h"
#include "../src/qtewatch.h"

using namespace finale;

namespace {
int g_failed = 0, g_count = 0;
void Check(const char* id, bool pass, const char* format, ...) {
    char text[600];
    va_list a;
    va_start(a, format);
    vsnprintf(text, sizeof(text), format, a);
    va_end(a);
    ++g_count;
    g_failed += pass ? 0 : 1;
    printf("%s %-4s %s\n", pass ? "PASS" : "FAIL", id, text);
}

struct Memory {
    std::map<uint32_t, uint8_t> bytes;
    void Put(uint32_t at, const void* p, size_t n) {
        for (size_t i = 0; i < n; ++i)
            bytes[at + static_cast<uint32_t>(i)] = static_cast<const uint8_t*>(p)[i];
    }
    void Word(uint32_t at, uint32_t v) { Put(at, &v, 4); }
    bool operator()(uint32_t at, void* out, size_t n) const {
        for (size_t i = 0; i < n; ++i) {
            const auto b = bytes.find(at + static_cast<uint32_t>(i));
            if (b == bytes.end())
                return false;
            static_cast<uint8_t*>(out)[i] = b->second;
        }
        return true;
    }
};
constexpr uint32_t kBus = 0x20000000, kInfo = 0x21000000, kBlue = 0x22000000, kText = 0x23000000;
Memory BusImage(const char* name) {
    Memory m;
    m.Word(kBus + 0x30, kInfo);
    m.Word(kInfo + 0x68, kBlue);
    m.Word(kBlue + 0x08, kText);
    m.Put(kText, name, std::strlen(name) + 1);
    return m;
}

constexpr unsigned long long kFrameMs = 14;

JumpIn Train(float x, float y, float z, bool feet = true, const char* level = "levels/sp_finale/street_sub") {
    JumpIn in;
    in.word = kJumpGrips;
    in.trigger = true;
    in.level = level;
    in.feet = feet;
    in.at[0] = x, in.at[1] = y, in.at[2] = z;
    return in;
}
JumpIn Window(const char* sid = "ID_H_INT_SP_FINALE_JUMP_OUT_OF_WINDOW") {
    JumpIn in;
    in.word = kJumpGrips;
    in.use = in.enabled = true;
    in.action = kUseJump;
    in.mostUses = 1;
    in.sid = sid;
    in.world = true;
    std::memcpy(in.point, kWindow, sizeof(in.point));
    return in;
}

// The game's listener on one key (a trigger on its edge, 30 ticks a second) and the mod's side of a frame as input.cpp's QteStep and finalerun.cpp have it.
struct Play {
    qte::State2 s;
    Carry carry;
    unsigned long long now = 100000, tickAt = 0;
    unsigned tickKeys = 0;
    int pressed = 0;     // times the game took the awaited key
    unsigned other = 0;  // keys sent that weren't asked for
    unsigned key = qte::kKeySpace;
    bool holds[2] = {};
    bool mashWord = kMashCarry, qtemash = true;
    // The frame: a jump of the game's (its rule run), or a fight's prompt.
    qte::Out Jumping(const JumpIn& j, float left, float right) {
        const JumpKeys k = KeysBy(JumpNow(j), false, 0, 0);
        return Frame(k.await, false, false, false, k.press, left, right, false);
    }
    // ... in a scripted moment: play's Jump in the frame's keys by itself, as qtelist.h's Awaited has it there.
    qte::Out Scripted(JumpIn j, float left, float right) {
        const unsigned await = j.trigger ? qte::kKeySpace : 0u;
        const bool own = OwnJump(j.trigger, await, 0);
        j.taken = await && !own;
        const JumpKeys k = KeysBy(JumpNow(j), own, await, 0);
        return Frame(k.await, false, false, false, k.press, left, right, true);
    }
    qte::Out Fight(unsigned await, bool mash, float left, float right, bool unknown = false) {
        return Frame(unknown ? 0u : await, await != 0 && !unknown, mash, unknown, false, left, right, true);
    }
    qte::Out Frame(unsigned await, bool prompt, bool mash, bool unknown, bool jump, float left, float right, bool scripted) {
        qte::In in;
        in.nowMs = now;
        in.front = true;
        in.cutscene = scripted;
        in.read[0] = in.read[1] = true;
        in.squeeze[0] = left, in.squeeze[1] = right;
        in.await = await;
        in.prompt = prompt;
        qte::TapRule(qtemash, prompt, mash, in.mash, in.once);
        in.unknown = unknown;
        in.gates = prompt ? await : 0u;
        in.seen = tickKeys;
        in.seenRead = true;
        in.holds[0] = holds[0], in.holds[1] = holds[1];
        StepEase(carry, mashWord, jump, prompt, mash, unknown, in);
        const qte::Out o = qte::Step2(s, in);
        other |= o.keys & ~key;
        if (now >= tickAt) {
            tickAt = now + 33;
            pressed += (o.keys & key) && !(tickKeys & key);
            tickKeys = o.keys;
        }
        now += kFrameMs;
        return o;
    }
};

// A mash of ten in so many ms by squeezes of on ms every beat ms: the presses the game took, and when the tenth came (0 never).
struct Mashed {
    int presses = 0;
    unsigned long long tenth = 0;
};
Mashed Mash(bool word, unsigned on, unsigned beat, unsigned window, unsigned missedEvery = 0, bool qtemash = true) {
    Play p;
    p.mashWord = word;
    p.qtemash = qtemash;
    Mashed m;
    for (int i = 0; i < 20; ++i)
        p.Fight(0, false, 0.0f, 0.0f);
    const unsigned long long from = p.now;
    unsigned frame = 0;
    while (p.now - from < window && !m.tenth) {
        const float squeeze = (p.now - from) % beat < on ? 1.0f : 0.0f;
        const bool missed = missedEvery && ++frame % missedEvery == 0;
        p.Fight(qte::kKeySpace, true, 0.0f, squeeze, missed);
        if (p.pressed >= 10)
            m.tenth = p.now - from;
    }
    m.presses = p.pressed;
    return m;
}

std::string File(const char* path) {
    std::ifstream f(path, std::ios::binary);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}

void WordsAndNames() {
    const Words none = ReadText(""), null = ReadText(nullptr);
    Check("1a", none.jumpGrips == 1 && none.mashCarry && none.climbKey && !none.climbHands && none.ridePistol == 0 && none.flashEyes == 0 && null.jumpGrips == 1,
          "no line: the prompts that would leave him stuck on (jumpgrips, mashcarry, climbkey), the rest off");
    const Words all = ReadText("m416\r\njumpgrips 2\r\n mashcarry 0\r\nclimbkey 0\r\nclimbhands 1\r\nridepistol\r\nflasheyes 2\r\nqte 2");
    Check("1b", all.jumpGrips == 2 && !all.mashCarry && !all.climbKey && all.climbHands && all.ridePistol == 1 && all.flashEyes == 2, "each word its line's: %d %d %d %d %d %d",
          all.jumpGrips, all.mashCarry, all.climbKey, all.climbHands, all.ridePistol, all.flashEyes);
    const Words odd = ReadText("jumpgrips 9\nflasheyes -4\njumpgrips 0\nflasheyes 7\nridepistol 5");
    Check("1c", odd.jumpGrips == 0 && odd.flashEyes == 2 && odd.ridePistol == 2, "a number past the word's is its nearest; two lines: the last one's (%d, %d)", odd.jumpGrips,
          odd.flashEyes);
    Words w;
    const bool others = !ReadLine("qtegrips 1", w) && !ReadLine("ladderhands 1", w) && !ReadLine("xridepistol 1", w) && !ReadLine("climbhandsy 1", w) &&
                        !ReadLine("jumpgrips_x 0", w) && !ReadLine("", w) && !ReadLine("standin 0", w);
    Check("1d", others && w.jumpGrips == 1 && !w.climbHands && w.ridePistol == kRidePistol, "other words' lines are none of these");

    char name[96];
    const Memory good = BusImage("Levels/SP_Finale/Street_SUB");
    const bool read = BusName(good, kBus, name, sizeof(name));
    Check("2a", read && !std::strcmp(name, "Levels/SP_Finale/Street_SUB"), "a bus's level by its name: %s", name);
    int refused = 0;
    for (uint32_t gone : {kBus + 0x30, kInfo + 0x68, kBlue + 0x08, kText}) {
        Memory m = good;
        m.bytes.erase(gone);
        refused += !BusName(m, kBus, name, sizeof(name));
    }
    Memory broken = good;
    broken.Word(kInfo + 0x68, 0x22000001);
    refused += !BusName(broken, kBus, name, sizeof(name));
    refused += !BusName(good, 0, name, sizeof(name));
    Check("2b", refused == 6 && !name[0], "any step of it not read, no pointer, no bus: no name (%d of 6)", refused);
    qtelist::List list;
    list.status = qtelist::Status::kOk;
    list.count = 3;
    list.at[0].entity = 0x100, list.at[0].action = 0x07, list.at[0].bus = 0x1;
    list.at[1].entity = 0x200, list.at[1].action = 0x0C, list.at[1].bus = 0x2;
    list.at[2].entity = 0x300, list.at[2].action = 0x0C, list.at[2].bus = 0x3;
    uint32_t bus = 9, empty = 9, unread = 9;
    const uint32_t entity = LiveOf(list, kUseJump, bus);
    const bool noThrottle = !LiveOf(list, qtelist::kThrottle, empty) && !empty;
    list.status = qtelist::Status::kUnreadable;
    Check("2c", entity == 0x200 && bus == 2 && noThrottle && !LiveOf(list, kUseJump, unread) && !unread,
          "the first live trigger on an action, its bus; none, or a list not read: 0");
}

void Places() {
    const float in[3] = {1386.7f, 67.0f, 1010.9f}, edge[3] = {1386.7468f + 3.4583f + 0.3f, 66.0f, 1010.88f}, before[3] = {1386.7f, 67.0f, 1015.0f},
                under[3] = {1386.7f, 60.0f, 1010.9f}, bad[3] = {1386.7f, NAN, 1010.9f};
    Check("3a", OffGap(in) == 0.0f && OffGap(edge) == 0.0f, "in the gap, and a body's width at its edge: inside");
    Check("3b", OffGap(before) > 1.95f && OffGap(before) < 2.1f && OffGap(under) > 5.0f && OffGap(bad) > 1e6f,
          "before it %.2f m out, under it %.2f m; a broken number: far out", OffGap(before), OffGap(under));

    const JumpIn gap = Train(1386.7f, 67.0f, 1010.9f), out = Train(1386.7f, 67.0f, 1030.0f);
    JumpIn moved = Window("");
    moved.point[0] += 1.0f;
    JumpIn elsewhere = Window("ID_SOMETHING_ELSE");
    elsewhere.point[0] += 30.0f;
    JumpIn used = Window(), closed = Window(), e = Window(), held = Window(), busy = Window(), off = Window();
    used.uses = 1, closed.enabled = false, e.action = 35, held.hold = 1.0f, busy.taken = true, off.word = 0;
    Check("4a", JumpNow(Window()) == Jump::kWindow && JumpNow(moved) == Jump::kWindow && JumpNow(elsewhere) == Jump::kNone,
          "the window's prompt by its name, or by its place; a prompt elsewhere by neither: not");
    Check("4b",
          JumpNow(used) == Jump::kNone && JumpNow(closed) == Jump::kNone && JumpNow(e) == Jump::kNone && JumpNow(held) == Jump::kNone && JumpNow(busy) == Jump::kNone &&
              JumpNow(off) == Jump::kNone,
          "used, closed, on E (its own grip click answers it), a held one, a quick-time key or a fight up, the word at 0: none");
    Check("4c", JumpNow(gap) == Jump::kTrain && JumpNow(out) == Jump::kTrainOut && !Presses(Jump::kTrainOut), "the train's in the gap; outside it: awaited, and no press");
    const JumpIn unread = Train(0, 0, 0, false), unnamed = Train(1386.7f, 67.0f, 1010.9f, true, ""), neither = Train(0, 0, 0, false, "");
    Check("4d", JumpNow(unread) == Jump::kTrain && JumpNow(unnamed) == Jump::kTrain && JumpNow(neither) == Jump::kNone,
          "his place not read: by the level's name; the name not read: by his place in the gap; neither: none");
    JumpIn train = Train(0, 0, 0, true, "Levels/SP_New_York/TrainRide_SUB"), credits = Train(0, 0, 0, true, "Levels/SP_Finale/Credits_SUB"), other = Window("ID_X");
    other.point[0] = 0.0f;
    const bool one = JumpNow(train) == Jump::kNone && JumpNow(credits) == Jump::kNone && JumpNow(other) == Jump::kNone;
    train.word = credits.word = other.word = 2;
    Check("4e", one && JumpNow(train) == Jump::kOther && JumpNow(credits) == Jump::kNone && JumpNow(other) == Jump::kOther,
          "another level's jump: only with \"jumpgrips 2\"; the credits' never");

    // The game's play Jump awaited by itself in a scripted moment (the look turned by the game, no gun in his hand): Space in the frame's keys already.
    constexpr unsigned kSpace = qte::kKeySpace;
    Check("4f",
          OwnJump(true, kSpace, 0) && !OwnJump(true, kSpace, kSpace) && !OwnJump(true, kSpace | qte::kKeyE, 0) && !OwnJump(false, kSpace, 0) && !OwnJump(true, 0, 0),
          "the Space is the jump's own when nothing else is awaited and no quick-time action proper awaits it (the hanging's JumpClimb does)");
    const JumpKeys apart = KeysBy(Jump::kTrainOut, true, kSpace, kSpace), there = KeysBy(Jump::kTrain, true, kSpace, 0), play = KeysBy(Jump::kTrain, false, 0, 0),
                   far = KeysBy(Jump::kTrainOut, false, 0, 0), other2 = KeysBy(Jump::kNone, true, kSpace, 0), quick = KeysBy(Jump::kNone, false, qte::kKeyE, 0);
    Check("4g",
          !apart.await && !apart.hold && !apart.press && there.await == kSpace && !there.jumpKey && there.press && play.await == kSpace && play.jumpKey == kSpace && play.press &&
              !far.await && !far.press && other2.await == kSpace && !other2.press && !other2.jumpKey && quick.await == qte::kKeyE && !quick.press,
          "outside the gap the Space goes out of the frame's keys, in it it's a jump's, once a squeeze; in play it's put in and named; every other key as it was");
    // The right A as the magazine's button beside the window's prompt (a Quest: a gun in the right hand): input.cpp's AAsX.
    qtewatch::Frame f;
    const JumpKeys window = KeysBy(JumpNow(Window()), false, 0, 0);
    f.await = window.await, f.jumpKey = window.jumpKey;
    const auto counts = [](const qtewatch::Frame& frame) {
        ejectkey::State s;
        const bool awaited = (frame.await & qte::kKeysV2) != 0 || frame.prompt || frame.live;
        return ejectkey::StepA(s, true, true, true, 1, awaited && !qtewatch::JumpAlone(frame), false).press;
    };
    qtewatch::Frame both = f, fight = f, live = f, scripted;
    both.await |= qte::kKeyE, fight.prompt = true, live.live = 1;
    scripted.await = kSpace;
    Check("4h", counts(f) && !counts(both) && !counts(fight) && !counts(live) && !counts(scripted) && counts(qtewatch::Frame{}),
          "the right A drops the magazine at the window's prompt as with none up; not beside a quick-time key, a fight or a live trigger");
}

void Jumps() {
    JumpIn none;
    none.word = kJumpGrips;
    const char* const ids[2][2] = {{"5a", "5b"}, {"5c", "5d"}};
    for (int what = 0; what < 2; ++what)
        for (int hand = 0; hand < 2; ++hand) {
            Play p;
            const JumpIn prompt = what ? Train(1386.7f, 67.0f, 1010.9f) : Window();
            const auto run = [&](const JumpIn& j, int frames, float squeeze) {
                for (int i = 0; i < frames; ++i)
                    p.Jumping(j, hand ? 0.0f : squeeze, hand ? squeeze : 0.0f);
            };
            run(none, 20, 0.0f);
            run(none, 20, 1.0f);  // (squeezed with nothing awaited)
            const int nothing = p.pressed;
            run(prompt, 40, 1.0f);  // (still held as the prompt comes)
            const int fromBefore = p.pressed;
            run(prompt, 10, 0.0f);
            run(prompt, 60, 1.0f);  // (held 0.8 s: one jump)
            const int once = p.pressed;
            run(prompt, 10, 0.0f);
            run(prompt, 4, 1.0f);
            run(prompt, 10, 0.0f);
            const int twice = p.pressed;
            Check(ids[what][hand], nothing == 0 && fromBefore == 0 && once == 1 && twice == 2 && !p.other,
                  "%s by the %s grip: nothing before the prompt (%d) nor by a grip held from before (%d), one jump a squeeze however long (%d), the next the next (%d), "
                  "no other key",
                  what ? "the train from the gap" : "the window", hand ? "right" : "left", nothing, fromBefore, once, twice);
        }
    // The approach: Jump awaited from 13.5 s on, he squeezes his gun's grip all the way and runs into the gap.
    Play p;
    int outside = 0;
    for (float z = 1030.0f; z > 1010.9f; z -= 0.08f) {
        p.Jumping(Train(1386.7f, 67.0f, z), 0.0f, static_cast<int>(z * 2.0f) % 2 ? 1.0f : 0.0f);
        if (z > 1013.1f)
            outside = p.pressed;
    }
    for (int i = 0; i < 12; ++i)
        p.Jumping(Train(1386.7f, 67.0f, 1010.9f), 0.0f, 0.0f);
    const int before = p.pressed;
    for (int i = 0; i < 12; ++i)
        p.Jumping(Train(1386.7f, 67.0f, 1010.9f), 0.0f, 1.0f);
    Check("5e", outside == 0 && p.pressed == before + 1, "running up to it with squeezes on the way: none pressed outside the gap (%d), one in it", outside);
    // The same approach with the look turned by the game (a scripted moment): the Space there by itself.
    Play turned;
    int early = 0;
    for (float z = 1030.0f; z > 1010.9f; z -= 0.08f) {
        turned.Scripted(Train(1386.7f, 67.0f, z), 0.0f, static_cast<int>(z * 2.0f) % 2 ? 1.0f : 0.0f);
        if (z > 1013.1f)
            early = turned.pressed;
    }
    for (int i = 0; i < 12; ++i)
        turned.Scripted(Train(1386.7f, 67.0f, 1010.9f), 0.0f, 0.0f);
    const int first = turned.pressed;
    for (int i = 0; i < 60; ++i)
        turned.Scripted(Train(1386.7f, 67.0f, 1010.9f), 0.0f, 1.0f);
    Check("5h", early == 0 && turned.pressed == first + 1 && !turned.other,
          "... in a scripted moment too: none outside the gap (%d), one in it however long the squeeze (%d)", early, turned.pressed - first);
    Play full;
    full.holds[0] = true;
    for (int i = 0; i < 60; ++i)
        full.Jumping(Window(), i % 20 < 10 ? 0.0f : 1.0f, 0.0f);
    Check("5f", full.pressed == 0 && !full.other, "a hand carrying a magazine squeezes at the prompt: nothing (its squeeze is the magazine's)");
    Play off;
    JumpIn w = Window();
    w.word = 0;
    for (int i = 0; i < 60; ++i)
        off.Jumping(w, i % 20 < 10 ? 0.0f : 1.0f, i % 20 < 10 ? 0.0f : 1.0f);
    Check("5g", off.pressed == 0 && !off.other && !off.s.live, "\"jumpgrips 0\": the grips press nothing there, as before");
}

void Fights() {
    const unsigned keys[4] = {qte::kKeySpace, qte::kKeyE, qte::kKeyLeftMouse, qte::kKeyE};
    for (int hand = 0; hand < 2; ++hand) {
        const auto squeezed = [hand](Play& p, unsigned await, int from, int to, int frames) {
            for (int i = 0; i < frames; ++i) {
                const float s = i >= from && i < to ? 1.0f : 0.0f;
                p.Fight(await, false, hand ? 0.0f : s, hand ? s : 0.0f);
            }
        };
        Play p;
        int right = 0;
        bool clean = true;
        for (unsigned k : keys) {
            squeezed(p, 0, 0, 0, 40);
            p.key = k, p.pressed = 0, p.other = 0;
            squeezed(p, k, 15, 40, 50);
            right += p.pressed == 1;
            clean = clean && !p.other;
        }
        Check(hand ? "6b" : "6a", right == 4 && clean, "the last fight's Space, E, left button, E by the %s grip: each its own key once (%d of 4), no other",
              hand ? "right" : "left", right);
        Play b;
        b.key = qte::kKeyRightMouse;
        squeezed(b, 0, 0, 0, 30);
        squeezed(b, qte::kKeyRightMouse, 10, 40, 40);
        Check(hand ? "6d" : "6c", b.pressed == 1 && !b.other, "Solomon's block by the %s grip: the right mouse button once, nothing else", hand ? "right" : "left");
    }
    const Mashed held = Mash(true, 1000, 1000, 5000), heldOld = Mash(false, 1000, 1000, 5000);
    Check("6e", held.tenth && held.tenth <= 1500 && held.tenth == heldOld.tenth, "the mash held: ten presses in %llu ms, as without the word (%llu)", held.tenth, heldOld.tenth);
    const Mashed slow = Mash(true, 150, 1000, 4000), slowOld = Mash(false, 150, 1000, 4000);
    Check("6f", slow.tenth && slow.tenth <= 1700 && !slowOld.tenth, "a short squeeze a second: ten presses in %llu ms; without the word %d in 4 s: lost", slow.tenth, slowOld.presses);
    const Mashed blind = Mash(true, 150, 1000, 4000, 9);
    Check("6g", blind.tenth && blind.tenth <= 2500, "... with one frame in nine not read: %llu ms", blind.tenth);
    // "qtemash 0": a tap a squeeze, by whoever asked for it: the carry never hides a let-go from the step.
    const Mashed fast = Mash(true, 80, 200, 4000, 0, false), fastOld = Mash(false, 80, 200, 4000, 0, false), three = Mash(true, 150, 333, 4000, 0, false),
                 threeOld = Mash(false, 150, 333, 4000, 0, false);
    Check("6j", fast.tenth && fast.tenth == fastOld.tenth && three.tenth && three.tenth == threeOld.tenth,
          "\"qtemash 0\" with \"mashcarry\" as without: five squeezes a second win it in %llu ms (%llu), three a second in %llu (%llu)", fast.tenth, fastOld.tenth,
          three.tenth, threeOld.tenth);
    // The prompt closes: nothing of the carry goes into what comes after.
    Play p;
    for (int i = 0; i < 20; ++i)
        p.Fight(0, false, 0.0f, 0.0f);
    for (int i = 0; i < 30; ++i)
        p.Fight(qte::kKeySpace, true, 0.0f, i > 5 && i < 12 ? 1.0f : 0.0f);
    const int during = p.pressed;
    unsigned after = 0;
    for (int i = 0; i < 30; ++i) {
        const qte::Out o = p.Fight(0, false, 0.0f, 0.0f);
        if (i > 8)
            after |= o.keys;
    }
    p.key = qte::kKeyE, p.pressed = 0;
    for (int i = 0; i < 40; ++i)
        p.Fight(qte::kKeyE, false, 0.0f, 0.0f);
    Check("6h", during >= 2 && !after && p.pressed == 0, "the mash over: no key after it, and the next prompt waits for a squeeze of its own (%d in the mash)", during);
    Carry c;
    const bool read[2] = {true, false};
    float s[2] = {1.0f, 1.0f};
    StepCarry(c, true, false, 1000, read, s);
    s[0] = s[1] = 0.0f;
    const bool on = StepCarry(c, true, false, 1500, read, s) && s[0] == 1.0f && s[1] == 0.0f;
    s[0] = 0.0f;
    const bool late = !StepCarry(c, true, false, 1901, read, s) && s[0] == 0.0f;
    Check("6i", on && late, "carried 0.9 s from the last squeezed frame, a grip not read never");
}

// The climb by the hands: its time the sum of the Throttle, the game's input a frame late. The hands pull 0.45 m in 0.5 s, one after the other.
struct Climbed {
    float time = 0.0f, least = 1.0f, most = 0.0f;
    int rungs = 0;
};
constexpr float kDt = 1.0f / 72.0f;
Climbed ClimbUp(bool squeeze, bool readThrottle) {
    Climbed c;
    ClimbHands s;
    ladder::HandsOut o;
    float throttle = 0.0f;
    for (int i = 0; i < 72 * 6; ++i) {
        ClimbHand hand[2];
        const float t = static_cast<float>(i) * kDt;
        for (int h = 0; h < 2; ++h) {
            const float phase = std::fmod(t + (h ? 0.5f : 0.0f), 1.0f);  // (squeezed and pulled down in the first half, up again open in the second)
            hand[h].tracked = hand[h].read = hand[h].free = true;
            hand[h].at[0] = h ? 0.2f : -0.2f, hand[h].at[2] = -0.4f;
            hand[h].at[1] = 1.6f - (phase < 0.5f ? phase * 0.9f : (1.0f - phase) * 0.9f);
            hand[h].squeeze = squeeze && t > 0.1f && phase > 0.02f && phase < 0.5f ? 1.0f : 0.0f;
        }
        const float gave = StepClimbHands(s, hand, 0.0f, readThrottle, throttle, kDt, o);
        c.least = (std::min)(c.least, gave);
        c.most = (std::max)(c.most, gave);
        c.time += throttle * kDt;
        throttle = gave;
    }
    c.rungs = s.hands.rungs;
    return c;
}

void Climbs() {
    const auto after = [](bool climb, float forward, bool read, float seen) {
        ClimbKey k;
        for (int i = 1; i <= 200; ++i)
            if (StepClimbKey(k, climb, forward, read, seen, kDt))
                return static_cast<float>(i) * kDt;
        return -1.0f;
    };
    const float unseen = after(true, 1.0f, true, 0.0f), unread = after(true, 0.6f, false, 0.0f);
    Check("7a", unseen > 0.65f && unseen < 0.75f && unread > 0.65f && unread < 0.75f, "the stick pushed and the game not showing it, or not read: W after %.2f and %.2f s",
          unseen, unread);
    Check("7b", after(true, 1.0f, true, 0.9f) < 0 && after(true, 0.0f, true, 0.0f) < 0 && after(true, -1.0f, true, 0.0f) < 0 && after(false, 1.0f, true, 0.0f) < 0,
          "the game showing it, the stick at rest or back, no climb: never");
    ClimbKey k;
    for (int i = 0; i < 72; ++i)
        StepClimbKey(k, true, 1.0f, true, 0.0f, kDt);
    const bool stays = StepClimbKey(k, true, 1.0f, true, 1.0f, kDt);  // (its own W shows: still down)
    const bool up = !StepClimbKey(k, true, 0.0f, true, 1.0f, kDt) && !StepClimbKey(k, true, 1.0f, true, 1.0f, kDt);
    Check("7c", stays && up, "down as long as the stick is pushed, the game showing W's own push; up with the stick");

    const Climbed c = ClimbUp(true, true), blind = ClimbUp(true, false), still = ClimbUp(false, true);
    Check("7d", c.time > 2.5f && c.time < 5.0f && c.rungs >= 10 && c.most <= 1.0f && c.least >= 0.0f, "hand over hand for 6 s: %.1f s of the climb, %d rungs, the Throttle %.2f to %.2f",
          c.time, c.rungs, c.least, c.most);
    Check("7e", blind.time > 2.5f && blind.time < 5.0f, "... the game's Throttle not read: %.1f s, by what was given", blind.time);
    Check("7f", still.time == 0.0f && still.rungs == 0, "the hands moving without a squeeze: nothing");
    ClimbHands s, full;
    ladder::HandsOut o;
    ClimbHand hand[2];
    for (ClimbHand& h : hand)
        h.tracked = h.read = h.free = true, h.at[1] = 1.2f;
    float low = 1.0f, high = 0.0f;
    for (int i = 0; i < 90; ++i) {
        hand[1].squeeze = i > 10 ? 1.0f : 0.0f;
        hand[1].at[1] = 1.2f + (i > 20 ? static_cast<float>(i - 20) * 0.005f : 0.0f);  // (pushed up)
        const float gave = StepClimbHands(s, hand, 0.0f, true, 0.0f, kDt, o);
        low = (std::min)(low, gave), high = (std::max)(high, gave);
    }
    const float stick = StepClimbHands(s, hand, 0.8f, true, 0.0f, kDt, o);
    hand[1].free = false;
    for (int i = 0; i < 40; ++i) {
        hand[1].squeeze = i > 10 ? 1.0f : 0.0f;
        hand[1].at[1] = 1.5f - static_cast<float>(i) * 0.01f;
        StepClimbHands(full, hand, 0.0f, true, 0.0f, kDt, o);
    }
    Check("7g", low == 0.0f && high == 0.0f && stick == 0.8f && s.hands.rungs == 1 && full.hands.rungs == 0,
          "a hand on a rung pushed up: held where he is, never down; the stick still climbs; a hand holding something takes none");
}

// The M9 comes with none (and so many spare); the ride's check gives it 15 only when it sees none. word: "ridepistol". hands: the mod's hands have the
// pistol, so the mod counts it as ammo.cpp's pistol does till it's left to the game: the hidden round out of the count then. bare: when it was left (0 not).
void RideRounds(int word, bool hands, int spare, int& given, int& shots, int* bare = nullptr) {
    int game = 0, last = -1, back = 0, looks = 0, left = 0;
    bool hidden = false;
    pistolammo::State s = pistolammo::FromCount(0);
    Ride r;
    StepRide(r, true, 1);
    const auto byHand = [&] { return hands && !RideLeft(r, word); };
    const auto mod = [&] {
        if (++looks % 7 == 0 && StepBare(r, byHand(), game))  // (ten looks a second, at 72 pictures)
            left = looks;
        if (!byHand()) {
            if (hidden && game > 0)
                --game;
            hidden = false;
            return;
        }
        hidden = true;
        pistolammo::CountIn in;
        in.last = last, in.raw = game, in.spare = spare, in.hidden = 1, in.putBacks = back;
        const pistolammo::CountOut o = pistolammo::See(s, in);
        if (o.write)
            game = o.loaded, spare = o.spare, back += o.putBack;
        last = game;
    };
    for (int i = 0; i < 72; ++i)
        mod();
    given = 0;
    if (game == 0)
        game = 15, given = 15;
    shots = 0;
    for (int i = 0; i < 400; ++i) {
        mod();
        const bool may = byHand() ? pistolammo::OnPull(s, true) == pistolammo::Pull::kFires : game > 0;
        if (i % 20 == 0 && may && game > 0)
            --game, ++shots;
    }
    if (bare)
        *bare = left;
}

void RideAndFlash() {
    Ride r;
    const bool before = StepRide(r, false, 3), began = StepRide(r, true, 3), on = StepRide(r, false, 3) && StepRide(r, false, 3), over = !StepRide(r, false, 4),
               after = !StepRide(r, false, 4), again = StepRide(r, true, 4);
    Check("8a", !before && began && on && over && after && again, "from the climb out of the sewer to the next life, and again from a retry");
    int givenByHand, shotsByHand, givenLeft, shotsLeft;
    RideRounds(0, true, 45, givenByHand, shotsByHand);
    RideRounds(1, true, 45, givenLeft, shotsLeft);
    Check("8b", givenByHand == 0 && shotsByHand == 0 && givenLeft == 15 && shotsLeft == 15,
          "the ride's pistol with the mod's count: the game's rounds never come (%d), %d shots; left to the game (\"ridepistol 1\"): %d rounds, %d shots", givenByHand,
          shotsByHand, givenLeft, shotsLeft);
    int given[3], shots[3], bare[3];
    RideRounds(2, true, 45, given[0], shots[0], &bare[0]);
    RideRounds(2, true, 0, given[1], shots[1], &bare[1]);
    RideRounds(2, false, 45, given[2], shots[2], &bare[2]);
    int none, noShots;
    RideRounds(0, true, 0, none, noShots);
    Check("8c", given[0] == 15 && shots[0] == 15 && given[1] == 15 && shots[1] == 15 && bare[0] > 0 && bare[0] <= 28 && bare[1] > 0 && noShots == 0,
          "\"ridepistol 2\", the hands back and the pistol at none: left to the game after %d pictures, its %d rounds come and %d are fired; with no spare rounds %d and %d (the "
          "mod's count: %d fired)",
          bare[0], given[0], shots[0], given[1], shots[1], noShots);
    Check("8d", given[2] == 15 && shots[2] == 15 && bare[2] == 0, "... the game playing the ride with its own arms: nothing done, its rounds as they come");
    Ride word;
    StepRide(word, true, 7);
    int once = 0;
    for (int i = 0; i < 12; ++i)
        once += StepBare(word, true, i < 2 ? 1 : i < 4 ? 9 : 1);
    const bool kept = word.left && RideLeft(word, 2) && RideLeft(word, 1) && !RideLeft(word, 0) && StepRide(word, false, 7) && word.left;
    const bool next = !StepRide(word, false, 8) && !word.left && StepRide(word, true, 8) && !RideLeft(word, 2);
    int outside = 0;
    Ride train;
    for (int i = 0; i < 12; ++i)
        outside += StepBare(train, true, 1);
    Check("8e", once == 1 && kept && next && outside == 0 && !RideLeft(train, 1),
          "told once, after %d looks in a row; kept to the next life, then looked for anew; never on the train or anywhere before the climb", kBareLooks);

    Check("9a",
          FlashLift(0.30f, 0.35f) == 0.0f && FlashLift(0.30f, 0.55f) == 0.0f && FlashLift(0.95f, 0.98f) == 0.0f && FlashLift(0.9f, 0.3f) == 0.0f &&
              FlashLift(NAN, 0.9f) == 0.0f,
          "eyes alike, apart in the dark, both white, the brighter one, a broken number: nothing laid over");
    const float a = FlashLift(0.4f, 0.95f), mean = 0.4f + (1.0f - 0.4f) * a;
    Check("9b", std::fabs(mean - 0.95f) < 0.001f, "one eye white alone: the other's mean brought to %.2f", mean);
    float last = 0.0f, step = 0.0f;
    for (float o = 0.55f; o <= 1.0f; o += 0.001f) {
        const float l = FlashLift(0.44f, o);
        step = (std::max)(step, std::fabs(l - last));
        last = l;
    }
    Check("9c", step < 0.02f, "it comes in over a range of brightness: %.3f at most for a thousandth more", step);
    FlashTale t, out;
    int ends = 0;
    const float left[] = {0.3f, 0.95f, 0.98f, 0.8f, 0.65f, 0.5f, 0.3f}, right[] = {0.3f, 0.95f, 0.6f, 0.78f, 0.64f, 0.5f, 0.3f};
    for (int i = 0; i < 7; ++i)
        ends += StepFlash(t, left[i], right[i], out);
    Check("9d", ends == 1 && out.pictures == 4 && out.apart == 1 && std::fabs(out.gap - 0.38f) < 0.001f && out.gapOwn == 0.98f && !t.on,
          "a white-out's tale: %d pictures, %d apart, by %.2f", out.pictures, out.apart, out.gap);
    // The view after it: the left eye had the flash, its exposure comes back over seconds (the right's at once).
    const auto afterwards = [](float slow, int again, float* mean) {
        AfterFlash a;
        int told = 0;
        StepAfter(a, true, false, 0.3f, 0.3f, mean);
        for (int i = 0; i < 400; ++i)
            told += StepAfter(a, false, i == again, 0.3f * (1.0f - slow * std::exp(static_cast<float>(-i) / 150.0f)), 0.3f, mean);
        return told;
    };
    float alike[2] = {}, slow[2] = {}, cut[2] = {};
    const int one = afterwards(0.0f, -1, alike), two = afterwards(0.8f, -1, slow), three = afterwards(0.8f, 100, cut);
    const float dim[2] = {0.03f, 0.045f}, hand[2] = {0.30f, 0.27f};
    Check("9e", one == 1 && !AfterApart(alike) && two == 1 && AfterApart(slow) && three == 0 && !AfterApart(dim) && !AfterApart(hand),
          "the view after a flash, once, by its third second: alike (%.2f %.2f), an eye still adapting apart (%.2f %.2f); not once another flash begins; the dark and a hand near "
          "one eye are not apart",
          alike[0], alike[1], slow[0], slow[1]);
    FadeTale fade, black, alone;
    int fades = 0;
    for (float v : {0.3f, 0.1f, 0.02f, 0.01f, 0.0f, 0.0f, 0.02f, 0.05f, 0.3f})
        fades += StepFade(fade, v, v * 1.1f, black);
    for (float v : {0.3f, 0.1f, 0.01f, 0.0f, 0.02f, 0.3f})
        fades += StepFade(fade, 0.3f, v, alone);
    Check("9f", fades == 2 && black.pictures == 4 && !black.apart && alone.pictures == 3 && alone.apart == 3 && alone.eye == 1 && std::fabs(alone.gap - 0.3f) < 0.001f,
          "a fade to black in both eyes (%d pictures), and one in the right alone (%d of %d apart, by %.2f)", black.pictures, alone.apart, alone.pictures, alone.gap);
}

void Wiring() {
    const std::string skin = File("src/skin.cpp"), input = File("src/input.cpp"), watch = File("src/qtewatch.cpp"), hands = File("src/hands.cpp"),
                      overlay = File("src/overlay.cpp"), run = File("src/finalerun.cpp");
    if (skin.empty() || input.empty()) {
        printf("SKIP 10   src isn't here (run from the project's folder)\n");
        return;
    }
    const auto has = [](const std::string& s, const char* what) { return s.find(what) != std::string::npos; };
    Check("10a",
          has(skin, "finalerun::ReadWords(\"\");") && has(skin, "finalerun::ReadWords(text);") && has(skin, "if (finale::Words read; finale::ReadLine(line, read)) {"),
          "skin.cpp reads the words with the file and without it, and no other word is found in their lines");
    const size_t jump = input.find("finalerun::Jump(awaited,"), await = input.find("in.await = awaited.await;"), ease = input.find("finalerun::Ease(in, awaited, jumpPrompt, gripicon::TapWanted());"),
                 step = input.find("const qte::Out o = qte::Step2(g_qte2, in);");
    Check("10b", jump < await && await < ease && ease < step && step != std::string::npos,
          "input.cpp: the jump before what the frame awaits is taken, the ease right before the grips' step");
    Check("10c",
          has(input, "finalerun::Climb(g_climbNow, w.mo.y, w.mo.gameY, g_throttleRead, g_throttleSeen);") &&
              has(input, "finalerun::ClimbW(g_climbNow && focus, gameY, g_throttleRead, g_throttleSeen)"),
          "... and the climb's hands and its W");
    Check("10d",
          has(watch, "finale::LiveOf(list, qtelist::kThrottle, frame.climbBus);") && has(watch, "frame.jump = finale::LiveOf(list, finale::kUseJump, frame.jumpBus);"),
          "qtewatch.cpp gives the frame its jump and its climb's bus");
    Check("10e",
          has(hands, "ammo::SetPistolByHand(g_on && g_pistolRoundsOn && !finalerun::RidePistol());") &&
              has(hands, "const bool pistolWorked = pistolHeld && !finalerun::RidePistol();") &&
              has(hands, "if (!g_on || !g_pistolMagOn || finalerun::RidePistol() || !skin::BarePistolHand(hold))"),
          "hands.cpp leaves the ride's pistol's rounds and its reload to the game, X's tap too");
    Check("10i", has(hands, "if (g_on && g_heldDry && skin::HeldPistol() && !finalerun::RidePistol())"),
          "... and a gun run dry before the ride never holds its trigger off");
    Check("10j",
          has(input, "g_jumpAloneNow = qtewatch::JumpAlone(awaited) && !g_qteFightNow.load(std::memory_order_relaxed);") &&
              has(input, "const bool event = qte && (!g_jumpAloneNow || qtefight::GuardOn(g_fightGuard, now));") &&
              has(input, "ejectkey::StepA(g_aEject, a, on, g_aProfile, gripHand, event, elsewhere);") &&
              has(run, "const finale::JumpKeys k = finale::KeysBy(now, own, f.await, f.hold);") &&
              has(run, "finale::StepEase(g_carry, g_words.mashCarry, jump, f.prompt || single, f.mash || single, f.unknown, in);") &&
              has(run, "const bool single = !jump && finale::SingleTap(tap, f.prompt, f.unknown, f.await);") &&
              run.find("finale::StepSingle(s_single, g_carry,") < run.find("finale::StepEase(g_carry,") &&
              has(input, "finalerun::Ease(in, awaited, jumpPrompt, gripicon::TapWanted());") &&
              finale::SingleTap(true, false, false, qte::kKeySpace) && !finale::SingleTap(false, false, false, qte::kKeySpace) &&
              !finale::SingleTap(true, true, false, qte::kKeySpace) && !finale::SingleTap(true, false, true, qte::kKeySpace) && !finale::SingleTap(true, false, false, 0),
          "the right A beside a jump's prompt, the frame's keys by the jump and the ease before the step: the rules above");
    Check("10h", has(skin, "if (kind.optIn == trainpistol::kOptIn && finalerun::RidePistol())"), "... and with \"trainpistol 1\" (the M9 a held gun) as well");
    Check("10f", has(overlay, "flasheyes::Step(ctx);"), "overlay.cpp has the eyes compared after the second one's picture");
    Check("10g", !has(run, "WriteProcessMemory") && !has(run, "VirtualProtect"), "finalerun.cpp writes none of the game's memory");
}
}  // namespace

int main() {
    WordsAndNames();
    Places();
    Jumps();
    Fights();
    Climbs();
    RideAndFlash();
    Wiring();
    printf("%d checks, %d failed\n", g_count, g_failed);
    return g_failed;
}
