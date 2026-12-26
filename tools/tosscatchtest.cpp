// Tossed from one hand, caught with the other (src/tosscatch.h with src/grenade.h, weapon.txt "tosscatch 1") without the game. PASS or FAIL with the
// numbers; the exit code is the number failed. Each grenade is taken from the chest, carried out and tossed by a hand's own motion, 72 frames a second.
//   t1  tossed up and across from the left hand, caught by the right as its grip closes on it: held there from that frame, its pin in, one event each
//   t2  the same the other way, and to the same hand
//   t3  a grip that closes 13 cm away, or 0.3 s too early, or a hand with something in it: not caught; it's back at the chest once it has fallen
//   t4  the word off: back at the chest the frame it's let go of, as before; and a slow let-go with it on
//   t5  its pin out: the game's throw, as before, with the word on
//   t6  a scripted moment, free hands asleep, the game's count at none while it flies: back at the chest at once
//   t7  a catch is a hold like any other: its pin pulled by the other hand and thrown
//   t8  Apart: a thing 6 cm a frame can't slip between two frames
//   t9  the hands stopped from outside (a level over, a seat: grenades.cpp's guard) with one in the air: back at the chest, one event, none left flying
// Magazines, as src/hands.cpp runs them (src/pouch.cpp and src/handmag.cpp by either hand, the thrown one src/loose.cpp's own flight):
//   m1  the gun put away with a fresh one in the left hand: it stays there; thrown and caught by the right; kept there; the gun back: pushed home by the right
//   m2  the same from the right hand to the left
//   m3  a held gun's (the MP7's): the same, and the gun coming back into a hand never reads as a knock against the one in its well
//   m4  the gun away and nothing carried (the word off): no magazine taken, and one in a hand lost as before
//   m5  which one is caught: within 12 cm, a hand's own and of this gun, in the air; the nearer hand
//   m6  its rounds: those it had, never more than are loose at the belly

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>

#include "../src/grenade.h"
#include "../src/handmag.h"
#include "../src/loose.h"
#include "../src/magrounds.h"
#include "../src/mp7rows.h"
#include "../src/pouch.h"

namespace {
using namespace grenade;
int g_failed = 0, g_counted = 0;
void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[512];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-4s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted;
    g_failed += !pass;
}
constexpr float kDt = 1.0f / 72.0f;
struct Run {
    Settings s;
    Frame f;
    State st;
    Result last;
    int events[16] = {};
    Why why = Why::kNone;
    Run(bool toss) {
        s = Parse("", 0);
        s.on = true;
        s.toss = toss;
        f.dt = kDt;
        f.awake = f.body = true;
        f.count = 3;
        f.neck[1] = 1.4f;
        for (int k = 0; k < 2; ++k) {
            Hand& h = f.hand[k];
            h.tracked = h.read = h.own = h.empty = true;
            h.sensed = true;
            h.pose[0] = h.pose[5] = h.pose[10] = 1.0f;
            Put(k, k ? 0.35f : -0.35f, 1.1f, -0.35f);
        }
    }
    void Put(int k, float x, float y, float z) { f.hand[k].pose[3] = x, f.hand[k].pose[7] = y, f.hand[k].pose[11] = z; }
    // The hand so placed that the grenade's middle in it is at p.
    void PutMiddle(int k, const float* p, float off = 0.0f) {
        Put(k, 0, 0, 0);
        float at[3], lever[3];
        GrenadePoint(f.hand[k], k, s.offset, at, lever);
        Put(k, p[0] - at[0] + off, p[1] - at[1], p[2] - at[2]);
    }
    Result Step() {
        last = Update(s, f, st);
        ++events[static_cast<int>(last.event)];
        if (last.event == Event::kPutBack)
            why = last.why;
        return last;
    }
    int Of(Event e) const { return events[static_cast<int>(e)]; }
    // Taken at the left chest by that hand (its egg's middle), then out in front.
    bool Take(int k) {
        float best[3] = {};
        float size = 1e9f;
        for (float x = -0.3f; x <= 0.1f; x += 0.02f)
            for (float y = -0.6f; y <= 0.1f; y += 0.02f)
                for (float z = -0.4f; z <= 0.2f; z += 0.02f) {
                    const float at[3] = {x, f.neck[1] + y, z};
                    float from[3], n = 1e9f;
                    if (FromNeck(at, f.neck, f.yaw, from) && AtChest(from, s.chestMore, &n) && n < size)
                        size = n, std::memcpy(best, at, sizeof(best));
                }
        Put(k, best[0], best[1], best[2]);
        f.hand[k].squeeze = 0;
        Step();
        f.hand[k].squeeze = 1;
        Step();
        Put(k, k ? 0.2f : -0.2f, 1.1f, -0.4f);
        for (int i = 0; i < 20; ++i)
            Step();
        return st.holding && st.side == k;
    }
    // Thrown at v (m/s) by that hand: moved so for 8 frames, then its grip opened.
    void Toss(int k, float vx, float vy, float vz) {
        Hand& h = f.hand[k];
        const float v[3] = {vx, vy, vz};
        std::memcpy(h.velocity, v, sizeof(v));
        for (int i = 0; i < 12 && st.holding; ++i) {
            for (int a = 0; a < 3; ++a)
                h.pose[a * 4 + 3] += v[a] * kDt;
            if (i >= 8)
                h.squeeze = 0;
            Step();
        }
        std::memset(h.velocity, 0, sizeof(h.velocity));
    }
};

