// A film told by the game's own word and its pictures (src/filmsign.h, as src/filmrun.cpp and src/xr_runtime.cpp run it with weapon.txt "filmscreen 1"),
// without the game. A pretend game: its word is its update thread's, its pictures come frames after; the lengths are the logs' (2026-12-02 to -17).
//   s1  Uprising's opening: the load (no picture, 30 a second), the film with its soldier 2 s in, the level: on at the film's very first picture and in
//       every one of it, off in the level's first frame; the word 0 to 14 frames ahead of the pictures (the old rule: 2.3 s late)
//   s2  the epilogue with no soldier at all: the whole film (the old rule: none of it)
//   s3  a skip: the word gone 0 to 5 frames before the film's last picture, black 1.2 s, the level: every picture of it on the screen, none of the level's
//   s4  the word late by 1 to 5 frames: only so many of the film's pictures missed
//   s5  play, the pause menu, the main menu, loads, one picture a frame for under a second, with the word "none" and no soldier: never; with
//       the word "plays" while the level's eyes are still drawn: never
//   s6  no word to be had ("filmscreen 0", a build not known): filmwatch.h's rule to the frame, over 200,000 made-up frames
//   s7  the word none but the count sure (0.3 s of one picture with the soldier): told by the count, and said to be
//   s8  one frame of the level's in mid-film: that frame to the eyes, the next back on the screen where it was; a film 5 s later its own place
//   s9  the word lost in mid-film: with the soldier it goes on by the count, without him it ends; the count out of force ends it at once
//   s10 one picture a frame left standing long after the word has gone (a menu's page): over 0.5 s after it
//   s11 200,000 made-up frames: never on in a frame of two pictures, never begun but by one, no picture on it 0.5 s past both signs, over 0.5 s after its last
//   s12 the menus' own film (no word, no soldier) after a mission: on a second in, off in the menu's first frame; with no word to be had never
//   s13 the first level's film after a launch, begun in the flat view: on at its first picture, over the switch to per-eye play in one piece, off in the
//       level's first frame; the flat view's menus and loads never; the word gone in the flat view: over within a few frames
//   s14 the right stick's click in a film (inputrules::StepClick as input.cpp's Sync gives it): quick, one skip as it's let go; held, a recenter and no skip
//   p1  the head's turn from both eyes: eyes canted 5 and 10 degrees outward, the screen straight ahead of the head all the same
//   h1  the line under the film: under it, no wider, turned with it, 10 s once a launch, only for a film that may be skipped; its picture has its words
//   b1  the object's bytes: 0 or 1 each, anything else no word
//   g1  the code that gives the word at its places in both images of the game, and its pointer there (skipped without build\bf3_mem.exe and
//       build\bf3_mem_20261210_update.exe, or their folder as the first argument)
//   g2  the film's rectangle by the game's own fitting (its numbers read from the image) and filmwatch.h's: the same for 9 window sizes
//   w1  the wiring, read from src
// Usage: filmsigntest [the images' folder], from the project's folder or a worktree. The exit code is the number of failed checks.

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <random>
#include <string>
#include <vector>

#include "../src/filmhint.h"
#include "../src/filmsign.h"
#include "../src/gamebuild.h"
#include "../src/inputrules.h"

namespace {

using filmsign::Game;
using filmwatch::Change;
using filmwatch::Why;

int g_failed = 0, g_counted = 0;

void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-4s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted;
    g_failed += !pass;
}

enum class Is { kLoad, kFilm, kBlack, kLevel, kPage };  // what the frame's picture is, by the pretend game itself

struct Frame {
    Is is;
    int pictures;
    bool soldier;
    Game word;
    double ms;  // its length
};

