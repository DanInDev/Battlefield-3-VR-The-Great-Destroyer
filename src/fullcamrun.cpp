#include "fullcamrun.h"

#include <d3d11.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>

#include "camera.h"
#include "effects.h"
#include "fullcam.h"
#include "fullcamshare.h"
#include "jetcalm.h"
#include "log.h"
#include "mountseat.h"
#include "postpin.h"
#include "skin.h"
#include "viewturn.h"

namespace fullcamrun {

using namespace fullcam;

std::atomic<bool> g_on{false};

namespace {

double Seconds() {
    static LARGE_INTEGER s_frequency{};
    if (!s_frequency.QuadPart)
        QueryPerformanceFrequency(&s_frequency);
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return static_cast<double>(now.QuadPart) / static_cast<double>(s_frequency.QuadPart);
}

// The words: taken a line at a time by the reader, in force once the file is read (render thread; the builder reads the atomics).
Words g_reading, g_words;
int g_calmReading = 1;  // "jetcalm", the back seat's aiming circle (jetcalm.h)
std::atomic<float> g_eyes{1.0f}, g_size{1.0f};
std::atomic<bool> g_even{true};

// The render thread's.
bool g_drone = false;
Zoom g_zoom;
Middle g_middle;
double g_since = 0.0, g_saidAt = 0.0;
float g_asked = 0.0f;  // the camera's rate asked of the pad, degrees a second (for the log) ...
double g_askedAt = 0.0;  // ... the drone's when (it is given with the stick pushed alone)
podpace::Loop g_pace;    // the pod's stick by what the camera does (what it has learnt of the pod is kept over the sittings)
podpace::Turned g_turned;
unsigned g_paceSitting = 0;
double g_paceAt = 0.0;
float g_padNow[2] = {};  // ... the pad's value now (for the log)

// What the threads tell each other.
std::atomic<int> g_step{0};
std::atomic<bool> g_droneSeat{false};
std::atomic<unsigned> g_sitting{0};
std::atomic<float> g_gameFov{0.0f};   // the game camera's own, radians, as last built by it
std::atomic<float> g_trueFov{0.0f};   // the eyes' cameras'; 0 none made
std::atomic<float> g_magnify{1.0f};
// How far the pod has turned in the jet, to the right and up in all, degrees, and when that was read (the builder's, for the stick).
std::atomic<float> g_turnRight{0.0f}, g_turnUp{0.0f};
std::atomic<double> g_turnAt{0.0};
// The second's numbers for the log.
struct Second {
    int builds = 0, left = 0, refused = 0, steps = 0;
    int base = -1;        // builds the jet's own frame was new in; below 0 its frame isn't read (the drone)
    bool evened = false;  // the camera turns by steps, evened
    float turned = 0.0f, lag = 0.0f, gap = 0.0f;
    float right = 0.0f, up = 0.0f;  // the turn as the camera itself has it, summed (radians)
    float aim[5] = {};
    bool aimKnown = false;
    int drawn[2] = {}, layers = 0, noLayer = 0;
    const char* why = nullptr;
    float off = -1.0f;
};
std::mutex g_secondLock;
Second g_second;

// The view builder's.
struct Made {
    bool on = false;
    float magnify = 1.0f, eyeShare = 1.0f;
    float shown9[9] = {}, game9[9] = {};  // the picture's frame and the game's camera: right, up, back
};
Made g_made;
Even g_evened;
unsigned g_evenedSitting = 0;
Quat g_jet, g_swungFrom;  // the jet's frame as last read (the pod's), the picture's frame of the last build
bool g_haveJet = false, g_haveSwung = false;
double g_swungAt = 0.0;
float g_rate = 0.0f;      // how fast the picture's frame turns, radians a second, over some 0.1 s

// The last builds, for the draws: whose eye is it, and what goes with it.
SRWLOCK g_buildLock = SRWLOCK_INIT;
jethud::Ring g_ring;
struct Kept {
    uint32_t serial = 0;
    Made made;
    float fov = 0.0f;
} g_kept[jethud::Ring::kBuilds];

// This frame's symbols as drawn, for the boxes' layer.
std::mutex g_layerLock;
struct {
    bool eye[2] = {};
    float view[2][16] = {}, projection[2][16] = {};
    float right[3] = {}, up[3] = {}, ahead[3] = {};
    float fov = 0.0f;
} g_layer;

std::atomic<bool> g_saidDrawn{false};
constexpr size_t kViewAt = 48, kProjectionAt = 112, kTurnedAt = 240, kEyeAt = 320;

podscreen::Zoom GameView() { return podscreen::ZoomOf(g_gameFov.load(std::memory_order_relaxed)); }

void Leave(const char* why, float off) {
    std::lock_guard lock(g_secondLock);
    g_second.why = why;
    g_second.off = off;
}

void NewSitting() {
    g_zoom = Zoom{};
    g_zoom.pulled = true;  // (a trigger held as the seat is taken: let go first)
    g_middle = Middle{};
    g_step.store(0, std::memory_order_relaxed);
    g_gameFov.store(0.0f, std::memory_order_relaxed);
    g_trueFov.store(0.0f, std::memory_order_relaxed);
    g_magnify.store(1.0f, std::memory_order_relaxed);
    fullcamshare::g_times.store(1.0f, std::memory_order_relaxed);
    fullcamshare::g_swing.store(-1.0f, std::memory_order_relaxed);
    g_sitting.fetch_add(1, std::memory_order_release);
    g_saidDrawn.store(false, std::memory_order_relaxed);
    std::lock_guard lock(g_secondLock);
    g_second = Second{};
}

void SayStep(Step was) {
    const float fov = g_gameFov.load(std::memory_order_relaxed), eye = camera::WantedFov();
    Log("Full camera: %s, %s before (the left trigger); the game's camera at %.1f degrees over the eyes' %.1f: %.1f times life size", StepName(g_zoom.step), StepName(was),
        fov / kDeg, eye / kDeg, Magnify(g_zoom.step, eye, fov));
}

}  // namespace

bool Word(const char* line) { return ReadLine(line, g_reading) || jetcalm::Word(line, g_calmReading); }

void WordsRead() {
    const Words was = g_words;
    g_words = g_reading;
    g_reading = Words{};
    fullcamshare::g_file.store(g_words.on != 0, std::memory_order_relaxed);
    if (const int calm = g_calmReading; jetcalm::g_on.exchange(calm, std::memory_order_relaxed) != calm)
        Log("Jet: the back seat's aiming circle %s", calm ? "calm: the head's tremble and the mouse's own steps not seen in it, led by the counts' lateness in turns "
                                                             "(weapon.txt jetcalm 1, the default)"
                                                           : "as the game's camera steps (weapon.txt jetcalm 0)");
    g_calmReading = 1;
    g_eyes.store(g_words.eyes, std::memory_order_relaxed);
    g_size.store(g_words.size, std::memory_order_relaxed);
    g_even.store(g_words.even != 0, std::memory_order_relaxed);
    if (was.on != g_words.on)
        Log("Full camera: the jet's targeting pod and Thunder Run's drone %s", g_words.on ? "all round the player, at life size (weapon.txt podfull 1, the default)"
                                                                                          : "on the flat screen as before (weapon.txt podfull 0)");
    if (was.pace != g_words.pace || std::memcmp(&was.tune, &g_words.tune, sizeof(was.tune)))
        Log("Full camera: the pod's stick %s (weapon.txt podpace %d %.2f %.2f %.2f %.2f)", g_words.pace ? "by what the camera does: as fast as asked at every step" : "by the table alone, as before",
            g_words.pace, g_words.tune.lead, g_words.tune.learn, g_words.tune.kick, g_words.tune.over);
    if (was.eyes != g_words.eyes || was.size != g_words.size || was.even != g_words.even || was.rim != g_words.rim)
        Log("Full camera: the eyes' distance %.2f times the headset's (podeyes), the symbols %.2f times their size (podhudsize), the camera's turning %s (podeven %d), its "
            "dark rim %s (podrim %d)",
            g_words.eyes, g_words.size, g_words.even ? "evened between the game's steps" : "as it comes", g_words.even, g_words.rim ? "as the game draws it" : "left out",
            g_words.rim);
}

// (VR SETTINGS' choice before weapon.txt's word.)
bool WordOn() {
    const int picked = fullcamshare::g_picked.load(std::memory_order_relaxed);
    return picked < 0 ? g_words.on != 0 : picked != 0;
}

void Frame(bool seat, bool drone, bool perEye) {
    const bool on = seat && perEye && WordOn();
    const double now = Seconds();
    if (on != g_on.load(std::memory_order_relaxed) || (on && drone != g_drone)) {
        if (on) {
            g_drone = drone;
            g_droneSeat.store(drone, std::memory_order_relaxed);
            NewSitting();
            g_since = g_saidAt = now;
            Log("Full camera: the player looks through %s: the world all round him at life size, both eyes, the head free, the right stick the camera's; the left trigger %s "
                "(weapon.txt podfull 0: the flat screen)",
                drone ? "the drone" : "the targeting pod",
                drone ? "puts its view over the whole view and back" : "puts its 24 degrees over the whole view, then its 5, then life size again");
        } else {
            Log("Full camera: %s left, %.1f s in it", g_drone ? "the drone" : "the targeting pod", now - g_since);
            NewSitting();
        }
        g_on.store(on, std::memory_order_release);
    }
    postpin::SetRim(on && !g_words.rim);
    if (!on)
        return;
    if (now - g_saidAt < 1.0)
        return;
    const double over = now - g_saidAt;
    g_saidAt = now;
    Second s;
    {
        std::lock_guard lock(g_secondLock);
        s = g_second;
        g_second = Second{};
    }
    if (g_drone && now - g_askedAt > 0.25)
        g_asked = 0.0f;
    char aim[96] = "";
    if (s.aimKnown)
        std::snprintf(aim, sizeof(aim), "it looks yaw %.1f pitch %.1f in the jet | ", s.aim[0], s.aim[1]);
    char base[96] = "";
    if (s.base >= 0)
        std::snprintf(base, sizeof(base), ", the jet itself new in %d", s.base);
    char pad[96] = "";
    if (!g_drone && g_words.pace && (g_padNow[0] != 0.0f || g_padNow[1] != 0.0f))
        std::snprintf(pad, sizeof(pad), ", the pad's %+.4f %+.4f, learnt %+.4f %+.4f", g_padNow[0], g_padNow[1], g_pace.learnt[0], g_pace.learnt[1]);
    Log("Full camera: %s, the game's camera at %.1f degrees, %.1f times life size | %sturned %.2f degrees a second%s (%+.2f right, %+.2f up) in %d steps (asked %.2f%s), every %.0f ms, %s, the picture %.3f "
        "degrees behind at most | %d builds%s, %d with the mod's own rows, %d not this camera | its symbols drawn %d left %d right%s%s, the boxes laid in %d frames, not in %d",
        StepName(g_zoom.step), g_gameFov.load(std::memory_order_relaxed) / kDeg, g_magnify.load(std::memory_order_relaxed), aim, s.turned / kDeg / over, s.base >= 0 ? " in the jet" : "", s.right / kDeg / over, s.up / kDeg / over, s.steps, g_asked, pad,
        s.gap * 1000.0f, s.evened ? "evened between them" : "shown as it is", s.lag / kDeg, s.builds, base, s.left, s.refused, s.drawn[0], s.drawn[1], s.why ? ", last not: " : "", s.why ? s.why : "", s.layers, s.noLayer);
}

bool Head(float* q) {
    if (!On()) {
        g_middle.have = false;
        return false;
    }
    const bool enlarged = g_step.load(std::memory_order_relaxed) != 0;
    const Quat head = Unit({q[0], q[1], q[2], q[3]});
    static double s_at = 0.0;
    const double now = Seconds();
    const Quat at = MiddleStep(g_middle, head, enlarged, static_cast<float>(std::min(0.1, now - s_at)));
    s_at = now;
    if (!enlarged)
        return false;
    q[0] = at.x, q[1] = at.y, q[2] = at.z, q[3] = at.w;
    return true;
}

void TurnPose(const float* head, const float* middle, float* eye) {
    const Quat q = Unit(Mul(Mul({middle[0], middle[1], middle[2], middle[3]}, Back(Unit({head[0], head[1], head[2], head[3]}))), {eye[0], eye[1], eye[2], eye[3]}));
    eye[0] = q.x, eye[1] = q.y, eye[2] = q.z, eye[3] = q.w;
}

bool Build(const float* gameRows, int cameraKind, bool rowsLeft, float gameFov, jetseat::Frame& frame) {
    g_made.on = false;
    if (!On() || !gameRows)
        return false;
    const double now = Seconds();
    if (const unsigned sitting = g_sitting.load(std::memory_order_acquire); sitting != g_evenedSitting) {
        g_evenedSitting = sitting;
        g_evened = Even{};
        g_haveJet = g_haveSwung = false;
        g_rate = 0.0f;
    }
    // The camera's angle tells it: 24 and 5 degrees the pod's, 35 and 15 the drone's; the seat's other cameras and a scene's are 45 and more. (The mod's own
    // numbers left in it, rowsLeft, tell nothing: what was last known holds.)
    constexpr float kWidest = 42.0f * kDeg;
    if (!rowsLeft && gameFov > 0.02f && gameFov < 3.0f)
        g_gameFov.store(gameFov, std::memory_order_relaxed);
    const float fov = g_gameFov.load(std::memory_order_relaxed);
    float head[4];
    const int hand = jetseat::HandOf(gameRows);
    float raw9[9] = {gameRows[0] * hand, gameRows[1] * hand, gameRows[2] * hand, gameRows[4], gameRows[5], gameRows[6], gameRows[8], gameRows[9], gameRows[10]};
    const bool camera = cameraKind != viewturn::kNone && fov > 0.02f && fov < kWidest && camera::FrameHead(head);
    if (!camera) {
        g_evened.have = g_haveSwung = false;
        g_trueFov.store(0.0f, std::memory_order_relaxed);
        fullcamshare::g_times.store(1.0f, std::memory_order_relaxed);
        std::lock_guard lock(g_secondLock);
        ++g_second.refused;
        return false;
    }
    const Quat reading = OfRows(raw9);
    // The pod hangs in the jet, which turns with every build: its own turn in there is what may come by steps. Its frame not read this build: the last one with
    // a camera not read either, else the world's from here on.
    bool jetNew = false, inJet = false;
    if (!g_droneSeat.load(std::memory_order_relaxed)) {
        jetseat::Frame f;
        if (rowsLeft && !g_haveJet && g_evened.have) {
            // (Begun by the world: into the jet's frame only with a reading to begin there with.)
        } else if (mountseat::PodFrame(gameRows, f)) {
            const float jet9[9] = {f.right[0] * hand, f.right[1] * hand, f.right[2] * hand, f.up[0], f.up[1], f.up[2], f.back[0], f.back[1], f.back[2]};
            const Quat jet = OfRows(jet9);
            jetNew = g_haveJet && Angle(g_jet, jet) > kSame;
            if (!g_haveJet)
                g_evened = Even{};
            g_jet = jet;
            g_haveJet = inJet = true;
        } else if (g_haveJet) {
            inJet = rowsLeft;
            if (!inJet)
                g_haveJet = false, g_evened = Even{};
        }
    }
    const bool had = g_evened.have;
    const Quat before = g_evened.to;
    Quat shown = EvenOn(g_evened, inJet ? &g_jet : nullptr, rowsLeft ? nullptr : &reading, now);
    if (!g_evened.have)
        return false;  // (no reading of its own yet)
    const Quat taken = inJet ? Unit(Mul(g_jet, g_evened.to)) : g_evened.to;  // (the game's camera as last read, where the jet stands now)
    if (!g_even.load(std::memory_order_relaxed))
        shown = taken;
    Made m;
    m.on = true;
    m.magnify = Magnify(static_cast<Step>(g_step.load(std::memory_order_relaxed)), camera::WantedFov(), fov);
    m.eyeShare = g_eyes.load(std::memory_order_relaxed) / m.magnify;
    ToRows(shown, m.shown9);
    ToRows(taken, m.game9);
    for (int i = 0; i < 3; ++i)
        m.shown9[i] *= hand, m.game9[i] *= hand;
    jetseat::Frame game;
    for (int i = 0; i < 3; ++i)
        game.right[i] = m.shown9[i], game.up[i] = m.shown9[3 + i], game.back[i] = m.shown9[6 + i];
    frame = game;
    for (int i = 0; i < 3; ++i)
        frame.place[i] = gameRows[12 + i];
    FrameFor(game, Unit({head[0], head[1], head[2], head[3]}), m.magnify, frame);
    g_made = m;
    g_magnify.store(m.magnify, std::memory_order_relaxed);
    fullcamshare::g_times.store(m.magnify, std::memory_order_relaxed);
    if (const float dt = static_cast<float>(now - g_swungAt); g_haveSwung && dt > 1e-4f && dt < 0.5f)
        g_rate += (1.0f - std::exp(-dt / 0.1f)) * (Angle(g_swungFrom, shown) / dt - g_rate);
    g_swungFrom = shown, g_swungAt = now, g_haveSwung = true;
    fullcamshare::g_swing.store(SwingOf(g_rate, m.magnify), std::memory_order_relaxed);
    float aim[5] = {};
    const bool known = !rowsLeft && !g_droneSeat.load(std::memory_order_relaxed) && mountseat::PodCamera(gameRows, aim);
    std::lock_guard lock(g_secondLock);
    Second& s = g_second;
    ++s.builds;
    s.left += rowsLeft;
    if (inJet)
        s.base = std::max(0, s.base) + jetNew;
    s.evened = g_evened.steps && g_even.load(std::memory_order_relaxed);
    if (had && !rowsLeft)
        if (const float step = Angle(before, g_evened.to); step > kSame && step < kCut) {
            ++s.steps, s.turned += step;
            const Quat by = Mul(Back(before), g_evened.to);
            s.right -= 2.0f * (by.w < 0 ? -by.y : by.y), s.up += 2.0f * (by.w < 0 ? -by.x : by.x);
        }
    if (inJet && !rowsLeft) {  // (for the stick: podpace.h)
        if (had)
            if (const float step = Angle(before, g_evened.to); step < kCut) {
                const Quat by = Mul(Back(before), g_evened.to);
                g_turnRight.store(g_turnRight.load(std::memory_order_relaxed) - 2.0f * (by.w < 0 ? -by.y : by.y) / kDeg, std::memory_order_relaxed);
                g_turnUp.store(g_turnUp.load(std::memory_order_relaxed) + 2.0f * (by.w < 0 ? -by.x : by.x) / kDeg, std::memory_order_relaxed);
            }
        g_turnAt.store(now, std::memory_order_release);
    }
    s.lag = std::max(s.lag, Angle(shown, taken));
    s.gap = g_evened.gap;
    if (known) {
        std::memcpy(s.aim, aim, sizeof(aim));
        s.aimKnown = true;
    }
    return true;
}

float EyeShare() { return g_made.eyeShare; }

void WriteFov(float* fovPair, float eyeFov) {
    if (!(eyeFov > 0.2f))
        return;
    fovPair[0] = fovPair[1] = DrawnFov(eyeFov, g_made.magnify);
    g_trueFov.store(fovPair[0], std::memory_order_relaxed);
}

void NoteEyes(const float* gameEye, const float* left, const float* right) {
    jethud::Build b;
    for (int i = 0; i < 3; ++i) {
        b.eye[0][i] = left[12 + i], b.eye[1][i] = right[12 + i];
        b.game[i] = gameEye[i];
    }
    b.at = GetTickCount64();
    AcquireSRWLockExclusive(&g_buildLock);
    g_ring.Note(b);
    Kept& k = g_kept[g_ring.Serial() % jethud::Ring::kBuilds];
    k.serial = g_ring.Serial();
    k.made = g_made;
    k.fov = g_gameFov.load(std::memory_order_relaxed);
    ReleaseSRWLockExclusive(&g_buildLock);
}

float TrueFov(float told) {
    const float fov = On() ? g_trueFov.load(std::memory_order_relaxed) : 0.0f;
    return fov > 0.0f ? fov : told;
}

void Stick(float x, float y, short& sx, short& sy) {
    const bool in = GameView() == podscreen::Zoom::kIn;
    const float magnify = g_magnify.load(std::memory_order_relaxed), rest = jetseat::kLookRest;
    if (g_words.pace) {
        const double now = Seconds();
        if (const unsigned sitting = g_sitting.load(std::memory_order_relaxed); sitting != g_paceSitting) {
            g_paceSitting = sitting;
            g_turned = podpace::Turned{};
            for (int i = 0; i < 2; ++i)
                g_pace.smooth[i] = g_pace.still[i] = g_pace.way[i] = 0.0f;
        }
        if (const double at = g_turnAt.load(std::memory_order_acquire); at > 0.0)
            g_turned.Note(at, g_turnRight.load(std::memory_order_relaxed), g_turnUp.load(std::memory_order_relaxed));
        float asked[2], goes[2];
        g_asked = PaceAsked(x, y, rest, magnify, in, asked);
        const bool known = g_turned.Rate(now, goes);
        podpace::Step(g_pace, g_words.tune, asked, known ? goes : nullptr, in, static_cast<float>(std::min(0.1, now - g_paceAt)), g_padNow);
        g_paceAt = now;
        sx = static_cast<short>(g_padNow[0] * 32767.0f), sy = static_cast<short>(g_padNow[1] * 32767.0f);
        return;
    }
    fullcam::Stick(x, y, rest, magnify, in, sx, sy);
    const float length = std::sqrt(x * x + y * y);
    g_asked = magnify > 1.0f && length > rest ? RateFor((length - rest) / (1.0f - rest), magnify, in) : 0.0f;
}

bool ZoomDown(bool pull) {
    const Step was = g_zoom.step;
    const bool down = fullcam::ZoomStep(g_zoom, pull, GameView(), true, Seconds());
    if (g_zoom.step != was) {
        g_step.store(static_cast<int>(g_zoom.step), std::memory_order_relaxed);
        SayStep(was);
    }
    return down;
}

void Hold(bool pull) {
    if (!On() || g_drone)
        return;
    g_zoom.step = pull ? Step::kClose : Step::kLife;
    g_step.store(static_cast<int>(g_zoom.step), std::memory_order_relaxed);
}

void DroneTrigger(bool pull) {
    if (!On() || !g_drone)
        return;
    const Step was = g_zoom.step;
    fullcam::ZoomStep(g_zoom, pull, GameView(), false, Seconds());
    if (g_zoom.step != was) {
        g_step.store(static_cast<int>(g_zoom.step), std::memory_order_relaxed);
        SayStep(was);
    }
}

void DroneStick(float x, float y, short& sx, short& sy) {
    g_asked = kDroneFastest * fullcam::DroneStick(x, y, jetseat::kLookRest, sx, sy);
    g_askedAt = Seconds();
}

bool Draw(int which, ID3D11DeviceContext* ctx, UINT count, UINT start, const std::function<void()>& draw) {
    const int i = g_droneSeat.load(std::memory_order_relaxed) ? kDroneHud : kPodHud;
    const Hung& h = kHung[i];
    if (count != h.count || start != h.start)
        return false;
    ID3D11Buffer* vertices = nullptr;
    UINT stride = 0, offset = 0;
    ctx->IAGetVertexBuffers(0, 1, &vertices, &stride, &offset);
    if (vertices)
        vertices->Release();
    if (stride != h.stride)
        return false;
    ID3D11Resource* resource = nullptr;
    const uint8_t* view = skin::LatestViewConstants(resource);
    if (!view)
        return false;
    float eye[3];
    std::memcpy(eye, view + kEyeAt, sizeof(eye));
    jethud::Found found;
    Kept kept;
    AcquireSRWLockShared(&g_buildLock);
    const bool matched = g_ring.Match(eye, found);
    if (matched)
        kept = g_kept[found.build.serial % jethud::Ring::kBuilds];
    ReleaseSRWLockShared(&g_buildLock);
    if (!matched || kept.serial != found.build.serial || !kept.made.on || GetTickCount64() - found.build.at > 500)
        return false;  // (another view's: a shadow's, a depth pass's of its own)
    // Where it hangs, by its own draw's constants: before the game's camera, at one of the two distances (the game's symbols alone stand there: so a draw of 6
    // indices is told from every other quad).
    ID3D11Buffer* bound[8] = {};
    ctx->VSGetConstantBuffers(0, 8, bound);
    for (ID3D11Buffer* b : bound)
        if (b)
            b->Release();  // (told apart by their pointers alone: the context holds them)
    jethud::Placement place;
    float hung = 0.0f, nearest = -1.0f;
    for (ID3D11Buffer* b : bound) {
        unsigned int size = 0;
        uint32_t serial = 0;
        const uint8_t* block = b ? skin::LatestBlockOf(b, size, serial) : nullptr;
        if (!block)
            continue;
        for (const float far_ : {h.wide, h.close}) {
            float at[3], off = -1.0f;
            for (int a = 0; a < 3; ++a)
                at[a] = found.build.game[a] - kept.made.game9[6 + a] * far_;
            if (jethud::FindPlacement(reinterpret_cast<const float*>(block), static_cast<int>(size / 4), at, kHungOff + 0.05f * far_, place, off)) {
                hung = far_;
                break;
            }
            if (off >= 0.0f && (nearest < 0.0f || off < nearest))
                nearest = off;
        }
        if (hung > 0.0f)
            break;
    }
    if (!(hung > 0.0f)) {
        if (i == kDroneHud || (nearest >= 0.0f && nearest < 30.0f))
            Leave("it doesn't hang before the game's camera", nearest);
        return false;
    }
    float hung9[9];
    for (int a = 0; a < 3; ++a)
        hung9[3 + a] = place.up[a], hung9[6 + a] = -place.ahead[a];
    jetseat::Cross3(place.ahead, place.up, hung9);
    // (Both rights made the one way: were the game's rows left-handed the symbols would come out mirrored.)
    float shown9[9];
    std::memcpy(shown9, kept.made.shown9, sizeof(shown9));
    jetseat::Cross3(shown9 + 3, shown9 + 6, shown9);
    float camera[3];
    jethud::CameraOf(place, hung, camera);
    float move[16], relative[16];
    SymbolMove(hung9, shown9, camera, eye, SymbolShare(h, hung, kept.made.magnify) * g_size.load(std::memory_order_relaxed), move, relative);
    alignas(16) uint8_t moved[352];
    std::memcpy(moved, view, sizeof(moved));
    {
        const float* a = reinterpret_cast<const float*>(view + kTurnedAt);
        float* out = reinterpret_cast<float*>(moved + kTurnedAt);
        for (int r = 0; r < 4; ++r)
            for (int c = 0; c < 4; ++c)
                out[4 * r + c] = a[4 * r] * relative[c] + a[4 * r + 1] * relative[4 + c] + a[4 * r + 2] * relative[8 + c] + a[4 * r + 3] * relative[12 + c];
    }
    if (!effects::DrawMovedBy(which, ctx, move, 1 | 2, draw, resource, moved)) {
        Leave("its view constants not bound", found.off);
        return false;
    }
    {
        std::lock_guard lock(g_layerLock);
        const int e = found.eye;
        std::memcpy(g_layer.view[e], view + kViewAt, sizeof(g_layer.view[0]));
        std::memcpy(g_layer.projection[e], view + kProjectionAt, sizeof(g_layer.projection[0]));
        std::memcpy(g_layer.right, hung9, sizeof(g_layer.right));
        std::memcpy(g_layer.up, place.up, sizeof(g_layer.up));
        std::memcpy(g_layer.ahead, place.ahead, sizeof(g_layer.ahead));
        g_layer.fov = kept.fov;
        g_layer.eye[e] = true;
    }
    {
        std::lock_guard lock(g_secondLock);
        ++g_second.drawn[found.eye];
    }
    if (!g_saidDrawn.exchange(true)) {
        float off = 0.0f;
        for (int a = 0; a < 3; ++a)
            off = std::max(off, std::fabs(camera[a] - found.build.game[a]));
        Log("Full camera: %s (%u indices, %.2f m before the game's camera, which its own place puts %.3f m from the build's) drawn for both eyes on the picture's middle, "
            "always the same size (weapon.txt podhudsize %.2f)",
            h.name, count, hung, off, g_size.load(std::memory_order_relaxed));
    }
    return true;
}

bool LayerReady() {
    std::lock_guard lock(g_layerLock);
    return g_layer.eye[0] && g_layer.eye[1];
}

bool TakeLayer(jethud::Layer& out) {
    std::lock_guard lock(g_layerLock);
    bool ready = g_layer.eye[0] && g_layer.eye[1] && g_layer.fov > 0.02f;
    g_layer.eye[0] = g_layer.eye[1] = false;
    // The boxes stand where the game's own camera saw their targets, so by that camera (never the evened one) and its own angle.
    for (int e = 0; ready && e < 2; ++e)
        ready = jethud::LayerFor(g_layer.view[e], g_layer.projection[e], g_layer.right, g_layer.up, g_layer.ahead, TanHalf(g_layer.fov), jethud::kLayerWide, out.to[e]);
    std::lock_guard second(g_secondLock);
    ++(ready ? g_second.layers : g_second.noLayer);
    return ready;
}

}  // namespace fullcamrun
