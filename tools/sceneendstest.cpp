// Your own hands, gun and aim right in the first picture after every scripted moment (src/sceneends.h, header only, as skin.cpp, xr_runtime.cpp and hands.cpp
// run it): pictures drawn and handed over one by one in the order a Present has them, with today's rules (weapon.txt "sceneends 0") and the new ones.
//   h1  weapon.txt's word: no line, 1, 0, alone, no file; what it puts on, and a word's own line winning both ways; the other words that begin with "scene"
//   a1  as before: what was measured in the game (the gloves with a gun torn in picture 0 and right in 1, one later with "scenestart 1"; bare arms from 2, empty
//       hands from 3)
//   a2  the new rules: picture 0 without him (from one camera for both eyes), all three kinds of hands right from picture 1
//   b1  the latch: only with the hands handed, none of theirs due, and never on a bare-armed level whose hands are allowed
//   b2  a bare-armed level's hands do come back (the dead end if its question were left out)
//   c1  the gun noted in a whole picture is stamped once, never with the eye out of play's place
//   d1  the owner's 38 ends of 2026-12-17 (sceneends_rows.h): none over two pictures late, a late gun's counted from its own first draw
//   d2  play's first two pictures without the game's own arms and gun, flat there (one camera for both eyes)
//   e1  kind by kind: a load, a death, a seat, a turn, a ladder, a gun given and taken, a fight: each told by its name
//   f1  made up: cuts of one and two pictures inside a scene, two scenes a second apart, a load into a scene, a death in a fight, the headset asleep, a hand unseen
//   f2  a fight over once its camera is gone and his gun drawn twice, never between two prompts
//   f3  its mash gone on with: the grips his own once let go, and no let-go of it drops the gun
//   g1  your own hands till a gun on its way is drawn: known ones alone, 1.5 s at most, and the gun left out of no more than its first picture
//   g2  a plain switch of guns drawn at once as ever, but just after play came back
//   g3  a new soldier with the knife up and nothing drawn in his hands: they're your own from his first picture, however long, till the knife's first draw; never later in the same life
//   i1  the line and the tally word for word
//   w1  the wiring, read from src (SKIP elsewhere)
#include <algorithm>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>
#include <windows.h>

#include "../src/aimrules.h"
#include "../src/emptyhands.h"
#include "../src/grasp.h"
#include "../src/sceneends.h"
#include "../src/scenestart.h"
#include "../src/switchframe.h"
#include "sceneends_rows.h"

namespace {

int g_failed = 0, g_counted = 0, g_skipped = 0;
void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[2048];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-4s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted;
    g_failed += !pass;
}