struct Tape {
    std::vector<Frame> frames;
    void Add(Is is, double seconds, bool soldier, Game word, double perSecond = 72.0) {
        const int pictures = is == Is::kFilm || is == Is::kPage ? 1 : is == Is::kLevel ? 2 : 0;
        for (int n = static_cast<int>(std::lround(seconds * perSecond)); n > 0; --n)
            frames.push_back({is, pictures, soldier, word, 1000.0 / perSecond});
    }
    // The word as it stands that many frames sooner (positive) or later: the update thread's against the pictures'.
    void Shift(int frames_) {
        std::vector<Game> w;
        for (const Frame& f : frames)
            w.push_back(f.word);
        const int n = static_cast<int>(w.size());
        for (int i = 0; i < n; ++i)
            frames[i].word = w[std::clamp(i + frames_, 0, n - 1)];
    }
};

struct Seen {
    int filmOn = 0, filmOff = 0;  // the film's pictures on the screen, and not
    int levelOn = 0;              // the level's on the screen: never
    int starts = 0, ends = 0, resumed = 0, byGame = 0;
    int firstMissed = 0;          // the film's pictures before the first on the screen
    Why lastWhy = Why::kNone;
    double endAfter = 0.0;        // ms from the last frame of the film to the end
};

Seen Play(const Tape& t, bool wordKnown = true) {
    filmsign::State s;
    filmwatch::State film;
    Seen r;
    double ms = 0.0, lastFilm = 0.0;
    for (const Frame& f : t.frames) {
        ms += f.ms;
        Why why = Why::kNone;
        const Change c = filmsign::Step(s, film, {true, f.soldier, wordKnown ? f.word : Game::kUnknown, f.pictures, ms}, &why);
        if (f.is == Is::kFilm)
            lastFilm = ms;
        if (c == Change::kStarted) {
            ++r.starts;
            r.resumed += s.resumed;
            r.byGame += s.byGame;
        }
        if (c == Change::kEnded) {
            ++r.ends;
            r.lastWhy = why;
            r.endAfter = ms - lastFilm;
        }
        if (f.is == Is::kFilm) {
            r.filmOn += film.on;
            r.filmOff += !film.on;
            if (!r.starts)
                ++r.firstMissed;
        }
        if (f.is == Is::kLevel)
            r.levelOn += film.on;
    }
    return r;
}

Tape Opening(int ahead) {
    Tape t;
    t.Add(Is::kLoad, 6.0, false, Game::kNone, 30.0);
    t.Add(Is::kFilm, 2.0, false, Game::kPlays);
    t.Add(Is::kFilm, 50.0, true, Game::kPlays);
    t.Add(Is::kLevel, 20.0, true, Game::kNone);
    t.Shift(ahead);
    return t;
}

void Openings() {
    int wrong = 0, most = 0;
    for (int ahead = 0; ahead <= 14; ++ahead) {
        const Seen r = Play(Opening(ahead));
        wrong += !(r.starts == 1 && r.ends == 1 && r.byGame == 1 && r.filmOff == 0 && r.levelOn == 0 && r.lastWhy == Why::kTwoPictures);
        most = std::max(most, r.filmOff);
    }
    const Seen old = Play(Opening(0), false);
    Report("s1", "Uprising's opening: every picture of the film on the screen from its first, none of the level's", wrong == 0 && old.filmOff > 140 && old.levelOn == 0,
           "%d of 15 leads wrong, at most %d pictures missed; the old rule missed %d (%.1f s)", wrong, most, old.filmOff, old.filmOff / 72.0);
}

void Epilogue() {
    Tape t;
    t.Add(Is::kLevel, 5.0, true, Game::kNone);
    t.Add(Is::kBlack, 1.0, false, Game::kNone);
    t.Add(Is::kFilm, 79.0, false, Game::kPlays);
    t.Add(Is::kBlack, 5.0, false, Game::kNone);
    const Seen r = Play(t), old = Play(t, false);
    Report("s2", "the epilogue with no soldier: the whole film", r.starts == 1 && r.ends == 1 && r.filmOff == 0 && r.lastWhy == Why::kNoFilmFrames && old.starts == 0,
           "%d pictures on, %d off, over %.0f ms after its last; the old rule: %d starts", r.filmOn, r.filmOff, r.endAfter, old.starts);
}

