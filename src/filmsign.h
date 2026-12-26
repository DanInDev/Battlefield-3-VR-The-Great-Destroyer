#pragma once

// A film told by the game's own word (2026-12-21; docs\research\films.md section 3b), for weapon.txt "filmscreen 1". filmwatch.h tells one by the count
// of pictures alone, 0.3 s after both the film and the player's soldier are there: the first 2 s of a level's film (no soldier yet) and the epilogue at
// the end of the last mission (perhaps none any more) went to the eyes in halves.
//
// The game's word: every full-window film of the campaign (PlayVideoEntityData) goes through its interface's one object, whose message handler says
// "plays" (+0x50), "may be skipped" (+0x52, the level's AllowSkip) and whose update clears it as the film is let go of (+0x50 0, +0x53 "stop asked" 0,
// +0x52 back to 1). Its own skip (the interface's Activate or Menu let go) looks at the same two. Televisions in a level, the drone's and the pod's
// pictures and the menus' pages are other classes (a texture, a widget) and never touch it.
//
// The word is the game's update thread's, the picture the render thread's, a frame or two behind. So neither alone: a film's frame is one the word (or
// the old count) stands for AND that put one picture onto the window. It starts at the first such frame; two pictures (the level's eyes) end it in the
// very frame, so no eye of the level is ever on the screen and no film in halves; the film's last frames after the word has gone (kTailMs) stay its own.
// The word saying nothing where the count is sure (a film the reading of the code didn't know of): the count's film as before, said in the log.
// The word not to be had (a build not known, its code not as read, "filmscreen 0"): filmwatch.h's rule, to the frame.
//
// The first level's film after a launch begins in the flat view (theater), before the soldier who switches the mod to per-eye play: there (In::flat) the
// word alone tells it, the window being one picture whatever is in it, and it stays on over the switch while the eyes' views aren't in force yet
// (In::between), so its screen is one and the same from its first picture to its last. The menus' own film (the main menu's idle one) has no word and no
// soldier; reached from a mission it plays in per-eye play, in halves: one picture a frame for kMenuMs tells it. No page of the menus is drawn so: the main
// menu puts both eyes' pictures onto the window, a loading screen none (loadeye.h), and every stretch of one picture over 3 s in the logs up to 2026-12-22
// (38 in 712,668 seconds of per-eye play) was a level's film.
//
// Header only and pure: tools/filmsigntest.cpp runs it, and checks the places below in both builds' images.

#include <cstddef>
#include <cstdint>

#include "filmwatch.h"

