// The game's menus from the controllers, without the game, at 72 frames a second: whether one is up (src/menustate.h, Judge), the sticks, A, the click and B in
// it and play kept out of it (src/menunav.h), and B's hold refused in a fight (src/pauseguard.h); header only, as src/menustate.cpp and src/input.cpp run them.
//   m1  the game's word: 1 with no soldier a menu, 1 with the level paused a pause menu, 1 with the level running none (said once), 0 none
//   m2  play, a scene, a quick-time event, a load, a half-second hitch, a film, a vehicle, suppression, another window in front: never a menu, word or no word
//   m3  without the word: the signs together only; the word never set by the pause menu: every other sign and Escape; an odd frame changes nothing
//   m4  both sticks, their four ways, their repeat; one key at a time, each let go; nothing under 0.7, nor by a NaN
//   m5  A picks as it goes down, the click as it's let go (held for the recenter, nothing), B tapped goes back (held, nothing; with Ctrl down, nothing)
//   m6  what was held as the menu came up does nothing in it till let go; every key down is let go as it goes
//   m7  play's gates: nothing in a menu, nothing after it till let go; the trigger the mouse's in it; the sticks back in the middle first
//   m8  the grips: held on through the menu and 2 s after, however the hands are opened or closed in it; an empty hand squeezed in it takes nothing till it opens
//   m9  B's hold: the owner's 17 all open; in a fight refused, by each sign; held again quietly, open; a menu's never refused
//   m10 every controller: A or the click, two sticks or a trackpad, B or what stands for it, read from src (SKIP elsewhere)
//   m11 the wiring as the sources have it (SKIP elsewhere)
//   m12 the time a frame takes in play: under 1 us
//   m13 the main menu after a mission on the flat screen again (src/menuflat.h), at once and once a visit; a death, a load, a film, a scope never
// Usage: menunavtest   (the exit code is the number of failed checks)

#include <windows.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

#include "../src/guardread.h"
#include "../src/menuflat.h"
#include "../src/menunav.h"
#include "../src/menustate.h"
#include "../src/pauseguard.h"
#include "../src/pausemenu.h"
#include "../src/xrprofiles.h"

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
void Skip(const char* id, const char* what) {
    std::printf("%-4s %-5s %s | the sources aren't here (run from the project's folder or a lane's)\n", id, "SKIP", what);
    ++g_skipped;
}
std::string ReadText(const char* path) {
    std::string text;
    FILE* f = nullptr;
    if (fopen_s(&f, path, "rb") != 0 || !f)
        return text;
    char buffer[65536];
    for (size_t n; (n = std::fread(buffer, 1, sizeof(buffer), f)) > 0;)
        text.append(buffer, n);
    std::fclose(f);
    std::string out;
    out.reserve(text.size());
    for (char c : text)
        if (c != '\r')
            out += c;
    return out;
}
bool Has(const std::string& text, const char* what) {
    return text.find(what) != std::string::npos;
}

constexpr double kFrame = 1000.0 / 72.0;
constexpr double kStart = 100000.0;  // (the clock's never 0 in the game)

bool Within(double t, double from, double to) {
    return t >= from && t < to;
}

// ---- menustate ----
struct Seen {
    double up = 0.0, paused = 0.0;  // ms
    double firstUp = -1.0, lastUp = -1.0;
    int changes = 0, odd = 0, against = 0, runs = 0;
};
template <class Fill>
Seen Watch(double ms, Fill fill, menustate::State s = {}) {
    Seen r;
    for (double t = 0.0; t < ms; t += kFrame) {
        menustate::In in;
        in.nowMs = static_cast<unsigned long long>(kStart + t);
        in.front = true;
        in.soldier = true;
        in.pictures = 2;
        in.wordRead = true;
        fill(in, t);
        const menustate::Out o = menustate::Judge(s, in);
        if (s.up) {
            r.up += kFrame;
            if (r.firstUp < 0.0)
                r.firstUp = t;
            r.lastUp = t;
        }
        if (s.paused)
            r.paused += kFrame;
        r.changes += o.changed;
        r.odd += o.odd;
        r.against += o.against;
        r.runs += o.runs;
    }
    return r;
}
menustate::State Proven() {
    menustate::State s;  // (the main menu seen as the game started)
    s.wordSeen = true;
    return s;
}

void RowWord() {
    const Seen main = Watch(5000.0, [](menustate::In& in, double) { in.soldier = false; in.word = true; in.pictures = -1; });
    const Seen pause = Watch(
        6000.0,
        [](menustate::In& in, double t) {
            in.escape = Within(t, 1000.0, 1100.0);
            in.word = in.blurred = Within(t, 1050.0, 4000.0);
            in.still = Within(t, 1300.0, 4000.0);
        },
        Proven());
    // OPTIONS drawn sharp over the level, the arms' reading gone quiet: the menu once up stays while the word is 1.
    const Seen options = Watch(
        6000.0,
        [](menustate::In& in, double t) {
            in.word = Within(t, 1000.0, 5000.0);
            in.blurred = Within(t, 1000.0, 2000.0);
        },
        Proven());
    const Seen odd = Watch(20000.0, [](menustate::In& in, double) { in.word = true; }, Proven());
    // The word stuck at 1 over a level that runs, then 2 s of suppression, an Escape and the arms still for a moment: never one. The word at 1 with the blur and left there as
    // the level runs on: over a second after the blur; not again by a sign till the word has been 0 (at 12 s), then as ever.
    const auto running = [](menustate::In& in, double) { in.word = in.moving = true; };
    const Seen stuck = Watch(
        20000.0,
        [&](menustate::In& in, double t) {
            running(in, t);
            in.blurred = Within(t, 5000.0, 7000.0);
            in.escape = Within(t, 9000.0, 9100.0);
            in.still = Within(t, 12000.0, 12400.0);
        },
        Proven());
    const auto latched = [&](double ms) {
        return Watch(
            ms,
            [&](menustate::In& in, double t) {
                running(in, t);
                in.word = Within(t, 1000.0, 12000.0) || Within(t, 13000.0, 15000.0);
                in.blurred = Within(t, 1000.0, 3000.0) || Within(t, 6000.0, 8000.0) || Within(t, 13000.0, 15000.0);
                in.moving = !in.blurred;
            },
            Proven());
    };
    const Seen once = latched(12500.0), twice = latched(20000.0);
    const bool never = stuck.up == 0.0 && stuck.odd == 1 && once.changes == 2 && once.lastUp > 3000.0 && once.lastUp < 4150.0 && once.runs == 1 && twice.changes == 4 &&
                       twice.lastUp < 15000.0;
    const bool ok = never && main.firstUp >= 80.0 && main.firstUp < 130.0 && main.paused == 0.0 && main.changes == 1 && pause.firstUp > 1100.0 && pause.firstUp < 1200.0 &&
                    pause.lastUp < 4000.0 && std::fabs(pause.up - pause.paused) < 1.0 && pause.changes == 2 && options.changes == 2 && options.up > 3800.0 && odd.up == 0.0 &&
                    odd.odd == 1;
    Report("m1", "the game's word: a menu with no soldier; the pause menu with the level still behind it, from 0.1 s after it to the frame it goes; the word alone over a level "
                 "that runs is none, said once; stuck at 1, a sign with it makes no lasting menu",
           ok, "main up from %.0f ms; pause %.0f to %.0f ms, %d changes; options up %.0f ms; the word alone: up %.0f ms, said %d; stuck: up %.0f ms, %.0f to %.0f ms, %d and %d changes",
           main.firstUp, pause.firstUp, pause.lastUp, pause.changes, options.up, odd.up, odd.odd, stuck.up, once.firstUp, once.lastUp, once.changes, twice.changes);
}