// Tossed from hand `from`, the hand `to` closing on it after `frames`, `off` m to its side.
bool Catch(int from, int to, float off, float early, bool empty, Run& r, float* air) {
    r.f.hand[to].squeeze = 0;
    if (!r.Take(from))
        return false;
    r.Toss(from, from == to ? 0.0f : from ? -0.7f : 0.7f, 1.8f, 0);
    if (r.Of(Event::kTossed) != 1)
        return false;
    r.f.hand[to].empty = empty;
    const int close = static_cast<int>(early / kDt + 0.5f);
    for (int i = 0; i < 400 && r.st.toss.on; ++i) {
        const int at = 20;
        if (i == at - close)
            r.f.hand[to].squeeze = 1;
        if (i < at) {
            r.Put(to, to ? 0.6f : -0.6f, 0.6f, -0.2f);
        } else {
            tosscatch::Toss next = r.st.toss;
            tosscatch::Step(next, kDt, false, 0);
            r.PutMiddle(to, next.p, off);
        }
        if (i == at)
            *air = r.st.toss.t;
        r.Step();
    }
    return r.st.holding && r.st.side == to && !r.st.armed;
}

// ---- Magazines. The room, the view's space and the arms' are one here (y up); the gun upright at kGunAt while a hand has it.
constexpr float kGunAt[3] = {0.0f, 1.2f, -0.45f};
void Upright(const float at[3], float* out) {
    const float m[12] = {1, 0, 0, at[0], 0, 1, 0, at[1], 0, 0, 1, at[2]};
    std::memcpy(out, m, sizeof(m));
}
// One module or the other, fed as hands.cpp feeds them.
struct Mags {
    const handmag::Gun* held = nullptr;  // null: the pouch's own gun
    bool gunIn = true, carried = false, empty = true;
    int side = 0;
    bool took = false, letGo = false, seated = false, cancelled = false, knocked = false, touched = false, mag = false, holding = false;
    float pose[12] = {}, v[3] = {};
    loose::Frame lf;
    Mags(const handmag::Gun* gun) : held(gun) {
        pouch::Clear(), handmag::Clear(), loose::Clear();
        pouch::SetZone(nullptr, true);
        const float one[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
        std::memcpy(lf.roomToArms, one, sizeof(one));
        lf.dt = kDt;
        lf.eye[1] = 1.6f, lf.look[2] = -1.0f;
        for (int i = 0; i < 4; ++i)
            Hand(0, kGunAt, 0.0f, false);
    }
    // A frame: hand s so placed that a magazine in it is at `at`, squeezing; reach: its squeeze takes one there (the belly's, or a thrown one's).
    void Hand(int s, const float at[3], float squeeze, bool reach) {
        float gun[12], here[12], glove[12];
        Upright(kGunAt, gun), Upright(at, here);
        XrPosef head{};
        head.orientation.w = 1.0f, head.position = {0.0f, 1.6f, 0.0f};
        side = s;
        if (held) {
            handmag::GloveFor(*held, here, glove, s);
            handmag::Frame f;
            f.dt = kDt, f.gun = held, f.side = s, f.left = true, f.gunTracked = gunIn, f.carried = carried && !gunIn;
            std::memcpy(f.gunPose, gun, sizeof(gun)), std::memcpy(f.glove, glove, sizeof(glove));
            f.squeeze = squeeze, f.shoulder = reach, f.spare = true, f.handFree = true, f.wellEmpty = empty;
            f.gripRoom[0] = at[0], f.gripRoom[1] = at[1], f.gripRoom[2] = at[2];
            const handmag::Result r = handmag::Update(f);
            took = r.took, letGo = r.letGo, seated = r.seated, cancelled = r.cancelled, knocked = r.flicked, touched = r.touched, mag = r.mag, holding = r.holding;
            std::memcpy(v, r.dropVelocity, sizeof(v));
            if (r.mag)
                std::memcpy(pose, r.magPose, sizeof(pose));
        } else {
            pouch::GloveFor(here, glove, s);
            pouch::Frame f;
            f.dt = kDt, f.head = head, f.left = true, f.leftGrip = {at[0], at[1], at[2]}, f.squeeze = squeeze, f.gun = true, f.gunTracked = gunIn, f.carried = carried && !gunIn;
            std::memcpy(f.gunPose, gun, sizeof(gun)), std::memcpy(f.glove, glove, sizeof(glove));
            f.wellEmpty = empty, f.spare = true, f.forceInside = reach, f.side = s;
            const pouch::Result r = pouch::Update(f);
            took = r.took, letGo = r.letGo, seated = r.seated, cancelled = r.cancelled, mag = r.mag, holding = r.holding;
            std::memcpy(v, r.dropVelocity, sizeof(v));
            if (r.mag)
                std::memcpy(pose, r.magPose, sizeof(pose));
        }
    }
};
// Where a magazine drawn at pose (the gun's frame with it seated) is from its frame: its middle in the well.
void Middle(const loose::Spec& spec, float* out) {
    for (int i = 0; i < 3; ++i)
        out[i] = (spec.boxMin[i] + spec.boxMax[i]) * 0.5f;
}
bool FromHandToHand(const handmag::Gun* gun, int from, char* said, size_t size) {
    const loose::Spec* spec = loose::SpecFor(gun ? "mp7" : "m416");
    if (!spec)
        return std::snprintf(said, size, "no body for it"), false;
    Mags m(gun);
    const int to = 1 - from;
    const float across = from ? -1.0f : 1.0f;
    float at[3] = {-0.35f * across, 0.95f, -0.45f}, middle[3];
    Middle(*spec, middle);
    m.Hand(from, at, 0.0f, false), m.Hand(from, at, 0.0f, false);
    m.Hand(from, at, 1.0f, true);
    const bool took = m.took;
    m.gunIn = false, m.carried = true;  // the gun put away
    int undrawn = 0;
    for (int i = 0; i < 110; ++i)
        m.Hand(from, at, 1.0f, false), undrawn += !m.mag || m.cancelled;
    const bool kept = m.holding && undrawn == 0;
    // Up and across at 1.1 and 2.4 m/s, the hand opened on the way.
    for (int i = 0; i < 8 && !m.letGo; ++i) {
        at[0] += 1.1f * across * kDt, at[1] += 2.4f * kDt;
        m.Hand(from, at, i < 6 ? 1.0f : 0.0f, false);
    }
    const bool left = m.letGo;
    m.lf.hands[from].tracked = m.lf.hands[from].sensed = true;
    Upright(at, m.lf.hands[from].room);
    std::memcpy(m.lf.hands[from].velocity, m.v, sizeof(m.v));
    m.lf.hand = from == 0, m.lf.handSensed = true;
    std::memcpy(m.lf.handRoom, m.lf.hands[from].room, sizeof(m.lf.handRoom)), std::memcpy(m.lf.handVelocity, m.v, sizeof(m.v));
    const int id = loose::ReleaseBy(*spec, 7, m.pose, 0, m.lf, from);
    // It flies; the free hand waits out to its side, open, then goes to it and closes, 6 cm off. The hand fed is the one it's nearer to.
    bool caught = false;
    float reach = 0.0f, air = 0.0f;
    float to3[3] = {0.45f * across, 1.1f, -0.45f};
    int fedOther = 0;
    for (int i = 0; i < 60 && !caught && id; ++i) {
        const loose::Result& r = loose::Step(m.lf);
        air += kDt;
        const auto any = [&](int k) { return k == id; };
        const float* bone = r.poses ? r.pose[0].bone : m.pose;
        if (i >= 24)
            for (int a = 0; a < 3; ++a)
                to3[a] = bone[a * 4] * middle[0] + bone[a * 4 + 1] * middle[1] + bone[a * 4 + 2] * middle[2] + bone[a * 4 + 3] + (a == 0 ? 0.06f : 0.0f);
        float apart[2] = {tosscatch::kNoHand, tosscatch::kNoHand};
        for (int s = 0; s < 2; ++s) {
            float most = 100.0f;
            if (tosscatch::NearestMag(r.pose, r.poses, 7, middle, s == to ? to3 : at, most, any))
                apart[s] = most;
        }
        const int near = tosscatch::Nearer(apart);
        fedOther += near == to;
        reach = tosscatch::kReach;
        const bool there = tosscatch::NearestMag(r.pose, r.poses, 7, middle, near == to ? to3 : at, reach, any) != 0;
        m.Hand(near == to ? to : from, near == to ? to3 : at, near == to && i >= 25 ? 1.0f : 0.0f, there);
        caught = m.took && m.side == to && m.mag;
    }
    if (caught)
        loose::Remove(id);
    float hold[3] = {0.35f * across, 0.95f, -0.45f};
    undrawn = 0;
    for (int i = 0; i < 110 && caught; ++i)
        m.Hand(to, hold, 1.0f, false), undrawn += !m.mag || m.cancelled;
    const bool keeps = caught && m.holding && undrawn == 0;
    // The gun back in the hand that threw it, the magazine brought under the well and up into it.
    m.gunIn = true;
    bool home = false, lost = false;
    for (int i = 0; i < 400 && !home; ++i) {
        const float up = -0.25f + 0.25f * std::fmin(i / 90.0f, 1.0f);
        const float in[3] = {kGunAt[0], kGunAt[1] + up, kGunAt[2]};
        m.Hand(to, in, 1.0f, false);
        home = m.seated, lost = lost || m.cancelled || m.letGo;
    }
    std::snprintf(said, size, "taken %d, kept as the gun went %d, thrown %d, caught %d after %.2f s %.0f cm off (fed %d frames), kept %d, home %d", took, kept, left, caught, air, reach * 100.0f,
                  fedOther, keeps, home);
    return took && kept && left && caught && keeps && home && !lost;
}
void Magazines() {
    char said[256];
    for (int from = 0; from < 2; ++from) {
        const bool ok = FromHandToHand(nullptr, from, said, sizeof(said));
        Report(from ? "m2" : "m1", from ? "the gun away: from the right hand to the left, and home" : "the gun away: from the left hand to the right, and home", ok, "%s", said);
    }
    {
        char other[256];
        const bool a = FromHandToHand(&mp7rows::kMag, 0, said, sizeof(said)), b = FromHandToHand(&mp7rows::kMag, 1, other, sizeof(other));
        // One carried as the gun comes back with its own in: at rest behind the well's mouth, every few cm round it, it never knocks or touches the one in.
        int knocks = 0, starts = 0;
        for (float x = -0.02f; x <= 0.021f; x += 0.02f)
            for (float y = -0.12f; y <= 0.061f; y += 0.03f)
                for (float z = -0.12f; z <= 0.121f; z += 0.02f, ++starts) {
                    Mags m(&mp7rows::kMag);
                    m.empty = false;
                    m.gunIn = false, m.carried = true;
                    const float at[3] = {kGunAt[0] + x, kGunAt[1] + y, kGunAt[2] + z};
                    m.Hand(0, at, 0.0f, false), m.Hand(0, at, 0.0f, false), m.Hand(0, at, 1.0f, true);
                    for (int i = 0; i < 20; ++i)
                        m.Hand(0, at, 1.0f, false);
                    m.gunIn = true;
                    for (int i = 0; i < 20; ++i)
                        m.Hand(0, at, 1.0f, false), knocks += m.knocked || m.touched;
                }
        Report("m3", "the MP7's too, both ways; the gun coming back is no knock", a && b && knocks == 0, "%s | %s | %d of %d", said, other, knocks, starts);
    }
    {
        bool none = true, lost = true;
        for (const handmag::Gun* gun : {static_cast<const handmag::Gun*>(nullptr), &mp7rows::kMag}) {
            const float at[3] = {-0.35f, 0.95f, -0.45f};
            Mags m(gun);
            m.gunIn = false;
            m.Hand(0, at, 0.0f, false), m.Hand(0, at, 0.0f, false), m.Hand(0, at, 1.0f, true);
            none = none && !m.took;
            Mags k(gun);
            k.Hand(0, at, 0.0f, false), k.Hand(0, at, 0.0f, false), k.Hand(0, at, 1.0f, true);
            k.gunIn = false;
            bool drawn = false, gone = false;
            for (int i = 0; i < 90; ++i)
                k.Hand(0, at, 1.0f, false), drawn = drawn || k.mag, gone = gone || k.cancelled;
            lost = lost && !drawn && gone;
        }
        Report("m4", "nothing carried: as before", none && lost, "none taken %d, lost after a second %d", none, lost);
    }
    {
        loose::Pose p[5];
        for (int i = 0; i < 5; ++i) {
            const float at[3] = {0.02f * static_cast<float>(i), 0, 0};
            p[i].id = i + 1, p[i].kind = 7;
            Upright(at, p[i].bone);
        }
        p[0].resting = true, p[1].inGun = true, p[2].kind = 8;  // (id 4: the button's)
        const float middle[3] = {0, -0.1f, 0};
        const auto hand = [](int id) { return id != 4; };
        const auto near = [&](float away, float* d) {
            const float at[3] = {0.08f, -0.1f + away, 0};
            *d = tosscatch::kReach;
            return tosscatch::NearestMag(p, 5, 7, middle, at, *d, hand);
        };
        float d11 = 0, d13 = 0;
        const int in = near(0.11f, &d11), out = near(0.13f, &d13);
        const float both[2] = {0.3f, 0.2f}, left[2] = {0.3f, tosscatch::kNoHand}, no[2] = {tosscatch::kNoHand, tosscatch::kNoHand};
        const bool nearer = tosscatch::Nearer(both) == 1 && tosscatch::Nearer(left) == 0 && tosscatch::Nearer(no) == -1;
        Report("m5", "only a hand's own of this gun, in the air, within 12 cm; the nearer hand", in == 5 && std::fabs(d11 - 0.11f) < 1e-4f && out == 0 && nearer, "#%d at %.2f m, #%d", in,
               d11, out);
    }
    {
        using namespace magrounds;
        Belt b;
        b.partial[0] = 12, b.partials = 1;
        const int seven = Caught(b, 100, 7), none = Caught(b, 100, 0), few = Caught(b, 15, 30);
        InHand h{5, seven};
        const int seat = Seat(b, h, 5, 100, 30);
        Report("m6", "caught with the rounds it had: a part-used one isn't full again", seven == 7 && none == 0 && few == 3 && seat == 7 && b.partials == 1, "%d %d %d, %d into the gun", seven, none,
               few, seat);
    }
}
}  // namespace

