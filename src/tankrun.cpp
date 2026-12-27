#include "tankrun.h"

#include <windows.h>
#include <d3d11.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "cabinrun.h"
#include "cabinways.h"
#include "camera.h"
#include "effects.h"
#include "gunrumblerun.h"
#include "input.h"
#include "jethud.h"
#include "log.h"
#include "menustate.h"
#include "pad.h"
#include "postpin.h"
#include "skin.h"
#include "tankseat.h"

namespace tankrun {

std::atomic<bool> g_driving{false};
std::atomic<int> g_hide{0};
std::atomic<int> g_glass{0};
std::atomic<float> g_magnify{1.0f};

}  // namespace tankrun

namespace {

using namespace tankseat;

double Seconds() {
    static LARGE_INTEGER s_frequency{};
    if (!s_frequency.QuadPart)
        QueryPerformanceFrequency(&s_frequency);
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return static_cast<double>(now.QuadPart) / static_cast<double>(s_frequency.QuadPart);
}

// The words as last read, whole under a lock (read once a frame a thread, never in a draw).
SRWLOCK g_wordsLock = SRWLOCK_INIT;
Words g_words;
Words g_reading;  // (the reader's own, between ReadBegin and ReadEnd)
bool g_saidWords = false;
Words Now() {
    AcquireSRWLockShared(&g_wordsLock);
    const Words w = g_words;
    ReleaseSRWLockShared(&g_wordsLock);
    return w;
}

// The seat (Frame's thread).
Hold g_hold;
Kind g_kind = Kind::kNone;
double g_since = 0.0;
std::atomic<uint32_t> g_vehicle{0};
std::atomic<tankrun::HullFn> g_hull{nullptr};
// The hull's frame now, as a camera's rows of that hand; eye: a place known to be near it.
bool HullNow(const float* eye, int hand, jetseat::Frame& f) {
    const tankrun::HullFn read = g_hull.load(std::memory_order_relaxed);
    float m[16];
    return read && read(g_vehicle.load(std::memory_order_relaxed), m) && jetseat::FrameOf(m, eye ? eye : m + 12, hand, f) == jetseat::FrameWhy::kOk;
}
std::atomic<unsigned> g_seats{0};  // seats begun: the picture and the controls start afresh at each

// The controls (Sync's thread).
Buttons g_buttons;
ButtonsOut g_route;
Drive g_drive;
Turret g_turret;
Rates g_rates;
unsigned g_controlsSeat = 0;
double g_sticksAt = 0.0;

struct Tap {
    uint16_t scan;
    const char* name;
    double until;
    bool down;
};
enum { kSmoke, kThermal, kChange, kReload, kTaps };
Tap g_taps[kTaps] = {{0x2D, "X (the smoke)", 0.0, false},
                     {0x2E, "C (the thermal camera)", 0.0, false},
                     {0x21, "F (the cannon or the machine gun)", 0.0, false},
                     {0x13, "R (the reload)", 0.0, false}};
constexpr double kTapFor = 0.1;
bool g_padRead = true;  // the game was reading its pad at the last Sticks

// The zoom (tankzoom.h): the view as last built (Build's thread), its key (Press's).
std::atomic<int> g_zoomedIn{-1};         // the game's view: 1 zoomed, 0 not, -1 not known
std::atomic<uint64_t> g_zoomSeenAt{0};   // GetTickCount64
float g_zoomAim[3] = {0.0f, 0.0f, -1.0f};  // where the gun points
float g_zoomLeft = 0.0f;                   // the angle the eyes were given the build before
float g_zoomTimes = 1.0f;                  // the game's own times at the build before, whether or not the picture has them
std::atomic<bool> g_zoomWaits{false};      // another window is in front: no trigger read and no key sent, the picture as without the zoom meanwhile
tankzoom::Key g_zoomKey;
bool g_zoomDown = false, g_zoomOn = false;
void SayZoom(const tankzoom::Key& k) {
    const float times = tankrun::Magnify();
    switch (k.said) {
    case tankzoom::Said::kIn: Log("Tank: zoomed in: the eyes' picture %.2f times as large, about the gun (weapon.txt tankzoom 0: as before)", times); break;
    case tankzoom::Said::kOut: Log("Tank: zoomed out%s", k.want ? " by the game, the trigger still held" : ""); break;
    case tankzoom::Said::kNoAnswerYet:
        if (static int s_said = 0; s_said++ >= 20)
            break;
        Log("Tank: the game's zoom key pressed %d times, its view still %s: the level takes no zoom now; again in %.0f s", tankzoom::kTries, k.was ? "in" : "out",
            tankzoom::kRest);
        break;
    case tankzoom::Said::kHolds: Log("Tank: the game's view went back as its zoom key came up: the key held with the trigger from here on"); break;
    default: break;
    }
}

// The boost (tankboost.h), Press's; how far the left stick was from its middle at the last Sticks.
tankboost::State g_boost;
tankboost::Feel g_boostFeel;
float g_leftPush = 0.0f;
void BoostNow(const Words& w, double now) {
    if (!w.boost.on) {
        g_boost = tankboost::State{};
        return;
    }
    g_route.boost = tankboost::Step(g_boost, g_route.boost, g_leftPush, crewrun::Drives(), now);
    jetseat::Frame hull;
    const bool read = g_boost.on && HullNow(nullptr, 1, hull);
    const float top = g_boostFeel.speed;
    const tankboost::Pulse p = tankboost::FeelStep(g_boostFeel, g_boost, read ? hull.place : nullptr, g_route.fire, now);
    if (p.amplitude * w.boost.feel > 0.0f)
        for (int side = 0; side < 2; ++side)
            input::Buzz(side, std::min(1.0f, p.amplitude * w.boost.feel), p.seconds, p.hertz);
    static int s_said = 0;
    if (g_boost.began && s_said < 40)
        Log("Tank: the boost on by a click of the left stick, till it's let go or clicked again (weapon.txt tankboost 0: only while held)");
    else if (g_boost.ended != tankboost::End::kNone && s_said++ < 40)
        Log("Tank: the boost off after %.1f s at %.1f m/s: %s", now - g_boost.since, std::max(top, 0.0f),
            g_boost.ended == tankboost::End::kStick ? "the left stick let go" : g_boost.ended == tankboost::End::kClick ? "clicked again" : "the seat left, or a scene");
}

// "tanktest": the pad's own numbers till g_testUntil (Frame's thread sets both; Sticks leaves the pad alone meanwhile).
Raw g_test;
std::atomic<bool> g_testing{false};
std::atomic<bool> g_testAsked{false};
double g_testUntil = 0.0;

// What went into the pad last, for the log's line.
std::atomic<int> g_sent[5];  // rt, lt, steer, turret x, turret y
std::atomic<float> g_shares[2];
void Send(int rt, int lt, short steer, short rx, short ry) {
    pad::SetTank(static_cast<unsigned char>(lt), static_cast<unsigned char>(rt), steer, rx, ry);
    const int sent[5] = {rt, lt, steer, rx, ry};
    for (int i = 0; i < 5; ++i)
        g_sent[i].store(sent[i], std::memory_order_relaxed);
}

void KeyUps(double now, bool all, tankrun::KeyFn key) {
    for (Tap& t : g_taps)
        if (t.down && (all || now >= t.until)) {
            key(t.scan, false);
            t.down = false;
        }
}
void TapKey(int index, double now, tankrun::KeyFn key) {
    Tap& t = g_taps[index];
    if (t.down)
        return;
    key(t.scan, true);
    t.down = true;
    t.until = now + kTapFor;
    Log("Tank: %s tapped", t.name);
}

// The sight's own mesh (tankseat.h).
std::atomic<unsigned> g_seen[kSectionCount];  // draws met since the seat began
std::atomic<unsigned> g_skipped{0};
bool g_saidMissing = false;

// The glass for both eyes: the last builds' eyes and game camera, and what became of its draws in the log's second.
SRWLOCK g_eyesLock = SRWLOCK_INIT;
jethud::Ring g_eyes;
std::atomic<unsigned> g_glassDrawn{0}, g_glassLeft{0};
std::atomic<float> g_glassMove{0.0f};  // metres, the last
std::atomic<bool> g_saidGlass{false}, g_saidGlassLeft{false};
void LeaveGlass(const char* why, float off) {
    g_glassLeft.fetch_add(1, std::memory_order_relaxed);
    if (!g_saidGlassLeft.exchange(true))
        Log("Tank: a draw of the sight's glass left as the game draws it: %s (the nearest build's eye %.4f m off)", why, off);
}

// The picture's (the view builder's thread).
Sight g_sight;
unsigned g_sightSeat = 0;
double g_sightAt = 0.0;
struct Second {  // tanklog's
    double at = 0.0;
    int builds = 0, from[4] = {}, left = 0;
    float place[3] = {}, yaw = 0.0f, pitch = 0.0f, hull = 0.0f;
    bool have = false, haveHull = false;
    float step = 0.0f, lastYaw = 0.0f;  // the largest step of the sight's way between two builds
    float apart = 0.0f;                 // the two cameras' ways, the most apart
};
Second g_second;

float Right(float yaw, int hand) { return (hand < 0 ? yaw : -yaw) / kDeg; }  // a back row's yaw as degrees to the right

void SaySecond(const Words& w, double now, const float* rows, int hand, From from, bool left, float gameYaw, bool gameOwn, float weaponYaw, bool weapon,
               float pitch) {
    Second& s = g_second;
    if (!w.log) {
        s = Second{};
        return;
    }
    ++s.builds;
    ++s.from[static_cast<int>(from)];
    s.left += left;
    const float yaw = g_sight.yaw;
    if (s.builds > 1)
        s.step = std::max(s.step, std::fabs(std::remainder(yaw - s.lastYaw, 2 * kPi)) / kDeg);
    s.lastYaw = yaw;
    if (weapon && gameOwn)
        s.apart = std::max(s.apart, std::fabs(std::remainder(weaponYaw - gameYaw, 2 * kPi)) / kDeg);
    if (s.have && now - s.at < 1.0)
        return;
    float hull = 0.0f, offset[3] = {};
    jetseat::Frame f;
    const float eye[3] = {rows[12], rows[13], rows[14]};
    const bool haveHull = HullNow(eye, hand, f) && YawOf(f.back, hull);
    if (haveHull)
        jetseat::CameraInJet(f, eye, offset);
    if (s.have) {
        const float dt = static_cast<float>(now - s.at);
        const float d[3] = {eye[0] - s.place[0], eye[1] - s.place[1], eye[2] - s.place[2]};
        char hullText[160] = "the hull not read";
        if (haveHull && s.haveHull)
            std::snprintf(hullText, sizeof(hullText), "the hull turning %+.1f deg/s, the camera in it right %.2f up %.2f forward %.2f",
                          std::remainder(Right(hull, hand) - Right(s.hull, hand), 360.0f) / dt, offset[0], offset[1], offset[2]);
        Log("Tank: gas %d brake %d steer %d turret %d %d (share %.2f %.2f) | %.2f m/s, %s | the sight turning %+.1f deg/s, up %+.1f deg/s, at %+.1f up "
            "%+.1f, its largest step %.2f | %d builds, from the weapon camera %d, the picture camera %d, held %d, the mod's rows in %d, the two %.2f apart "
            "at most | the box: %u draws skipped | the glass: %u drawn for both eyes, moved %.3f m, %u as the game's | the picture %.2f times, the boost's key %s",
            g_sent[0].load(), g_sent[1].load(), g_sent[2].load(), g_sent[3].load(), g_sent[4].load(), g_shares[0].load(), g_shares[1].load(),
            std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) / dt, hullText, std::remainder(Right(yaw, hand) - Right(s.yaw, hand), 360.0f) / dt,
            (pitch - s.pitch) / dt, Right(yaw, hand), pitch, s.step, s.builds, s.from[1], s.from[2], s.from[3], s.left, s.apart,
            g_skipped.exchange(0), g_glassDrawn.exchange(0), g_glassMove.load(), g_glassLeft.exchange(0),
            tankrun::Magnify(), g_route.boost ? "down" : "up");
    }
    s = Second{};
    s.at = now;
    s.have = true;
    s.haveHull = haveHull;
    s.hull = hull;
    s.yaw = yaw, s.pitch = pitch, s.lastYaw = yaw;
    for (int i = 0; i < 3; ++i)
        s.place[i] = eye[i];
}