void RowNever() {
    struct Case {
        const char* what;
        void (*fill)(menustate::In&, double);
    };
    const Case cases[] = {
        {"play", [](menustate::In&, double) {}},
        {"a hitch of half a second, the arms still in it", [](menustate::In& in, double t) { in.still = Within(t, 1000.0, 1600.0); }},
        {"heavy suppression", [](menustate::In& in, double t) { in.blurred = std::fmod(t, 3000.0) < 2000.0; }},
        {"a scripted scene, its arms still and blurred", [](menustate::In& in, double) { in.busy = in.still = in.blurred = true; }},
        {"a quick-time event with Escape pressed", [](menustate::In& in, double t) { in.busy = in.blurred = true; in.escape = t < 100.0; }},
        {"a vehicle", [](menustate::In& in, double) { in.busy = in.still = true; }},
        {"a loading screen", [](menustate::In& in, double t) { in.soldier = false; in.pictures = t < 500.0 ? 2 : 0; }},
        {"a film", [](menustate::In& in, double) { in.film = true; in.soldier = false; in.pictures = 1; in.word = true; }},
        {"a film in the flat view", [](menustate::In& in, double) { in.film = true; in.soldier = false; in.pictures = -1; in.world = in.word = 1; }},
        {"the first load of a launch, in the flat view, the word at 1",
         [](menustate::In& in, double t) {  // (the logs': the main menu's world gone, none for 5 s, the level's 2.3 s before the soldier)
             in.pictures = -1;
             in.soldier = t >= 7300.0;
             in.word = !in.soldier;
             in.world = t < 14.0 || t >= 5000.0;
             in.moving = in.soldier;
         }},
        {"another window in front of a menu", [](menustate::In& in, double) { in.front = false; in.word = in.blurred = in.still = true; }},
        {"weapon.txt menustate 0", [](menustate::In& in, double) { in.on = false; in.word = in.blurred = in.still = true; }},
    };
    std::string wrong;
    int n = 0;
    for (const Case& c : cases)
        for (int word = 0; word < 2; ++word) {
            // (word 0: the game's word not to be read; 1: read and proven.)
            const Seen r = Watch(
                8000.0,
                [&](menustate::In& in, double t) {
                    c.fill(in, t);
                    if (!word)
                        in.wordRead = in.word = false;
                },
                word ? Proven() : menustate::State{});
            ++n;
            if (r.up > 0.0)
                wrong += std::string(wrong.empty() ? "" : "; ") + c.what + (word ? " (with the word)" : " (without)");
        }
    // A load with the word left at 1 from the menu that began it: a menu till the pictures have stopped 0.3 s, none in the load.
    const Seen load = Watch(8000.0, [](menustate::In& in, double t) { in.soldier = false; in.word = true; in.pictures = t < 1000.0 ? 2 : 0; }, Proven());
    // A load from the flat main menu, the word at 1 all through: the menu goes with the main menu's world.
    int flatWrong = 0;
    double flatLast = 0.0;
    for (int word = 0; word < 2; ++word) {
        const Seen flat = Watch(16000.0, [&](menustate::In& in, double t) {
            in.pictures = -1;
            in.soldier = t >= 15000.0;
            in.world = t < 5000.0 || t >= 12700.0;
            in.wordRead = word != 0;
            in.word = word && !in.soldier;
        });
        flatWrong += flat.firstUp < 2500.0 || flat.firstUp > 2700.0 || flat.lastUp > 5070.0 || flat.changes != 2;
        flatLast = flat.lastUp;
    }
    // The world's place not to be read, nor the word: the flat view says nothing.
    const Seen blind = Watch(8000.0, [](menustate::In& in, double) { in.soldier = in.wordRead = false; in.pictures = -1; });
    Report("m2", "never a menu in play, a hitch, suppression, a scene, a quick-time event, a vehicle, a load, a film, behind another window or switched off, with the game's word "
                 "and without; a load begun from a menu ends it",
           wrong.empty() && load.lastUp < 1450.0 && !flatWrong && blind.up == 0.0,
           "%d runs, wrong: %s; the load's menu gone at %.0f ms, from the flat main menu (its world gone at 5000) at %.0f; %d of 2 of those wrong; with nothing to go by up %.0f ms", n,
           wrong.empty() ? "none" : wrong.c_str(), load.lastUp, flatLast, flatWrong, blind.up);
}

