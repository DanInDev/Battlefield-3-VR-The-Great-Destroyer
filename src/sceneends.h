#pragma once
// Your own hands, gun and aim right in the first picture after every scripted moment, in every mission (weapon.txt "sceneends 0/1", 1 the default and with no
// line). docs/research/scene-ends.md: the table by kind, the order inside one picture, the waits that stay.
//
// The owner, 2026-12-22: "there's certain moment that it's waiting for the cutscene to end and it starts looking for your arm", "hands late ... almost through
// the entire game". What the logs since 12-02 say (1574 times play came back): after a scene the aim back in 1.26 s at the middle, 4.5 s at the ninth of ten;
// out of a vehicle's seat 15.5 s at the middle.
//
// This header: the word and what it puts on; whose a picture's arms are where none of the mod's is due (WholeNext); when a fight is over (FightOver); your own
// hands till a gun the game is still bringing is drawn (GunDue); the log's line for every time play comes back, and its tally (Watch, Say, Tally).
//
// Pictures: E is the first one drawn from the player's camera after a scene, its number 0. What is decided as E is handed over is drawn in picture 1.
//
// Pure, header only, no call of the game's: skin.cpp, xr_runtime.cpp and hands.cpp run it by sceneendsrun.h, tools/sceneendstest.cpp checks it.

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "weaponwords.h"