void Skips() {
    int wrong = 0;
    for (int ahead = 0; ahead <= 5; ++ahead)
        for (double black : {0.0, 0.2, 1.2}) {
            Tape t;
            t.Add(Is::kFilm, 1.8, true, Game::kPlays);
            t.Add(Is::kBlack, black, true, Game::kNone);
            t.Add(Is::kLevel, 5.0, true, Game::kNone);
            t.Shift(ahead);
            const Seen r = Play(t);
            wrong += !(r.starts == 1 && r.ends == 1 && r.filmOff == 0 && r.levelOn == 0);
        }
    Report("s3", "a skip: the film's last pictures still its own, the level's first to the eyes", wrong == 0, "%d of 18 wrong", wrong);
}

void Late() {
    int wrong = 0;
    for (int late = 1; late <= 5; ++late) {
        const Seen r = Play(Opening(-late));
        wrong += !(r.firstMissed == late && r.filmOff == late && r.levelOn == 0 && r.starts == 1);
    }
    Report("s4", "the word late by 1 to 5 frames: so many pictures missed, no more", wrong == 0, "%d of 5 wrong", wrong);
}

void NoFilms() {
    int starts = 0;
    for (bool soldier : {false, true}) {
        Tape t;
        t.Add(Is::kLevel, 120.0, soldier, Game::kNone);
        t.Add(Is::kLoad, 8.0, false, Game::kNone, 30.0);
        t.Add(Is::kPage, 0.9, false, Game::kNone);  // (a few frames of one picture: no soldier, no word)
        t.Add(Is::kLevel, 60.0, soldier, Game::kNone);
        t.Add(Is::kLevel, 10.0, soldier, Game::kPlays);  // (the word up, the level's eyes still drawn)
        t.Add(Is::kLoad, 8.0, false, Game::kPlays, 30.0);
        starts += Play(t).starts;
    }
    Report("s5", "play, menus, loads, one picture for 0.9 s; the word up over the level's eyes or a load: never a film", starts == 0, "%d starts", starts);
}

void OldRule() {
    std::mt19937 rng(41);
    filmsign::State s;
    filmwatch::State film, plain;
    double ms = 0.0;
    int differ = 0, starts = 0, run = 0, pictures = 2;
    bool counting = true, soldier = true;
    for (int i = 0; i < 200000; ++i) {
        if (run-- <= 0) {
            run = static_cast<int>(rng() % 90);
            pictures = static_cast<int>(rng() % 3);
            counting = rng() % 9 != 0;
            soldier = rng() % 5 != 0;
        }
        ms += 5.0 + rng() % 40;
        Why a = Why::kNone, b = Why::kNone;
        const Change x = filmsign::Step(s, film, {counting, soldier, Game::kUnknown, pictures, ms}, &a);
        const Change y = filmwatch::Step(plain, counting && soldier, pictures, ms, &b);
        starts += y == Change::kStarted;
        differ += x != y || a != b || film.on != plain.on || film.frames != plain.frames || film.since != plain.since;
    }
    Report("s6", "no word to be had: filmwatch.h's rule to the frame", differ == 0 && starts > 50, "%d of 200000 frames differ, %d films in them", differ, starts);
}

void ByCount() {
    Tape t;
    t.Add(Is::kLevel, 5.0, true, Game::kNone);
    t.Add(Is::kFilm, 30.0, true, Game::kNone);
    t.Add(Is::kLevel, 5.0, true, Game::kNone);
    const Seen r = Play(t);
    Report("s7", "the word none, the count sure: the count's film", r.starts == 1 && r.byGame == 0 && r.ends == 1 && r.levelOn == 0 && r.filmOff >= 20 && r.filmOff <= 24,
           "%d starts (%d by the word), %d pictures before it", r.starts, r.byGame, r.filmOff);
}

