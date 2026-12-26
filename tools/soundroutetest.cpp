// On which output the mod's sounds play (src/soundroute.h), offline, with made-up outputs: no device opened, no sound played. The sounds' thread is
// played out as src/sounds.cpp runs it (woken by a sound asked for, else by the next look), 10 ms a step.
//   build\soundroutetest.exe

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "../src/soundroute.h"

namespace {

int g_checks = 0, g_failed = 0;
void Check(bool ok, const char* what) {
    ++g_checks;
    if (!ok)
        ++g_failed;
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
}

struct World {
    std::vector<std::wstring> there;  // the outputs
    std::vector<std::wstring> game;   // those the game plays on
    std::wstring fallback;            // Windows' default
    bool opens = true;                // an output can be opened
    double askEvery = 0.0;            // a sound asked for so often (ms); 0: none

    double now = 0.0, asked = -1e9, lastPlay = -1e9;
    soundroute::Route route;
    bool running = false;
    std::wstring on;
    int moves = 0, starts = 0, tries = 0, looks = 0, looksNearASound = 0, played = 0;
    double movedAt = 0.0;

    World() { route.Begin(0.0); }
    static bool In(const std::vector<std::wstring>& l, const std::wstring& id) { return std::find(l.begin(), l.end(), id) != l.end(); }
    soundroute::Outputs Find() const {
        soundroute::Outputs o;
        o.there = there;
        o.fallback = fallback;
        for (const std::wstring& id : there)
            if (In(game, id) || (running && on == id))
                o.heard.insert(id == fallback ? o.heard.begin() : o.heard.end(), id);
        return o;
    }
    bool Start(const std::wstring& to, bool isGame) {
        ++tries;
        if (!opens || there.empty() || (!to.empty() && !In(there, to))) {
            running = false;
            route.Failed(now);
            return false;
        }
        running = true, on = to, ++starts, movedAt = now;
        route.Started(now, to, isGame);
        return true;
    }
    // As src/sounds.cpp's Start() without a wish, at a play.
    void StartAtPlay() {
        const soundroute::Outputs o = Find();
        Start(!o.heard.empty() ? o.heard.front() : o.fallback, !o.heard.empty());
    }
    void Run(double ms) {
        for (const double end = now + ms; now < end; now += 10.0) {
            if (askEvery > 0.0 && now - asked >= askEvery) {
                asked = now;
                if (!running && route.MayStart(now))
                    StartAtPlay();
                if (running && In(there, on))
                    lastPlay = now, ++played;
            }
            if (!route.Due(now, asked))
                continue;
            ++looks;
            looksNearASound += now - asked < soundroute::kQuietMs;
            const soundroute::Step s = route.Seen(now, Find());
            if (s.lost)
                running = false;
            if (s.what == soundroute::What::kStay)
                continue;
            moves += s.what == soundroute::What::kMove;
            running = false;
            Start(s.to, s.game);
        }
    }
};

const std::wstring A = L"speakers", B = L"headset", C = L"virtual cable";

}  // namespace

