// The game's loading screens told from everything else it shows (src/loadeye.h, weapon.txt "loadeye 1"), and the part of the window's picture each eye
// gets, without the game. The frames are as the mod's logs have them: a load at 30 frames a second with no picture and no soldier, play, scenes and the
// menus with two pictures, a film with one. Every row also runs the films' rule (src/filmwatch.h) over the same frames, in the mod's order (the load's
// step first, then the film's), and counts the frames that must not be: shown as a loading screen with a picture in them, with the soldier there or with
// the count not in force, and the two rules on at once. Any of those fails its row.
//   l1  a load in play (LOAD LAST CHECKPOINT, 2026-12-16): play, 6.2 s of nothing at 30 a second, the eyes' pictures 0.77 s before the soldier: on 0.3 to
//       0.4 s into it, off at the first frame with a picture
//   l2  a death with the world still drawn (two pictures, no soldier, 8 s), then its load: never on in the first, on in the second
//   l3  films: a mission's 52 s one, its first 2 s before the soldier; one straight after a load: on in the load alone, off at the film's first frame
//   l4  the pause menu in play for 5 minutes and over a death (two pictures a frame: overlaytest o33 counts them with hudeye 0 and 1): never
//   l5  the main menu for 10 minutes (two pictures a frame, no soldier): never
//   l6  hitches: one empty frame of 2 s and 7 of 100 ms in a death (no soldier), 20 of 14 ms (0.27 s) there, and a whole second of empty frames in play
//       (the soldier there): never
//   l7  a load on a slow PC (10 frames a second): on at its 8th frame
//   l8  a mission's start from the main menu in stereo (bf3vr_1209_1951_owner_guillotine.log, 18:52:09): on in the load, off at the eyes' first frame
//   l9  a launch's first load (the window not two eyes wide yet, the count not in force), then play: never
//   l10 the eyes back for 0.17 s between two loads (the same log, 18:50:39): off for every one of those frames, on again 0.3 s into the second
//   l11 the soldier back with no picture drawn yet: off at once
//   l12 the count out of force in a load: off at once; in force again with nothing drawn: not on until both eyes have been counted and gone again
//   l13 a window the count doesn't work in (no frame ever has a picture): never, the main menu's 10 minutes in it too
//   l14 200,000 made-up frames of every kind: on exactly where the rule, worked out afresh for each frame from the frames before it, says so
//   r1  the part of the window each eye gets: in a level the numbers xr_runtime.cpp had before for every size up to 5000 x 5000 tried; of a loading
//       screen the middle half, the same for both: 4800x2400, 4320x2160, odd sizes, nothing
//   r2  the loading screen of 2026-12-16 (1280 x 720 in the middle of 4800 x 2400): whole and in the middle of what both eyes get; cut in two before
//   r3  the windows overlay.cpp counts pictures in (two squares side by side, 1000 rows or more)
//   w1  the mod's wiring, read from src\xr_runtime.cpp (run from the project's folder or a worktree; SKIP elsewhere): the step once a Present after the
//       frame's count and before anything is handed over, fed by LastFramePictures and the soldier; the part and the picture chosen together
// Usage: loadeyetest   (the exit code is the number of failed checks)

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "../src/filmwatch.h"
#include "../src/loadeye.h"

namespace {

int g_failed = 0, g_counted = 0;

void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[1600];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-4s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted;
    g_failed += !pass;
}

struct Frame {
    double ms;
    int pictures;
    bool soldier, counting;
};

// A stretch of frames: how long, how many a second, how many pictures each, the soldier there or not, the count in force or not.
struct Stretch {
    double seconds, perSecond;
    int pictures;
    bool soldier;
    bool counting = true;
};

struct Run {
    std::vector<double> startAt, endAt;    // ms
    std::vector<loadeye::Why> whys;        // each end's
    std::vector<int> shown;                // each end's frames shown
    std::vector<double> runs;              // each end's whole run, ms
    int wrong = 0;                         // frames shown with a picture, with the soldier or with the count not in force
    int both = 0;                          // frames with a film on too
    int films = 0;                         // films begun
    int onFrames = 0;
    std::vector<int> onIn;                 // frames shown in each stretch
    bool stillOn = false;
};

