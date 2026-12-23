// The .44 Magnum's cylinder by hand (src/cylinder.h) on scripted frames at 90 Hz, its rows (src/taurus44rows.h) against the game's own reload as recorded
// and, where it's here, its dump (build\taurus44live: SKIP without it).
//   1  the rig: the crane at its stop puts the cylinder's middle where the game's reload had it (0.0304 -0.0203), the speedloader at its seat where the game
//      seats it (0.0312 -0.0214 0.0377), the crane home leaves every part where it is; the hold mirrored holds the same loader in either hand
//   2  latched: the gun tipped to its left, the cylinder stays home and the hammer falls
//   3  the release held, the gun level: the cylinder stays home (the pivot's friction); tipped 60 degrees to its left it falls open to its stop; level it
//      stays out, and tipped 70 degrees to its right too (beside the hinge); turned over 150 degrees to its right it falls home and latches by itself
//   4  a flick: the gun moved to its left and stopped short, the release held, throws the cylinder out; the release let go of with the cylinder never out
//      latches it again
//   5  the other hand takes the cylinder by a squeeze on it and swings it out about the hinge; it pushes it home with a finger and it latches
//   6  the rod pushed back on the open crane throws the 4 rounds and 2 cases out, once; it springs home
//   7  the speedloader: none from the belly with cases in; after the eject one, onto the open cylinder's axis brought there, its rounds let go pushed past its
//      seat (6, the count's); let go of at the belly it goes back, elsewhere it falls
//   8  shots: each round fired latched turns the cylinder a chamber and leaves a case; none counted while it's open
//   9  the game's own reload: home, latched and no cases after it
//  10  (the dump) the cylinder's axis, radius and faces on the frame, the bore over its top chamber, the rod's tip on its line
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>

#include "../src/cylinder.h"
#include "../src/loaderposes.h"
#include "../src/mp412rows.h"
#include "../src/taurus44rows.h"
#include "meshdump.h"

namespace {
int g_checks = 0, g_failed = 0, g_skipped = 0;
void Check(bool ok, const char* fmt, ...) {
    ++g_checks;
    g_failed += ok ? 0 : 1;
    std::printf("  %s  ", ok ? "PASS" : "FAIL");
    va_list a;
    va_start(a, fmt);
    std::vprintf(fmt, a);
    va_end(a);
    std::printf("\n");
}
constexpr float kPi = 3.14159265f, kDeg = kPi / 180.0f, kDt = 1.0f / 90.0f;
const cylinder::Gun& kGun = cylinder::kTaurus44;

void Compose(const float* a, const float* b, float* out) {
    float r[12];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            r[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j];
        r[i * 4 + 3] = a[i * 4] * b[3] + a[i * 4 + 1] * b[7] + a[i * 4 + 2] * b[11] + a[i * 4 + 3];
    }
    std::memcpy(out, r, sizeof(r));
}
void Transform(const float* m, const float* p, float* out) {
    for (int i = 0; i < 3; ++i)
        out[i] = m[i * 4] * p[0] + m[i * 4 + 1] * p[1] + m[i * 4 + 2] * p[2] + m[i * 4 + 3];
}
// The gun 40 cm ahead of the eye, pointing ahead (its z the view's -z, its x the view's -x), rolled `roll` about its own z (its left side down for roll > 0),
// moved `side` m to its own left.
void GunPose(float roll, float side, float* out) {
    const float c = std::cos(roll), s = std::sin(roll);
    // Columns: the gun's x, y, z in the view.
    const float x[3] = {-c, -s, 0.0f}, y[3] = {-s, c, 0.0f}, z[3] = {0.0f, 0.0f, -1.0f};
    const float at[3] = {0.1f - side * c, -0.2f - side * s, -0.4f};
    const float m[12] = {x[0], y[0], z[0], at[0], x[1], y[1], z[1], at[1], x[2], y[2], z[2], at[2]};
    std::memcpy(out, m, sizeof(m));
}
// ... pitched instead: its muzzle up by `up` radians.
void PitchPose(float up, float* out) {
    const float c = std::cos(up), s = std::sin(up);
    const float m[12] = {-1.0f, 0.0f, 0.0f, 0.1f, 0.0f, c, s, -0.2f, 0.0f, s, -c, -0.4f};
    std::memcpy(out, m, sizeof(m));
}
// The frame's point in the view.
void OnView(const float* gunPose, const float* p, float* out) { Transform(gunPose, p, out); }