std::string F(const char* format, ...) {
    char text[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    return text;
}

// ---- A picture the game draws, and what becomes of it ----
struct Pic {
    bool scene = false;    // from a scripted camera
    bool unturned = false; // ... drawn without the head's turn
    bool gun = false;      // the gun's own draw in it
    bool eyeOut = false;   // its views' eye out of play's place
    bool knife = false;    // the knife drawn, the game's weapon
    bool turn = false, fight = false, key = false, seat = false, ladder = false, dead = false;
    unsigned soldier = 1;
    uint32_t guns = 7;
    int gunCount = 2;
};
struct Rules {
    bool on = true;          // "sceneends"
    bool sceneStart = true;  // "scenestart", "handswait" as they come out
    bool handsWait = true;
    bool waitWord = false;   // "handswait 1", its own line: every switch
    bool bareLevel = false;  // bare arms, the pistol of theirs told by the arms themselves
    bool gunKnown = true;
    bool headset = true, tracked[2] = {true, true};
};
// What's seen of the arms: whole as the game sends them; the mod's, right; the mod's without a gun; torn (the gun, or the game's own arms, on hands made for
// something else); nothing of him (sceneends.h Flat).
enum class Seen : char { kGame = 'G', kMod = 'M', kHands = 'H', kTorn = 'T', kNone = '.' };

constexpr uint32_t kGunKind = 15450;
struct Sim {
    Rules r;
    uint64_t ms = 100000;
    uint32_t n = 1000;  // the picture being drawn
    // skin.cpp's
    uint32_t gunFrame = 0, noted = 0;
    bool gunEver = false, notedEver = false, rig = false, emptyNow = false, bareNow = false, allowed = false;
    uint32_t bareMoved = 0;
    uint32_t sceneFor = 0, wholeFor = 0, madeFor = 0;
    switchframe::Tracker runs;
    int stamps = 0;
    // xr_runtime.cpp's
    int run = 0, cutRun = 0;
    bool scripted = false;
    aimrules::CalmGate calm;
    scenestart::State start;
    emptyhands::State empty;
    sceneends::Fight fight;
    int playPictures = 1000;
    bool fightOver = false;
    sceneends::Was was = sceneends::Was::kPlay;
    uint32_t earlyFrom = 0, turnedIn = 0;
    sceneends::Deaths deaths;
    uint64_t knifeFrame = 0;
    sceneends::Watch watch;
    std::vector<sceneends::Sum> said;
    std::vector<int> gunLeftOut;  // the pictures the gun was drawn nowhere in though the game had it

    bool earlyEmpty = false;

    explicit Sim(const Rules& rules) : r(rules) {}
    int GunAgo() const { return gunEver ? static_cast<int>(n - gunFrame) : -1; }
    bool GunLately() const { return gunEver && n - gunFrame <= 30; }
    bool HandsDue() const { return GunLately() || emptyNow || (r.bareLevel && allowed && bareMoved && n - bareMoved < 36); }

    Seen Picture(const Pic& p, uint64_t step = 14) {
        // Its draws.
        const bool players = !p.scene && !p.unturned;
        const bool whole = r.sceneStart && (sceneFor == n || wholeFor == n || (sceneends::InCutBack(earlyFrom, n + 1) && !players));
        sceneends::Drawn drawn;
        drawn.gameGun = p.gun;
        Seen seen = Seen::kGame;
        bool out = false;
        if (whole) {
            if (p.gun)
                noted = n, notedEver = true;
        } else if (r.bareLevel) {
            if (allowed)
                seen = Seen::kMod, bareMoved = n;
        } else if (p.gun) {
            noted = n, notedEver = true;
            runs.Drawn(kGunKind, n);
            switchframe::In in;
            in.on = r.handsWait && (r.waitWord || sceneends::JustBack(ms, watch.BackAt())), in.first = runs.First(kGunKind, n), in.handsOn = true, in.gun = kGunKind, in.handsGun = madeFor;
            out = switchframe::Waits(in);
            gunFrame = n, gunEver = true;
            seen = rig ? Seen::kMod : out && emptyNow ? Seen::kHands : Seen::kTorn;
        } else if (emptyNow) {
            seen = Seen::kHands;
        } else if (rig) {
            seen = Seen::kMod;  // (the hands held for the 30 pictures after a gun's last)
        }
        if (out)
            gunLeftOut.push_back(static_cast<int>(n));
        if (seen == Seen::kGame && sceneends::Flat(r.on, turnedIn, n + 1) && players && !(p.fight && (!fightOver || p.key)) && !p.key && !p.seat)
            seen = Seen::kNone;
        if (p.scene)
            turnedIn = n + 1;
        if (p.knife)
            knifeFrame = n;
        if (seen == Seen::kMod || seen == Seen::kHands) {
            drawn.left = r.tracked[0] ? 3 : 0, drawn.right = r.tracked[1] ? 3 : 0;
            if (seen == Seen::kMod && (p.gun || r.bareLevel))
                drawn.gun = 3;
        }
        // Handed over: skin::Update ...
        const uint32_t ended = n++;
        ms += step;
        if (r.on && r.sceneStart && notedEver && noted == ended && !(gunEver && gunFrame == ended) && !p.eyeOut)
            gunFrame = ended, gunEver = true, ++stamps, runs.Drawn(kGunKind, ended);
        rig = GunLately() && !r.bareLevel;
        madeFor = rig ? kGunKind : 0;
        // ... hands::Update (the scene's word is still the picture's before) ...
        {
            emptyhands::In in;
            in.nowMs = ms, in.handsOn = true, in.weaponKnown = true, in.knife = p.knife, in.gunFramesAgo = GunAgo();
            in.gunProfile = false;
            in.knifeFramesAgo = knifeFrame ? static_cast<int>(n - knifeFrame) : -1;
            in.scripted = scripted, in.calm = allowed, in.bareArms = r.bareLevel, in.gloves = true, in.ladder = p.ladder;
            if (!in.calm)
                in.calm = r.on && playPictures == 1 && players;
            const bool first = !in.calm && !p.unturned && sceneends::FirstOfPlay(r.on, was, p.scene, p.key || (p.fight && !fightOver));
            if (first)
                in.scripted = false, in.calm = true;
            sceneends::GunDueIn due;
            due.on = r.on, due.now = ms, due.backAt = first ? ms : watch.BackAt(), due.known = r.gunKnown && !p.knife, due.gunFramesAgo = in.gunFramesAgo;
            in.gunDue = sceneends::GunDue(due);
            emptyNow = emptyhands::Step(empty, in).on;
            earlyEmpty = emptyNow && first;
        }
        // ... the scene's evidence (skin::NoteScriptedRun), the bare hands' gate, the free hands' word, and what's to come (skin::NoteHandOver).
        run = p.scene ? run + 1 : 0;
        cutRun = players ? 0 : cutRun + 1;
        {
            sceneends::FightIn f;
            f.live = p.fight, f.camera = !players, f.turn = p.turn, f.key = p.key, f.gun = p.gun;
            fightOver = sceneends::FightOver(fight, f) && r.on;
        }
        const bool holds = p.fight && (!fightOver || p.key);
        if (r.sceneStart) {
            scenestart::Picture q;
            q.run = run, q.gun = p.gun, q.eyeOut = p.eyeOut, q.hands = HandsDue() && !earlyEmpty;
            scenestart::Step(start, q);
            sceneFor = start.arms ? n : 0;
        }
        const bool cutscene = cutRun >= 3;
        allowed = aimrules::CalmStep(calm, cutscene, p.turn, ms, true, holds, cutRun > 0 ? 1 : 0);
        const bool early = r.bareLevel && sceneends::FirstOfPlay(r.on, was, cutRun > 0, p.turn || holds || p.key);
        allowed = allowed || early;
        scripted = cutscene || p.turn || holds;
        playPictures = cutRun > 0 || p.turn || holds ? 0 : std::min(playPictures + 1, 1000);
        was = p.key || !r.sceneStart ? sceneends::Was::kHeld : sceneends::WasOf(cutRun > 0, p.turn || holds);
        if (earlyEmpty || (r.on && playPictures == 1))
            earlyFrom = n + 1;
        earlyEmpty = false;
        sceneends::Due d;
        d.on = r.on && r.sceneStart, d.hands = true, d.due = HandsDue(), d.bareLevel = r.bareLevel && allowed;
        wholeFor = sceneends::WholeNext(d) ? n : 0;
        sceneends::Now now;
        now.ms = ms, now.scene = cutscene, now.turn = p.turn, now.fight = holds, now.seat = p.seat, now.ladder = p.ladder, now.prompt = p.key, now.dead = deaths.Step(p.soldier, p.dead);
        now.unturned = cutscene && run < 3;
        now.soldier = p.soldier, now.guns = p.guns, now.gunCount = p.gunCount;
        now.aim = r.on && !now.Away() && p.soldier;  // (the look walked to: aimbacktest's)
        now.headset = r.headset, now.tracked[0] = r.tracked[0], now.tracked[1] = r.tracked[1], now.gunKnown = r.gunKnown && !p.knife && p.gunCount > 0;
        now.drawn = r.headset ? drawn : sceneends::Drawn{};
        now.drawn.gameGun = p.gun;
        sceneends::Sum sum;
        if (watch.Step(now, sum))
            said.push_back(sum);
        return seen;
    }
    std::string Run(const Pic& p, int count) {
        std::string s;
        for (int k = 0; k < count; ++k)
            s += static_cast<char>(Picture(p));
        return s;
    }
};

Pic Play() {
    Pic p;
    p.gun = true;
    return p;
}
Pic Scene(bool eyeOut = false) {
    Pic p;
    p.scene = true, p.eyeOut = eyeOut;
    return p;
}
Rules Before(bool sceneStart = false) {
    Rules r;
    r.on = false, r.sceneStart = sceneStart, r.handsWait = false;
    return r;
}

// Play, a scene of so many pictures, play again: the first ten pictures of it.
std::string After(const Rules& r, int scene, bool eyeOut, bool knife = false, int gunLate = 0) {
    Sim s(r);
    Pic play = Play();
    play.gun = !knife && !r.bareLevel, play.knife = knife;
    s.Run(play, 200);
    s.Run(Scene(eyeOut), scene);
    Pic none = play;
    none.gun = false;
    const std::string before = s.Run(none, gunLate);
    return before + s.Run(play, 10 - std::min(gunLate, 10));
}

void TheWord() {
    using namespace sceneends;
    int wrong = 0;
    const auto read = [](const char* line, std::string* left = nullptr) {
        char text[400];
        std::snprintf(text, sizeof(text), "%s", line);
        const sceneends::Words w = ReadWords(text);
        if (left)
            *left = text;
        return w;
    };
    std::string left;
    wrong += !ReadWords(nullptr).on || !read("").on || !read("recoil 1\n").on || !read("sceneends 1\n").on || !read("sceneends\n").on || read("sceneends 0\n").on;
    Words w = read("snapshot 1\nsceneends 0\nrecoil 1\n", &left);
    wrong += w.on || left != "snapshot 1\naimback 0  \nrecoil 1\n" || Default(w, kSceneStart) || Default(w, kHandsWait) || Default(w, kAimBack);
    w = read("sceneends 0\naimback 1\n", &left);
    wrong += left != "           \naimback 1\n" || !w.own[kAimBack];
    w = read("sceneends 1\nscenestart 0\nhandswait 0\n", &left);
    wrong += !w.on || Default(w, kSceneStart) || Default(w, kHandsWait) || !Default(w, kAimBack) || left != "           \nscenestart 0\nhandswait 0\n";
    w = read("scenesnap 0\nsceneburst 10\nscenestart 1\nscenemenu 1\nscenefacing 0\n", &left);
    wrong += !w.on || !w.own[kSceneStart] || left != "scenesnap 0\nsceneburst 10\nscenestart 1\nscenemenu 1\nscenefacing 0\n";
    Report("h1", "\"sceneends\": 1 with no line, alone and with no file, 0 puts it and the words it puts on back (\"aimback 0\" said to that word's own reader); a word's "
                 "own line wins both ways; the other scene words left as they are",
           wrong == 0, "%d of 5 wrong", wrong);
}

void Pictures() {
    const std::string gun0 = After(Before(), 300, false), gun0s = After(Before(true), 300, true), knife0 = After(Before(), 300, false, true);
    Rules bare0 = Before();
    bare0.bareLevel = true;
    const std::string bareWas = After(bare0, 300, false);
    Report("a1", "as before (sceneends 0): picture by picture from the scene's last on what the game showed: a gun torn, then right; with \"scenestart 1\" the scene's to "
                 "the end one later; bare arms from 2; empty hands from 3",
           gun0.substr(0, 4) == "TMMM" && gun0s.substr(0, 4) == "GTMM" && knife0.substr(0, 5) == "GGGHH" && bareWas.substr(0, 4) == "GGMM",
           "the gun %s, with scenestart 1 %s, the knife's empty hands %s, bare arms %s", gun0.c_str(), gun0s.c_str(), knife0.c_str(), bareWas.c_str());
    int wrong = 0, runs = 0;
    std::string worst;
    for (int length : {3, 10, 29, 31, 40, 300, 4000})
        for (int out = 0; out < 2; ++out) {
            const std::string gun = After(Rules{}, length, out != 0), knife = After(Rules{}, length, out != 0, true);
            Rules b;
            b.bareLevel = true;
            const std::string bare = After(b, length, out != 0);
            // (A scene shorter than the 30 pictures a gun counts as in hand never lets the hands go: right from picture 0.)
            const auto fine = [](const std::string& s, int from, char right) {
                for (int k = 0; k < static_cast<int>(s.size()); ++k)
                    if (s[k] == 'T' || (k >= from && s[k] != right))
                        return false;
                return true;
            };
            const bool good = fine(gun, 1, 'M') && fine(knife, 1, 'H') && fine(bare, 1, 'M');
            wrong += !good, ++runs;
            if (!good)
                worst = "scene of " + std::to_string(length) + (out ? " (eye out)" : "") + ": gun " + gun + " knife " + knife + " bare " + bare;
        }
    const std::string shown = After(Rules{}, 300, true) + " " + After(Rules{}, 300, true, true);
    Report("a2", "the new rules, scenes of 3 to 4000 pictures, the eye in play's place and out: never a torn picture; a gun's hands, bare arms' and empty hands' right "
                 "from picture 1",
           wrong == 0, "%d of %d wrong%s%s; a gun and empty hands after 300: %s", wrong, runs, worst.empty() ? "" : ": ", worst.c_str(), shown.c_str());
}

void Latch() {
    using sceneends::Due;
    using sceneends::WholeNext;
    int wrong = 0;
    for (int k = 0; k < 16; ++k) {
        const Due d{(k & 1) != 0, (k & 2) != 0, (k & 4) != 0, (k & 8) != 0};
        wrong += WholeNext(d) != (k == 3);
    }
    Report("b1", "a picture goes whole as the game sends it with the word on, the hands handed and none of theirs due, not on a bare-armed level with its hands allowed",
           wrong == 0, "%d of 16 wrong", wrong);
    Rules b;
    b.bareLevel = true;
    const std::string s = After(b, 300, false);
    // The same with the question left out: they'd be due only once moved, and moved only once due.
    Sim dead(b);
    dead.allowed = true;
    sceneends::Due d;
    d.on = d.hands = true, d.due = dead.HandsDue();
    Report("b2", "a bare-armed level's hands come back (without its question the latch would hold them for good)", s.substr(1) == "MMMMMMMMM" && WholeNext(d), "%s; held without it %d",
           s.c_str(), WholeNext(d));
    Sim c(Rules{});
    c.Run(Play(), 100);
    const int plain = c.stamps;
    c.Run(Scene(true), 200);
    Pic last = Scene(true);
    last.gun = true;
    c.Run(last, 1);  // (a gun of the scene's own, the eye out of play's place)
    const int inScene = c.stamps - plain;
    c.Run(Play(), 20);
    const int after = c.stamps - plain - inScene;
    Report("c1", "the gun of a picture drawn whole stamped once for the next one's hands; in play never (its own way does), nor with the eye out of play's place",
           plain <= 1 && inScene == 0 && after == 1, "play %d, a scene's own gun %d, play back %d", plain, inScene, after);
}

// ---- d2: play's first pictures flat ----
void Flats() {
    std::string seen;
    uint32_t turned = 0;
    for (uint32_t n = 1; n <= 20; ++n) {  // (a scene of the pictures 5 to 9, then 12 to 13)
        if ((n >= 5 && n <= 9) || n == 12 || n == 13)
            turned = n;
        seen += sceneends::Flat(true, turned, n) ? '.' : 'A';
    }
    int off = 0;
    for (uint32_t n = 1; n <= 20; ++n)
        off += sceneends::Flat(false, 9, n);
    Report("d2", "play's first two pictures after a scene without the game's own arms and gun, drawn from one camera for both eyes; none in the scene, none later, none with the word at 0",
           seen == "AAAAAAAAA..AA..AAAAA" && off == 0, "%s, %d", seen.c_str(), off);
}

void Rows() {
    int over = 0, reached = 0, handsLate = 0, torn = 0, twice = 0;
    std::string which;
    for (const EndRow& row : kEnds) {
        Rules r;
        r.headset = row.gun >= 0;  // (five of them with no gun before the next scene: he had the headset off, its session's state 4 in the log)
        Sim s(r);
        s.Run(Play(), 100);
        s.Run(Scene(true), std::max(3, static_cast<int>(std::min(row.away, 20.0f) * 1000 / 14)));
        s.said.clear();
        s.gunLeftOut.clear();
        const int next = row.next < 0 ? 3000 : std::min(row.next, 3000), gunAt = row.gun < 0 ? 1 << 30 : row.gun <= 24 ? 0 : row.gun;
        std::string seen;
        Pic p = Play();
        for (int t = 0; t < next; t += 14) {
            p.gun = t >= gunAt;
            seen += static_cast<char>(s.Picture(p));
        }
        s.Run(Scene(true), 40);
        torn += static_cast<int>(std::count(seen.begin(), seen.end(), 'T'));
        twice += s.gunLeftOut.size() > 1;
        for (size_t k = 1; k < seen.size() && gunAt < (1 << 30); ++k)
            handsLate += seen[k] == 'G' || seen[k] == '.';
        const bool said = !s.said.empty();
        reached += said;
        if (!said || s.said[0].late > 1) {
            ++over;
            which += std::string(which.empty() ? "" : ", ") + row.at + (said ? " late by " + std::to_string(s.said[0].late) : " not said");
        }
    }
    Report("d1", "the owner's 38 scene ends of 2026-12-17 with the new rules: none over one picture late (a gun the game brings late from its own first draw, your own "
                 "hands till then; five with the headset off, the aim alone; the aim itself taken as walked to at once here, the same ends' looks: aimbacktest b5), none "
                 "torn, the gun left out of one picture at most",
           over == 0 && torn == 0 && twice == 0 && handsLate == 0 && std::size(kEnds) == 38, "%d of %zu late%s%s, %d said, %d torn pictures, %d with the game's arms or none past picture 0, the gun out of over one picture in %d",
           over, std::size(kEnds), which.empty() ? "" : ": ", which.c_str(), reached, torn, handsLate, twice);
}

void Kinds() {
    using sceneends::Kind;
    struct Try {
        Kind want;
        void (*away)(Sim&);
    };
    const Try tries[] = {
        {Kind::kLoad, [](Sim& s) { Pic p; p.soldier = 0; s.Run(p, 300); }},
        {Kind::kScene, [](Sim& s) { s.Run(Scene(), 100); }},
        {Kind::kPrompt, [](Sim& s) { Pic p = Scene(); p.key = true; s.Run(p, 30); s.Run(Scene(), 100); }},
        {Kind::kTurn, [](Sim& s) { Pic p = Play(); p.turn = true; s.Run(p, 60); }},
        {Kind::kFight, [](Sim& s) { Pic p = Scene(true); p.fight = p.key = true; s.Run(p, 200); }},
        {Kind::kSeat, [](Sim& s) { Pic p; p.seat = true; s.Run(p, 500); }},
        {Kind::kLadder, [](Sim& s) { Pic p; p.ladder = true; s.Run(p, 200); }},
    };
    int wrong = 0;
    std::string told;
    const auto name = [&](const Sim& s, Kind want) {
        const bool good = s.said.size() == 1 && s.said[0].kind == want && s.said[0].late <= 2 && s.said[0].picture >= 0;
        wrong += !good;
        told += std::string(told.empty() ? "" : ", ") + (s.said.empty() ? "nothing" : sceneends::Say(s.said[0].kind)) + " " + (s.said.empty() ? "" : std::to_string(s.said[0].picture));
    };
    for (const Try& t : tries) {
        Sim s(Rules{});
        s.Run(Play(), 100);  // (the first load's own hand-over, said)
        s.said.clear();
        t.away(s);
        Pic p = Play();
        p.soldier = t.want == Kind::kLoad ? 2u : 1u;
        s.Run(p, 60);
        name(s, t.want);
    }
    for (int taken = 0; taken < 2; ++taken) {
        Sim s(Rules{});
        s.Run(Play(), 100);
        s.said.clear();
        Pic p = Play();
        p.guns = 9, p.gunCount = taken ? 1 : 3;
        s.Run(p, 60);
        name(s, taken ? Kind::kTaken : Kind::kGiven);
    }
    {
        Sim s(Rules{});  // (a death: the soldier dies, another life)
        s.Run(Play(), 100);
        s.said.clear();
        Pic p;
        p.dead = true, p.soldier = 0;
        s.Run(p, 200);
        Pic q = Play();
        q.soldier = 5;
        s.Run(q, 60);
        name(s, Kind::kDeath);
    }
    for (int dead = 0; dead < 2; ++dead) {  // (he lies there till the next one stands in his place, never none between; the same alive: a load)
        Sim s(Rules{});
        s.Run(Play(), 100);
        s.said.clear();
        Pic p = Play();
        p.gun = false, p.dead = dead != 0;
        s.Run(p, 40);
        s.said.clear();
        Pic q = Play();
        q.soldier = 5;
        s.Run(q, 60);
        name(s, dead ? Kind::kDeath : Kind::kLoad);
        s.said.clear();
        Pic c = Scene();
        c.soldier = 5;
        s.Run(c, 100);  // (and what follows is told by its own name again)
        s.Run(q, 60);
        name(s, Kind::kScene);
    }
    Report("e1", "a load, a scene, a prompt's, a turn, a fight, a seat, a ladder, a gun given and one taken, a death: each said once, by its name, two pictures late at "
                 "most", wrong == 0, "%d wrong: %s", wrong, told.c_str());
}

void MadeUp() {
    int wrong = 0;
    std::string which;
    const auto check = [&](const char* what, bool good, const std::string& got) {
        if (!good)
            ++wrong, which += std::string(which.empty() ? "" : "; ") + what + " " + got;
    };
    for (int k = 0; k < 24; ++k) {  // a cut inside a scene: a picture or two from the player's camera, a gun on its way, a knife up or bare arms: none in the scene's pictures
        const int cut = k % 2 + 1, hold = k / 2 % 3;
        const bool out = k / 6 % 2 != 0, prompt = k >= 12;
        Rules r;
        r.bareLevel = hold == 2;
        Sim s(r);
        Pic play = Play(), scene = Scene(out);
        play.gun = hold == 0, play.knife = hold == 1, scene.key = prompt;
        s.Run(play, 100);
        s.said.clear();
        s.Run(scene, 200);
        Pic p;
        p.knife = hold == 1, p.key = prompt;
        const std::string a = s.Run(p, cut), b = s.Run(scene, 60);
        const bool his = a[0] == (prompt ? 'G' : '.') && (cut == 1 || a[1] != 'T');  // (his own arms gone for the first of them; never with a key awaited)
        check(F("a cut of %d%s%s%s", cut, hold == 1 ? ", the knife" : hold == 2 ? ", bare arms" : "", out ? ", the eye out" : "", prompt ? ", a key awaited" : "").c_str(),
              his && b == std::string(60, 'G') && s.said.size() <= (cut == 2 && a[1] != '.' && !prompt ? 1u : 0u), a + "|" + b);  // (two pictures of play all right are said to be so)
    }
    for (int k = 0; k < 2; ++k) {  // a scene going on without the head's turn and back: his arms the scene's all along, none left out
        Sim s(Rules{});
        s.Run(Play(), 100);
        s.said.clear();
        Pic still;
        still.unturned = true;
        std::string a = s.Run(Scene(k != 0), 100).substr(40);  // (one after the other: a sum's terms may be made in any order)
        a += s.Run(still, 60);
        a += s.Run(Scene(k != 0), 60);
        check("a scene without the head's turn in its middle", a == std::string(180, 'G') && s.said.empty(), F("%zu, %zu said, %s", a.size(), s.said.size(), a.c_str()));
        std::string b = s.Run(still, 60);
        b += s.Run(Play(), 5);
        check("a scene's end without the head's turn", b.substr(0, 60) == std::string(60, 'G') && b.substr(61) == "MMMM", b);
    }
    {
        Sim s(Rules{});  // one picture of play from a scripted camera: nothing lost
        s.Run(Play(), 100);
        s.said.clear();
        const Pic one = [] { Pic p = Play(); p.scene = true; return p; }();
        std::string a = s.Run(one, 1);
        a += s.Run(Play(), 10);
        check("a camera's one picture in play", a == std::string(11, 'M') && s.said.empty(), a);
    }
    {
        Sim s(Rules{});  // two scenes a second apart
        s.Run(Play(), 100);
        s.said.clear();
        s.Run(Scene(), 200);
        const std::string a = s.Run(Play(), 71);
        s.Run(Scene(), 200);
        s.Run(Play(), 60);
        check("two scenes a second apart", s.said.size() == 2 && s.said[0].late <= 2 && s.said[1].late <= 2 && s.said[1].nth == s.said[0].nth + 1, a);
    }
    {
        Sim s(Rules{});  // two scenes a third of a second apart: cut off by the next, never called late
        s.Run(Play(), 100);
        s.said.clear();
        s.Run(Scene(), 200);
        Pic none;
        none.gun = false;
        s.Run(none, 30);
        s.Run(Scene(), 200);
        s.Run(Play(), 60);
        check("cut off by the next", s.said.size() == 2 && s.said[0].end == sceneends::Sum::End::kAgain && s.said[1].end == sceneends::Sum::End::kRight,
              std::to_string(s.said.size()));
    }
    {
        Sim s(Rules{});  // a load into a scene: a new soldier, his scene, then play: one hand-over
        s.Run(Play(), 100);
        s.said.clear();
        Pic load;
        load.soldier = 0;
        s.Run(load, 200);
        Pic in = Scene(true);
        in.soldier = 2;
        s.Run(in, 300);
        Pic p = Play();
        p.soldier = 2;
        s.Run(p, 60);
        check("a load into a scene", s.said.size() == 1 && s.said[0].kind == sceneends::Kind::kLoad && s.said[0].late <= 2, std::to_string(s.said.size()));
    }
    {
        Sim s(Rules{});  // a death in a fight
        s.Run(Play(), 100);
        s.said.clear();
        Pic f = Scene(true);
        f.fight = true;
        s.Run(f, 100);
        f.dead = true;
        s.Run(f, 60);
        Pic gone;
        gone.soldier = 0, gone.dead = true;
        s.Run(gone, 100);
        Pic p = Play();
        p.soldier = 3;
        s.Run(p, 60);
        check("a death in a fight", s.said.size() == 1 && s.said[0].kind == sceneends::Kind::kDeath, std::to_string(s.said.size()));
    }
    for (int k = 0; k < 2; ++k) {  // nobody in the headset; the left controller not seen: neither late
        Rules r;
        (k ? r.tracked[0] : r.headset) = false;
        Sim s(r);
        s.Run(Play(), 100);
        s.said.clear();
        s.Run(Scene(), 200);
        s.Run(Play(), 60);
        check(k ? "the left unseen" : "nobody in it", s.said.size() == 1 && s.said[0].late <= 2 && s.said[0].picture >= 0, std::to_string(s.said.size()));
    }
    Report("f1", "made up: a cut of one and two pictures inside a scene (a gun on its way, a knife, bare arms, a key awaited), a scene that goes on without the head's turn, a camera's one picture in play, two scenes a second and a third of one apart, a load into a scene, "
                 "a death in a fight, nobody in the headset, a hand unseen",
           wrong == 0, "%d wrong%s%s", wrong, which.empty() ? "" : ": ", which.c_str());

    // A fight: its camera, a gap between two prompts, its camera, then his gun back, its triggers live 6 s more.
    const auto fight = [](const Rules& r, std::string& gap) {
        Sim s(r);
        s.Run(Play(), 100);
        Pic f = Scene(true);
        f.fight = f.key = true;
        s.Run(f, 150);
        Pic between;
        between.fight = true;
        gap = s.Run(between, 60);
        s.Run(f, 100);
        Pic back = Play();
        back.fight = true;
        const std::string b = s.Run(back, 40);
        return static_cast<int>(b.find("MMMM")) + (s.scripted ? 100 : 0);
    };
    std::string gapOld, gapNew;
    const int was = fight(Before(), gapOld), now = fight(Rules{}, gapNew);
    Report("f2", "a fight: your hands the game's between two prompts, and yours once its camera is gone and his gun drawn in two pictures (as before: its whole 6 s frozen)",
           was >= 100 && now >= 0 && now < 3 && gapNew == std::string(60, 'G'), "frozen as before %d, now right from picture %d, between two prompts %s", was >= 100, now,
           gapNew == std::string(60, 'G') ? "the game's" : gapNew.c_str());

    // The same with the mash going on past the last prompt (both grips, 0.1 s on and 0.1 s off, for so long), then the next fight.
    const auto mash = [](bool on, int mashed, bool guarded, std::string& how) {
        sceneends::Fight fight;
        sceneends::FightGrips grips;
        grasp::State held;
        grasp::Frame f;
        f.dt = 0.014f, f.enabled = true, f.haveGun = true;
        for (int i : {0, 5, 10})
            f.gunRoom[i] = 1.0f;
        for (grasp::HandIn& h : f.hand)
            h.tracked = h.read = h.own = h.settled = true, h.pose[0] = h.pose[5] = h.pose[10] = 1.0f, h.squeeze = 0.9f;
        f.hand[0].pose[3] = -0.6f;
        const int kLast = 100, kBack = 110, kEnd = kLast + 6000 / 14;  // (the last prompt's picture; his gun up again; its run over)
        int freed[2] = {-1, -1}, back = -1;
        bool over = false, dropped = false;
        for (int n = 0; n < kEnd + 60; ++n) {
            const bool live = n < kEnd, prompt = n <= kLast;
            const bool holds = live && (!over || prompt), squeezed = n >= mashed || (n / 7) % 2 == 0;  // (the mash done, both grips held: the gun in the right hand)
            const float squeeze[2] = {squeezed && n < mashed ? 0.9f : 0.0f, squeezed ? 0.9f : 0.0f};
            const bool read[2] = {true, true};
            sceneends::GripsStep(grips, holds, read, squeeze, 0.4f);
            f.frozen = holds, f.keyAwaited = guarded && live && !holds;
            for (int h = 0; h < 2; ++h) {
                const bool owns = on ? grips.kept[h] : live;
                f.hand[h].squeeze = squeeze[h], f.hand[h].busy = owns;
                if (!owns && freed[h] < 0)
                    freed[h] = n - kBack;
            }
            if (back < 0 && !holds)
                back = n - kBack;
            const grasp::Result r = grasp::Update(f, held);
            dropped = dropped || r.released >= 0 || r.letGo >= 0;
            sceneends::FightIn in;
            in.live = live, in.camera = n < kBack, in.key = prompt, in.gun = n >= kBack;
            over = sceneends::FightOver(fight, in) && on;
        }
        how = F("the hands his own %d pictures after his gun, the left grip after %d, the right after %d%s", back, freed[0], freed[1], dropped ? ", THE GUN DROPPED" : "");
        return !dropped && fight.calm == 0 && !fight.camera && back >= 0 && freed[0] >= 0;
    };
    std::string stops, on2s, bare, was6s;
    const bool a = mash(true, 118, true, stops), b = mash(true, 260, true, on2s), c = mash(true, 260, false, bare), d = mash(false, 118, true, was6s);
    const auto left = [](const std::string& s) { return std::atoi(s.c_str() + s.find("left grip after ") + 16); };
    Report("f3", "a fight's mash gone on with for 0.1 s and 2 s past his gun's return: the grips his own again once let go, the gun never dropped by it (without the guard it is); as "
                 "before the grips the fight's for 6 s; nothing of it left for the next fight",
           a && b && !c && d && left(stops) >= 2 && left(stops) < 20 && left(on2s) >= 2 && left(on2s) < 20 && left(was6s) > 400, "%s; %s; without the guard: %s; as before: %s", stops.c_str(),
           on2s.c_str(), bare.c_str(), was6s.c_str());
}

void Due() {
    int wrong = 0;
    std::string which;
    const auto check = [&](const char* what, bool good, const std::string& got) {
        if (!good)
            ++wrong, which += std::string(which.empty() ? "" : "; ") + what + " " + got;
    };
    const auto late = [](bool known, int pictures, Sim& s) {
        s.r.gunKnown = known;
        s.Run(Play(), 100);
        s.said.clear();
        s.Run(Scene(), 300);
        s.gunLeftOut.clear();
        Pic none = Play();
        none.gun = false;
        const std::string a = s.Run(none, pictures);
        return a + "|" + s.Run(Play(), 10);
    };
    Sim a(Rules{}), b(Rules{}), c(Rules{});
    const std::string known = late(true, 23, a), unknown = late(false, 23, b), never = late(true, 200, c);
    const size_t bar = known.find('|');
    check("0.32 s on", known[0] == '.' && known.substr(1, 22) == std::string(22, 'H') && known[bar + 1] == 'H' && known.substr(bar + 2) == std::string(9, 'M') &&
                           a.gunLeftOut.size() == 1,
          known);
    check("an unknown gun", unknown.find('H') == std::string::npos, unknown);
    const int hands = static_cast<int>(std::count(never.begin(), never.end(), 'H'));
    check("1.5 s at most", hands > 90 && hands < 110, never.substr(0, 120));
    Rules off;
    off.on = false;
    Sim d(off);
    const std::string word = late(true, 23, d);
    check("the word at 0", word.find('H') == std::string::npos, word);
    Report("g1", "a gun the game brings 0.32 s late: your own hands from picture 1 till it, the gun left out of its first picture alone; never for a gun the hands don't "
                 "know, 1.5 s at most, nothing with the word at 0",
           wrong == 0, "%d wrong%s%s; %s", wrong, which.empty() ? "" : ": ", which.c_str(), known.c_str());
    // A plain switch of guns (the knife for the gun, nothing scripted about): its first picture drawn at once but just after play came back; "handswait 1": always.
    const auto change = [](bool word, int after) {
        Rules r;
        r.waitWord = word;
        Sim s(r);
        Pic knife = Play();
        knife.gun = false, knife.knife = true;
        s.Run(knife, 200);
        s.Run(Scene(), 100);
        s.Run(knife, after);
        s.gunLeftOut.clear();
        s.Run(Play(), 60);
        return static_cast<int>(s.gunLeftOut.size());
    };
    const int soon = change(false, 40), later = change(false, 400), word1 = change(true, 400);
    Report("g2", "a switch of guns: the new one waits a picture for its hands 0.6 s after play came back, not 5.6 s after (drawn at once, as before the word), always with \"handswait 1\"",
           soon == 1 && later == 0 && word1 == 1, "%d, %d and %d pictures", soon, later, word1);
    // The deck's checkpoint of 2026-12-22, 08:52:10 to 08:53:03: he dies with the knife up, 121 pictures of loading, a new soldier whose knife is first drawn 3500 pictures later.
    struct Life {
        int due = 0, first = -1, last = -1;
    };
    const auto life = [](bool on, bool knife, int drawnAt, int gunAt, int sceneAt) {
        sceneends::Watch w;
        sceneends::Sum sum;
        sceneends::Now n;
        n.headset = n.aim = true, n.guns = 7, n.gunCount = 2, n.soldier = 1;
        uint64_t ms = 1000;
        int knifeAgo = -1, gunAgo = -1;
        const auto step = [&](bool draws, bool gun) {
            n.ms = ms += 14;
            knifeAgo = draws ? 0 : knifeAgo < 0 ? -1 : knifeAgo + 1, gunAgo = gun ? 0 : gunAgo < 0 ? -1 : gunAgo + 1;
            w.Step(n, sum);
        };
        for (int i = 0; i < 300; ++i)
            step(i > 100, i <= 100);
        n.dead = true;
        for (int i = 0; i < 80; ++i)
            step(false, false);
        n.scene = true, n.dead = false;
        for (int i = 0; i < 121; ++i)
            step(false, false);
        n.scene = false, n.soldier = 2;
        Life l;
        for (int i = 0; i < 4000; ++i) {
            n.scene = sceneAt >= 0 && i >= sceneAt && i < sceneAt + 100;
            step(drawnAt >= 0 && i >= drawnAt && (sceneAt < 0 || i < sceneAt), gunAt >= 0 && i >= gunAt && i < gunAt + 50);
            if (sceneends::KnifeDue({on, knife, w.Life(), gunAgo, knifeAgo}))
                ++l.due, l.first = l.first < 0 ? i : l.first, l.last = i;
        }
        return l;
    };
    const Life deck = life(true, true, 3500, -1, -1), atOnce = life(true, true, 0, -1, -1), gunUp = life(true, false, -1, 5, -1), gunThen = life(true, true, -1, 5, -1),
               scene = life(true, true, 0, -1, 2000), word0 = life(false, true, 3500, -1, -1);
    Report("g3", "a new soldier with the knife up and nothing drawn in his hands: your own from his first picture till the knife's first draw, however long",
           deck.first == 0 && deck.last == 3499 && deck.due == 3500 && !atOnce.due && !gunUp.due && gunThen.last == 4 && !scene.due && !word0.due,
           "the deck's: %d pictures, the first %d, the last %d; drawn at once %d; a gun his weapon %d; a gun drawn from picture 5 on: the last %d; after a scene later in that life %d; "
           "the word at 0 %d", deck.due, deck.first, deck.last, atOnce.due, gunUp.due, gunThen.last, scene.due, word0.due);
}

void Lines() {
    using namespace sceneends;
    Sum s;
    s.kind = Kind::kScene, s.nth = 3, s.number = 7, s.awayMs = 54470, s.aimMs = 0, s.rightMs = s.leftMs = s.gunMs = 14, s.aimAt = s.rightAt = s.leftAt = s.gunAt = 1;
    s.gunDrawnAt = 0, s.gunDrawnMs = 0, s.picture = 1, s.late = 1, s.gunDue = s.headset = s.tracked[0] = s.tracked[1] = true, s.last = Last::kAim;
    char a[900], b[900], c[900], t[900];
    Say(s, "", a, sizeof(a));
    s.tracked[0] = false, s.kind = Kind::kSeat, s.nth = 1, s.aimMs = -1, s.picture = -1, s.late = 40, s.end = Sum::End::kLong, s.endMs = 10000;
    Say(s, "the look is a vehicle's", b, sizeof(b));
    s.end = Sum::End::kAgain, s.next = Kind::kFight, s.endMs = 700, s.nth = 12;
    Say(s, "", c, sizeof(c));
    Tally tally;
    Sum u;
    u.late = 1, u.last = Last::kAim;
    bool ten = false;
    for (int k = 0; k < 9; ++k)
        ten = tally.Add(u) || ten;
    u.late = 23, u.kind = Kind::kSeat, u.last = Last::kGun;
    const bool tenth = tally.Add(u);
    Say(tally, "", t, sizeof(t));
    const bool good =
        !std::strcmp(a, "Back in play: a scene (3rd this run): the aim after 0 ms, the right hand after 14 ms, the left after 14 ms, both eyes right from picture 1; the aim the last to "
                        "come; 1 picture late; play was away 54.5 s") &&
        !std::strcmp(b, "Back in play: a seat (1st this run): the aim NOT, the right hand after 14 ms, the left not looked at (its controller not tracked), not all right in both eyes; "
                        "the aim still not back after 10 s: the look is a vehicle's; 40 pictures late; play was away 54.5 s") &&
        std::strstr(c, "(12th this run)") && std::strstr(c, "a fight again after 700 ms, before the rest");
    const bool tallied = !ten && tenth &&
                         !std::strcmp(t, "Back in play: 10 times this run (9 a scene, 1 a seat): 1 over 2 pictures late, the worst 23 pictures (a seat), 0 cut off by the next; the last to come: "
                                         "the aim 9, the right hand 0, the left 0, the gun 1");
    Report("i1", "the line and the tally, word for word (tools/backinplay.py reads them)", good && tallied, "%s || %s || %s || %s", a, b, c, t);
}

// ---- src ----
bool Slurp(const char* relative, std::string& out) {
    char exe[MAX_PATH] = "";
    GetModuleFileNameA(nullptr, exe, MAX_PATH);
    std::string above = exe;
    for (int k = 0; k < 2; ++k)
        above.erase(above.find_last_of("\\/") == std::string::npos ? 0 : above.find_last_of("\\/"));
    for (const std::string& path : {above + "\\" + relative, std::string(relative)}) {
        std::ifstream f(path, std::ios::binary);
        if (!f)
            continue;
        std::stringstream s;
        s << f.rdbuf();
        out = s.str();
        out.erase(std::remove(out.begin(), out.end(), '\r'), out.end());
        return true;
    }
    return false;
}
int Count(const std::string& text, const char* what) {
    int n = 0;
    for (size_t at = text.find(what); at != std::string::npos; at = text.find(what, at + 1))
        ++n;
    return n;
}
bool InOrder(const std::string& text, const char* a, const char* b) {
    const size_t x = text.find(a), y = x == std::string::npos ? x : text.find(b, x);
    return y != std::string::npos;
}
std::string BodyOf(const std::string& code, const char* head) {
    const size_t at = code.find(head);
    const size_t end = at == std::string::npos ? at : code.find("\n}\n", at);
    return end == std::string::npos ? std::string() : code.substr(at, end - at);
}
void Wiring() {
    std::string skin, runtime, hands, input, aim;
    if (!Slurp("src\\skin.cpp", skin) || !Slurp("src\\xr_runtime.cpp", runtime) || !Slurp("src\\hands.cpp", hands) || !Slurp("src\\input.cpp", input) || !Slurp("src\\aim.cpp", aim)) {
        std::printf("w1   SKIP  the wiring | the sources not found\n");
        ++g_skipped;
        return;
    }
    const std::string update = BodyOf(skin, "\nvoid Update() {"), over = BodyOf(skin, "\nvoid NoteHandOver(const HandOver& in) {"), stamp = BodyOf(skin, "\nstatic void StampSceneGun() {"),
                      read = BodyOf(hands, "\nvoid EmptyHandsRead() {");
    const bool word = Count(skin, "sceneendsrun::ReadWords(text);") == 1 && Count(skin, "sceneendsrun::ReadWords(nullptr);") == 1 &&
                      InOrder(skin, "sceneendsrun::ReadWords(nullptr);", "aim::ReadBackWord(nullptr);") && InOrder(skin, "sceneendsrun::ReadWords(text);", "aim::ReadBackWord(text);") &&
                      InOrder(skin, "aim::ReadBackWord(nullptr);", "sceneendsrun::ReadWords(text);") && Count(skin, "smallwords::On(smallwords::kHandsWait)") == 2;
    const bool first = InOrder(update, "++g_frameSerial;", "StampSceneGun();") && InOrder(update, "StampSceneGun();", "HandsWaitFrame();") && Count(skin, "StampSceneGun();") == 1 &&
                       stamp.find("!sceneendsrun::On()") != std::string::npos && stamp.find("scenestart::OutNow(g_sceneEyes)") != std::string::npos;
    const bool latch = Count(runtime, "skin::NoteHandOver({") == 1 && InOrder(runtime, "input::SetScripted(g_cutscene, aim::Scripted(), aim::ScriptedArmed());", "skin::NoteHandOver({") &&
                       InOrder(runtime, "skin::SetBareHandsAllowed(aimrules::CalmStep(", "skin::NoteHandOver({") && InOrder(runtime, "hands::Update(head);", "skin::NoteHandOver({") &&
                       over.find("due.bareLevel = g_bareOn.load(std::memory_order_relaxed) && g_bareAllowed.load(std::memory_order_relaxed) && BareArmsLately();") != std::string::npos &&
                       over.find("due.hands = g_handsActive.load(std::memory_order_relaxed);") != std::string::npos;
    const bool draws = Count(skin, "    if (sceneendsrun::Looking())\n        NoteBackDraw(") == 1;
    const bool playersOwn = InOrder(BodyOf(skin, "\nbool PlayersPicture() {"), "camera::DrawnScripted(scripted) ? !scripted", "camera::NewestIsPlayers()") &&
                            BodyOf(skin, "\nbool SceneHasArms() {").find("(sceneendsrun::InCutBack(g_frameSerial.load(std::memory_order_relaxed)) && !PlayersPicture())") != std::string::npos &&
                            BodyOf(skin, "\nstatic bool FlatAfterScene(").find("return PlayersPicture() && !camera::BodyTurnWanted() && !input::QteFightHolds() && !input::QteOwnKeyAwaited();") !=
                                std::string::npos &&
                            // (his depth pass with his colour, however far the scene took him; a gun's likewise)
                            InOrder(BodyOf(skin, "\nstatic bool FlatAfterScene("), "    if (SceneArmsDraw(key, dimaDraw, true).his)\n        return true;", "MayBeOwn(t_upload.bytes.data()));");
    const bool bare = InOrder(runtime, "skin::SetBareHandsAllowed(aimrules::CalmStep(", "if (skin::BareArmsLately() && g_viewTurnOn && skin::SceneSnap() && sceneendsrun::FirstOfPlay(g_sceneRaw, ") &&
                      InOrder(runtime, "skin::SetBareHandsAllowed(true);", "skin::NoteHandOver({") &&
                      InOrder(over, "sceneendsrun::NotePicture(", "sceneendsrun::NoteCutBack(next);") &&
                      InOrder(over, "if (input::QteKeyAwaited() || !g_sceneStart.load(std::memory_order_relaxed))", "sceneends::Was::kHeld");
    const bool dead = over.find("n.dead = s_deaths.Step(n.soldier, god::PlayerDead());") != std::string::npos;
    const std::string note = BodyOf(skin, "\nvoid NoteScriptedRun(int run) {"), own = BodyOf(input, "\nvoid QteOwnStep(");
    const bool words = Count(skin, "SetHoverOut(scenestart::kHoverOutByDefault || !sceneendsrun::On());") == 2;
    const bool waits = BodyOf(skin, "\nbool HandsWaitOn() {").find("return HandsWaitKept() && (smallwords::On(smallwords::kHandsWait) || sceneendsrun::JustBack());") != std::string::npos &&
                       BodyOf(skin, "\nvoid HandsWaitFrame() {").find("if (!HandsWaitKept())") != std::string::npos &&
                       InOrder(BodyOf(skin, "\nbool HandsWait(uint32_t gun, bool drawn) {"), "g_switchRuns.Drawn(gun, frame);", "if (!in.first || !HandsWaitOn())");
    const bool sooner = read.find("in.calm = sceneendsrun::OnePicture() && camera::TurnedSoFar(&scripted) > 0 && scripted == 0;") != std::string::npos &&
                        read.find("in.gunDue = sceneendsrun::GunDue(due != 0, in.gunFramesAgo, firstOfPlay)") != std::string::npos &&
                        read.find("in.knifeDue = sceneendsrun::KnifeDue(in.knife, in.gunFramesAgo, in.knifeFramesAgo);") != std::string::npos &&
                        InOrder(read, "sceneendsrun::FirstOfPlay(scriptedNow > 0, input::QteFightHolds() || input::QteKeyAwaited());", "in.scripted = false, in.calm = true;") &&
                        BodyOf(hands, "\nvoid EmptyHandsStep(").find("    if (o.on && in.first)\n        sceneendsrun::NoteEarly();") != std::string::npos &&
                        InOrder(note, "g_earlyEmpty.exchange(false, std::memory_order_relaxed);", "picture.hands = SceneHandsDue() && !earlyEmpty;");
    // (The key of a fight is the one awaited: QteKeyInPlay is never true in a fight, and a guard by it was none.)
    const bool fight = Count(runtime, "input::QteFightHolds()") == 4 && Count(hands, "input::QteFightHolds()") == 2 &&
                       input.find("return QteFightLive() && (!sceneendsrun::g_fightOver.load(std::memory_order_relaxed) || QteKeyAwaited());") != std::string::npos &&
                       InOrder(note, "    fight.camera = run > 0 || unturned;", "    fight.key = input::QteKeyAwaited();") && InOrder(note, "fight.key", "    sceneendsrun::StepFight(fight);") &&
                       note.find("QteKeyInPlay") == std::string::npos && note.find("QteFightLive()) {") == std::string::npos &&
                       InOrder(runtime, "sceneendsrun::g_unturned.store(none", "skin::NoteScriptedRun(s_scriptedRun);") &&
                       InOrder(own, "sceneendsrun::StepGrips(fight, ", "g_qteOwnsNow[h].store(g_qteOwner.owns[h] || fights[h]") && Count(hands, "input::QteFightOver()") == 2;
    const bool look = Count(aim, "sceneendsrun::g_aim.store(true") == 1 && Count(aim, "sceneendsrun::g_why.store(") == 1;
    Report("w1", "the wiring: the word before the words it puts on; the gun stamped before the hands are made; the latch once all is known, never on a bare-armed level; a "
                 "draw's note behind one flag; the empty hands' picture, the fight's end, the aim's word",
           word && first && latch && draws && sooner && fight && look, "the word %d, the stamp %d, the latch %d, the draws %d, empty hands %d, the fight %d, the aim %d", word, first, latch,
           draws, sooner, fight, look);
    Report("w2", "... whose camera a picture is from asked of the picture itself, a cut's and the flat pictures' both; the bare arms' first picture; a death told by his health; "
                 "\"hoverout\" on again at 0; a gun waits just after play came back alone",
           playersOwn && bare && dead && words && waits, "the camera %d, bare arms %d, a death %d, hoverout %d, the wait %d", playersOwn, bare, dead, words, waits);
}

}  // namespace

int main() {
    TheWord();
    Pictures();
    Latch();
    Rows();
    Flats();
    Kinds();
    MadeUp();
    Due();
    Lines();
    Wiring();
    std::printf("%d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed ? 1 : 0;
}
