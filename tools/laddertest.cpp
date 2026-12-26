// Ladders hand over hand, or with the stick (src/ladder.h, header only, as src/ladder.cpp runs it), without the game:
//   1  weapon.txt's word: "ladderhands 0/1", alone, not inside another word; on with no line
//   2  the reader on a made-up memory image: on a ladder, off it, no physics, a context that isn't its own, a state or a number not a ladder's
//   3  the throttle for every way: up and down, the look below -35 degrees, on the ground, got on from the top, turned round
//   4  the rungs: what takes one and what doesn't (near the body, a full hand, a grip held from before, not seen), what lets go
//   5  a ladder simulated as the game's code has it (30 Hz, the throttle a tick late): the stick up and down with the head and the look anywhere, against
//      the stick as it goes today; the hands' pull followed, never faster than the game climbs; hand over hand; both let go; the watch
//   6  the gun's sling, run with the grasp itself: put away on the ladder, back after it in the pistol grip's hand once that hand is open and empty;
//      drawn again by the player; never one put away before; which holster it goes to; what the held-off line says
//   7  where src uses it, word for word (from the project's folder)
//   9  the night of 2026-12-22 over again: the game's scripted camera 0.25 s after getting on, free hands asleep at 0.9 s, then 40 squeezes by turns, each
//      takes, at 30, 72 and 144 pictures a second; whose hands are drawn meanwhile
//   8  the game's code in build\bf3_mem.exe, or the image named after the program (SKIP without it): the state's getter, the climb's reads
// The exit code is the number of failed checks.

#include <cstdarg>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "../src/emptyhands.h"
#include "../src/grasp.h"
#include "../src/holster.h"
#include "../src/inputrules.h"
#include "../src/ladder.h"
#include "../src/laddersling.h"

using namespace ladder;