void RowSigns() {
    const auto noWord = [](menustate::In& in) { in.wordRead = in.word = false; };
    const Seen pause = Watch(6000.0, [&](menustate::In& in, double t) {
        noWord(in);
        in.escape = Within(t, 1000.0, 1100.0);
        in.blurred = Within(t, 1050.0, 4000.0);
    });
    const Seen still = Watch(6000.0, [&](menustate::In& in, double t) {
        noWord(in);
        in.blurred = in.still = Within(t, 1000.0, 4000.0);
    });
    const Seen main = Watch(6000.0, [&](menustate::In& in, double) {
        noWord(in);
        in.soldier = false, in.pictures = -1, in.world = 1;
    });
    const Seen respawn = Watch(6000.0, [&](menustate::In& in, double t) {
        noWord(in);
        in.soldier = !Within(t, 1000.0, 1900.0);
    });
    // The word proven by the main menu, and at 0 in the pause menu.
    const Seen against = Watch(
        6000.0,
        [](menustate::In& in, double t) {
            in.escape = Within(t, 1000.0, 1100.0);
            in.blurred = Within(t, 1050.0, 4000.0);
            in.still = Within(t, 1300.0, 4000.0);
        },
        Proven());
    const Seen blink = Watch(6000.0, [&](menustate::In& in, double t) {
        noWord(in);
        in.escape = Within(t, 1000.0, 1100.0);
        in.blurred = Within(t, 1050.0, 4000.0) && !Within(t, 2000.0, 2030.0);
        in.still = Within(t, 1300.0, 4000.0);
    });
    const Seen flick = Watch(3000.0, [](menustate::In& in, double t) { in.word = in.blurred = Within(t, 1000.0, 1040.0); }, Proven());
    const bool ok = pause.up > 2700.0 && pause.lastUp < 4070.0 && still.up > 2700.0 && main.firstUp > 2500.0 && main.firstUp < 2700.0 && respawn.up == 0.0 && against.up > 2500.0 &&
                    against.against == 1 && blink.changes == 2 && flick.up == 0.0;
    Report("m3", "without the word the signs together: the blur and Escape, or the blur and the arms still; no soldier with the main menu's world there 2.5 s; the word at 0 through a pause menu: every other "
                 "sign, said once; a blink of 30 ms or 40 ms of a sign changes nothing",
           ok, "Escape and blur up %.0f ms, blur and still %.0f, no soldier from %.0f, 0.9 s without one %.0f, against the word %.0f (said %d), a blink %d changes, 40 ms %.0f ms", pause.up,
           still.up, main.firstUp, respawn.up, against.up, against.against, blink.changes, flick.up);
}

// ---- menunav ----
struct Event {
    double at;
    bool press;
    uint8_t key;
};
struct Keys {
    std::vector<Event> events;
    bool overlap = false;
    uint8_t down = 0;
    int Presses(uint8_t key) const {
        int n = 0;
        for (const Event& e : events)
            n += e.press && e.key == key;
        return n;
    }
    int All() const {
        int n = 0;
        for (const Event& e : events)
            n += e.press;
        return n;
    }
    double First(uint8_t key) const {
        for (const Event& e : events)
            if (e.press && e.key == key)
                return e.at;
        return -1.0;
    }
};
template <class Fill>
Keys Nav(double ms, Fill fill) {
    Keys k;
    menunav::State s;
    for (double t = 0.0; t < ms; t += kFrame) {
        menunav::In in;
        in.nowMs = static_cast<unsigned long long>(kStart + t);
        in.menu = true;
        fill(in, t);
        const menunav::Out o = menunav::Step(s, in);
        if (o.release) {
            k.overlap |= k.down != o.release;
            k.down = 0;
            k.events.push_back({t, false, o.release});
        }
        if (o.press) {
            k.overlap |= k.down != 0 || o.press == o.release;
            k.down = o.press;
            k.events.push_back({t, true, o.press});
        }
    }
    return k;
}

void RowSticks() {
    std::string wrong;
    struct Way {
        float x, y;
        uint8_t key;
    };
    const Way ways[] = {{0.0f, 1.0f, menunav::kScanUp}, {0.1f, -0.9f, menunav::kScanDown}, {-0.8f, 0.3f, menunav::kScanLeft}, {0.9f, 0.0f, menunav::kScanRight}};
    for (int stick = 0; stick < 2; ++stick)
        for (const Way& w : ways) {
            const auto push = [&](menunav::In& in, bool on) {
                (stick ? in.lx : in.x) = on ? w.x : 0.0f;
                (stick ? in.ly : in.y) = on ? w.y : 0.0f;
            };
            const Keys flick = Nav(1500.0, [&](menunav::In& in, double t) { push(in, Within(t, 500.0, 650.0)); });
            const Keys held = Nav(3000.0, [&](menunav::In& in, double t) { push(in, Within(t, 500.0, 2100.0)); });
            // (Held 1.6 s: at 0, 0.5, 0.75, 1.0, 1.25 and 1.5 s of it.)
            if (flick.Presses(w.key) != 1 || flick.All() != 1 || flick.down || flick.overlap || held.Presses(w.key) != 6 || held.All() != 6 || held.down || held.overlap)
                wrong += std::string(stick ? " left stick " : " right stick ") + menunav::KeyWord(w.key) + " " + std::to_string(flick.All()) + "/" + std::to_string(held.All());
        }
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const Keys weak = Nav(3000.0, [](menunav::In& in, double t) {
        in.y = 0.6f * static_cast<float>(std::sin(t / 200.0));
        in.lx = 0.6f;
    });
    const Keys bad = Nav(2000.0, [&](menunav::In& in, double) { in.y = in.lx = nan; });
    // Down, then right with no middle between: nothing till it's back; both sticks at once: one key at a time.
    const Keys turned = Nav(900.0, [](menunav::In& in, double t) {
        in.y = Within(t, 400.0, 600.0) ? -1.0f : 0.0f;
        in.x = t >= 600.0 ? 1.0f : 0.0f;
    });
    const Keys both = Nav(4000.0, [](menunav::In& in, double t) {
        in.y = Within(t, 400.0, 3000.0) ? -1.0f : 0.0f;
        in.ly = Within(t, 420.0, 3000.0) ? 1.0f : 0.0f;
    });
    const Keys flicks = Nav(1500.0, [](menunav::In& in, double t) { in.y = Within(t, 400.0, 500.0) || Within(t, 600.0, 700.0) ? -1.0f : Within(t, 800.0, 900.0) ? 1.0f : 0.0f; });
    Report("m4", "each stick, each way: a flick one step, held 1.6 s six; nothing under 0.7 nor by a NaN; another way only through the middle; one key at a time, each let go",
           wrong.empty() && !weak.All() && !bad.All() && turned.All() == 1 && !both.overlap && !both.down && flicks.Presses(menunav::kScanDown) == 2 &&
               flicks.Presses(menunav::kScanUp) == 1,
           "wrong:%s; weak %d, NaN %d, turned %d, both sticks %d with%s overlap, three flicks %d down %d up", wrong.empty() ? " none" : wrong.c_str(), weak.All(), bad.All(),
           turned.All(), both.All(), both.overlap ? "" : "out", flicks.Presses(menunav::kScanDown), flicks.Presses(menunav::kScanUp));
}