struct Rig {
    cylinder::Frame f;
    Rig() {
        f.dt = kDt;
        f.active = true;
        f.gun = &kGun;
        GunPose(0.0f, 0.0f, f.gunPose);
        const float head[12] = {1, 0, 0, 0, 0, 1, 0, 1.7f, 0, 0, 1, 0};
        std::memcpy(f.headPose, head, sizeof(head));
        f.gunHand = 1;
        f.loaded = 6;
        f.spare = 48;
        f.haveBody = true;
        f.neck[1] = 1.55f;
        // The left hand at work: tracked, open, by the hip.
        cylinder::HandIn& h = f.hand[0];
        h.tracked = true;
        const float glove[12] = {1, 0, 0, -0.3f, 0, 1, 0, -0.5f, 0, 0, 1, -0.2f};
        std::memcpy(h.glove, glove, sizeof(glove));
        h.gripRoom[0] = -0.3f, h.gripRoom[1] = 1.2f, h.gripRoom[2] = -0.2f;
    }
    // The left hand's middle at this point of the frame (its glove unturned), touching there.
    void HandAt(const float* onFrame) {
        float view[3];
        OnView(f.gunPose, onFrame, view);
        cylinder::HandIn& h = f.hand[0];
        const float glove[12] = {1, 0, 0, view[0] - cylinder::kHandInGlove[0], 0, 1, 0, view[1] - cylinder::kHandInGlove[1], 0, 0, 1,
                                 view[2] - cylinder::kHandInGlove[2]};
        std::memcpy(h.glove, glove, sizeof(glove));
        h.touches = 1;
        std::memcpy(h.touch[0], view, sizeof(view));
        Transform(f.headPose, view, h.gripRoom);
        h.forceBelly = false;
    }
    void HandAway() {
        cylinder::HandIn& h = f.hand[0];
        const float glove[12] = {1, 0, 0, -0.3f, 0, 1, 0, -0.5f, 0, 0, 1, -0.2f};
        std::memcpy(h.glove, glove, sizeof(glove));
        h.touches = 1;
        const float far[3] = {-0.3f + cylinder::kHandInGlove[0], -0.5f + cylinder::kHandInGlove[1], -0.2f + cylinder::kHandInGlove[2]};
        std::memcpy(h.touch[0], far, sizeof(far));
        h.forceBelly = false;
    }
    // The left hand holding the loader with its bone at this place on the frame.
    void LoaderAt(const float* boneOnFrame) {
        float view[12], glove[12];
        Compose(f.gunPose, boneOnFrame, view);
        cylinder::GloveFor(0, view, glove);
        cylinder::HandIn& h = f.hand[0];
        std::memcpy(h.glove, glove, sizeof(glove));
        h.touches = 0;
        float mid[3];
        Transform(glove, cylinder::kHandInGlove, mid);
        Transform(f.headPose, mid, h.gripRoom);
    }
    cylinder::Result Step(int frames = 1) {
        cylinder::Result r, last;
        bool any[16] = {};
        for (int i = 0; i < frames; ++i) {
            r = cylinder::Update(f);
            // Events seen over the frames, on the last result.
            any[0] |= r.released, any[1] |= r.swungOut, any[2] |= r.closed, any[3] |= r.ejected, any[4] |= r.took, any[5] |= r.onCylinder,
                any[6] |= r.loaded, any[7] |= r.putBack, any[8] |= r.letGo, any[9] |= r.offCylinder;
            if (r.ejected)
                last.ejectedLive = r.ejectedLive, last.ejectedCases = r.ejectedCases, ejects++;
            if (r.loaded)
                last.loadedRounds = r.loadedRounds;
        }
        r.released = any[0], r.swungOut = any[1], r.closed = any[2], r.ejected = any[3], r.took = any[4], r.onCylinder = any[5], r.loaded = any[6],
        r.putBack = any[7], r.letGo = any[8], r.offCylinder = any[9];
        if (r.ejected)
            r.ejectedLive = last.ejectedLive, r.ejectedCases = last.ejectedCases;
        if (r.loaded)
            r.loadedRounds = last.loadedRounds;
        return r;
    }
    int ejects = 0;
};

float Dist(const float* a, const float* b) {
    return std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]));
}

}  // namespace