namespace {
int g_failed = 0, g_count = 0;
void Check(const char* id, bool pass, const char* format, ...) {
    char text[600];
    va_list a;
    va_start(a, format);
    vsnprintf(text, sizeof(text), format, a);
    va_end(a);
    ++g_count;
    g_failed += pass ? 0 : 1;
    printf("%s %-4s %s\n", pass ? "PASS" : "FAIL", id, text);
}

struct Memory {
    std::map<uint32_t, uint8_t> bytes;
    void Put(uint32_t at, const void* p, size_t n) {
        for (size_t i = 0; i < n; ++i)
            bytes[at + static_cast<uint32_t>(i)] = static_cast<const uint8_t*>(p)[i];
    }
    void Word(uint32_t at, uint32_t v) { Put(at, &v, 4); }
    void Float(uint32_t at, float v) { Put(at, &v, 4); }
    bool operator()(uint32_t at, void* out, size_t n) const {
        for (size_t i = 0; i < n; ++i) {
            const auto b = bytes.find(at + static_cast<uint32_t>(i));
            if (b == bytes.end())
                return false;
            static_cast<uint8_t*>(out)[i] = b->second;
        }
        return true;
    }
};
constexpr uint32_t kPhys = 0x20000000, kCtx = 0x21000000, kSup = 0x22000000;
Memory LadderImage() {
    Memory m;
    m.Word(kPhys + 0x64, kCtx);
    m.Word(kPhys + 0x118, kSup);
    m.Word(kSup, 2);
    m.Float(kPhys + 0x15C, -0.2f), m.Float(kPhys + 0x160, 0.5f), m.Float(kPhys + 0x164, 0.0f);
    m.Word(kCtx + 8, 0), m.Word(kCtx + 12, 0x23000000), m.Word(kCtx + 16, 3);
    m.Word(kCtx + 0xE4, kPhys);
    const float v[11] = {10, 20, 30, 1, 0, 0, 1, 0, 8.0f, 0, 0.25f};
    m.Put(kCtx + 0xA0, v, sizeof(v));
    m.Word(kCtx + 0xCC, 1), m.Word(kCtx + 0xD0, 1);
    return m;
}

// The game's side, as its Climbing update has it: 30 ticks a second, the throttle and the look taken at each.
struct Game {
    float height = 12.0f, y = 1.0f, pitch = 0.0f, throttle = 0.0f, tick = 0.0f;
    bool fromTop = false, off = false, top = false;
    int phase = 1;
    float fastest = 0.0f;
    bool wrongWay = false;  // (a made-up build that takes the throttle the other way)
    void Frame(float dt, float gave) {
        tick += dt;
        while (tick >= 1.0f / 30.0f && !off) {
            tick -= 1.0f / 30.0f;
            if (y <= 0.0f && throttle < 0.0f)
                off = true;  // (steps off at the foot)
            if (phase == kStart) {  // (its first tick: from the top or not, only now told)
                phase = kClimb, fromTop = top;
                continue;
            }
            float sign = 1.0f;
            if (pitch < kDownPitch)
                sign = -1.0f, fromTop = false;  // (0x60B317: forgotten with the look low too)
            else if (throttle <= 0.0f)
                fromTop = false;
            else if (fromTop)
                sign = -1.0f;
            const float v = sign * throttle * kSpeed * (wrongWay ? -1.0f : 1.0f);
            fastest = std::max(fastest, std::fabs(v));
            y = std::clamp(y + v / 30.0f, 0.0f, height);
            throttle = gave;  // (a tick late)
        }
    }
    Read Now() const {
        Read r;
        r.ok = r.climbing = !off;
        r.state = off ? 0 : 3;
        r.miss = Miss::kNone;
        r.height = height, r.up = y, r.phase = phase, r.fromTop = fromTop, r.pitch = pitch, r.throttle = throttle, r.ground = y <= 0.001f;
        return r;
    }
};
constexpr float kDt = 1.0f / 72.0f;

HandsIn Rest() {
    HandsIn in;
    in.dt = kDt;
    in.neck[1] = 1.2f;
    for (int i = 0; i < 2; ++i) {
        in.hand[i].tracked = in.hand[i].read = in.hand[i].free = true;
        in.hand[i].at[0] = i ? 0.2f : -0.2f, in.hand[i].at[1] = 1.3f, in.hand[i].at[2] = -0.45f;
    }
    return in;
}
std::string File(const char* path) {
    std::ifstream f(path, std::ios::binary);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
}  // namespace

int main(int argc, char** argv) {
    // 1
    {
        bool on = false;
        const bool a = ReadWord("ladderhands 1", on) && on, b = ReadWord("  ladderhands 0\r", on) && !on, c = ReadWord("ladderhands", on) && on;
        const bool d = !ReadWord("noladderhands 1", on) && !ReadWord("hands 1", on) && !ReadWord("ladderhands_x 0", on);
        Check("1a", a && b && c && d && kOnByDefault, "the word: 1, 0, alone, not inside another; on with no line");
    }
    // 2
    {
        const Memory m = LadderImage();
        const Read r = ReadNow(m, kPhys);
        Check("2a", r.ok && r.climbing && r.phase == 1 && r.fromTop && r.ground && std::fabs(r.up - 2.0f) < 1e-5f && r.height == 8.0f && r.foot[2] == 30.0f &&
                        r.faces[2] == 1.0f && r.pitch == -0.2f && r.throttle == 0.5f,
              "on a ladder: all of it read (%.2f of %.2f m)", r.up, r.height);
        Memory g = m;
        g.Word(kCtx + 16, 0);
        const Read f = ReadNow(g, kPhys);
        Check("2b", f.ok && !f.climbing && f.state == 0 && !ReadNow(m, 0).ok && ReadNow(m, 0).miss == Miss::kNoPhysics, "on the ground: read, not climbing; no physics: nothing");
        g = m, g.Word(kCtx + 0xE4, 0x12345678);
        const Read o = ReadNow(g, kPhys);
        g = m, g.Word(kCtx + 16, 77);
        const Read s = ReadNow(g, kPhys);
        g = m, g.Float(kCtx + 0xC0, NAN);
        const Read h = ReadNow(g, kPhys);
        g = m, g.Word(kPhys + 0x64, 0x30000000);
        const Read c = ReadNow(g, kPhys);
        Check("2c", !o.ok && o.miss == Miss::kOwner && !s.ok && s.miss == Miss::kValues && !h.ok && !h.climbing && !c.ok && c.miss == Miss::kContext,
              "a context not its own, a state past 8, a height not a number, a context not there: refused, each with its why");
        // Where he stands: the rigid body in his character's place, else its proxy's; on the ground too; neither there: not read, the rest as ever.
        g = m, g.Word(kPhys + 0xE0, 0x24000000);
        const float body[3] = {-112.0f, 74.4f, 84.9f}, proxy[3] = {-150.1f, 65.0f, 98.4f};
        g.Put(0x24000000 + 0x120, body, sizeof(body));
        const Read b = ReadNow(g, kPhys);
        g = m, g.Word(kCtx + 16, 0), g.Word(kPhys + 0xE0, 0), g.Word(kPhys + 0x60, 0x25000000), g.Word(0x25000060, 0x26000000), g.Word(0x26000018, 0x27000000);
        g.Put(0x27000030, proxy, sizeof(proxy));
        const Read p = ReadNow(g, kPhys);
        Check("2d", b.haveAt && b.climbing && b.at[0] == body[0] && b.at[2] == body[2] && p.haveAt && p.ok && !p.climbing && p.at[0] == proxy[0] && p.at[1] == proxy[1] && p.pitch == -0.2f && r.ok && !r.haveAt,
              "where he stands: by the body in his character's place, by its proxy, or not read and the rest as ever");
    }
    // 3
    {
        Read r;
        r.ok = r.climbing = true, r.phase = 1, r.height = 8, r.up = 3;
        bool ok = Throttle(r, 0.5f, true, false) == 0.5f && Throttle(r, -0.5f, true, false) == -0.5f && Throttle(r, 0, true, false) == 0;
        r.pitch = -0.8f;
        ok = ok && Throttle(r, 0.5f, true, false) == -0.5f && Throttle(r, -1.0f, false, false) == 1.0f && Throttle(r, 0.5f, true, true) == 0.5f;
        Check("3a", ok, "up is up and down is down, the look level or 46 degrees down; turned round by the watch");
        r.ground = true;
        ok = Throttle(r, -1, true, false) == -1 && Throttle(r, -1, false, false) == 0 && Throttle(r, 1, true, false) == 0;
        r.pitch = 0;
        ok = ok && Throttle(r, 1, false, false) == 1;
        Check("3b", ok, "on the ground: the stick back steps off, a hand never does, forward with the look down never steps off by mistake");
        r.ground = false, r.fromTop = true;
        Check("3c", Throttle(r, 1, false, false) == 0 && Throttle(r, -1, false, false) == -1 && Throttle(r, NAN, false, false) == 0,
              "got on from the top: a tick at rest before up; not a number: nothing");
    }
    // 4
    {
        Read r;
        r.ok = r.climbing = true, r.phase = 1, r.height = 8, r.up = 3;
        const auto takes = [&](auto change, bool openFirst = true) {
            Hands s;
            HandsIn in = Rest();
            change(in);
            const bool tracked = in.hand[1].tracked;
            in.hand[1].squeeze = openFirst ? 0.0f : 0.9f;
            for (int i = 0; i < 3; ++i)
                StepHands(s, in, r);
            in.hand[1].tracked = tracked;
            in.hand[1].squeeze = 0.9f;
            const HandsOut o = StepHands(s, in, r);
            return o.took == 1 ? (o.sling == 1 ? 2 : 1) : 0;
        };
        const int plain = takes([](HandsIn&) {}), near = takes([](HandsIn& in) { in.hand[1].at[2] = -0.1f, in.hand[1].at[1] = 1.0f; });
        const int above = takes([](HandsIn& in) { in.hand[1].at[2] = -0.15f, in.hand[1].at[1] = 1.7f; }), full = takes([](HandsIn& in) { in.hand[1].free = false; });
        const int gun = takes([](HandsIn& in) { in.hand[1].free = false, in.hand[1].openGun = true; }), unseen = takes([](HandsIn& in) { in.hand[1].tracked = false; });
        const int unread = takes([](HandsIn& in) { in.hand[1].read = false; }), nan = takes([](HandsIn& in) { in.hand[1].at[1] = NAN; });
        Check("4a", plain == 1 && above == 1 && near == 0 && full == 0 && unseen == 0 && unread == 0 && nan == 0,
              "a rung: held out %d, over the head %d; not by the belly %d, full %d, not seen %d, its grip not read %d", plain, above, near, full, unseen, unread);
        Check("4b", gun == 2, "the gun in an open hand, squeezed on the ladder: the rung, and the gun to its holster");
        const int shoulder = takes([](HandsIn& in) { in.hand[1].atHolster = true; }), onGun = takes([](HandsIn& in) { in.hand[1].atGun = true; });
        const int turned = takes([](HandsIn& in) { in.hand[1].away = true; });
        const float neck[3] = {0, 1.5f, -0.45f}, there[3] = {0.2f, 1.7f, 0.0f}, beside[3] = {0.5f, 1.5f, -0.45f}, behind[3] = {0, 1.5f, -0.9f}, far[3] = {0, 0, -2.0f};
        Check("4f", shoulder == 0 && onGun == 0 && turned == 0 && !Away(there, neck) && Away(beside, neck) && Away(behind, neck) && !Away(behind, far),
              "none for a squeeze at a holster, on the gun the other hand holds, or away from the ladder (not asked with the ladder's place 2 m off)");
        {
            // The shoulder's place reaches past HeldOut's 15 cm: its upper half was a rung's.
            holster::Settings set;
            const float at[3] = {0.21f, 0.05f, 0.0f}, room[3] = {0.21f, 1.25f, 0.0f}, nk[3] = {0, 1.2f, 0};
            Check("4g", HeldOut(room, nk) && holster::PlaceAt(at, set, nullptr, 0.0f, false) == holster::Place::kRightShoulder, "over the shoulder: held out, but the holster's");
        }
        Hands s;
        HandsIn in = Rest();
        in.hand[1].squeeze = 0.9f;
        bool took = false;
        for (int i = 0; i < 20; ++i)
            took = took || StepHands(s, in, r).took >= 0;
        Check("4c", !took, "a grip held from before the ladder takes nothing till squeezed afresh");
        in.hand[1].squeeze = 0.0f, StepHands(s, in, r), in.hand[1].squeeze = 0.9f, StepHands(s, in, r);
        in.hand[1].read = false;
        int let = -1;
        for (int i = 0; i < 10; ++i)
            let = std::max(let, StepHands(s, in, r).let);
        const bool kept = let < 0 && s.hold[1].on;
        in.hand[1].read = true, in.hand[1].squeeze = 0.1f;
        int frames = 0;
        while (s.hold[1].on && frames < 10)
            StepHands(s, in, r), ++frames;
        Check("4d", kept && frames == kLetGoFrames, "a grip not read never lets go; opened it does in %d frames", frames);
        Read off = r;
        off.climbing = false;
        in.hand[1].squeeze = 0.0f, StepHands(s, in, r), in.hand[1].squeeze = 0.9f, StepHands(s, in, r);
        const bool on = s.hold[1].on;
        StepHands(s, in, off);
        Check("4e", on && !s.hold[1].on, "the ladder left: every rung let go of");
    }
    // 5: the stick
    {
        int bad = 0, badToday = 0, runs = 0;
        for (int head = -180; head < 180; head += 30)
            for (float look : {0.5f, 0.0f, -0.5f, -0.7f, -1.4f})
                for (int push : {1, -1}) {
                    ++runs;
                    Game g, today;
                    g.y = today.y = 6.0f;
                    g.pitch = today.pitch = look;
                    Climb c;
                    for (int i = 0; i < 144; ++i) {
                        const inputrules::MoveOut mo = inputrules::GameMove(0, static_cast<float>(push), 0, true);
                        g.Frame(kDt, StepClimb(c, g.Now(), mo.gameY, 0, kDt).y);
                        today.Frame(kDt, inputrules::GameMove(0, static_cast<float>(push), static_cast<float>(head) / 57.29578f, false).gameY);
                    }
                    bad += (g.y - 6.0f) * push > 2.4f ? 0 : 1;
                    badToday += (today.y - 6.0f) * push > 1.0f ? 0 : 1;
                }
        Check("5a", bad == 0 && badToday > runs / 2, "the stick for 2 s, the head at 12 angles and the look at 5: %d of %d wrong; as it goes today %d", bad, runs, badToday);
        Game g;
        g.y = 11.0f, g.fromTop = true, g.throttle = 1.0f;
        Climb c;
        for (int i = 0; i < 72; ++i)
            g.Frame(kDt, StepClimb(c, g.Now(), 1.0f, 0, kDt).y);
        const float down = g.y;
        for (int i = 0; i < 10; ++i)
            g.Frame(kDt, StepClimb(c, g.Now(), 0.0f, 0, kDt).y);
        for (int i = 0; i < 36; ++i)
            g.Frame(kDt, StepClimb(c, g.Now(), 1.0f, 0, kDt).y);
        Check("5b", down < 9.9f && g.y > down + 0.4f, "got on from the top with the stick forward: down to %.2f m; let go and pushed again: up to %.2f", down, g.y);
        // The same, first seen before the game has said "from the top"; the look dipping 50 degrees down and coming up, the stick held forward all the way.
        Game v;
        v.y = 11.0f, v.phase = kStart, v.top = true;
        Climb cv;
        float rose = 0.0f, row = 0.0f;  // (the most back up in one go)
        for (int i = 0; i < 1000; ++i) {
            v.pitch = i > 40 && (i / 40) % 2 ? -0.87f : 0.0f;
            const float was = v.y;
            v.Frame(kDt, StepClimb(cv, v.Now(), 1.0f, 0, kDt).y);
            row = v.y < was ? 0.0f : row + v.y - was, rose = std::max(rose, row);
        }
        Check("5i", v.y < kOverFoot && rose < 0.06f && !v.off && cv.letDown, "from the top with the look going down and up: down all the way (a tick's %.1f cm back up at most as the look crosses -35), staying at the foot", rose * 100);
        // At the foot with the look 50 degrees down: nothing as it stands, up with the look the mod writes on a ladder.
        Game low, held;
        low.y = held.y = 0.0f, low.pitch = -0.87f, held.pitch = HeldLook(true, -0.87f);
        Climb cl, ch;
        for (int i = 0; i < 144; ++i)
            low.Frame(kDt, StepClimb(cl, low.Now(), 1.0f, 0, kDt).y), held.Frame(kDt, StepClimb(ch, held.Now(), 1.0f, 0, kDt).y);
        Check("5j", low.y < 0.01f && !low.off && held.y > 2.4f && HeldLook(false, -0.87f) == -0.87f && HeldLook(true, 0.4f) == 0.4f && std::isnan(HeldLook(true, NAN)),
              "at the foot aiming 50 degrees down: the look kept at -30 on a ladder climbs (%.2f m; as aimed %.2f)", held.y, low.y);
        Game w;
        w.y = 6, w.wrongWay = true;
        Climb cw;
        for (int i = 0; i < 216; ++i)
            w.Frame(kDt, StepClimb(cw, w.Now(), 1.0f, 0, kDt).y);
        Check("5c", cw.watch.turned && cw.watch.turns == 1 && w.y > 7.5f, "a throttle taken the other way: turned round once, then up (%.2f m)", w.y);
    }
    // 5: the hands
    {
        // One pull of 0.5 m over a second, at each look: the soldier up 0.5 m; the same back.
        float worst = 0.0f;
        for (float look : {0.3f, -0.5f, -1.0f})
            for (int way : {1, -1}) {
                Game g;
                g.y = 5, g.pitch = look;
                Hands s;
                Climb c;
                HandsIn in = Rest();
                in.hand[0].at[1] = 1.5f;
                StepHands(s, in, g.Now());
                in.hand[0].squeeze = 1;
                for (int i = 0; i < 130; ++i) {
                    if (i < 72)
                        in.hand[0].at[1] -= way * 0.5f / 72.0f;
                    g.Frame(kDt, StepClimb(c, g.Now(), 0, StepHands(s, in, g.Now()).climb, kDt).y);
                }
                worst = std::max(worst, std::fabs(g.y - 5.0f - way * 0.5f));
            }
        Check("5d", worst < 0.03f, "a pull of 0.5 m, up and down, three looks: off by %.1f cm at most", worst * 100);
        // A hand faster than the game climbs (3 m/s): never faster, no more than kAhead owed.
        Game g;
        g.y = 5;
        Hands s;
        Climb c;
        HandsIn in = Rest();
        in.hand[0].at[1] = 1.9f, StepHands(s, in, g.Now()), in.hand[0].squeeze = 1, StepHands(s, in, g.Now());
        float most = 0;
        for (int i = 0; i < 100; ++i) {
            if (i < 24)
                in.hand[0].at[1] -= 3.0f / 72.0f;
            const float before = g.y;
            g.Frame(kDt, StepClimb(c, g.Now(), 0, StepHands(s, in, g.Now()).climb, kDt).y);
            most = std::max(most, g.y - before);
        }
        Check("5e", g.fastest <= kSpeed + 1e-4f && g.y > 5.35f && g.y < 5.9f, "a pull of 1 m in a third of a second: %.2f m at %.2f m/s at most", g.y - 5, g.fastest);
        // Hand over hand for 6 s: each hand down 0.4 m in 0.5 s while the other reaches up; let go at last.
        Game h;
        h.y = 2;
        Hands t;
        Climb d;
        HandsIn two = Rest();
        float slack = 0;
        for (int i = 0; i < 432; ++i) {
            const int beat = i / 36, pull = beat % 2;
            const float u = static_cast<float>(i % 36) / 36.0f;
            two.hand[pull].at[1] = 1.6f - 0.4f * u, two.hand[pull].squeeze = 1;
            two.hand[1 - pull].at[1] = 1.2f + 0.4f * u, two.hand[1 - pull].squeeze = u < 0.85f && u > 0.1f ? 0.0f : u >= 0.85f ? 0.2f : 1.0f;
            h.Frame(kDt, StepClimb(d, h.Now(), 0, StepHands(t, two, h.Now()).climb, kDt).y);
        }
        const float up = h.y - 2;
        two.hand[0].squeeze = two.hand[1].squeeze = 0;
        for (int i = 0; i < 20; ++i)
            h.Frame(kDt, StepClimb(d, h.Now(), 0, StepHands(t, two, h.Now()).climb, kDt).y);
        const float held = h.y;
        for (int i = 0; i < 72; ++i) {
            two.hand[0].at[1] -= 0.01f;
            h.Frame(kDt, StepClimb(d, h.Now(), 0, StepHands(t, two, h.Now()).climb, kDt).y);
        }
        slack = std::fabs(h.y - held);
        Check("5f", up > 4.0f && up < 5.0f && t.rungs == 11 && slack < 1e-4f && !h.off, "hand over hand, 11 pulls of 0.4 m: %.2f m up in 6 s, %d rungs; both let go: he stays (%.3f m)", up,
              t.rungs, slack);
        // Both hands still on their rungs, trembling 3 mm: he stays; the game moving him by itself: nothing given.
        Game q;
        q.y = 5;
        Hands u;
        Climb e;
        HandsIn still = Rest();
        StepHands(u, still, q.Now());
        still.hand[0].squeeze = still.hand[1].squeeze = 1;
        for (int i = 0; i < 288; ++i) {
            still.hand[1].at[1] = 1.3f + 0.003f * std::sin(static_cast<float>(i) * 0.9f);
            q.Frame(kDt, StepClimb(e, q.Now(), 0, StepHands(u, still, q.Now()).climb, kDt).y);
        }
        Read top = q.Now();
        top.phase = kOffAtTop;
        still.hand[1].at[1] -= 0.2f;
        const float given = StepHands(u, still, top).climb;
        Check("5g", std::fabs(q.y - 5) < 0.02f && given == 0 && StepClimb(e, top, 1.0f, 0.5f, kDt).y == 1.0f, "hands still: he stays within %.1f cm; climbing off at the top the hands give nothing, the stick as it is",
              std::fabs(q.y - 5) * 100);
        // The stick pushed wins over a hand's pull.
        Climb x;
        Check("5h", StepClimb(x, q.Now(), -1.0f, 1.0f, kDt).y == -1.0f && StepClimb(x, q.Now(), 0.0f, 0.5f, kDt).y == 0.5f, "the stick wins; at rest the hands climb");
    }
    // 6: the sling with the grasp itself (grasp.h's Update), each frame as hands.cpp has them
    {
        struct Try {
            grasp::State g;
            Sling s;
            bool on = true, full[2] = {}, support[2] = {}, own[2] = {true, true}, awake = true;
            float squeeze[2] = {};
            int fell = 0, asked = 0;
            grasp::Result Frame(int asks = -1) {
                SlingIn in;
                in.dt = kDt, in.on = on, in.awake = awake;
                in.held = g.holder == grasp::Holder::kHeld || g.holder == grasp::Holder::kBarrel || g.holder == grasp::Holder::kGlide;
                in.stowed = g.holder == grasp::Holder::kStowed;
                in.trigger = g.trigger, in.barrel = g.barrel, in.asked = asks;
                for (int i = 0; i < 2; ++i)
                    in.open[i] = squeeze[i] < kArm, in.ready[i] = own[i] && !full[i];
                const SlingOut o = StepSling(s, in);
                grasp::Frame f;
                f.dt = kDt, f.enabled = f.haveGun = true;
                for (int i = 0; i < 12; ++i)
                    f.gunRoom[i] = i % 5 == 0 ? 1.0f : 0.0f;
                for (int i = 0; i < 2; ++i) {
                    grasp::HandIn& h = f.hand[i];
                    h.tracked = h.read = true, h.own = own[i];
                    h.squeeze = squeeze[i], h.busy = full[i], h.onSupport = support[i], h.stows = o.stows;
                    for (int k = 0; k < 12; ++k)
                        h.pose[k] = f.gunRoom[k];
                    h.pose[3] = i ? 0.3f : -0.3f;
                }
                f.stowSide = o.stowSide, f.drawSide = o.drawSide;
                asked += o.drawSide >= 0;
                const grasp::Result r = grasp::Update(f, g);
                fell += r.released >= 0;
                return r;
            }
            void Run(int frames) {
                for (int i = 0; i < frames; ++i)
                    Frame();
            }
            bool Held(int side) const { return g.holder == grasp::Holder::kHeld && g.trigger == side; }
            bool Away() const { return g.holder == grasp::Holder::kStowed; }
        };
        Try t;
        t.squeeze[1] = 1, t.Run(5), t.squeeze[1] = 0, t.Run(5);
        const bool away = t.Away() && t.s.ours;
        t.on = false;
        int before = 0;
        while (t.Away() && before < 100)
            t.Frame(), ++before;
        t.Run(30);
        Check("6a", away && t.Held(1) && t.fell == 0 && t.asked == 1 && before > 5 && before < 14, "let go of on the ladder: put away; back in the same hand %d frames off it, asked once", before);
        // The hand still on its last rung as he's off the ladder: nothing till it opens, and opening it drops nothing.
        Try q;
        q.squeeze[1] = 1, q.Run(5), q.squeeze[1] = 0, q.Run(5), q.squeeze[1] = 1, q.Run(20);
        q.on = false;
        q.Run(400);
        const bool waits = q.Away() && q.s.ours && q.asked == 0;
        q.squeeze[1] = 0, q.Run(40);
        Check("6f", waits && q.Held(1) && q.fell == 0, "off the ladder with the hand still squeezed: the gun waits (5.5 s), comes as it opens and stays in it");
        // Two hands on it, the pistol grip's let go of first, then the handguard's: back in the pistol grip's hand. Both ways round.
        bool right = true;
        for (int grip = 0; grip < 2; ++grip) {
            Try h;
            h.g.trigger = grip, h.on = false;
            h.squeeze[0] = h.squeeze[1] = 1, h.support[1 - grip] = true, h.Run(5);
            h.on = true, h.Run(5);
            h.squeeze[grip] = 0, h.Run(6);
            right = right && h.g.holder == grasp::Holder::kBarrel;
            h.support[1 - grip] = false, h.squeeze[1 - grip] = 0, h.Run(4);
            right = right && h.Away();
            h.on = false, h.Run(40);
            right = right && h.Held(grip) && h.fell == 0;
        }
        Check("6g", right, "a two-handed gun, the pistol grip let go of first: put away as the handguard is, back in the pistol grip's hand (either side)");
        // A hand with something in it: waited for, either side; given up 2 s after it opened, never drawn into it.
        bool full = true;
        for (int side = 0; side < 2; ++side) {
            Try h;
            h.g.trigger = side, h.squeeze[side] = 1, h.Run(5), h.squeeze[side] = 0, h.Run(5);
            h.on = false, h.full[side] = true, h.Run(60);
            full = full && h.Away() && h.asked == 0;
            h.full[side] = false, h.Run(5);
            full = full && h.Held(side);
            Try g;
            g.g.trigger = side, g.squeeze[side] = 1, g.Run(5), g.squeeze[side] = 0, g.Run(5);
            g.on = false, g.full[side] = true, g.Run(200), g.full[side] = false, g.Run(40);
            full = full && g.Away() && !g.s.ours && g.asked == 0;
        }
        Check("6h", full, "its hand holding something, or not seen: the gun waits for it, given up %.0f s after that hand opened", kBackMost);
        Try p;
        p.on = false, p.g.holder = grasp::Holder::kStowed, p.g.trigger = -1;
        p.Run(5), p.on = true, p.Run(40), p.on = false, p.Run(72);
        Check("6b", p.Away() && p.asked == 0, "put away before the ladder: it stays put away");
        Try c;
        const grasp::Result left = [&] { c.g.trigger = 0; c.squeeze[0] = 1; return c.Frame(0); }();
        c.Frame();
        const bool ours = c.s.ours;
        grasp::Clear(c.g);  // (drawn again on the ladder, into the right hand)
        c.Frame();
        Check("6c", left.stowed == 0 && ours && !c.s.ours, "a rung's squeeze puts the gun away; drawn again on the ladder it's the player's");
        Sling a;
        a.ours = a.stowedWas = true;
        SlingIn in;
        in.dt = kDt, in.awake = false;
        for (int i = 0; i < 300; ++i)
            in.on = i < 100, StepSling(a, in);
        in.awake = in.stowed = in.open[1] = in.ready[1] = true;
        int back = 0;
        bool keeps = true;
        for (int i = 0; i < 20; ++i) {
            const SlingOut o = StepSling(a, in);
            back += o.drawSide == 1, keeps = keeps && o.keeps;
        }
        Check("6e", a.ours && back > 0 && keeps, "free hands asleep through the climb and after: the gun still comes back once they're awake");
    }
    // 6: which holster it goes to
    {
        using holster::Role;
        holster::Settings set;
        holster::State st;
        holster::SlotIn slots[holster::kSlots];
        slots[0].carried = slots[1].carried = slots[9].carried = true;
        const auto role = [&](int slot) { return laddersling::RoleFor(slots, st, set, slot); };
        st.home[0].role = Role::kSecondary, st.home[1].role = Role::kPrimary;
        const bool swapped = role(0) == Role::kSecondary && role(1) == Role::kPrimary;
        st.home[0].role = Role::kNone;
        const bool other = role(0) == Role::kSecondary;
        st.home[1].role = Role::kNone;
        const bool kit = role(0) == Role::kPrimary && role(1) == Role::kSecondary && role(9) == Role::kNone && role(-1) == Role::kNone;
        // Settle with the role planned: the layout stays.
        st.home[0].role = Role::kSecondary, st.home[1].role = Role::kPrimary, st.gameSlot = 0;
        st.plannedRole[1] = role(0);
        holster::Frame f;
        for (int i = 0; i < holster::kSlots; ++i)
            f.slots[i] = slots[i];
        f.gameSlot = 0;
        holster::After after;
        after.stowed = after.letGo = 1;
        holster::Result r;
        holster::Settle(set, f, after, st, r);
        Check("6i", swapped && other && kit && st.home[0].role == Role::kSecondary && st.home[1].role == Role::kPrimary,
              "the shoulder the player chose for it kept (a swapped pair stays swapped); none yet: the kit's, or the free one");
    }
    // 6: the line for the gun's mechanics held off
    {
        emptyhands::State st;
        emptyhands::In in;
        in.mode = emptyhands::Mode::kOn, in.handsOn = in.weaponKnown = in.ladder = true;
        const bool asleep = emptyhands::GunAsleep(st, in);
        const std::string name = emptyhands::UpName(st, in);
        in.knife = true, in.knifeFramesAgo = 0;
        Check("6j", asleep && name.find("ladder") != std::string::npos && std::string(emptyhands::UpName(st, in)) == "the knife", "no gun drawn on a ladder: held off, and its line says the ladder (%s)", name.c_str());
    }
    // 7
    {
        const std::string input = File("src/input.cpp"), hands = File("src/hands.cpp"), skin = File("src/skin.cpp");
        if (input.empty() || hands.empty() || skin.empty()) {
            printf("SKIP 7    not run from the project's folder\n");
        } else {
            const auto has = [](const std::string& t, const char* line) { return t.find(line) != std::string::npos; };
            Check("7a", has(input, "if (ladder::Climbing()) {") && has(input, "ladder::Stick(w.mo.gameY, w.mo.gameY);") &&
                            has(input, "ladder::Note(ladder::ReadNow(PoseReader(), ladder::On() ? g_pose.physics : 0));"),
                  "input.cpp: the state read each frame with the word on, the stick given on a ladder alone");
            Check("7b", has(hands, "g_useOwnsBy[s] = uo.claimed[s] || ladder::OnRung(s);") && has(hands, "if (f.drawSide < 0 && sling.drawSide >= 0 && !f.hand[sling.drawSide].busy)") &&
                            has(hands, "if (sling.stows && !hf.spentTube) {") && has(hands, "g_holster.plannedRole[s] = laddersling::RoleFor(") &&
                            has(hands, "if (!ladder::Working())"),
                  "hands.cpp: a rung's squeeze nobody else's, the sling, nothing at all with the word off");
            Check("7f", has(hands, "l.atAmmo = held && !grip && neck && h.tracked && grasp::FromNeck(l.at, neck, g_holsterYaw, fromNeck) && ammozone::Inside(fromNeck, ammozone::kPutBackMore);") &&
                            has(hands, "in.haveBody = skin::GameShotEye(in.body);") && has(hands, "in.aim[0] = -std::sin(yaw), in.aim[1] = std::cos(yaw);") &&
                            has(File("src/tutorial_run.cpp"), "ladder::AtOne()};"),
                  "... a reach to the belly beside the other hand's gun is its magazine's; where the game has him stand and face; the tip asked for only beside a ladder");
            Check("7e", has(hands, "const bool frozen = f.frozen && !ladder::HandsLive();") &&
                            has(hands, "f.frozen = (g_scripted.load(std::memory_order_relaxed) && !ladder::OwnHands()) || g_bridging;") &&
                            has(hands, "if (ladder::OwnHands())\r\n        in.scripted = false, in.calm = true;") &&
                            has(input, "if (ladder::HandsLive())\r\n        in.cutscene = in.turn = in.turnArmed = false;") &&
                            has(input, "if (ladder::HandsLive())\r\n        return false;") && has(skin, "run = ladder::OwnHands() ? 0 : run;") &&
                            has(skin, "allowed = allowed || ladder::OwnHands();") && has(skin, "if (ladder::OwnHands())\r\n        return false;"),
                  "the ladder's own camera no scene: to the grips, to the quick-time keys, to his hands and to the picture's arms");
            Check("7d", has(File("src/xr_runtime.cpp"), "aim::Update(yaw, ladder::LookPitch(pitch), stick,"), "xr_runtime.cpp: the look written kept up on a ladder");
            Check("7c", has(skin, "ladder::SetOn(ladder::kOnByDefault);") && has(skin, "bool ladderHands = ladder::kOnByDefault;") && has(skin, "ladder::SetOn(ladderHands);"),
                  "skin.cpp: the default with no line and with no weapon.txt");
        }
    }
    // 8
    {
        const std::string image = File(argc > 1 ? argv[1] : "build/bf3_mem.exe");
        if (image.size() < 0x1300000) {
            printf("SKIP 8    build\\bf3_mem.exe not here\n");
        } else {
            const auto at = [&](uint32_t address, std::initializer_list<int> want) {
                size_t i = address - 0x400000;
                for (int b : want)
                    if (b >= 0 && static_cast<uint8_t>(image[i]) != b)
                        return false;
                    else
                        ++i;
                return true;
            };
            const auto refers = [&](uint32_t from, uint32_t to, std::initializer_list<int> want) {
                for (uint32_t a = from; a < to; ++a)
                    if (at(a, want))
                        return true;
                return false;
            };
            Check("8a", at(0x587420, {0x8B, 0x49, 0x64, 0xE9}) && at(0x15FC4D0, {0x8B, 0x41, 0x10, 0xC3}), "the physics' state: its context at +0x64, the state at +0x10");
            Check("8b", refers(0x60AF50, 0x60B600, {0xD9, 0x9E, 0xC0, 0, 0, 0}) && refers(0x60AF50, 0x60B600, {0xF3, 0x0F, 0x11, 0x86, 0xC8, 0, 0, 0}) &&
                            refers(0x60AF50, 0x60B600, {0x83, 0xBE, 0xCC, 0, 0, 0, 0x01}) && refers(0x60AF50, 0x60B600, {0x80, 0xBE, 0xD0, 0, 0, 0, 0}),
                  "the climb's height +0xC0, how far up +0xC8, phase +0xCC and from the top +0xD0");
            // Taken from above (laddertop.h): 0x005910C0's own reads: the look's pitch (input +0xF4) against LadderAcceptAnglePitch (+0x3C), LadderAcceptAngle (+0x38), the
            // throttle (+4), the answer (+0x30); where he stands; half his radius past the line (+0x2C).
            Check("8c", refers(0x5910C0, 0x5912D0, {0xF3, 0x0F, 0x10, 0x49, 0x3C}) && refers(0x5910C0, 0x5912D0, {0xF3, 0x0F, 0x10, 0x42, 0x38}) && refers(0x5910C0, 0x5912D0, {0xF3, 0x0F, 0x10, 0x86, 0xF4, 0, 0, 0}) &&
                            refers(0x5910C0, 0x5912D0, {0xF3, 0x0F, 0x10, 0x46, 0x04}) && refers(0x5910C0, 0x5912D0, {0xC6, 0x46, 0x30, 0x01}) && refers(0x589930, 0x5899BA, {0xF3, 0x0F, 0x10, 0x4A, 0x2C}) &&
                            at(0x587290, {0x8B, 0x81, 0xE0, 0, 0, 0}) && at(0x15F67F0, {0x8B, 0x41, 0x60, 0x8B, 0x40, 0x18, 0x83, 0xC0, 0x30, 0xC3}),
                  "taken from above only with the look 10 degrees down, his throttle forward, no further than half his radius past its line; where he stands");
        }
    }
    // 9: the night of 2026-12-22, as hands.cpp has it (its LadderHands' `frozen`)
    {
        for (int hz : {30, 72, 144}) {
            const float dt = 1.0f / static_cast<float>(hz);
            Game g;
            g.y = 0.0f, g.height = 9.47f;
            Hands s, was;  // (was: as before, a scripted camera's every squeeze refused)
            Climb c;
            Show show;
            HandsIn in = Rest();
            in.dt = dt;
            float t = 0.0f, holdFrom = 0.0f, holdTo = 0.0f, anyOff = 0.0f;
            bool ownAll = true;
            const auto frame = [&](float stick) {
                const bool scripted = t > 0.25f, live = !g.off && g.phase <= kClimb;
                const bool frozen = scripted && !live;
                for (int i = 0; i < 2; ++i)
                    in.hand[i].free = !frozen;
                const Read now = g.Now();
                const HandsOut o = StepHands(s, in, now);
                HandsIn old = in;
                for (int i = 0; i < 2; ++i)
                    old.hand[i].free = !scripted;
                StepHands(was, old, now);
                StepShow(show, live, o.any, stick != 0.0f, dt);
                ownAll = ownAll && (!o.any || show.own);
                g.Frame(dt, StepClimb(c, now, stick, o.climb, dt).y);
                t += dt;
            };
            while (t < 1.2f)
                frame(0.0f);
            const bool atRest = show.own;
            holdFrom = g.y;
            float asked = 0.0f;
            for (int n = 0; n < 40; ++n) {  // (0.45 s a pull of 20 cm, the other hand open on its way up meanwhile)
                const int hand = n % 2, frames = static_cast<int>(0.45f / dt + 0.5f);
                for (int i = 0; i < frames; ++i) {
                    const float u = static_cast<float>(i + 1) / static_cast<float>(frames);
                    in.hand[hand].squeeze = 1.0f, in.hand[hand].at[1] = 1.5f - 0.2f * u;
                    in.hand[1 - hand].squeeze = n && u < 0.2f ? 1.0f : 0.0f, in.hand[1 - hand].at[1] = 1.3f + 0.2f * u;
                    frame(0.0f);
                }
                asked += 0.2f * static_cast<float>(frames - 1) / static_cast<float>(frames);  // (from where it was squeezed on)
            }
            holdTo = g.y;
            in.hand[0].squeeze = in.hand[1].squeeze = 0.0f;
            for (int i = 0; i < hz; ++i)
                frame(0.0f);
            anyOff = std::fabs(g.y - holdTo);
            const int byHands = s.rungs, before = was.rungs;
            const bool still = show.own && !s.hold[0].on && !s.hold[1].on;
            for (int i = 0; i < hz / 2; ++i)
                frame(1.0f);
            const bool stick = !show.own;
            Check(hz == 30 ? "9a" : hz == 72 ? "9b" : "9c", byHands == 40 && before == 0 && atRest && ownAll && still && stick && std::fabs(holdTo - holdFrom - asked) < 0.05f && anyOff < 0.05f,
                  "%d pictures a second, the gun away and the game's camera on: 40 squeezes by turns, %d take (as before: %d), %.2f m up for %.2f m pulled, his own hands drawn; "
                  "both open he stays; the stick: the game's arms",
                  hz, byHands, before, holdTo - holdFrom, asked);
        }
        Show s;
        for (int i = 0; i < 72; ++i)
            StepShow(s, true, false, false, kDt);
        const bool rest = s.own;
        for (int i = 0; i < 5; ++i)
            StepShow(s, true, false, true, kDt);
        const bool brushed = s.own;
        for (int i = 0; i < 10; ++i)
            StepShow(s, true, false, true, kDt);
        const bool climbing = s.own, taken = StepShow(s, true, true, false, kDt), top = StepShow(s, false, true, false, kDt);
        Check("9d", rest && brushed && !climbing && taken && !top, "whose hands: his at rest, through a brush of the stick, the game's as it climbs, his the frame one takes hold, the game's as it moves him off");
    }
    printf("%d checks, %d failed\n", g_count, g_failed);
    return g_failed;
}