void RowButtons() {
    const uint8_t enter = menunav::kScanEnter, escape = menunav::kScanEscape;
    const Keys a = Nav(3000.0, [](menunav::In& in, double t) { in.a = Within(t, 500.0, 2500.0); });
    const Keys click = Nav(3000.0, [](menunav::In& in, double t) { in.click = Within(t, 500.0, 620.0); });
    const Keys recenter = Nav(3000.0, [](menunav::In& in, double t) { in.click = Within(t, 500.0, 1700.0); });
    const Keys b = Nav(3000.0, [](menunav::In& in, double t) { in.b = Within(t, 500.0, 620.0); });
    const Keys bHeld = Nav(4000.0, [](menunav::In& in, double t) { in.b = Within(t, 500.0, 2200.0); });
    const Keys ctrl = Nav(3000.0, [](menunav::In& in, double t) {
        in.b = Within(t, 500.0, 620.0);
        in.modifier = true;
    });
    const Keys early = Nav(3000.0, [](menunav::In& in, double t) { in.a = in.click = in.b = Within(t, 50.0, 200.0); });
    // The pick right on a step: the step's key is let go first, and the pick isn't lost to the next step.
    const Keys quick = Nav(3000.0, [](menunav::In& in, double t) {
        in.y = Within(t, 500.0, 1200.0) ? -1.0f : 0.0f;
        in.a = Within(t, 540.0, 700.0);
    });
    const bool ok = a.Presses(enter) == 1 && a.All() == 1 && std::fabs(a.First(enter) - 500.0) < 20.0 && !a.down && click.Presses(enter) == 1 && click.First(enter) >= 620.0 &&
                    click.First(enter) < 640.0 && !recenter.All() && b.Presses(escape) == 1 && b.All() == 1 && b.First(escape) >= 620.0 && !bHeld.All() && !ctrl.All() &&
                    !early.All() && quick.Presses(enter) == 1 && !quick.overlap && quick.Presses(menunav::kScanDown) == 2;
    Report("m5", "A picks once as it goes down; the click as it's let go, held for the recenter nothing; B tapped a level back, held or with Ctrl down nothing; nothing in a menu's "
                 "first quarter second; a pick on the heels of a step isn't lost",
           ok, "A %d, click %d, held %d, B %d, B held %d, B with Ctrl %d, too early %d, a pick after a step %d", a.All(), click.All(), recenter.All(), b.All(), bHeld.All(),
           ctrl.All(), early.All(), quick.Presses(enter));
}

void RowHeldIn() {
    // Everything held from play into the menu (it comes at 1 s), let go at 3 s: nothing; then each works.
    const Keys held = Nav(7000.0, [](menunav::In& in, double t) {
        in.menu = t >= 1000.0;
        in.a = t < 3000.0 || Within(t, 4000.0, 4100.0);
        in.b = t < 3000.0 || Within(t, 5000.0, 5100.0);
        in.click = t < 3000.0;
        in.y = t < 3000.0 || Within(t, 6000.0, 6100.0) ? 1.0f : 0.0f;
        in.lx = t < 3000.0 ? 1.0f : 0.0f;
    });
    // The menu goes with a key just down.
    const Keys gone = Nav(2000.0, [](menunav::In& in, double t) {
        in.menu = t < 530.0;
        in.a = Within(t, 500.0, 900.0);
        in.y = t >= 520.0 ? -1.0f : 0.0f;
    });
    const Keys play = Nav(20000.0, [](menunav::In& in, double t) {
        in.menu = false;
        in.a = std::fmod(t, 700.0) < 200.0, in.b = std::fmod(t, 900.0) < 300.0, in.click = std::fmod(t, 1100.0) < 100.0;
        in.x = static_cast<float>(std::sin(t / 300.0)), in.ly = static_cast<float>(std::cos(t / 170.0));
    });
    const bool ok = held.All() == 3 && held.First(menunav::kScanEnter) >= 4000.0 && held.First(menunav::kScanEscape) >= 5100.0 && held.First(menunav::kScanUp) >= 6000.0 &&
                    gone.All() == 1 && !gone.down && gone.events.back().at < 560.0 && play.events.empty();
    Report("m6", "held from play into the menu: nothing till let go, then each works; the menu gone with a key down: let go the next frame, nothing after; in play no key ever", ok,
           "%d keys (Enter at %.0f, Escape %.0f, up %.0f ms); gone: let go at %.0f ms; in play %zu", held.All(), held.First(menunav::kScanEnter), held.First(menunav::kScanEscape),
           held.First(menunav::kScanUp), gone.events.empty() ? -1.0 : gone.events.back().at, play.events.size());
}

void RowGates() {
    menunav::Gates g;
    constexpr unsigned long long kA = 11, kFire = 0x1234567800000001ull, kMove = 13;
    std::string wrong;
    const auto want = [&](const char* what, bool got, bool expected) {
        if (got != expected)
            wrong += std::string(wrong.empty() ? "" : "; ") + what;
    };
    want("a press in play", g.Pass(kA, false, true), true);
    want("carried into the menu", g.Pass(kA, true, true), false);
    want("the trigger in the menu", g.Pass(kFire, true, true, true), true);
    want("asked again the same frame", g.Pass(kFire, true, true, true), true);
    want("the stick in the menu", g.PassStick(kMove, true, 0.0f, -1.0f), false);
    want("A held as it goes", g.Pass(kA, false, true), false);
    want("the trigger held as it goes", g.Pass(kFire, false, true, true), false);
    want("the stick held as it goes", g.PassStick(kMove, false, 0.0f, -1.0f), false);
    want("... half back", g.PassStick(kMove, false, 0.0f, -0.5f), false);
    want("... in the middle", g.PassStick(kMove, false, 0.0f, -0.1f), true);
    want("... pushed again", g.PassStick(kMove, false, 0.0f, -1.0f), true);
    want("A let go", g.Pass(kA, false, false), false);
    want("A pressed again", g.Pass(kA, false, true), true);
    want("the trigger still held", g.Pass(kFire, false, true, true), false);
    g.Pass(kFire, false, false, true);
    want("the trigger pulled again", g.Pass(kFire, false, true, true), true);
    // Let go in the menu, nothing waits after it.
    g.Pass(kA, true, false);
    want("a fresh press after the menu", g.Pass(kA, false, true), true);
    // Never a menu: every button as read, for as long as you like.
    menunav::Gates p;
    int changed = 0;
    for (int i = 0; i < 100000; ++i) {
        const bool down = (i * 2654435761u >> 13 & 3) == 0;
        changed += p.Pass(1 + i % 12, false, down) != down;
        changed += !p.PassStick(20 + i % 2, false, static_cast<float>(i % 7) / 6.0f, 0.4f);
    }
    // More buttons than places: none lost in play, none let through in a menu.
    menunav::Gates full;
    for (int i = 0; i < 40; ++i)
        want("past the last place", full.Pass(100 + i, false, true) && !full.Pass(100 + i, true, true), true);
    Report("m7", "play's gates: nothing of play in a menu but the trigger's click, nothing held as it goes till let go (a stick till the middle); in play every button and stick as read",
           wrong.empty() && !changed, "wrong: %s; changed in play %d of 200000", wrong.empty() ? "none" : wrong.c_str(), changed);
}