namespace sceneends {

constexpr bool kOnByDefault = true;

// ---- weapon.txt ----
// The words of other files this one puts on where they have no line of their own: a line of a word's own always wins, either way.
//   aimback     the look walked to from the soldier's own weapon, nothing searched (aimback.h)
//   scenestart  one whole pair of arms in every picture into a scene and out of it (scenestart.h)
//   handswait   a gun coming into hands that are already yours waits one picture, drawn nowhere, for the hands made for it (switchframe.h): only just after
//               play came back (JustBack below)
//   firsthold   a gun's first moments without the frozen frame, its shaders compiled ahead (shadercache.h): kFirstHoldToo below
enum Word : int { kAimBack, kSceneStart, kHandsWait, kFirstHold, kWords };
inline constexpr const char* kWordNames[kWords] = {"aimback", "scenestart", "handswait", "firsthold"};
// "firsthold" (the shaders of a gun's first moments compiled ahead: once a game start the picture stands still 0.3 to 0.8 s without it, often at a scene's
// end) goes on with this word since it has run in the game (2026-12-22, two starts: 15 and 11 ms where it was 554 and 662).
constexpr bool kFirstHoldToo = true;

struct Words {
    bool on = kOnByDefault;
    bool own[kWords] = {};  // it has a line of its own
};
// From the whole of weapon.txt (null: no file). Its own line is blanked, so no other word sees it; at 0 it becomes "aimback 0" where that word has no line of
// its own (read right after this from the same text: aim::ReadBackWord), the look searched for as before.
inline Words ReadWords(char* text) {
    Words w;
    if (!text)
        return w;
    for (int k = 0; k < kWords; ++k)
        w.own[k] = weaponwords::WordAt(text, kWordNames[k]) != nullptr;
    constexpr char kWord[] = "sceneends", kOld[] = "aimback 0";
    static_assert(sizeof(kOld) <= sizeof(kWord));
    char* line = nullptr;
    for (char* at = text; (at = const_cast<char*>(weaponwords::WordAt(at, kWord))) != nullptr;) {
        const char* p = at + sizeof(kWord) - 1;
        while (*p == ' ' || *p == '\t')
            ++p;
        w.on = *p != '0';
        while (at != text && at[-1] != '\n')
            --at;
        for (char* c = at; *c && *c != '\n'; ++c)
            *c = ' ';
        line = at;
    }
    if (line && !w.on && !w.own[kAimBack])
        std::memcpy(line, kOld, sizeof(kOld) - 1);
    return w;
}
// What a word with no line of its own is.
inline bool Default(const Words& w, Word word) {
    return w.on && !w.own[word];
}

// ---- Whose the next picture's arms and gun are ----
// The hands for a picture are made before it is drawn. With none of them due in it (no gun of theirs drawn lately, no empty hands, no knife: skin.cpp's
// SceneHandsDue) a gun drawn in it was put with hands made for something else: 13 cm out, one eye's depth left behind, his shoes with it (Comrades, 9 of the
// owner's 12 scene ends of 2026-12-17). Whole instead: every draw of the arms and the gun as the game sends them, both eyes' and every pass, and the gun noted,
// so the picture after it has the hands made for it. That is the game's own raise for one picture where there would have been a torn one.
//   bareLevel: a level whose arms are bare (Semper Fidelis, The Great Destroyer) with the mod's hands on them allowed. Their hands are due only once they were
//   moved a moment ago, so with this true for them they would never come.
struct Due {
    bool on = false;         // the word
    bool hands = false;      // the mod's hands are handed (free hands on, somebody in the headset)
    bool due = false;        // a gun, empty hands, a knife or a throw of theirs in the picture to come
    bool bareLevel = false;
};
inline bool WholeNext(const Due& d) {
    return d.on && d.hands && !d.due && !d.bareLevel;
}

// ---- A fight over ----
// A fist fight's run (qte.h FightStep) goes on for 6 s after its last prompt (qte::kFightGap): its next one may come. Its own arms stay the game's meanwhile. But
// with its scripted camera gone, no key awaited, the look the player's again and the game drawing HIS GUN, it is play: two such pictures in a row and the hands
// are his. Between two prompts no gun is drawn, so there nothing changes. A fight that never had a scripted camera, or whose gun doesn't come back, is over
// as before: 6 s after its last prompt.
struct FightIn {
    bool live = false;    // input::QteFightLive
    bool camera = false;  // the picture just ended was drawn from a scripted camera, or without the head's turn
    bool turn = false;    // a scripted turn of the look
    bool key = false;     // a key of a quick-time event awaited, a fight's prompt among them (input::QteKeyAwaited; QteKeyInPlay is never true in a fight)
    bool gun = false;     // the gun's own draw in the picture just ended
};
struct Fight {
    bool camera = false;  // its scripted camera was up
    int calm = 0;
};
constexpr int kFightCalm = 2;
inline bool FightOver(Fight& f, const FightIn& p) {
    if (!p.live) {
        f = Fight{};
        return false;
    }
    if (p.camera) {
        f.camera = true;
        f.calm = 0;
        return false;
    }
    f.calm = f.camera && !p.turn && !p.key && p.gun ? std::min(f.calm + 1, 1000) : 0;
    return f.calm >= kFightCalm;
}

// Both grips are the fight's while it holds the hands (input.cpp QteOwnStep). Over, they're his: but the mash goes on past the last prompt, so a grip squeezed as
// the hands come back stays the fight's till it's let go, and no let-go of it drops the gun they came back to (hands.cpp's keyAwaited, input::QteFightOver).
struct FightGrips {
    bool kept[2] = {};
};
inline void GripsStep(FightGrips& g, bool holds, const bool read[2], const float squeeze[2], float letGo) {
    for (int h = 0; h < 2; ++h)
        g.kept[h] = holds || (g.kept[h] && !(read[h] && squeeze[h] < letGo));
}

// ---- Play's first picture ----
// Empty hands and bare arms are made for a picture before it's drawn, by what the picture before it was: the first with them was play's third (2). Play is known
// to be back in its first one (E), as it's handed over: the picture before it a scene's by its camera alone (no turn of the look held, no fight), this one
// from the player's own camera, no key awaited. They're in the next one (1) then. A cut inside a scene looks the same for its first picture, and what's drawn for
// the player then would hang in the scene's next: such a picture is the scene's own, whole, found as it's drawn (CutBack).
enum class Was : int { kPlay, kCamera, kHeld };  // the picture handed over last: play's; a scene's by its camera alone; held by a turn, a fight, a key as well
inline Was WasOf(bool scene, bool held) {
    return held ? Was::kHeld : scene ? Was::kCamera : Was::kPlay;
}
inline bool FirstOfPlay(bool on, Was was, bool scene, bool held) {
    return on && was == Was::kCamera && !scene && !held;
}
// from: the picture after play's first (its serial + 1; 0 none), the first any hands of its can be in, FirstOfPlay's or a cut of two pictures' own; now: the one
// being drawn (its serial + 1).
constexpr uint32_t kCutBack = 4;  // pictures: a scene is told by three of its own in a row, and the cut may have been two
inline bool InCutBack(uint32_t from, uint32_t now) {
    return from && now - from < kCutBack;
}

// ---- A gun's picture without hands of its own ("handswait") ----
// By this word alone a gun waits its one picture only where it comes into hands that are yours already: away, or this long after play came back. A plain switch of
// guns in play is as it was, its first picture drawn at once ("handswait 1", its own line: every switch).
constexpr uint64_t kWaitAfter = 2000;  // ms: GunDue's 1.5 s and the gun's own way up
inline bool JustBack(uint64_t now, uint64_t backAt) {
    return !backAt || now - backAt < kWaitAfter;
}

// ---- Your own hands till the gun is drawn ----
// After the car's exit, the lift, the mortar the game brings the gun up only 0.28 to 0.83 s after it gives play back (24 times in the logs), its own empty arms
// before the eyes till then. Till that gun's first draw the hands are the player's own at their controllers, as with nothing in them (emptyhands.h); and the
// gun, coming into them, waits its one picture ("handswait").
struct GunDueIn {
    bool on = false;
    uint64_t now = 0, backAt = 0;  // when play last came back (0: not since the start)
    bool known = false;            // the gun in the game's hands is one the mod's hands hold, by its name
    int gunFramesAgo = -1;         // the last gun of theirs drawn so many pictures ago (-1 never)
};
constexpr uint64_t kGunDueMost = 1500;  // ms: a gun not up by then isn't coming, or isn't the one its name says
constexpr int kGunGone = 30;            // pictures a gun counts as in hand after its last draw (emptyhands.h kGunFrames)
inline bool GunDue(const GunDueIn& in) {
    return in.on && in.known && in.backAt && in.now - in.backAt < kGunDueMost && (in.gunFramesAgo < 0 || in.gunFramesAgo > kGunGone);
}

// ---- Your own hands till the knife is drawn ----
// From some checkpoints the game gives a new soldier with the knife up and draws neither the knife nor the hand on it till his first step: one of Comrades' deck at each of its three
// loads, 17 to 49 s with neither hands nor knife (2026-12-22, 08:52:14, 08:56:07, 08:58:15); three others at once. Nothing is going down that the hands would come in too early for: the
// soldier is new. So with the knife the game's weapon and neither it nor any gun drawn since his first picture the hands are the player's own, for as long as that lasts.
struct KnifeDueIn {
    bool on = false, knife = false;               // the word; the game's weapon is the knife
    int life = -1;                                // pictures since this soldier's first (Watch::Life; -1 none now)
    int gunFramesAgo = -1, knifeFramesAgo = -1;   // the last gun's and the knife's own draws, so many pictures ago (-1 never)
};
inline bool KnifeDue(const KnifeDueIn& in) {
    const auto before = [&](int ago) { return ago < 0 || ago > in.life; };
    return in.on && in.knife && in.life >= 0 && before(in.gunFramesAgo) && before(in.knifeFramesAgo);
}

// ---- The line said each time play comes back ----
enum class Kind : int { kFirst, kLoad, kDeath, kScene, kPrompt, kFight, kTurn, kUnturned, kSeat, kLadder, kGiven, kTaken, kKinds };
inline constexpr const char* kKindWords[static_cast<int>(Kind::kKinds)] = {
    "the first load", "a load",        "a death", "a scene",      "a prompt's scene", "a fight", "a scripted turn", "a picture without the head's turn",
    "a seat",         "a ladder",      "a gun given", "a gun taken"};
inline const char* Say(Kind k) {
    return kKindWords[static_cast<int>(k)];
}

// What was drawn of the player in one picture: bits by eye (1 the left, 2 the right).
struct Drawn {
    uint8_t right = 0, left = 0, gun = 0;  // the mod's hands on arms' draws, its gun on the gun's, each by the eye it was drawn for
    uint8_t wrong = 0;                     // ... told the other eye's place
    bool gameGun = false;                  // the gun's own draw came (as the game sends it, or moved)
    bool away = false;                     // the gun put away or lying: no hand is due on it
};

// One picture, as it is handed over (picture E and on), the hands for the next one made and the look written.
struct Now {
    uint64_t ms = 0;
    // What has play now.
    bool scene = false, unturned = false, turn = false, fight = false, seat = false, ladder = false;
    bool prompt = false;     // a key awaited, or a prompt's use a moment ago
    bool dead = false;
    unsigned soldier = 0;    // his serial (0 none yet)
    uint32_t guns = 0;       // what his slots hold (any number that changes with them; 0 not read)
    int gunCount = 0;
    bool aim = false;        // the look was written
    bool headset = false;    // somebody in it
    bool tracked[2] = {};    // the left controller, the right
    bool gunKnown = false;   // the gun in the game's hands is one the mod's hands hold
    bool bothEyes = true;    // two eyes in a picture (false: any eye counts for both)
    Drawn drawn;             // of the picture just ended
    bool Away() const { return scene || unturned || turn || fight || seat; }
};

// Now::dead: he has no health left, kept through what follows and said once more in the next one's first picture (the hand-over's own: how the last life ended).
struct Deaths {
    unsigned soldier = 0;
    bool dead = false;
    bool Step(unsigned now, bool noHealth) {
        const bool last = dead;
        const bool another = now && now != soldier;
        if (another)
            soldier = now;
        dead = noHealth || (last && !another);
        return dead || last;
    }
};

enum class Last : int { kNothing, kAim, kRight, kLeft, kGun };
struct Sum {
    Kind kind = Kind::kScene;
    int number = 0;  // of all this run
    int nth = 0;     // ... of this kind
    uint64_t awayMs = 0;
    int aimMs = -1, rightMs = -1, leftMs = -1, gunMs = -1;  // from picture 0; -1 not
    int aimAt = -1, rightAt = -1, leftAt = -1, gunAt = -1;  // the picture it was first right in
    int gunDrawnAt = -1, gunDrawnMs = -1;                   // the game's first draw of the gun
    int picture = -1;  // everything right in both eyes from this one on; -1 not
    int late = 0;      // the pictures it was late by: a gun's from its own first draw
    int wrongEye = 0;  // pictures with a draw told the other eye's place
    bool gunDue = false;
    bool given = false, taken = false;  // his guns changed meanwhile
    bool headset = false, tracked[2] = {};
    Last last = Last::kNothing;
    enum class End : int { kRight, kLong, kAgain } end = End::kRight;
    uint64_t endMs = 0;
    Kind next = Kind::kScene;  // ... kAgain: what took play again
};

constexpr uint64_t kOneMs = 350;    // two not-plays this close are one
constexpr uint64_t kLongMs = 10000;  // looked at no longer
constexpr int kLatePictures = 2;

class Watch {
public:
    // Whether the next picture's draws are to be noted: play taken away, or just back.
    bool Looking() const { return away_ || open_; }
    uint64_t BackAt() const { return backAt_; }  // when play last came back; 0 while it's away and before the first time
    int Life() const { return life_; }           // pictures since this soldier's first; -1 none now
    // True: out has a hand-over to say.
    bool Step(const Now& n, Sum& out) {
        bool said = false;
        const bool newSoldier = n.soldier && n.soldier != soldier_;
        life_ = !n.soldier ? -1 : newSoldier || life_ < 0 ? 0 : life_ + 1;
        if (n.Away() || newSoldier || !n.soldier) {
            if (open_ && (!newSoldier || n.Away())) {
                if (n.ms - from_ >= kOneMs && !Quick()) {
                    Finish(n, Sum::End::kAgain, out);
                    out.next = KindOf(Seen(n, newSoldier));
                    said = true;
                }
                open_ = false;
            }
            if (!away_) {
                // (Under kOneMs of play since the last: one with it, what took it both times told by the worst.)
                if (!backAt_ || n.ms - backAt_ >= kOneMs)
                    seen_ = Bits{}, awayFrom_ = n.ms;
                away_ = true;
            }
            seen_.Add(Seen(n, newSoldier));
        }
        if (n.soldier)
            soldier_ = n.soldier;
        if (newSoldier)
            given_ = taken_ = false;  // (another life's guns)
        else if (n.guns && guns_ && n.guns != guns_ && (away_ || open_))
            given_ = given_ || n.gunCount >= gunCount_, taken_ = taken_ || n.gunCount < gunCount_;
        const bool changed = n.guns && guns_ && n.guns != guns_ && !away_ && !open_;
        const int countWas = gunCount_;
        if (n.guns)
            guns_ = n.guns, gunCount_ = n.gunCount;
        if (n.Away() || !n.soldier) {
            backAt_ = 0;
            ladder_ = n.ladder;
            return said;
        }
        // Play. Its first picture is this one, or (a ladder let go of, another gun in the slots) the one this began in.
        if (away_ || (ladder_ && !n.ladder && !open_) || (changed && !n.ladder)) {
            if (!away_) {
                seen_ = Bits{};
                seen_.ladder = ladder_ && !n.ladder;
                seen_.given = changed && n.gunCount >= countWas;
                seen_.taken = changed && n.gunCount < countWas;
                awayFrom_ = n.ms;
            }
            Open(n);
        }
        ladder_ = n.ladder;
        if (!open_)
            return said;
        Look(n);
        if (Whole(n)) {
            Finish(n, Sum::End::kRight, out);
            open_ = false;
            return true;
        }
        if (n.ms - from_ >= kLongMs) {
            Finish(n, Sum::End::kLong, out);
            open_ = false;
            return true;
        }
        return said;
    }

private:
    struct Bits {
        bool scene = false, unturned = false, turn = false, fight = false, seat = false, ladder = false, prompt = false, dead = false, soldier = false, given = false,
             taken = false;
        void Add(const Bits& b) {
            scene |= b.scene, unturned |= b.unturned, turn |= b.turn, fight |= b.fight, seat |= b.seat, ladder |= b.ladder, prompt |= b.prompt, dead |= b.dead;
            soldier |= b.soldier, given |= b.given, taken |= b.taken;
        }
    };
    static Bits Seen(const Now& n, bool newSoldier) {
        Bits b;
        b.scene = n.scene, b.unturned = n.unturned, b.turn = n.turn, b.fight = n.fight, b.seat = n.seat, b.prompt = n.prompt && n.scene, b.dead = n.dead;
        b.soldier = newSoldier;
        return b;
    }
    Kind KindOf(const Bits& b) const {
        return b.soldier    ? (total_ == 0 ? Kind::kFirst : b.dead ? Kind::kDeath : Kind::kLoad)
               : b.seat     ? Kind::kSeat
               : b.fight    ? Kind::kFight
               : b.scene    ? (b.prompt ? Kind::kPrompt : Kind::kScene)
               : b.turn     ? Kind::kTurn
               : b.unturned ? Kind::kUnturned
               : b.ladder   ? Kind::kLadder
               : b.taken    ? Kind::kTaken
               : b.given    ? Kind::kGiven
                            : Kind::kUnturned;
    }
    void Open(const Now& n) {
        away_ = false;
        open_ = true;
        backAt_ = from_ = n.ms ? n.ms : 1;
        picture_ = -1;
        sum_ = Sum{};
        sum_.awayMs = n.ms - awayFrom_;
    }
    // One picture of play: picture_ counts them, the first is 0.
    void Look(const Now& n) {
        ++picture_;
        const int ms = static_cast<int>(n.ms - from_), both = n.bothEyes ? 3 : 0;
        const auto right = [&](uint8_t eyes) { return n.bothEyes ? (eyes & 3) == both : eyes != 0; };
        const Drawn& d = n.drawn;
        sum_.wrongEye += d.wrong != 0;
        const auto note = [&](bool is, int& at, int& after) {
            if (!is)
                at = after = -1;  // (it must stay: one torn picture and it's late again)
            else if (at < 0)
                at = picture_, after = ms;
        };
        // (The look written as this picture is handed over is seen from the next one on.)
        if (n.aim && sum_.aimAt < 0)
            sum_.aimAt = picture_ + 1, sum_.aimMs = ms;
        else if (!n.aim)
            sum_.aimAt = sum_.aimMs = -1;
        note(right(d.right) && !d.wrong, sum_.rightAt, sum_.rightMs);
        note(right(d.left) && !d.wrong, sum_.leftAt, sum_.leftMs);
        note((right(d.gun) || d.away) && !d.wrong, sum_.gunAt, sum_.gunMs);
        if (d.gameGun && sum_.gunDrawnAt < 0)
            sum_.gunDrawnAt = picture_, sum_.gunDrawnMs = ms;
        sum_.gunDue = n.gunKnown;
        sum_.headset = n.headset;
        sum_.tracked[0] = n.tracked[0], sum_.tracked[1] = n.tracked[1];
    }
    bool Whole(const Now& n) const {
        return sum_.aimAt >= 0 && (!Wants(0) || sum_.leftAt >= 0) && (!Wants(1) || sum_.rightAt >= 0) && (!sum_.gunDue || !n.headset || sum_.gunAt >= 0);
    }
    bool Wants(int side) const { return sum_.headset && sum_.tracked[side]; }
    // A moment of play whose hands weren't looked for long enough to be late (one or two pictures between two scenes): nothing to say of it.
    bool Quick() const { return picture_ < kLatePictures; }
    void Finish(const Now& n, Sum::End end, Sum& out) {
        out = sum_;
        out.given = given_, out.taken = taken_;
        given_ = taken_ = false;
        out.kind = KindOf(seen_);
        out.end = end;
        out.endMs = n.ms - from_;
        out.number = ++total_;
        out.nth = ++nth_[static_cast<int>(out.kind)];
        struct Part {
            Last what;
            bool wanted;
            int at, ms;
        } parts[] = {{Last::kAim, true, sum_.aimAt, sum_.aimMs},
                     {Last::kLeft, Wants(0), sum_.leftAt, sum_.leftMs},
                     {Last::kRight, Wants(1), sum_.rightAt, sum_.rightMs},
                     {Last::kGun, sum_.gunDue && sum_.headset, sum_.gunAt, sum_.gunMs}};
        out.picture = 0;
        for (const Part& p : parts) {
            if (!p.wanted)
                continue;
            if (p.at < 0) {
                out.picture = -1;
                out.last = p.what;
                break;
            }
            if (p.at > out.picture || out.last == Last::kNothing)
                out.picture = p.at, out.last = p.what;
        }
        // Late: from the picture play came back in; the gun's hands from the gun's own first draw, which is the game's to give. (What isn't there at the
        // end counts from the last picture looked at.)
        const auto lateBy = [&](const Part& p) {
            const int at = p.at >= 0 ? p.at : picture_ + 1;
            if (p.what != Last::kGun)
                return at;
            return sum_.gunDrawnAt < 0 ? 0 : at - sum_.gunDrawnAt;
        };
        out.late = 0;
        // (A gun drawn late by the game, the hands on it one picture after, the hands' own places waiting for nothing: only the parts' own delays count. The
        // hands that come WITH a gun given late, there being none to draw before it, are its delay too.)
        for (const Part& p : parts) {
            if (!p.wanted)
                continue;
            int by = lateBy(p);
            if ((p.what == Last::kLeft || p.what == Last::kRight) && sum_.gunDue && sum_.gunDrawnAt > 0 && p.at >= sum_.gunDrawnAt)
                by = p.at - sum_.gunDrawnAt;
            if (by > out.late)
                out.late = by;
        }
    }

