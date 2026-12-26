#pragma once
// Going Hunting's jet (Levels/SP_Jet/SP_Jet): the F/A-18F's back seat, where the player rides the whole mission. The owner: "it's basically a rails on
// experience in the co-pilot seat of a jet ... the entirety of the mission is shooting lock on missiles and flares", and "Right trigger needs to be the
// shoot button". Every control below works on Quest controllers (no D-pad, no View button); A never jumps; the button reloads aren't touched.
//
// What the game's run of 2026-12-18 measured (build\logs\bf3vr_1218_1006_jet_study.log):
//   the seat (seatread.h): the player's +0x3D0 (attached) and +0x3D8 (controlled) both the jet, a ClientVehicleEntity, +0x3D4 entry 1; its mesh
//     "vehicles/f18_sp03/f16_sp_ride_Mesh", its NameSid "f16". Entry 1 is the back seat (the navigator's). The level moves the player to seat index 2
//     for the bombing run (the targeting pod: FLOW.txt:53, MoveCharacter SeatIndex 2) and back to 1 after it; what +0x3D4 and +0x3D8 read there isn't
//     measured (the pod seat is told by entry 2 of the same mesh whoever he controls).
//   the jet's transform: the controlled entity's +0x1C, indexed when bit 0x40000 of its +8 is set (as pickparts.cpp's RawTransform: the byte at +6, then
//     +0x10 + 0x50 a step); floats 0-2 its right, 4-6 its up, 8-10 its forward (the nose), 12-14 its place (y up). Unit and square; 77 m/s at about
//     1000 m, changing once a rendered frame. The game's camera rigid in it: right 0.00, up 1.445 m, forward about 1.5 m.
//   the look: a gimbal on the mouse, yaw on its X (EIARoll) within 160 degrees each way, pitch on its Y (EIAPitch) from -75 to 0, to +35 within 130
//     degrees of the nose; the camera's AverageFilterFrames 10. The mouse's counts set the gimbal's angle (a 300-count nudge swung the camera about
//     140 degrees within about 0.2 s, then it held), as on Uprising's Humvee (mountgun.h's angle steering, 0.1083 degrees a count there).
//   the keys (the game's PC map, VeniceGunnerInputConcepts): left mouse fires (EIAFire), right mouse zooms (EIAZoom: the pod's 24 degrees to 5), X the
//     flares (FireCountermeasure), C the pod's camera (EIAToggleCamera: infrared), 1, 2, 3 the weapons, E the prompts. The pad's map has the weapons on
//     the D-pad, which Quest controllers haven't got.
//
// The two seats (Kind): the back seat (entry 1 while the player controls the jet) and the pod seat (entry 2). In both (Quiet): the look's writes and its
// search, mouse aim, the stick's turn, walking, the stance, the jump, the crouch and sprint keys, the picks and the weapon keys of the soldier, X's
// reload, the zoom, the free hands and all they work (holsters, grenades by hand, the knife, magazines): everything but the fire, the use button, the
// recenter and the grips' quick-time presses. weapon.txt "jetseat 0" turns all of it off (today's behaviour: an ordinary vehicle seat).
//
// The back seat's picture (EyeRows, HeadOffset): the jet's own frame turned by the head, the eye at the game's camera with the head's place in the room
// turned into the jet's frame; never levelled to the horizon, so the cockpit stays round the head as the jet banks (before, the picture was made level
// and the cockpit swung round the head). Its look (TargetStep, SteerStep): the game's camera turned to where the head looks in the jet, through the
// mouse by angle, the degrees a count learned (weapon.txt "jethead 1", the default); "jethead 0" the right stick turns it through the pad's right stick.
// The pod seat: the right stick aims the pod through the pad's right stick; its picture as before.
// The buttons (RouteButtons): the right trigger fires (both seats); the left trigger the flares in the back seat (X, once a pull), the zoom in the pod
// seat (right mouse, held); the left stick flicked left, right or down the weapons 1, 2, 3 (FlickStep); its click the pod's camera (C).
//
// The look's second build (the first's run in the headset, 2026-12-18 12:07-12:29, build\logs\bf3vr_1218_jetv1.log): on the deck the head was followed
// within a second; in flight the gimbal read from the game's camera overshot and wandered with the head still, the degrees a count learned jumped and the
// pitch's way flipped. The game's camera is smoothed (AverageFilterFrames 10): in a turn it lags the jet, so its rows read against the jet's a gimbal
// biased by the lag. Now (the look's reading in flight, LookStep): a reading corrects the steering only when trusted (the player's own camera, no scripted
// picture, the jet calm); everything else still sends the counts for the head's moves, fed forward from the command; the camera's reading can be
// de-biased by a model of its filter (weapon.txt "jetmeasure 1", the default) or taken from the weapon camera ("jetmeasure 2"); a still deck's rows left
// by the mod hold the last reading. And the game's weapon camera (where it aims and fires) is never turned in a jet seat (WeaponCameraTurned).
// From the owner's flight (12:46-13:05, build\logs\bf3vr_1218_jetv1_pilot.log): the eye at a fixed point of the seat (SeatEyeMove), not the game
// camera's place, which sways in the jet ("jitter up and down all the time"); the look started afresh on a new jet, a checkpoint's load or the seat
// left (SeatKey); the game's limits never teach (on the deck the pitch's range narrows to about nothing beyond a yaw of about 118: SteerStep's stops,
// kPitchFreeYaw); the death's camera (it leaves the jet about 3 s before each checkpoint's load) neither read nor steered by (AtSeat; with the jet
// tumbling, not trusted; the game deaf to the mouse then, no answer: a stop, nothing learned); every axis's counts within an allowance.
//
// The look's third build is src/jetsteer.h (weapon.txt "jetsteer 2", the default since the flight of 2026-12-21): the camera isn't an average of ten
// builds but hangs from a base that trails the jet by about a third of a second, and the pitch's limits are the other way up (75 up, 35 down). The rule
// here (LookStep, SteerStep, TargetStep's limits) flies only with "jetsteer 1"; the rest of this file (the seats, the picture, the eye's place, the death's
// camera told by AtSeat, the rows left on a still deck, the buttons) is for both, and that flight found nothing wrong with it.
//
// Header only, no game and no Windows: tools/jetseattest.cpp tests every rule here, the steering against a simulated gimbal with the game's 10-frame
// camera filter and a simulated jet turning; src/mountseat.cpp, views.cpp, camera.cpp and input.cpp run them.

#include <cmath>
#include <cstdint>
#include <limits>

#include "mountgun.h"

