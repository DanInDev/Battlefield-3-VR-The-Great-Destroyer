// A tube launcher's kick once its rocket has left (src/launchkick.h, as recoilrun.cpp runs it) on scripted frames, without the game: which guns wait, the
// wait at three frame rates, the kick after it the very kick struck at once, what drops it, and the look held on the hands' line till it has settled.
// Usage: launchkicktest     The exit code is the number of failed checks.

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <limits>
#include <vector>

#include "../src/launchkick.h"

namespace {

int g_checks = 0, g_failed = 0;
void Check(bool ok, const char* format, ...) {
    ++g_checks, g_failed += ok ? 0 : 1;
    char text[500];
    va_list args;
    va_start(args, format);
    std::vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", text);
}

const float kNan = std::numeric_limits<float>::quiet_NaN();

// The SMAW's own numbers (recoilguns.h's row): 0.8 cm back, 1.5 degrees up, 1.5 cm of lift.
recoil::Gun Smaw() {
    recoil::Gun g{};
    g.kind = recoil::Kind::kRocket;
    g.rate = 250.0f;
    g.kick.back = {0.008f, 0.04f, 0.75f}, g.kick.rise = {1.5f, 0.08f, 0.7f}, g.kick.lift = {0.015f, 0.1f, 0.7f};
    g.kick.roll = 0.9f, g.kick.yaw = 0.25f, g.kick.jitter = 0.1f, g.kick.burstFirst = 1.0f, g.kick.heldShare = 0.0f;
    return g;
}

recoil::Hold Held() {
    recoil::Hold hold;
    hold.held = true, hold.hands = 1.0f;
    return hold;
}

// Frames of the kick, with rounds struck as given on each.
std::vector<recoil::Output> Kick(const std::vector<int>& struck, float dt) {
    const recoil::Gun gun = Smaw();
    recoil::State s;
    std::vector<recoil::Output> out;
    for (size_t i = 0; i < struck.size(); ++i) {
        recoil::Frame f;
        f.dt = dt;
        f.shots = struck[i];
        f.trigger = true;
        out.push_back(recoil::Step(gun, Held(), f, recoil::Tune{}, s));
    }
    return out;
}

// The frames after a round seen on frame 0 until it strikes (-1: never within a second).
int StrikesAt(float wait, float dt) {
    launchkick::Launch l;
    for (int i = 0; i * dt < 1.0f; ++i)
        if (launchkick::Launched(l, i == 0 ? 1 : 0, true, false, wait, dt))
            return i;
    return -1;
}

}  // namespace