// The frames, as the mod steps them: the load's rule, then the film's (which counts in a level alone: the soldier there).
void One(const Frame& f, loadeye::State& load, filmwatch::State& film, Run& r) {
    loadeye::Why why = loadeye::Why::kNone;
    const loadeye::Change c = loadeye::Step(load, f.counting, f.soldier, f.pictures, f.ms, &why);
    if (c == loadeye::Change::kStarted)
        r.startAt.push_back(f.ms);
    if (c == loadeye::Change::kEnded) {
        r.endAt.push_back(f.ms);
        r.whys.push_back(why);
        r.shown.push_back(load.shownFrames);
        r.runs.push_back(load.runMs);
    }
    r.onFrames += load.on;
    r.wrong += load.on && (f.pictures != 0 || f.soldier || !f.counting);
    r.both += load.on && film.on;  // (the film's state as the frame before left it: what the frame's picture is built by)
    r.films += filmwatch::Step(film, f.counting && f.soldier, f.pictures, f.ms) == filmwatch::Change::kStarted;
    r.both += load.on && film.on;
    r.stillOn = load.on;
}

Run Play(const std::vector<Stretch>& stretches, std::vector<double>* marks = nullptr) {
    loadeye::State load;
    filmwatch::State film;
    Run r;
    double t = 1000.0;
    for (const Stretch& st : stretches) {
        if (marks)
            marks->push_back(t);
        const int before = r.onFrames;
        const int frames = static_cast<int>(std::lround(st.seconds * st.perSecond));
        for (int i = 0; i < frames; ++i) {
            One({t, st.pictures, st.soldier, st.counting}, load, film, r);
            t += 1000.0 / st.perSecond;
        }
        r.onIn.push_back(r.onFrames - before);
    }
    return r;
}

bool Clean(const Run& r) { return r.wrong == 0 && r.both == 0; }
bool Never(const Run& r) { return Clean(r) && r.startAt.empty() && r.onFrames == 0; }

const char* WhyName(loadeye::Why w) {
    switch (w) {
    case loadeye::Why::kPicture: return "a picture";
    case loadeye::Why::kSoldier: return "the soldier";
    case loadeye::Why::kNotCounting: return "not counting";
    default: return "none";
    }
}

constexpr double kPlay = 72.0, kLoad = 30.0;  // frames a second (the logs': every load at 30)

void RowCheckpoint() {
    std::vector<double> m;
    const Run r = Play({{60.0, kPlay, 2, true}, {6.2, kLoad, 0, false}, {0.77, kPlay, 2, false}, {60.0, kPlay, 2, true}}, &m);
    const bool one = r.startAt.size() == 1 && r.endAt.size() == 1;
    const double into = one ? r.startAt[0] - m[1] : -1.0, late = one ? r.endAt[0] - m[2] : -1.0;
    Report("l1", "a load in play: on 0.3 to 0.4 s into it, off at the first frame with a picture",
           Clean(r) && one && into >= 300.0 && into <= 400.0 && std::fabs(late) < 0.5 && r.whys[0] == loadeye::Why::kPicture && r.onIn[0] == 0 && r.onIn[2] == 0 &&
               r.onIn[3] == 0 && r.onIn[1] == 186 - 9 && r.shown[0] == r.onIn[1] && std::fabs(r.runs[0] - 6200.0) < 1.0,
           "on %.0f ms into it, off %.1f ms after the eyes' first frame (%s); %d of its 186 frames shown (the log's: %d), the run %.0f ms; wrong frames %d", into, late,
           one ? WhyName(r.whys[0]) : "-", r.onIn[1], one ? r.shown[0] : -1, one ? r.runs[0] : -1.0, r.wrong);
}

void RowDeath() {
    std::vector<double> m;
    const Run r = Play({{60.0, kPlay, 2, true}, {8.0, kPlay, 2, false}, {4.0, kLoad, 0, false}, {1.0, kPlay, 2, false}, {30.0, kPlay, 2, true}}, &m);
    const bool one = r.startAt.size() == 1 && r.endAt.size() == 1;
    Report("l2", "a death with the world still drawn, then its load: never on in the first, on in the second",
           Clean(r) && one && r.onIn[1] == 0 && r.onIn[2] > 100 && r.onIn[3] == 0 && r.startAt[0] >= m[2] + 300.0 && std::fabs(r.endAt[0] - m[3]) < 0.5,
           "frames shown: %d in the death's 8 s, %d in the load's 120, %d after it; wrong frames %d", r.onIn[1], r.onIn[2], r.onIn[3], r.wrong);
}

