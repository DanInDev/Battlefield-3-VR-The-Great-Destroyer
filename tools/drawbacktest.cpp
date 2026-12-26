// A draw from a holster that the game refuses (src/drawback.h, weapon.txt "drawback 1") through holster.h's own frames, without the game:
//   B1  off: exactly as before (the key again at 0.6 s, given up at 1.5 s, the hand empty)
//   B2  on, refused (Swordbreaker's opening walk): the gun he had is back in the hand that reached, at 0.35 s, by either hand, no second key; its line
//   B3  on, the game takes the key: the gun asked for comes, whenever the slot changes within the measured 0.035-0.156 s (and up to 0.3)
//   B4  on, the hand opened before: nothing is put into it; a moment in which the game takes its time: waited for, the gun back at the give-up
//   B6  on, a moment that may have eaten the key (0.4 to 1.4 s of it): the key goes again once it's over and its answer is waited for: the gun asked for if
//       the game takes that one, the one he had if it doesn't
//   B5  on, a give-back the game refuses (an away gun's take): the gun he had back too
// Usage: drawbacktest. The exit code is the number of failed checks.

#define main HolsterTestMain
#include "holstertest.cpp"
#undef main

namespace {

// Rock's kit, the M416 put away; hand i squeezes at the neck, where slot 5's launcher is.
Sim Reach(int i, bool on) {
    Sim s = StowedRock();
    s.set.back = on;
    s.MoveTo(i, kNeckAt[0], kNeckAt[1], kNeckAt[2]);
    s.Run(0.1f);
    s.events.clear(), s.keys.clear();
    s.hand[i].squeeze = 1.0f;
    return s;
}

void Rows() {
    {
        Sim s = Reach(1, false);
        s.Run(2.0f);
        Report("B1", "drawback 0: as before", s.Keys(5) == 2 && s.holder == Holder::kStowed && s.draws == 0 && !s.set.back && !Settings{}.back, "keys %d, draws %d", s.Keys(5), s.draws);
    }
    for (int i = 0; i < 2; ++i) {
        Sim s = Reach(i, true);
        const float at = s.time;
        s.Run(2.0f);
        const Event* e = s.Find(What::kNoSwitch, i);
        const char* names[kSlots] = {"M416"};
        names[5] = "SMAW";
        char line[256] = "";
        if (e)
            Say(*e, names, line, sizeof(line));
        const bool said = std::strstr(line, "the SMAW not drawn: the game refused key 4") && std::strstr(line, "slot 0") && std::strstr(line, i ? "the M416 back in the right hand" : "the M416 back in the left hand");
        Report(i ? "B2r" : "B2l", "refused: the gun he had back at 0.35 s in the hand that reached, no second key, and the line",
               s.Keys(5) == 1 && s.draws == 1 && s.drawnBy == i && s.drawnAt - at > 0.33f && s.drawnAt - at < 0.40f && s.holder == Holder::kHeld && s.trigger == i && said,
               "keys %d, drawn %d by %d at %.2f s; %s", s.Keys(5), s.draws, s.drawnBy, s.drawnAt - at, line);
        // Hung up again, it's an ordinary gun at its shoulder.
        s.MoveTo(i, i ? 0.21f : -0.21f, -0.01f, -0.02f);
        s.Run(0.2f);
        s.hand[i].squeeze = 0.0f;
        s.Run(0.3f);
        Report(i ? "B2R" : "B2L", "... and it's put away again by hand", s.holder == Holder::kStowed && s.stows == 1, "holder %d, stows %d", static_cast<int>(s.holder), s.stows);
    }
    int right = 0, cases = 0;
    for (float t = 0.03f; t <= 0.301f; t += 0.03f) {
        Sim s = Reach(1, true);
        s.Run(t);
        s.gameSlot = 5;
        s.Run(0.7f - t);
        const ArriveOut o = s.Switch(5);
        s.Run(0.5f);
        ++cases;
        right += o.arrival == Arrival::kHand && s.holder == Holder::kHeld && s.trigger == 1 && s.Keys() == 1 && s.Count(What::kNoSwitch) == 0;
    }
    Report("B3", "the game takes the key: the gun asked for", right == cases, "%d of %d", right, cases);
    {
        Sim s = Reach(1, true);
        s.Run(0.2f);
        s.hand[1].squeeze = 0.0f;
        s.Run(2.0f);
        const bool open = s.draws == 0 && s.holder == Holder::kStowed;
        Sim m = Reach(1, true);
        m.Run(0.1f);
        m.m320 = true;
        m.Run(0.5f);
        const bool waits = m.draws == 0 && m.Count(What::kNoSwitch) == 0;
        m.Run(1.2f);
        Report("B4", "an opened hand gets nothing; the game's own moment is waited for", open && waits && m.draws == 1 && m.holder == Holder::kHeld, "open %d, waits %d, draws %d", open, waits, m.draws);
    }
    {
        int came = 0, back = 0, tried = 0, once = 0;
        char worst[96] = "";
        for (float harm = 0.2f; harm <= 1.36f; harm += 0.1f, ++tried)
            for (const bool takes : {true, false}) {
                Sim s = Reach(1, true);
                s.Run(0.05f);
                s.m320 = true;
                s.Run(harm);
                s.m320 = false;
                for (int k = 0; k < 72 && s.Keys(5) < 2; ++k)
                    s.Run(1.0f / 72.0f);
                once += s.Keys(5) == 2;
                if (takes) {
                    s.Run(0.1f);
                    s.gameSlot = 5;
                    s.Run(0.2f);
                    const ArriveOut o = s.Switch(5);
                    s.Run(0.5f);
                    came += o.arrival == Arrival::kHand && s.trigger == 1 && s.Count(What::kNoSwitch) == 0;
                } else {
                    s.Run(0.5f);
                    back += s.draws == 1 && s.drawnBy == 1 && s.Count(What::kNoSwitch) == 1;
                }
                if (s.Keys(5) != 2)
                    std::snprintf(worst, sizeof(worst), "; %.1f s of it: %d keys", harm, s.Keys(5));
            }
        Report("B6", "a moment that may have eaten the key: a second one first, then the gun asked for, or the one he had", came == tried && back == tried && once == 2 * tried,
               "%d and %d of %d%s", came, back, tried, worst);
    }
    for (const bool on : {false, true}) {
        Sim s = Reach(0, on);
        s.st.wait = Wait{};
        s.st.wait.on = s.st.wait.giveBack = true, s.st.wait.side = 0, s.st.wait.slot = 1, s.st.wait.away = 0;
        s.st.away[0].on = true;
        s.st.grip[0].spent = true;
        GiveBackFailed(s.st, 0, "the game said no");
        s.Run(0.2f);
        Report(on ? "B5" : "B5o", on ? "a give-back refused: the gun he had back" : "... and with the word off, as before", on ? s.draws == 1 && s.trigger == 0 : s.draws == 0, "draws %d", s.draws);
    }
}

}  // namespace

int main() {
    g_counted = g_failed = 0;
    Rows();
    std::printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