void Stray() {
    Tape t;
    t.Add(Is::kFilm, 5.0, true, Game::kPlays);
    t.Add(Is::kLevel, 1.0 / 72.0, true, Game::kPlays);
    t.Add(Is::kFilm, 5.0, true, Game::kPlays);
    t.Add(Is::kLevel, 5.0, true, Game::kNone);
    const Seen a = Play(t);
    t.Add(Is::kFilm, 5.0, true, Game::kPlays);
    const Seen b = Play(t);
    Report("s8", "a frame of the level's in mid-film: the eyes for it, the screen again where it was; a film 5 s later: its own place",
           a.starts == 2 && a.resumed == 1 && a.levelOn == 0 && a.filmOff == 0 && b.starts == 3 && b.resumed == 1, "%d starts, %d of them the same film; then %d and %d",
           a.starts, a.resumed, b.starts, b.resumed);
}

void WordLost() {
    int on[2] = {}, ends[2] = {};
    for (int soldier = 0; soldier < 2; ++soldier) {
        filmsign::State s;
        filmwatch::State film;
        double ms = 0.0;
        for (int i = 0; i < 400; ++i) {
            ms += 1000.0 / 72.0;
            ends[soldier] += filmsign::Step(s, film, {true, soldier != 0, i < 200 ? Game::kPlays : Game::kUnknown, 1, ms}) == Change::kEnded;
        }
        on[soldier] = film.on;
    }
    filmsign::State s;
    filmwatch::State film;
    filmsign::Step(s, film, {true, true, Game::kPlays, 1, 10.0});
    Why why = Why::kNone;
    const bool out = filmsign::Step(s, film, {false, true, Game::kPlays, 1, 20.0}, &why) == Change::kEnded && why == Why::kNotCounting && !film.on;
    Report("s9", "the word lost in mid-film: on by the count with the soldier, over without him; the count out of force: over at once",
           on[1] == 1 && ends[1] == 0 && on[0] == 0 && ends[0] == 1 && out, "with him on %d (%d ends), without %d (%d), out of force %s", on[1], ends[1], on[0], ends[0],
           out ? "over" : "NOT");
}

void Standing() {
    Tape t;
    t.Add(Is::kFilm, 5.0, false, Game::kPlays);
    t.Add(Is::kPage, 10.0, false, Game::kNone);
    const Seen r = Play(t);
    Report("s10", "one picture a frame long after the word: over 0.5 s after it, and not begun again", r.starts == 1 && r.ends == 1 && r.lastWhy == Why::kGameSaysOver && r.endAfter >= 500.0 && r.endAfter < 530.0,
           "%d ends, %.0f ms after", r.ends, r.endAfter);
}

void Random() {
    std::mt19937 rng(1221);
    filmsign::State s;
    filmwatch::State film;
    double ms = 0.0, lastSign = -1e9;
    int run = 0, pictures = 2, onTwo = 0, badStart = 0, overstayed = 0, starts = 0, wordRun = 0;
    bool counting = true, soldier = true;
    Game word = Game::kNone;
    for (int i = 0; i < 200000; ++i) {
        if (run-- <= 0) {
            run = static_cast<int>(rng() % 60);
            pictures = static_cast<int>(rng() % 4);
            counting = rng() % 12 != 0;
            soldier = rng() % 2 != 0;
        }
        if (wordRun-- <= 0) {
            wordRun = static_cast<int>(rng() % 120);
            word = rng() % 3 == 0 ? Game::kPlays : rng() % 12 == 0 ? Game::kUnknown : Game::kNone;
        }
        ms += 14.0;
        const Change c = filmsign::Step(s, film, {counting, soldier, word, pictures, ms});
        if (word == Game::kPlays || s.count.on || (s.byMenu && s.menu.on))
            lastSign = ms;
        starts += c == Change::kStarted;
        badStart += c == Change::kStarted && (pictures != 1 || !counting);
        onTwo += film.on && (pictures >= 2 || !counting);
        overstayed += film.on && ms - lastSign > (pictures == 1 ? 520.0 : 1040.0);  // (black after its last late picture: half a second more)
    }
    Report("s11", "made-up frames: never on in the level's, never begun but by one picture, never past both signs",
           onTwo == 0 && badStart == 0 && overstayed == 0 && starts > 200, "%d starts; %d on in the level's, %d badly begun, %d overstayed", starts, onTwo, badStart, overstayed);
}

