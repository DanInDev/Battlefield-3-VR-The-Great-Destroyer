// An empty magazine or belt box pulled off by hand stays off (src/emptymag.h, weapon.txt "emptystays"), through handmag.cpp and pouch.cpp themselves on scripted
// frames at 72 Hz: the PKP's box, the M249's and the AS Val's magazine with their own rows (src/pkprows.h, m249rows.h, asvalrows.h), and the M416's.
//   e1  the rule and the word
//   e2  empty: pulled off, 14 cm away and back near the well, it stays in the hand, said once; let go of there it falls; from 30 cm away it goes home as ever
//   e3  with rounds in it, or the word off: home again from 14 cm, as before (what the player saw)
//   e4  a fresh one from the belly goes home at once, whatever was in the old one
//   e5  the M416's, by its well

#include <cmath>
#include <cstdio>
#include <cstring>

#include "../src/asvalrows.h"
#include "../src/emptymag.h"
#include "../src/handmag.h"
#include "../src/m249rows.h"
#include "../src/pkprows.h"
#include "../src/pouch.h"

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

void Compose(const float* a, const float* b, float* out) {
    float r[12];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 4; ++j)
            r[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j];
        r[i * 4 + 3] += a[i * 4 + 3];
    }
    std::memcpy(out, r, sizeof(r));
}

struct Gun {
    const char* name;
    const handmag::Gun* gun;
    const float* front;
};
handmag::Frame Base(const Gun& g) {
    handmag::Frame f;
    f.dt = kDt;
    f.gun = g.gun;
    std::memcpy(f.gunPose, kGunPose, sizeof(f.gunPose));
    std::memcpy(f.frontGrip, g.front, sizeof(f.frontGrip));
    f.left = f.spare = true;
    return f;
}
// The left hand's middle at this place on the gun, turned as it holds the box.
void GloveAt(const handmag::Gun& gun, const float* place, float* glove) {
    float hold[12], in[12];
    handmag::HoldFor(gun, hold);
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            in[i * 4 + j] = hold[j * 4 + i];
        in[i * 4 + 3] = place[i] - (in[i * 4] * kHandInGlove[0] + in[i * 4 + 1] * kHandInGlove[1] + in[i * 4 + 2] * kHandInGlove[2]);
    }
    Compose(kGunPose, in, glove);
}
// The box in the hand with its place on the gun off its seat by this.
void Off(const handmag::Gun& gun, const float* off, float* glove) {
    const float mag[12] = {1, 0, 0, off[0], 0, 1, 0, off[1], 0, 0, 1, off[2]};
    float in[12];
    Compose(kGunPose, mag, in);
    handmag::GloveFor(gun, in, glove);
}
bool LidUp(const handmag::Gun& gun, handmag::Frame& f) {
    const handmag::BeltGun& b = *gun.belt;
    const auto at = [&](float a, float* p) {
        const float c = std::cos(a), s = std::sin(a), y = b.lidGrab[1] - b.lidHinge[0], z = b.lidGrab[2] - b.lidHinge[1];
        p[0] = b.lidGrab[0], p[1] = b.lidHinge[0] + c * y - s * z, p[2] = b.lidHinge[1] + s * y + c * z;
    };
    float p[3];
    at(0.0f, p), GloveAt(gun, p, f.glove);
    handmag::Update(f);
    f.squeeze = 1.0f;
    bool up = false;
    const bool taken = handmag::Update(f).lidTaken;
    for (int i = 1; i < 80 && !up; ++i) {
        at(0.02f * i, p), GloveAt(gun, p, f.glove);
        up = handmag::Update(f).lidUp;
    }
    f.squeeze = 0.0f;
    handmag::Update(f);
    return taken && up;
}
// The well's mouth, off the seat: where a box starts its way on.
void MouthOf(const Gun& g, float* mouth) {
    mouth[0] = mouth[2] = 0.0f, mouth[1] = g.gun->mouth;
    if (const handmag::BoxWay* const w = g.gun->way)
        for (int a = 0; a < 3; ++a)
            mouth[a] = w->on[0][1 + a * 4] * g.gun->top[0] + w->on[0][1 + a * 4 + 1] * g.gun->top[1] + w->on[0][1 + a * 4 + 2] * g.gun->top[2] + w->on[0][1 + a * 4 + 3] - g.gun->top[a];
}
struct Saw {
    bool out = false, caughtNear = false, staysOnce = false, caughtFar = false, letGo = false, dropped = false;
    int stays = 0;
    float outApart = 0.0f;
};
// Pulled off, 14 cm from where it goes in and back to 4 cm; then let go of there, or 30 cm away and back.
Saw Pull(const Gun& g, bool empty, bool drop) {
    Saw s;
    handmag::Clear();
    handmag::BeltReset();
    handmag::Frame f = Base(g);
    f.gun = nullptr;
    handmag::Update(f);
    f = Base(g);
    handmag::Update(f);
    if (g.gun->belt && !LidUp(*g.gun, f))
        return s;
    GloveAt(*g.gun, g.gun->grab, f.glove);
    handmag::Update(f);
    f.squeeze = 1.0f;
    if (!handmag::Update(f).grabbed)
        return s;
    // Off along its own way, or straight down.
    const float none[3] = {};
    const handmag::BoxWay* const w = g.gun->way;
    float last[3] = {};
    for (int i = 1; i < 400 && !s.out; ++i) {
        if (w) {
            const float t = 0.25f * i;
            const int k = static_cast<int>(t) < w->offCount - 1 ? static_cast<int>(t) : w->offCount - 1;
            float in[12];
            Compose(kGunPose, w->off[k] + 1, in);
            handmag::GloveFor(*g.gun, in, f.glove);
            for (int a = 0; a < 3; ++a)
                last[a] = w->off[k][1 + a * 4 + 3];
        } else {
            last[1] = -0.004f * i;
            const float at[3] = {g.gun->grab[0], g.gun->grab[1] + last[1], g.gun->grab[2]};
            GloveAt(*g.gun, at, f.glove);
        }
        s.out = handmag::Update(f).pulledOut;
    }
    if (!s.out)
        return s;
    f.wellEmpty = true, f.outEmpty = empty;
    float mouth[3];
    MouthOf(g, mouth);
    const auto go = [&](const float* to, int frames, bool& caught) {
        const float from[3] = {last[0], last[1], last[2]};
        for (int i = 1; i <= frames && !caught; ++i) {
            for (int a = 0; a < 3; ++a)
                last[a] = from[a] + (to[a] - from[a]) * i / frames;
            Off(*g.gun, last, f.glove);
            const handmag::Result r = handmag::Update(f);
            caught = r.caught;
            s.stays += r.stays;
        }
    };
    const float away[3] = {mouth[0], mouth[1] - 0.14f, mouth[2]}, close[3] = {mouth[0], mouth[1] - 0.04f, mouth[2]}, far_[3] = {mouth[0], mouth[1] - 0.30f, mouth[2]};
    go(away, 20, s.caughtNear), go(close, 20, s.caughtNear);
    if (s.caughtNear)
        return s;
    if (drop) {
        f.squeeze = 0.0f;
        const handmag::Result r = handmag::Update(f);
        s.letGo = r.letGo, s.dropped = r.letGo && !r.caught && !r.seated && !handmag::Holding();
        return s;
    }
    bool no = false;
    go(far_, 20, no), go(close, 30, s.caughtFar);
    return s;
}

}  // namespace