void RowFilms() {
    // Uprising's opening: the load, the film's first 2 s with no soldier yet, the rest with him, the level.
    const Run a = Play({{5.0, kPlay, 2, false}, {5.0, kLoad, 0, false}, {2.0, kPlay, 1, false}, {50.0, kPlay, 1, true}, {20.0, kPlay, 2, true}});
    // A film with the soldier straight from a load, and a film's black second (no picture, the soldier there).
    const Run b = Play({{5.0, kPlay, 2, true}, {5.0, kLoad, 0, false}, {30.0, kPlay, 1, true}, {1.0, kPlay, 0, true}, {30.0, kPlay, 1, true}, {5.0, kPlay, 2, true}});
    // A film ended by the level gone under it: the next mission's load.
    std::vector<double> m;
    const Run c = Play({{5.0, kPlay, 2, true}, {30.0, kPlay, 1, true}, {6.0, kLoad, 0, false}, {5.0, kPlay, 2, false}}, &m);
    const bool aOk = Clean(a) && a.startAt.size() == 1 && a.onIn[1] > 130 && a.onIn[2] + a.onIn[3] + a.onIn[4] == 0 && a.films == 1;
    const bool bOk = Clean(b) && b.startAt.size() == 1 && b.onIn[1] > 130 && b.onIn[2] + b.onIn[3] + b.onIn[4] + b.onIn[5] == 0 && b.films == 2;
    const bool cOk = Clean(c) && c.startAt.size() == 1 && c.onIn[1] == 0 && c.onIn[2] > 160 && c.films == 1 && c.startAt[0] >= m[2] + 300.0;
    Report("l3", "films: on in the load before one or after one alone, never in a film, the two rules never on together", aOk && bOk && cOk,
           "before the soldier: %d of the load's 150 frames, %d of the film's 3744, films told %d; with him: %d, %d (its black second too), films %d; a load after a film: %d of 180, "
           "films %d; wrong frames %d, both on %d",
           a.onIn[1], a.onIn[2] + a.onIn[3], a.films, b.onIn[1], b.onIn[2] + b.onIn[3] + b.onIn[4], b.films, c.onIn[2], c.films, a.wrong + b.wrong + c.wrong,
           a.both + b.both + c.both);
}

void RowPause() {
    const Run r = Play({{30.0, kPlay, 2, true}, {300.0, 60.0, 2, true}, {10.0, kPlay, 2, true}, {4.0, kPlay, 2, false}, {120.0, 60.0, 2, false}});
    Report("l4", "the pause menu, 5 minutes in play and 2 over a death: never", Never(r), "starts %zu, frames shown %d", r.startAt.size(), r.onFrames);
}

void RowMainMenu() {
    const Run r = Play({{600.0, kPlay, 2, false}});
    Report("l5", "the main menu for 10 minutes: never", Never(r), "starts %zu, frames shown %d", r.startAt.size(), r.onFrames);
}

void RowHitches() {
    // A death's frames (two pictures, no soldier) with holes in them, and play's with a second of nothing.
    const Run stall = Play({{5.0, kPlay, 2, false}, {2.0, 0.5, 0, false}, {5.0, kPlay, 2, false}});
    const Run seven = Play({{5.0, kPlay, 2, false}, {0.7, 10.0, 0, false}, {5.0, kPlay, 2, false}});
    const Run brief = Play({{5.0, kPlay, 2, false}, {0.28, 1000.0 / 14.0, 0, false}, {5.0, kPlay, 2, false}});
    const Run play = Play({{30.0, kPlay, 2, true}, {1.0, kPlay, 0, true}, {30.0, kPlay, 2, true}});
    std::vector<Stretch> strays;  // and one empty frame in every 50, in play and in a death
    for (int i = 0; i < 200; ++i) {
        const bool soldier = i < 100;
        strays.push_back({49.0 / kPlay, kPlay, 2, soldier});
        strays.push_back({1.0 / kPlay, kPlay, 0, soldier});
    }
    const Run every = Play(strays);
    Report("l6", "hitches: one empty frame of 2 s, 7 of 100 ms, 20 of 14 ms, one in every 50, and a second of nothing in play: never",
           Never(stall) && Never(seven) && Never(brief) && Never(play) && Never(every), "starts %zu, %zu, %zu, %zu in the strays, %zu in play", stall.startAt.size(),
           seven.startAt.size(), brief.startAt.size(), every.startAt.size(), play.startAt.size());
}