int main() {
    {
        World w;
        w.there = {A, B}, w.fallback = A, w.game = {B};
        w.Run(3000);
        Check(w.running && w.on == B && w.moves == 0, "R1 the game plays elsewhere than Windows' default: started there, not on the default");
        const int looks = w.looks;
        w.Run(600000);
        Check(w.moves == 0 && w.starts == 1 && w.looks - looks <= 121, "R1 ten minutes with nothing changed: not moved, a look every 5 s and no more");
    }
    {
        World w;
        w.there = {A, B}, w.fallback = A;
        w.Run(59000);
        const bool waited = !w.running;
        w.Run(4000);
        const bool onDefault = w.running && w.on == A;
        w.game = {B};
        const double from = w.now;
        w.Run(10000);
        Check(waited && onDefault && w.on == B && w.movedAt - from <= 10000.0, "R1 the game's sound not found for a minute: Windows' default; found then elsewhere: moved there within 10 s");
    }
    {
        World w;
        w.there = {A, B}, w.fallback = A, w.game = {A}, w.askEvery = 200.0;
        w.Run(30000);
        const bool before = w.on == A && w.moves == 0;
        w.fallback = B, w.game = {B};
        const double from = w.now;
        w.Run(12000);
        Check(before && w.on == B && w.moves == 1 && w.movedAt - from <= 10000.0, "R1 the default changed (the game after it) while a sound is asked for every 200 ms: moved within 10 s");
        std::printf("     (moved %.1f s after)\n", (w.movedAt - from) / 1000.0);
        w.Run(120000);
        Check(w.moves == 1, "R1 ... and stays there");
    }
    {
        World w;
        w.there = {A, B}, w.fallback = A, w.game = {A}, w.askEvery = 1000.0;
        w.Run(60000);
        Check(w.looks > 8 && w.looksNearASound == 0, "R1 a sound a second: every look 300 ms or more after the last sound, none held up");
    }
    {
        World w;
        w.there = {A, B}, w.fallback = B, w.game = {B}, w.askEvery = 700.0;
        w.Run(20000);
        w.there = {A}, w.fallback = A, w.game = {};  // the link drops; the game's sound with it
        double from = w.now;
        w.Run(8000);
        Check(w.running && w.on == A && w.movedAt - from <= 7000.0, "R1 the headset's link lost: at once to what is left (Windows' default), no minute's wait");
        w.game = {A};
        w.Run(20000);
        const bool stays = w.on == A;
        w.there = {A, B}, w.fallback = B, w.game = {B};  // and back, seconds later
        from = w.now;
        w.Run(10000);
        Check(stays && w.on == B && w.movedAt - from <= 10000.0, "R1 the link back 28 s later, the game on it again: back within 10 s (it went away, it wasn't left)");
    }
    {
        World w;
        w.there = {A, B, C}, w.fallback = A, w.game = {A, B};
        w.Run(3000);
        const bool first = w.on == A;
        w.Run(900000);
        const int quarter = w.moves;
        w.Run(2700000);
        Check(first && quarter <= 4 && w.moves <= 6, "R1 the game on two outputs at once: moved 4 times at the most in 15 minutes, 6 in an hour (each time it waits twice as long)");
        std::printf("     (moved %d times in 15 minutes, %d in an hour)\n", quarter, w.moves);
    }
    {
        World w;
        w.there = {A, B}, w.fallback = A, w.game = {A};
        w.Run(20000);
        for (int i = 0; i < 40; ++i) {  // an output the game's sound is on for a second now and then
            w.game = {A, B};
            w.Run(700);
            w.game = {A};
            w.Run(5300);
        }
        Check(w.moves <= 1, "R1 a sound of the game's on another output for less than a second now and then: not followed to and fro");
    }
    {
        World w;
        w.there = {A, B}, w.fallback = A, w.game = {A};
        w.Run(20000);
        w.game = {B};
        w.Run(10000);
        const bool there = w.on == B;
        w.game = {A};
        const double from = w.now;
        w.Run(12000);
        Check(there && w.on == A && w.moves == 2 && w.movedAt - from <= 10000.0, "R1 the game moved and back 10 s later: the mod's sounds back within 10 s too");
        w.Run(600000);
        Check(w.moves == 2, "R1 ... and they stay there");
    }
    {
        // Windows' default to the other output and back, the game after it each time: back after 0.5 to 20 s, whatever the looks' moment, a sound a second or none.
        double worst = 0.0;
        int wrong = 0, wandered = 0, runs = 0;
        for (double ask : {0.0, 1000.0})
            for (double phase = 0.0; phase < 5000.0; phase += 500.0)
                for (double away = 500.0; away <= 20000.0; away += 500.0) {
                    World w;
                    w.askEvery = ask;
                    w.there = {A, B}, w.fallback = A, w.game = {A};
                    w.Run(20000 + phase);
                    w.fallback = B, w.game = {B};
                    w.Run(away);
                    w.fallback = A, w.game = {A};
                    const double from = w.now;
                    w.Run(10000);
                    ++runs, wrong += w.on != A;
                    if (w.moves)
                        worst = std::max(worst, w.movedAt - from);
                    const int moves = w.moves;
                    w.Run(180000);
                    wandered += w.on != A || w.moves != moves;
                }
        Check(!wrong && !wandered, "R1 Windows' default (the game after it) changed and back again, 0.5 to 20 s apart: where the game is within 10 s each time, and staying");
        std::printf("     (%d runs, %d wrong after 10 s, %d wandering later, the longest %.1f s)\n", runs, wrong, wandered, worst / 1000.0);
    }
    {
        // The same with the game alone moved (Windows' own list of programs' outputs) and the default never changed: no sign when it's back between two looks.
        double worst = 0.0;
        int wrong = 0;
        for (double phase = 0.0; phase < 5000.0; phase += 500.0)
            for (double away = 500.0; away <= 20000.0; away += 500.0) {
                World w;
                w.there = {A, B}, w.fallback = C, w.game = {A};
                w.Run(20000 + phase);
                w.game = {B};
                w.Run(away);
                w.game = {A};
                const double from = w.now;
                w.Run(70000);
                wrong += w.on != A;
                if (w.moves)
                    worst = std::max(worst, w.movedAt - from);
            }
        Check(!wrong, "R1 the game alone moved and back, the default as it was: on the right output again in 70 s at the most, never left on the other for good");
        std::printf("     (the longest %.1f s)\n", worst / 1000.0);
    }
    {
        World w;
        w.Run(70000);
        w.askEvery = 500.0;
        w.opens = false;
        const int tries = w.tries;
        w.Run(60000);
        Check(!w.running && w.tries - tries >= 5 && w.tries - tries <= 8, "R1 no output at all: nothing played, tried again every 10 s, not at every sound");
        w.there = {A}, w.fallback = A, w.game = {A}, w.opens = true;
        const double from = w.now;
        w.Run(12000);
        Check(w.running && w.on == A && w.movedAt - from <= 10500.0, "R1 ... one plugged in: playing within 10 s");
    }
    {
        soundroute::Dropped d;
        Check(d.Line(0.0).empty(), "R2 none let go: nothing said");
        d.Queue(), d.Queue(), d.Voices();
        const std::string first = d.Line(1000.0);
        int lines = 0;
        for (int i = 0; i < 1000; ++i) {
            d.Voices();
            lines += !d.Line(1000.0 + i * 100.0).empty();
        }
        Check(first.find("not played: 2 (16 already asked for), 1 (16") != std::string::npos && lines == 1, "R2 sounds let go: counted, one line a minute at the most");
    }
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
