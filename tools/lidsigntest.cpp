// "[GRIP] LIFT THE LID" without the game: handmag.cpp's own PKP (src/pkprows.h) with a scripted hand, beltguns.cpp's look at it, lidsign.h's asking and the tips' own
// rules (src/tutorial.h).
//   s1  the word; the distance; the place over the cover
//   s2  a box carried from the belly to the PKP with its cover shut: up as the box is near, not before; let go of, it is up still; the cover lifted, it is done
//       and gone, and a second box brings nothing
//   s3  one who lifts the cover first never sees it; with "lidsign 0" nobody does
//   s5  the play of 2026-12-22: no box in the hand, squeezes at the seated one with the cover shut (none of them the box's): up at the second; one alone, or two
//       4 s apart, bring nothing; with the gun run dry the first does; with no rounds left, or by the handguard, none
//   s6  the gun not tracked for a frame, or for most of a second, with the sign up: it stays; the gun out of the hands: gone
//   s4  hit and shooting all the while it comes all the same; not in a scene; never more than twice, 20 s at the most; every other tip waits 8 s as before

#include <windows.h>

#include <cmath>
#include <cstdio>
#include <cstring>

#include "../src/beltguns.h"
#include "../src/handmag.h"
#include "../src/lidsign.h"
#include "../src/pkprows.h"
#include "../src/tutorial.h"

namespace taught {
const char* Name(Sign) { return ""; }
}  // namespace taught

namespace {

int g_checks = 0, g_failed = 0;
char what[400];
void Check(bool ok, const char* text) {
    ++g_checks;
    g_failed += !ok;
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", text);
}
constexpr float kDt = 1.0f / 72.0f;
constexpr float kHandInGlove[3] = {0.5363f, 1.0976f, 0.2092f};
const float kGunPose[12] = {0.9848f, 0.0f, 0.1736f, 0.05f, 0.0f, 1.0f, 0.0f, -0.2f, -0.1736f, 0.0f, 0.9848f, -0.6f};
const handmag::Gun& kGun = pkprows::kMag;

int g_times[taught::kSigns] = {};  // (0 new, 1 missed once, 2 taught)
bool Show(taught::Sign s) { return g_times[static_cast<int>(s)] < 2; }
void Done(taught::Sign s) { g_times[static_cast<int>(s)] = 2; }
void Missed(taught::Sign s) { ++g_times[static_cast<int>(s)]; }
const tutorial::Book kBook{Show, Done, Missed};
int State() { return g_times[static_cast<int>(taught::Sign::kLiftLid)]; }

void Compose(const float* a, const float* b, float* out) {
    float r[12];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 4; ++j)
            r[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j];
        r[i * 4 + 3] += a[i * 4 + 3];
    }
    std::memcpy(out, r, sizeof(r));
}