void RowGrips() {
    // The menu from 1 s to menuTo.
    const auto run = [](auto grip, double menuTo, double ms) {
        std::vector<float> out;
        menunav::Grip g;
        for (double t = 0.0; t < ms; t += kFrame)
            out.push_back(menunav::StepGrip(g, Within(t, 1000.0, menuTo), true, static_cast<float>(grip(t)), static_cast<unsigned long long>(kStart + t)));
        return out;
    };
    const auto at = [](const std::vector<float>& v, double t) { return v[static_cast<size_t>(t / kFrame) + 1]; };
    // Closed round the gun, opened in the menu, closed again 0.8 s after it: never let go.
    const auto held = run([](double t) { return t < 2000.0 || t >= 5800.0 ? 0.9 : 0.0; }, 5000.0, 9000.0);
    float least = 1.0f;
    for (float v : held)
        least = std::min(least, v);
    // Opened and never closed: 2 s after the menu as it is.
    const auto dropped = run([](double t) { return t < 2000.0 ? 0.9 : 0.0; }, 5000.0, 9000.0);
    // An empty hand squeezed in the menu: open till it opens (at 5.5 s); squeezed at 6 s: a new squeeze.
    const auto empty = run([](double t) { return Within(t, 3000.0, 5500.0) || t >= 6000.0 ? 1.0 : 0.0; }, 5000.0, 9000.0);
    // ... still squeezed 4 s after the menu: nothing, till it opens at 9 s; squeezed at 9.5 s: a new squeeze.
    const auto resting = run([](double t) { return Within(t, 3000.0, 9000.0) || t >= 9500.0 ? 1.0 : 0.0; }, 5000.0, 10000.0);
    float most = 0.0f;
    for (double t = 0.0; t < 9400.0; t += kFrame)
        most = std::max(most, at(resting, t));
    const auto wave = [](double t) { return 0.5 + 0.5 * std::sin(t / 90.0); };
    const auto play = run(wave, 0.0, 9000.0);
    int changed = 0;
    size_t i = 0;
    for (double t = 0.0; t < 9000.0; t += kFrame)
        changed += play[i++] != static_cast<float>(wave(t));
    menunav::Grip gone;
    const float notRead = menunav::StepGrip(gone, true, false, 0.0f, 5);
    Report("m8", "the grips: a gun held as the menu came is held through it and 2 s after, however the hand opens; an empty hand squeezed in it takes nothing; in play as read",
           least == 0.9f && at(dropped, 6900.0) == 0.9f && at(dropped, 7100.0) == 0.0f && at(empty, 5400.0) == 0.0f && at(empty, 6050.0) == 1.0f && most == 0.0f && at(resting, 9600.0) == 1.0f && !changed && notRead == 0.0f,
           "the least %.2f; 1.9 s after %.2f, 2.1 s after %.2f; the empty hand %.2f then %.2f, squeezed on for 4 s %.2f at most; changed in play %d", least, at(dropped, 6900.0), at(dropped, 7100.0), at(empty, 5400.0),
           at(empty, 6050.0), most, changed);
}

// ---- pauseguard, with pausemenu's own step ----
struct Hold {
    int opened = 0;
    std::vector<pauseguard::No> refused;
};
template <class Fill>
Hold Guard(double ms, Fill fill) {
    Hold h;
    pauseguard::State s;
    pausemenu::State p;
    for (double t = 0.0; t < ms; t += kFrame) {
        pauseguard::In in;
        in.nowMs = static_cast<unsigned long long>(kStart + t);
        fill(in, t);
        const pauseguard::No no = pauseguard::Step(s, in);
        pausemenu::In m;
        m.nowMs = in.nowMs, m.b = in.b, m.front = true;
        m.careful = no == pauseguard::No::kNone ? pausemenu::Why::kNone
                                                : static_cast<pausemenu::Why>(static_cast<int>(pausemenu::Why::kTrigger) + static_cast<int>(no) - 1);
        const pausemenu::Out o = pausemenu::Step(p, m);
        h.opened += o.press;
        if (o.press)
            pauseguard::Opened(s, in.nowMs);
        if (o.refused >= pausemenu::Why::kTrigger) {
            h.refused.push_back(no);
            pauseguard::Refused(s, in.nowMs);
        }
    }
    return h;
}