void MenuFilm() {
    Tape t;
    t.Add(Is::kLevel, 30.0, true, Game::kNone);
    t.Add(Is::kLoad, 6.0, false, Game::kNone, 30.0);
    t.Add(Is::kLevel, 60.0, false, Game::kNone);  // (the main menu reached from a mission: its background drawn for both eyes)
    t.Add(Is::kFilm, 90.0, false, Game::kNone);
    t.Add(Is::kLevel, 10.0, false, Game::kNone);
    const Seen r = Play(t), old = Play(t, false);
    Report("s12", "the menus' own film after a mission: on a second in, off in the menu's first frame; no word to be had: as before",
           r.starts == 1 && r.byGame == 0 && r.ends == 1 && r.levelOn == 0 && r.firstMissed >= 70 && r.firstMissed <= 74 && r.filmOff == r.firstMissed && old.starts == 0,
           "%d starts, %d pictures before it, %d of the menu's on it; the old rule: %d starts", r.starts, r.firstMissed, r.levelOn, old.starts);
}

void FlatStart() {
    // The flat view's own frames, the switch (no count: the views not made, the window made anew), then per-eye play.
    enum { kFlatView, kSwitch, kEyes };
    struct Part { int view; int frames; int pictures; Game word; bool film; };
    int wrong = 0, falseOn = 0, tail = 0;
    for (int between : {0, 1, 12, 40})
        for (int dark : {0, 3, 16}) {
            const Part parts[] = {{kFlatView, 600, 0, Game::kNone, false}, {kFlatView, 150, 0, Game::kPlays, true}, {kSwitch, between, 0, Game::kPlays, true},
                                  {kEyes, dark, 0, Game::kPlays, true}, {kEyes, 3000, 1, Game::kPlays, true}, {kEyes, 200, 2, Game::kNone, false}};
            filmsign::State s;
            filmwatch::State film;
            double ms = 0.0;
            int starts = 0, ends = 0, off = 0, on = 0;
            for (const Part& p : parts)
                for (int i = 0; i < p.frames; ++i) {
                    ms += 1000.0 / 72.0;
                    const Change c = filmsign::Step(s, film, {p.view == kEyes, p.view == kEyes, p.word, p.pictures, ms, p.view == kFlatView, p.view == kSwitch});
                    starts += c == Change::kStarted, ends += c == Change::kEnded;
                    off += p.film && !film.on, on += !p.film && film.on;
                }
            wrong += !(starts == 1 && ends == 1 && off == 0 && on == 0);
        }
    {
        filmsign::State s;
        filmwatch::State film;
        for (int i = 0; i < 5000; ++i)  // (the menus and loads of the flat view, one picture and none; the switch with no film on; no word to be had)
            falseOn += filmsign::Step(s, film, {false, i % 3 == 0, i % 900 > 700 ? Game::kUnknown : Game::kNone, i % 2, i * 14.0, i % 1000 < 900, i % 1000 >= 900}) != Change::kNone;
        falseOn += filmsign::Step(s, film, {false, true, Game::kPlays, 1, 80000.0, false, true}) != Change::kNone;
        double ms = 90000.0;
        for (int i = 0; i < 100; ++i, ms += 14.0)
            filmsign::Step(s, film, {false, false, Game::kPlays, 0, ms, true, false});
        while (film.on && tail < 100)
            filmsign::Step(s, film, {false, false, Game::kNone, 0, ms += 14.0, true, false}), ++tail;
    }
    Report("s13", "the first level's film after a launch: one screen from the flat view into per-eye play, every picture of it; the flat view's own never",
           wrong == 0 && falseOn == 0 && tail > 1 && tail <= 12, "%d of 12 wrong, %d false, over %d frames after the word", wrong, falseOn, tail);
}