namespace jetseat {

constexpr float kPi = 3.14159265358979f;
constexpr float kDeg = kPi / 180.0f;

// ------------------------------------------------------------------ the seats ------------------------------------------------------------------

enum class Kind : int { kNone = 0, kBack = 1, kPod = 2 };
inline const char* KindName(Kind k) {
    return k == Kind::kBack ? "the jet's back seat" : k == Kind::kPod ? "the jet's pod seat" : "no jet seat";
}

constexpr char kMesh[] = "vehicles/f18_sp03/f16_sp_ride_Mesh";  // the jet's mesh as the reader names it (2026-12-18)
constexpr int kBackEntry = 1;                                    // the navigator's seat (+0x3D4, 2026-12-18)
constexpr int kPodEntry = 2;                                     // the targeting pod's (FLOW.txt:53, MoveCharacter SeatIndex 2: not run yet)

inline bool SameName(const char* a, const char* b) {
    if (!a || !b)
        return false;
    for (; *a && *b; ++a, ++b)
        if (*a != *b)
            return false;
    return *a == *b;
}

// This frame's read (mountgun::SeatRead, the reader's as src/mountseat.cpp fills it) told as a jet seat: the back seat entry 1 of the jet's mesh while the
// player controls the jet (his +0x3D8 the vehicle, as measured); the pod seat entry 2 of the same mesh whoever he controls (not measured there). on:
// weapon.txt "jetseat" (1, the default; 0: never, today's ordinary seat).
inline Kind Tell(const mountgun::SeatRead& r, bool on) {
    if (!on || !r.known || !r.vehicle || !SameName(r.name, kMesh))
        return Kind::kNone;
    if (r.entry == kBackEntry && r.controls)
        return Kind::kBack;
    if (r.entry == kPodEntry)
        return Kind::kPod;
    return Kind::kNone;
}

// Whether a frame's read tells the jet's seats at all: the reader borne out this frame (SeatRead::known) and, in a vehicle's seat, its entry and its name
// read. The reader calls a vehicle's seat read whatever of its entry, its data and its name it missed (seatread::Read: Miss::kEntry, kData, kName), and
// Tell can't tell such a frame from another vehicle's seat: one frame's name missed in the jet had dropped the seat at once (the picture for a frame, the
// look's steering started again, the right trigger let go mid-burst till it's pulled again, the walk's mappings and the seat's lines for a frame: the
// review of the jet's first build, 2026-12-18; none missed in the study's 25 minutes). Such a frame is held as a read missed (HoldStep).
inline bool Known(const mountgun::SeatRead& r) { return r.known && (!r.vehicle || (r.name != nullptr && r.entry >= 0)); }

// A read missed for a moment (the reader not borne out this frame, or a vehicle's seat with its entry or name missed: Known false) changes nothing for
// kHoldSeconds, as mountgun::SeatStep holds a gun's seat; after that, no jet seat.
constexpr double kHoldSeconds = 0.25;
struct Hold {
    Kind kind = Kind::kNone;
    bool missing = false;
    double missedAt = 0.0;  // the first read missed in a row
};
inline Kind HoldStep(Hold& h, Kind told, bool known, double now) {
    if (known) {
        h.kind = told;
        h.missing = false;
        return h.kind;
    }
    if (!h.missing) {
        h.missing = true;
        h.missedAt = now;
    }
    if (!(now - h.missedAt < kHoldSeconds))
        h.kind = Kind::kNone;
    return h.kind;
}

// The quiet list in a jet seat (mountgun::What, the one table the gates read): everything but the fire, the use button, the recenter and the grips'
// quick-time presses (the level's "PRESS [E]" prompts, its look-at checks, the take-off: a scripted moment's presses stay the grips', as in play).
inline bool Quiet(Kind k, mountgun::What w) {
    if (k == Kind::kNone)
        return false;
    return w != mountgun::kFire && w != mountgun::kUse && w != mountgun::kRecenter && w != mountgun::kQuickTimeGrips;
}
// The seat's whole quiet list as src/mountseat.cpp answers it: a gun's (mountgun::Quiet) or a jet's.
inline bool SeatQuiet(mountgun::State s, Kind k, mountgun::What w) { return mountgun::Quiet(s, w) || Quiet(k, w); }
// mountseat::InVehicle: the plain fixes' seats (weapon.txt seatfix: mountgun::FixSeat) or a jet seat.
inline bool InVehicle(bool fixes, Kind k) { return fixes || k != Kind::kNone; }

// ------------------------------------------------------------------ the jet's frame ------------------------------------------------------------------

// The jet's frame as the game camera's rows have it: right, up and back (the view's way is -back), its place. The jet's own transform has its forward
// (the nose) where a camera has its back the other way round.
struct Frame {
    float right[3] = {1, 0, 0}, up[3] = {0, 1, 0}, back[3] = {0, 0, 1};
    float place[3] = {};
    float rightDot = 0.0f;  // the transform's own right row against the right made here (+1: the viewer's right; -1: his left)
};
enum class FrameWhy : int { kOk = 0, kUnread, kNotFinite, kNotUnit, kNotSquare, kFar };
inline const char* FrameWhyName(FrameWhy w) {
    switch (w) {
    case FrameWhy::kOk: return "read";
    case FrameWhy::kUnread: return "not read (its memory)";
    case FrameWhy::kNotFinite: return "not finite";
    case FrameWhy::kNotUnit: return "its axes not unit length";
    case FrameWhy::kNotSquare: return "its axes not square";
    case FrameWhy::kFar: return "its place more than 50 m from the game's camera";
    }
    return "?";
}
constexpr float kUnitSlack = 0.02f;    // each axis's length within 1 +- this
constexpr float kSquareSlack = 0.02f;  // each two axes' dot under this
constexpr float kFarthest = 50.0f;     // metres from the game's camera (the camera sits 2 m from the jet's origin)

inline float Dot3(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline void Cross3(const float* a, const float* b, float* out) {
    const float x = a[1] * b[2] - a[2] * b[1], y = a[2] * b[0] - a[0] * b[2], z = a[0] * b[1] - a[1] * b[0];
    out[0] = x, out[1] = y, out[2] = z;
}
inline bool Normalize3(float* v) {
    const float l = std::sqrt(Dot3(v, v));
    if (!(l > 1e-6f) || !std::isfinite(l))
        return false;
    v[0] /= l, v[1] /= l, v[2] /= l;
    return true;
}
// The handedness of a camera's rows (right, up, back; 16 floats, rows of four): +1 when right x up is back (the player's camera's in the jet, 2026-12-18:
// "the player's camera has right-handed rows"), -1 the mirror image; +1 when it can't be told.
inline int HandOf(const float* m16) {
    float c[3];
    Cross3(m16, m16 + 4, c);
    const float d = Dot3(c, m16 + 8);
    return d < 0.0f ? -1 : 1;
}

// The jet's transform (16 floats as read: right, up, forward, place) made into the camera rows' frame, checked: each axis unit within kUnitSlack, square
// within kSquareSlack, everything finite, its place within kFarthest of the game's camera (eye). hand: the game camera's own handedness (HandOf), so the
// picture's rows are of the same hand as the camera the game draws from. The frame is made exactly square (back from the forward, up made square to it,
// right from those two), the transform's own right only compared (rightDot, for the log).
inline FrameWhy FrameOf(const float* m16, const float* eye, int hand, Frame& out) {
    for (int i = 0; i < 16; ++i)
        if (i % 4 != 3 && !std::isfinite(m16[i]))
            return FrameWhy::kNotFinite;
    for (int i = 0; i < 3; ++i)
        if (!std::isfinite(eye[i]))
            return FrameWhy::kNotFinite;
    const float* r = m16;
    const float* u = m16 + 4;
    const float* f = m16 + 8;
    const float* const axes[3] = {r, u, f};
    for (const float* a : axes)
        if (!(std::fabs(std::sqrt(Dot3(a, a)) - 1.0f) <= kUnitSlack))
            return FrameWhy::kNotUnit;
    if (!(std::fabs(Dot3(r, u)) <= kSquareSlack) || !(std::fabs(Dot3(r, f)) <= kSquareSlack) || !(std::fabs(Dot3(u, f)) <= kSquareSlack))
        return FrameWhy::kNotSquare;
    const float d[3] = {m16[12] - eye[0], m16[13] - eye[1], m16[14] - eye[2]};
    if (!(Dot3(d, d) <= kFarthest * kFarthest))
        return FrameWhy::kFar;
    Frame j;
    for (int i = 0; i < 3; ++i) {
        j.back[i] = -f[i];
        j.place[i] = m16[12 + i];
    }
    Normalize3(j.back);
    const float along = Dot3(u, j.back);
    for (int i = 0; i < 3; ++i)
        j.up[i] = u[i] - along * j.back[i];
    if (!Normalize3(j.up))
        return FrameWhy::kNotSquare;
    Cross3(j.up, j.back, j.right);
    if (hand < 0)
        for (float& x : j.right)
            x = -x;
    j.rightDot = Dot3(r, j.right);
    out = j;
    return FrameWhy::kOk;
}

// A direction of the world in the jet's frame: x along its right, y its up, z its back.
inline void IntoJet(const Frame& j, const float* v, float* out) {
    const float x = Dot3(v, j.right), y = Dot3(v, j.up), z = Dot3(v, j.back);
    out[0] = x, out[1] = y, out[2] = z;
}
// And back out: the jet's x, y, z into the world.
inline void OutOfJet(const Frame& j, const float* v, float* out) {
    for (int i = 0; i < 3; ++i)
        out[i] = v[0] * j.right[i] + v[1] * j.up[i] + v[2] * j.back[i];
}

// The game's camera place in the jet's frame (the log's: right, up, forward; 2026-12-18 right 0.00, up 1.445, forward about 1.5).
inline void CameraInJet(const Frame& j, const float* eye, float* rightUpForward) {
    const float d[3] = {eye[0] - j.place[0], eye[1] - j.place[1], eye[2] - j.place[2]};
    float in[3];
    IntoJet(j, d, in);
    rightUpForward[0] = in[0], rightUpForward[1] = in[1], rightUpForward[2] = -in[2];
}

// Angles of a direction in the jet (x right, y up, z back): yaw turning right positive, from the nose; pitch up positive. Degrees.
inline void AnglesOf(const float* inJet, float& yawDeg, float& pitchDeg) {
    const float l = std::sqrt(Dot3(inJet, inJet));
    yawDeg = std::atan2(inJet[0], -inJet[2]) / kDeg;
    pitchDeg = l > 0.0f ? std::asin(mountgun::Clamp(inJet[1] / l, -1.0f, 1.0f)) / kDeg : 0.0f;
}

// The gimbal as the game's camera shows it: the camera's view (-its back row) in the jet's frame (R_jet^T R_camera's forward), yaw about the jet's up,
// then pitch. rows9: the camera's right, up, back (three each). False for rows not finite.
inline bool Gimbal(const Frame& j, const float* rows9, float& yawDeg, float& pitchDeg) {
    const float view[3] = {-rows9[6], -rows9[7], -rows9[8]};
    if (!std::isfinite(view[0]) || !std::isfinite(view[1]) || !std::isfinite(view[2]) || !(Dot3(view, view) > 0.25f))
        return false;
    float in[3];
    IntoJet(j, view, in);
    AnglesOf(in, yawDeg, pitchDeg);
    return std::isfinite(yawDeg) && std::isfinite(pitchDeg);
}

// The head's look in the room (its orientation x, y, z, w: OpenXR's axes, x right, y up, -z forward), from the room's straight ahead: yaw turning right
// positive, pitch up positive, degrees. Recentered, the room's straight ahead is the jet's nose (the seat faces it).
inline void HeadAngles(const float* q, float& yawDeg, float& pitchDeg) {
    const float f[3] = {-2.0f * (q[0] * q[2] + q[3] * q[1]), -2.0f * (q[1] * q[2] - q[3] * q[0]), -(1.0f - 2.0f * (q[0] * q[0] + q[1] * q[1]))};
    AnglesOf(f, yawDeg, pitchDeg);
}

// ------------------------------------------------------------------ the back seat's picture ------------------------------------------------------------------

// The eye's rows: the jet's frame turned by the head (q in the room: x right, y up, z back, as the jet's right, up and back), written into a camera's
// rows (m16: right, up, back; their w lanes and the place left as they are). R_jet R_head: no horizon levelling.
inline void EyeRows(const Frame& j, const float* q, float* m16) {
    const float axes[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    for (int a = 0; a < 3; ++a) {
        const float* v = axes[a];
        const float t[3] = {2 * (q[1] * v[2] - q[2] * v[1]), 2 * (q[2] * v[0] - q[0] * v[2]), 2 * (q[0] * v[1] - q[1] * v[0])};
        const float turned[3] = {v[0] + q[3] * t[0] + (q[1] * t[2] - q[2] * t[1]), v[1] + q[3] * t[1] + (q[2] * t[0] - q[0] * t[2]),
                                 v[2] + q[3] * t[2] + (q[0] * t[1] - q[1] * t[0])};
        float world[3];
        OutOfJet(j, turned, world);
        for (int i = 0; i < 3; ++i)
            m16[4 * a + i] = world[i];
    }
}

// The head's place in the room (metres: x right, y up, z back, from the room's origin, which a recenter puts at the head) as the eye's move in the
// jet: one to one up to kHeadFree from the origin, squeezed towards kHeadMost and never past it (the cockpit's room; headmove.h's squeeze), turned into the
// jet's frame by the caller (OutOfJet). Seated, recentered: about nothing; a lean moves the eye in the cockpit.
constexpr float kHeadFree = 0.20f, kHeadMost = 0.30f;
inline void HeadOffset(const float* place, float* out) {
    out[0] = out[1] = out[2] = 0.0f;
    if (!std::isfinite(place[0]) || !std::isfinite(place[1]) || !std::isfinite(place[2]))
        return;
    const float r = std::sqrt(Dot3(place, place));
    if (!(r > 1e-6f))
        return;
    float s = r;
    if (r > kHeadFree) {
        const float room = kHeadMost - kHeadFree;
        s = kHeadFree + room * (1.0f - std::exp(-(r - kHeadFree) / room));
    }
    for (int i = 0; i < 3; ++i)
        out[i] = place[i] * (s / r);
}

// The back seat's eye (the second build, after the owner's flight of 2026-12-18: "jitter up and down all the time", "the body was swaying left to
// right"): a fixed point in the jet's frame (right, up, forward: metres), never the game camera's place, which moves about in the jet as the game's
// camera smooths and springs it (in flight sideways -0.16 to 0.19 m, up 1.25 to 1.55, forward 2.96 to 3.26; up to 26 cm within a second in a dogfight's
// turns: build\logs\bf3vr_1218_jetv1_pilot.log). The head's own place in the room goes on top (HeadOffset). Only for the player's own camera in the back
// seat (weapon.txt "jeteye x y z" moves the point, "jeteye game" the first build's: the game camera's place); a scripted cockpit shot keeps the game
// camera's place. What it moves against: the cockpit and the world now stand still round the head; the helmet's sight (the game's mesh
// jethud_spjet, hung 0.15 m in front of the game's camera) moves with the game camera as before, so against the eye by the camera's sway in the jet.
constexpr float kSeatEye[3] = {0.0f, 1.47f, 3.17f};  // the game camera's place in flight on average (1.47 up, 3.14-3.17 forward: the runs of 2026-12-18)
constexpr float kSeatEyeFarthest = 1.0f;  // metres: the game's camera farther than this from the seat's eye keeps its own place (it isn't the seat's)
// The world's move from the game camera's place (gameEye) to the seat's eye (rightUpForward in the jet's frame j). False (no move) with anything not
// finite or the camera farther than kSeatEyeFarthest from it.
inline bool SeatEyeMove(const Frame& j, const float* gameEye, const float* rightUpForward, float* move) {
    move[0] = move[1] = move[2] = 0.0f;
    for (int i = 0; i < 3; ++i)
        if (!std::isfinite(gameEye[i]) || !std::isfinite(rightUpForward[i]) || !std::isfinite(j.place[i]))
            return false;
    const float inJet[3] = {rightUpForward[0], rightUpForward[1], -rightUpForward[2]};
    float world[3];
    OutOfJet(j, inJet, world);
    float m[3];
    for (int i = 0; i < 3; ++i)
        m[i] = j.place[i] + world[i] - gameEye[i];
    if (!(Dot3(m, m) <= kSeatEyeFarthest * kSeatEyeFarthest))
        return false;
    for (int i = 0; i < 3; ++i)
        move[i] = m[i];
    return true;
}
// The game's camera at the back seat (rightUpForward: its place in the jet, CameraInJet): within kSeatEyeFarthest of the seat's own point (kSeatEye,
// whatever weapon.txt jeteye says). The look is read and steered from the player's own camera only there: never from the death's camera once it leaves
// the seat (it does about 3 s before a checkpoint's load). False with anything not finite.
inline bool AtSeat(const float* rightUpForward) {
    float d[3];
    for (int i = 0; i < 3; ++i)
        d[i] = rightUpForward[i] - kSeatEye[i];
    return Dot3(d, d) <= kSeatEyeFarthest * kSeatEyeFarthest;
}

// Which of the game's cameras get the jet's picture: the player's kind (cameraKind 1, viewturn::kOrdinary) always; a scripted one (2, viewturn::kScripted)
// only within kScriptedNear of the jet's place (the game's cockpit shots: the take-off, the canopy), never one farther (an outside shot of the jet stays
// as today); nothing else (0).
constexpr float kScriptedNear = 4.0f;
inline bool PictureFor(int cameraKind, const float* eye, const Frame& j) {
    if (cameraKind == 1)
        return true;
    if (cameraKind != 2)
        return false;
    const float d[3] = {eye[0] - j.place[0], eye[1] - j.place[1], eye[2] - j.place[2]};
    return Dot3(d, d) <= kScriptedNear * kScriptedNear;
}

// The game's weapon camera (the one it aims and fires from, camera.cpp's debug-register handler) is turned with the view only outside the jet's seats.
// The back seat publishes the view's turn for its picture (the jet's frame turned by the head), and the first build turned the weapon camera by it as on
// foot: where the game aimed and fired was moved by the head's turn away from the game's own camera (the weapon camera's yaw as written 20.6 degrees from
// the picture's camera mid-turn, 2026-12-18 12:28:37). In a jet seat it stays as the game wrote it, its rows recorded first (camera::GameWeaponRows).
inline bool WeaponCameraTurned(bool viewActive, Kind jet) { return viewActive && jet == Kind::kNone; }

// ------------------------------------------------------------------ the look: the head's target ------------------------------------------------------------------

constexpr float kYawMost = 160.0f;      // degrees each way from the nose (EIARoll's limits, 2026-12-18)
constexpr float kPitchLow = -75.0f;     // degrees (EIAPitch's)
constexpr float kPitchHigh = 35.0f;     // ... up to this within kHighSector of the nose
constexpr float kHighSector = 130.0f;
constexpr float kPitchHighBeyond = 0.0f;  // ... and to this beyond it
constexpr float kBehind = 150.0f;       // the head's yaw kept unwrapped while it's this far round (no swing across the back at 180)
constexpr float kOverhead = 80.0f;      // the head pitched more than this: its yaw isn't told (the last one kept)
inline float PitchHighAt(float yawDeg) { return std::fabs(yawDeg) <= kHighSector ? kPitchHigh : kPitchHighBeyond; }

// The pitch's upper limit as the steering keeps it (SteerStep's hi): the high sector taken a little narrower than the game's (kSectorMargin), and only
// while both the head's target and the camera's yaw are in it, back in it only kSectorBack further in. So the pitch is never sent up while the game's
// gimbal may still be outside its sector (the counts would be lost against its 0 there, and the camera judged as not answering), and a head held at the
// sector's edge doesn't flick the limit to and fro (each flick a swing of the pitch). The game's own limit is the gimbal's yaw against 130 degrees
// (2026-12-18); nothing measured of how it treats a pitch above 0 as the yaw leaves the sector (clamped there, or held and shown at 0): the steering
// waits for either (SteerStep's limit change).
constexpr float kSectorMargin = 3.0f, kSectorBack = 2.0f;
struct Sector {
    bool high = true;
};
inline float SectorStep(Sector& s, float targetYaw, float cameraYaw, bool cameraKnown) {
    const float edge = kHighSector - kSectorMargin;
    const bool cameraIn = cameraKnown && std::isfinite(cameraYaw);
    if (s.high)
        s.high = std::fabs(targetYaw) <= edge && (!cameraIn || std::fabs(cameraYaw) <= edge);
    else
        s.high = cameraIn && std::fabs(targetYaw) <= edge - kSectorBack && std::fabs(cameraYaw) <= edge - kSectorBack;
    return s.high ? kPitchHigh : kPitchHighBeyond;
}

struct Target {
    bool have = false;
    float yaw = 0.0f;  // the head's yaw, unwrapped while it's behind (beyond kBehind)
};
// The gimbal's target from the head's look in the room (HeadAngles): the yaw within kYawMost, the pitch within kPitchLow and PitchHighAt the target's yaw.
// Turned past 180 the head's yaw goes on round (it doesn't flip from +160 to -160 across the back) till it's back within kBehind of the nose.
inline void TargetStep(Target& s, float headYaw, float headPitch, float& yawDeg, float& pitchDeg) {
    float y = headYaw;
    if (!std::isfinite(y) || !std::isfinite(headPitch)) {
        y = s.have ? s.yaw : 0.0f;
        headPitch = 0.0f;
    } else if (s.have && std::fabs(headPitch) > kOverhead) {
        y = s.yaw;  // (straight up or down: the yaw is anything)
    } else if (s.have) {
        y = s.yaw + mountgun::WrapDegrees(headYaw - s.yaw);
        if (std::fabs(mountgun::WrapDegrees(y)) < kBehind)
            y = mountgun::WrapDegrees(y);
    }
    s.yaw = y;
    s.have = true;
    yawDeg = mountgun::Clamp(y, -kYawMost, kYawMost);
    pitchDeg = mountgun::Clamp(headPitch, kPitchLow, PitchHighAt(yawDeg));
}

// ------------------------------------------------------------------ the look: steering the gimbal by the mouse ------------------------------------------------------------------

// One axis of the gimbal steered by the mouse's counts, by angle (the counts set its angle, as measured): the command is where the gimbal will stand once
// everything sent has shown, and each frame the counts that bring it to the target go out at once (at most mostPerFrame), so the gimbal goes with the
// head as fast as the counts can take it. The game's camera shows a count's turn through its 10-frame average a frame or so later; nothing is ever
// asked again for that lag (the command moves only with the counts sent, never with the camera), so it can't hunt against the filter.
//   Still: a command stands till the target is startGap away (a head's tremor sends nothing), then goes to it to the nearest count.
//   The rest (nothing sent for restSeconds and the filter's frames: all of it shown): the turn made since the last rest judged against the turn asked,
//     then the command put where the camera stands (what the game didn't take, asked again). The degrees a count start at startPerCount (another
//     player's sensitivity, another number); the first rest takes the ratio (within firstLow..firstHigh) and the way (the game's invert: the camera
//     went the other way); later rests half the ratio's step (within laterLow..laterHigh) outside keepLow..keepHigh; always within perCountLow..
//     perCountHigh. Till a rest has borne them out, a probe: at most probeMost degrees asked from the rest (the wrong number of degrees or the wrong way
//     swings the camera no further than that).
//   The target is kept within the limits (the game's gimbal stops there: a count past a stop is lost), the pitch's upper one going with the yaw's
//     sector.
//   A limit come in past the command (the pitch's upper one coming down as the yaw leaves its sector): where the game's gimbal will stand isn't known (at
//     the game's own limit if its yaw has gone past its 130, else where it was: the steering's sector is a little narrower), so nothing is sent or judged
//     on the axis till the camera has settled (the wait: as a rest waits, from the limit's change), and then the command, the rest's angle and the turn
//     asked start from where it stands (SteerRebase), whatever the game did; the counts for what's left of the gap go from there.
//   At rest, the camera settled (within settleSpread over the filter's frames) more than restSlack from the command, moved by the game itself (a
//     scripted moment, the seat taken again, the limit's change): started from there. Never on a camera still moving through the game's filter. The
//     rest waits for a settled camera too, at most restLongest.
// The second build (after the flight and the deck of 2026-12-18, build\logs\bf3vr_1218_jetv1.log and bf3vr_1218_jetv1_pilot.log):
//   Readings (Reading): a reading corrects the steering (the rests' judgments, the learning, the rebases, the stops) only when trusted (LookStep's rules:
//     the player's own camera, no scripted picture, the jet calm); and only a trusted reading settled over the filter's frames puts the command where
//     the camera stands. A reading not trusted, or a frame with none, still sends the counts for the target's changes (the command fed forward from
//     what is sent, as ever). No reading of any kind for gapSeconds stops the steering; only a trusted, settled reading starts it again.
//   Learning: only from a move whose whole span, its first count to its rest, was read trusted (judged from a trusted, settled anchor to a trusted,
//     settled rest), and only where no limit of the game's can stand: the rest's anchor, the command and the camera within learnLow..learnHigh, and (the
//     pitch) the yaw within kPitchFreeYaw (judgeable). The ratio taken within the window (the first rest's firstLow..firstHigh; a later one's
//     laterLow..laterHigh on half a step), so one bad rest moves the degrees a count by that at most and the rests after bring it back. The way is
//     turned round only by such a rest with the ratio at or under -wrongShare, and only while it hasn't been borne out signConfirmations times.
//   The game's limits never teach (the deck at yaw 118-158 each side: the game held the pitch between -0.2 and -2.8 while -5 was asked, and the first
//     build learned 0.010 degrees a count there and sent 1200 counts a second): where one may stand (outside the learning's bounds) an answer teaches
//     nothing (what the game didn't take is asked again from where the camera stands); no answer at all (the camera within lowShare of the turn asked)
//     is a stop: the command held where the camera stands, the target kept within it, nothing sent that way, and quietSeconds of nothing on the axis
//     (and nothing learned anywhere). Such a stop is forgotten after
//     stopSeconds (the game not taking the mouse before the canopy closes: a probe again then, bounded), when the target comes back inside it by
//     limitSlack, when the camera is read past it, when the limit changes, or when the other axis's command has moved stopOther from where it was
//     found (the pitch's limits go with the yaw). Before the first rest that bears it out the axis probes; a no answer where it may learn (no limit
//     there: the game deaf, a menu) makes it probe again.
//   Every axis's counts within an allowance: budgetRanges times its whole range a second at its degrees a count (a run-away of any kind bounded).

// A reading of the gimbal for the steering: none this frame, one that may not correct the steering, or a trusted one.
enum class Reading : int { kNone = 0, kUntrusted = 1, kTrusted = 2 };
inline const char* ReadingName(Reading r) { return r == Reading::kTrusted ? "trusted" : r == Reading::kUntrusted ? "untrusted" : "none"; }

struct SteerRules {
    float startPerCount = 0.45f; // degrees a count to start from (the yaw's measured on the deck 2026-12-18, 0.43-0.50; the pitch's 0.31: PitchRules)
    float startSign = 1.0f;      // a count's turn the way the angle grows (+1: the yaw's mouse right turns right; -1: the pitch's mouse down looks down)
    int mostPerFrame = 80;       // counts a frame at most on the axis
    int filterFrames = 10;       // the game camera's AverageFilterFrames (2026-12-18)
    int delayFrames = 1;         // frames from a count sent to the first camera that shows it
    float restSeconds = 0.3f;    // nothing sent this long (and filterFrames + delayFrames + 1 frames): at rest (the study's swing held within 0.2 s)
    float probeMost = 4.0f;      // degrees asked from the rest till a rest has borne the degrees a count out
    float judgeTurn = 2.0f;      // degrees asked since the last rest for a rest to teach
    float wrongShare = 0.5f;     // the turn made against the asked by this share or more: the other way
    float lowShare = 0.1f;       // under this share either way: no answer
    float firstLow = 0.5f, firstHigh = 2.0f;   // the first rest's ratio taken within these (0.2..6 in the first build): a ratio past them learns them
    float laterLow = 0.8f, laterHigh = 1.25f;  // a later rest's within these (0.5..2 in the first build),
    float laterStep = 0.5f;                    // ... on half a step (a power of the ratio)
    float keepLow = 0.9f, keepHigh = 1.11f;    // ... and none within these (the rest's own error)
    float perCountLow = 0.2f, perCountHigh = 1.0f;  // (0.01..2 in the first build)
    float learnLow = -140.0f, learnHigh = 140.0f;   // degrees: learned only with the command and the camera within these (no limit of the game's there)
    int signConfirmations = 2;   // a way borne out by this many trusted rests is never turned round again
    float limitSlack = 3.0f;     // degrees: a stop's target come back inside it by this forgets it
    float startGap = 0.5f;       // degrees: a still command starts toward a target this far
    float restSlack = 1.0f;      // degrees: at rest, the camera this far from the command (the game turned it) starts it again there; an ask
                                 // larger than this answered by nothing is no answer
    float settleSpread = 1.0f;   // degrees: the camera's readings over the filter's frames within this: settled
    float restLongest = 1.0f;    // seconds: a rest waits this long at most for a settled camera
    float quietSeconds = 1.0f;   // no answer: nothing sent this long
    float gapSeconds = 0.25f;    // no reading this long (a pause, a load, a scripted picture): stopped till a trusted, settled reading starts it
    float stopSeconds = 2.0f;    // a stop found by no answer forgotten after this (the game deaf for a while, not at a limit: probed again)
    float stopOther = 3.0f;      // degrees: the other axis's command this far from where it was as a stop was found forgets it
    float budgetRanges = 2.0f;   // counts a second at most: this many times the axis's whole range at its degrees a count
};
constexpr int kSteerHistory = 32;
struct SteerAxis {
    bool started = false;  // its degrees a count and way taken from the rules
    float perCount = 0.45f, sign = 1.0f;
    bool confirmed = false;
    int confirmations = 0;  // trusted rests that bore its way out since it was last turned round (signConfirmations of them: never turned again)
    int learned = 0, flips = 0, rebases = 0, unanswered = 0, stopsFound = 0;
    bool have = false;     // steering (stopped by a gap with no reading, started by a trusted, settled one)
    double at = 0.0;       // the last reading's time (trusted or not)
    float command = 0.0f;  // where the gimbal will stand once all that's sent has shown (degrees)
    float asked = 0.0f;    // every turn asked so far, summed (degrees, at the degrees a count then)
    double lastSentAt = -1e30;
    int framesSinceSent = 1 << 20;
    bool rested = true, moving = false;
    float restAngle = 0.0f, restAsked = 0.0f;
    bool anchorTrusted = false;  // restAngle a trusted, settled reading (else the command's: no rest judged against it)
    bool spanTrusted = false;    // every reading since the move's first count trusted (frames with none aside)
    double quietUntil = -1e30;
    // The game's stops found by no answer (at a rest): the target kept within them till they're forgotten (SteerStep).
    bool haveStopLow = false, haveStopHigh = false;
    float stopLow = 0.0f, stopHigh = 0.0f;
    float stopLowAt = 0.0f, stopHighAt = 0.0f;        // the limit as it was found
    float stopLowOther = 0.0f, stopHighOther = 0.0f;  // the other axis's command then (not finite: none told)
    double stopLowUntil = 0.0, stopHighUntil = 0.0;   // forgotten then
    float commands[kSteerHistory] = {};  // the command at each frame's end (the newest at next - 1)
    int next = 0;
    float seen[kSteerHistory] = {};  // the trusted readings since the last start or untrusted one (the newest at seenNext - 1)
    int seenNext = 0, seenCount = 0;
    // A limit come in past the command: nothing sent or judged till the camera has settled, then started from there (SteerStep).
    bool waiting = false;
    bool haveLimits = false;
    float lastLo = 0.0f, lastHi = 0.0f;  // the limits at the frame before
    int limitClamps = 0;  // the waits begun so (a limit come in past the command)
    // The counts' allowance (budgetRanges a second): what's left and its time.
    double budgetAt = -1.0;
    float budget = 0.0f;
    int budgetCuts = 0;  // frames whose counts it cut
};
struct SteerOut {
    int counts = 0;          // the mouse's counts to send on this axis
    float gap = 0.0f;        // degrees: the target less the command, before this frame's counts (a probe's cut)
    float expected = 0.0f;   // degrees: what the camera should show (the commands through the filter)
    float error = 0.0f;      // degrees: expected less what it shows
    bool judged = false;     // a rest judged (its ratio told)
    float ratio = 0.0f;      // ... its turn made against asked
    bool learned = false;    // ... and the degrees a count or the way learned from it
    bool stopped = false;    // a stop found at this rest (no answer)
    bool rebased = false;    // started again where the camera stands (the game turned it, or a limit's wait ended)
    bool quiet = false;      // no answer: nothing sent
    bool waiting = false;    // a limit come in past the command: nothing sent or judged till the camera has settled
    bool cut = false;        // the allowance cut this frame's counts
    Reading reading = Reading::kNone;  // the reading it was given (none with an angle not finite)
    bool started = false;    // started this frame (from a trusted, settled reading, after a gap or at the first)
    bool settled = false;    // the trusted readings over the filter's frames within settleSpread
};
inline float SteerBack(const SteerAxis& s, int k) { return s.commands[((s.next - 1 - k) % kSteerHistory + kSteerHistory) % kSteerHistory]; }
inline void SteerFill(SteerAxis& s, float angle) {
    for (float& c : s.commands)
        c = angle;
}
inline void SteerRebase(SteerAxis& s, float angle) {
    s.command = angle;
    s.restAngle = angle, s.restAsked = s.asked;
    s.moving = false;
    SteerFill(s, angle);
}
inline void SteerPush(SteerAxis& s) {
    s.commands[s.next] = s.command;
    s.next = (s.next + 1) % kSteerHistory;
}
// A stop of the game's found at angle on the way asked (high: the angle's growing way), the limit and the other axis's command as they were then.
inline void SteerStopAt(SteerAxis& s, bool high, float angle, float limit, float other, double until) {
    if (high) {
        s.haveStopHigh = true;
        s.stopHigh = angle, s.stopHighAt = limit, s.stopHighOther = other, s.stopHighUntil = until;
    } else {
        s.haveStopLow = true;
        s.stopLow = angle, s.stopLowAt = limit, s.stopLowOther = other, s.stopLowUntil = until;
    }
    ++s.stopsFound;
}
// Each frame for one axis: the target (degrees: TargetStep's, clamped within lo..hi here), the camera's angle (degrees: the gimbal as LookStep reads
// it), the reading's kind (Reading: none, untrusted, trusted), the time (s), allowed whether counts may go (the game in front, the player's own camera,
// no scripted moment); other the other axis's command (degrees; not finite: none, its stops then never forgotten by it); judgeable whether this axis's
// answers may teach at all here (the pitch: the yaw within kPitchFreeYaw).
inline SteerOut SteerStep(SteerAxis& s, float target, float lo, float hi, float angle, Reading reading, double now, bool allowed,
                          const SteerRules& r = SteerRules{}, float other = std::numeric_limits<float>::quiet_NaN(), bool judgeable = true) {
    SteerOut out;
    if (!s.started) {
        s.started = true;
        s.perCount = r.startPerCount;
        s.sign = r.startSign < 0.0f ? -1.0f : 1.0f;
    }
    if (!std::isfinite(now))
        return out;
    if (!std::isfinite(angle))
        reading = Reading::kNone;
    const bool read = reading != Reading::kNone, trusted = reading == Reading::kTrusted;
    out.reading = reading;
    // No reading of any kind for gapSeconds (a pause, a load, a scripted picture, the jet's frame not read): stopped, nothing sent, till a trusted,
    // settled reading starts it again where the camera stands (never an untrusted one: a turning jet's camera reads a gimbal biased by the filter's lag).
    if (s.have && (now < s.at || now - s.at > r.gapSeconds)) {
        s.have = false;
        s.seenCount = 0;
    }
    // Settled: the trusted readings over the filter's frames within settleSpread (nothing of a turn left to show). An untrusted reading starts the count
    // again (and the move under way is no longer one read trusted all through); a frame with none is skipped.
    if (trusted) {
        s.seen[s.seenNext] = angle;
        s.seenNext = (s.seenNext + 1) % kSteerHistory;
        if (s.seenCount < kSteerHistory)
            ++s.seenCount;
    } else if (read) {
        s.seenCount = 0;
        s.spanTrusted = false;
    }
    bool settled = false;
    if (trusted) {
        const int frames = r.filterFrames < 1 ? 1 : r.filterFrames > kSteerHistory ? kSteerHistory : r.filterFrames;
        if (s.seenCount >= frames) {
            float least = angle, most = angle;
            for (int k = 0; k < frames; ++k) {
                const float a = s.seen[((s.seenNext - 1 - k) % kSteerHistory + kSteerHistory) % kSteerHistory];
                least = std::fmin(least, a), most = std::fmax(most, a);
            }
            settled = most - least <= r.settleSpread;
        }
    }
    out.settled = settled;
    const bool sure = trusted && settled;  // (a reading a rest may be judged by, and the command put at)
    if (!s.have) {
        if (!sure) {
            s.moving = false;
            SteerPush(s);
            return out;
        }
        s.have = true;
        s.rested = true;
        s.waiting = false;
        s.haveLimits = false;
        s.framesSinceSent = 1 << 20;
        s.spanTrusted = false;
        s.quietUntil = -1e30;
        s.haveStopLow = s.haveStopHigh = false;  // (what stopped the game's gimbal before the gap isn't known to stand)
        SteerRebase(s, angle);
        s.anchorTrusted = true;
        out.started = true;
    }
    if (read)
        s.at = now;
    if (!std::isfinite(target))
        target = s.command;
    target = mountgun::Clamp(target, lo, hi);
    // The stops: forgotten after their time, once the target comes back inside, the camera goes past (read trusted), the limit changes, or the other axis
    // has moved on.
    const auto otherMoved = [&](float then) { return std::isfinite(other) && std::isfinite(then) && std::fabs(other - then) > r.stopOther; };
    if (s.haveStopHigh && (now >= s.stopHighUntil || hi != s.stopHighAt || target < s.stopHigh - r.limitSlack ||
                           (trusted && angle > s.stopHigh + r.restSlack) || otherMoved(s.stopHighOther)))
        s.haveStopHigh = false;
    if (s.haveStopLow && (now >= s.stopLowUntil || lo != s.stopLowAt || target > s.stopLow + r.limitSlack ||
                          (trusted && angle < s.stopLow - r.restSlack) || otherMoved(s.stopLowOther)))
        s.haveStopLow = false;
    if (s.haveStopHigh)
        target = std::fmin(target, s.stopHigh);
    if (s.haveStopLow)
        target = std::fmax(target, s.stopLow);
    if (s.framesSinceSent < (1 << 20))
        ++s.framesSinceSent;
    // What the camera should show: the commands over the filter's frames, the delay back (the newest command at k 0 shows in this frame's camera when
    // the delay is a frame).
    {
        float sum = 0.0f;
        const int first = r.delayFrames > 1 ? r.delayFrames - 1 : 0, frames = r.filterFrames > 0 ? r.filterFrames : 1;
        for (int k = first; k < first + frames; ++k)
            sum += SteerBack(s, k < kSteerHistory ? k : kSteerHistory - 1);
        out.expected = sum / static_cast<float>(frames);
        out.error = read ? out.expected - angle : 0.0f;
    }
    // A limit come in past the command (the pitch's upper one coming down as the yaw leaves its sector): the game may stop its gimbal at its own limit or
    // keep it where it was, so the axis waits (nothing sent or judged till the camera has settled, timed from now as a rest is from a turn sent: a
    // limit come in again meanwhile times it again). A command outside a limit that hasn't moved (put there by a rebase, or short of a big gap by the
    // counts' cap) is steered in as any gap is.
    const bool limitIn = s.haveLimits && ((hi < s.lastHi && s.command > hi) || (lo > s.lastLo && s.command < lo));
    s.haveLimits = true;
    s.lastLo = lo, s.lastHi = hi;
    if (limitIn) {
        s.waiting = true;
        s.lastSentAt = now;
        s.framesSinceSent = 0;
        s.rested = false;
        ++s.limitClamps;
    }
    const double quietFor = now - s.lastSentAt;
    const bool restNow = !s.rested && s.framesSinceSent > r.filterFrames + r.delayFrames && (settled ? quietFor >= r.restSeconds : quietFor >= r.restLongest);
    if (restNow && s.waiting) {
        // The wait's end: everything from where the camera stands, whatever the game did with its limit (read trusted and settled); nothing judged
        // (what the game did of itself is in the turn made). Not so read: the command kept within the limits (where the game most likely stopped it), its
        // anchor not known till a trusted, settled reading.
        s.waiting = false;
        s.rested = true;
        if (sure) {
            SteerRebase(s, angle);
            s.anchorTrusted = true;
        } else {
            SteerRebase(s, mountgun::Clamp(s.command, lo, hi));
            s.anchorTrusted = false;
        }
        out.rebased = true;
    } else if (restNow) {
        // The rest: judged (a move read trusted all through, from a trusted anchor to a trusted, settled reading), then where it will stand is where it
        // stands (read trusted and settled; else where the counts put it, the anchor not known).
        const float askedTurn = s.asked - s.restAsked;
        const bool high = askedTurn > 0.0f;
        const bool learnable = judgeable && s.command >= r.learnLow && s.command <= r.learnHigh && angle >= r.learnLow && angle <= r.learnHigh &&
                               s.restAngle >= r.learnLow && s.restAngle <= r.learnHigh;
        if (sure && s.spanTrusted && s.anchorTrusted && std::fabs(askedTurn) > r.restSlack) {
            const float turned = angle - s.restAngle;
            float ratio = turned / askedTurn;
            const bool judge = std::fabs(askedTurn) >= r.judgeTurn;
            out.judged = judge;
            out.ratio = ratio;
            if (ratio > -r.wrongShare && ratio < r.lowShare) {
                // No answer: the game not taking the mouse, or its gimbal at a stop already. Nothing learned; the command held where the camera stands,
                // nothing sent that way till the stop is forgotten (stopSeconds at most), nothing at all for quietSeconds. Where no limit stands (it may
                // learn there), the game deaf (a menu, the canopy still open): its degrees a count probed again.
                ++s.unanswered;
                s.quietUntil = now + r.quietSeconds;
                if (learnable)
                    s.confirmed = false;
                SteerStopAt(s, high, angle, high ? hi : lo, other, now + r.stopSeconds);
                out.stopped = true;
            } else if (judge && ratio <= -r.wrongShare) {
                if (learnable && s.confirmations < r.signConfirmations) {
                    s.sign = -s.sign;
                    ++s.flips;
                    s.confirmations = 0;
                    ratio = -ratio;
                    s.perCount = mountgun::Clamp(s.perCount * mountgun::Clamp(ratio, r.firstLow, r.firstHigh), r.perCountLow, r.perCountHigh);
                    s.confirmed = true;
                    ++s.confirmations;
                    ++s.learned;
                    out.learned = true;
                } else {
                    // (a way borne out twice is never turned round, nor by a rest where a limit of the game's may stand: no answer)
                    ++s.unanswered;
                    s.quietUntil = now + r.quietSeconds;
                }
            } else if (judge && ratio >= r.lowShare) {
                // An answer: where no limit of the game's can stand (learnable), the degrees a count learned from it, the ratio taken within the
                // window (a short answer there is too many degrees a count, not a limit: the rests after bring it on).
                if (learnable) {
                    if (!s.confirmed) {
                        s.perCount = mountgun::Clamp(s.perCount * mountgun::Clamp(ratio, r.firstLow, r.firstHigh), r.perCountLow, r.perCountHigh);
                        s.confirmed = true;
                        ++s.learned;
                        out.learned = true;
                    } else if (ratio < r.keepLow || ratio > r.keepHigh) {
                        s.perCount = mountgun::Clamp(s.perCount * std::pow(mountgun::Clamp(ratio, r.laterLow, r.laterHigh), r.laterStep), r.perCountLow,
                                                     r.perCountHigh);
                        ++s.learned;
                        out.learned = true;
                    }
                    if (s.confirmations < (1 << 20))
                        ++s.confirmations;
                } else if (!s.confirmed && ratio >= r.laterLow && ratio <= r.laterHigh) {
                    s.confirmed = true;  // (borne out where it may not learn: the degrees a count kept)
                }
            }
            // (Where a limit may stand, an answer teaches nothing: what the game didn't take is asked again from where the camera stands, and a limit
            // in the way answers that by nothing: a stop then.)
        }
        s.rested = true;
        if (sure) {
            SteerRebase(s, angle);
            s.anchorTrusted = true;
        } else {
            s.restAngle = s.command, s.restAsked = s.asked;
            s.moving = false;
            s.anchorTrusted = false;
        }
        if (s.haveStopHigh)
            target = std::fmin(target, s.stopHigh);
        if (s.haveStopLow)
            target = std::fmax(target, s.stopLow);
    } else if (s.rested && sure) {
        if (std::fabs(angle - s.command) > r.restSlack) {
            // At rest, the camera turned by the game itself (and come to a stop: settled, read trusted).
            SteerRebase(s, angle);
            s.anchorTrusted = true;
            ++s.rebases;
            out.rebased = true;
        } else if (!s.anchorTrusted) {
            // At rest after a move not read trusted: the anchor is the camera now, the command left where it is (within restSlack of it).
            s.restAngle = angle, s.restAsked = s.asked;
            s.anchorTrusted = true;
        }
    }
    float gap = target - s.command;
    // Till a rest has borne the degrees a count out: a probe's worth from the rest.
    if (!s.confirmed) {
        const float done = s.asked - s.restAsked;
        gap = mountgun::Clamp(gap, std::fmin(0.0f, -r.probeMost - done), std::fmax(0.0f, r.probeMost - done));
    }
    out.gap = gap;
    out.quiet = now < s.quietUntil;
    out.waiting = s.waiting;
    // The allowance: budgetRanges times the axis's range a second at its degrees a count, a second's worth at most kept.
    {
        const float range = hi - lo > 1.0f ? hi - lo : 1.0f;
        const float rate = r.budgetRanges * range / std::fmax(s.perCount, std::fmax(r.perCountLow, 1e-3f));
        if (s.budgetAt < 0.0 || now < s.budgetAt)
            s.budget = rate;
        else
            s.budget = std::fmin(rate, s.budget + static_cast<float>(now - s.budgetAt) * rate);
        s.budgetAt = now;
    }
    int n = 0;
    if (allowed && !out.quiet && !s.waiting && s.perCount > 0.0f) {
        if (!s.moving && std::fabs(gap) >= r.startGap)
            s.moving = true;
        if (s.moving) {
            const long rounded = std::lround(gap / s.perCount * s.sign);
            n = rounded > r.mostPerFrame ? r.mostPerFrame : rounded < -r.mostPerFrame ? -r.mostPerFrame : static_cast<int>(rounded);
            const int most = static_cast<int>(s.budget);
            if (n > most || n < -most) {
                n = n > 0 ? most : -most;
                out.cut = true;
                ++s.budgetCuts;
            }
            if (rounded == 0)
                s.moving = false;  // (there, to the nearest count)
        }
        if (n != 0) {
            if (s.rested)
                s.spanTrusted = reading != Reading::kUntrusted;  // (a move's first count: its span runs from here to its rest)
            const float turn = static_cast<float>(n) * s.sign * s.perCount;
            s.command += turn;
            s.asked += turn;
            s.lastSentAt = now;
            s.framesSinceSent = 0;
            s.rested = false;
            s.budget -= static_cast<float>(n > 0 ? n : -n);
        }
    } else {
        s.moving = false;
    }
    SteerPush(s);
    out.counts = n;
    return out;
}
// The first build's form: a reading measured (trusted) or none.
inline SteerOut SteerStep(SteerAxis& s, float target, float lo, float hi, float angle, bool measured, double now, bool allowed,
                          const SteerRules& r = SteerRules{}) {
    return SteerStep(s, target, lo, hi, angle, measured ? Reading::kTrusted : Reading::kNone, now, allowed, r);
}

// The default rules for each axis (the degrees a count measured on the deck, 2026-12-18: the yaw 0.43-0.50, the pitch 0.28-0.34): the yaw's mouse X
// right turns right; the pitch's mouse Y down (Windows' positive) looks down. Learned only well inside the limits: the yaw within 140 each way, the
// pitch from -50 to +20.
inline SteerRules YawRules() {
    SteerRules r;
    r.startPerCount = 0.45f;
    r.startSign = 1.0f;
    r.learnLow = -140.0f, r.learnHigh = 140.0f;
    return r;
}
inline SteerRules PitchRules() {
    SteerRules r;
    r.startPerCount = 0.31f;
    r.startSign = -1.0f;
    r.learnLow = -50.0f, r.learnHigh = 20.0f;
    return r;
}
// The pitch's answers teach only with the yaw within this (the command's, and the camera's when read trusted): beyond about 118 the game narrows the
// pitch's range to about nothing (the deck, 2026-12-18: held between -0.2 and -2.8 at yaw 118-158 with -5 asked).
constexpr float kPitchFreeYaw = 115.0f;

// ------------------------------------------------------------------ the look's reading in flight ------------------------------------------------------------------

// Each fresh build of the game's camera (LookStep, from mountseat.cpp's JetLook): the jet's frame noted (LookHistory), the reading for the steering made
// and told trusted or not:
//   calm: the jet's turn over its last kCalmBuilds builds (each build's from the one before, summed) under kCalmDegrees. The camera averages the jet's
//     frames over its filter's frames, so in a turn its rows read against the jet's a gimbal biased by the lag (up to 11 degrees at 180 a second); calm,
//     at most about half of kCalmDegrees, under restSlack.
//   trusted: the player's own camera (no reading at all from another, nor in a scripted picture), the jet calm (the model's source: or the model borne
//     out); anything else untrusted, which still keeps the steering going and its counts fed forward (SteerStep).
//   the source (weapon.txt "jetmeasure"): 0 the gimbal as the camera's rows read (the first build's); 1, the default: the same while the jet is calm, and
//     in a turn the command plus the reading less the model's (ModelGimbal: the camera predicted as the jet's frames turned by the gimbal commanded over
//     the filter's 10 builds, averaged), trusted while the model is borne out (ModelBorneOut: its residual under kBorneOut on each of those builds, the
//     command still all through); 2 the weapon camera's gimbal (as the game wrote it: camera::GameWeaponRows), its write younger than kWeaponFreshMs.
//   held (ReadRows, on the view builder): the game's rows left as the mod left them (the game didn't build its camera) while the jet hasn't moved since the
//     last fresh reading (every row within kStillRows): that reading again, so a still deck doesn't stop the steering (the first build read none there);
//     taken only if no count had gone over the filter's frames before that fresh reading (the camera then showed all of them), and none since, or none
//     for kModelFrames + kHeldShown builds with the rows still left: the game builds its camera when it changes (the first build's deck: its rows left
//     for 25 s on end while nothing moved), so a count it took would have shown as fresh rows by then; it took none (the canopy still open), and the
//     gimbal stands where that reading saw it.
constexpr int kLookHistory = 16;         // builds kept (the model's and the calm's)
constexpr int kCalmBuilds = 10;          // the jet calm: its turn over this many builds ...
constexpr float kCalmDegrees = 1.5f;     // ... under this, in all
constexpr int kModelFrames = 10;         // the game camera's filter (AverageFilterFrames 10)
constexpr float kBorneOut = 1.0f;        // degrees: the model's residual under this on each of its frames, the command still: borne out
constexpr float kCommandStill = 1e-3f;   // degrees: a command this near the one at the build before: still
constexpr double kWeaponFreshMs = 30.0;  // the weapon camera's write younger than this (jetmeasure 2)
constexpr float kStillRows = 1e-4f;      // the jet's rows within this, number by number: not moved (a held reading)
constexpr int kHeldShown = 2;            // builds past the filter's after counts with the rows still left: none taken (a held reading again)

enum class Rows : int { kNone = 0, kFresh = 1, kLeft = 2, kHeld = 3 };
inline const char* RowsName(Rows r) {
    switch (r) {
    case Rows::kFresh: return "fresh";
    case Rows::kLeft: return "left";
    case Rows::kHeld: return "held";
    case Rows::kNone: break;
    }
    return "none";
}
enum class Source : int { kCamera = 0, kModel = 1, kWeapon = 2 };
inline const char* SourceName(Source s) {
    return s == Source::kModel ? "the model's" : s == Source::kWeapon ? "the weapon camera's" : "the camera's";
}
constexpr int kDefaultSource = 1;
// weapon.txt "jetmeasure N": 0, 1 or 2; anything else the default.
inline int SourceOf(int n) { return n == 0 || n == 2 ? n : kDefaultSource; }

// A frame's rows (right, up, back) as nine floats, and a frame of them (its place nothing).
inline void RowsOf(const Frame& j, float* rows9) {
    for (int i = 0; i < 3; ++i) {
        rows9[i] = j.right[i];
        rows9[3 + i] = j.up[i];
        rows9[6 + i] = j.back[i];
    }
}
inline Frame FrameOfRows(const float* rows9) {
    Frame j;
    for (int i = 0; i < 3; ++i) {
        j.right[i] = rows9[i];
        j.up[i] = rows9[3 + i];
        j.back[i] = rows9[6 + i];
    }
    return j;
}
// The turn (degrees) from one frame's rows to another's: 2 asin(|A - B| / (2 sqrt 2)), |A - B| the rows' difference's length (sound for small turns).
inline float TurnBetween(const float* a9, const float* b9) {
    double sum = 0.0;
    for (int i = 0; i < 9; ++i) {
        const double d = static_cast<double>(a9[i]) - static_cast<double>(b9[i]);
        sum += d * d;
    }
    const double s = std::sqrt(sum) / (2.0 * std::sqrt(2.0));
    return static_cast<float>(2.0 * std::asin(s < 1.0 ? s : 1.0) * 180.0 / 3.14159265358979323846);
}
// Whether two frames' rows are the same within kStillRows, number by number.
inline bool RowsStill(const float* a9, const float* b9) {
    for (int i = 0; i < 9; ++i)
        if (!(std::fabs(a9[i] - b9[i]) <= kStillRows))
            return false;
    return true;
}
// The camera's rows (right, up, back) looking along a gimbal yaw and pitch in the jet (the jet's frame turned by the gimbal, of the frame's own hand).
inline void GimbalRows(const Frame& j, float yawDeg, float pitchDeg, float* rows9) {
    const float y = yawDeg * kDeg, p = pitchDeg * kDeg;
    const float f[3] = {std::sin(y) * std::cos(p), std::sin(p), -std::cos(y) * std::cos(p)};
    const float u[3] = {-std::sin(y) * std::sin(p), std::cos(p), std::cos(y) * std::sin(p)};
    const float b[3] = {-f[0], -f[1], -f[2]};
    float r[3];
    Cross3(u, b, r);
    OutOfJet(j, r, rows9);
    OutOfJet(j, u, rows9 + 3);
    OutOfJet(j, b, rows9 + 6);
}
// The jet's attitude in the world (the log's): its nose's yaw (turning right positive from -z) and pitch, its roll (the right wing down positive).
inline void JetAngles(const Frame& j, float& yawDeg, float& pitchDeg, float& rollDeg) {
    const float nose[3] = {-j.back[0], -j.back[1], -j.back[2]};
    AnglesOf(nose, yawDeg, pitchDeg);
    rollDeg = std::atan2(-j.right[1], j.up[1]) / kDeg;
}

// The builds noted (the newest at next - 1): the jet's frame, the build's time, the gimbal commanded as the build's camera shows it (the command as all
// sent before the build left it: a frame's delay, SteerStep's own), and the model's residual against the camera's reading there.
struct LookHistory {
    float jet[kLookHistory][9] = {};
    double at[kLookHistory] = {};
    float yaw[kLookHistory] = {}, pitch[kLookHistory] = {};
    bool residual[kLookHistory] = {};
    float residualYaw[kLookHistory] = {}, residualPitch[kLookHistory] = {};
    int next = 0, count = 0;
};
inline int HistoryAt(const LookHistory& h, int back) { return ((h.next - 1 - back) % kLookHistory + kLookHistory) % kLookHistory; }
inline void HistoryPush(LookHistory& h, const Frame& jet, double at, float yaw, float pitch) {
    const int i = h.next;
    RowsOf(jet, h.jet[i]);
    h.at[i] = at;
    h.yaw[i] = yaw, h.pitch[i] = pitch;
    h.residual[i] = false;
    h.residualYaw[i] = h.residualPitch[i] = 0.0f;
    h.next = (h.next + 1) % kLookHistory;
    if (h.count < kLookHistory)
        ++h.count;
}
// The jet's turn over its last `builds` builds (degrees: each build's from the one before, summed) and its rate (degrees a second over their time).
// False with fewer kept.
inline bool JetTurnOver(const LookHistory& h, int builds, float& degrees, float& perSecond) {
    degrees = perSecond = 0.0f;
    if (builds < 2 || builds > kLookHistory || h.count < builds)
        return false;
    double sum = 0.0;
    for (int k = 0; k + 1 < builds; ++k)
        sum += TurnBetween(h.jet[HistoryAt(h, k)], h.jet[HistoryAt(h, k + 1)]);
    const double span = h.at[HistoryAt(h, 0)] - h.at[HistoryAt(h, builds - 1)];
    degrees = static_cast<float>(sum);
    perSecond = span > 1e-6 ? static_cast<float>(sum / span) : 0.0f;
    return true;
}
// The model of the game camera's filter at the newest build: the jet's frame turned by the gimbal commanded at each of the last `frames` builds,
// averaged (the rows summed, made a turn again: the back normalized, the up squared to it, the right from them), its gimbal in the newest jet's frame.
// False with fewer builds kept.
inline bool ModelGimbal(const LookHistory& h, int frames, float& yawDeg, float& pitchDeg) {
    if (frames < 1 || frames > kLookHistory || h.count < frames)
        return false;
    double sum[9] = {};
    for (int k = 0; k < frames; ++k) {
        const int i = HistoryAt(h, k);
        float rows[9];
        GimbalRows(FrameOfRows(h.jet[i]), h.yaw[i], h.pitch[i], rows);
        for (int n = 0; n < 9; ++n)
            sum[n] += rows[n];
    }
    float rows9[9];
    for (int n = 0; n < 9; ++n)
        rows9[n] = static_cast<float>(sum[n] / frames);
    float* const back = rows9 + 6;
    float* const up = rows9 + 3;
    if (!Normalize3(back))
        return false;
    const float along = Dot3(up, back);
    for (int n = 0; n < 3; ++n)
        up[n] -= along * back[n];
    if (!Normalize3(up))
        return false;
    Cross3(up, back, rows9);
    return Gimbal(FrameOfRows(h.jet[HistoryAt(h, 0)]), rows9, yawDeg, pitchDeg);
}
// The gimbal commanded the same at each of the last `builds` builds (within kCommandStill). False with fewer kept.
inline bool CommandStillOver(const LookHistory& h, int builds) {
    if (builds < 1 || builds > kLookHistory || h.count < builds)
        return false;
    const int newest = HistoryAt(h, 0);
    for (int k = 1; k < builds; ++k) {
        const int i = HistoryAt(h, k);
        if (!(std::fabs(h.yaw[i] - h.yaw[newest]) <= kCommandStill) || !(std::fabs(h.pitch[i] - h.pitch[newest]) <= kCommandStill))
            return false;
    }
    return true;
}
// The model borne out: at each of the last `frames` builds a residual found under `most` degrees on both axes, and the gimbal commanded the same all
// through (the command still).
inline bool ModelBorneOut(const LookHistory& h, int frames, float most) {
    if (!CommandStillOver(h, frames))
        return false;
    for (int k = 0; k < frames; ++k) {
        const int i = HistoryAt(h, k);
        if (!h.residual[i] || !(std::fabs(h.residualYaw[i]) < most) || !(std::fabs(h.residualPitch[i]) < most))
            return false;
    }
    return true;
}

// The last fresh reading (the view builder's own: ReadRows), for a held one.
struct Held {
    bool have = false;
    float jet[9] = {};
    float yaw = 0.0f, pitch = 0.0f;
};
// A build's reading of the gimbal from the game's camera (rows9: its right, up, back): readable only in the back seat with the jet's frame read and the
// player's own camera (else none, and nothing held). The rows the game built (not left): fresh, kept for holding. The rows the mod left at the build
// before (rowsLeft: the game didn't build them): held, the last fresh reading again, while the jet hasn't moved since it; else left (none read).
inline Rows ReadRows(Held& h, bool readable, bool rowsLeft, const Frame& jet, const float* rows9, float& yawDeg, float& pitchDeg) {
    if (!readable) {
        h.have = false;
        return Rows::kNone;
    }
    float now[9];
    RowsOf(jet, now);
    if (!rowsLeft) {
        if (!Gimbal(jet, rows9, yawDeg, pitchDeg)) {
            h.have = false;
            return Rows::kNone;
        }
        h.have = true;
        for (int i = 0; i < 9; ++i)
            h.jet[i] = now[i];
        h.yaw = yawDeg, h.pitch = pitchDeg;
        return Rows::kFresh;
    }
    if (h.have && RowsStill(h.jet, now)) {
        yawDeg = h.yaw, pitchDeg = h.pitch;
        return Rows::kHeld;
    }
    return Rows::kLeft;
}

// A frame of the look (LookStep): the newest build's, if fresh, and the steering's.
struct LookIn {
    bool fresh = false;        // a new build of the game's camera since the last frame (what follows is its)
    bool frameRead = false;    // the jet's frame read and sound at it
    Frame jet;                 // ... the frame
    double builtAt = 0.0;      // the build's time (s)
    int cameraKind = 0;        // the game's camera at the newest build (viewturn: 1 the player's, 2 scripted)
    bool seated = true;        // ... at the seat (AtSeat: the death's camera leaves it)
    Rows rows = Rows::kNone;   // its rows: fresh, left by the mod (none read), held (ReadRows)
    float cameraYaw = 0.0f, cameraPitch = 0.0f;  // the gimbal read from them (fresh or held)
    bool weapon = false;       // the weapon camera's rows read (camera::GameWeaponRows) ...
    float weaponYaw = 0.0f, weaponPitch = 0.0f;  // ... its gimbal in the jet's frame,
    double weaponAgeMs = 1e9;  // ... that write's age at the build
    bool scripted = false;     // a scripted picture now (the cutscene's)
    bool allowed = false;      // counts may go (the game in front, no scripted moment); LookStep adds the player's own camera
    bool steer = true;         // the back seat's look by the head (jethead 1): the steering runs (else the builds are only noted)
    float targetYaw = 0.0f, targetPitch = 0.0f;  // the head's target (TargetStep)
    int source = kDefaultSource;  // weapon.txt jetmeasure
    double now = 0.0;          // the frame's time (s)
};
struct LookOut {
    bool noted = false;        // the build noted (fresh, its frame read)
    bool turnKnown = false;    // the jet's turn over kCalmBuilds builds known ...
    float turnDegrees = 0.0f, turnRate = 0.0f;  // ... its degrees and degrees a second
    bool calm = false;
    bool predicted = false;    // the model's gimbal at the build
    float predictedYaw = 0.0f, predictedPitch = 0.0f;
    bool residual = false;     // the camera's reading less the model's
    float residualYaw = 0.0f, residualPitch = 0.0f;
    bool borneOut = false;
    bool camera = false;       // the camera's reading taken (fresh, or held: no counts since, or none taken)
    bool heldStale = false;    // a held reading refused: counts sent since the fresh one it holds, not long enough ago (or over the filter's frames before it)
    bool weaponFresh = false;  // the weapon camera's write younger than kWeaponFreshMs
    Reading reading = Reading::kNone;  // what the steering was given ...
    Source used = Source::kCamera;     // ... from which source
    float angleYaw = 0.0f, anglePitch = 0.0f;
    bool allowed = false;      // counts allowed this frame (the game in front, the player's own camera at the seat, no scripted moment)
    bool pitchFree = true;     // the pitch's answers may teach (the yaw within kPitchFreeYaw)
    float pitchHigh = kPitchHigh;
    SteerOut yaw, pitch;
};
struct Look {
    SteerAxis yaw, pitch;
    Sector sector;
    LookHistory history;
    // The camera's last fresh reading: whether no counts had gone for the filter's frames before it (the camera had shown them all), and whether any
    // have gone since (a held reading is that fresh one again: taken only while it still stands).
    int quietBuilds = 1 << 20;  // builds noted since counts last went (none since the look started: no end of them)
    bool haveFresh = false, freshStill = false, sentSinceFresh = false;
};

// What a seat's look starts afresh with (the second build: weapon.txt's first test kept -0.025 degrees a count and 2.000 across a death's reload): the
// seat (its kind), its vehicle (the jet's address) and the player's soldier as the game's server found it (god::SoldierSerial: a new life, a checkpoint's
// load, a level). Any of them changed (the seat left too): everything of the look from the start (LookReset): both axes' degrees a count, their ways,
// commands, rests, stops, the pitch's sector, the builds noted, the held reading.
struct SeatKey {
    Kind kind = Kind::kNone;
    uint32_t vehicle = 0;
    unsigned soldier = 0;
};
inline bool SeatKeyChanged(const SeatKey& was, const SeatKey& now) {
    return was.kind != now.kind || was.vehicle != now.vehicle || was.soldier != now.soldier;
}
inline void LookReset(Look& l) { l = Look{}; }

inline LookOut LookStep(Look& l, const LookIn& in) {
    LookOut out;
    if (in.fresh && in.frameRead) {
        HistoryPush(l.history, in.jet, in.builtAt, l.yaw.command, l.pitch.command);
        out.noted = true;
        out.turnKnown = JetTurnOver(l.history, kCalmBuilds, out.turnDegrees, out.turnRate);
        out.calm = out.turnKnown && out.turnDegrees < kCalmDegrees;
        out.predicted = ModelGimbal(l.history, kModelFrames, out.predictedYaw, out.predictedPitch);
        const int newest = HistoryAt(l.history, 0);
        const float commandYaw = l.history.yaw[newest], commandPitch = l.history.pitch[newest];
        if (l.quietBuilds < (1 << 20))
            ++l.quietBuilds;
        // The camera's reading: fresh (noting whether it had shown every count sent: none for the filter's frames before it), or held while nothing has
        // been sent since that fresh one (the gimbal can't have turned by the counts; the jet hasn't moved: ReadRows).
        bool camera = false;
        if (in.rows == Rows::kFresh) {
            camera = true;
            l.haveFresh = true;
            l.freshStill = l.quietBuilds >= kModelFrames;
            l.sentSinceFresh = false;
        } else if (in.rows == Rows::kHeld) {
            camera = l.haveFresh && l.freshStill && (!l.sentSinceFresh || l.quietBuilds >= kModelFrames + kHeldShown);
            out.heldStale = !camera;
        }
        camera = camera && std::isfinite(in.cameraYaw) && std::isfinite(in.cameraPitch);
        out.camera = camera;
        if (camera && out.predicted) {
            out.residual = true;
            out.residualYaw = mountgun::WrapDegrees(in.cameraYaw - out.predictedYaw);
            out.residualPitch = in.cameraPitch - out.predictedPitch;
            l.history.residual[newest] = true;
            l.history.residualYaw[newest] = out.residualYaw;
            l.history.residualPitch[newest] = out.residualPitch;
        }
        out.borneOut = ModelBorneOut(l.history, kModelFrames, kBorneOut);
        out.weaponFresh = in.weapon && in.weaponAgeMs >= 0.0 && in.weaponAgeMs < kWeaponFreshMs && std::isfinite(in.weaponYaw) &&
                          std::isfinite(in.weaponPitch);
        // Only the player's own camera at the seat, never in a scripted picture, gives a reading at all (the first build's, and never the death's camera
        // once it leaves the seat).
        if (in.cameraKind == 1 && in.seated && !in.scripted) {
            switch (SourceOf(in.source)) {
            case 0:
                if (camera) {
                    out.used = Source::kCamera;
                    out.angleYaw = in.cameraYaw, out.anglePitch = in.cameraPitch;
                    out.reading = out.calm ? Reading::kTrusted : Reading::kUntrusted;
                }
                break;
            case 2:
                if (out.weaponFresh) {
                    out.used = Source::kWeapon;
                    out.angleYaw = in.weaponYaw, out.anglePitch = in.weaponPitch;
                    out.reading = out.calm ? Reading::kTrusted : Reading::kUntrusted;
                }
                break;
            default:
                if (camera && (out.calm || !out.residual)) {
                    out.used = Source::kCamera;
                    out.angleYaw = in.cameraYaw, out.anglePitch = in.cameraPitch;
                    out.reading = out.calm ? Reading::kTrusted : Reading::kUntrusted;
                } else if (camera) {
                    // The command (the gimbal as this build shows it) plus what the camera reads past the model's prediction.
                    out.used = Source::kModel;
                    out.angleYaw = commandYaw + out.residualYaw;
                    out.anglePitch = commandPitch + out.residualPitch;
                    out.reading = out.borneOut ? Reading::kTrusted : Reading::kUntrusted;
                }
                break;
            }
        }
    }
    if (!in.steer)
        return out;
    // Counts only with the player's own camera at the seat (never while a scripted one is drawn, nor the death's camera away from the seat), the game in
    // front, no cutscene.
    out.allowed = in.allowed && in.cameraKind == 1 && in.seated && !in.scripted;
    out.yaw = SteerStep(l.yaw, in.targetYaw, -kYawMost, kYawMost, out.angleYaw, out.reading, in.now, out.allowed, YawRules());
    // (The pitch's upper limit by the sector the target and the camera are both in, the camera's yaw taken only from a trusted reading: SectorStep.)
    out.pitchHigh = SectorStep(l.sector, in.targetYaw, out.angleYaw, out.reading == Reading::kTrusted);
    out.pitchFree = std::fabs(l.yaw.command) <= kPitchFreeYaw && (out.reading != Reading::kTrusted || std::fabs(out.angleYaw) <= kPitchFreeYaw);
    out.pitch = SteerStep(l.pitch, in.targetPitch, kPitchLow, out.pitchHigh, out.anglePitch, out.reading, in.now, out.allowed, PitchRules(),
                          l.yaw.command, out.pitchFree);
    if (out.yaw.counts || out.pitch.counts) {
        l.quietBuilds = 0;
        l.sentSinceFresh = true;
    }
    return out;
}

// ------------------------------------------------------------------ the buttons ------------------------------------------------------------------

// The left stick flicked: past kFlickPress along one way (the larger of its two), then back under kFlickRest before the next. Up is nothing.
constexpr float kFlickPress = 0.7f, kFlickRest = 0.3f;
enum class FlickWay : int { kNone = 0, kLeft, kRight, kDown, kUp };
struct Flick {
    bool armed = true;
};
inline FlickWay FlickStep(Flick& f, float x, float y) {
    if (!std::isfinite(x) || !std::isfinite(y))
        x = y = 0.0f;
    const float length = std::sqrt(x * x + y * y);
    if (!f.armed) {
        if (length < kFlickRest)
            f.armed = true;
        return FlickWay::kNone;
    }
    const float ax = std::fabs(x), ay = std::fabs(y);
    if (ax < kFlickPress && ay < kFlickPress)
        return FlickWay::kNone;
    f.armed = false;
    if (ax >= ay)
        return x < 0.0f ? FlickWay::kLeft : FlickWay::kRight;
    return y < 0.0f ? FlickWay::kDown : FlickWay::kUp;
}
// The weapon key a flick presses: left 1, right 2, down 3; up none (0).
inline int WeaponKeyOf(FlickWay w) { return w == FlickWay::kLeft ? 1 : w == FlickWay::kRight ? 2 : w == FlickWay::kDown ? 3 : 0; }

// The controllers in a jet seat, this frame: the triggers' pulls (0-1), the left stick's click and its place.
struct ButtonsIn {
    float rightTrigger = 0.0f, leftTrigger = 0.0f;
    bool leftClick = false;
    float leftX = 0.0f, leftY = 0.0f;
};
struct Buttons {
    Kind kind = Kind::kNone;
    bool fire = false, left = false, click = false;
    bool fireHeldOff = false, leftHeldOff = false;  // pulled already as the seat began: nothing till let go
    bool clickHeldOff = false;
    Flick flick;
};
struct ButtonsOut {
    bool fire = false;       // the left mouse button down (EIAFire), both seats
    bool zoom = false;       // the right mouse button down (EIAZoom), the pod seat
    bool flares = false;     // X tapped (FireCountermeasure), the back seat: once a pull
    int weaponKey = 0;       // 1, 2 or 3 tapped (a flick), both seats
    bool camera = false;     // C tapped (EIAToggleCamera), the pod seat: once a click
};
// Both triggers 0.6 to press, under 0.4 to let go. A trigger or click already down as the seat begins (or changes) waits to be let go first; a stick
// already pushed waits to come back to its middle.
inline ButtonsOut RouteButtons(Buttons& b, Kind k, const ButtonsIn& in) {
    ButtonsOut out;
    const float rt = std::isfinite(in.rightTrigger) ? in.rightTrigger : 0.0f, lt = std::isfinite(in.leftTrigger) ? in.leftTrigger : 0.0f;
    if (k != b.kind) {
        b = Buttons{};
        b.kind = k;
        b.fireHeldOff = rt >= 0.4f;
        b.leftHeldOff = lt >= 0.4f;
        b.clickHeldOff = in.leftClick;
        b.flick.armed = std::sqrt(in.leftX * in.leftX + in.leftY * in.leftY) < kFlickRest;
    }
    if (k == Kind::kNone)
        return out;
    if (rt < 0.4f)
        b.fireHeldOff = false;
    if (lt < 0.4f)
        b.leftHeldOff = false;
    if (!in.leftClick)
        b.clickHeldOff = false;
    const bool fire = !b.fireHeldOff && rt > (b.fire ? 0.4f : 0.6f);
    const bool left = !b.leftHeldOff && lt > (b.left ? 0.4f : 0.6f);
    const bool click = !b.clickHeldOff && in.leftClick;
    out.fire = fire;
    if (k == Kind::kBack)
        out.flares = left && !b.left;
    else
        out.zoom = left;
    out.camera = k == Kind::kPod && click && !b.click;
    out.weaponKey = WeaponKeyOf(FlickStep(b.flick, in.leftX, in.leftY));
    b.fire = fire, b.left = left, b.click = click;
    return out;
}

// The right stick as the pad's right stick (pad.cpp: XInput's thumb, -32767..32767; y up positive): nothing inside kLookRest, then from the game's own
// dead zone (kGameDeadZone: the pad map's 0.15, 2026-12-18) to its whole as the stick goes from there to its edge, so a small push turns slowly rather
// than not at all; unturned (the stick's own way, never the head's).
constexpr float kLookRest = 0.12f, kGameDeadZone = 0.15f;
inline void LookStick(float x, float y, short& sx, short& sy) {
    sx = sy = 0;
    if (!std::isfinite(x) || !std::isfinite(y))
        return;
    const float length = std::sqrt(x * x + y * y);
    if (!(length > kLookRest))
        return;
    const float past = mountgun::Clamp((length - kLookRest) / (1.0f - kLookRest), 0.0f, 1.0f);
    const float scale = (kGameDeadZone + (1.0f - kGameDeadZone) * past) / length * 32767.0f;
    sx = static_cast<short>(mountgun::Clamp(x * scale, -32767.0f, 32767.0f));
    sy = static_cast<short>(mountgun::Clamp(y * scale, -32767.0f, 32767.0f));
}

}  // namespace jetseat
