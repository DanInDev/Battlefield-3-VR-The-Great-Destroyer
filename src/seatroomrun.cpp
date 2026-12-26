// The head never through a seat's glass or metal: the game's side (seatroomrun.h, the rule in seatroom.h).

#include "seatroomrun.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>

#include "gunroom.h"
#include "log.h"
#include "mountseat.h"
#include "roofrun.h"
#include "seatroom.h"
#include "seatroomtables.h"
#include "seatroomwords.h"
#include "views.h"

namespace seatroomrun {
namespace {

std::atomic<bool> g_on{true}, g_logOn{false};

double Seconds() {
    static const double s_per = [] {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        return 1.0 / static_cast<double>(f.QuadPart);
    }();
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return static_cast<double>(t.QuadPart) * s_per;
}

// A change of rule (the word, a scene's camera coming to the seat) is eased away, as headmove.h eases its own.
constexpr float kEase = 0.12f;       // seconds
constexpr float kSayHeld = 0.02f;    // metres of the head's move not let through: said
constexpr float kSayFree = 0.005f;

// The view builder's own (one thread).
struct State {
    const seatroom::Room* room = nullptr;
    bool had = false, ruled = false;
    float moved[3] = {}, ease[3] = {};
    double at = 0.0, saidAt = 0.0, logAt = 0.0;
    bool held = false;
    float most = 0.0f, nearest = 9.0f;
} g_s;

// The eyes of a main camera turned to the head (its rows, its angle), its axes in the world.
seatroom::Eyes EyesOf(const float* rows, float fov) {
    seatroom::Eyes e;
    for (int k = 0; k < 2; ++k)
        if (const float a = views::EyeOffset(k); std::fabs(a) < 0.06f)
            e.along[k] = a;
    for (int i = 0; i < 3; ++i)
        e.right[i] = rows[i], e.up[i] = rows[4 + i], e.ahead[i] = -rows[8 + i];
    const float wide = fov > 0.0f ? fov : rows[0x48 / 4];
    if (const float t = std::tan(0.5f * wide); wide > 0.5f && wide < 2.6f) {
        const float aspect = rows[0x58 / 4] > 0.2f && rows[0x58 / 4] < 5.0f ? rows[0x58 / 4] : 1.0f;
        e.tanUp = t, e.tanAcross = t * aspect;
    }
    if (const float p = rows[0x50 / 4]; p > 0.001f && p < 0.2f)
        e.nearPlane = p;
    return e;
}

void Say(State& s, const seatroom::Room& room, const float* head, const seatroom::Held& h, double now) {
    const float near2 = h.inside + seatroom::kLeast;
    if (s.held) {
        s.most = std::max(s.most, h.taken);
        s.nearest = std::min(s.nearest, near2);
        if (h.taken < kSayFree) {
            s.held = false;
            s.saidAt = now;
            Log("Seat room: free in %s again: at most %.0f cm of the head's move not let through, the room left at the least %.1f cm", room.name, s.most * 100.0f,
                s.nearest * 100.0f);
        }
    } else if (h.taken > kSayHeld && now - s.saidAt > 1.0) {
        s.held = true;
        s.most = h.taken;
        s.nearest = near2;
        Log("Seat room: %s: the head %.0f cm right, %.0f up, %.0f ahead of the seat's eye, where the cockpit is: the picture's eyes stop %.1f cm short of it, the "
            "vehicle goes along with the head (weapon.txt seatroom 0: through it, as before)", room.name, head[0] * 100.0f, head[1] * 100.0f, -head[2] * 100.0f,
            near2 * 100.0f);
    }
    if (g_logOn.load(std::memory_order_relaxed) && now - s.logAt >= 1.0) {
        s.logAt = now;
        Log("Seat room: %s: the head at %.3f %.3f %.3f (right, up, ahead of the seat's eye), let through %.3f %.3f %.3f, %.3f m not, %.3f m of room left",
            room.name, head[0], head[1], -head[2], h.moved[0], h.moved[1], h.moved[2], h.taken, near2);
    }
}

}  // namespace

void ReadWords(char* text) {
    const seatroom::Words w = seatroom::TakeLines(text);
    g_logOn.store(w.log, std::memory_order_relaxed);
    if (g_on.exchange(w.on, std::memory_order_relaxed) != w.on)
        Log("Seat room: %s", w.on ? "on (weapon.txt seatroom 1, the default): in a seat the head goes as far as the vehicle's own glass and metal leave room"
                                  : "off (weapon.txt seatroom 0): in a seat the head's move squeezed at a fixed distance whatever is there, as before");
}

void Hold(const jetseat::Frame& vehicle, const float* gameEye, const float* seatMove, const float* head, const float* rows, float fov, float* move) {
    State& s = g_s;
    const double now = Seconds();
    const bool again = !s.had || now - s.at > 0.5;  // (the seat's first build: nothing to ease from)
    if (again)
        s = State{};
    const float dt = again ? 0.0f : static_cast<float>(now - s.at);
    s.at = now;
    // (The one other picture made so is Thunder Run's and Fear No Evil's tank's, at its sight: tankrun::Build. Its frame is level at the game's own camera, its
    // mesh's x to the viewer's left.)
    const bool jet = mountseat::Jet() == jetseat::Kind::kBack, tank = mountseat::Jet() == jetseat::Kind::kNone;
    const seatroom::Room* room = jet ? &seatroom::kJetBack : tank ? &seatroom::kTankSight : nullptr;
    // The mesh's own axes: its up and its nose are the frame's up and -back, its x the transform's own right (which way that is of the viewer's right: rightDot).
    const float side = tank || vehicle.rightDot < 0.0f ? -1.0f : 1.0f;
    const auto toMesh = [&](const float* world, float* out) {
        float in[3];
        jetseat::IntoJet(vehicle, world, in);
        out[0] = in[0] * side, out[1] = in[1], out[2] = -in[2];
    };
    float old[3];  // the head's part of the move as it was before this rule
    for (int i = 0; i < 3; ++i)
        old[i] = move[i] - seatMove[i];
    float now3[3] = {old[0], old[1], old[2]};
    bool ruled = false;
    if (room && g_on.load(std::memory_order_relaxed)) {
        float base[3], seat[3];
        for (int i = 0; i < 3; ++i)
            base[i] = gameEye[i] + seatMove[i] - vehicle.place[i];
        toMesh(base, seat);
        for (int i = 0; tank && i < 3; ++i)
            seat[i] = room->seat[i];
        seatroom::Eyes e = EyesOf(rows, fov);
        const float ahead[3] = {-rows[8], -rows[9], -rows[10]};
        toMesh(rows, e.right), toMesh(rows + 4, e.up), toMesh(ahead, e.ahead);
        const float want[3] = {head[0] * side, head[1], -head[2]};
        seatroom::Held h;
        if (seatroom::Hold(*room, e, seat, want, h)) {
            ruled = true;
            // (Through the tank's magnified sight the head's move counts as much less as things are nearer: as much of it as was handed in.)
            float whole[3], given[3];
            jetseat::HeadOffset(head, whole);
            jetseat::IntoJet(vehicle, old, given);
            const float l = std::sqrt(seatroom::Dot(whole, whole)), share = l > 1e-4f ? std::sqrt(seatroom::Dot(given, given)) / l : 1.0f;
            const float by = share < 0.999f ? share : 1.0f;
            const float inJet[3] = {h.moved[0] * side * by, h.moved[1] * by, -h.moved[2] * by};
            jetseat::OutOfJet(vehicle, inJet, now3);
            h.moved[0] *= side;
            Say(s, *room, head, h, now);
        }
    }
    // Eased in the vehicle's frame (it turns at a hundred degrees a second).
    float in[3];
    jetseat::IntoJet(vehicle, now3, in);
    if (!again && ruled != s.ruled)
        for (int i = 0; i < 3; ++i)
            s.ease[i] = s.moved[i] - in[i];
    const float keep = std::exp(-dt / kEase);
    for (int i = 0; i < 3; ++i) {
        s.ease[i] *= keep;
        in[i] += s.ease[i];
        s.moved[i] = in[i];
    }
    s.ruled = ruled;
    s.had = true;
    jetseat::OutOfJet(vehicle, in, now3);
    for (int i = 0; i < 3; ++i)
        move[i] = seatMove[i] + now3[i];
}

void AtGun(const float* gameEye, const float* gameRows, const float* seatEye, const float* rows, float fov, float* move) {
    static gunroom::State s_gun;
    static double s_at = 0.0, s_said = 0.0;
    static bool s_held = false;
    if (!g_on.load(std::memory_order_relaxed)) {
        s_gun.have = false;
        return;
    }
    // Whose gun: by the vehicle's own mesh where the seat is told by it (roofrun.h), else by mountgun.h's rows (weapon.txt "mountgun 1").
    const int row = roofrun::AtGun() ? -1 : mountseat::Gun();
    const gunroom::Gun* const at = row >= 0 && row < mountgun::kGunCount ? (!std::strcmp(mountgun::kGuns[row].level, "SP_Earthquake") ? &gunroom::kTruck : &gunroom::kHumvee)
                                                                         : gunroom::OfVehicle(roofrun::Vehicle());
    static const gunroom::Gun* s_gunWas = nullptr;
    if (at != s_gunWas)
        s_gun = {}, s_held = false, s_gunWas = at;
    if (!at)
        return;
    const gunroom::Gun& gun = *at;
    const double now = Seconds();
    if (now - s_at > 0.5)
        s_gun = {};
    const float dt = static_cast<float>(std::min(now - s_at, 0.5));
    s_at = now;
    const float from[3] = {gameEye[0] - seatEye[0], gameEye[1] - seatEye[1], gameEye[2] - seatEye[2]};
    gunroom::Walls walls;
    seatroom::Held h;
    const float whole[3] = {move[0], move[1], move[2]};
    gunroom::Hold(s_gun, gun, gameRows, from, EyesOf(rows, fov), move, dt, walls, h);
    const float asked = std::sqrt(seatroom::Dot(whole, whole));
    for (int i = 0; i < 3; ++i)
        move[i] = h.moved[i];
    if (h.taken > kSayHeld && !s_held && now - s_said > 1.0) {
        s_held = true;
        Log("Seat room: at %s: the gun or the hull in the head's way: %.0f cm of its move of %.0f not let through, the picture's eyes %.1f cm short of it (weapon.txt "
            "seatroom 0: through it, as before)", gun.name, h.taken * 100.0f, asked * 100.0f, (h.inside + seatroom::kLeast) * 100.0f);
    } else if (s_held && h.taken < kSayFree) {
        s_held = false;
        s_said = now;
        Log("Seat room: at %s: free again", gun.name);
    }
}

}  // namespace seatroomrun