void RowSlow() {
    std::vector<double> m;
    const Run r = Play({{5.0, 20.0, 2, true}, {6.0, 10.0, 0, false}, {5.0, 20.0, 2, false}}, &m);
    const bool one = r.startAt.size() == 1 && r.endAt.size() == 1;
    Report("l7", "a load at 10 frames a second: on at its 8th frame", Clean(r) && one && std::fabs(r.startAt[0] - m[1] - 700.0) < 0.5 && r.onIn[1] == 60 - 7,
           "on %.0f ms into it, %d of its 60 frames shown; wrong frames %d", one ? r.startAt[0] - m[1] : -1.0, r.onIn[1], r.wrong);
}

void RowMissionStart() {
    // The log's times: the main menu to 18:52:09.2, the load to 18:52:22.87, the eyes, the soldier at 18:52:23.85, the mission's film.
    std::vector<double> m;
    const Run r = Play({{83.0, kPlay, 2, false}, {13.67, kLoad, 0, false}, {0.98, kPlay, 2, false}, {0.23, kPlay, 2, true}, {60.0, kPlay, 1, true}, {20.0, kPlay, 2, true}}, &m);
    const bool one = r.startAt.size() == 1 && r.endAt.size() == 1;
    Report("l8", "a mission's start from the main menu in stereo: on in the load alone, off at the eyes' first frame",
           Clean(r) && one && r.onIn[0] == 0 && r.startAt[0] - m[1] >= 300.0 && r.startAt[0] - m[1] <= 400.0 && std::fabs(r.endAt[0] - m[2]) < 0.5 &&
               r.onIn[2] + r.onIn[3] + r.onIn[4] + r.onIn[5] == 0 && r.films == 1,
           "on %.0f ms into the load, off %.1f ms after the eyes' first frame; frames shown: the menu %d, the load %d of 410, after it %d; wrong frames %d",
           one ? r.startAt[0] - m[1] : -1.0, one ? r.endAt[0] - m[2] : -1.0, r.onIn[0], r.onIn[1], r.onIn[2] + r.onIn[3] + r.onIn[4] + r.onIn[5], r.wrong);
}

void RowFirstLoad() {
    // The menu and the load before the launch's first level: the mod shows the window on its flat screen until the soldier is there (nothing counted).
    const Run r = Play({{60.0, 60.0, 0, false, false}, {20.0, kLoad, 0, false, false}, {1.0, kPlay, 0, true, false}, {0.2, kPlay, 0, true}, {60.0, kPlay, 2, true}});
    Report("l9", "a launch's first load, the count not in force, then play: never", Never(r), "starts %zu, frames shown %d", r.startAt.size(), r.onFrames);
}

void RowFlash() {
    std::vector<double> m;
    const Run r = Play({{20.0, kPlay, 2, true}, {3.9, kLoad, 0, false}, {0.17, kPlay, 2, false}, {7.4, kLoad, 0, false}, {80.0, kPlay, 2, false}}, &m);
    const bool two = r.startAt.size() == 2 && r.endAt.size() == 2;
    Report("l10", "the eyes back for 0.17 s between two loads: off for all of it, on again 0.3 s into the second",
           Clean(r) && two && r.onIn[2] == 0 && std::fabs(r.endAt[0] - m[2]) < 0.5 && r.startAt[1] - m[3] >= 300.0 && r.startAt[1] - m[3] <= 400.0 &&
               std::fabs(r.endAt[1] - m[4]) < 0.5 && r.onIn[4] == 0,
           "starts %zu, ends %zu; frames shown: %d, %d of the eyes' 12, %d; on again %.0f ms into the second; wrong frames %d", r.startAt.size(), r.endAt.size(), r.onIn[1],
           r.onIn[2], r.onIn[3], two ? r.startAt[1] - m[3] : -1.0, r.wrong);
}

