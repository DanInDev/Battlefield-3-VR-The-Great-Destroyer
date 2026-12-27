#include "podrun.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "crewrun.h"
#include "fullcamrun.h"
#include "jetseat.h"
#include "log.h"
#include "mountseat.h"
#include "overlay.h"
#include "podhalf.h"
#include "streamview.h"
#include "togetherpolicy.h"
#include "viewturn.h"
#include "weaponwords.h"

namespace {

using podscreen::Event;
using podscreen::Zoom;

// The words: taken a line at a time by the reader, in force once the file is read. All on the render thread (skin.cpp's reader runs in Present).
podscreen::Words g_reading, g_words;
std::atomic<bool> g_wordOn{true};

podscreen::State g_state;
podscreen::Out g_now;
int g_badHandovers = 0;
int g_handed = 0;  // pictures the headset had on the screen this time
bool g_placed = false;
podscreen::Pose g_pose;
podscreen::ZoomKey g_zoomKey;

// The view builder's (OnBuild), read by the render thread.
std::atomic<int> g_builtViews{0};
std::atomic<uint32_t> g_builds{0};
std::atomic<float> g_fov{0.0f};                          // the pod's own, radians; 0 not in the seat
std::atomic<bool> g_aimKnown{false};                     // the pod's camera in the jet's frame:
std::atomic<float> g_aim[5] = {};                        // yaw and pitch (degrees), its place right, up, forward (metres)
std::atomic<bool> g_oneView{false};                      // g_now.one for that thread

double Seconds() {
    static LARGE_INTEGER s_frequency{};
    if (!s_frequency.QuadPart)
        QueryPerformanceFrequency(&s_frequency);
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return static_cast<double>(now.QuadPart) / static_cast<double>(s_frequency.QuadPart);
}

const char* ZoomName(Zoom z) { return z == Zoom::kIn ? "zoomed in" : z == Zoom::kOut ? "zoomed out" : "its zoom not known"; }

// Thunder Run's drone is on the same screen (crewrun.h).
bool PodSeat() { return mountseat::Jet() == jetseat::Kind::kPod || crewrun::Drone(); }

void Say(const podscreen::Out& out, double now, int pixelsWide, int pixelsHigh) {
    static double s_askedAt = 0.0;
    static bool s_drone = false;
    switch (out.event) {
        case Event::kAskedOne:
            s_askedAt = now;
            s_drone = crewrun::Drone();
            Log("Pod: the player %s: one view asked of the game in place of the two eyes, the window's size as it is; the headset keeps the "
                "eyes' last picture till the first frame of it (weapon.txt podscreen 0: the %s's picture as before)",
                s_drone ? "looks through the drone" : "sits in the pod seat", s_drone ? "drone" : "pod");
            break;
        case Event::kScreenUp: {
            char line[512];
            podscreen::StartLine(line, sizeof(line), g_words, pixelsWide, pixelsHigh);
            Log("%s; %.0f ms after it was asked for (the game's last build: %d view%s)", line, (now - s_askedAt) * 1000.0, g_builtViews.load(),
                g_builtViews.load() == 1 ? "" : "s");
            break;
        }
        case Event::kAskedTwo:
            s_askedAt = now;
            Log("Pod: %s: the two eyes asked of the game again",
                s_drone && g_state.why == podscreen::Why::kLeftSeat ? "the player left the drone's seat" : podscreen::WhyName(g_state.why));
            break;
        case Event::kEyesBack:
            Log("Pod: the two eyes are back %.0f ms after they were asked for (the game's last build: %d views, %d pictures in the frame); the screen was up "
                "%.1f s, the headset had %d pictures on it",
                (now - s_askedAt) * 1000.0, g_builtViews.load(), overlay::LastFramePictures(), now - g_state.upAt, g_handed);
            break;
        case Event::kRefused:
            s_askedAt = now;
            Log("Pod: no screen for this sitting: %s (its last build: %d views); the pod's picture as before the screen till the seat is left",
                podscreen::WhyName(g_state.why), g_builtViews.load());
            break;
        case Event::kDropped:
            Log("Pod: the screen is gone with the per-eye view (F8, or the picture's mode changed)");
            break;
        default:
            break;
    }
}

}  // namespace