struct World {
    handmag::Frame f;
    tutorial::Tips tips;
    tutorial::Facts facts;
    lidsign::Ask ask;
    handmag::Result r;
    lidsign::Seen seen;
    tutorial::Up up;
    int came = 0;
    bool fight = false;
    World() {
        handmag::Clear();
        handmag::BeltReset();
        std::memset(g_times, 0, sizeof(g_times));
        f.dt = kDt;
        handmag::Update(f);
        f.gun = &kGun, f.left = f.spare = true;
        std::memcpy(f.gunPose, kGunPose, sizeof(f.gunPose));
        std::memcpy(f.frontGrip, pkprows::kLeftPalm, sizeof(f.frontGrip));
        facts.now = 100.0, facts.play = true, facts.gun = true, facts.gunHand = 1;
        const float rest[3] = {0.05f, -0.5f, 0.1f};
        Box(rest);
        For(2.0);
    }
    void Frame() {
        r = handmag::Update(f);
        beltguns::SeeLid(f, r);
        seen = beltguns::TakeLid();
        facts.now += kDt;
        facts.lidAsk = ask.Step(facts.now, seen), facts.lidUp = seen.up;
        facts.shot = facts.hurt = fight;
        up = tips.Step(facts, kBook, [](int) { return true; });
        came += tips.event == tutorial::Event::kCame && tips.which == taught::Sign::kLiftLid;
    }
    void For(double s) {
        for (int i = static_cast<int>(s * 72.0); i > 0; --i)
            Frame();
    }
    bool Up() const { return up.tip >= 0 && tutorial::kTips[up.tip].sign == taught::Sign::kLiftLid && up.alpha > 0.0f; }
    // The box in the hand with its top this far off its seat, on the gun.
    void Box(const float* off) {
        const float mag[12] = {1, 0, 0, off[0], 0, 1, 0, off[1], 0, 0, 1, off[2]};
        float in[12];
        Compose(kGunPose, mag, in);
        handmag::GloveFor(kGun, in, f.glove);
    }
    void Hand(const float* place) {
        float hold[12], in[12];
        handmag::HoldFor(kGun, hold);
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j)
                in[i * 4 + j] = hold[j * 4 + i];
            in[i * 4 + 3] = place[i] - (in[i * 4] * kHandInGlove[0] + in[i * 4 + 1] * kHandInGlove[1] + in[i * 4 + 2] * kHandInGlove[2]);
        }
        Compose(kGunPose, in, f.glove);
    }
    bool Take() {
        const float belly[3] = {0.0f, -0.6f, -0.1f};
        Box(belly);
        f.squeeze = 0.0f;
        Frame();
        f.squeeze = 1.0f, f.shoulder = true;
        Frame();
        f.shoulder = false;
        return r.took;
    }
    // Up to the gun and held under it; the distance it was at as the sign came (0: it didn't).
    float Bring(double hold) {
        float at = 0.0f;
        const int before = came;
        for (int i = 0; i <= 60; ++i) {
            const float off[3] = {0.0f, -0.6f + 0.5f * i / 60.0f, -0.1f + 0.1f * i / 60.0f};
            Box(off);
            Frame();
            if (came != before && at == 0.0f)
                at = std::sqrt(off[1] * off[1] + off[2] * off[2]);
        }
        For(hold);
        return at;
    }
    // A squeeze by the seated box, the hand this far off its line up and along the gun; let go of again. took: the box's; tried: only the cover kept it in.
    bool took = false, tried = false;
    void Squeeze(float y, float z) {
        const float p[3] = {0.0f, kGun.grab[1] + y, kGun.grab[2] + z};
        f.squeeze = 0.0f;
        Hand(p), Frame();
        f.squeeze = 1.0f, Frame();
        took = r.grabbed, tried = seen.boxTried;
        For(0.3);
        f.squeeze = 0.0f, Frame();
    }
    void LetGo() {
        f.squeeze = 0.0f;
        Frame();
    }
    bool Lift() {
        const handmag::BeltGun& b = *kGun.belt;
        const auto at = [&](float a) {
            const float c = std::cos(a), s = std::sin(a), y = b.lidGrab[1] - b.lidHinge[0], z = b.lidGrab[2] - b.lidHinge[1];
            const float p[3] = {b.lidGrab[0], b.lidHinge[0] + c * y - s * z, b.lidHinge[1] + s * y + c * z};
            Hand(p);
        };
        at(0.0f), Frame();
        f.squeeze = 1.0f, Frame();
        for (int i = 1; i < 80 && !r.lidUp; ++i)
            at(0.02f * i), Frame();
        const bool top = r.lidUp;
        f.squeeze = 0.0f, Frame();
        return top;
    }
};

}  // namespace

