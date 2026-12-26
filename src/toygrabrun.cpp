#include "toygrabrun.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <mutex>

#include "chargerules.h"
#include "grenadedraw.h"
#include "ground.h"
#include "hands.h"
#include "input.h"
#include "log.h"
#include "loosepushrun.h"
#include "skin.h"
#include "toyrows.h"
#include "weaponwords.h"
#include "whackdown.h"

namespace {

using toygrab::Event;
using toygrab::Where;
constexpr uint32_t kFlags = 0xB5;  // (as the loose things' own rays: landing.h)
const char* const kSide[2] = {"left", "right"};

std::mutex g_mutex;  // all of these
toygrab::Watch g_watch;
toygrab::State g_state;
bool g_haveRows = false;
float g_rows[12] = {};         // where the game has it, the world
bool g_kept = false;           // its near colour draw is kept (gunhost), its block:
float g_block[toygrab::kMatrices * 12] = {};
uint32_t g_frame = 0, g_since = 0, g_drawn = 0;  // skin.cpp's count: the last seen, when the mod took it, when it was last drawn
bool g_mark = false;           // ... g_since is to be the next frame's
float g_hold[12] = {};         // in the hand: on its palm's bone
float g_held[12] = {};         // ... its place in the world as drawn last
int g_heldOrigin[3] = {};      // ... whole metres by it
float g_room[12] = {};         // ... and in the room, as the hand has it
bool g_release = false;        // let go of: to be started among the loose things
int g_releaseSide = 0;
int g_id = 0;                  // loose.h's, once it is
float g_bone[12] = {};         // ... where it has it
int g_origin[3] = {};
bool g_rests = false;
double g_looseAt = 0.0;
double g_lifeAt = 0.0;   // a new life's start (0: none yet, or its first place read)
const char* g_whyNot = "";     // the last reason nothing was drawn, said once
bool g_saidPlace = false;
float g_saidStood[12] = {};
float g_share[2] = {};
std::atomic<int> g_holding{-1};

double Now() {
    static const double s_each = [] {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        return 1.0 / static_cast<double>(f.QuadPart);
    }();
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return static_cast<double>(c.QuadPart) * s_each;
}
int Skin() { return skin::DimaArmsLately() ? toyrows::kDima : toyrows::kMarines; }

// ---- The one in the hand out of what it's pushed at (charges.cpp's KeepFromThings, its rules whackdown.h's) ----
constexpr charge::Kind kBox{"", "the toy", 0, 0, 0, 0, {toygrab::kLo[0], toygrab::kLo[1], toygrab::kLo[2]}, {toygrab::kHi[0], toygrab::kHi[1], toygrab::kHi[2]}, 0.0f, 0.0f};
enum Ray { kDown, kWay, kWall, kRays };
struct Cast {
    uint32_t serial = 0;
    double askedAt = 0.0, answeredAt = -1.0;
    bool square = false;  // (kWall: asked square on)
    bool hit = false;
    whackdown::Plane met;
} g_cast[kRays];
struct {
    whackdown::Plane wall;
    double wallAt = -1.0;
    float out[3] = {}, ease[3] = {}, was[3] = {};
    bool have = false, now = false;
} g_out;
void Ask(Ray ray, const float* from, const float* along, float length, bool square, double now) {
    Cast& c = g_cast[ray];
    float to[3];
    for (int i = 0; i < 3; ++i)
        to[i] = from[i] + along[i] * length;
    if (c.serial || !grenade::detail::Finite3(from) || !grenade::detail::Finite3(to))
        return;
    c.serial = ground::Way(from, to, kFlags);
    c.askedAt = now, c.square = square;
}
void Take(double now) {
    for (Cast& c : g_cast) {
        if (!c.serial)
            continue;
        ground::SweepHit h;
        const int back = ground::SweepBack(c.serial, h);
        if (back == 0 && now - c.askedAt < 0.4)
            continue;
        c.serial = 0;
        if (back != 1)
            continue;
        c.answeredAt = now, c.hit = h.hit, c.met.have = h.hit;
        std::memcpy(c.met.point, h.point, 12), std::memcpy(c.met.normal, h.normal, 12);
    }
}
bool Fresh(const Cast& c, double now) { return c.answeredAt >= 0.0 && now - c.answeredAt < 0.25; }
void KeepOut(const float* body, float dt, double now) {
    auto& k = g_out;
    Take(now);
    const bool had = k.wall.have;
    if (const Cast& c = g_cast[kWall]; Fresh(c, now) && c.answeredAt > k.wallAt) {
        if (c.hit && c.met.normal[1] < 0.95f)
            k.wall = c.met;
        else if (had && c.square)  // (asked square on: it has ended there)
            k.wall.have = false;
        k.wallAt = c.answeredAt;
    }
    whackdown::Plane planes[2];
    planes[0] = g_cast[kDown].met;
    planes[0].have = planes[0].have && Fresh(g_cast[kDown], now);
    if (k.wall.have && (whackdown::GapTo(kBox, body, k.wall) > whackdown::kWallNear || now - k.wallAt > 0.5))
        k.wall.have = false;
    planes[1] = k.wall;
    float out[3], middle[3], way[3] = {};
    whackdown::KeepOut(kBox, body, planes, 2, k.out, out);
    charge::Middle(kBox, body, middle);
    float speed = 0.0f;
    if (k.have && dt > 1e-4f) {
        for (int i = 0; i < 3; ++i)
            way[i] = middle[i] - k.was[i];
        speed = grenade::detail::Length(way) / dt;
    }
    for (int i = 0; i < 3; ++i) {
        if (had && !k.wall.have)
            k.ease[i] = k.out[i] - out[i];
        k.ease[i] = std::fabs(k.ease[i]) > 0.001f ? k.ease[i] * 0.75f : 0.0f;
        k.out[i] = out[i] + k.ease[i];
        k.was[i] = middle[i];
        middle[i] += k.out[i];
    }
    k.have = k.now = true;
    const float down[3] = {0.0f, -1.0f, 0.0f};
    Ask(kDown, middle, down, charge::ReachAlong(kBox, body, down) + 0.4f, false, now);
    if (k.wall.have) {
        const float in[3] = {-k.wall.normal[0], -k.wall.normal[1], -k.wall.normal[2]};
        Ask(kWall, middle, in, whackdown::kWallAgain, true, now);
    } else if (speed > 0.02f) {
        const float l = speed * dt;
        for (float& v : way)
            v /= l;
        Ask(kWall, middle, way, charge::ReachAlong(kBox, body, way) + whackdown::kWallAhead, false, now);
    }
}

// Where it is now, the world (false: not known).
bool PlaceNow(float* body) {
    if (g_state.where == Where::kHand || g_release) {
        std::memcpy(body, g_held, 48);
        return true;
    }
    if (g_state.where == Where::kLoose) {
        if (!g_id)
            return false;
        std::memcpy(body, g_bone, 48);
        for (int i = 0; i < 3; ++i)
            body[i * 4 + 3] += static_cast<float>(g_origin[i]);
        return true;
    }
    std::memcpy(body, g_rows, 48);
    return g_haveRows;
}
void BackToTheGame(const char* why) {
    if (g_state.where != Where::kGame)
        Log("Loose grab: the toy stands where the game has it again: %s", why);
    if (g_id)
        loose::Remove(g_id);
    g_state = toygrab::State{};
    g_id = 0, g_release = false, g_rests = false;
    g_holding.store(-1, std::memory_order_relaxed);
}
const char* WhyNot() {
    return !g_watch.have ? "it hasn't been drawn yet"
           : !g_watch.free ? (toygrab::Lifted(g_watch) ? "Campo has it still" : "it hasn't been seen put down by Campo, so it's his still")
           : !g_kept     ? "its near draw hasn't been met in the picture's own pass, so the mod can't draw it"
                         : "the hand holds or works something";
}

}  // namespace