namespace podrun {

bool Word(const char* line) {
    if (fullcamrun::Word(line))  // ("podfull" and its like: the camera all round the player)
        return true;
    if (const char* at = weaponwords::WordAt(line, "podscreen")) {
        float on = 1.0f, distance = 0.0f, width = 0.0f, tilt = 0.0f;
        const int n = sscanf_s(at + 9, "%f %f %f %f", &on, &distance, &width, &tilt);
        podscreen::SetScreen(g_reading, n, on, distance, width, tilt);
        return true;
    }
    if (const char* at = weaponwords::WordAt(line, "podzoom")) {
        g_reading.zoomHold = weaponwords::WordAt(at + 7, "hold") != nullptr;
        return true;
    }
    if (const char* at = weaponwords::WordAt(line, "podstick")) {
        g_reading.ownStick = std::atoi(at + 8) != 0;
        return true;
    }
    if (const char* at = weaponwords::WordAt(line, "podscale")) {
        g_reading.scale = std::atoi(at + 8) >= 2 ? 2 : 1;
        return true;
    }
    return false;
}

void WordsRead() {
    fullcamrun::WordsRead();
    const podscreen::Words was = g_words;
    g_words = g_reading;
    g_reading = podscreen::Words{};
    g_wordOn.store(g_words.screen != 0, std::memory_order_relaxed);
    if (was.screen != g_words.screen)
        Log("Pod: the jet's targeting pod %s", g_words.screen == 0 ? "as before it had a screen (weapon.txt podscreen 0): its camera the whole view"
                                               : g_words.screen == 2
                                                   ? "on the screen in the room (weapon.txt podscreen 2 asked: the cockpit's display isn't built, so as 1)"
                                                   : "on a screen in the room (weapon.txt podscreen 1, the default)");
    if (g_words.screen && (was.distance != g_words.distance || was.width != g_words.width || was.tilt != g_words.tilt)) {
        g_placed = false;  // (placed again by the new numbers at the next frame the headset asks for)
        Log("Pod: its screen %.2f m away, %.2f m wide, its middle %.0f degrees below eye level: %.1f degrees wide (weapon.txt podscreen)", g_words.distance,
            g_words.width, g_words.tilt, podscreen::Degrees(g_words.width, g_words.distance));
    }
    if (was.zoomHold != g_words.zoomHold)
        Log("Pod: its zoom %s", g_words.zoomHold ? "held with the left trigger (weapon.txt podzoom hold)"
                                                 : "changed by each pull of the left trigger, as the game does it (podzoom toggle, the default)");
    if (was.ownStick != g_words.ownStick)
        Log("Pod: its right stick %s", g_words.ownStick ? "by its own map, turning evenly with the push (weapon.txt podstick 1, the default)"
                                                        : "by the back seat's map (weapon.txt podstick 0)");
    if (was.scale != g_words.scale)
        Log("Pod: its one view drawn at %s", g_words.scale == 2 ? "half the window's width and height, put onto the window twice as large (weapon.txt podscale 2, a test)"
                                                               : "the whole window's size (weapon.txt podscale 1, the default)");
}

bool WordOn() { return g_wordOn.load(std::memory_order_relaxed); }

void Step(bool perEye, bool session, bool soldier, int pixelsWide, int pixelsHigh) {
    if (!togetherpolicy::On(togetherpolicy::Feature::kCampaignSeats))  // (the campaign's alone: docs/UPSTREAM-SYNC.md)
        return;
    fullcamrun::Frame(PodSeat(), crewrun::Drone(), perEye);
    const bool full = fullcamrun::On(), pod = PodSeat() && !full;  // (all round the player, weapon.txt podfull: no screen, two views as ever)
    if (!pod) {
        if (!full) {
            g_zoomKey = podscreen::ZoomKey{};
            g_fov.store(0.0f, std::memory_order_relaxed);
        }
        if (!g_state.one && !g_state.settling && !g_state.screen && !g_state.refused)
            return;  // (every frame anywhere else)
    }
    podscreen::In in;
    in.wordOn = g_words.screen != 0;
    in.podSeat = pod;
    in.perEye = perEye;
    in.session = session;
    in.soldier = soldier;
    in.builtViews = g_builtViews.load(std::memory_order_acquire);
    in.builds = g_builds.load(std::memory_order_acquire);
    in.eyePictures = overlay::LastFramePictures();
    in.badHandovers = g_badHandovers;
    in.now = Seconds();
    g_now = podscreen::Step(g_state, in);
    g_oneView.store(g_now.one, std::memory_order_relaxed);
    podhalf::Want(g_now.one && g_words.scale == 2);
    if (g_now.event == Event::kAskedOne) {
        g_placed = false;
        g_badHandovers = g_handed = 0;
    }
    if (g_now.event != Event::kNone)
        Say(g_now, in.now, pixelsWide, pixelsHigh);
    if (g_now.event == Event::kEyesBack || g_now.event == Event::kDropped)
        streamview::FilmOver();  // (the window's copy of the picture let go of)
    // Once a second in the seat: the pod's own camera and what the headset had.
    static double s_saidAt = 0.0;
    static int s_handedWas = 0;
    if (pod && in.now - s_saidAt >= 1.0) {
        s_saidAt = in.now;
        const float fov = g_fov.load(std::memory_order_relaxed);
        const bool drone = crewrun::Drone();
        char aim[160] = "its camera in the jet not read";
        if (drone)
            std::snprintf(aim, sizeof(aim), "it flies by itself");
        else if (g_aimKnown.load(std::memory_order_relaxed))
            std::snprintf(aim, sizeof(aim), "it looks yaw %.1f pitch %.1f in the jet, from right %.2f up %.2f forward %.2f",
                          g_aim[0].load(std::memory_order_relaxed), g_aim[1].load(std::memory_order_relaxed), g_aim[2].load(std::memory_order_relaxed),
                          g_aim[3].load(std::memory_order_relaxed), g_aim[4].load(std::memory_order_relaxed));
        const char* off = g_state.refused                          ? podscreen::WhyName(g_state.why)
                          : g_now.end != podscreen::Why::kNone ? podscreen::WhyName(g_now.end)
                                                               : nullptr;
        Log("Pod: %s (%.1f degrees) | %s | the game draws %d view%s | the headset has %s, %d new pictures on it%s%s", drone ? "the drone's camera" : ZoomName(podscreen::ZoomOf(fov)),
            fov * 57.29578f, aim, in.builtViews, in.builtViews == 1 ? "" : "s", g_state.screen ? "the screen" : "the eyes", std::max(0, g_handed - s_handedWas),
            off ? " | no screen: " : "", off ? off : "");
        s_handedWas = g_handed;
    }
}

podscreen::Show Show() { return g_now.show; }
bool OneView() { return g_now.one; }

void OnBuild(unsigned views, const float* mainCamera, float fov) {
    g_builtViews.store(static_cast<int>(views), std::memory_order_relaxed);
    g_builds.fetch_add(1, std::memory_order_release);
    if (!views || !mainCamera || !PodSeat())
        return;
    g_fov.store(fov, std::memory_order_relaxed);
    // (With one view the eyes aren't made, so what they note of the jet each build is noted here: the seat's line, weapon.txt jetlog.)
    if (views == 1 && g_oneView.load(std::memory_order_relaxed)) {
        jetseat::Frame frame;
        float move[3];
        mountseat::JetBuild(mainCamera, static_cast<int>(viewturn::Classify(mainCamera, true)), false, fov, frame, move);
        float aim[5] = {};
        const bool known = mountseat::PodCamera(mainCamera, aim);
        for (int i = 0; known && i < 5; ++i)
            g_aim[i].store(aim[i], std::memory_order_relaxed);
        g_aimKnown.store(known, std::memory_order_relaxed);
    }
}

bool Place(const float* eyes, podscreen::Pose& pose, float& width) {
    if (!g_placed && eyes && std::isfinite(eyes[0]) && std::isfinite(eyes[1]) && std::isfinite(eyes[2])) {
        g_pose = podscreen::ScreenPose(eyes, g_words.distance, g_words.tilt);
        g_placed = true;
        Log("Pod: its screen placed straight ahead in the room, its middle at (%.2f, %.2f, %.2f) from the eyes at (%.2f, %.2f, %.2f); a recenter places it again",
            g_pose.position[0], g_pose.position[1], g_pose.position[2], eyes[0], eyes[1], eyes[2]);
    }
    if (!g_placed)
        return false;
    pose = g_pose;
    width = g_words.width;
    return true;
}

void RoomMoved() { g_placed = false; }

void NoteHanded(bool taken) {
    g_badHandovers = taken ? 0 : g_badHandovers + 1;
    g_handed += taken;
}

bool Stick(float x, float y, short& sx, short& sy) {
    if (!g_words.ownStick)
        return false;
    if (fullcamrun::On()) {
        fullcamrun::Stick(x, y, sx, sy);
        return true;
    }
    podscreen::Stick(x, y, jetseat::kLookRest, podscreen::ZoomOf(g_fov.load(std::memory_order_relaxed)) == Zoom::kIn, sx, sy);
    return true;
}

bool ZoomDown(bool pull) {
    if (fullcamrun::On() && !g_words.zoomHold)
        return fullcamrun::ZoomDown(pull);
    fullcamrun::Hold(pull);  // (podzoom hold: the close view while the trigger is held)
    return podscreen::ZoomStep(g_zoomKey, g_words.zoomHold, pull, podscreen::ZoomOf(g_fov.load(std::memory_order_relaxed)), Seconds());
}

}  // namespace podrun