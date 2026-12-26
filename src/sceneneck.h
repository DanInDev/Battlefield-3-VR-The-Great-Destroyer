#pragma once
// In a scene his own neck is behind him, never before his eyes (weapon.txt "sceneneck 1", on without a line; 0: as before it). docs/research/scene-hands.md.
//
// The rope down the building in Night Shift (2026-12-22, 22:01:46.7 to 22:02:00.5): from the ninth second on the player looked into the open collar of his own vest, his
// boots hanging below it. The game's own clip of it (427 pictures) says why. He goes down head first: its camera looks straight down for seven seconds, his body over
// and behind it, never in its picture. The headset's picture leaves a scene's pitch and roll out (viewturn.h MakeLevel: the horizon stays level) and keeps only the way
// it faces, and that way came out wrong by half a turn: as he turns himself over at the edge the camera is upside down for half a second, its forward along the ground then
// points back past his feet, and straight ahead was brought there. From then on straight ahead was his own chest, 27 cm off and 20 above the eye, and at the bottom
// the picture jumped half a turn again. Three things put it right:
//   Way (MakeLevel, Level::upright)   the camera's own way counts for nothing while it's upside down: straight ahead goes on by the camera's own turn about the upright, as it does looking
//                                     straight down already.
//   Step   every camera of the player's in the game's scenes stands 16 cm above and 12 before the root of his neck (all of its 140 clips of them, to the millimetre), so
//          where his neck is follows from the camera alone. With his neck as high as the eye or higher, the camera steeper than 60 degrees down and his neck before the
//          beam (kBeside), straight ahead is brought round till the neck is straight behind, 240 degrees a second at the most, and stays there till he's upright.
//          Of the campaign's scenes that's this rope, the ropes down the lift's shaft (Operation Guillotine's level, three clips) and 16 s near the end of the last fight.
//   Keep   there the head's own way since the scene's start is taken off (eased over a quarter of a second): the eye exactly where the game's camera is in him, only the
//          turning free. In the other scenes with his body in them the head moves as before, but past kInto towards the root of his neck less and less, never kIntoMost.
// And there his chest and his legs aren't drawn, in colour or depth: what of them could be seen is the inside of a collar 20 cm from the eye. His arms are, to the
// shoulder (kSleeveRuns, kDepthRuns): the arms alone, as play has them, alike in both eyes. The Marines' body; Dima has a rule of his own for it (dimabody.h).
//
// "sceneneck 2": the head's way taken off in every scene with his body in it. Pure, header only: sceneneckrun.h runs it, tools/scenenecktest.cpp tests it.

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace sceneneck {

enum class Mode : int { kOff = 0, kOn = 1, kStill = 2 };
constexpr Mode kDefault = Mode::kOn;

constexpr float kDown = 0.16f, kBack = 0.12f;  // the root of his neck from the camera (metres, in the camera's own frame)
constexpr float kLevelWith = -0.02f;           // his neck this far below the eye or higher
constexpr float kUpright = -0.10f;             // ... and past this he's upright again
constexpr float kSteep = 0.5f, kFlat = 0.6f;   // the camera's back row's length along the ground: 60 degrees down, 53 again
constexpr float kAside = 0.08f;                // his neck so far off to a side at least, or it has none
constexpr float kBeside = 1.309f;              // 75 degrees from straight behind
constexpr float kSure = 0.08f;                 // seconds on end
constexpr float kFast = 4.18879f;              // 240 degrees a second ...
constexpr float kFaster = 30.0f;               // ... come to in a seventh of one (radians a second, each second)
constexpr float kNear = 9.2f;                  // ... and a share of what's left of the way: gone to a third of it in a ninth of a second
constexpr float kEase = 4.0f;                  // Keep's: a quarter of a second
constexpr float kInto = 0.04f, kIntoMost = 0.08f;  // metres towards his neck, in any other scene: free, and what a longer way there comes to

// Where the root of his neck is from the eye, by the camera's rows as the game made them (right, up, back).
inline void Neck(const float* rows, float* out) {
    for (int i = 0; i < 3; ++i)
        out[i] = -kDown * rows[3 + i] + kBack * rows[6 + i];
}

struct State {
    float sure = 0.0f;   // seconds
    bool on = false;     // his neck held behind
    float speed = 0.0f;  // radians a second
    float share = 0.0f;  // of the head's way taken off
    float guard = 0.0f;  // of what's past kInto taken off
    float neck[3] = {};
    bool known = false;
    float turned = 0.0f;  // radians, since it came on
};
// Once a build of the views (dt: seconds since the last), its scripted camera's level way (back: the level back row's x and z, made over) and rows as made; taken: it had one. mine: his own body is in the scene.
inline void Step(State& s, bool taken, bool mine, const float* rows, float* back, float dt) {
    if (!taken || !mine) {  // (play's again, another's scene, or his body gone from it: Keep's shares eased off, never dropped at once)
        s.on = s.known = false, s.sure = 0.0f, s.speed = 0.0f;
        return;
    }
    Neck(rows, s.neck);
    s.known = true;
    const float ground = std::sqrt(rows[6] * rows[6] + rows[8] * rows[8]), aside = std::sqrt(s.neck[0] * s.neck[0] + s.neck[2] * s.neck[2]);
    const bool down = rows[7] > 0.0f;
    if (s.on && (!down || s.neck[1] < kUpright || ground > kFlat))
        s.on = false;
    if (!down || aside < kAside || s.neck[1] < kLevelWith || ground >= kSteep) {
        if (!s.on)
            s.sure = 0.0f, s.speed = 0.0f;
        return;
    }
    const float x = -back[0], z = -back[1], toX = -s.neck[0] / aside, toZ = -s.neck[2] / aside;  // straight ahead now, and with the neck behind
    const float off = std::atan2(z * toX - x * toZ, x * toX + z * toZ);
    if (!s.on) {
        s.sure = std::fabs(off) > kBeside ? s.sure + dt : 0.0f;
        if (s.sure < kSure)
            return;
        s.on = true, s.speed = 0.0f, s.turned = 0.0f;
    }
    s.speed = std::min({s.speed + kFaster * dt, kFast, std::fabs(off) * kNear + 0.07f});
    const float most = s.speed * dt, turn = std::clamp(off, -most, most), c = std::cos(turn), n = std::sin(turn);
    s.turned += std::fabs(turn);
    back[0] = -(x * c + z * n), back[1] = -(z * c - x * n);
}
// The head's way in the room as it moves the scene's cameras (metres, the world's axes), once a build after Step; scripted: this build's camera is a scene's. The scene over,
// what was held of it is given back over a quarter of a second (headmove.h goes on by the scene's rule for half a one).
inline void Keep(State& s, Mode mode, float* move, bool scripted, float dt) {
    const bool here = scripted && s.known;
    const float step = kEase * dt, wanted = here && (s.on || mode == Mode::kStill) ? 1.0f : 0.0f;
    s.share = std::clamp(s.share + std::clamp(wanted - s.share, -step, step), 0.0f, 1.0f);
    s.guard = std::clamp(s.guard + (here ? step : -step), 0.0f, 1.0f);
    const float length = std::sqrt(kDown * kDown + kBack * kBack);
    const float into = (move[0] * s.neck[0] + move[1] * s.neck[1] + move[2] * s.neck[2]) / length;
    const float soft = kInto + (kIntoMost - kInto) * (1.0f - std::exp(-std::max(into - kInto, 0.0f) / (kIntoMost - kInto)));
    if (into > kInto)
        for (int i = 0; i < 3; ++i)
            move[i] -= s.guard * (into - soft) * s.neck[i] / length;
    for (int i = 0; i < 3; ++i)
        move[i] *= 1.0f - s.share;
}

// ---- What's drawn of him with his neck behind and over the eye ----
struct Run {
    int first, count;
};
#include "sceneneck_runs.inc"
struct Kept {
    bool his = false;  // a draw with his chest or his legs in it
    const Run* runs = nullptr;
    int count = 0;
};
constexpr Kept KeptOf(uint32_t count, uint32_t start, int32_t base) {
    if (base != 0)
        return {};
    if (count == 8529 && start == 0)
        return {true, kSleeveRuns, static_cast<int>(sizeof(kSleeveRuns) / sizeof(kSleeveRuns[0]))};
    if (count == 21189 && start == 28806)
        return {true, kDepthRuns, static_cast<int>(sizeof(kDepthRuns) / sizeof(kDepthRuns[0]))};
    if (count == 4506 && start == 8529)  // (his legs, their colour)
        return {true, nullptr, 0};
    return {};
}

}  // namespace sceneneck