void ClickInFilm() {
    int jumps[2][2] = {}, recenters[2][2] = {};
    for (int film = 0; film < 2; ++film)
        for (int held = 0; held < 2; ++held) {
            inputrules::ClickState s;
            const unsigned long long down = 100500, up = down + (held ? 1500 : 120);
            for (unsigned long long now = 100000; now < 104000; now += 14) {
                inputrules::ClickIn in;
                in.nowMs = now;
                in.held = now >= down && now < up;
                in.cutscene = film != 0;  // (input.cpp: filmrun::Skippable)
                const inputrules::ClickOut o = inputrules::StepClick(s, in);
                jumps[film][held] += o.jump, recenters[film][held] += o.recenter;
            }
        }
    Report("s14", "the click in a film: quick, one skip; held, the recenter and no skip (without the film's rule the hold skips it)",
           jumps[1][0] == 1 && recenters[1][0] == 0 && jumps[1][1] == 0 && recenters[1][1] == 1 && jumps[0][1] == 1, "quick %d and %d, held %d and %d; as in play %d",
           jumps[1][0], recenters[1][0], jumps[1][1], recenters[1][1], jumps[0][1]);
}

void Canted() {
    float worst = 0.0f, oneEye = 0.0f;
    for (float cant : {0.0f, 5.0f, 10.0f})
        for (float head = -170.0f; head <= 170.0f; head += 10.0f)
            for (float flip : {1.0f, -1.0f}) {
                const auto turn = [](float degrees, float sign, float* q) {
                    const float half = degrees * 0.5f / 57.2957795f;
                    q[0] = q[2] = 0.0f, q[1] = sign * std::sin(half), q[3] = sign * std::cos(half);
                };
                float l[4], r[4], q[4];
                turn(head + cant, 1.0f, l), turn(head - cant, flip, r);
                filmwatch::MiddleTurn(l, r, q);
                worst = std::max(worst, std::fabs(filmwatch::Yaw(q) * 57.2957795f - head));
                oneEye = std::max(oneEye, std::fabs(std::remainder(filmwatch::Yaw(l) * 57.2957795f - head, 360.0f)));
            }
    Report("p1", "the head's yaw from both eyes, canted outward", worst < 0.05f && oneEye > 9.0f, "%.3f degrees off at most (the left eye's alone: %.1f)", worst, oneEye);
}

void Hint() {
    const float level[3] = {1.0f, 1.2f, -0.5f}, q[4] = {0.0f, std::sin(0.4f), 0.0f, std::cos(0.4f)};
    const filmwatch::Pose film = filmwatch::ScreenPose(level, q, 2.5f);
    float w = 0.0f, h = 0.0f, across = 0.0f, tall = 0.0f;
    filmwatch::ScreenSize(4800, 2400, 2.4f, w, h);
    const filmwatch::Pose p = filmhint::Place(film, h, 2.4f, across, tall);
    const float gap = (film.position[1] - h * 0.5f) - (p.position[1] + tall * 0.5f);
    const bool placed = gap > 0.02f && gap < 0.2f && across < 2.4f && p.position[0] == film.position[0] && p.position[2] == film.position[2] &&
                        std::memcmp(p.orientation, film.orientation, sizeof(p.orientation)) == 0;
    const bool when = filmhint::Shown(true, true, -1.0, 5.0) && filmhint::Shown(true, true, 0.0, 9999.0) && !filmhint::Shown(true, true, 0.0, 10000.0) &&
                      !filmhint::Shown(true, false, -1.0, 5.0) && !filmhint::Shown(false, true, -1.0, 5.0);
    const std::vector<uint32_t> px = filmhint::Paint();
    int lit = 0, edge = 0, left = filmhint::kPixelsWide, right = 0;
    for (size_t i = 0; i < px.size(); ++i)
        if ((px[i] & 0xFF) > 100) {
            const int x = static_cast<int>(i % filmhint::kPixelsWide), y = static_cast<int>(i / filmhint::kPixelsWide);
            ++lit, left = std::min(left, x), right = std::max(right, x);
            edge += x == 0 || y == 0 || x == filmhint::kPixelsWide - 1 || y == filmhint::kPixelsTall - 1;
        }
    const bool painted = px.size() == static_cast<size_t>(filmhint::kPixelsWide) * filmhint::kPixelsTall && lit > 3000 && lit < 40000 && edge == 0;
    Report("h1", "the line under the film: its place, its time, its words not cut", placed && when && painted,
           "%.2f x %.3f m, %.3f m under it; %d lit pixels from column %d to %d of %d, %d at the edge", across, tall, gap, lit, left, right, filmhint::kPixelsWide, edge);
}