// The turret's most kept: a line as less is asked of it, and as it has it all back (tankgovern.h); 40 a run at the most.
void SayGovern() {
    static int s_said = 0;
    for (int i = 0; i < 2; ++i) {
        const tankgovern::Governor& g = tankrun::Magnify() > 1.0f ? g_turret.zoomed[i] : g_turret.now[i];
        if (g.said == tankgovern::Said::kNothing || s_said >= 40)
            continue;
        ++s_said;
        const char* way = i ? "up and down" : "left and right";
        if (g.said == tankgovern::Said::kCut)
            Log("Tank: the turret turned %.0f degrees a second %s in three measures alike, %.0f asked for: %.2f of it asked from here (weapon.txt tankfull, "
                "tankgovern)",
                g.saw, way, g.asked, g.share);
        else
            Log("Tank: the turret turned %.0f degrees a second %s, less than the %.0f asked for: all of it asked again", g.saw, way, g.asked);
    }
}

}  // namespace

namespace tankrun {

bool Quiet(mountgun::What w) { return crewrun::Quiet(w) || tankseat::Quiet(Driving() ? Kind::kDriver : Kind::kNone, w); }

void Frame(const mountgun::SeatRead& read, uint32_t vehicle, double now, HullFn hull) {
    g_hull.store(hull, std::memory_order_relaxed);
    const bool known = jetseat::Known(read);
    if (g_kind == Kind::kNone && !read.vehicle) {  // (on foot: nothing else to do)
        if (read.known && g_testAsked.exchange(false))
            Log("Tank: the test asked for outside the tank: dropped");
        return;
    }
    const Words w = Now();
    const Kind kind = crewrun::Tank(HoldStep(g_hold, Tell(read, w.seat), known, now), read, known, now);  // (or the seat inside the turret)
    if (kind != Kind::kNone && known && read.vehicle)
        g_vehicle.store(vehicle, std::memory_order_relaxed);
    if (kind != g_kind) {
        g_kind = kind;
        if (kind != Kind::kNone) {
            g_since = now;
            g_saidMissing = false;
            g_saidGlass = false, g_saidGlassLeft = false;
            for (auto& n : g_seen)
                n.store(0, std::memory_order_relaxed);
            g_seats.fetch_add(1, std::memory_order_release);
            if (kind == Kind::kDriver)
                Log("Tank: the player drives the tank (entry %d of \"%s\" at %08X): the left stick drives, the right one turns the turret (%.0f degrees a "
                    "second at most), the right trigger fires; A the guns, the left stick's click the boost, the right one's the thermal camera, X held the "
                    "reload, the left trigger %s, Y the use button; the picture level with the turret, the sight's box %s (weapon.txt tankseat 0: as "
                    "before)",
                    read.entry, read.name ? read.name : "(not read)", vehicle, w.turn, w.zoom ? "held the zoom" : "the smoke's key", w.box ? "hidden" : "as the game draws it");
        } else {
            Log("Tank: the player left the tank (%.1f s in it): everything as before", now - g_since);
            g_vehicle.store(0, std::memory_order_relaxed);
            pad::SetTank(0, 0, 0, 0, 0, false);  // (the pad's sticks the walk's again at once)
        }
        g_driving.store(kind != Kind::kNone, std::memory_order_release);
        if (kind == Kind::kNone)
            g_magnify.store(1.0f, std::memory_order_relaxed);
    }
    g_hide.store(kind == Kind::kNone ? 0 : (w.box ? kBox : 0) | (w.hud == kGlassHidden ? kGlass : 0), std::memory_order_relaxed);
    g_glass.store(kind != Kind::kNone && w.hud == kGlassBoth ? w.bright : 0, std::memory_order_relaxed);
    postpin::SetSight(kind != Kind::kNone && !w.bars);  // (the sight's black bars and scan lines left out)
    if (kind == Kind::kNone) {
        g_testing.store(false, std::memory_order_relaxed);
        return;
    }
    if (g_testAsked.exchange(false)) {
        g_test = w.raw;
        g_testUntil = now + g_test.seconds;
        g_testing.store(g_test.asked, std::memory_order_relaxed);
        if (g_test.asked)
            Log("Tank: a test: gas %d brake %d steer %.3f turret %.3f %.3f into the pad for %.1f s", g_test.rt, g_test.lt, g_test.steer, g_test.turnX,
                g_test.turnY, g_test.seconds);
    }
    if (g_testing.load(std::memory_order_relaxed)) {
        if (now < g_testUntil) {
            Send(g_test.rt, g_test.lt, Thumb(g_test.steer), Thumb(g_test.turnX), Thumb(g_test.turnY));
        } else {
            Send(0, 0, 0, 0, 0);
            g_testing.store(false, std::memory_order_relaxed);
            Log("Tank: the test over");
        }
    }
    if (w.box && !g_saidMissing && now - g_since > 10.0) {
        g_saidMissing = true;
        unsigned met = 0;
        for (const auto& n : g_seen)
            met += n.load(std::memory_order_relaxed);
        if (!met)
            Log("Tank: none of the sight's own mesh met in 10 s in the tank: its box, if it shows, isn't told by its draws (tankseat.h, kSections)");
    }
}

// The zoom of this build: the times by the game camera's angle, and where the gun points.
static void ZoomBuild(const Words& w, float gameFov, const float* back) {
    const float wanted = camera::WantedFov();
    float times = 1.0f;
    if (crewrun::SeatNow() == crewseats::Seat::kDriver)
        times = tankzoom::MagnifyOf(gameFov, g_zoomLeft, camera::SourceFov(), g_zoomTimes);
    g_zoomTimes = times;
    for (int i = 0; back && i < 3; ++i)
        g_zoomAim[i] = -back[i];
    g_zoomedIn.store(times > 1.0f ? 1 : 0, std::memory_order_relaxed);
    g_zoomSeenAt.store(GetTickCount64(), std::memory_order_relaxed);
    if (!w.zoom || g_zoomWaits.load(std::memory_order_relaxed) || !tankzoom::Sound(wanted))
        times = 1.0f;  // (render_fov 0: the eyes are the game's own angle, narrower already)
    g_zoomLeft = tankzoom::Narrowed(wanted, times);
    g_magnify.store(times, std::memory_order_relaxed);
}
float Narrowed(float fov) { return tankzoom::Narrowed(fov, Magnify()); }
void ZoomTurn(float* rows16) {
    if (Magnify() > 1.0f)
        tankzoom::TurnToward(g_zoomAim, Magnify(), rows16);
}

static bool BuildFrame(const float* gameRows, int cameraKind, bool rowsLeft, jetseat::Frame& frame, float gameFov);
bool Build(const float* gameRows, int cameraKind, bool rowsLeft, jetseat::Frame& frame, float gameFov) {
    if (BuildFrame(gameRows, cameraKind, rowsLeft, frame, gameFov))
        return true;
    g_magnify.store(1.0f, std::memory_order_relaxed);  // (no picture of the tank's: a scene's camera, or off it)
    g_zoomTimes = 1.0f;
    return false;
}

static bool BuildFrame(const float* gameRows, int cameraKind, bool rowsLeft, jetseat::Frame& frame, float gameFov) {
    if (!g_driving.load(std::memory_order_relaxed) || !gameRows)  // (the drone's picture is podrun.cpp's)
        return false;
    if (const unsigned seat = g_seats.load(std::memory_order_acquire); seat != g_sightSeat) {
        g_sightSeat = seat;
        g_sight = Sight{};
        g_second = Second{};
    }
    const double now = Seconds();
    const float dt = g_sight.have ? static_cast<float>(std::min(now - g_sightAt, 0.5)) : 0.0f;
    g_sightAt = now;
    if (cameraKind != 1)
        return false;  // (a scene's camera: as before)
    const Words w = Now();
    const int hand = jetseat::HandOf(gameRows);
    float weapon[9], weaponYaw = 0.0f, gameYaw = 0.0f;
    double age = 0.0;
    const bool haveWeapon = camera::GameWeaponRows(weapon, age) && age <= kWeaponFreshMs && YawOf(weapon + 6, weaponYaw);
    const bool own = !rowsLeft && YawOf(gameRows + 8, gameYaw);
    const From from = SightStep(g_sight, w.view, haveWeapon, weaponYaw, own, gameYaw, w.smooth, dt);
    if (from == From::kNone)
        return false;
    LevelFrame(g_sight.shown, hand, frame);
    for (int i = 0; i < 3; ++i)
        frame.place[i] = gameRows[12 + i];
    // He sits back in the tank (cabinrun.h): this picture is its monitor's, and there the gun stays in the middle, up and down too, as in the game's own sight.
    if (cabinrun::Builds()) {
        static float s_gun = 0.0f, s_hull = 0.0f;  // (as last known, for a build that tells neither)
        if (haveWeapon || own)
            s_gun = PitchOf(haveWeapon ? weapon + 6 : gameRows + 8);
        cabinways::Rock rock;
        if (jetseat::Frame h; HullNow(frame.place, hand, h)) {
            s_hull = std::atan2(-jetseat::Dot3(h.back, frame.right), jetseat::Dot3(h.back, frame.back));
            rock.known = true;
            rock.up[0] = jetseat::Dot3(h.up, frame.right), rock.up[1] = jetseat::Dot3(h.up, frame.up), rock.up[2] = jetseat::Dot3(h.up, frame.back);
            for (int i = 0; i < 3; ++i) {
                rock.hull[i] = h.place[i], rock.eye[i] = frame.place[i];
                rock.level[0][i] = frame.right[i], rock.level[1][i] = frame.up[i], rock.level[2][i] = frame.back[i];
                rock.game[i] = gameRows[i], rock.game[3 + i] = gameRows[4 + i], rock.game[6 + i] = gameRows[8 + i], rock.weapon[i] = haveWeapon ? weapon[6 + i] : 0.0f;
            }
        }
        const float ahead[3] = {-frame.back[0], -frame.back[1], -frame.back[2]};
        cabinways::RiseFrame(cabinrun::Build(camera::FramePose(), s_gun, s_hull, frame.place, ahead, &rock), frame.up, frame.back);
    }
    ZoomBuild(w, gameFov, haveWeapon ? weapon + 6 : own ? gameRows + 8 : Magnify() > 1.0f ? nullptr : frame.back);
    SaySecond(w, now, gameRows, hand, from, rowsLeft, gameYaw, own, weaponYaw, haveWeapon, (haveWeapon ? PitchOf(weapon + 6) : PitchOf(gameRows + 8)) / kDeg);
    return true;
}

void NoteEyesNow(const float* gameEye, const float* left, const float* right) {
    jethud::Build b;
    for (int i = 0; i < 3; ++i) {
        b.eye[0][i] = left[12 + i], b.eye[1][i] = right[12 + i];
        b.game[i] = gameEye[i];
    }
    b.at = GetTickCount64();
    AcquireSRWLockExclusive(&g_eyesLock);
    g_eyes.Note(b);
    ReleaseSRWLockExclusive(&g_eyesLock);
}

bool GlassNow(int which, ID3D11DeviceContext* ctx, unsigned count, unsigned start, const std::function<void()>& draw) {
    const int i = SectionOf(count, start);
    if (i < 0 || !(kSections[i].what & kGlass))
        return false;
    ID3D11Buffer* vertices = nullptr;
    UINT stride = 0, offset = 0;
    ctx->IAGetVertexBuffers(0, 1, &vertices, &stride, &offset);
    if (vertices)
        vertices->Release();
    if (stride != kSections[i].stride)
        return false;
    ID3D11Resource* resource = nullptr;
    const uint8_t* view = skin::LatestViewConstants(resource);
    if (!view) {
        LeaveGlass("no view constants uploaded on its thread", -1.0f);
        return false;
    }
    float eye[3], move[16];
    std::memcpy(eye, view + 320, sizeof(eye));  // (cameraPos)
    jethud::Found found;
    AcquireSRWLockShared(&g_eyesLock);
    const bool matched = g_eyes.Match(eye, found);
    ReleaseSRWLockShared(&g_eyesLock);
    if (!matched || GetTickCount64() - found.build.at > 500) {
        LeaveGlass("its eye is no build's", found.off);
        return false;
    }
    if (!GlassMove(eye, found.build.game, move)) {
        LeaveGlass("too far a move", found.off);
        return false;
    }
    const int times = g_glass.load(std::memory_order_relaxed);
    if (!effects::DrawMovedBy(which, ctx, move, 1 | 2 | 4, [&] {
            for (int n = 0; n < times || n == 0; ++n)
                draw();
        })) {
        LeaveGlass("its view constants not bound", found.off);
        return false;
    }
    g_glassDrawn.fetch_add(1, std::memory_order_relaxed);
    const float moved = std::sqrt(move[3] * move[3] + move[7] * move[7] + move[11] * move[11]);
    g_glassMove.store(moved, std::memory_order_relaxed);
    if (!g_saidGlass.exchange(true))
        Log("Tank: the sight's glass drawn for both eyes from the game camera's own place, %d time(s) over (moved %.3f m; weapon.txt tankhud 2: as the game "
            "draws it, tankbright)",
            times, moved);
    return true;
}

void Press(const Controls& in, KeyFn key) {
    const double now = Seconds();
    KeyUps(now, !Driving(), key);
    ButtonsIn b;
    b.rightTrigger = in.rightTrigger, b.leftTrigger = in.leftTrigger;
    b.a = in.a, b.x = in.x, b.leftClick = in.leftClick, b.rightClick = in.rightClick;
    g_route = RouteButtons(g_buttons, crewrun::Drives() ? Kind::kDriver : Kind::kNone, b, now);
    BoostNow(Now(), now);
    g_zoomWaits.store(false, std::memory_order_relaxed);
    const bool word = Now().zoom, in1 = g_zoomedIn.load(std::memory_order_relaxed) == 1;
    g_zoomOn = tankzoom::Works(word, crewrun::SeatNow() == crewseats::Seat::kDriver, g_zoomOn, in1, now - g_zoomKey.at);
    if (g_zoomOn) {  // (the left trigger held; while the seat's controls wait it's let go, and the game's view brought out again)
        // (In a menu no press reaches the game: none is made or counted, and the view is put right as it closes.)
        const bool known = GetTickCount64() - g_zoomSeenAt.load(std::memory_order_relaxed) < 300 && !menustate::Up();
        g_zoomDown = tankzoom::KeyStep(g_zoomKey, word && g_route.zoom, known, in1, now);
        SayZoom(g_zoomKey);
    } else {
        g_zoomKey = tankzoom::Key{};
        g_zoomDown = false;
        if (g_route.smoke)
            TapKey(kSmoke, now, key);
    }
    if (g_route.thermal)
        TapKey(kThermal, now, key);
    if (g_route.reload)
        TapKey(kReload, now, key);
    if (g_route.change) {
        gunrumblerun::Changed();
        // (The game's own pad button for it, which switched them on 2026-12-18; its key where the game isn't reading the pad.)
        if (g_padRead) {
            pad::PressButtons(0x8000, 300);  // XINPUT_GAMEPAD_Y
            Log("Tank: the pad's Y pressed (the cannon or the machine gun)");
        } else {
            TapKey(kChange, now, key);
        }
    }
}

bool Fire() { return g_route.fire; }
bool Boost() { return g_route.boost; }
bool Zoom(bool was) { return g_zoomOn ? g_zoomDown : was; }
bool ZoomWord() { return Now().zoom; }

void Sticks(float leftX, float leftY, float rightX, float rightY, bool keys, bool* want) {
    const double now = Seconds();
    const float dt = static_cast<float>(std::clamp(now - g_sticksAt, 0.0, 0.1));
    g_sticksAt = now;
    if (const unsigned seat = g_seats.load(std::memory_order_acquire); seat != g_controlsSeat) {
        g_controlsSeat = seat;
        g_drive = Drive{};
        g_turret = Turret{};
        g_rates = Rates{};
    }
    g_padRead = !keys;
    g_leftPush = std::hypot(leftX, leftY);
    if (!crewrun::Drives()) {  // (inside the turret, just moved, or a scene plays: all at rest, and afresh after it)
        g_drive = Drive{};
        g_turret = Turret{};
        g_rates = Rates{};
        if (!g_testing.load(std::memory_order_relaxed))
            Send(0, 0, 0, 0, 0);
        for (int i = 0; want && i < 4; ++i)
            want[i] = false;
        return;
    }
    const Words w = Now();
    // (The turret's own rates, for its most: the weapon camera as the game wrote it, in the hull's frame, for the hull carries the turret as it turns.)
    float rows[9], yaw = 0.0f, pitch = 0.0f;
    double age = 0.0;
    jetseat::Frame hull;
    if (camera::GameWeaponRows(rows, age) && age <= kWeaponFreshMs && HullNow(nullptr, 1, hull) && jetseat::Gimbal(hull, rows, yaw, pitch))
        RatesStep(g_rates, yaw, pitch, now - age / 1000.0);
    else
        g_rates = Rates{};
    const DriveOut d = DriveStick(g_drive, leftX, leftY, w);
    const TurretOut t = TurretStick(g_turret, rightX, rightY, dt, w, g_rates.yawRate, g_rates.pitchRate, g_rates.known, g_rates.at,
                                    Magnify());
    SayGovern();
    g_shares[0].store(g_turret.yaw.share, std::memory_order_relaxed);
    g_shares[1].store(g_turret.pitch.share, std::memory_order_relaxed);
    if (!g_testing.load(std::memory_order_relaxed))
        Send(d.rt, d.lt, d.steer, t.rx, t.ry);
    if (keys && want)
        want[0] = d.w, want[1] = d.s, want[2] = d.a, want[3] = d.d;
}

void Release(bool pads, KeyFn key) {
    crewrun::Release(pads);
    KeyUps(0.0, true, key);
    g_buttons = Buttons{};
    g_route = ButtonsOut{};
    g_zoomKey = tankzoom::Key{};
    g_zoomDown = false;
    g_zoomWaits.store(true, std::memory_order_relaxed);
    g_boost = tankboost::State{};
    if (!pads || !Driving())
        return;
    g_drive = Drive{};
    g_turret.ready = false;
    g_turret.x = g_turret.y = 0.0f;
    if (!g_testing.load(std::memory_order_relaxed))
        pad::SetTank(0, 0, 0, 0, 0, false);
}

bool HideNow(ID3D11DeviceContext* ctx, unsigned count, unsigned start, int what) {
    const int i = SectionOf(count, start);
    if (i < 0)
        return false;
    ID3D11Buffer* vertices = nullptr;
    UINT stride = 0, offset = 0;
    ctx->IAGetVertexBuffers(0, 1, &vertices, &stride, &offset);
    if (vertices)
        vertices->Release();
    if (stride != kSections[i].stride)
        return false;
    const bool hide = (kSections[i].what & what) != 0;
    if (g_seen[i].fetch_add(1, std::memory_order_relaxed) == 0)
        Log("Tank: the sight's %s met (%u indices from %u, %u bytes a vertex): %s", kSections[i].name, count, start, stride,
            hide ? "not drawn" : "drawn as the game does");
    if (hide)
        g_skipped.fetch_add(1, std::memory_order_relaxed);
    return hide;
}

void ReadBegin() { g_reading = Words{}; }
bool ReadWord(const char* line) { return tankseat::ReadWord(line, g_reading); }
void ReadEnd() {
    const Words was = Now(), w = g_reading;
    AcquireSRWLockExclusive(&g_wordsLock);
    g_words = w;
    ReleaseSRWLockExclusive(&g_wordsLock);
    if (w.raw.asked)
        g_testAsked = true;
    if (g_saidWords && was.seat == w.seat && was.box == w.box && was.hud == w.hud && was.bars == w.bars && was.bright == w.bright && was.invert == w.invert &&
        was.log == w.log && was.turn == w.turn && was.view == w.view && was.smooth == w.smooth && was.gas == w.gas && was.steer == w.steer && was.full == w.full && was.govern == w.govern &&
        was.zoom == w.zoom && was.fine == w.fine && was.boost.on == w.boost.on && was.boost.feel == w.boost.feel)
        return;
    g_saidWords = true;
    if (!w.seat) {
        Log("Tank: Thunder Run's tank as before (weapon.txt tankseat 0)");
        return;
    }
    char full[80] = "as measured (48)";
    if (!w.govern)
        std::snprintf(full, sizeof(full), "as measured (48), its most kept as before 2026-12-23 (tankgovern 0)");
    if (w.full > 0.0f)
        std::snprintf(full, sizeof(full), "%.0f (tankfull)", w.full);
    Log("Tank: Thunder Run's tank by the controllers (tankseat 1): the turret %.0f degrees a second at most (tankturn), its rate at the pad's full stick "
        "%s%s; the gas from byte %d (tankgas), the steering from %.2f (tanksteer); the sight's box %s (tankbox), its glass %s (tankhud), %d time(s) over "
        "(tankbright), its black bars and scan lines %s (tankbars); "
        "the picture by the %s camera's way (tankview), evened over %.2f s (tanksmooth); the left trigger %s; the boost %s (tankboost)%s",
        w.turn, full, w.invert ? ", up and down the other way (tankinvert)" : "", w.gas, w.steer, w.box ? "hidden" : "as the game draws it",
        w.hud == kGlassHidden ? "hidden" : w.hud == kGlassBoth ? "for both eyes" : "as the game draws it", w.bright,
        w.bars ? "as the game draws them" : "left out", w.view ? "picture" : "weapon", w.smooth,
        w.zoom ? "held its own zoom (tankzoom)" : "the smoke's key (tankzoom 0)", w.boost.on ? "kept by one click" : "only while held", w.log ? "; a line a second (tanklog)" : "");
}

}  // namespace tankrun
