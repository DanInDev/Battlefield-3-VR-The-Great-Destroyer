#pragma once

#include <cstdint>

namespace knifestrike {
struct State;
struct In;
struct Out;
struct Back;
}
namespace knifehit {
struct Man;
}

// A knife's real swing's other half (knifehit.h: weapon.txt "knifeswing 1" and its parts "knifebody", "knifebones", "knifewall", "knifepush", "knifefast"; "knifeimpulse", "knifetakedown"): the blade
// against the soldiers' own bodies, never through a wall, his body moved the way of the swing, the game's hit as the blade lands. hands.cpp's
// KnifeStrikeStep runs it round knifestrike.h's step, all on the frame's thread. Off: a load or two a frame.
namespace knifereact {

// skin.cpp's reader. A "knifeswing" line's mode, and whether its rest says "prompts" (as it was before 2026-12-21: the stab prompts alone): true when
// it's the whole of the real swings (the reader turns knifestrike on, unless a "knifestrike" line of its own says otherwise).
bool WordSwing(int mode, bool promptsOnly);
// A line of one of the parts' words: true when it was one.
bool Word(const char* line);
// The file read (or none there): sawSwing whether it had a "knifeswing" line. True when it had none and the swings are on by default (knifehit.h
// kOnByDefault): the reader then turns them on as "knifeswing 1" would.
bool WordsEnd(bool sawSwing);

// Once a frame whatever the hands do (hands.cpp's Update, before any of its returns): the knife's own numbers changed for a strike given back in time.
void Always();
// How long after its press the knife's hit is let go now, seconds (the log's).
float HitAfter();
// Whether the strike just handed to the tap is one for the game's melee key in place of its Fire (weapon.txt "knifetakedown 1": struck from behind).
bool MeleeKey();

// Once a frame before the step, the mode off too (what was begun is finished): the struck soldier's push, the aim at him moved with him, the knife's
// own shot's time given back.
void Frame(knifestrike::State& s, const knifestrike::In& in);
// One of the step's casts as it came back (serial: SweepBack's answer in b): the cast to a soldier's body met is that contact, clear or with a wall
// before it; a soldier met by a cast of the step's own waits for one (b not back yet).
void Answer(knifestrike::State& s, int pending, knifestrike::Back& b, const knifestrike::In& in);
// The k-th point of the soldier met to aim the hit at instead of b's, outside the aim's limit; false: no more, or none of these.
bool AimPoint(const knifestrike::Back& b, int k, float* point);
// After the step: this frame's blade against the bodies near, while a swing is on that has struck nothing yet.
void Blade(knifestrike::State& s, const knifestrike::In& in);
// A strike made (hands.cpp hands it to the tap), and whether its tap pressed.
void Struck(const knifestrike::Out& o, const knifestrike::In& in);
void Pressed(bool pressed);

// For the stab (stabkillrun.cpp), whatever these words say: the living soldiers within 4 m of the eye, never the player's own (their number; feetShare:
// knifehit::BodyOf's), one of them as he is now, the vtable of his bones' capsules (0: not to be read), the same man as the game draws him with the vtable
// of his bones' capsules there (0: none now), and the knife's shot let go fast for a press now (that one never with "knifefast 0").
int NearMen(const float* eye, uint64_t nowMs, knifehit::Man* out, int most, float* feetShare);
bool ReadMan(uint32_t entity, knifehit::Man& out);
uint32_t ManBones(uint32_t entity);
uint32_t DrawnMan(const knifehit::Man& m, knifehit::Man& drawn);
// A soldier known to be on the player's own side: a swing that meets him presses nothing (the game answers with FRIENDLY FIRE WILL NOT BE TOLERATED!).
bool OwnSide(uint32_t entity);
// A living enemy within so many metres of the player's own soldier, on his floor or a step off it (the tips': tutorial_run.cpp). Some 0.1 ms: not every frame.
bool FoeNear(float metres);
// The living soldiers within so many metres of a place (the thrown knife's: knifethrown.inl), never the player's own; feetShare as NearMen's.
int MenAbout(const float* at, float metres, knifehit::Man* out, int most, float* feetShare);
void HitFast(uint64_t nowMs);

}  // namespace knifereact