void RowSoldierFirst() {
    std::vector<double> m;
    const Run r = Play({{20.0, kPlay, 2, true}, {4.0, kLoad, 0, false}, {1.0, kLoad, 0, true}, {20.0, kPlay, 2, true}}, &m);
    const bool one = r.startAt.size() == 1 && r.endAt.size() == 1;
    Report("l11", "the soldier back with no picture drawn yet: off at once",
           Clean(r) && one && std::fabs(r.endAt[0] - m[2]) < 0.5 && r.whys[0] == loadeye::Why::kSoldier && r.onIn[2] == 0 && r.onIn[3] == 0,
           "off %.1f ms after he is there (%s); frames shown with him there %d; wrong frames %d", one ? r.endAt[0] - m[2] : -1.0, one ? WhyName(r.whys[0]) : "-", r.onIn[2],
           r.wrong);
}

void RowCounting() {
    std::vector<double> m;
    // Out of force in a load (F8 to the flat screen, or "loadeye 0"), in force again with nothing drawn (5 s), the eyes, and another load.
    const Run r = Play({{20.0, kPlay, 2, true}, {3.0, kLoad, 0, false}, {1.0, kLoad, 0, false, false}, {5.0, kLoad, 0, false}, {10.0, kPlay, 2, true}, {3.0, kLoad, 0, false}}, &m);
    const bool shape = r.startAt.size() == 2 && r.endAt.size() == 1;
    Report("l12", "the count out of force in a load: off at once; in force again: not on until both eyes have been counted",
           Clean(r) && shape && std::fabs(r.endAt[0] - m[2]) < 0.5 && r.whys[0] == loadeye::Why::kNotCounting && r.onIn[3] == 0 && r.startAt[1] >= m[5] + 300.0 && r.stillOn,
           "off %.1f ms after it (%s); frames shown: %d out of force, %d in force with nothing counted yet, %d of the next load's 90; wrong frames %d",
           shape ? r.endAt[0] - m[2] : -1.0, r.whys.empty() ? "-" : WhyName(r.whys[0]), r.onIn[2], r.onIn[3], r.onIn[5], r.wrong);
}

void RowNotWorking() {
    const Run r = Play({{600.0, kPlay, 0, false}, {600.0, kPlay, 0, true}, {30.0, kPlay, 0, false}});
    Report("l13", "a window the count doesn't work in: never, the main menu's 10 minutes in it too", Never(r), "starts %zu, frames shown %d", r.startAt.size(), r.onFrames);
}

// The rule said once more, from the frames before this one alone: every frame back to one 300 ms old and the 7th before this at least is empty (the count
// in force, no picture, no soldier), and before that run, with the count in force all along, a frame had both eyes.
bool Shown(const std::vector<Frame>& f, size_t at) {
    size_t from = at + 1;
    while (from > 0 && f[from - 1].counting && f[from - 1].pictures == 0 && !f[from - 1].soldier)
        --from;
    if (from == at + 1)
        return false;  // (this frame isn't empty)
    size_t eyes = from;
    while (eyes > 0 && f[eyes - 1].counting && f[eyes - 1].pictures < 2)
        --eyes;
    if (eyes == 0 || !f[eyes - 1].counting)
        return false;  // (never both eyes since the count came into force)
    // The run as the rule counts it begins at its first empty frame after the eyes: nothing before them is in it.
    return at - from + 1 >= 8 && f[at].ms - f[from].ms >= 300.0;
}

void RowRandom() {
    uint32_t seed = 20261216;
    auto next = [&](uint32_t n) {
        seed = seed * 1664525u + 1013904223u;
        return (seed >> 8) % n;
    };
    std::vector<Frame> frames;
    loadeye::State load;
    filmwatch::State film;
    Run r;
    double t = 0.0;
    int off = 0, shouldBe = 0;
    while (frames.size() < 200000) {
        // A stretch of one kind (an empty one most often, its length round the rule's limits or long), its frames 8 to 108 ms apart, or one of seconds.
        const uint32_t kind = next(10);
        const int pictures = kind < 5 ? 0 : kind < 8 ? 2 : kind == 8 ? 1 : 3;
        const bool soldier = next(3) == 0, counting = next(12) != 0;
        const int length = 1 + static_cast<int>(next(2) ? next(14) : next(80));
        const double step = 8.0 + next(100);
        for (int i = 0; i < length; ++i) {
            const Frame f{t, pictures, soldier, counting};
            frames.push_back(f);
            One(f, load, film, r);
            const bool want = Shown(frames, frames.size() - 1);
            off += want != load.on;
            shouldBe += want;
            t += next(200) ? step : 2500.0;
        }
    }
    Report("l14", "200,000 made-up frames of every kind: on exactly where the rule worked out afresh says", off == 0 && Clean(r) && shouldBe > 10000 && r.startAt.size() > 500 && r.films > 100,
           "%zu frames, %d shown and %d that should be, told otherwise %d; loads %zu, films %d; wrong frames %d, both on %d", frames.size(), r.onFrames, shouldBe, off, r.startAt.size(),
           r.films, r.wrong, r.both);
}

