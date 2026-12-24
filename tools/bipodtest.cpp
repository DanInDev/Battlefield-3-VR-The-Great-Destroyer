// The bipod by hand (src/bipod.h; #78, #75), without the game. Each check says what a player would feel if it failed.
#include <cmath>
#include <cstdio>
#include <initializer_list>

#include "../src/bipod.h"
#include "../src/bipodrows.h"

namespace {
int g_failed = 0, g_run = 0;
void Check(bool ok, const char* what) {
    ++g_run;
    std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
    g_failed += !ok;
}
bipod::Gun M16() {  // as measured on the M16A4: the legs lie forward under the barrel, and stand straight down
    bipod::Gun g;
    g.hinge[1] = 0.03f, g.hinge[2] = 0.60f;
    g.folded[1] = -0.01f, g.folded[2] = 0.80f;
    g.out[1] = -0.17f, g.out[2] = 0.60f;
    return g;
}
constexpr float kDt = 1.0f / 90.0f;
}

int main() {
    using namespace bipod;
    const Gun g = M16();
    // ---- The legs ----
    {
        Legs s;
        Hand h[2];
        h[0].may = true;
        FeetAt(g, 0.0f, h[0].at);
        h[0].trigger = 1.0f;
        StepLegs(g, h, kDt, s);
        Check(s.side == -1, "1 a trigger already pulled as the hand comes takes nothing");
        h[0].trigger = 0.0f, StepLegs(g, h, kDt, s);
        h[0].trigger = 1.0f;
        const LegsOut took = StepLegs(g, h, kDt, s);
        Check(took.taken == 0 && s.out == 0.0f, "2 a pinch on the folded legs takes them where they are");
        float worst = 0.0f;
        bool stopped = false;
        for (int i = 1; i <= 90; ++i) {
            FeetAt(g, i / 90.0f, h[0].at);
            stopped |= StepLegs(g, h, kDt, s).stopped;
            worst = std::fmax(worst, std::fabs(s.out - i / 90.0f));
        }
        Check(worst < 0.01f && s.out > 0.99f, "3 they follow the hand all the way round, out");
        FeetAt(g, 1.2f, h[0].at);
        stopped |= StepLegs(g, h, kDt, s).stopped;
        Check(s.out == 1.0f && stopped, "4 they stop at straight down, the hand going on");
        FeetAt(g, 0.7f, h[0].at);
        for (int i = 0; i < 3; ++i)
            StepLegs(g, h, kDt, s);
        h[0].trigger = 0.0f;
        const bool letGo = StepLegs(g, h, kDt, s).letGo;
        for (int i = 0; i < 30; ++i)
            StepLegs(g, h, kDt, s);
        Check(letGo && s.out == 1.0f, "5 let go of past half way they snap out");
        FeetAt(g, 1.0f, h[0].at);
        h[0].trigger = 1.0f, StepLegs(g, h, kDt, s);
        FeetAt(g, 0.3f, h[0].at), StepLegs(g, h, kDt, s);
        h[0].trigger = 0.0f;
        for (int i = 0; i < 30; ++i)
            StepLegs(g, h, kDt, s);
        Check(s.out == 0.0f, "6 let go of nearer folded they snap in");
        h[0].at[1] = 0.2f, h[0].at[2] = 0.3f;
        h[0].trigger = 1.0f;
        const LegsOut miss = StepLegs(g, h, kDt, s);
        Check(miss.taken == -1 && miss.missed == 0 && miss.by > kReach, "7 a pinch away from them (at the gun's top) takes nothing");
        h[0].trigger = 0.0f, StepLegs(g, h, kDt, s);
        FeetAt(g, 0.0f, h[0].at), h[0].trigger = 1.0f, StepLegs(g, h, kDt, s);
        FeetAt(g, 0.8f, h[0].at), StepLegs(g, h, kDt, s);
        h[0].may = false;
        for (int i = 0; i < 30; ++i)
            StepLegs(g, h, kDt, s);
        Check(s.side == -1 && s.out == 1.0f, "8 the hand lost: let go of, never left half way");
    }
    // ---- The rest ----
    const float leg = LegLength(g);
    RestIn in;
    in.may = true;
    in.leg = leg;
    in.arm = 0.55f;
    in.dt = kDt;
    in.cast = in.hit = true;
    in.normalY = 1.0f;
    const auto hold = [&](float height, float forward) {  // the trigger hand level behind the hinge
        in.hinge[0] = 0.0f, in.hinge[1] = height, in.hinge[2] = forward;
        in.hand[0] = 0.0f, in.hand[1] = height, in.hand[2] = forward - in.arm;
        in.point[0] = 0.0f, in.point[1] = 0.0f, in.point[2] = forward;
    };
    {
        Rest s;
        hold(leg + 0.05f, 1.0f);
        Check(!StepRest(in, s).planted && !s.on, "9 the feet 5 cm over the ground: in the hands");
        hold(leg - 0.03f, 1.0f);
        Check(StepRest(in, s).planted, "10 lowered onto it: planted");
        float hinge[3];
        HingeOver(s, leg, hinge);
        Check(std::fabs(hinge[1] - leg) < 1e-5f, "11 pushed 3 cm down, its front stays a leg's length up: nothing goes into the ground");
        for (int i = 0; i < 60; ++i)
            StepRest(in, s);
        Check(std::fabs(KickOf(s) - kKick) < 0.01f, "12 planted, a fifth of the kick is left (the game's own supported state)");
        in.hand[1] = leg - 0.20f, in.hand[2] = 1.0f - std::sqrt(in.arm * in.arm - 0.04f);
        in.hinge[1] = leg - 0.20f;
        StepRest(in, s);
        Check(s.on && std::fabs(s.feet[2] - 1.0f) < 1e-4f, "13 the stock lowered 20 cm to aim up: planted still, the feet where they were");
        in.hinge[1] = leg + 0.07f;
        in.two = false;
        StepRest(in, s);
        Check(s.on, "14 one hand's wrist 7 cm up at the front: planted still");
        in.two = true;
        const RestOut off = StepRest(in, s);
        Check(off.lifted && !s.on, "15 two hands raise it 7 cm: lifted off");
        for (int i = 0; i < 90; ++i)
            StepRest(in, s);
        Check(KickOf(s) == 1.0f, "16 in the hands again its whole kick is back");
    }
    {
        Rest s;
        in.two = false;
        hold(leg, 1.0f), StepRest(in, s);
        hold(leg, 1.015f);
        StepRest(in, s);
        Check(s.on && s.feet[2] == 1.0f, "17 the hands 1.5 cm forward: the feet grip");
        hold(leg, 1.20f);
        StepRest(in, s);
        Check(s.on && std::fabs(s.feet[2] - (1.20f - kGrip)) < 1e-3f, "18 pushed 20 cm on: the feet slide with it");
        in.point[1] = 0.04f, StepRest(in, s);
        Check(s.on && s.feet[1] == 0.04f, "19 over a 4 cm step they ride up");
        in.point[1] = -0.60f;
        Check(StepRest(in, s).lifted, "20 over the wall's edge: off it");
        in.normalY = 0.3f, hold(leg, 1.0f);
        Check(!StepRest(in, s).planted, "21 a steep face (73 degrees) isn't stood on");
        in.normalY = 1.0f, in.level = 0.3f;
        Check(!StepRest(in, s).planted, "22 the gun on its side isn't stood on its legs");
        in.level = 1.0f, in.may = false;
        Check(!StepRest(in, s).planted, "23 folded, or no hand on its grip: never planted");
        in.may = true, StepRest(in, s), in.cast = false;
        Check(!StepRest(in, s).lifted && s.on, "24 a frame without the ray's answer changes nothing");
        in.may = false;
        Check(StepRest(in, s).lifted, "25 let go of: off its rest");
    }
    {   // Taken at the hinge itself, where no angle can be told: the swing starts from where the hand leaves it.
        Gun g;
        g.folded[2] = 0.2f, g.out[1] = -0.2f;
        Legs s;
        Hand h[2];
        h[0].may = true;
        StepLegs(g, h, kDt, s);
        h[0].trigger = 1.0f;
        const bool taken = StepLegs(g, h, kDt, s).taken == 0;
        h[0].at[2] = 0.05f, StepLegs(g, h, kDt, s);
        const float first = s.out;
        h[0].at[2] = 0.0f, h[0].at[1] = -0.05f, StepLegs(g, h, kDt, s);
        Check(taken && first == 0.0f && s.out > 0.99f, "25b taken at the hinge: swung a quarter round, they're out");
        int stops = 0;
        for (int i = 0; i < 20; ++i) {  // (a hand trembling 2 mm against the stop)
            h[0].at[2] = i % 2 ? 0.002f : -0.002f;
            stops += StepLegs(g, h, kDt, s).stopped;
        }
        Check(stops <= 1, "25c trembling against their stop: told once at most");
    }
    // The rows (bipodrows.h): each a bipod's size, a real swing, its feet carried by its own legs' turns from folded to out, one a gun and draw.
    for (const bipodrows::Row& r : bipodrows::kRows) {
        Gun g;
        for (int i = 0; i < 3; ++i)
            g.hinge[i] = r.hinge[i], g.folded[i] = r.folded[i], g.out[i] = r.out[i];
        const float leg = LegLength(g);
        float out[3] = {};
        float at = 0.0f;
        for (int i = 0; i < r.legs; ++i) {  // (the legs' own turns of the folded middle, averaged: folded together they splay apart)
            float m[12];
            bipodrows::Turn(r.leg[i], 1.0f, m);
            for (int k = 0; k < 3; ++k)
                out[k] += (m[k * 4] * r.folded[0] + m[k * 4 + 1] * r.folded[1] + m[k * 4 + 2] * r.folded[2] + m[k * 4 + 3]) / static_cast<float>(r.legs);
        }
        const float d[3] = {out[0] - r.out[0], out[1] - r.out[1], out[2] - r.out[2]};
        const bool swing = SwingOf(g, g.out, &at) && std::fabs(at - 1.0f) < 1e-3f && SwingOf(g, g.folded, &at) && std::fabs(at) < 1e-3f;
        const bool one = bipodrows::For(r.body, r.count, 0) == &r && bipodrows::For(r.body, r.count, r.count) == &r && !bipodrows::For(r.body, r.count, 1);
        char what[96];
        std::snprintf(what, sizeof(what), "26 the %s's row: its legs %.0f cm, their turns bring the feet out to %.0f mm", r.name, leg * 100.0f, Length(d) * 1000.0f);
        Check(leg > 0.12f && leg < 0.40f && Length(d) < 0.10f && swing && one, what);
    }
    std::printf("%d checks, %d failed\n", g_run, g_failed);
    return g_failed ? 1 : 0;
}