namespace toygrabrun {

std::atomic<int> g_mode{toygrab::kDefault};

void ReadWord(char* text) {
    int mode = toygrab::kDefault;
    constexpr char kWord[] = "loosegrab";
    if (text)
        for (char* at = text; (at = const_cast<char*>(weaponwords::WordAt(at, kWord))) != nullptr;) {
            mode = toygrab::Value(at + sizeof(kWord) - 1);
            while (at != text && at[-1] != '\n')
                --at;
            for (; *at && *at != '\n'; ++at)
                *at = ' ';
        }
    static int s_said = toygrab::kDefault == 0 ? 0 : -1;  // (off as it always was: nothing to say)
    g_mode.store(mode, std::memory_order_relaxed);
    if (s_said == mode)
        return;
    s_said = mode;
    std::lock_guard lock(g_mutex);
    if (!mode)
        BackToTheGame("weapon.txt loosegrab 0");
    if (mode % 2)
        Log("Loose grab: by a small thing the game moves (a chair, a camera on its tripod) a hand stays as it's held, no palm laid on it (weapon.txt loosegrab %d)", mode);
    Log("Loose grab: %s", mode ? "Night Shift's toy dinosaur is taken with the grip once Campo has put it back, held, thrown, taken again (weapon.txt loosegrab 1; 2: the toy alone; 3: all but the pushing and carrying of the game's own things)"
                               : "the toy dinosaur is the game's alone (weapon.txt loosegrab 0)");
}

bool WantsWhole(const void* data) {
    if (!On())
        return false;
    float x, m[12];
    std::memcpy(&x, static_cast<const uint8_t*>(data) + 3 * sizeof(float), sizeof(x));
    if (!(std::fabs(x - toygrab::kPlace[0]) < toygrab::kAbout))
        return false;
    std::memcpy(m, data, sizeof(m));
    return toygrab::Placed(m);
}

void Note(const float* rows, const char* why) {
    std::lock_guard lock(g_mutex);
    if (!rows) {
        if (!g_saidPlace) {
            g_saidPlace = true;
            Log("Loose grab: the toy is drawn but its place isn't known: %s: left as the game has it", why);
        }
        return;
    }
    const bool first = !g_watch.have;
    std::memcpy(g_rows, rows, sizeof(g_rows));
    g_haveRows = true;
    const float at[3] = {rows[3], rows[7], rows[11]};
    const double now = Now();
    if (toygrab::See(g_watch, rows, now))
        Log("Loose grab: the toy is free: %s, it stands at (%.3f %.3f %.3f), %.1f cm from where it was first seen, still for %.1f s", toygrab::Lifted(g_watch) ? "seen lifted and put down again" : g_watch.behind ? "his scene with it is over since before this checkpoint" : g_watch.put ? "it stands where he puts it, so far and so turned from before" : "it stands where he put it before",
            at[0], at[1], at[2], toygrab::Distance(at, g_watch.first) * 100.0f, toygrab::kStill);
    if (g_watch.haveStood && std::memcmp(g_saidStood, g_watch.stood, sizeof(g_saidStood)) != 0) {
        std::memcpy(g_saidStood, g_watch.stood, sizeof(g_saidStood));
        const float from[3] = {g_saidStood[3], g_saidStood[7], g_saidStood[11]};
        Log("Loose grab: the toy moved from (%.3f %.3f %.3f), where it had stood, now at (%.3f %.3f %.3f)", from[0], from[1], from[2], at[0], at[1], at[2]);
    }
    if (first)
        Log("Loose grab: the toy seen at (%.3f %.3f %.3f): Campo's till he has put it back", at[0], at[1], at[2]);
}

void Kept(const void* block) {
    std::lock_guard lock(g_mutex);
    std::memcpy(g_block, block, sizeof(g_block));
    if (!g_kept)
        Log("Loose grab: the toy's near draw kept as the game sends it");
    g_kept = true;
}

bool LeftOut(uint32_t frame) {
    std::lock_guard lock(g_mutex);
    if (g_mark)
        g_mark = false, g_since = frame;
    g_frame = frame;
    return toygrab::LeftOut(g_state.where, g_kept, frame, g_since, g_drawn);
}

bool DrawNow(Drawn& out) {
    std::lock_guard lock(g_mutex);
    if (g_state.where == Where::kGame || !g_kept)
        return false;
    std::memcpy(out.block, g_block, sizeof(out.block));
    if (g_state.where == Where::kHand) {
        out.hand = g_state.side;
        std::memcpy(out.hold, g_hold, sizeof(out.hold));
        std::memcpy(out.bone, g_held, sizeof(out.bone)), std::memcpy(out.origin, g_heldOrigin, sizeof(out.origin));
        for (int i = 0; i < 3; ++i)
            out.bone[i * 4 + 3] -= static_cast<float>(g_heldOrigin[i]);
        return true;
    }
    if (!g_id)
        return false;
    std::memcpy(out.bone, g_bone, sizeof(out.bone)), std::memcpy(out.origin, g_origin, sizeof(out.origin));
    return true;
}

void Drew(uint32_t frame, bool colour, int draws, const char* why) {
    if (!colour)
        return;
    std::lock_guard lock(g_mutex);
    if (g_mark)
        g_mark = false, g_since = frame;
    if (draws > 0) {
        g_drawn = frame;
    } else if (why && *why && std::strcmp(why, g_whyNot) != 0) {
        g_whyNot = why;
        Log("Loose grab: the toy couldn't be drawn in the hand's pass: %s: the game's own is seen where it stood", why);
    }
}

void Hands(const HandsIn& in, bool (&busy)[2]) {
    std::lock_guard lock(g_mutex);
    const double now = Now();
    if (g_state.where == Where::kLoose && !g_id && now - g_looseAt > 0.5)
        BackToTheGame("nothing lies on the ground now (loose things off, or no room for one more)");
    float body[12], at[2][3] = {};
    if (g_lifeAt > 0.0 && in.world && now - g_lifeAt >= toygrab::kBegins) {  // (where this life began: before Campo's scene or behind it)
        const float first[3] = {in.roomToArms[3] + static_cast<float>(in.origin[0]), in.roomToArms[7] + static_cast<float>(in.origin[1]), in.roomToArms[11] + static_cast<float>(in.origin[2])};
        g_watch.behind = toygrab::Behind(first, now - g_lifeAt);
        if (g_watch.behind)
            Log("Loose grab: this life began at (%.1f %.1f %.1f), %.0f m from the toy: behind Campo's scene with it, so it's the player's to take", first[0], first[1], first[2], toygrab::Distance(first, toygrab::kPlace));
        g_lifeAt = 0.0;
    }
    const bool have = in.world && PlaceNow(body);
    toygrab::Hand h[2];
    for (int s = 0; s < 2; ++s) {
        const HandIn& i = in.hand[s];
        h[s].tracked = i.tracked && in.world, h[s].read = i.read, h[s].empty = i.empty, h[s].squeeze = i.squeeze;
        if (!h[s].tracked)
            continue;
        const float grip[3] = {i.grip[3], i.grip[7], i.grip[11]};
        grenadedraw::Transform(in.roomToArms, grip, at[s]);
        for (int c = 0; c < 3; ++c)
            at[s][c] += static_cast<float>(in.origin[c]);
        h[s].near_ = have && toygrab::InReach(body, at[s], i.down);
    }
    const bool can = have && g_watch.free && g_kept;
    const bool wasArmed[2] = {g_state.armed[0], g_state.armed[1]};
    const Where from = g_state.where;
    const int before = g_state.side;
    const toygrab::Out o = toygrab::Step(g_state, h, in.dt, can, in.scene);
    for (int s = 0; s < 2; ++s)  // (a squeeze at it that took nothing: why)
        if (h[s].near_ && h[s].read && wasArmed[s] && h[s].squeeze > toygrab::kTakes && !in.scene && o.event == Event::kNone && g_state.side != s && (!can || !h[s].empty))
            Log("Loose grab: the toy not taken by the %s hand: %s", kSide[s], WhyNot());
    switch (o.event) {
    case Event::kTaken:
    case Event::kPassed:
        if (g_id)
            loose::Remove(g_id);
        g_id = 0, g_release = false;
        g_out = {};
        for (Cast& c : g_cast)
            c = Cast{};
        if (from == Where::kGame)
            g_mark = true;
        g_whyNot = "";
        input::Buzz(o.side, 0.35f, 0.04f);
        Log("Loose grab: the toy taken by the %s hand %s, %.0f cm from its grip", kSide[o.side], from == Where::kGame ? "where the game had it" : before >= 0 ? "out of the other" : g_rests ? "where it lay" : "again",
            toygrab::BoxAway(body, at[o.side]) * 100.0f);
        g_rests = false;
        break;
    case Event::kThrown:
    case Event::kDropped:
        g_release = true, g_releaseSide = o.side, g_looseAt = now;
        Log("Loose grab: the toy let go of by the %s hand: %s", kSide[o.side], o.why);
        break;
    default: break;
    }
    if (g_state.where == Where::kHand) {
        const HandIn& i = in.hand[g_state.side];
        std::memcpy(g_hold, toyrows::kHold[g_state.side], sizeof(g_hold));
        if (i.tracked && in.world) {
            float room[12], arms[12];
            grenadedraw::Compose(i.glove, g_hold, room);
            grenadedraw::Compose(in.roomToArms, room, arms);
            for (int c = 0; c < 3; ++c)
                arms[c * 4 + 3] += static_cast<float>(in.origin[c]);
            if (grenadedraw::Finite(arms, 12)) {
                std::memcpy(g_room, room, sizeof(g_room));
                KeepOut(arms, in.dt, now);
                std::memcpy(g_held, arms, sizeof(g_held));
                for (int c = 0; c < 3; ++c)
                    g_held[c * 4 + 3] += g_out.out[c], g_heldOrigin[c] = in.origin[c];
            }
        }
    }
    g_holding.store(g_state.where == Where::kHand ? g_state.side : -1, std::memory_order_relaxed);
    for (int s = 0; s < 2; ++s) {
        busy[s] = (g_state.where == Where::kHand && g_state.side == s) || (can && !in.scene && h[s].near_ && h[s].empty && wasArmed[s] && h[s].squeeze >= toygrab::kArms);
        g_share[s] = charge::EaseShare(g_share[s], g_state.where == Where::kHand && g_state.side == s, false);
    }
    loosepushrun::Grips(in, busy);  // (the game's own things pushed and carried: "loosegrab 1")
}

bool Holding(int hand) { return hand >= 0 && (g_holding.load(std::memory_order_relaxed) == hand || loosepushrun::Holds(hand)); }

bool GripTable(int side, float (*table)[12], float& share) {
    share = side == 0 || side == 1 ? g_share[side] : 0.0f;
    if (share <= 0.001f)
        return false;
    handpose::PoseJoints(toyrows::kFingers[side][Skin()], 1.0f, table, 1.0f);
    return true;
}

bool HoldOut(const float fromHead[12], float lift[3][3], bool have) {
    const int side = g_holding.load(std::memory_order_relaxed);
    if (side < 0 || !fromHead)
        return false;
    float out[3], a[12];
    {
        std::lock_guard lock(g_mutex);
        if (!g_out.now)
            return false;
        g_out.now = false;
        std::memcpy(out, g_out.out, sizeof(out));
    }
    const loose::Frame* f = hands::LooseFrame();
    const float length = grenade::detail::Length(out);
    if (!f || !(length > 1e-5f))
        return false;
    std::memcpy(a, f->roomToArms, sizeof(a));
    if (!have)
        std::memset(lift, 0, 3 * sizeof(lift[0]));
    float room[3], head[3], along = 0.0f;
    for (int i = 0; i < 3; ++i)
        room[i] = a[i] * out[0] + a[4 + i] * out[1] + a[8 + i] * out[2];
    for (int i = 0; i < 3; ++i)
        head[i] = fromHead[i * 4] * room[0] + fromHead[i * 4 + 1] * room[1] + fromHead[i * 4 + 2] * room[2];
    float* to = lift[1 + side];
    for (int i = 0; i < 3; ++i)
        along += to[i] * head[i] / length;
    // (What the solid world moves the hand this way already counts.)
    const float more = std::fmin(std::fmax(length - along, 0.0f), length) / length;
    if (!(more > 0.0f) || !grenade::detail::Finite3(head))
        return false;
    for (int i = 0; i < 3; ++i)
        to[i] += head[i] * more;
    return true;
}

void BeforeStep(const loose::Frame& f) {
    std::lock_guard lock(g_mutex);
    if (!g_release)
        return;
    static const loose::Spec s_spec = [] {
        loose::Spec s{};
        s.name = "toy";
        std::memcpy(s.boxMin, toygrab::kLo, sizeof(s.boxMin)), std::memcpy(s.boxMax, toygrab::kHi, sizeof(s.boxMax));
        s.massEmpty = toygrab::kWeight, s.capacity = 1, s.bounce = 1.3f;
        s.keep = s.trueRest = true;
        s.hull = toygrab::kHull, s.hullPoints = toygrab::kHullPoints;
        return s;
    }();
    g_release = false;
    grenadedraw::Compose(f.roomToArms, g_room, g_bone);  // (from where it was drawn: out of what it was pushed at)
    for (int i = 0; i < 3; ++i)
        g_bone[i * 4 + 3] += g_out.out[i], g_origin[i] = f.origin[i];
    g_id = loose::ReleaseBy(s_spec, kLooseKind, g_bone, 0, f, g_releaseSide);
    g_rests = false;
    if (!g_id)
        BackToTheGame("no room for it among the things on the ground");
}

void AfterStep(const loose::Result& r, const loose::Frame& f) {
    if (!On())
        return;
    std::lock_guard lock(g_mutex);
    if (!g_id)
        return;
    for (int i = 0; i < r.gone; ++i)
        if (r.goneId[i] == g_id) {
            g_id = 0;
            BackToTheGame("it fell where there's no ground");
            return;
        }
    for (int i = 0; i < r.poses; ++i) {
        const loose::Pose& p = r.pose[i];
        if (p.id != g_id || !grenadedraw::Finite(p.bone, 12))
            continue;
        std::memcpy(g_bone, p.bone, sizeof(g_bone)), std::memcpy(g_origin, f.origin, sizeof(g_origin));
        if (p.resting && !g_rests)
            Log("Loose grab: the toy lies at (%.2f %.2f %.2f), %s", g_bone[3] + static_cast<float>(f.origin[0]), g_bone[7] + static_cast<float>(f.origin[1]), g_bone[11] + static_cast<float>(f.origin[2]),
                g_bone[5] > 0.9f ? "standing" : "on its side");
        g_rests = g_rests || p.resting;
        return;
    }
}

void Clear() {
    std::lock_guard lock(g_mutex);
    g_id = 0;  // (loose.h is cleared with it)
    BackToTheGame("a new life or another level");
    toygrab::Again(g_watch);
    g_haveRows = g_saidPlace = false;
    g_lifeAt = Now();
}

}  // namespace toygrabrun