int main() {
    // ---- s1 ----
    {
        bool on = false;
        Check(lidsign::kOnByDefault && lidsign::Line("lidsign 1\r", on) && on && lidsign::Line("  lidsign 0", on) && !on && lidsign::Line("lidsign", on) && on && !lidsign::Line("lidsigns 0", on) && !lidsign::Line("lidrides 0", on),
              "s1 the word: lidsign 1 without a line, 0 as before it");
        const float mag[12] = {0.9848f, 0.0f, 0.1736f, 0.05f, 0.0f, 1.0f, 0.0f, -0.5f, -0.1736f, 0.0f, 0.9848f, -0.6f};
        const float apart = lidsign::Apart(kGunPose, mag, kGun.top);
        float at[3], want[3];
        const float* const g = kGun.belt->lidGrab;
        lidsign::PlaceOf(kGunPose, g, at);
        const float p[3] = {0.0f, g[1] + 0.11f, g[2]};
        for (int i = 0; i < 3; ++i)
            want[i] = kGunPose[i * 4] * p[0] + kGunPose[i * 4 + 1] * p[1] + kGunPose[i * 4 + 2] * p[2] + kGunPose[i * 4 + 3];
        Check(std::fabs(apart - 0.3f) < 1e-5f && std::fabs(at[0] - want[0]) + std::fabs(at[1] - want[1]) + std::fabs(at[2] - want[2]) < 1e-5f, "s1 the box 30 cm under its seat is 30 cm off; the sign 11 cm over the cover's back end");
        const tutorial::Said s = tutorial::SaidOf(tutorial::Ctl::kLid, tutorial::Family::kTouch, 1, false);
        const int row = tutorial::TipOf(taught::Sign::kLiftLid);
        Check(!std::strcmp(s.words, "GRIP") && s.icon.left && row >= 0 && !std::strcmp(tutorial::kTips[row].deed, "LIFT THE LID") && tutorial::kTips[row].at == tutorial::At::kLid, "s1 its words: [GRIP] LIFT THE LID, by the lid");
    }
    // ---- s2 ----
    {
        World w;
        const bool before = w.Up();
        const bool took = w.Take();
        const float at = w.Bring(1.0);
        const bool shows = w.Up();
        w.LetGo();
        w.For(2.5);
        const bool still = w.Up();
        const bool lifted = w.Lift();
        const int state = State();
        w.For(1.0);
        const bool gone = !w.Up();
        std::snprintf(what, sizeof(what), "s2 the PKP's cover shut, a fresh box brought up (taken %d): the sign comes with it %.0f cm off (not before: %d), stays (%d) and is there 2.5 s after the box is let go of (%d)", took, at * 100.0f, before,
                      shows, still);
        Check(took && !before && at > 0.25f && at <= 0.36f && shows && still, what);
        std::snprintf(what, sizeof(what), "s2 the cover lifted (%d): taught (%d) and gone (%d)", lifted, state == 2, gone);
        Check(lifted && state == 2 && gone, what);
        handmag::BeltReset();
        w.Take(), w.Bring(3.0);
        Check(w.came == 1 && !w.Up(), "s2 the cover shut again, another box: never again");
    }
    // ---- s3 ----
    {
        World w;
        const bool lifted = w.Lift();
        handmag::BeltReset();
        const bool took = w.Take();
        w.Bring(3.0);
        Check(lifted && took && State() == 2 && w.came == 0, "s3 one who has lifted a cover by himself is never told");
        char off[] = "tips 1\nlidsign 0\r\nlidrides 1\n";
        beltguns::ReadWords(off);
        World n;
        n.Take(), n.Bring(3.0);
        const bool blank = !std::strstr(off, "lidsign") && !std::strstr(off, "lidrides") && std::strstr(off, "tips 1");
        beltguns::ReadWords(nullptr);
        Check(n.came == 0 && State() == 0 && blank, "s3 \"lidsign 0\": nobody is; the lines taken out of the text, the others left");
    }
    // ---- s4 ----
    {
        World w;
        w.fight = true;
        w.Take(), w.Bring(1.0);
        Check(w.came == 1 && w.Up(), "s4 shooting and hit all the while: it comes all the same");
        World s;
        s.facts.play = false;
        s.Take(), s.Bring(1.0);
        const bool scene = s.came == 0;
        s.facts.play = true;
        s.For(3.0);
        s.facts.play = false;
        s.For(0.3);
        Check(scene && s.came == 1 && !s.Up(), "s4 none in a scene, and one that is up goes at once as a scene begins");
        World n;
        n.Take(), n.Bring(0.5);
        double shown = 0.0, most = 0.0;
        for (int i = 0; i < 72 * 240; ++i) {
            n.Frame();
            shown = n.Up() ? shown + kDt : 0.0, most = shown > most ? shown : most;
        }
        std::snprintf(what, sizeof(what), "s4 a box held at the shut cover for four minutes: up %d times, %.1f s at the most, then never (%d)", n.came, most, State());
        Check(n.came == 2 && most < 21.0 && State() == 2 && !n.Up(), what);
    }
    // ---- s5 ----
    {
        // The hand off the box's own line as the log of that evening has it (its first four), and when.
        static constexpr struct { float at, y, z; } kTries[] = {{1.690f, -0.052f, -0.057f}, {2.344f, -0.013f, -0.008f}, {2.985f, -0.055f, 0.013f}, {3.640f, -0.053f, -0.016f}};
        World w;
        const double from = w.facts.now;
        int took = 0, tried = 0, upAfter = -1;
        for (const auto& t : kTries) {
            while (w.facts.now - from < t.at)
                w.Frame();
            w.Squeeze(t.y, t.z);
            took += w.took, tried += w.tried;
            w.For(0.2);
            if (upAfter < 0 && w.Up())
                upAfter = tried;
        }
        std::snprintf(what, sizeof(what), "s5 four squeezes at the PKP's seated box, its cover shut (all the front grip's: %d, the box in the hand: %d): the sign comes with number %d", tried, took, upAfter);
        Check(tried == 4 && !took && upAfter == 2 && w.came == 1, what);
        const bool lifted = w.Lift();
        w.For(1.5);
        const bool gone = !w.Up() && State() == 2;
        w.Squeeze(-0.013f, -0.008f);
        Check(lifted && gone && w.took && !w.tried, "s5 the cover lifted: gone, taught, and the same squeeze takes the box");

        World one;
        one.Squeeze(-0.013f, -0.008f), one.For(5.0);
        const bool alone = one.tried && one.came == 0;
        one.Squeeze(-0.013f, -0.008f), one.For(1.0);
        Check(alone && one.tried && one.came == 0, "s5 one squeeze there, and another 5 s later (a hand that holds the gun by its box): none");
        World dry;
        dry.f.dry = true;
        dry.Squeeze(-0.013f, -0.008f), dry.For(0.2);
        Check(dry.tried && dry.came == 1 && dry.Up(), "s5 with the gun run dry the first squeeze brings it");
        World none;
        none.f.dry = true, none.f.spare = false;
        none.Squeeze(-0.013f, -0.008f), none.Squeeze(-0.013f, -0.008f), none.For(1.0);
        World front;
        front.f.dry = true;
        for (int i = 0; i < 3; ++i)
            front.Squeeze(pkprows::kLeftPalm[1] - kGun.grab[1], pkprows::kLeftPalm[2] - kGun.grab[2]), front.For(0.5);
        Check(none.came == 0 && !front.tried && front.came == 0, "s5 with no rounds left for another box, or by the handguard: none");
    }
    // ---- s6 ----
    {
        World w;
        w.Take(), w.Bring(0.5), w.LetGo();
        w.For(1.0);
        const bool before = w.Up();
        bool kept = true;
        for (const int frames : {1, 60}) {
            w.f.gunTracked = false;
            for (int i = 0; i < frames; ++i)
                w.Frame(), kept &= w.Up();
            w.f.gunTracked = true;
            w.For(1.0), kept &= w.Up();
        }
        const int came = w.came;
        w.f.gunTracked = false;
        w.For(2.0);
        Check(before && kept && came == 1 && !w.Up(), "s6 the box let go of, the gun not tracked for a frame and for 0.8 s: the sign stays; 2 s without it: gone");
    }
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
