// Ladders climbed by hand, the whole of it: src/ladder.cpp itself (with laddergrab.h, laddergrips.h, ladderglove.h) over a made-up soldier at each of the
// campaign's ladders, without the game:
//   1  the campaign's ladders: each found by where he stands and by its foot, the world into its space and back; the spots: a rail or a rung of the mesh,
//      never on a rung's own height when on a rail
//   2  a squeeze from the ground before each, either hand, looking up to 77 degrees off it: he's on it, no use key's squeeze, the hand's pull from the squeeze
//   3  a squeeze from the floor above each, the gun level, up or down: on it and turned; his back to the way out, turning away on the way, a ladder the game
//      doesn't take him on, from beside its top, a top that carries nobody: never pushed off, and brought back; the ways it gives up, each with its why. The made-up soldier above goes by the game's own rule
//      (laddertop.h) and the places of 2026-12-23: with the look level, as it was, nobody is taken and the stick walks him off the far side
//   4  what takes none: too far, a full hand, a squeeze held from before, a holster's place, the belly's ammunition, behind the wall, the word off (nothing of
//      it left behind), and no push once the hands' step has stopped
//   5  from the ground to the top and down again by the hands alone, by the stick alone and by both mixed, at 30, 72 and 144 pictures a second; his feet
//      down, he's off it; both let go: he stays. Down to the very ground a push at a time; the stick with a hand on it; the stick alone from above ("ladderstick 1")
//   6  the gloves: on the spot of the ladder they took while he climbs, to a tenth of a millimetre once drawn; the arm with them
//   7  the rows of laddergrips.h: a turn and a shift, a hand's own fingers
// The exit code is the number of failed checks.

#include <cstdarg>
#include <cstdio>
#include <string>
#include <vector>

#include "../src/armik.h"
#include "../src/handpose.h"
#include "../src/input.h"
#include "../src/inputrules.h"
#include "../src/ladder.h"
#include "../src/laddergrab.h"
#include "../src/ladderglove.h"
#include "../src/log.h"

#include <windows.h>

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
std::vector<std::string> g_log;
bool Said(const char* what) {
    for (const std::string& s : g_log)
        if (s.find(what) != std::string::npos)
            return true;
    return false;
}
int g_buzzes = 0;
}  // namespace

void Log(const char* format, ...) {
    char text[900];
    va_list a;
    va_start(a, format);
    vsnprintf(text, sizeof(text), format, a);
    va_end(a);
    g_log.push_back(text);
}
namespace input {
void Buzz(int, float, float, float) { ++g_buzzes; }
bool QteFightHolds() { return false; }
bool g_fires = false;
bool FireButtonHeld() { return g_fires; }
}  // namespace input

namespace {
using namespace laddergrab;

// The soldier at one of the ladders, as the game has it: on foot he walks with the stick (4 m/s), onto the ladder as he touches it with forward pressed,
// looking within 90 degrees of it; on it as laddertest's; within 1.76 m of the top, going up, it carries him off by itself; from the top 1.8 m down it.
// From above as 0x005910C0 has it (laddertop.h): on the ladder's top, no more than 17.5 cm past its line, throttle forward, looking out and 10 degrees down or
// more: set 29 cm under its top. The top carries him till 41 cm past the line, sinking as his round foot goes over it (74.39 on it, 74.28 at 31 cm, 74.23 at
// 36: read on the roof of Night Shift on 2026-12-23); from there he drops the ladder's height. Beside that top (or with one that carries nobody) there's only
// the floor: his round foot, 35 cm, drops off its edge.
struct Man {
    const Place* p = nullptr;
    float x = 0.0f, y = 0.0f, z = 0.6f;  // his feet, ladder space
    float facing = 0.0f;                 // his look's angle from "at the ladder", radians
    bool climbs = false, above = false;
    int phase = 0;
    float tick = 0.0f, throttle = 0.0f, strafe = 0.0f, up = 0.0f;
    int fell = 0;
    bool deaf = false;                   // (the game doesn't take him, whatever he does)
    float furthest = -9.0f;              // above: how far out he came
    float pitch = 0.0f;                  // the look's, as the mod writes it
    bool drops = false, haveAt = false;  // (his feet read)
    bool carries = true;                 // the ladder's top lets him stand on it past the floor's edge
    float edge = -0.29f;                 // that edge (not measured in the game: the wall's distance from the rails, the furthest back it can be)
    float beside = -9.0f;                // how far past it he came where nothing else carries him
    float gap = 0.0f;                    // the ladder's foot over the ground (75 cm on Night Shift's); what the game says of his height stops at that foot
    static float Sunk(float z) { return z < 0.06f ? 0.0f : 0.35f - std::sqrt(std::fmax(0.1225f - (z - 0.06f) * (z - 0.06f), 0.0f)); }
    static inline float share = 0.0f;    // how far up the last ladder he was: what the next one's first tick still tells (the log of 2026-12-22, 22:17:05)
    void Tick() {
        constexpr float dt = 1.0f / 30.0f;
        if (drops) {
            y = std::fmax(y - 0.3f, 0.0f);
            return;
        }
        if (!climbs) {
            // (Forward: at the ladder, turned by his facing. The floor above is behind the ladder: facing 0 looks out over the edge there.)
            const float sign = above ? 1.0f : -1.0f, c = std::cos(facing), s = std::sin(facing);
            const float fx = s, fz = sign * c, rx = above ? -c : c, rz = above ? s : s;
            const float vx = fx * throttle + rx * strafe, vz = fz * throttle + rz * strafe;
            x += vx * 4.0f * dt, z += vz * 4.0f * dt;
            const bool touches = std::fabs(x) < 0.45f && (above ? z > -0.35f : z < 0.40f);
            if (!above)
                z = std::fmax(z, 0.35f);  // (the wall)
            if (above) {
                furthest = std::fmax(furthest, z);
                const bool onTop = carries && std::fabs(x) < 0.45f;
                y = p->height - Sunk(onTop ? z : std::fmin(z - edge, 0.35f) + 0.06f);
                beside = onTop ? beside : std::fmax(beside, z - edge);
                if (z > (onTop ? 0.41f : edge + 0.35f)) {
                    drops = true, ++fell;
                    return;
                }
                if (!deaf && std::fabs(x) < 0.45f && z > -0.35f && z <= 0.175f && throttle > 0.0f && c > 0.0f && pitch <= -0.17453f)
                    climbs = true, phase = 0, up = p->height - 0.29f, y = up, x = 0.0f, z = 0.43f;
                return;
            }
            if (!deaf && touches && throttle >= 0.0f && std::fabs(throttle) + std::fabs(strafe) > 0.05f && c > 0.0f)
                climbs = true, phase = 0, up = -gap, y = up, x = 0.0f, z = 0.38f;
            return;
        }
        const bool ground = up <= -gap + 0.001f;
        struct Kept {
            const Man& m;
            ~Kept() { share = m.up / m.p->height; }
        } kept{*this};
        if (phase == 0) {
            phase = above ? 4 : 1;
        } else if (phase == 4) {
            up -= 2.6f * dt;
            if (up < p->height - 1.85f)
                phase = 1;
        } else if (phase == 2) {
            up += 2.6f * dt;
            if (up >= p->height)
                climbs = false, above = true, up = p->height, y = p->height, z = -0.5f, facing = 3.1415927f;  // (his back to the edge)
        } else {
            if (ground && throttle < 0.0f) {
                climbs = false, above = false, y = -gap, z = 0.8f;
                return;
            }
            up = std::fmax(up + throttle * ladder::kSpeed * dt, -gap);
            if (up > p->height - 1.76f && throttle > 0.0f)
                phase = 2;
        }
        y = up;
    }
    ladder::Read Now() const {
        ladder::Read r;
        r.ok = true, r.miss = ladder::Miss::kNone;
        r.climbing = climbs, r.state = climbs ? 3 : drops ? 2 : 0;
        const float stands[3] = {x, y, z};
        if ((r.haveAt = haveAt))
            ToWorld(*p, stands, r.at);
        for (int i = 0; i < 3; ++i)
            r.foot[i] = p->foot[i];
        r.faces[0] = p->faces[0], r.faces[2] = p->faces[1];
        r.height = p->height, r.up = phase == 0 && climbs ? share * p->height : std::fmax(up, 0.0f), r.phase = phase, r.throttle = throttle, r.ground = climbs && up <= -gap + 0.001f;
        if (r.haveAt && climbs)
            r.up = r.at[1] - r.foot[1];  // (ladder::ReadNow's)
        return r;
    }
};

// The player at it: the room's way into the world, his head, his hands (in ladder space), his stick.
struct Play {
    Man man;
    float dt = 1.0f / 72.0f;
    float roomTurn = 0.7f;           // the room's own turn in the world
    float headTurn = 0.0f;           // his head's from "at the ladder" (above: out over the edge)
    float hand[2][3] = {};           // ladder space, from his feet's height (y) and place
    float squeeze[2] = {};
    float fromGun[2] = {9.0f, 9.0f};
    bool free[2] = {true, true}, openGun[2] = {}, holster[2] = {}, ammo[2] = {};
    float lean[3] = {};              // his eyes off where the soldier stands, ladder space
    bool told = true;                // the game's aim and its own eye known
    float stick[2] = {};
    float gunPitch = 0.0f;           // where the gun (or the head) points, up positive: what the look's given to be written with
    bool before = false;             // (as it was: the look written as aimed on the floor above)
    bool gunHeld = false, stowed = false;
    int trigger = -1;
    bool awake = true;
    float m[12] = {}, head[3] = {};  // this frame's room to world, his eyes in the room
    int origin[3] = {};
    float world[2][3] = {};
    bool rung[2] = {};
    int sentUse = 0;                 // frames a squeeze was nobody's (a use key would go out)
    ladder::SlingOut sling;