void RowGuard() {
    using pauseguard::No;
    // The owner's 17: the nearest pull 5.5 s before the menu opened, the hand still or drifting (0.1 m/s), once a wave of 0.37 m 1.9 s before it (0.9 m/s).
    const Hold owner = Guard(12000.0, [](pauseguard::In& in, double t) {
        in.b = Within(t, 6000.0, 7700.0);
        in.trigger = Within(t, 1700.0, 2000.0) ? 1.0f : 0.0f;
        in.speed = Within(t, 5400.0, 5800.0) ? 0.9f : 0.1f;
    });
    const auto fight = [](int what, bool twice) {
        return Guard(12000.0, [=](pauseguard::In& in, double t) {
            in.b = Within(t, 2000.0, 4000.0) || (twice && Within(t, 4500.0, 6200.0));
            in.trigger = what == 0 && Within(t, 2300.0, 2500.0) ? 1.0f : 0.1f;
            in.speed = what == 1 && Within(t, 2000.0, 6000.0) ? 1.6f : 0.2f;
            in.blurred = what == 2 && t < 8000.0;
        });
    };
    bool each = true, again = true;
    const No whys[] = {No::kTrigger, No::kHand, No::kHurt};
    for (int i = 0; i < 3; ++i) {
        const Hold once = fight(i, false), twice = fight(i, true);
        each &= !once.opened && once.refused.size() == 1 && once.refused[0] == whys[i];
        again &= twice.opened == 1 && twice.refused.size() == 1;
    }
    // Firing on through both holds: neither; the third, quiet: opens.
    const Hold firing = Guard(12000.0, [](pauseguard::In& in, double t) {
        in.b = Within(t, 1000.0, 3000.0) || Within(t, 3500.0, 5500.0) || Within(t, 6000.0, 7700.0);
        in.trigger = t < 5600.0 && std::fmod(t, 400.0) < 200.0 ? 1.0f : 0.0f;
    });
    const Hold menu = Guard(6000.0, [](pauseguard::In& in, double t) {
        in.menu = t < 4900.0;
        in.b = Within(t, 3000.0, 4700.0);
        in.trigger = 1.0f, in.speed = 3.0f, in.blurred = true;
    });
    const Hold off = Guard(6000.0, [](pauseguard::In& in, double t) {
        in.on = false;
        in.b = Within(t, 3000.0, 4700.0);
        in.trigger = 1.0f;
    });
    // A menu nobody can tell (menustate 0, a seat with its word not read): opened at 4.5 s, its blur from then to its closing; closed by the next hold, a click of the trigger in
    // it or not. In a fight after it, refused as ever.
    const Hold blind = Guard(20000.0, [](pauseguard::In& in, double t) {
        in.b = Within(t, 3000.0, 4700.0) || Within(t, 8000.0, 9700.0) || Within(t, 14000.0, 15700.0);
        in.blurred = Within(t, 4550.0, 9550.0) || Within(t, 13000.0, 16000.0);
        in.trigger = Within(t, 7500.0, 7700.0) ? 1.0f : 0.0f;
    });
    const bool blindOk = blind.opened == 2 && blind.refused.size() == 1 && blind.refused[0] == No::kHurt;
    Report("m9", "B held: a hold like the owner's 17 opens; a trigger pulled within 2 s, a fast hand or the game's blur refuses, said once a hold; held again with the triggers let go it "
                 "opens, whatever the hand and the blur; in a menu never refused, nor the hold that closes one that can't be told; pauseguard 0 never",
           owner.opened == 1 && owner.refused.empty() && each && again && firing.refused.size() == 2 && firing.opened == 1 && menu.opened == 1 && menu.refused.empty() && off.opened == 1 && blindOk,
           "like his %d opened, %zu refused; each sign %s, again %s; firing %zu refused %d opened; a menu %d; off %d; one not told %d opened and closed, %zu refused after", owner.opened, owner.refused.size(), each ? "refuses" : "NOT",
           again ? "opens" : "NOT", firing.refused.size(), firing.opened, menu.opened, off.opened, blind.opened, blind.refused.size());
}

void RowControllers() {
    const char* what = "every controller has the menus: something to pick with, a stick or a pad to move with, a way back";
    const std::string input = ReadText("src\\input.cpp");
    if (input.empty()) {
        Skip("m10", what);
        return;
    }
    // The ones with a list of their own in input.cpp.
    const char* own[] = {"Suggest(\"/interaction_profiles/valve/index_controller\"", "Suggest(\"/interaction_profiles/oculus/touch_controller\"",
                         "std::vector<std::pair<XrAction, const char*>> frame = {"};
    std::string wrong;
    int families = 0;
    for (const char* start : own) {
        const size_t at = input.find(start), end = at == std::string::npos ? at : input.find("}}", at);
        const std::string list = at == std::string::npos ? "" : input.substr(at, end - at);
        ++families;
        if (!Has(list, "{g_jump, \"/user/hand/right/input/a/click\"}") || !Has(list, "{g_crouch, \"/user/hand/right/input/b/click\"}") || !Has(list, "{g_turn, ") ||
            !Has(list, "{g_move, ") || !Has(list, "{g_recenter, "))
            wrong += std::string(" ") + start;
    }
    // The rest (xrprofiles.h): B, or the use button where the name says there is none (input.cpp's g_haveB).
    for (const auto& p : xrprofiles::kProfiles) {
        bool pick = false, move = false, b = false, use = false;
        for (int i = 0; i < p.count; ++i) {
            pick |= p.binding[i].action == xrprofiles::kRecenter;
            move |= p.binding[i].action == xrprofiles::kTurn;
            b |= p.binding[i].action == xrprofiles::kCrouch;
            use |= p.binding[i].action == xrprofiles::kUse;
        }
        const bool saysNone = std::strstr(p.path, "vive_controller") || std::strstr(p.path, "motion_controller");
        ++families;
        if (!pick || !move || (saysNone ? b || !use : !b))
            wrong += std::string(" ") + p.path;
    }
    Report("m10", what, wrong.empty(), "%d families, wrong:%s", families, wrong.empty() ? " none" : wrong.c_str());
}