void RowRects() {
    // In a level: xr_runtime.cpp's own numbers before this (half the width, the right eye's from there).
    int tried = 0, halves = 0, middles = 0;
    for (int w = 0; w <= 5000; w += w < 64 ? 1 : 37)
        for (int h = 0; h <= 5000; h += h < 8 ? 1 : 499) {
            ++tried;
            const int half = w / 2;
            const loadeye::Rect l = loadeye::HalfRect(w, h, 0), r = loadeye::HalfRect(w, h, 1), m = loadeye::MiddleRect(w, h);
            halves += l.x != 0 || l.y != 0 || l.width != half || l.height != h || r.x != half || r.y != 0 || r.width != half || r.height != h;
            // Of a loading screen: an eye's own size, inside the window, as much of it left of it as right (a column apart of an odd rest).
            const int right = w - m.x - m.width;
            middles += m.width != half || m.height != h || m.y != 0 || m.x < 0 || right < m.x || right - m.x > 1;
        }
    struct Case {
        int w, h, x, width;
    };
    const Case cases[] = {{4800, 2400, 1200, 2400}, {4320, 2160, 1080, 2160}, {2400, 2400, 600, 1200}, {4801, 2400, 1200, 2400}, {4802, 2401, 1200, 2401}, {4803, 2401, 1201, 2401},
                          {3, 5, 1, 1}, {1, 1, 0, 0}, {0, 0, 0, 0}, {-4, -2, 0, 0}};
    std::string list;
    int wrong = 0;
    for (const Case& c : cases) {
        const loadeye::Rect m = loadeye::MiddleRect(c.w, c.h);
        const bool ok = m.x == c.x && m.y == 0 && m.width == c.width && m.height == (c.h > 0 ? c.h : 0);
        char one[120];
        std::snprintf(one, sizeof(one), "%s%dx%d: %dx%d at %d%s", list.empty() ? "" : "; ", c.w, c.h, m.width, m.height, m.x, ok ? "" : " WRONG");
        list += one;
        wrong += !ok;
    }
    const loadeye::Rect none = loadeye::HalfRect(-4, -2, 1);
    Report("r1", "the part each eye gets: its own half as before, of a loading screen the window's middle half", halves == 0 && middles == 0 && wrong == 0 && none.width == 0 && none.height == 0,
           "%d sizes: halves off %d, middles off %d; %s", tried, halves, middles, list.c_str());
}

void RowPicture() {
    // The mission's picture as the window had it (load1.png's steps 8 to 14): its columns and rows.
    const int left = 1760, right = 3040, top = 840, bottom = 1560;
    const loadeye::Rect m = loadeye::MiddleRect(4800, 2400), l = loadeye::HalfRect(4800, 2400, 0), r = loadeye::HalfRect(4800, 2400, 1);
    auto seen = [&](const loadeye::Rect& p) { return std::max(0, std::min(right, p.x + p.width) - std::max(left, p.x)); };
    const bool whole = seen(m) == right - left && m.y <= top && m.y + m.height >= bottom;
    const bool middle = left - m.x == m.x + m.width - right && top - m.y == m.y + m.height - bottom;
    Report("r2", "the loading screen of 2026-12-16 whole and in the middle of what both eyes get, cut in two before", whole && middle && seen(l) == 640 && seen(r) == 640,
           "of its %d columns both eyes get %d, %d in from either side; before, the left eye its first %d at that eye's right edge, the right eye the other %d at its left", right - left,
           seen(m), left - m.x, seen(l), seen(r));
}