void Bytes() {
    const uint8_t none[4] = {0, 0, 1, 0}, plays[4] = {1, 7, 1, 0}, fixed[4] = {1, 0, 0, 0}, stop[4] = {1, 0, 1, 1}, wild[4] = {0x20, 0, 1, 0}, wild2[4] = {1, 0, 0xCD, 0};
    Report("b1", "the object's bytes: 0 or 1, else no word",
           filmsign::Told(none) == Game::kNone && filmsign::Told(plays) == Game::kPlays && filmsign::Told(fixed) == Game::kPlays && filmsign::Told(stop) == Game::kPlays &&
               filmsign::Told(wild) == Game::kUnknown && filmsign::Told(wild2) == Game::kUnknown,
           "6 looked at");
}

std::string All(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(f), {}};
}

void Images(const char* folder) {
    const char* names[2] = {"bf3_mem.exe", "bf3_mem_20261210_update.exe"};
    std::string image[2];
    std::vector<std::string> places;
    if (folder)
        places.push_back(std::string(folder) + "/");
    places.insert(places.end(), {"build/", "../../../build/"});
    for (int i = 0; i < 2; ++i)
        for (const std::string& p : places)
            if (image[i].empty())
                image[i] = All(p + names[i]);
    if (image[0].empty() || image[1].empty()) {
        std::printf("g1   SKIP  the images of the game aren't here\ng2   SKIP  likewise\n");
        return;
    }
    int wrong = 0;
    for (int i = 0; i < 2; ++i) {
        const uint32_t pointer = i ? filmsign::kInterface.now : filmsign::kInterface.old;
        for (const filmsign::Code& c : filmsign::kCodes) {
            const uint32_t at = (i ? c.at.now : c.at.old) - gamebuild::kImageBase;
            uint8_t want[gamebuild::kMostBytes], mask[gamebuild::kMostBytes];
            const size_t n = gamebuild::ParseHex(c.bytes, want, mask, sizeof(want));
            bool same = n > 8 && at + n < image[i].size();
            for (size_t k = 0; same && k < n; ++k)
                same = (static_cast<uint8_t>(image[i][at + k]) & mask[k]) == want[k];
            if (same && &c == &filmsign::kCodes[0])
                same = std::memcmp(image[i].data() + at + filmsign::kInterfaceIn, &pointer, 4) == 0;
            if (!same)
                ++wrong, std::printf("     %s in %s isn't as read\n", c.what, names[i]);
        }
    }
    Report("g1", "the code that gives the word, in both builds, and its pointer", wrong == 0, "%d of 6 wrong", wrong);
    // The fitting (00FF8F30): 16/9 less the window's shape at or over 0: as wide as the window, the height by 9/16 of it, half the rest above; else as tall,
    // the width by 16/9 of the height, half the rest at the left.
    const auto number = [&](uint32_t va) {
        double d = 0.0;
        std::memcpy(&d, image[0].data() + va - gamebuild::kImageBase, 8);
        return d;
    };
    const double shape = number(0x02143160), tall = number(0x0207FF30) * number(0x02094A40), wide = number(0x02083B80) / number(0x0207FF30), half = number(0x0206EC08);
    int off = 0;
    const int sizes[][2] = {{4800, 2400}, {4320, 2160}, {4000, 2000}, {5120, 2560}, {1920, 1080}, {2560, 1440}, {1280, 1024}, {1600, 1200}, {3440, 1440}};
    for (const auto& z : sizes) {
        const double w = z[0], h = z[1];
        const bool wideWindow = shape - w / h < 0.0;
        const double fw = wideWindow ? h * wide : w, fh = wideWindow ? h : w * tall;
        const double fx = wideWindow ? (w - fw) * half : 0.0, fy = wideWindow ? 0.0 : (h - fh) * half;
        const filmwatch::Rect r = filmwatch::FilmRect(z[0], z[1]);
        off += std::fabs(r.x - fx) > 1.0 || std::fabs(r.y - fy) > 1.0 || std::fabs(r.width - fw) > 1.0 || std::fabs(r.height - fh) > 1.0;
    }
    Report("g2", "the film's rectangle as the game fits it", off == 0 && std::fabs(shape - 16.0 / 9.0) < 1e-3, "%d of 9 sizes off; its shape %.4f, %.4f, %.4f, %.2f", off, shape,
           wide, tall, half);
}