    void Frame() {
        const Place& p = *man.p;
        ladder::Note(man.Now());
        // The eyes 1.7 m over his feet; the room so that they are at its (0.3, 1.7, -0.2).
        head[0] = 0.3f, head[1] = 1.7f, head[2] = -0.2f;
        const float feet[3] = {man.x + lean[0], man.y + lean[1], man.z + lean[2]}, stands[3] = {man.x, man.y + 1.7f, man.z};
        float at[3];
        ToWorld(p, feet, at);
        at[1] += 1.7f;
        const float c = std::cos(roomTurn), s = std::sin(roomTurn);
        const float turn[9] = {c, 0, s, 0, 1, 0, -s, 0, c};
        for (int i = 0; i < 3; ++i)
            origin[i] = static_cast<int>(std::lround(at[i]));
        for (int i = 0; i < 3; ++i) {
            for (int k = 0; k < 3; ++k)
                m[i * 4 + k] = turn[i * 3 + k];
            m[i * 4 + 3] = at[i] - static_cast<float>(origin[i]) - (turn[i * 3] * head[0] + turn[i * 3 + 1] * head[1] + turn[i * 3 + 2] * head[2]);
        }
        const auto toRoom = [&](const float w[3], float r[3], bool point) {
            float d[3];
            for (int i = 0; i < 3; ++i)
                d[i] = w[i] - (point ? static_cast<float>(origin[i]) + m[i * 4 + 3] : 0.0f);
            for (int i = 0; i < 3; ++i)
                r[i] = turn[i] * d[0] + turn[3 + i] * d[1] + turn[6 + i] * d[2];
        };
        ladder::HandsIn in;
        in.dt = dt;
        const float sign = man.above && !man.climbs ? 1.0f : -1.0f;
        const float look[3] = {std::sin(headTurn), 0.0f, sign * std::cos(headTurn)};
        float w[3], r[3];
        ToWorld(p, look, w, false), toRoom(w, r, false);
        in.look[0] = r[0], in.look[1] = r[2];
        const float aim[3] = {std::sin(man.facing), 0.0f, sign * std::cos(man.facing)};
        ToWorld(p, aim, w, false);
        in.haveAim = in.haveBody = told, in.aim[0] = w[0], in.aim[1] = w[2];
        ToWorld(p, stands, in.body);
        for (int i = 0; i < 3; ++i)
            in.eye[i] = head[i], in.neck[i] = head[i] - (i == 1 ? 0.2f : 0.0f);
        ladder::GunIn gun;
        gun.awake = awake, gun.held = gunHeld, gun.stowed = stowed, gun.trigger = trigger;
        for (int h = 0; h < 2; ++h) {
            const float l[3] = {man.x + hand[h][0], man.y + hand[h][1], man.z + hand[h][2]};
            ToWorld(p, l, world[h]);
            ladder::HandIn& o = in.hand[h];
            toRoom(world[h], o.at, true);
            o.fromGun = fromGun[h];
            o.tracked = o.read = true, o.free = free[h], o.openGun = openGun[h], o.atHolster = holster[h], o.atAmmo = ammo[h], o.squeeze = squeeze[h];
            gun.ready[h] = free[h];
        }
        ladder::HandsFrame(in, gun, m, origin);
        sling = ladder::SlingNow();
        for (int h = 0; h < 2; ++h) {
            rung[h] = ladder::OnRung(h);
            sentUse += squeeze[h] > 0.6f && !rung[h] ? 1 : 0;
        }
        const float held = ladder::LookPitch(gunPitch), look_ = before && !man.climbs ? gunPitch : held;
        // The stick (WalkStick): the head's angle from his facing turns it.
        const float turnBy = man.above && !man.climbs ? headTurn - man.facing : headTurn - man.facing;
        inputrules::MoveOut mo = inputrules::GameMove(stick[0], stick[1], Way(turnBy), false);
        if (float x = 0, y = 0; ladder::Approach(stick[0], stick[1], x, y))
            mo = inputrules::GameMove(x, y, Way(turnBy), false);
        if (ladder::Climbing()) {
            mo = inputrules::GameMove(stick[0], stick[1], 0.0f, true);
            mo.gameX = 0.0f;
            ladder::Stick(mo.gameY, mo.gameY);
        }
        man.tick += dt;
        while (man.tick >= 1.0f / 30.0f) {
            man.tick -= 1.0f / 30.0f;
            man.Tick();
            man.throttle = mo.gameY, man.strafe = mo.gameX, man.pitch = look_;
        }
    }
    float Way(float t) const { return man.above && !man.climbs ? t : -t; }
    void Off() {  // (nothing on: a fresh life)
        squeeze[0] = squeeze[1] = 0.0f;
        man = Man{};
        man.p = &kPlaces[0];
        man.x = 40.0f, man.z = 40.0f;
        for (int i = 0; i < 60; ++i)
            Frame();
        g_log.clear();
    }
};
void At(Play& g, int place, bool above) {
    g.Off();
    g.man = Man{};
    g.man.p = &kPlaces[place];
    g.man.above = above;
    g.man.y = above ? kPlaces[place].height : 0.0f;
    g.man.z = above ? -0.75f : 0.85f;
    g.sentUse = 0;
}
// A hand held at a point of the ladder, whatever the man does.
void HandAtLadder(Play& g, int h, float x, float y, float z) {
    g.hand[h][0] = x - g.man.x, g.hand[h][1] = y - g.man.y, g.hand[h][2] = z - g.man.z;
}
}  // namespace