void RowWindows() {
    struct Case {
        int w, h;
        bool counts;
    };
    const Case cases[] = {{4800, 2400, true}, {4320, 2160, true}, {2000, 1000, true}, {1998, 999, false}, {2400, 2400, false}, {4801, 2400, false}, {3840, 2160, false}, {1920, 1080, false}, {0, 0, false}};
    int wrong = 0;
    for (const Case& c : cases)
        wrong += loadeye::Counts(c.w, c.h) != c.counts;
    Report("r3", "the windows the pictures are counted in: two squares side by side of 1000 rows or more", wrong == 0, "%d of %zu sizes told otherwise", wrong, std::size(cases));
}

int Count(const std::string& text, const char* what) {
    int n = 0;
    for (size_t at = text.find(what); at != std::string::npos; at = text.find(what, at + 1))
        ++n;
    return n;
}

void RowWiring() {
    std::ifstream f("src\\xr_runtime.cpp");  // (text: its CRs out)
    const std::string s((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    if (s.find("void LoadStep(IDXGISwapChain* swap) {") == std::string::npos) {
        std::printf("w1   SKIP the mod's wiring (src\\xr_runtime.cpp) | not here, or older than this test: run from the project's folder or a worktree\n");
        return;
    }
    auto body = [&](const char* from, const char* to) {
        const size_t a = s.find(from);
        const size_t b = a == std::string::npos ? a : s.find(to, a);
        return b == std::string::npos ? std::string() : s.substr(a, b - a);
    };
    // Once a Present, after the frame's count is in and before the headset's frame or the idle window's.
    const std::string present = body("void OnPresent(IDXGISwapChain* swap) {", "void OnResize()");
    const size_t step = present.find("LoadStep(swap);");
    const bool order = Count(present, "LoadStep(swap);") == 1 && Count(s, "LoadStep(swap);") == 1 && present.find("overlay::NewFrame();") < step &&
                       present.find("views::Update(perEye);") < step && step < present.find("DrawNoHeadset(swap);") && step < present.find("RenderFrame(swap);");
    const std::string load = body("void LoadStep(IDXGISwapChain* swap) {", "\n}");
    const bool fed = Count(s, "loadeye::Step(") == 1 && load.find("god::PlayerClientSoldier() != 0, overlay::LastFramePictures()") != std::string::npos &&
                     load.find("views::RightEyeAtLeft()") != std::string::npos && load.find("loadeye::Counts(") != std::string::npos;
    // The picture's kind is chosen where the picture is handed over, beside "two eyes side by side", and cleared with it, after the frozen view's way out
    // (the picture before shown again): that one keeps its own.
    const std::string stereo = body("void BuildStereo(ID3D11Texture2D* back", "\n}\n");
    const size_t cleared = stereo.find("    g_sideBySide = false;\n    g_loadPicture = false;\n"), frozen = stereo.find("BuildProjection(out);\n        return;\n");
    const bool together = Count(s, "    g_loadPicture = false;") == 1 && Count(s, "g_loadPicture = loading;") == 1 && cleared != std::string::npos && frozen < cleared &&
                          stereo.find("g_sideBySide = true;\n        g_loadPicture = loading;\n") != std::string::npos &&
                          stereo.find("const bool loading = g_load.on;") != std::string::npos;
    const std::string half = body("XrSwapchainSubImage HalfImage(const Swapchain& sc, int eye) {", "\n}");
    const bool part = half.find("g_loadPicture ? loadeye::MiddleRect(") != std::string::npos && half.find(": loadeye::HalfRect(") != std::string::npos;
    Report("w1", "the mod's wiring: the step, what it's fed, the part and the picture chosen together", order && fed && together && part,
           "once a Present between the count and the frame's hand-over %d, fed by the frame's own count and the soldier %d, chosen with its picture %d, the part %d", order, fed, together, part);
}

}  // namespace

int main() {
    RowCheckpoint();
    RowDeath();
    RowFilms();
    RowPause();
    RowMainMenu();
    RowHitches();
    RowSlow();
    RowMissionStart();
    RowFirstLoad();
    RowFlash();
    RowSoldierFirst();
    RowCounting();
    RowNotWorking();
    RowRandom();
    RowRects();
    RowPicture();
    RowWindows();
    RowWiring();
    std::printf("%d of %d checks failed\n", g_failed, g_counted);
    return g_failed;
}