int main() {
    float air = 0;
    {
        Run r(true);
        const bool held = Catch(0, 1, 0.05f, 0, true, r, &air);
        Report("t1", "left to right, caught as the grip closes", held && r.Of(Event::kCaught) == 1 && r.Of(Event::kPutBack) == 0 && r.Of(Event::kTaken) == 1, "after %.2f s in the air", air);
    }
    {
        Run a(true), b(true);
        const bool one = Catch(1, 0, 0.05f, 0, true, a, &air), two = Catch(0, 0, 0.0f, 0.05f, true, b, &air);
        Report("t2", "right to left, and by the same hand", one && two, "%d %d", one, two);
    }
    {
        Run far(true), early(true), full(true);
        const bool a = Catch(0, 1, 0.13f, 0, true, far, &air), b = Catch(0, 1, 0, 0.2f, true, early, &air), c = Catch(0, 1, 0, 0, false, full, &air);
        const bool back = far.why == Why::kNotCaught && early.why == Why::kNotCaught && full.why == Why::kNotCaught && far.Of(Event::kPutBack) == 1 && !far.st.toss.on;
        Report("t3", "too far, too early or a full hand: not caught, back at the chest", !a && !b && !c && back, "%d %d %d; %s", a, b, c, WhyWords(far.why));
    }
    {
        Run off(false), slow(true);
        off.Take(0), off.Toss(0, 0.7f, 1.8f, 0);
        slow.Take(0), slow.Toss(0, 0.2f, 0.3f, 0);
        const bool back = off.why == Why::kPinIn && slow.why == Why::kPinIn && off.Of(Event::kTossed) == 0 && slow.Of(Event::kTossed) == 0 && !off.st.holding && !slow.st.holding;
        Report("t4", "the word off, or let go of slowly: back at the chest at once, as before", back, "%s; %s", WhyWords(off.why), WhyWords(slow.why));
    }
    {
        Run r(true);
        r.Take(0);
        r.st.armed = true;
        r.Toss(0, 0, 1.5f, -4.0f);
        Report("t5", "its pin out: the game's throw", r.Of(Event::kThrown) == 1 && r.Of(Event::kTossed) == 0 && !r.st.toss.on, "%.1f m/s", r.last.speed);
    }
    {
        Why got[3] = {};
        for (int w = 0; w < 3; ++w) {
            Run r(true);
            r.Take(0), r.Toss(0, 0.7f, 1.8f, 0);
            if (w == 0)
                r.f.frozen = true;
            else if (w == 1)
                r.f.awake = false;
            else
                r.f.count = 0;
            r.Step();
            got[w] = r.st.toss.on || r.st.holding ? Why::kNone : r.why;
        }
        Report("t6", "a scripted moment, asleep, none left: back at once", got[0] == Why::kScripted && got[1] == Why::kAsleep && got[2] == Why::kNoneLeft, "%s; %s; %s", WhyWords(got[0]),
               WhyWords(got[1]), WhyWords(got[2]));
    }
    {
        Run r(true);
        const bool held = Catch(0, 1, 0, 0, true, r, &air);
        r.Put(1, 0.1f, 1.1f, -0.4f);
        for (int i = 0; i < 10; ++i)
            r.Step();
        r.Put(0, 0.08f, 1.1f, -0.4f);  // (the left hand at its ring)
        r.f.hand[0].trigger = 0;
        r.Step();
        r.f.hand[0].trigger = 1;
        for (int i = 0; i < 30; ++i) {
            r.f.hand[0].pose[3] -= 0.01f;
            r.Step();
        }
        const bool pin = r.st.armed;
        r.Toss(1, 0, 1.0f, -5.0f);
        Report("t7", "caught, its pin pulled and thrown", held && pin && r.Of(Event::kThrown) == 1, "pin %d, thrown %d", pin, r.Of(Event::kThrown));
    }
    {
        const float a[3] = {0, 0, 0}, b[3] = {0.3f, 0, 0}, at[3] = {0.15f, 0.1f, 0};
        const float d = tosscatch::Apart(a, b, at);
        Report("t8", "the way between two frames counts", std::fabs(d - 0.1f) < 1e-5f, "%.3f m", d);
    }
    {
        Run r(true), idle(true);
        r.Take(0), r.Toss(0, 0.7f, 1.8f, 0);
        const bool flew = r.st.toss.on;
        Result out, not_;
        const bool given = GiveUp(r.st, out, Why::kAsleep), again = GiveUp(r.st, not_, Why::kAsleep), none = GiveUp(idle.st, not_, Why::kAsleep);
        r.f.hand[0].squeeze = r.f.hand[1].squeeze = 1;
        r.Step();
        Report("t9", "the hands stopped with one in the air: back at the chest, none left flying",
               flew && given && out.event == Event::kPutBack && out.why == Why::kAsleep && out.side == 0 && !again && !none && !r.st.toss.on && !r.st.holding, "flew %d, side %d", flew, out.side);
    }
    Magazines();
    std::printf("tosscatchtest: %d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