int Count(const std::string& s, const std::string& what) {
    int n = 0;
    for (size_t at = 0; (at = s.find(what, at)) != std::string::npos; at += what.size())
        ++n;
    return n;
}

void Wiring() {
    const std::string xr = All("src/xr_runtime.cpp"), skin = All("src/skin.cpp"), input = All("src/input.cpp"), sign = All("src/filmsign.h");
    if (xr.empty() || skin.empty() || input.empty()) {
        std::printf("w1   SKIP  src isn't here\n");
        return;
    }
    const bool asked = Count(xr, "screen ? filmrun::Read() : filmsign::Game::kUnknown") == 1;  // the word off: never asked, the old rule
    const bool pod = Count(xr, "FilmStep(perEyeViews && views::RightEyeAtLeft() && !podrun::Busy(), god::PlayerClientSoldier() != 0, filmFlat,") == 1;
    const size_t eyes = xr.find("BuildStereo(back, desc, locatedFor, layers);"), step = xr.find("FilmStep(perEyeViews"), built = xr.find("BuildFilm(back, desc, layers);"),
                 over = xr.find("StartHandover(layers, frame.predictedDisplayTime);");
    const bool order = eyes != std::string::npos && eyes < step && step < built && built < over;  // the frame told before it goes anywhere, the eyes there if it's none
    // (Twice: the held click a recenter and no skip, and never the tank's thermal camera.)
    const bool skip = Count(input, "if (filmrun::Skippable())") == 2 && Count(input, "in.cutscene = true;  // (a film on its screen") == 1 && Count(input, "if (m.action == &g_jump && seated && filmrun::Skippable())") == 1;
    const bool once = Count(xr, "g_filmHintSince = now;") == 1 && Count(xr, "g_filmHintSince = ") == 2;  // (its start and the line's first showing: never set back)
    const bool words = once && Count(skin, "vr::SetFilmScreen(") == 2 && Count(skin, "int filmScreen = filmsign::kOnByDefault;") == 1 &&
                       Count(sign, "constexpr bool kOnByDefault = ") == 1;
    // No session: the film in place of the left eye's half, whatever the stream view's switch, and on to the launch report's line after 5 s.
    const size_t none = xr.find("void DrawNoHeadset("), noneEnd = xr.find("launchreport::NoHeadsetYet(g_failed);", none);
    const std::string noSession = none == std::string::npos || noneEnd == std::string::npos ? std::string() : xr.substr(none, noneEnd - none);
    const bool alone = Count(noSession, "r.width, r.height, true);") == 1 && Count(noSession, "if (!film)") == 1 && Count(noSession, "back->Release();") == 1;
    Report("w1", "the wiring: asked only with the word on, the pod's no film, told before the frame goes out, the skip in a seat, the words, no session's window",
           asked && pod && order && skip && words && alone, "asked %d, pod %d, order %d, skip %d, words %d, no session %d; on by default: %s", asked, pod, order, skip, words, alone,
           filmsign::kOnByDefault ? "yes" : "no");
}

}  // namespace

int main(int argc, char** argv) {
    Openings();
    Epilogue();
    Skips();
    Late();
    NoFilms();
    OldRule();
    ByCount();
    Stray();
    WordLost();
    Standing();
    Random();
    MenuFilm();
    FlatStart();
    ClickInFilm();
    Canted();
    Hint();
    Bytes();
    Images(argc > 1 ? argv[1] : nullptr);
    Wiring();
    std::printf("%d of %d checks failed\n", g_failed, g_counted);
    return g_failed;
}