int main() {
    using launchkick::Launch;
    using launchkick::Launched;
    using recoil::Kind;
    Check(launchkick::Tube(Kind::kRocket) && launchkick::Tube(Kind::kMissile) && launchkick::Tube(Kind::kAt4) && !launchkick::Tube(Kind::kM320) &&
              !launchkick::Tube(Kind::kRifle) && !launchkick::Tube(Kind::kPistol) && !launchkick::Tube(Kind::kNone),
          "27a the rockets, the missiles and the AT4 wait; the grenade launcher, the rifles and the pistols never");
    {
        std::vector<int> direct(60, 0), through(60, 0);
        direct[3] = 1;
        Launch l;
        for (int i = 0; i < 60; ++i)
            through[i] = Launched(l, i == 3 ? 1 : 0, true, false, 0.0f, 1.0f / 72.0f);
        const auto a = Kick(direct, 1.0f / 72.0f), b = Kick(through, 1.0f / 72.0f);
        bool same = direct == through;
        for (int i = 0; i < 60; ++i)
            same = same && std::memcmp(a[i].k, b[i].k, sizeof(a[i].k)) == 0 && a[i].pitch == b[i].pitch && a[i].lift == b[i].lift && a[i].late == b[i].late;
        Check(same, "27b no wait: it strikes on the frame it's seen, the kick bit for bit as without the gate");
    }
    {
        const float rates[3] = {72.0f, 60.0f, 90.0f};
        const int frames[3] = {5, 5, 7};  // (69, 83 and 78 ms: 60 a second's fourth frame is at 66.7, 0.3 ms short)
        bool ok = true;
        int at[3];
        for (int r = 0; r < 3; ++r) {
            at[r] = StrikesAt(launchkick::kWait, 1.0f / rates[r]);
            ok = ok && at[r] == frames[r];
        }
        Check(ok, "27c 67 ms: the first frame at or past it at 72, 60 and 90 a second (frames %d %d %d)", at[0], at[1], at[2]);
    }
    {
        std::vector<int> direct(120, 0), through(120, 0);
        direct[0] = 1;
        Launch l;
        for (int i = 0; i < 120; ++i)
            through[i] = Launched(l, i == 0 ? 1 : 0, true, false, launchkick::kWait, 1.0f / 72.0f);
        const auto a = Kick(direct, 1.0f / 72.0f), b = Kick(through, 1.0f / 72.0f);
        bool before = true, same = true;
        float most = 0.0f, late = 0.0f;
        for (int i = 0; i < 5; ++i)
            before = before && !b[i].active && b[i].pitch == 0.0f && b[i].back == 0.0f;
        for (int i = 0; i + 5 < 120; ++i) {
            same = same && std::fabs(a[i].pitch - b[i + 5].pitch) < 1e-5f && std::fabs(a[i].back - b[i + 5].back) < 1e-6f &&
                   std::fabs(a[i].lift - b[i + 5].lift) < 1e-6f && a[i].pulse[0] == b[i + 5].pulse[0] && a[i].pulse[1] == b[i + 5].pulse[1] &&
                   a[i].late == b[i + 5].late && a[i].lateIn == b[i + 5].lateIn && a[i].lateFor == b[i + 5].lateFor;
            most = std::fmax(most, a[i].pitch), late = std::fmax(late, a[i].late);
        }
        Check(before && same && most > 0.5f && late > 0.0f,
              "27d after the wait the very same kick, five frames on: its rise (%.2f degrees), back, lift, pulses and late pulse; nothing before it", most);
    }
    {
        Launch l;
        int struck = Launched(l, 1, true, false, 0.067f, 0.0139f);
        struck += Launched(l, 0, false, false, 0.067f, 0.0139f);
        struck += Launched(l, 0, false, false, 0.067f, 0.0139f);
        for (int i = 0; i < 100; ++i)
            struck += Launched(l, 0, true, false, 0.067f, 0.0139f);
        Check(struck == 0 && l.waiting == 0, "27e let go of while it waits: dropped, never struck later");
    }
    {
        Launch l;
        int struck = Launched(l, 1, true, false, 0.067f, 0.0139f);
        struck += Launched(l, 0, true, true, 0.067f, 0.0139f);
        for (int i = 0; i < 20; ++i)
            struck += Launched(l, 0, true, false, 0.067f, 0.0139f);
        const bool dropped = struck == 0;
        struck = Launched(l, 1, true, true, 0.067f, 0.0139f);
        const bool waited = struck == 0;
        for (int i = 0; i < 20; ++i)
            struck += Launched(l, 0, true, false, 0.067f, 0.0139f);
        Check(dropped && waited && struck == 1, "27f another gun while it waits: dropped; a round seen on the new gun's own first frame waits and strikes");
    }
    {
        Launch l, m;
        int strikes = 0, rounds = 0, most = 0;
        for (int i = 0; i < 30; ++i) {
            if (const int n = Launched(l, i == 0 || i == 2 ? 1 : 0, true, false, 0.067f, 0.01f))
                ++strikes, rounds += n;
            most += Launched(m, i < 4 ? 1 : 0, true, false, 0.067f, 0.01f);
        }
        Check(strikes == 1 && rounds == 2 && most == recoil::kMostShots, "27g two rounds within one wait strike once, together; four: %d at most", most);
    }
    {
        const int nan = StrikesAt(kNan, 0.01f), negative = StrikesAt(-1.0f, 0.01f), nine = StrikesAt(9.0f, 0.01f);
        Launch l;
        int struck = Launched(l, 1, true, false, 0.067f, 0.01f);
        for (int i = 0; i < 50; ++i)
            struck += Launched(l, 0, true, false, 0.067f, i % 2 ? kNan : -0.1f);
        Check(nan == 0 && negative == 0 && nine >= 50 && nine <= 51 && struck == 0 && l.waiting == 1,
              "27h a wait not finite or below 0 is none, 9 s is half a second (%d hundredths); a frame's time not finite or below 0 moves nothing on", nine);
    }
    {
        std::vector<int> shots(200, 0);
        shots[0] = shots[50] = 1;
        bool never = true;
        for (const recoil::Output& o : Kick(shots, 1.0f / 72.0f))
            never = never && !o.aimHeld;
        Check(never, "27i recoil.h itself never asks for the look held");
    }
    // ---- The look held on the hands' line ----
    {
        launchkick::Aim a;
        Launch l;
        const recoil::Gun gun = Smaw();
        recoil::State s;
        double now = 10.0, ended = -1.0;
        bool heldAll = true, kicked = false;
        launchkick::Ended how = launchkick::Ended::kNo;
        float turnAtEnd = 1.0f;
        for (int i = 0; i < 400 && ended < 0.0; ++i, now += 1.0 / 72.0) {
            const int seen = i == 0 ? 1 : 0;
            recoil::Frame f;
            f.dt = 1.0f / 72.0f, f.trigger = true;
            f.shots = Launched(l, seen, true, false, launchkick::kWait, f.dt);
            const recoil::Output o = recoil::Step(gun, Held(), f, recoil::Tune{}, s);
            kicked = kicked || o.active;
            how = launchkick::StepAim(a, seen, true, l.waiting > 0, o, now);
            if (how != launchkick::Ended::kNo)
                ended = now - 10.0, turnAtEnd = std::sqrt(o.pitch * o.pitch + o.yaw * o.yaw);
            else
                heldAll = heldAll && a.Held();
        }
        Check(heldAll && kicked && how == launchkick::Ended::kSettled && ended > 0.2 && ended < 3.0 && turnAtEnd < 0.05f,
              "28a held from the round's leaving, through its wait and its kick, till the kick has settled (%.2f s, %.3f degrees off)", ended, turnAtEnd);
    }
    {
        recoil::Output kicking;
        kicking.active = true, kicking.pitch = 1.0f;
        launchkick::Aim a;
        launchkick::StepAim(a, 1, true, true, recoil::Output{}, 5.0);
        const bool held = a.Held();
        const auto let = launchkick::StepAim(a, 0, false, true, kicking, 5.1);
        const bool gone = !a.Held();
        launchkick::StepAim(a, 1, true, true, recoil::Output{}, 6.0);
        const auto still = launchkick::StepAim(a, 0, true, false, kicking, 8.9);
        const auto late = launchkick::StepAim(a, 0, true, false, kicking, 9.01);
        const auto none = launchkick::StepAim(a, 0, true, false, recoil::Output{}, 9.1);
        Check(held && let == launchkick::Ended::kLetGo && gone && still == launchkick::Ended::kNo && late == launchkick::Ended::kLate &&
                  none == launchkick::Ended::kNo,
              "28b given back when the gun's let go of, or after 3 s of a kick that never settles; nothing held: nothing said");
    }
    {
        launchkick::Aim a;
        const auto end = launchkick::StepAim(a, 1, false, false, recoil::Output{}, 1.0);
        Check(end == launchkick::Ended::kNo && !a.Held(), "28c a round of a gun not held holds nothing");
    }
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed;
}