void RowWiring() {
    const char* what =
        "the wiring: one look a frame before the controllers are read; the gates on every button, stick, trigger and grip of play; the menu's keys let go with the rest; the words";
    const std::string input = ReadText("src\\input.cpp"), skin = ReadText("src\\skin.cpp"), state = ReadText("src\\menustate.cpp"), overlay = ReadText("src\\overlay.cpp");
    if (input.empty() || skin.empty() || state.empty() || overlay.empty()) {
        Skip("m11", what);
        return;
    }
    std::string wrong;
    const auto want = [&](const char* name, bool ok) {
        if (!ok)
            wrong += std::string(wrong.empty() ? "" : "; ") + name;
    };
    const size_t sync = input.find("void Sync("), look = input.find("menustate::Look(", sync), read = input.find("xrSyncActions(", sync);
    want("the look before the read", look != std::string::npos && look < read);
    const size_t grips = input.find("menunav::StepGrip(g_menuGrips[0]", sync), keep = input.find("        KeepGrips();", sync);
    want("the grips before gripkeep", grips != std::string::npos && grips < keep);
    want("the mapping loop", Has(input, "down = trigger ? down && !MenuHeld(*m.action) : MenuGate(*m.action, down);"));
    const size_t a = input.find("            aAsRead = down;"), gate = input.find("MenuGate(*m.action, down)"), aAsX = input.find("            AAsX(down, seated);");
    want("A read raw, then gated, then X's", a != std::string::npos && a < gate && gate < aAsX);
    want("the seats' buttons", Has(input, "return MenuGate(action, XR_SUCCEEDED("));
    want("the sticks", Has(input, "return g_menuGates.PassStick(") && Has(input, "XrVector2f turnNow = StickAsRead(session, g_turn);"));
    want("the click's jump", Has(input, "out.jump = MenuGate(g_recenter, held || out.jump) && out.jump;"));
    want("X", Has(input, "bool x = MenuGate(g_reload, "));
    const size_t release = input.find("void ReleaseAll(");
    want("let go with the rest", input.find("menunav::LetGo(g_menuNav)", release) < input.find("\n}\n", release));
    want("the words", Has(skin, "if (menuWords.Read(line))") && Has(skin, "menuWords.Done();"));
    want("the window's own word", Has(state, "GetWindowLongW(w, 0)") && Has(state, "its == static_cast<uint32_t>(reinterpret_cast<uintptr_t>(w))"));
    const size_t hint = state.find("if (in.word || in.blurred || !in.soldier || g_state.up) {"), front = state.find("GetForegroundWindow()");
    want("Windows asked only on a hint", hint != std::string::npos && hint < front && state.find("GetForegroundWindow()", front + 1) == std::string::npos);
    want("the mod's Escape told", Has(input, "        menustate::NoteEscape();\n        Log(\"Input: B held"));
    want("the mod's Escape told to the guard", Has(input, "pauseguard::Opened(g_pauseGuard, in.nowMs);"));
    want("menustate 0 without the guard", Has(input, "g_pauseGuardOn.load(std::memory_order_relaxed) && menustate::On();"));
    want("menubuttons 0 without the trackpad's hold", Has(input, "if (!g_haveB && g_menuButtonsOn.load(std::memory_order_relaxed))"));
    want("a film by its own word, asked on a hint", Has(state, "(in.word || in.blurred || !in.soldier || g_state.up) && filmrun::Read() == filmsign::Game::kPlays"));
    want("the world", Has(state, "in.world = ground::LevelThere();"));
    want("no orange key in a menu", Has(overlay, "if (!menustate::Up() && (g_blurredPictures"));
    Report("m11", what, wrong.empty(), "wrong: %s", wrong.empty() ? "none" : wrong.c_str());
}

void RowTime() {
    menustate::State s = Proven();
    menunav::State nav;
    menunav::Gates gates;
    menunav::Grip grips[2];
    pauseguard::State guard;
    constexpr int kFrames = 200000;
    volatile int sink = 0;
    static uint32_t memory[8] = {};
    double us = 1e9;  // (the best of ten runs of it: the PC may be busy with something else)
    auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < kFrames; ++i) {
        const unsigned long long now = 100000 + i * 14ull;
        menustate::In in;
        in.nowMs = now, in.front = in.soldier = in.wordRead = true, in.pictures = 2;
        // (What Look reads of the game in play: the soldier by four pointers, the world, the word, each guarded; the clock and the module asked.)
        uint32_t read = 0;
        for (int r = 0; r < 6; ++r)
            sink = sink + guardread::Read(reinterpret_cast<uintptr_t>(&memory[(i + r) & 7]), &read, sizeof(read)) + static_cast<int>(read);
        sink = sink + (GetModuleHandleW(nullptr) != nullptr) + static_cast<int>(GetTickCount64() & 1);
        sink = sink + menustate::Judge(s, in).changed;
        for (int b = 0; b < 12; ++b)
            sink = sink + gates.Pass(1 + b, s.up, (i + b) % 50 < 3);
        for (int k = 0; k < 6; ++k)
            sink = sink + gates.PassStick(20 + k % 2, s.up, 0.5f, 0.0f);
        for (menunav::Grip& g : grips)
            sink = sink + (menunav::StepGrip(g, s.paused, true, 0.9f, now) > 0.5f);
        menunav::In n;
        n.nowMs = now;
        sink = sink + menunav::Step(nav, n).press;
        pauseguard::In p;
        p.nowMs = now, p.trigger = 0.1f, p.speed = 0.3f;
        sink = sink + static_cast<int>(pauseguard::Step(guard, p));
        if (i % (kFrames / 10) == kFrames / 10 - 1) {
            const auto end = std::chrono::steady_clock::now();
            us = std::min(us, std::chrono::duration<double, std::micro>(end - start).count() / (kFrames / 10));
            start = end;
        }
    }
    // What menustate.cpp's Look asks of Windows with something that hints at a menu, never in play (m11): said, no part of the pass.
    constexpr int kAsks = 20000;
    const auto asked = std::chrono::steady_clock::now();
    for (int i = 0; i < kAsks; ++i) {
        DWORD pid = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &pid);
        sink = sink + static_cast<int>(pid & 1) + (GetAsyncKeyState(VK_ESCAPE) & 1) + static_cast<int>(GetTickCount64() & 1);
    }
    const double windows = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - asked).count() / kAsks;
    Report("m12", "a frame of play, all the rules and the look's reads: under 1 us", us < 1.0, "%.3f us (Windows asked, only once something hints at a menu: %.1f us more)", us, windows);
}

// ---- menuflat ----
struct Flat {
    int turns = 0;       // to the flat screen
    double first = -1.0; // ms
};
template <class Fill>
Flat Visit(double ms, double hz, Fill fill) {
    Flat r;
    menuflat::State s;
    bool eyes = false;
    for (double t = 0.0; t < ms; t += 1000.0 / hz) {
        menuflat::In in;
        in.nowMs = static_cast<unsigned long long>(kStart + t);
        in.world = 1;
        in.fov = 0.96f;
        in.eyes = eyes;
        fill(in, t);
        if (in.soldier)
            eyes = in.eyes = true;  // (PollHotkeys: the two eyes as the soldier is in)
        eyes = in.eyes;
        if (menuflat::Step(s, in)) {
            ++r.turns;
            r.first = r.first < 0.0 ? t : r.first;
            eyes = false;
        }
    }
    return r;
}