int main() {
    ladder::SetOn(true);
    // 1
    {
        bool found = true, back = true, spots = true;
        float worst = 0.0f;
        for (int i = 0; i < kPlaceCount; ++i) {
            const Place& p = kPlaces[i];
            const Kind& k = kKinds[p.kind];
            const float eye[3] = {p.foot[0] + p.faces[0] * 0.8f, p.foot[1] + 1.7f, p.foot[2] + p.faces[1] * 0.8f};
            found = found && Near(eye) == i && AtFoot(p.foot) == i;
            float l[3], w[3];
            ToLadder(p, eye, l), ToWorld(p, l, w);
            back = back && std::fabs(l[0]) < 1e-3f && std::fabs(l[2] - 0.8f) < 1e-3f && std::fabs(w[0] - eye[0]) + std::fabs(w[2] - eye[2]) < 1e-3f;
            for (float x = -0.45f; x <= 0.45f; x += 0.05f)
                for (float y = 0.0f; y <= p.height + 0.8f; y += 0.013f) {
                    const float at[3] = {x, y, 0.05f};
                    const Spot s = SpotFor(p, at);
                    const float nth = (s.at[1] - k.rungFirst) / k.rungPitch;
                    const float rung = k.rungFirst + std::clamp(std::round(nth), 0.0f, std::round((k.rungLast - k.rungFirst) / k.rungPitch)) * k.rungPitch;
                    const float off = std::fabs(s.at[1] - rung);
                    spots = spots && (s.rail ? off > kHalfHand - 0.03f && std::fabs(std::fabs(s.at[0]) - k.railX) < 1e-6f : off < 1e-4f && std::fabs(s.at[0]) < k.railX - 0.08f);
                    spots = spots && (!s.rail || (s.at[1] <= k.railHigh && s.at[1] >= k.railLow));
                    if (static bool said = false; !spots && !said)
                        said = true, printf("    ladder %d: %.2f %.2f -> %.3f %.3f, the rung %.3f\n", i, x, y, s.at[0], s.at[1], rung);
                    if (y > 0.3f && y < k.railHigh - 0.1f)
                        worst = std::fmax(worst, std::sqrt(std::fmax(s.apart * s.apart - 0.0f, 0.0f)) - std::fmax(std::fabs(x) - k.railX, 0.0f));
                }
        }
        // Two hands anywhere on it: never in each other.
        bool two = true;
        for (int i = 0; i < kPlaceCount; ++i)
            for (float y = 0.2f; y < kPlaces[i].height; y += 0.07f)
                for (float x = -0.30f; x < 0.31f; x += 0.03f)
                    for (float u = -0.30f; u < 0.31f; u += 0.03f)
                        for (float v = -0.16f; v < 0.17f; v += 0.08f) {
                            const float a[3] = {x, y, 0.05f}, b[3] = {u, y + v, 0.05f};
                            const Spot s = SpotFor(kPlaces[i], a), t = SpotBeside(kPlaces[i], b, s);
                            const float d = std::hypot(s.at[0] - t.at[0], s.at[1] - t.at[1]);
                            if (s.rail == t.rail && !(d > kTwoHands - 1e-4f || (s.rail && s.at[0] != t.at[0])) && two)
                                two = false, printf("    ladder %d: %.2f %.2f and %.2f %.2f: %.3f %.3f and %.3f %.3f\n", i, x, y, u, y + v, s.at[0], s.at[1], t.at[0], t.at[1]);
                        }
        Check("1c", two, "two hands wherever they take hold are never on one spot of a bar: %.1f cm apart at least", kTwoHands * 100.0f);
        const float nobody[3] = {0, 65, 0};
        Check("1a", found && back && Near(nobody) == -1, "the %d ladders: each found by where he stands and by its foot, there and back to a millimetre", kPlaceCount);
        Check("1b", spots, "every hold's spot is on a rail between two rungs, or on a rung between the rails (at most %.0f cm from the hand that took it)", worst * 100.0f);
    }
    // (Those that read the log first: it says so many ladder lines a run.)
    {
        Play g;  // facing away: given up, said why; and a short click puts him on it and he stays there
        At(g, 0, false);
        g.man.facing = 2.6f;
        HandAtLadder(g, 0, -0.27f, 1.5f, 0.1f), HandAtLadder(g, 1, 0.0f, 0.9f, 0.7f);
        g.Frame();
        g.squeeze[0] = 1.0f;
        for (int i = 0; i < 120; ++i)
            g.Frame();
        const bool gave = !g.man.climbs && Said("not on it in time") && !g.rung[0];
        At(g, 3, false);
        HandAtLadder(g, 1, 0.27f, 1.5f, 0.1f), HandAtLadder(g, 0, 0.0f, 0.9f, 0.7f);
        g.Frame();
        g.squeeze[1] = 1.0f;
        for (int i = 0; i < 4; ++i)
            g.Frame();
        g.squeeze[1] = 0.0f;
        for (int i = 0; i < 150; ++i)
            g.Frame();
        Check("2d", gave && g.man.climbs && g.man.up == 0.0f, "looking away from it: given up after %.1f s with its why (%d); a click at it: on it (%d), and he stays", kGoFor, gave, g.man.climbs);
    }
    {
        Play g;
        At(g, 0, true);
        // His back to the way out, or the game's aim past 80 degrees off it: no step at all, whatever way the head looks, and said why.
        bool past = true, turned = true, deaf = true;
        float furthest = -9.0f;
        for (const float hz : {30.0f, 72.0f, 144.0f})
            for (const bool told : {true, false})
                for (const float faces : {1.45f, 1.6057f, 2.0071f, 3.1416f, -1.6057f, -2.6f}) {
                    At(g, 0, true);
                    g.dt = 1.0f / hz, g.told = told;
                    g.man.facing = faces, g.headTurn = told ? 0.0f : faces;
                    HandAtLadder(g, 0, 0.24f, 10.2f, -0.3f), HandAtLadder(g, 1, 0.0f, 10.3f, -0.8f);
                    g.Frame();
                    g.squeeze[0] = 1.0f;
                    for (int i = 0; i < static_cast<int>(3 * hz); ++i)
                        g.Frame();
                    past = past && !g.man.climbs && !g.man.fell && g.man.z == -0.75f && Said("he faces away from the way out") && !g.rung[0];
                }
        g.told = true, g.headTurn = 0.0f;
        for (const float hz : {30.0f, 72.0f, 144.0f})
            for (int how = 0; how < 6; ++how) {  // turned away on the way (4, 5: out on its top already); a ladder the game doesn't take him on, stood back, right at the edge and leant in over the roof, or on its top
                g.lean[2] = 0.0f;
                At(g, 0, true);
                g.dt = 1.0f / hz;
                g.man.deaf = true, g.man.z = how == 3 ? 0.28f : how == 2 ? -0.05f : -0.75f, g.man.haveAt = how >= 4, g.lean[2] = how == 2 ? -0.3f : 0.0f;
                HandAtLadder(g, 0, 0.24f, 10.2f, -0.3f), HandAtLadder(g, 1, 0.0f, 10.3f, -0.8f);
                g.Frame();
                g.squeeze[0] = 1.0f;
                for (int i = 0; i < static_cast<int>(3 * hz); ++i) {
                    if ((how == 0 && g.man.z > -0.5f) || (how >= 4 && g.man.z > (how == 4 ? 0.0f : 0.08f)))
                        g.man.facing = 2.4f;
                    g.Frame();
                }
                const bool away = how == 0 || how >= 4;
                (away ? turned : deaf) = (away ? turned : deaf) && !g.man.climbs && !g.man.fell && g.man.z < -0.05f && Said(!away ? "no step further" : "turned away from the way out");
                furthest = std::fmax(furthest, how == 3 ? -9.0f : g.man.furthest);
            }
        g.lean[2] = 0.0f, g.dt = 1.0f / 72.0f;
        Check("3c", turned && deaf && furthest < 0.30f, "from above, turned away on the way or out on its top (%d) or never taken by the game (%d): stopped with its why and brought back, nobody pushed off (%.2f m past the "
              "ladder's line at the most)", turned, deaf, furthest);
        At(g, 0, true);
        g.man.z = -1.2f;
        HandAtLadder(g, 0, 0.24f, 10.2f, -0.3f), HandAtLadder(g, 1, 0.0f, 10.3f, -0.8f);
        g.Frame();
        g.squeeze[0] = 1.0f, g.stick[1] = -1.0f;
        g.Frame(), g.Frame();
        Check("3b", past && !g.man.climbs && Said("the stick pulled the other way"), "facing over 80 degrees off the way out: not a step (%d); the stick pulled back: given up (%d); each with its why", past, !g.man.climbs);
    }
    {
        // After a ladder left over its top the next one's first tick still tells that height: a hand held still climbs nothing, a pull its own way.
        float still = 0.0f, pulled = 0.0f;
        bool on = true;
        for (const float hz : {30.0f, 72.0f, 144.0f})
            for (int h = 0; h < 2; ++h)
                for (const float by : {0.0f, 0.3f}) {
                    Play g;
                    g.dt = 1.0f / hz;
                    At(g, 0, false);
                    Man::share = 1.0f;
                    HandAtLadder(g, h, h ? 0.27f : -0.27f, 1.5f, 0.1f), HandAtLadder(g, 1 - h, 0.0f, 0.9f, 0.7f);
                    g.Frame(), g.Frame();
                    g.squeeze[h] = 1.0f;
                    float down = 0.0f;
                    for (float t = 0.0f; t < 2.0f; t += g.dt) {
                        const float step = std::fmin(0.8f * g.dt, by - down);
                        g.hand[h][1] -= step, down += step;
                        g.Frame();
                    }
                    on = on && g.man.climbs && g.rung[h];
                    (by > 0.0f ? pulled : still) = std::fmax(by > 0.0f ? pulled : still, std::fabs(g.man.up - by));
                }
        Man::share = 0.0f;
        Check("2e", on && still < 0.001f && pulled < 0.03f, "on a ladder after another was left over its top: a hand held still lifts him %.0f mm, a pull of 30 cm is climbed to %.0f mm",
              still * 1000.0f, pulled * 1000.0f);
    }
    // 2
    for (const float hz : {30.0f, 72.0f, 144.0f}) {
        Play g;
        g.dt = 1.0f / hz;
        int tries = 0, on = 0, uses = 0, held = 0;
        float longest = 0.0f, worst = 0.0f;
        for (int i = 0; i < kPlaceCount; ++i)
            for (int h = 0; h < 2; ++h)
                for (const float face : {-1.35f, -0.6f, 0.0f, 0.6f, 1.35f})
                    for (const float turn : {-0.8f, 0.0f, 0.8f}) {
                        At(g, i, false);
                        g.man.facing = face, g.headTurn = turn, g.man.x = turn * 0.25f;
                        HandAtLadder(g, h, h ? 0.27f : -0.27f, 1.55f, 0.12f), HandAtLadder(g, 1 - h, 0.0f, 0.9f, 0.7f);
                        g.Frame(), g.Frame();
                        ++tries;
                        g.squeeze[h] = 1.0f;
                        const float from = g.hand[h][1];
                        float t = 0.0f;
                        while (!g.man.climbs && t < 2.0f) {
                            g.hand[h][1] -= 0.4f * g.dt;  // (he pulls from the first moment)
                            g.Frame(), t += g.dt;
                        }
                        on += g.man.climbs;
                        longest = std::fmax(longest, t);
                        for (float u = 0.0f; u < 0.5f; u += g.dt)
                            g.hand[h][1] -= 0.4f * g.dt, g.Frame();
                        for (float u = 0.0f; u < 0.6f; u += g.dt)
                            g.Frame();
                        held += g.rung[h];
                        uses += g.sentUse;
                        worst = std::fmax(worst, std::fabs(g.man.up - (from - g.hand[h][1])));
                    }
        Check(hz == 30 ? "2a" : hz == 72 ? "2b" : "2c", on == tries && held == tries && !uses && worst < 0.045f && longest < 0.5f,
              "%.0f a second, from the ground: %d of %d squeezes put him on it (at most %.2f s), %d still held, %d frames a use key could have gone out; "
              "climbed what the hand pulled since its squeeze to %.0f mm", hz, on, tries, longest, held, uses, worst * 1000.0f);
    }
    // 3
    {
        Play g;
        int tries = 0, on = 0, held = 0, fell = 0;
        float longest = 0.0f, furthest = -9.0f;
        for (int i = 0; i < kPlaceCount; ++i)
            for (int h = 0; h < 2; ++h)
                for (const float face : {-1.0f, 0.0f, 1.0f})
                    for (const float gun : {-0.9f, 0.0f, 0.6f})      // where the gun points: down, level, up
                        for (const float from : {-0.95f, -0.45f, -0.05f, 0.10f, 0.28f})  // where he stands: back on the floor ... right on the ladder's top
                            for (const float up : {0.1f, 0.5f, 0.8f}) {
                                g.dt = 1.0f / (from < -0.5f ? 72.0f : up < 0.2f ? 30.0f : 144.0f);
                                g.lean[2] = up > 0.7f ? 0.32f : up < 0.2f ? -0.32f : 0.0f;  // (leant out over it, and back)
                                At(g, i, true);
                                g.man.haveAt = up > 0.2f, g.gunPitch = gun, g.man.z = from, g.man.y = kPlaces[i].height - Man::Sunk(from);
                                g.man.facing = face, g.headTurn = face * 0.5f;
                                const Kind& k = kKinds[kPlaces[i].kind];
                                HandAtLadder(g, h, h ? 0.24f : -0.24f, k.endY + up - (kPlaces[i].height > 9.0f ? 0.0f : 0.1f), k.endZ), HandAtLadder(g, 1 - h, 0.0f, g.man.y + 0.9f, -0.8f);
                                g.Frame(), g.Frame();
                                ++tries;
                                g.squeeze[h] = 1.0f;
                                float t = 0.0f;
                                while (!g.man.climbs && t < 3.0f)
                                    g.Frame(), t += g.dt;
                                on += g.man.climbs, fell += g.man.fell;
                                longest = std::fmax(longest, t), furthest = std::fmax(furthest, g.man.furthest);
                                for (float u = 0.0f; u < 1.2f; u += g.dt)
                                    g.Frame();
                                held += g.rung[h] && g.man.phase == 1;
                            }
        Check("3a", on == tries && held == tries && !fell, "from the floor above, the gun down, level or up, stood back or on the ladder's very top: %d of %d on it (at most %.2f s), %d with "
              "that hand on it once the game has turned him, %d fell; %.2f m past its line at the most (he'd fall at 0.41)", on, tries, longest, held, fell, furthest);
    }
    {
        // As it was on 2026-12-23: the look written as the gun lies, level. By the hand: nobody taken, nobody falls, back on the floor. By the stick held: off
        // its far side. With the gun 17 degrees down, as on 2026-12-22 at 22:06:03: taken by the stick too.
        const auto run = [](bool before, float gun, bool hand, float seconds) {
            Play g;
            At(g, 1, true);
            g.before = before, g.gunPitch = gun, g.man.haveAt = true;
            HandAtLadder(g, 0, -0.25f, 10.3f, -0.28f), HandAtLadder(g, 1, 0.0f, 10.3f, -0.8f);
            g.Frame(), g.Frame();
            (hand ? g.squeeze[0] : g.stick[1]) = 1.0f;
            for (float t = 0.0f; t < seconds; t += g.dt)
                g.Frame();
            return g.man;
        };
        const Man was = run(true, 0.0f, true, 4.0f), now = run(false, 0.0f, true, 1.6f), stick = run(true, 0.0f, false, 2.0f), down = run(true, -0.294f, false, 0.6f);
        Check("3d", !was.climbs && !was.fell && was.z < 0.0f && now.climbs && stick.fell == 1 && !stick.climbs && down.climbs && !down.fell,
              "the gun level, the look written as it lies (as it was): the hand's push gets nobody on it (%d; he's back at %.2f m), the stick walks him off its far side (%d); the look held down: on "
              "it (%d); 17 degrees down by the stick alone, as in the night of the 22nd: on it (%d)", !was.climbs, was.z, stick.fell, now.climbs, down.climbs);
        Check("3e", std::fabs(Man::Sunk(0.31f) - 0.11f) < 0.02f && std::fabs(Man::Sunk(0.36f) - 0.16f) < 0.02f && Man::Sunk(0.11f) < 0.01f && std::fabs(Man::Sunk(0.22f) - 0.04f) < 0.01f,
              "the made-up roof lets him down as Night Shift's did, each step of it: %.2f m at 31 cm past the line, %.2f at 36", Man::Sunk(0.31f), Man::Sunk(0.36f));
    }
    {
        // From beside its top: first in front of it, back from the edge, and only then out. And a ladder whose top carries nobody (its mesh not walked on yet: all
        // but Night Shift's long ones): no further than the floor's edge. Taken by the game or not, nobody falls.
        int tries = 0, on = 0, home = 0, fell = 0, should = 0;
        float beside = -9.0f;
        for (const float hz : {30.0f, 72.0f, 144.0f})
            for (int i = 0; i < kPlaceCount; ++i)
                for (const float x : {-1.1f, -0.8f, -0.5f, -0.2f, 0.0f, 0.2f, 0.5f, 0.9f, 1.1f})
                    for (const float z : {-0.75f, -0.30f, -0.10f})
                        for (const float edge : {-0.29f, -0.10f})
                            for (const bool deaf : {false, true}) {
                                Play g;
                                g.dt = 1.0f / hz;
                                At(g, i, true);
                                g.man.haveAt = true, g.man.deaf = deaf, g.man.carries = kPlaces[i].kind == 0, g.man.edge = edge, g.man.x = x, g.man.z = z;
                                const Kind& k = kKinds[kPlaces[i].kind];
                                HandAtLadder(g, 0, x < 0.0f ? -0.26f : 0.26f, k.endY + 0.3f, k.endZ), HandAtLadder(g, 1, x, g.man.y + 0.9f, z - 0.3f);
                                g.Frame(), g.Frame();
                                g.squeeze[0] = 1.0f;
                                for (float t = 0.0f; t < 5.0f && !g.man.climbs && !g.man.drops; t += g.dt)
                                    g.Frame();
                                ++tries, should += !deaf, on += g.man.climbs, fell += g.man.fell, home += deaf && !g.man.fell && g.man.z < -0.05f;
                                beside = std::fmax(beside, g.man.beside);
                            }
        Check("3f", !fell && on == should && home == tries - should && beside < 0.32f, "from above beside its top, up to 1.1 m, at the floor's edge or back from it, the edge 29 or 10 cm before the line, a top that carries him or "
              "none: %d of %d on it, %d of %d never taken brought back, %d fell; %.2f m past the floor's edge at the most where nothing else carries him (he'd fall at 0.35)", on, should, home, tries - should,
              fell, beside);
    }
    // 4
    {
        Play g;
        const auto takes = [&](auto change) {
            At(g, 0, false);
            g.free[0] = g.free[1] = true, g.openGun[0] = g.holster[0] = g.ammo[0] = false, g.stick[0] = g.stick[1] = 0.0f, g.headTurn = 0.0f;
            HandAtLadder(g, 0, -0.27f, 1.5f, 0.1f), HandAtLadder(g, 1, 0.0f, 0.9f, 0.7f);
            change();
            g.Frame(), g.Frame();
            g.squeeze[0] = 1.0f;
            for (int i = 0; i < 40; ++i)
                g.Frame();
            const bool on = g.man.climbs;
            g.free[0] = true, g.openGun[0] = g.holster[0] = g.ammo[0] = false;
            return on;
        };
        const bool yes = takes([] {});
        const bool wide = takes([&] { HandAtLadder(g, 0, -0.60f, 1.5f, 0.1f); });
        const bool short_ = takes([&] { HandAtLadder(g, 0, -0.25f, 1.5f, 0.34f); });
        const bool full = takes([&] { g.free[0] = false; });
        const bool holster = takes([&] { g.holster[0] = true; });
        const bool belly = takes([&] { g.ammo[0] = true; });
        const bool gunNearer = takes([&] { g.fromGun[0] = 0.06f; });
        g.fromGun[0] = 0.30f;
        const bool barNearer = takes([] {});
        g.fromGun[0] = 9.0f;
        const bool before = takes([&] { HandAtLadder(g, 0, -0.9f, 1.5f, 0.1f), g.squeeze[0] = 1.0f, g.Frame(), HandAtLadder(g, 0, -0.27f, 1.5f, 0.1f); });
        const bool gunFar = takes([&] { g.free[0] = false, g.openGun[0] = true, HandAtLadder(g, 0, -0.27f, 1.5f, 0.17f); });
        const bool gunAt = takes([&] { g.free[0] = false, g.openGun[0] = g.gunHeld = true, g.trigger = 0; });
        g.gunHeld = false, g.trigger = -1;
        Check("4a", yes && !wide && !short_ && !full && !holster && !belly && !before && !gunFar && gunAt && !gunNearer && barNearer,
              "a free hand at a bar takes it (a gun hand never squeezed only right at one), and with the other hand's gun beside it the nearer of the two; too far, full, a holster's place, the belly's ammunition, a squeeze held from before: none (%d%d%d%d%d%d%d%d)", yes, wide, short_, full, holster, before, gunFar, gunAt);
        ladder::SetOn(false);
        const bool off = takes([] {});
        const bool bars = ladder::AtBars(0);
        ladder::SetOn(true);
        // Turned off with a hand at the bars, or on his way onto it: hands.cpp's step stops at once (Working), and nothing of it stays. The same with that step
        // stopped by something else: no push of the stick goes on.
        bool left = false, near_ = false, fresh = false, stale = true;
        for (int how = 0; how < 3; ++how) {
            At(g, 0, false);
            g.man.deaf = true;
            HandAtLadder(g, 0, -0.27f, 1.5f, 0.1f), HandAtLadder(g, 1, 0.0f, 0.9f, 0.7f);
            g.squeeze[0] = 0.0f;
            g.Frame(), g.Frame();
            near_ = near_ || ladder::AtOne();
            if (how) {
                g.squeeze[0] = 1.0f;
                g.Frame(), g.Frame();
            }
            float x = 0.0f, y = 0.0f;
            if (how == 2) {
                fresh = ladder::Approach(0.0f, 0.0f, x, y);
                Sleep(150);
                stale = ladder::Approach(0.0f, 0.0f, x, y);
                continue;
            }
            ladder::SetOn(false);
            left = left || ladder::AtBars(0) || ladder::OnRung(0) || ladder::Approach(0.0f, 0.0f, x, y) || ladder::SignAt(nullptr) || ladder::AtOne();
            ladder::SetOn(true);
        }
        g.squeeze[0] = 0.0f;
        g.Off();
        const bool away = ladder::AtOne();
        Check("4e", near_ && !away && !left && fresh && !stale, "turned off at the bars or on the way: nothing of it left (%d); the hands' step stopped: no push goes on (%d, %d); a ladder beside "
              "him told for the tip only there (%d, %d)", left, fresh, stale, near_, away);
        At(g, 0, false);
        HandAtLadder(g, 0, -0.27f, 1.5f, 0.1f), HandAtLadder(g, 1, 0.0f, 0.9f, 0.7f);
        g.Frame(), g.Frame();
        Check("4b", !off && !bars && ladder::AtBars(0) && !ladder::AtBars(1), "with the word off nothing of it; with it a hand at the bars is no wall's and no palm's, the other is");
    }
    // The gun in the left hand, the right takes the ladder: to its holster before the game puts it away, and back in the left; one in the right stays the game's.
    for (int gunHand = 0; gunHand < 2; ++gunHand) {
        Play g;
        At(g, 0, false);
        const int h = 1 - gunHand;
        HandAtLadder(g, h, h ? 0.27f : -0.27f, 1.5f, 0.1f), HandAtLadder(g, gunHand, 0.0f, 1.1f, 0.6f);
        g.gunHeld = true, g.trigger = gunHand, g.free[gunHand] = false, g.squeeze[gunHand] = 0.9f;
        g.Frame(), g.Frame();
        g.squeeze[h] = 1.0f;
        float t = 0.0f, stowedAt = -1.0f;
        for (; t < 3.0f; t += g.dt) {
            g.Frame();
            if (g.sling.stowSide >= 0 && stowedAt < 0.0f)
                stowedAt = t, g.stowed = g.sling.stowSide == gunHand, g.gunHeld = false, g.trigger = -1, g.free[gunHand] = true;
            if (t > 1.1f)
                g.awake = false;  // (the game has put its gun away)
        }
        const bool on = g.man.climbs;
        g.squeeze[0] = g.squeeze[1] = 0.0f, g.stick[1] = -1.0f;  // (the stick back at the foot: off it)
        for (int i = 0; i < 60; ++i)
            g.Frame();
        g.stick[1] = 0.0f;
        g.awake = true;
        int back = -1;
        for (int i = 0; i < 72 && back < 0; ++i)
            g.Frame(), back = g.sling.drawSide;
        Check(gunHand ? "4d" : "4c", on && !g.man.climbs && (gunHand ? stowedAt < 0.0f && back < 0 : stowedAt > 0.3f && stowedAt < 0.9f && back == 0),
              gunHand ? "a gun held in the right through it: nothing of the mod's moves it, the game gives it back there" :
                        "a gun in the left goes to its holster %.2f s after the squeeze, before the game puts it away, and is asked back into the left off the ladder", stowedAt);
    }
    // The same from the floor above; and there nothing begins by itself: a full hand, one squeezed from before, at a holster or at the belly's magazines, nearer the
    // other hand's gun: not a step.
    {
        bool gun = true;
        for (int gunHand = 0; gunHand < 2; ++gunHand) {
            Play g;
            At(g, 0, true);
            const int h = 1 - gunHand;
            HandAtLadder(g, h, h ? -0.24f : 0.24f, 10.4f, -0.28f), HandAtLadder(g, gunHand, 0.0f, 10.6f, -0.4f);
            g.gunHeld = true, g.trigger = gunHand, g.free[gunHand] = false, g.squeeze[gunHand] = 0.9f;
            g.Frame(), g.Frame();
            g.squeeze[h] = 1.0f;
            bool stowed = false;
            float onFor = 0.0f;
            for (float t = 0.0f; t < 2.0f; t += g.dt) {
                g.Frame();
                if (g.sling.stowSide >= 0)
                    stowed = g.stowed = true, g.gunHeld = false, g.trigger = -1, g.free[gunHand] = true;
                onFor += g.man.climbs ? g.dt : 0.0f;
                if (onFor > 0.9f)
                    g.awake = false;  // (the game has put its gun away: 22:06:04.644, 0.93 s after 22:06:03.712)
            }
            gun = gun && g.man.climbs && g.rung[h] && stowed == (gunHand == 0);
            g.squeeze[0] = g.squeeze[1] = 0.0f, g.stick[1] = -1.0f;
            for (int i = 0; i < 1000 && g.man.climbs; ++i)
                g.Frame();
            g.stick[1] = 0.0f, g.awake = true;
            int back = -1;
            for (int i = 0; i < 72 && back < 0; ++i)
                g.Frame(), back = g.sling.drawSide;
            gun = gun && !g.man.climbs && back == (gunHand ? -1 : 0);
        }
        int moved = 0;
        for (int how = 0; how < 5; ++how) {
            Play g;
            At(g, 0, true);
            HandAtLadder(g, 0, 0.24f, 10.4f, -0.28f), HandAtLadder(g, 1, 0.0f, 10.6f, -0.6f);
            g.free[0] = how != 0, g.holster[0] = how == 2, g.ammo[0] = how == 3, g.fromGun[0] = how == 4 ? 0.03f : 9.0f, g.hand[0][2] -= how == 4 ? 0.1f : 0.0f;
            if (how == 1) {
                g.hand[0][2] -= 0.6f, g.squeeze[0] = 1.0f, g.Frame();
                g.hand[0][2] += 0.6f;
            }
            g.Frame(), g.Frame();
            g.squeeze[0] = 1.0f;
            for (int i = 0; i < 150; ++i)
                g.Frame();
            moved += g.man.climbs || g.man.z != -0.75f;
        }
        Check("4f", gun && !moved, "from above too: a gun in the left to its holster and back in the left at the foot, one in the right left alone (%d); a full hand, a squeeze from before, at a holster, at the belly, "
              "nearer the gun: not a step (%d moved)", gun, moved);
    }
    // 5 (the stick alone from above with "ladderstick 1": the gun is level all through)
    ladder::SetStickOver(true);
    for (const float hz : {30.0f, 72.0f, 144.0f}) {
        for (int how = 0; how < 3; ++how) {  // 0 the hands, 1 the stick, 2 both by turns
            Play g;
            g.dt = 1.0f / hz;
            bool up = true, down = true, stays = true;
            float seconds = 0.0f, drop = 0.0f;
            for (int i = 0; i < kPlaceCount; ++i) {
                At(g, i, false);
                g.stick[0] = g.stick[1] = 0.0f;
                for (int way = 0; way < 2; ++way) {  // up, then down
                    const auto climbs = [&](int h, bool byHand) {
                        // One pull: the hand on the ladder half a metre ahead of him, 0.5 m over 0.45 s; or the stick for as long.
                        const float to = way ? 1.0f : -1.0f;
                        const float x = h ? 0.27f : -0.27f;
                        if (byHand) {
                            HandAtLadder(g, h, x, g.man.y + (way ? 1.15f : 1.75f), 0.08f);
                            g.Frame();
                            g.squeeze[h] = 1.0f;
                            g.Frame();
                            g.squeeze[1 - h] = 0.0f;
                        } else {
                            g.squeeze[0] = g.squeeze[1] = 0.0f, g.stick[1] = -to * 0.9f;
                        }
                        for (float t = 0.0f; t < 0.45f; t += g.dt, seconds += g.dt) {
                            if (byHand)
                                g.hand[h][1] += to * 1.1f * g.dt;
                            else if (!g.man.climbs)
                                g.stick[1] = 0.0f;  // (off it: let go, not walked on over the roof's edge)
                            g.Frame();
                        }
                        g.stick[1] = 0.0f;
                    };
                    if (way == 1) {  // from the floor above: a squeeze at the rails' ends, or the stick
                        const Kind& k = kKinds[kPlaces[i].kind];
                        g.squeeze[0] = g.squeeze[1] = 0.0f;
                        g.man.x = 0.0f, g.man.z = -0.75f, g.man.facing = 0.0f;  // (he has turned round)
                        HandAtLadder(g, 1, -0.24f, k.endY + 0.3f, k.endZ), HandAtLadder(g, 0, 0.0f, g.man.y + 0.9f, -0.8f);
                        for (int f = 0; f < 6; ++f)
                            g.Frame();
                        if (how == 1)
                            g.stick[1] = 1.0f;
                        else
                            g.squeeze[1] = 1.0f;
                        for (float t = 0.0f; t < 1.5f && !(g.man.climbs && g.man.phase == 1); t += g.dt)
                            g.Frame();
                        g.stick[1] = 0.0f;
                        g.Frame();
                        if (how != 1) {
                            g.squeeze[1] = 0.0f;
                            const float at = g.man.up;
                            for (float t = 0.0f; t < 0.8f; t += g.dt)
                                g.Frame();
                            stays = stays && g.man.climbs && std::fabs(g.man.up - at) < 0.01f;
                            drop = std::fmax(drop, std::fabs(g.man.up - at));
                        }
                    }
                    const bool begin = way == 1 || how != 1;
                    if (!begin) {
                        g.stick[1] = 1.0f;
                        for (float t = 0.0f; t < 1.0f && !g.man.climbs; t += g.dt)
                            g.Frame();
                    }
                    int pulls = 0;
                    for (; pulls < 80 && (pulls == 0 || g.man.climbs); ++pulls)
                        climbs(pulls & 1, how == 0 || (how == 2 && (pulls / 2) % 2 == 0));
                    g.squeeze[0] = g.squeeze[1] = 0.0f;
                    for (float t = 0.0f; t < 1.2f; t += g.dt)  // (the last of it: the game carries him over the top; feet down, he's off)
                        g.Frame();
                    if (way == 0)
                        up = up && !g.man.climbs && g.man.above;
                    else
                        down = down && !g.man.climbs && !g.man.above && g.man.y == 0.0f;
                }
            }
            char id[8];
            sprintf_s(id, "5%c%d", how == 0 ? 'a' : how == 1 ? 'b' : 'c', static_cast<int>(hz));
            Check(id, up && down && stays, "%.0f a second, %s: all %d ladders up over the top%s and down to the ground%s; both let go under way: he stays (%.0f mm)", hz,
                  how == 0 ? "by the hands alone" : how == 1 ? "by the stick alone" : "hands and stick by turns", kPlaceCount, up ? "" : " NOT", down ? "" : " NOT", drop * 1000.0f);
        }
    }
    // 5, more: down by the hands to the very ground, the ladder's foot 75 cm over it; a pull there; the stick with a hand on it.
    {
        float off = 0.0f, still = 0.0f, foot = 0.0f;
        bool on = true, down = true;
        for (const float hz : {30.0f, 72.0f, 144.0f})
            for (int i = 0; i < kPlaceCount; ++i) {
                Play g;
                g.dt = 1.0f / hz;
                At(g, i, true);
                g.man.haveAt = true, g.man.gap = 0.75f;
                const Kind& k = kKinds[kPlaces[i].kind];
                HandAtLadder(g, 0, 0.24f, k.endY + 0.3f, k.endZ), HandAtLadder(g, 1, 0.0f, g.man.y + 0.9f, -0.8f);
                g.Frame(), g.Frame();
                g.squeeze[0] = 1.0f;
                for (float t = 0.0f; t < 2.5f && !(g.man.climbs && g.man.phase == 1); t += g.dt)
                    g.Frame();
                on = on && g.man.climbs && g.rung[0];
                int h = 0;
                for (int n = 0; n < 60 && g.man.climbs && !(g.man.up <= -g.man.gap + 0.001f); ++n) {  // (each hand 40 cm up at 0.9 m/s, the other then)
                    HandAtLadder(g, h, h ? 0.27f : -0.27f, g.man.y + 1.1f, 0.08f);
                    g.squeeze[h] = 0.0f;
                    for (int f = 0; f < 6; ++f)
                        g.Frame();
                    g.squeeze[h] = 1.0f;
                    g.Frame();
                    g.squeeze[1 - h] = 0.0f;
                    const float from = g.man.up;
                    float pushed = 0.0f;
                    for (float t = 0.0f; t < 0.45f; t += g.dt)
                        g.hand[h][1] += 0.9f * g.dt, pushed += 0.9f * g.dt, g.Frame();
                    for (float t = 0.0f; t < 0.3f; t += g.dt)
                        g.Frame();
                    if (from - pushed > -g.man.gap)
                        off = std::fmax(off, std::fabs(from - g.man.up - pushed));
                    if (n == 3) {
                        g.squeeze[h] = 0.0f;
                        const float at = g.man.up;
                        for (float t = 0.0f; t < 1.0f; t += g.dt)
                            g.Frame();
                        still = std::fmax(still, std::fabs(g.man.up - at));
                        g.squeeze[h] = 1.0f;
                        g.Frame();
                    }
                    h = 1 - h;
                }
                g.squeeze[0] = g.squeeze[1] = 0.0f;
                for (float t = 0.0f; t < 1.0f; t += g.dt)
                    g.Frame();
                down = down && !g.man.climbs && !g.man.above && std::fabs(g.man.y + g.man.gap) < 1e-4f;
                // From the ground: a pull of 12 cm lifts him that, not all the way to the ladder's foot.
                At(g, i, false);
                g.man.haveAt = true, g.man.gap = 0.75f, g.man.y = -0.75f;
                HandAtLadder(g, 0, -0.27f, 0.7f, 0.1f), HandAtLadder(g, 1, 0.0f, 0.2f, 0.7f);
                g.Frame(), g.Frame();
                g.squeeze[0] = 1.0f;
                for (float t = 0.0f, by = 0.0f; t < 2.0f; t += g.dt) {
                    if (g.man.climbs && by < 0.12f)
                        g.hand[0][1] -= 0.4f * g.dt, by += 0.4f * g.dt;
                    g.Frame();
                }
                on = on && g.man.climbs;
                foot = std::fmax(foot, std::fabs(g.man.up + g.man.gap - 0.12f));
            }
        Check("5d", on && down && off < 0.03f && still < 0.05f && foot < 0.03f, "from the floor above down to the ground by the hands alone, the ladder's foot 75 cm over it: each push up goes as far down (%.0f mm "
              "off at the most), both let go he stays (%.0f mm), at the ground he's off it (%d); from the ground a pull of 12 cm lifts him that (%.0f mm off)", off * 1000.0f, still * 1000.0f, down, foot * 1000.0f);
    }
    {
        float back = 0.0f, after = 0.0f, adds = 9.0f, against = 0.0f, last = 0.0f;
        bool own = true, held = true;
        for (const float hz : {30.0f, 72.0f, 144.0f})
            for (const float way : {1.0f, -1.0f})
                for (int how = 0; how < 3; ++how) {  // the hand still, pulling the stick's way, pulling against it
                    Play g;
                    g.dt = 1.0f / hz;
                    At(g, 0, false);
                    g.man.haveAt = true, g.man.climbs = true, g.man.phase = 1, g.man.up = g.man.y = 4.0f, g.man.z = 0.43f, g.man.x = 0.0f;
                    HandAtLadder(g, 0, -0.27f, 5.3f, 0.08f), HandAtLadder(g, 1, 0.0f, 4.9f, 0.7f);
                    g.Frame(), g.Frame();
                    g.squeeze[0] = 1.0f;
                    for (int f = 0; f < 5; ++f)
                        g.Frame();
                    const float from = g.man.up;
                    float best = from, was = from;
                    for (float t = 0.0f; t < 1.0f; t += g.dt) {
                        g.stick[1] = 0.5f * way;
                        g.hand[0][1] -= how == 0 ? 0.0f : (how == 1 ? way : -way) * 0.35f * g.dt;
                        g.Frame();
                        best = way > 0.0f ? std::fmax(best, g.man.up) : std::fmin(best, g.man.up);
                        back = std::fmax(back, (best - g.man.up) * way);
                        own = own && ladder::OwnHands();
                    }
                    g.stick[1] = 0.0f;
                    const float went = (g.man.up - from) * way, at = g.man.up;
                    for (float t = 0.0f; t < 1.2f; t += g.dt) {
                        was = g.man.up;
                        g.Frame();
                        best = way > 0.0f ? std::fmax(best, g.man.up) : std::fmin(best, g.man.up);
                        back = std::fmax(back, (best - g.man.up) * way);
                    }
                    last = std::fmax(last, std::fabs(g.man.up - was));
                    held = held && g.rung[0];
                    static float alone = 0.0f;
                    if (how == 0)
                        after = std::fmax(after, std::fabs(g.man.up - at)), alone = went;
                    else if (how == 1)
                        adds = std::fmin(adds, went + (g.man.up - at) * way - alone);
                    else
                        against = std::fmax(against, std::fabs(went - alone));
                }
        Check("5e", own && held && back < 0.012f && after < 0.09f && adds > 0.25f && against < 0.03f && last < 1e-4f, "the stick with a hand on the ladder, up and down: his own hands all the while (%d); the hand still he goes "
              "%.0f mm on after it (the game's own two ticks) and never back (%.0f mm); a pull of 35 cm the same way adds %.0f cm; against it the stick has it (%.0f mm off)", own, after * 1000.0f, back * 1000.0f, adds * 100.0f, against * 1000.0f);
    }
    {
        // The stick alone out over it from the floor above, the gun level or up: on it at any speed; along the edge, or with his back to it, the look is as he aims.
        int tries = 0, on = 0, fell = 0;
        for (const float hz : {30.0f, 72.0f, 144.0f})
            for (int i = 0; i < kPlaceCount; ++i)
                for (const float push : {0.45f, 0.7f, 1.0f})
                    for (const float gun : {0.0f, 0.5f})
                        for (const float x : {-0.3f, 0.0f, 0.3f}) {
                            Play g;
                            g.dt = 1.0f / hz;
                            At(g, i, true);
                            g.man.haveAt = true, g.man.x = x, g.man.z = -1.3f, g.gunPitch = gun, g.stick[1] = push;
                            HandAtLadder(g, 0, 0.0f, g.man.y + 0.9f, -1.6f), HandAtLadder(g, 1, 0.0f, g.man.y + 0.9f, -1.6f);
                            for (float t = 0.0f; t < 2.5f && !g.man.climbs && !g.man.drops; t += g.dt)
                                g.Frame();
                            ++tries, on += g.man.climbs, fell += g.man.drops;
                        }
        const float p[3] = {0.0f, 9.47f, -0.3f}, wide[3] = {0.8f, 9.47f, -0.3f}, back[3] = {0.0f, 9.47f, -0.9f}, out[2] = {0.0f, 1.0f}, along[2] = {1.0f, 0.2f}, in[2] = {0.0f, -1.0f}, none[2] = {};
        const bool only = laddertop::StickOut(p, out, 1.0f) && !laddertop::StickOut(p, along, 1.0f) && !laddertop::StickOut(p, in, 1.0f) && !laddertop::StickOut(p, none, 1.0f) &&
                          !laddertop::StickOut(p, out, -1.0f) && !laddertop::StickOut(wide, out, 1.0f) && !laddertop::StickOut(back, out, 1.0f);
        Check("5f", on == tries && !fell && only, "from the floor above by the stick alone, the gun level or up, three speeds: %d of %d on it, %d walked off; only right before it, pushed straight out and facing out (%d)", on, tries, fell, only);
    }
    {
        // How long his aim is held down for it: with the word off never; never while he fires; a push held where nothing takes him at most 0.6 s, till the stick
        // has rested.
        const auto down = [](bool word, bool fires, float seconds, bool again) {
            Play g;
            At(g, 0, true);
            ladder::SetStickOver(word);
            input::g_fires = fires;
            HandAtLadder(g, 0, 0.0f, g.man.y + 0.9f, -1.6f), HandAtLadder(g, 1, 0.0f, g.man.y + 0.9f, -1.6f);
            float held = 0.0f;
            for (float t = 0.0f; t < seconds; t += g.dt) {
                g.man.haveAt = g.man.deaf = true, g.man.z = -0.3f, g.man.x = 0.0f;  // (something in front of him)
                g.stick[1] = again && t > 0.5f * seconds && t < 0.5f * seconds + 0.1f ? 0.0f : 1.0f;
                g.Frame();
                held += ladder::LookPitch(0.1f) != 0.1f ? g.dt : 0.0f;
            }
            ladder::SetStickOver(true);
            input::g_fires = false;
            return held;
        };
        const float off = down(false, false, 3.0f, false), fire = down(true, true, 3.0f, false), once = down(true, false, 3.0f, false), twice = down(true, false, 3.0f, true);
        bool on = false;
        const bool word = laddertop::ReadStick("ladderstick 1", on) && on && laddertop::ReadStick("ladderstick 0", on) && !on && !laddertop::ReadStick("ladderhands 1", on) && !laddertop::kStickByDefault;
        Check("5g", off == 0.0f && fire == 0.0f && once > 0.5f && once < 0.65f && twice > 1.1f && twice < 1.3f && word, "the stick alone pushed out over it and held there 3 s: his aim held down %.2f s with the "
              "word off (as with no line: %d), %.2f s while he fires, %.2f s a push, %.2f s with a rest between two", off, word, fire, once, twice);
    }
    ladder::SetStickOver(false);
    // 6
    {
        float worst = 0.0f, solved = 0.0f, arm = 0.0f;
        bool on = true, moved = true;
        int frames = 0;
        for (int i = 0; i < kPlaceCount; ++i)
            for (int h = 0; h < 2; ++h) {
                Play g;
                At(g, i, false);
                HandAtLadder(g, h, h ? 0.29f : -0.29f, 1.6f, 0.10f), HandAtLadder(g, 1 - h, 0.0f, 0.9f, 0.7f);
                g.Frame(), g.Frame();
                g.squeeze[h] = 1.0f;
                for (int f = 0; f < 60 && !g.man.climbs; ++f)
                    g.Frame();
                g.Frame();
                float first[12] = {}, bones[handpose::kBones][12];
                bool have = false;
                for (int f = 0; f < 70; ++f) {
                    float was[12];
                    std::memcpy(was, g.m, sizeof(was));
                    const int originWas[3] = {g.origin[0], g.origin[1], g.origin[2]};
                    g.hand[h][1] -= 0.8f * g.dt;
                    g.Frame();
                    float world[12];
                    if (!ladder::GloveNow(h, false, world, bones)) {
                        on = false;
                        continue;
                    }
                    if (!have)
                        std::memcpy(first, world, sizeof(first)), have = true;
                    for (int k = 0; k < 12; ++k)
                        worst = std::fmax(worst, std::fabs(world[k] - first[k]));
                    // As drawn: solved with the way into the world of the picture before, put right by this picture's.
                    struct Drawn {
                        bool onLadder[2] = {}, haveDrawnFromWorld = true, arm[2] = {}, bareArm[2] = {};
                        float leftPose[12] = {}, rightGlovePose[12] = {}, leftWrist[3] = {}, rightWrist[3] = {}, forearm[2][3][12] = {}, fold[2][3] = {}, bareForearm[2][5][12] = {};
                        float ladderGlove[2][12] = {}, ladderOrigin[3] = {}, drawnFromWorld[12] = {}, seenOrigin[3] = {};
                    } d;
                    float local[12], back[12], glove[12], want[12];
                    std::memcpy(local, world, sizeof(local));
                    for (int k = 0; k < 3; ++k)
                        local[k * 4 + 3] -= static_cast<float>(originWas[k]);
                    ladderglove::InvertRigid(was, back);
                    ladderglove::Compose(back, local, glove);
                    d.onLadder[h] = d.arm[h] = true;
                    std::memcpy(h ? d.rightGlovePose : d.leftPose, glove, sizeof(glove));
                    std::memcpy(d.forearm[h][0], glove, sizeof(glove));
                    std::memcpy(d.ladderGlove[h], local, sizeof(local));
                    for (int k = 0; k < 3; ++k)
                        d.ladderOrigin[k] = static_cast<float>(originWas[k]), d.seenOrigin[k] = static_cast<float>(g.origin[k]);
                    ladderglove::InvertRigid(g.m, d.drawnFromWorld);
                    ladderglove::Put(d);
                    std::memcpy(local, world, sizeof(local));
                    for (int k = 0; k < 3; ++k)
                        local[k * 4 + 3] -= static_cast<float>(g.origin[k]);
                    ladderglove::Compose(d.drawnFromWorld, local, want);
                    const float* now = h ? d.rightGlovePose : d.leftPose;
                    for (int k = 3; k < 12; k += 4) {
                        solved = std::fmax(solved, std::fabs(glove[k] - want[k]));
                        arm = std::fmax(arm, std::fabs(d.forearm[h][0][k] - now[k]));
                        moved = moved && std::fabs(now[k] - want[k]) < 2e-4f;
                    }
                    ++frames;
                }
            }
        Check("6a", on && worst < 1e-3f && frames > 700, "the glove on its spot of the ladder through %d frames of a pull, either hand on all %d (%.2f mm apart at most)", frames,
              kPlaceCount, worst * 1000.0f);
        Check("6b", moved && arm < 1e-4f, "as drawn: put there to a tenth of a millimetre by each picture's own way into the world (up to %.0f mm off before), the forearm with it",
              solved * 1000.0f);
    }
    {  // (climbing down by hand, 2026-12-23: the hand's place read half a metre too high for one picture, and the glove up the rail for it)
        const laddergrab::Place& p = laddergrab::kPlaces[0];
        const float at[3] = {-0.24f, 4.80f, -0.14f}, off[3] = {-0.24f, 5.45f, -0.14f};
        laddergrab::Hold h;
        laddergrab::StepHold(h, true, &p, at);
        const float first = h.spot.at[1];
        bool kept = h.spot.bar >= 0;
        for (int i = 0; i < 40; ++i)
            kept = !laddergrab::StepHold(h, true, &p, i % 4 == 1 || i % 4 == 2 ? off : at) && h.spot.at[1] == first && kept;
        int when = 0;
        for (int i = 1; i <= 6 && !when; ++i)
            when = laddergrab::StepHold(h, true, &p, off) ? i : 0;
        Check("6c", kept && when == 3 && h.spot.at[1] > first + 0.3f, "a place read 65 cm off for a picture or two moves no glove; one that stays gone does in %d", when);
    }
    // 7
    {
        bool rigid = true, mirrored = true, fingers = true;
        for (int b = 0; b < laddergrips::kBars; ++b)
            for (int as = 0; as < 6; ++as) {
            const float* m = laddergrips::On(b, as / 3, as % 3);
            for (int r = 0; r < 3; ++r)
                for (int c = 0; c < 3; ++c) {
                    float dot = 0.0f;
                    for (int k = 0; k < 3; ++k)
                        dot += m[r * 4 + k] * m[c * 4 + k];
                    rigid = rigid && std::fabs(dot - (r == c ? 1.0f : 0.0f)) < 1e-4f;
                }
            Spot s;
            s.bar = b;
            float l[12], r[12];  // (the right hand's own row, as it stands in the left's layout, and as the right hand on the ladder)
            ladderglove::InvertRigid(laddergrips::On(b, 1, as % 3), l), GloveOn(s, 1, as % 3, r);
            // (A point of the left glove and its mirror image on the right one land on mirror images across the ladder.)
            const float p[3] = {0.05f, 0.03f, -0.11f};
            float a[3], c[3];
            for (int k = 0; k < 3; ++k) {
                a[k] = l[k * 4] * p[0] + l[k * 4 + 1] * p[1] + l[k * 4 + 2] * p[2] + l[k * 4 + 3];
                c[k] = r[k * 4] * -p[0] + r[k * 4 + 1] * p[1] + r[k * 4 + 2] * p[2] + r[k * 4 + 3];
            }
            mirrored = mirrored && std::fabs(a[0] + c[0]) + std::fabs(a[1] - c[1]) + std::fabs(a[2] - c[2]) < 1e-5f;
            for (int side = 0; side < 2; ++side)
                for (int mesh = 0; mesh < 3; ++mesh)
                    for (const auto& finger : laddergrips::Fingers(b, side, mesh).finger)
                        for (float v : finger)
                            fingers = fingers && v > -25.0f && v < 130.0f;
            for (int side = 0; side < 2; ++side)
                for (int mesh = 0; mesh < 3; ++mesh) {
                    float sum = 0.0f;
                    for (const auto& finger : laddergrips::Fingers(b, side, mesh).finger)
                        sum += finger[0] + finger[1];
                    fingers = fingers && sum > 200.0f;  // (closed, all four)
                }
        }
        Check("7a", rigid && mirrored && fingers, "the four bars' rows: a turn and a shift%s, the right hand's the mirror image of its row%s, closed fingers%s", rigid ? "" : " NOT",
              mirrored ? "" : " NOT", fingers ? "" : " NOT");
    }
    // Which way round each hand is there: its wrist on his side of the bar, never behind it nor past straight over it.
    {
        bool ok = true;
        char said[400] = "";
        for (int b = 0; b < laddergrips::kBars; ++b)
            for (int side = 0; side < 2; ++side)
                for (int mesh = 0; mesh < 3; ++mesh) {
                    Spot s;
                    s.bar = b;
                    float g[12], w[3];
                    GloveOn(s, side, mesh, g);
                    const float p[3] = {(side ? -1.0f : 1.0f) * armik::kWrist[0], armik::kWrist[1], armik::kWrist[2]};
                    for (int k = 0; k < 3; ++k)
                        w[k] = g[k * 4] * p[0] + g[k * 4 + 1] * p[1] + g[k * 4 + 2] * p[2] + g[k * 4 + 3];
                    ok = ok && w[2] > 0.03f;
                    if (!side && !mesh)
                        sprintf_s(said + std::strlen(said), sizeof(said) - std::strlen(said), " %s %.0f %.0f %.0f cm;", laddergrips::kBar[b].rail ? "a rail" : "a rung", w[0] * 100, w[1] * 100, w[2] * 100);
                }
        Check("7b", ok, "each wrist on his side of the bar (the left's across, up and towards him:%s)", said);
    }
    printf("%d checks, %d failed\n", g_count, g_failed);
    return g_failed;
}