int main() {
    cylinder::SetHold(loaderposes::kLoaderInGlove, loaderposes::kFingers);

    std::printf("1 the rig\n");
    {
        float xy[2];
        cylinder::AxisAt(kGun, kGun.open, xy);
        Check(std::hypot(xy[0] - 0.0304f, xy[1] + 0.0203f) < 0.0015f, "the crane at its stop: the cylinder's middle at (%.4f %.4f), the game's (0.0304 -0.0203)", xy[0], xy[1]);
        float bone[12], mid[3];
        cylinder::LoaderOnAxis(kGun, kGun.open, kGun.middleZ - kGun.loaderSeat, bone);
        Transform(bone, kGun.loaderMiddle, mid);
        const float game[3] = {0.0312f, -0.0214f, 0.0377f};
        Check(Dist(mid, game) < 0.002f, "the speedloader at its seat: its middle (%.4f %.4f %.4f), the game's (0.0312 -0.0214 0.0377)", mid[0], mid[1], mid[2]);
        float home[12];
        cylinder::CylinderMove(kGun, 0.0f, 0.0f, home);
        const float id[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
        float worst = 0.0f;
        for (int i = 0; i < 12; ++i)
            worst = std::fmax(worst, std::fabs(home[i] - id[i]));
        float rodHome[12];
        cylinder::RodMove(kGun, 0.0f, 0.0f, rodHome);
        for (int i = 0; i < 12; ++i)
            worst = std::fmax(worst, std::fabs(rodHome[i] - id[i]));
        Check(worst < 1e-6f, "home, every part where the mesh has it (%.1e off)", worst);
        float view[12], g0[12], g1[12], back0[12], back1[12], inGlove1[12];
        Compose(bone, bone, view);  // (any rigid place)
        cylinder::GloveFor(0, bone, g0);
        cylinder::GloveFor(1, bone, g1);
        Compose(g0, loaderposes::kLoaderInGlove, back0);
        std::memcpy(inGlove1, loaderposes::kLoaderInGlove, sizeof(inGlove1));
        inGlove1[1] = -inGlove1[1], inGlove1[2] = -inGlove1[2], inGlove1[3] = -inGlove1[3], inGlove1[4] = -inGlove1[4], inGlove1[8] = -inGlove1[8];
        Compose(g1, inGlove1, back1);
        float off = 0.0f;
        for (int i = 0; i < 12; ++i)
            off = std::fmax(off, std::fmax(std::fabs(back0[i] - bone[i]), std::fabs(back1[i] - bone[i])));
        Check(off < 1e-5f, "either hand's glove holds the loader where it is (%.1e off)", off);
    }

    std::printf("2 latched\n");
    {
        cylinder::Clear();
        Rig rig;
        GunPose(80.0f * kDeg, 0.0f, rig.f.gunPose);
        const cylinder::Result r = rig.Step(90);
        Check(r.latched && r.swing == 0.0f && !r.outOfBattery, "tipped 80 degrees to its left a second: home, latched, the hammer falls (swing %.3f)", r.swing);
    }

    std::printf("3 the release and gravity\n");
    {
        cylinder::Clear();
        Rig rig;
        rig.f.releaseHeld = true;
        cylinder::Result r = rig.Step(90);
        Check(r.released && !r.latched && r.swing == 0.0f && r.outOfBattery, "level, the release held: freed, still home, the hammer on nothing");
        GunPose(60.0f * kDeg, 0.0f, rig.f.gunPose);
        r = rig.Step(90);
        Check(r.swungOut && std::fabs(r.swing - kGun.open) < 0.02f, "tipped 60 degrees to its left: out to its stop (%.1f degrees)", r.swing / kDeg);
        rig.f.releaseHeld = false;
        GunPose(0.0f, 0.0f, rig.f.gunPose);
        r = rig.Step(60);
        Check(!r.closed && r.swing > 0.8f * kGun.open, "level again: it stays out (%.1f degrees)", r.swing / kDeg);
        GunPose(-70.0f * kDeg, 0.0f, rig.f.gunPose);
        r = rig.Step(60);
        Check(!r.closed && r.swing > 0.8f * kGun.open, "tipped 70 degrees to its right: still out (the cylinder beside the hinge, not over it yet)");
        GunPose(-150.0f * kDeg, 0.0f, rig.f.gunPose);
        r = rig.Step(90);
        Check(r.closed && r.latched && r.swing == 0.0f, "turned 150 degrees over to its right: it falls home and latches");
    }

    std::printf("4 a flick\n");
    {
        cylinder::Clear();
        Rig rig;
        rig.f.releaseHeld = true;
        rig.Step(10);
        // To its left at up to 2 m/s over 60 ms, kept 50 ms, stopped in 20 ms.
        float side = 0.0f, v = 0.0f;
        cylinder::Result r;
        bool out = false;
        for (int i = 0; i < 60; ++i) {
            const float t = i * kDt;
            const float a = t < 0.06f ? 33.0f : t < 0.11f ? 0.0f : t < 0.13f ? -100.0f : 0.0f;
            v = std::fmax(v + a * kDt, 0.0f);
            side += v * kDt;
            GunPose(0.0f, side, rig.f.gunPose);
            r = rig.Step();
            out = out || r.swing > 0.8f * kGun.open;
        }
        Check(out, "moved 13 cm to its left and stopped short: the cylinder thrown out (%.1f degrees now)", r.swing / kDeg);
        cylinder::Clear();
        Rig again;
        again.f.releaseHeld = true;
        again.Step(5);
        again.f.releaseHeld = false;
        r = again.Step(5);
        Check(r.latched && r.swing == 0.0f, "the release let go of, the cylinder never out: latched again");
    }

    std::printf("5 by the other hand\n");
    {
        cylinder::Clear();
        Rig rig;
        rig.f.releaseHeld = true;
        rig.Step(5);
        const float middle[3] = {kGun.axis[0], kGun.axis[1], kGun.middleZ};
        rig.HandAt(middle);
        rig.Step(2);
        rig.f.hand[0].squeeze = 1.0f;
        cylinder::Result r = rig.Step();
        bool took = r.holding;
        // Round the hinge to the stop, over half a second.
        const float rx = kGun.axis[0] - kGun.hinge[0], ry = kGun.axis[1] - kGun.hinge[1];
        for (int i = 1; i <= 45; ++i) {
            const float a = kGun.open * i / 45.0f, c = std::cos(a), s = std::sin(a);
            const float at[3] = {kGun.hinge[0] + c * rx + s * ry, kGun.hinge[1] - s * rx + c * ry, kGun.middleZ};
            rig.HandAt(at);
            r = rig.Step();
        }
        Check(took && r.swing > kGun.open - 0.03f, "taken by a squeeze on it, swung out with the hand (%.1f degrees)", r.swing / kDeg);
        rig.f.hand[0].squeeze = 0.0f;
        rig.f.releaseHeld = false;
        rig.HandAway();
        rig.Step(10);
        // A finger on its outer side (the gun's left), pushing it home round the hinge.
        float xy[2];
        cylinder::AxisAt(kGun, kGun.open, xy);
        bool closed = false;
        for (int i = 0; i <= 60 && !closed; ++i) {
            const float a = kGun.open * (1.0f - i / 50.0f);
            float c[2];
            cylinder::AxisAt(kGun, std::fmax(a, 0.0f), c);
            const float ox = c[0] - kGun.hinge[0], oy = c[1] - kGun.hinge[1], n = std::hypot(ox, oy);
            // the side of the cylinder the closing turn leads with: its way home, d(middle)/d(-swing)
            const float wx = -oy / n, wy = ox / n;
            const float at[3] = {c[0] - wx * (kGun.radius + 0.006f), c[1] - wy * (kGun.radius + 0.006f), kGun.middleZ};
            rig.HandAt(at);
            r = rig.Step();
            closed = r.closed;
        }
        Check(closed && r.latched, "pushed home by a finger: latched (swing %.3f)", r.swing);
    }

    std::printf("6 the ejector\n");
    {
        cylinder::Clear();
        Rig rig;
        rig.f.releaseHeld = true;
        rig.f.loaded = 6;
        rig.Step(3);
        rig.f.loaded = 4;  // (two fired before: the release was let go of, latched, in 2.8; here the count says so)
        GunPose(60.0f * kDeg, 0.0f, rig.f.gunPose);
        rig.Step(60);
        GunPose(0.0f, 0.0f, rig.f.gunPose);
        rig.f.releaseHeld = false;
        rig.Step(10);
        float crane[12], tip[3];
        cylinder::CraneMove(kGun, kGun.open, crane);
        Transform(crane, kGun.rodTip, tip);
        cylinder::Result r;
        for (int i = 0; i <= 30; ++i) {
            const float at[3] = {tip[0], tip[1], tip[2] + 0.004f - 0.025f * i / 30.0f};
            rig.HandAt(at);
            r = rig.Step();
        }
        Check(rig.ejects == 1 && r.rod > kGun.rodEject, "the rod pushed back %.1f cm: the cases out once", r.rod * 100);
        rig.HandAway();
        r = rig.Step(20);
        Check(r.rod == 0.0f, "let go of, it springs home");
    }

    std::printf("7 the speedloader\n");
    {
        cylinder::Clear();
        Rig rig;
        rig.f.loaded = 6;
        rig.Step(3);
        rig.f.loaded = 0;  // fired out, latched: six cases
        rig.Step(3);
        rig.f.releaseHeld = true;
        GunPose(60.0f * kDeg, 0.0f, rig.f.gunPose);
        rig.Step(60);
        GunPose(0.0f, 0.0f, rig.f.gunPose);
        rig.f.releaseHeld = false;
        rig.Step(5);
        // At the belly with the cases in.
        rig.f.hand[0].forceBelly = true;
        rig.f.hand[0].squeeze = 1.0f;
        cylinder::Result r = rig.Step();
        Check(!r.took && r.squeezed && std::strstr(r.note, "cases"), "none from the belly with the cases in (\"%s\")", r.note);
        rig.f.hand[0].squeeze = 0.0f;
        rig.Step();
        float crane[12], tip[3];
        cylinder::CraneMove(kGun, kGun.open, crane);
        Transform(crane, kGun.rodTip, tip);
        int cases = -1, live = -1;
        for (int i = 0; i <= 30; ++i) {
            const float at[3] = {tip[0], tip[1], tip[2] + 0.004f - 0.025f * i / 30.0f};
            rig.HandAt(at);
            r = rig.Step();
            if (r.ejected)
                cases = r.ejectedCases, live = r.ejectedLive;
        }
        Check(cases == 6 && live == 0, "ejected: %d cases, %d rounds", cases, live);
        rig.HandAway();
        rig.f.hand[0].forceBelly = true;
        rig.Step(2);
        rig.f.hand[0].squeeze = 1.0f;
        r = rig.Step();
        Check(r.took && r.loader == cylinder::Loader::kInHand && r.loaderFull && r.fingers == loaderposes::kFingers, "then one from the belly, in the knob's pinch");
        rig.f.hand[0].forceBelly = false;
        // Brought to 2 cm short of its seat on the axis, then pushed on.
        const float seat = kGun.middleZ - kGun.loaderSeat;
        bool on = false, loaded = false;
        int rounds = 0;
        for (int i = 0; i <= 40; ++i) {
            float bone[12];
            cylinder::LoaderOnAxis(kGun, kGun.open, seat - 0.02f + (0.02f + kGun.loaderPush) * i / 40.0f, bone);
            rig.LoaderAt(bone);
            r = rig.Step();
            on = on || r.onCylinder;
            if (r.loaded)
                loaded = true, rounds = r.loadedRounds;
        }
        Check(on && loaded && rounds == 6 && !r.loaderFull, "onto the axis and pushed past its seat: its 6 rounds in");
        rig.f.loaded = 6;
        // Off again, and let go of at the belly.
        rig.HandAway();
        r = rig.Step();
        Check(r.loader == cylinder::Loader::kInHand && r.offCylinder, "pulled away: off, in the hand");
        rig.f.hand[0].forceBelly = true;
        rig.f.hand[0].squeeze = 0.0f;
        r = rig.Step();
        Check(r.putBack && r.loader == cylinder::Loader::kNone, "let go of at the belly: put back");
        // Another let go of elsewhere: with rounds in now, none is given.
        rig.f.hand[0].squeeze = 1.0f;
        r = rig.Step();
        Check(!r.took && std::strstr(r.note, "rounds"), "none while rounds are in (\"%s\")", r.note);
    }

    std::printf("8 shots\n");
    {
        cylinder::Clear();
        Rig rig;
        rig.f.loaded = 6;
        rig.Step(2);
        rig.f.loaded = 5;
        cylinder::Result r = rig.Step();
        Check(r.cases == 1 && std::fabs(r.spin - 60.0f * kDeg) < 1e-4f, "a shot latched: a case, a chamber on (%.0f degrees)", r.spin / kDeg);
        rig.f.releaseHeld = true;
        GunPose(60.0f * kDeg, 0.0f, rig.f.gunPose);
        r = rig.Step(30);
        rig.f.loaded = 4;  // (as the 'out' might: never a shot while it's open)
        r = rig.Step();
        Check(r.cases == 1 && r.outOfBattery, "open: no shot counted, the hammer on nothing");
    }

    std::printf("9 the game's own reload\n");
    {
        cylinder::Clear();
        Rig rig;
        rig.f.loaded = 2;
        rig.Step(2);
        rig.f.loaded = 0;
        rig.Step(2);
        rig.f.gameReload = true;
        rig.f.loaded = 6;
        cylinder::Result r = rig.Step(30);
        rig.f.gameReload = false;
        r = rig.Step();
        Check(r.active && r.latched && r.cases == 0 && r.swing == 0.0f, "after it: home, latched, no cases");
    }

    std::printf("10 the dump\n");
    {
        meshdump::Mesh m;
        if (!meshdump::LoadDraw("build\\taurus44live", taurus44rows::kBody, taurus44rows::kFrameBone, {}, m, -1, taurus44rows::kBody, 0)) {
            ++g_skipped;
            std::printf("  SKIP  build\\taurus44live (the .44's dump) not here\n");
        } else {
            float lo[3] = {1, 1, 1}, hi[3] = {-1, -1, -1}, rodLo[2] = {1, 1}, rodHi[2] = {-1, -1}, rodFront = -1.0f;
            for (size_t i = 0; i < m.pos.size(); i += 3) {
                const float* p = &m.pos[i];
                if (m.part[i / 3] == taurus44rows::kCylinderBone)
                    for (int a = 0; a < 3; ++a)
                        lo[a] = std::fmin(lo[a], p[a]), hi[a] = std::fmax(hi[a], p[a]);
                if (m.part[i / 3] == taurus44rows::kRodBone && p[2] > 0.15f) {
                    for (int a = 0; a < 2; ++a)
                        rodLo[a] = std::fmin(rodLo[a], p[a]), rodHi[a] = std::fmax(rodHi[a], p[a]);
                    rodFront = std::fmax(rodFront, p[2]);
                }
            }
            const float mx = (lo[0] + hi[0]) / 2, my = (lo[1] + hi[1]) / 2;
            Check(std::hypot(mx - kGun.axis[0], my - kGun.axis[1]) < 0.0005f && std::fabs((hi[0] - lo[0]) / 2 - kGun.radius) < 0.0005f &&
                      std::fabs(lo[2] - kGun.rear) < 0.0005f && std::fabs(hi[2] - kGun.front) < 0.0005f,
                  "the cylinder: its axis (%.4f %.4f), radius %.4f, faces %.4f %.4f", mx, my, (hi[0] - lo[0]) / 2, lo[2], hi[2]);
            Check(std::fabs(taurus44rows::kMuzzle[1] - kGun.axis[1] - taurus44rows::kChamberCircle) < 0.0005f &&
                      taurus44rows::kChamberCircle < kGun.radius - 0.0054f,
                  "the bore over its top chamber, a .44's chamber (5.4 mm) inside its wall");
            Check(std::fabs(rodFront - kGun.rodTip[2]) < 0.001f && (rodLo[1] + rodHi[1]) / 2 - kGun.rodTip[1] < 0.002f,
                  "the rod's tip at z %.4f, on its line", rodFront);
        }
    }
    std::printf("11 the MP412's break, the game's own (mp412_empty.bin)\n");
    const cylinder::Gun& rex = cylinder::kMp412;
    const float barrel[3] = {rex.axis[0], rex.axis[1], 0.19f};
    float rexHold[12];
    {
        const float* on = mp412rows::kOnTaurusLoader;
        const float moved[12] = {1, 0, 0, on[0], 0, 1, 0, on[1], 0, 0, 1, on[2]};
        Compose(loaderposes::kLoaderInGlove, moved, rexHold);
        cylinder::SetHold(rexHold, loaderposes::kFingers);
        // Its barrel's bone 4.86 s into its empty reload's record, wide open: turned 85.0 degrees about x, its place from (y 0.0259, z 0.1367).
        float open[12];
        cylinder::CraneMove(rex, rex.open, open);
        const float pin[3] = {0.0f, 0.0259f, 0.1367f};
        float at[3], muzzle[3];
        Transform(open, pin, at);
        Transform(open, mp412rows::kMuzzle, muzzle);
        Check(Dist(at, pin) < 1e-5f && std::fabs(open[9] - std::sin(85.0f * kDeg)) < 1e-4f && muzzle[1] < -0.05f,
              "open: about the pin (it stays, %.5f off), 85 degrees, the muzzle down at y %.3f", Dist(at, pin), muzzle[1]);
        // Its speedloader pushed home there: the middle on the cylinder's axis 3.56 cm behind its middle, along it.
        float bone[12], mid[3], back[3], home[12];
        cylinder::LoaderOnAxis(rex, 0.0f, rex.middleZ - rex.loaderSeat + rex.loaderPush, home);
        Transform(home, rex.loaderMiddle, back);
        const float game[3] = {-0.0009f, 0.0401f, 0.0675f};
        Check(Dist(back, game) < 0.0015f, "its speedloader pushed home: (%.4f %.4f %.4f) in the barrel's frame, the game's (-0.0009 0.0401 0.0675)", back[0], back[1], back[2]);
        cylinder::LoaderOnAxis(rex, rex.open, rex.middleZ - rex.loaderSeat + rex.loaderPush, bone);
        Transform(bone, rex.loaderMiddle, mid);
        cylinder::LoaderOnAxis(rex, 0.0f, rex.middleZ - rex.loaderSeat + rex.loaderPush + mp412rows::kRoundsHome, home);
        const float rim[3] = {0.0f, 0.0f, mp412rows::kRimZ + mp412rows::kRoundsOnLoader[2]};
        float rimAt[3];
        Transform(home, rim, rimAt);
        Check(rimAt[2] > rex.rear - 0.0010f && rimAt[2] < rex.rear + 0.0002f, "let go of, the rounds' rims are on the cylinder's rear face (z %.4f, the face %.4f)", rimAt[2], rex.rear);
        float turned[3];
        Transform(open, back, turned);
        Check(Dist(mid, turned) < 1e-5f, "... and open, turned with the barrel");
        float knob[3], line[3];
        const float ownKnob[3] = {mp412rows::kLoaderLine[0], mp412rows::kLoaderLine[1], mp412rows::kLoaderKnob}, theirs[3] = {0.0f, -0.1330f, 0.1058f};
        Transform(rexHold, ownKnob, knob);
        Transform(loaderposes::kLoaderInGlove, theirs, line);
        Check(Dist(knob, line) < 1e-5f, "its knob's end in the pinch where the .44's is");
        Check(std::fabs(mp412rows::kMuzzle[1] - rex.axis[1] - mp412rows::kChamberCircle) < 0.0002f && mp412rows::kChamberCircle < rex.radius - 0.0045f, "the bore over its top chamber");
    }
    std::printf("12 the MP412 by hand\n");
    {
        cylinder::Clear();
        Rig rig;
        rig.f.gun = &rex;
        rig.f.loaded = 6;
        PitchPose(-60.0f * kDeg, rig.f.gunPose);
        cylinder::Result r = rig.Step(90);
        Check(r.latched && r.swing == 0.0f, "latched, its muzzle down 60 degrees: shut");
        PitchPose(0.0f, rig.f.gunPose);
        rig.f.loaded = 2;  // four fired
        rig.Step(2);
        rig.f.releaseHeld = true;
        r = rig.Step(60);
        Check(r.released && r.swungOut && r.swing > 0.95f * rex.open, "the latch let go of, level: it falls open (%.1f degrees)", r.swing / kDeg);
        Check(rig.ejects == 1 && r.ejectedLive == 2 && r.ejectedCases == 4, "as it opens the extractor throws them: %d rounds, %d cases, once", r.ejectedLive, r.ejectedCases);
        rig.f.loaded = 0;
        rig.f.releaseHeld = false;
        r = rig.Step(30);
        Check(!r.latched && !r.closed && !r.chambersFull, "it stays open, its chambers empty");
        // One from the belly, down the tipped cylinder's axis.
        rig.f.hand[0].forceBelly = true;
        rig.f.hand[0].squeeze = 1.0f;
        r = rig.Step();
        const bool took = r.took;
        rig.f.hand[0].forceBelly = false;
        const float seat = rex.middleZ - rex.loaderSeat;
        bool on = false, loaded = false;
        int rounds = 0;
        for (int i = 0; i <= 40; ++i) {
            float bone[12];
            cylinder::LoaderOnAxis(rex, rex.open, seat - 0.02f + (0.02f + rex.loaderPush) * i / 40.0f, bone);
            rig.LoaderAt(bone);
            r = rig.Step();
            on = on || r.onCylinder;
            if (r.loaded)
                loaded = true, rounds = r.loadedRounds;
        }
        Check(took && on && loaded && rounds == 6 && !r.loaderFull && r.chambersFull, "a speedloader from the belly, onto the axis and pushed: 6 rounds in");
        rig.f.loaded = 6;
        rig.HandAway();
        rig.f.hand[0].squeeze = 0.0f;
        r = rig.Step(30);
        Check(rig.ejects == 1 && r.chambersFull, "still open: the fresh rounds stay in");
        // Pushed home from under the barrel.
        bool closed = false;
        float way[3];
        cylinder::WayOut(rex, barrel[2], way);
        const float n = std::hypot(way[0], way[1]);
        for (int i = 0; i <= 60 && !closed; ++i) {
            const float a = std::fmax(rex.open * (1.0f - i / 50.0f), 0.0f);
            const float home[3] = {barrel[0] + way[0] / n * (rex.radius + 0.006f), barrel[1] + way[1] / n * (rex.radius + 0.006f), barrel[2]};
            float at[3];
            cylinder::PlaceAt(rex, a, home, at);
            rig.HandAt(at);
            r = rig.Step();
            closed = r.closed;
        }
        Check(closed && r.latched && !r.outOfBattery, "the barrel pushed up from under it: shut and latched (swing %.3f)", r.swing);
        rig.HandAway();
        // Opened again by hand with the muzzle up, where it doesn't fall.
        PitchPose(80.0f * kDeg, rig.f.gunPose);
        rig.f.releaseHeld = true;
        r = rig.Step(30);
        Check(!r.latched && r.swing < 0.2f, "its muzzle up 80 degrees, the latch let go of: it doesn't fall open (%.1f degrees)", r.swing / kDeg);
        rig.HandAt(barrel);
        rig.Step(2);
        rig.f.hand[0].squeeze = 1.0f;
        for (int i = 0; i <= 45; ++i) {
            float at[3];
            cylinder::PlaceAt(rex, rex.open * i / 45.0f, barrel, at);
            rig.HandAt(at);
            r = rig.Step();
        }
        Check(r.holding && r.swing > rex.open - 0.05f && rig.ejects == 2, "taken by its barrel and broken open by hand (%.1f degrees), its rounds out again", r.swing / kDeg);
        // Flicked shut: open and level, the muzzle thrown up (the hand on the grip) and stopped.
        cylinder::Clear();
        Rig flick;
        flick.f.gun = &rex;
        flick.f.loaded = 0;
        flick.f.releaseHeld = true;
        flick.Step(60);
        flick.f.releaseHeld = false;
        bool shut = false;
        for (int i = 0; i < 90 && !shut; ++i) {
            const float t = std::fmin(i * kDt / 0.25f, 1.0f);
            PitchPose(120.0f * kDeg * t, flick.f.gunPose);
            shut = flick.Step().closed;
        }
        Check(shut, "its muzzle swung up past straight: it falls shut");
    }
    {
        // A rifle taken up and the same revolver back: its count for a moment the rifle's, then its own, lower: no shots of it, no cases.
        cylinder::SetHold(loaderposes::kLoaderInGlove, loaderposes::kFingers);
        cylinder::Clear();
        Rig rig;
        rig.f.loaded = 6;
        rig.Step(60);
        const cylinder::Gun* own = rig.f.gun;
        rig.f.gun = nullptr;
        rig.Step(30);
        rig.f.gun = own;
        rig.f.loaded = 30;
        rig.Step(4);
        rig.f.loaded = 6;
        const int late = rig.Step(4).cases;
        rig.Step(60);
        rig.f.loaded = 5;
        Check(late == 0 && rig.Step(2).cases == 1, "a rifle in between, the count settling: no shots (%d cases); then a shot: one case", late);
    }
    cylinder::SetHold(loaderposes::kLoaderInGlove, loaderposes::kFingers);
    std::printf("%d checks, %d failed, %d skipped\n", g_checks, g_failed, g_skipped);
    return g_failed;
}