namespace filmsign {

// weapon.txt "filmscreen" with no line: the one place to turn it on for everyone.
constexpr bool kOnByDefault = false;

enum class Game { kUnknown, kNone, kPlays };

constexpr double kTailMs = 500.0;      // one picture a frame this long after the game's word: still the film's last frames
constexpr double kFlatTailMs = 150.0;  // the same in the flat view, where no count tells a late picture from the next thing: a few frames
constexpr double kMenuMs = 1000.0;     // one picture a frame this long with neither word nor soldier: the menus' own film
constexpr double kSameFilmMs = 1000.0;  // back within this: the same film (or the next on its heels), its screen where it was

struct State {
    filmwatch::State count;  // filmwatch.h's own rule, kept beside
    filmwatch::State menu;   // the same with no soldier and the word none: the menus' own film
    bool byMenu = false;     // the one on was told by that
    bool standing = false;   // one picture a frame ever since the word ended a film: that film's last left standing, not the menus' own
    bool flat = false;       // the one on began in the flat view, the eyes' views not in force yet
    bool byGame = false;     // the one on was told by the game's word (else by the count)
    bool resumed = false;    // (as one starts) within kSameFilmMs of the last one's end
    double saidAt = -1.0;    // the game's last "plays"
    double endedAt = -1.0;
};

struct In {
    bool counting = false;  // the count of pictures means something (per-eye stereo, the right eye drawn at the left, no pod's screen)
    bool soldier = false;   // the player's soldier is there (the count alone needs him: never in the menus)
    Game game = Game::kUnknown;
    int pictures = 0;
    double ms = 0.0;
    bool flat = false;     // the flat view (theater): the window is one picture whatever is in it, no count of it
    bool between = false;  // per-eye play asked for, the eyes' views not in force yet (counting false for that alone)
};

// One frame at Present, before it is handed over; film: what the rest goes by (filmwatch::State: on, since, frames).
inline filmwatch::Change Step(State& s, filmwatch::State& film, const In& in, filmwatch::Why* why = nullptr) {
    using filmwatch::Change;
    using filmwatch::Why;
    if (why)
        *why = Why::kNone;
    Why countWhy = Why::kNone;
    filmwatch::Step(s.count, in.counting && in.soldier, in.pictures, in.ms, &countWhy);
    const auto end = [&](Why w) {
        film.on = false;
        s.byGame = s.byMenu = s.flat = false;
        s.standing = w == Why::kGameSaysOver;
        s.endedAt = in.ms;
        if (why)
            *why = w;
        return Change::kEnded;
    };
    if (in.game == Game::kUnknown) {
        const bool was = film.on;
        s.saidAt = -1.0;
        s.byGame = s.byMenu = s.flat = false;
        s.resumed = false;
        s.menu = {};
        film = s.count;
        if (was == film.on)
            return Change::kNone;
        if (film.on)
            return Change::kStarted;
        return end(countWhy != Why::kNone ? countWhy : Why::kNotCounting);
    }
    if (in.game == Game::kPlays)
        s.saidAt = in.ms;
    const bool said = in.game == Game::kPlays;
    filmwatch::Step(s.menu, in.counting && !in.soldier && !said, in.pictures, in.ms);
    if (in.counting && in.pictures != 1)
        s.standing = false;
    const auto start = [&](const filmwatch::State* by) {
        s.byGame = said;
        s.resumed = s.endedAt >= 0.0 && in.ms - s.endedAt < kSameFilmMs;
        film = {};
        film.on = true;
        film.since = by ? by->since : in.ms;
        film.frames = by ? by->frames : 1;
        film.lastOne = in.ms;
        return Change::kStarted;
    };
    if (in.flat) {
        if (!film.on) {
            s.flat = said;
            return said ? start(nullptr) : Change::kNone;
        }
        if (!said && !(s.saidAt >= 0.0 && in.ms - s.saidAt <= kFlatTailMs))
            return end(Why::kGameSaysOver);
        s.flat = true;
        ++film.frames;
        film.lastOne = in.ms;
        return Change::kNone;
    }
    if (!in.counting) {
        if (film.on && s.flat && in.between && said) {
            film.lastOne = in.ms;  // (the switch to per-eye play in mid-film: the window still one picture, the film)
            return Change::kNone;
        }
        return film.on ? end(Why::kNotCounting) : Change::kNone;
    }
    if (!film.on) {
        const bool menus = s.menu.on && !s.standing && in.ms - s.menu.since >= kMenuMs;
        if (in.pictures != 1 || !(said || s.count.on || menus))
            return Change::kNone;
        s.byMenu = !said && !s.count.on;
        return start(s.count.on ? &s.count : s.byMenu ? &s.menu : nullptr);
    }
    if (in.pictures >= 2)
        return end(Why::kTwoPictures);
    if (in.pictures == 1) {
        s.flat = false;  // (the count works now: the eyes' views are in force)
        if (!s.count.on && !(s.byMenu && s.menu.on) && !(s.saidAt >= 0.0 && in.ms - s.saidAt <= kTailMs))
            return end(Why::kGameSaysOver);
        ++film.frames;
        film.lastOne = in.ms;
        return Change::kNone;
    }
    return in.ms - film.lastOne >= filmwatch::kEndMs ? end(Why::kNoFilmFrames) : Change::kNone;
}

// ---- Where the game's word is (bf3.exe 1.6.0.0, and the 2026-12-10 update's) ----
struct Place {
    uint32_t old, now;
};
inline constexpr Place kInterface = {0x02385CE0, 0x023797F0};  // the pointer to its interface's object
constexpr uint32_t kPlays = 0x50, kMaySkip = 0x52, kStopAsked = 0x53;  // a byte each, 0 or 1 (+0x51 isn't the films')
// The code that says so, checked before the first read ("??" any byte): its places, the pointer's own address in the first (kInterfaceIn).
struct Code {
    const char* what;
    Place at;
    const char* bytes;
};
constexpr size_t kInterfaceIn = 1;
inline constexpr Code kCodes[] = {
    {"the film's skip", {0x00FF8CD0, 0x00D195A0}, "A1 ?? ?? ?? ?? 80 78 50 00 74 28 80 78 52 00 74 22 D9 E8"},
    {"a film's start", {0x0100625C, 0x00D26DAC}, "C6 47 44 01 8A 56 71 88 57 46 8B 46 40 89 47 4C"},  // (off the object's +0x0C)
    {"a film's end", {0x0100DD4C, 0x00D2E89C}, "C6 46 53 00 C6 46 50 00 C6 46 52 01"},
};
// The object's four bytes from kPlays on, as read: not those of what was read here, and it isn't believed.
inline Game Told(const uint8_t (&b)[4]) {
    if (b[0] > 1 || b[kMaySkip - kPlays] > 1 || b[kStopAsked - kPlays] > 1)
        return Game::kUnknown;
    return b[0] ? Game::kPlays : Game::kNone;
}

}  // namespace filmsign