int main() {
    // ---- e1 ----
    {
        emptymag::Hold h;
        const bool before = h.Stays(true, 0.05f);
        h.PulledOut();
        const bool near_ = h.Stays(true, 0.05f) && h.Stays(true, 0.24f) && h.Stays(true, 0.05f), once = h.Said() && !h.Said();
        const bool rounds = h.Stays(false, 0.05f);
        const bool away = !h.Stays(true, 0.25f) && !h.Stays(true, 0.05f);
        h.PulledOut();
        const bool again = h.Stays(true, 0.05f) && h.Said();
        h.Fresh();
        Check(!before && near_ && once && !rounds && away && again && !h.Stays(true, 0.05f), "e1 an empty one just pulled out stays till it has been 25 cm off; one with rounds, a fresh one: never; said once for each");
        bool on = false;
        Check(emptymag::kOnByDefault && emptymag::Line("emptystays 1\r", on) && on && emptymag::Line(" emptystays 0", on) && !on && emptymag::Line("emptystays", on) && on && !emptymag::Line("empty 0", on),
              "e1 the word: emptystays 1 without a line, 0 as before it");
    }
    // ---- e2 to e4 ----
    const Gun guns[] = {{"the PKP's box", &pkprows::kMag, pkprows::kLeftPalm}, {"the M249's box", &m249rows::kMag, m249rows::kLeftPalm}, {"the AS Val's magazine", &asvalrows::kMag, asvalrows::kLeftPalm}};
    for (const Gun& g : guns) {
        const Saw empty = Pull(g, true, false), let = Pull(g, true, true), rounds = Pull(g, false, false);
        std::snprintf(what, sizeof(what), "e2 %s, empty: out %d; 14 cm off and back near: home %d (said %d times); 30 cm off and back: home %d", g.name, empty.out, empty.caughtNear, empty.stays, empty.caughtFar);
        Check(empty.out && !empty.caughtNear && empty.stays == 1 && empty.caughtFar, what);
        std::snprintf(what, sizeof(what), "e2 %s, empty, let go of near the well: it falls (%d)", g.name, let.dropped);
        Check(let.out && let.dropped, what);
        std::snprintf(what, sizeof(what), "e3 %s with rounds in it, or \"emptystays 0\": home from there as before (%d), nothing said (%d)", g.name, rounds.caughtNear, rounds.stays);
        Check(rounds.out && rounds.caughtNear && rounds.stays == 0, what);
        // A fresh one, the old one gone empty.
        handmag::Clear();
        handmag::Frame f = Base(g);
        f.wellEmpty = f.outEmpty = true;
        float mouth[3];
        MouthOf(g, mouth);
        const float start[3] = {mouth[0], mouth[1] - 0.20f, mouth[2]};
        Off(*g.gun, start, f.glove);
        handmag::Update(f);
        f.squeeze = 1.0f, f.shoulder = true;
        const bool took = handmag::Update(f).took;
        f.shoulder = false;
        bool caught = false;
        for (int i = 1; i <= 30 && !caught; ++i) {
            float at[3];
            for (int a = 0; a < 3; ++a)
                at[a] = start[a] + (mouth[a] - start[a]) * i / 30.0f;
            Off(*g.gun, at, f.glove);
            caught = handmag::Update(f).caught;
        }
        std::snprintf(what, sizeof(what), "e4 %s: a fresh one from the belly (%d), never 25 cm off, goes home (%d)", g.name, took, caught);
        Check(took && caught, what);
        handmag::Clear();
    }
    // ---- e4b: a recenter turns the room, not him (pouch.cpp RoomMoved): his shoulders and his belly stay where they are ----
    {
        const auto head = [](float degrees) {
            XrPosef p{};
            const float half = degrees * 0.5f * 3.14159265f / 180.0f;
            p.orientation = {0.0f, std::sin(half), 0.0f, std::cos(half)};
            return p;
        };
        const auto body = [] {
            float neck[3], yaw = 0.0f;
            return pouch::BodyFrame(neck, yaw) ? yaw * 180.0f / 3.14159265f : 999.0f;
        };
        float moved = 0.0f, thrown = 0.0f, told = 0.0f;
        for (const float turned : {20.0f, 30.0f, 40.0f, 60.0f, -30.0f})
            for (const bool says : {true, false}) {
                for (int k = 0; k < 720; ++k)
                    pouch::BodyOnly(head(0.0f), kDt);
                for (int k = 0; k <= 36; ++k)
                    pouch::BodyOnly(head(turned * k / 36.0f), kDt);
                for (int k = 0; k < 720; ++k)
                    pouch::BodyOnly(head(turned), kDt);
                const float before = body() - turned, room = pouch::RoomTurn();
                if (says)
                    pouch::RoomMoved();
                float& worst = says ? moved : thrown;
                for (int k = 0; k < 36; ++k) {
                    pouch::BodyOnly(head(0.0f), kDt);
                    worst = std::fmax(worst, std::fabs(body() - before));
                }
                if (says)
                    told = std::fmax(told, std::fabs(std::remainder((pouch::RoomTurn() - room) * 180.0f / 3.14159265f - turned, 360.0f)));
            }
        std::snprintf(what, sizeof(what), "e4b a recenter after he sat turned: his body stays as it was (%.2f degrees; not told %.1f), the turn told to %.2f", moved, thrown, told);
        Check(moved < 0.1f && told < 0.1f && thrown > 25.0f, what);
    }
    // ---- e5 ----
    for (const bool empty : {true, false}) {
        pouch::Clear();
        float seated[12];
        pouch::GloveFor(kGunPose, seated);
        pouch::Frame f;
        f.dt = kDt;
        f.left = f.gun = f.spare = true;
        std::memcpy(f.gunPose, kGunPose, sizeof(f.gunPose));
        f.head.orientation.w = 1.0f;
        f.leftGrip = {0.0f, -2.0f, 0.0f};
        const auto at = [&](float down, float side) {
            std::memcpy(f.glove, seated, sizeof(f.glove));
            for (int i = 0; i < 3; ++i)
                f.glove[i * 4 + 3] += -kGunPose[i * 4 + 1] * down + kGunPose[i * 4] * side;
        };
        at(0.0f, 0.0f);
        pouch::Update(f);
        f.squeeze = 1.0f;
        const bool grabbed = pouch::Update(f).grabbed;
        bool out = false;
        for (int i = 1; i < 60 && !out; ++i)
            at(0.005f * i, 0.0f), out = pouch::Update(f).pulledOut;
        f.wellEmpty = true, f.outEmpty = empty;
        const auto go = [&](float d0, float s0, float d1, float s1, int& stays) {
            bool caught = false;
            for (int i = 0; i <= 25 && !caught; ++i) {
                at(d0 + (d1 - d0) * i / 25.0f, s0 + (s1 - s0) * i / 25.0f);
                const pouch::Result r = pouch::Update(f);
                caught = r.caught, stays += r.stays;
            }
            return caught;
        };
        int stays = 0;
        bool home = go(0.12f, 0.0f, 0.13f, 0.15f, stays) || go(0.13f, 0.15f, 0.11f, 0.0f, stays);  // (well to the side of it and back under it)
        bool later = false;
        if (!home)
            later = !go(0.11f, 0.0f, 0.32f, 0.0f, stays) && go(0.32f, 0.0f, 0.11f, 0.0f, stays);
        std::snprintf(what, sizeof(what), "e5 the M416's, %s: taken %d, out %d; 15 cm to the side and back: caught %d (said %d times); then from 32 cm: %d", empty ? "empty" : "with rounds", grabbed, out, home, stays, later);
        Check(grabbed && out && (empty ? !home && stays == 1 && later : home && stays == 0), what);
    }
    pouch::Clear();
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