    bool away_ = false, open_ = false, ladder_ = false, given_ = false, taken_ = false;
    uint64_t awayFrom_ = 0, from_ = 0, backAt_ = 0;
    unsigned soldier_ = 0;
    uint32_t guns_ = 0;
    int gunCount_ = 0, picture_ = -1, life_ = -1, total_ = 0, nth_[static_cast<int>(Kind::kKinds)] = {};
    Bits seen_;
    Sum sum_;
};

// "the 3rd".
inline const char* Ending(int n) {
    const int two = n % 100, one = n % 10;
    return two >= 11 && two <= 13 ? "th" : one == 1 ? "st" : one == 2 ? "nd" : one == 3 ? "rd" : "th";
}
// The line. why: why the look isn't walked to, "" where it is (aimback.h).
inline void Say(const Sum& s, const char* why, char* out, size_t size) {
    const auto part = [&](char* to, size_t room, const char* what, int side, int ms) {
        if (!s.headset)
            snprintf(to, room, "the %s not looked at (nobody in the headset)", what);
        else if (!s.tracked[side])
            snprintf(to, room, "the %s not looked at (its controller not tracked)", what);
        else if (ms < 0)
            snprintf(to, room, "the %s NOT", what);
        else
            snprintf(to, room, "the %s after %d ms", what, ms);
    };
    char aim[48], right[96], left[96], eyes[96], last[260], gun[120] = "";
    if (s.aimMs < 0)
        snprintf(aim, sizeof(aim), "the aim NOT");
    else
        snprintf(aim, sizeof(aim), "the aim after %d ms", s.aimMs);
    part(right, sizeof(right), "right hand", 1, s.rightMs);
    part(left, sizeof(left), "left", 0, s.leftMs);
    if (s.picture >= 0)
        snprintf(eyes, sizeof(eyes), s.headset ? "both eyes right from picture %d" : "the aim seen from picture %d", s.picture);
    else
        snprintf(eyes, sizeof(eyes), "not all right in both eyes");
    if (s.gunDue && s.gunDrawnAt < 0)
        snprintf(gun, sizeof(gun), " (the game drew no gun of his)");
    else if (s.gunDue && s.gunDrawnAt > 0)
        snprintf(gun, sizeof(gun), " (the game drew his gun first %d ms on, in picture %d)", s.gunDrawnMs, s.gunDrawnAt);
    if (s.end == Sum::End::kAgain)
        snprintf(last, sizeof(last), "%s again after %llu ms, before the rest", Say(s.next), static_cast<unsigned long long>(s.endMs));
    else if (s.last == Last::kAim && s.aimMs < 0)
        snprintf(last, sizeof(last), "the aim still not back after %.0f s%s%s", s.endMs / 1000.0, why && *why ? ": " : "", why ? why : "");
    else if (s.last == Last::kAim)
        snprintf(last, sizeof(last), "the aim the last to come%s%s", s.aimMs > 100 && why && *why ? ": " : "", s.aimMs > 100 && why ? why : "");
    else if (s.last == Last::kGun)
        snprintf(last, sizeof(last), s.picture < 0 ? "the gun not in the hands after %.0f s" : "the gun the last to come", s.endMs / 1000.0);
    else if (s.last == Last::kLeft)
        snprintf(last, sizeof(last), s.picture < 0 ? "the left hand not back after %.0f s" : "the left hand the last to come", s.endMs / 1000.0);
    else if (s.last == Last::kRight)
        snprintf(last, sizeof(last), s.picture < 0 ? "the right hand not back after %.0f s" : "the right hand the last to come", s.endMs / 1000.0);
    else
        snprintf(last, sizeof(last), "nothing to wait for");
    char wrong[64] = "";
    if (s.wrongEye)
        snprintf(wrong, sizeof(wrong), "; %d picture%s with a draw at the other eye's place", s.wrongEye, s.wrongEye == 1 ? "" : "s");
    snprintf(out, size, "Back in play: %s (%d%s this run): %s, %s, %s, %s; %s%s%s; %d picture%s late; play was away %.1f s%s", Say(s.kind), s.nth, Ending(s.nth), aim, right, left,
             eyes, last, gun, wrong, s.late, s.late == 1 ? "" : "s", s.awayMs / 1000.0, s.given ? ", a gun given" : s.taken ? ", a gun taken" : "");
}

// Every ten of them.
struct Tally {
    int count = 0, kinds[static_cast<int>(Kind::kKinds)] = {}, late = 0, worst = 0, again = 0, last[5] = {};
    Kind worstKind = Kind::kScene;
    bool Add(const Sum& s) {
        ++count;
        ++kinds[static_cast<int>(s.kind)];
        if (s.end == Sum::End::kAgain) {
            ++again;
        } else {
            late += s.late > kLatePictures;
            ++last[static_cast<int>(s.last)];
            if (s.late > worst)
                worst = s.late, worstKind = s.kind;
        }
        return count % 10 == 0;
    }
};
inline void Say(const Tally& t, const char* reasons, char* out, size_t size) {
    char kinds[320] = "";
    for (int k = 0, n = 0; k < static_cast<int>(Kind::kKinds); ++k)
        if (t.kinds[k])
            n += snprintf(kinds + n, sizeof(kinds) - n, "%s%d %s", n ? ", " : "", t.kinds[k], Say(static_cast<Kind>(k)));
    char worst[80] = "none late";
    if (t.worst)
        snprintf(worst, sizeof(worst), "the worst %d picture%s (%s)", t.worst, t.worst == 1 ? "" : "s", Say(t.worstKind));
    snprintf(out, size, "Back in play: %d times this run (%s): %d over %d pictures late, %s, %d cut off by the next; the last to come: the aim %d, the right hand %d, the left %d, the gun %d%s%s",
             t.count, kinds, t.late, kLatePictures, worst, t.again, t.last[1], t.last[2], t.last[3], t.last[4], reasons && *reasons ? "; the look not walked to: " : "",
             reasons ? reasons : "");
}

// ---- Play's first pictures flat ----
// The game draws his arms and his gun from one camera for both eyes. In a scene the mod turns that view with the head and moves it to each eye; in play the hands are
// the mod's own. Between the two, a picture or two of the game's own with its view as it made it: at the same spot in both eyes, no depth, some 5 degrees off
// where they stood in the picture before (three films of 2026-12-22). Left out, his first person whole, till the mod's hands are there.
// Only in a picture from the player's own camera (skin.cpp PlayersPicture), so never in a scene that goes on without the head's turn, nor with a key awaited. A cut
// of one picture inside a scene is from that camera too: no draw of it says so, and his arms are gone for that one picture.
constexpr uint32_t kFlat = 2;
// turned: the last picture his views were turned in, this: the one being drawn (each its serial + 1; 0 none).
inline bool Flat(bool on, uint32_t turned, uint32_t now) {
    return on && turned && now - turned >= 1u && now - turned <= kFlat;
}

}  // namespace sceneends