void RowFlat() {
    // 2026-12-22, 14:56:00: a level, EXIT TO MENU, its world gone at 1.0 s, the menu's there at 13.4, its camera of 25 degrees; menustate.h's menu 2.5 s after.
    const auto leave = [](menuflat::In& in, double t, bool camera) {
        in.soldier = t < 900.0;
        in.world = t < 1000.0 ? 1 : t < 5300.0 ? 0 : t < 5400.0 ? 1 : t < 13400.0 ? 0 : 1;  // (a world between the two for a tenth of a second)
        in.word = true;
        in.menu = t < 900.0 ? false : t >= 13400.0 + 2600.0;
        in.fov = !in.world ? 0.0f : t < 13400.0 ? 0.96f : camera ? 0.4363f : 0.0f;
    };
    std::string said;
    bool good = true;
    for (double hz : {30.0, 72.0, 144.0}) {
        const Flat with = Visit(60000.0, hz, [&](menuflat::In& in, double t) { leave(in, t, true); });
        const Flat without = Visit(60000.0, hz, [&](menuflat::In& in, double t) { leave(in, t, false); });
        // (F8 pressed at 20 s: the two eyes again, and left so.)
        const Flat key = Visit(60000.0, hz, [&](menuflat::In& in, double t) { leave(in, t, true); if (t >= 20000.0) in.eyes = true; });
        good = good && with.turns == 1 && with.first >= 13400.0 && with.first < 13400.0 + 250.0 && without.turns == 1 && without.first < 13400.0 + 2800.0 && key.turns == 1;
        char line[160];
        std::snprintf(line, sizeof(line), "%s%.0f a second: %.0f ms after the menu's world came, by the word alone %.0f, with F8 after it %d turn", said.empty() ? "" : "; ", hz,
                      with.first - 13400.0, without.first - 13400.0, key.turns);
        said += line;
    }
    Report("m13", "EXIT TO MENU: the flat screen at once, once a visit", good, "%s", said.c_str());
    // Two missions one after the other from the menu: each visit its own turn.
    const Flat twice = Visit(120000.0, 72.0, [&](menuflat::In& in, double t) { leave(in, std::fmod(t, 60000.0), true); });
    // The first visit, before any mission (the view flat already): nothing.
    const Flat start = Visit(20000.0, 72.0, [](menuflat::In& in, double t) { in.world = t < 8000.0 ? 0 : 1; in.word = true; in.fov = 0.4363f; in.menu = t > 10600.0; });
    Report("m13b", "each visit its turn; none as the game starts, flat already", twice.turns == 2 && start.turns == 0, "%d of 2, %d", twice.turns, start.turns);
    // Never: a death's menu in the same world; a level's load, 2.3 s without a soldier, the word still 1; an opening film over a narrow camera; a narrow camera with the
    // word 0 (a level's own opening shot); a long scope; the world not known; the word of weapon.txt.
    const Flat death = Visit(30000.0, 72.0, [](menuflat::In& in, double t) { in.world = t < 2000.0 ? 0 : 1; in.soldier = Within(t, 4000.0, 10000.0); in.word = in.menu = t >= 11000.0; in.fov = t > 12000.0 ? 0.4363f : 0.96f; });
    const Flat load = Visit(30000.0, 72.0, [](menuflat::In& in, double t) { in.soldier = t < 1000.0 || t >= 14300.0; in.world = Within(t, 1100.0, 12000.0) ? 0 : 1; in.word = true; });
    const Flat film = Visit(60000.0, 72.0, [](menuflat::In& in, double t) { in.soldier = t < 1000.0 || t >= 50000.0; in.world = Within(t, 1100.0, 9000.0) ? 0 : 1; in.word = true; in.film = Within(t, 9000.0, 49000.0); in.fov = Within(t, 9000.0, 49000.0) ? 0.4363f : 0.96f; });
    const Flat shot = Visit(30000.0, 72.0, [](menuflat::In& in, double t) { in.soldier = t < 1000.0 || t >= 20000.0; in.world = Within(t, 1100.0, 9000.0) ? 0 : 1; in.fov = 0.3f; });
    const Flat scope = Visit(30000.0, 72.0, [](menuflat::In& in, double) { in.soldier = true; in.fov = 0.09f; in.word = true; });
    const Flat unknown = Visit(60000.0, 72.0, [&](menuflat::In& in, double t) { leave(in, t, true); in.world = -1; });
    const Flat off = Visit(60000.0, 72.0, [&](menuflat::In& in, double t) { leave(in, t, true); in.on = false; });
    const int never[] = {death.turns, load.turns, film.turns, shot.turns, scope.turns, unknown.turns, off.turns};
    int any = 0;
    for (int n : never)
        any += n;
    Report("m13c", "never: a death, a load, a film, an opening shot, a scope, no world known, menuflat 0", any == 0, "%d %d %d %d %d %d %d", never[0], never[1], never[2], never[3], never[4], never[5],
           never[6]);
    const std::string xr = ReadText("src\\xr_runtime.cpp"), state = ReadText("src\\menustate.cpp"), words = ReadText("src\\menuwords.h");
    if (xr.empty() || state.empty() || words.empty()) {
        Skip("m13w", "menuflat's wiring");
        return;
    }
    const size_t poll = xr.find("void PollHotkeys() {"), step = xr.find("if (menuflat::Step(s_flat, flat)) {", poll), again = xr.find("s_autoStereo = false;", step),
                 eyes = xr.find("if (!s_autoStereo && god::PlayerClientSoldier()) {", poll);
    Report("m13w", "the wiring: a step a frame before the soldier's turn to two eyes, which it lets come again; the word",
           step != std::string::npos && again < eyes && step < again && Has(state, "g_wordNow.store(in.wordRead && in.word") && Has(state, "g_filmNow.store(in.film") &&
               Has(words, "menuflat::g_on.exchange(flat)"),
           "read from src");
}

}  // namespace

int main() {
    RowWord();
    RowNever();
    RowSigns();
    RowSticks();
    RowButtons();
    RowHeldIn();
    RowGates();
    RowGrips();
    RowGuard();
    RowControllers();
    RowWiring();
    RowTime();
    RowFlat();
    std::printf("%d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed;
}
