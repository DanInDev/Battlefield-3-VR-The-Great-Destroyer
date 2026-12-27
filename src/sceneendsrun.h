#pragma once
// weapon.txt "sceneends" in the game: what skin.cpp, hands.cpp, input.cpp and xr_runtime.cpp call of src/sceneends.h (which says what it's for), its word, its
// notes of a picture's draws and its log lines. Every call in a draw is a flag's read, or a few numbers under a lock of its own while a hand-over is watched.

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <windows.h>

#include "aimback.h"
#include "handviewrun.h"
#include "log.h"
#include "sceneends.h"

namespace sceneendsrun {

// ---- The word ----
inline std::atomic<bool> g_on{sceneends::kOnByDefault};
inline std::atomic<uint32_t> g_own{0};  // the words with a line of their own, a bit each
inline bool On() { return g_on.load(std::memory_order_relaxed); }
// What that word is with no line of its own.
inline bool Default(sceneends::Word w) { return On() && !(g_own.load(std::memory_order_relaxed) & (1u << w)); }
// From the whole of weapon.txt, before any other word is read from it (skin.cpp's ReadWeaponSelection; null: no file).
inline void ReadWords(char* text) {
    const sceneends::Words w = sceneends::ReadWords(text);
    uint32_t own = 0;
    for (int k = 0; k < sceneends::kWords; ++k)
        own |= w.own[k] ? 1u << k : 0u;
    static int s_said = -1;
    g_on.store(w.on, std::memory_order_relaxed);
    g_own.store(own, std::memory_order_relaxed);
    const int say = static_cast<int>(own) * 2 + (w.on ? 1 : 0);
    if (s_said == say)
        return;
    s_said = say;
    char words[200] = "";
    for (int k = 0, n = 0; k < sceneends::kWords; ++k)
        n += snprintf(words + n, sizeof(words) - n, "%s%s %s", k ? ", " : "", sceneends::kWordNames[k],
                      w.own[k] ? "by its own line" : w.on && (k != sceneends::kFirstHold || sceneends::kFirstHoldToo) ? "on" : "off");
    Log(w.on ? "Scene ends: your own hands, gun and aim in the first picture after every scripted moment (weapon.txt sceneends 1, the default: sceneends.h): %s"
             : "Scene ends: as before (weapon.txt sceneends 0): %s",
        words);
}

// ---- Whose a picture's arms and gun are (skin.cpp SceneHasArms) ----
inline std::atomic<uint32_t> g_wholeFor{0};  // the picture whose arms and gun go as the game sends them (its serial + 1; 0 none)
inline bool Whole(uint32_t serial) { return g_wholeFor.load(std::memory_order_relaxed) == serial + 1u; }
// The gun's own draw as last noted (skin.cpp NoteSceneGun): its indices and where they start.
inline std::atomic<uint64_t> g_gunKey{0};
inline void NoteGunKey(uint32_t count, uint32_t start) { g_gunKey.store(static_cast<uint64_t>(count) << 32 | start, std::memory_order_relaxed); }

// ---- One picture of play ----
// The picture handed over last was play's, the first after a scene's, with no turn of the look and no fight held: with the picture being handed over play's
// too (its cameras' own count, camera::TurnedSoFar) the scene is over by two pictures, as the bare hands' gate tells it a few calls later (aimrules.h
// CalmStep's snap). Asked by the empty hands, made before it: one picture sooner. (Only the hands drawn: what holds a gun, the grasp, stays frozen by its own
// flag as ever. A cut of one picture inside a scene must not let go of one.)
inline std::atomic<bool> g_unturned{false};  // the picture just ended was drawn without the head's turn: no camera of the mod's in it (xr_runtime.cpp)
inline std::atomic<int> g_playPictures{1000};
inline std::atomic<int> g_was{static_cast<int>(sceneends::Was::kPlay)};
inline void NotePicture(bool scene, bool held) {
    const int n = g_playPictures.load(std::memory_order_relaxed);
    g_playPictures.store(scene || held ? 0 : n < 1000 ? n + 1 : n, std::memory_order_relaxed);
    g_was.store(static_cast<int>(sceneends::WasOf(scene, held)), std::memory_order_relaxed);
}
inline bool OnePicture() { return On() && g_playPictures.load(std::memory_order_relaxed) == 1; }

// Play's very first picture (sceneends.h FirstOfPlay), being handed over: scene, a scene's evidence in it; held, a turn, a fight or a key. Asked by the empty hands
// (hands.cpp EmptyHandsRead) and the bare arms' gate (xr_runtime.cpp), before NotePicture has this picture. A picture that turns out the scene's again, in the
// first four after it, is whole the scene's own (skin.cpp SceneHasArms), whichever way hands came for it.
inline std::atomic<bool> g_early{false};         // the empty hands of the picture to come are FirstOfPlay's
inline std::atomic<bool> g_earlyEmpty{false};    // ... not yet the mod's hands in play, for the scene's own arms to be held by (NoteScriptedRun)
inline std::atomic<uint32_t> g_earlyFrom{0};     // the picture after play's first (its serial + 1): the first hands can be made for
inline bool FirstOfPlay(bool scene, bool held) {
    return sceneends::FirstOfPlay(On(), static_cast<sceneends::Was>(g_was.load(std::memory_order_relaxed)), scene, held);
}
inline void NoteEarly() {
    g_early.store(true, std::memory_order_relaxed);
    g_earlyEmpty.store(true, std::memory_order_relaxed);
}
// NoteHandOver, once NotePicture has the picture (next: the serial of the one to come).
inline void NoteCutBack(uint32_t next) {
    if (g_early.exchange(false, std::memory_order_relaxed) || OnePicture())
        g_earlyFrom.store(next + 1u, std::memory_order_relaxed);
}
inline bool InCutBack(uint32_t serial) { return sceneends::InCutBack(g_earlyFrom.load(std::memory_order_relaxed), serial + 1u); }
// A picture's word, the same for every draw of it: what the first draw that asks finds. (Any thread: the first to say it wins.)
struct Latch {
    std::atomic<uint64_t> word{0};
    template <typename Ask>
    bool Of(uint32_t serial, Ask ask) {
        const uint64_t picture = (static_cast<uint64_t>(serial) + 1u) << 1;
        uint64_t was = word.load(std::memory_order_relaxed);
        if ((was & ~1ull) != picture) {
            const uint64_t mine = picture | (ask() ? 1u : 0u);
            if (word.compare_exchange_strong(was, mine, std::memory_order_relaxed))
                was = mine;
        }
        return (was & 1u) != 0;
    }
};
inline Latch g_players;  // this picture is from the player's own camera (skin.cpp PlayersPicture)

// ---- A fight over (input.cpp QteFightHolds) ----
inline std::atomic<bool> g_fightOver{false};
// Once a picture, before the hands' gate is asked (skin.cpp NoteScriptedRun).
inline void StepFight(const sceneends::FightIn& in) {
    static sceneends::Fight s_fight;  // (every picture, the word off too: a fight that ended leaves nothing for the next)
    const bool over = sceneends::FightOver(s_fight, in) && On();
    if (over && !g_fightOver.load(std::memory_order_relaxed))
        Log("Hands: the fight's camera gone %d pictures and his gun drawn in each, no key awaited: your own hands again, the 6 s after its last prompt not waited for (sceneends 1)",
            sceneends::kFightCalm);
    g_fightOver.store(over, std::memory_order_relaxed);
}

// Which grips are the fight's (input.cpp QteOwnStep, each frame): live, its run; prompt, one of it up now. With the word off both till the run ends, as before.
inline void StepGrips(bool live, bool prompt, const bool read[2], const float squeeze[2], float letGo, bool owns[2]) {
    static sceneends::FightGrips s_grips;
    const bool holds = live && (prompt || !g_fightOver.load(std::memory_order_relaxed));
    sceneends::GripsStep(s_grips, holds, read, squeeze, letGo);
    for (int h = 0; h < 2; ++h)
        owns[h] = On() ? s_grips.kept[h] : live;
}

// ---- Play back: the watch (its line always on) ----
inline std::atomic<bool> g_aim{false};  // the look written this frame (aim.cpp Update; not the mouse's steering, nor a scripted moment)
inline std::atomic<int> g_why{0};       // why it wasn't walked to (aimback::Why; aim.cpp BackStep), 0 it was
inline std::atomic<bool> g_looking{true};      // each draw of his noted
inline std::atomic<uint64_t> g_backAt{0};      // when play last came back (GetTickCount64); 0 while it's away
inline std::atomic<int> g_life{-1};            // pictures since this soldier's first (sceneends.h Watch::Life)
inline std::atomic<bool> g_gunKnown{false};    // the gun in the game's hands is one the mod's hold (hands.cpp EmptyHandsRead)
inline std::mutex g_mutex;                     // the one below
inline sceneends::Drawn g_drawn;

// hands.cpp's EmptyHandsRead, once a frame: known, the gun in the game's hands is one the mod's hands hold; first, play came back with this very picture.
inline bool GunDue(bool known, int gunFramesAgo, bool first = false) {
    g_gunKnown.store(known, std::memory_order_relaxed);
    sceneends::GunDueIn in;
    in.on = On();
    in.now = GetTickCount64();
    in.backAt = first ? in.now : g_backAt.load(std::memory_order_relaxed);
    in.known = known;
    in.gunFramesAgo = gunFramesAgo;
    return sceneends::GunDue(in);
}

// The same for the knife a new soldier has up (sceneends.h KnifeDue).
inline bool KnifeDue(bool knife, int gunFramesAgo, int knifeFramesAgo) {
    return sceneends::KnifeDue({On(), knife, g_life.load(std::memory_order_relaxed), gunFramesAgo, knifeFramesAgo});
}

// A gun waits its one picture by this word (sceneends.h JustBack; skin.cpp HandsWaitOn).
inline bool JustBack() { return sceneends::JustBack(GetTickCount64(), g_backAt.load(std::memory_order_relaxed)); }

inline bool Looking() { return g_looking.load(std::memory_order_relaxed); }
// A draw of the arms' or a gun's as the mod is drawing it (told: the eye it was placed for, -1 none told).
struct Placed {
    bool any = false, gun = false, left = false, right = false, held = false, away = false;
    int told = -1;
};
inline void NoteDraw(const Placed& p) {
    const int pictures = handviewrun::Pictures(), eye = handview::EyeNow(pictures);
    if (pictures >= 0 && eye < 0)
        return;
    const uint8_t bit = static_cast<uint8_t>(eye < 0 ? 3 : 1 << eye);
    std::lock_guard lock(g_mutex);
    if (p.gun) {
        g_drawn.gun |= p.held ? bit : 0;
        g_drawn.away = g_drawn.away || p.away;
    } else {
        g_drawn.left |= p.left ? bit : 0;
        g_drawn.right |= p.right ? bit : 0;
        g_drawn.away = g_drawn.away || p.away;
    }
    if (eye >= 0 && p.told >= 0 && p.told != eye)
        g_drawn.wrong |= bit;
}

// Once a picture, everything of its hand-over known (skin.cpp NoteHandOver).
inline void Step(sceneends::Now& n) {
    static sceneends::Watch s_watch;
    static sceneends::Tally s_tally;
    constexpr int kWhys = static_cast<int>(aimback::Why::kNoAngles) + 1;
    static int s_whys[kWhys] = {}, s_why = 0;  // why the look wasn't walked to: how often a hand-over's aim came late by it; the last one's
    {
        std::lock_guard lock(g_mutex);
        const bool gameGun = n.drawn.gameGun;
        n.drawn = g_drawn;
        n.drawn.gameGun = gameGun;
        g_drawn = sceneends::Drawn{};
    }
    n.bothEyes = handviewrun::Pictures() >= 0;
    n.aim = g_aim.exchange(false, std::memory_order_relaxed);
    n.gunKnown = g_gunKnown.load(std::memory_order_relaxed);
    if (const int why = g_why.load(std::memory_order_relaxed); s_watch.Looking() && !n.Away() && why)
        s_why = why;
    sceneends::Sum sum;
    const bool say = s_watch.Step(n, sum);
    if (n.Away())
        s_why = 0;
    g_looking.store(s_watch.Looking(), std::memory_order_relaxed);
    g_backAt.store(s_watch.BackAt(), std::memory_order_relaxed);
    g_life.store(s_watch.Life(), std::memory_order_relaxed);
    if (!say)
        return;
    const bool byWhy = s_why > 0 && s_why < kWhys && (sum.aimMs < 0 || sum.aimMs > 100);
    if (byWhy)
        ++s_whys[s_why];
    char text[900];
    sceneends::Say(sum, byWhy ? aimback::Say(static_cast<aimback::Why>(s_why)) : "", text, sizeof(text));
    s_why = 0;
    Log("%s", text);
    if (!s_tally.Add(sum))
        return;
    char reasons[400] = "";
    for (int k = 1, at = 0; k < kWhys && at < static_cast<int>(sizeof(reasons)) - 1; ++k)
        if (s_whys[k])
            at += snprintf(reasons + at, sizeof(reasons) - at, "%s%s %d", at ? ", " : "", aimback::Say(static_cast<aimback::Why>(k)), s_whys[k]);
    sceneends::Say(s_tally, reasons, text, sizeof(text));
    Log("%s", text);
}

// Play's first pictures flat (sceneends.h Flat): the last picture skin.cpp's LockBody turned a view of his own body in (its serial + 1).
inline std::atomic<uint32_t> g_bodyTurned{0};
inline void NoteBodyTurned(uint32_t serial) {
    g_bodyTurned.store(serial + 1u, std::memory_order_relaxed);
}
inline bool Flat(uint32_t serial) {
    return sceneends::Flat(On(), g_bodyTurned.load(std::memory_order_relaxed), serial + 1u);
}

}  // namespace sceneendsrun
