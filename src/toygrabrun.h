#pragma once
// weapon.txt "loosegrab" in the game, the toy dinosaur's part (src/toygrab.h has its rules, docs/research/loosegrab.md): skin.cpp tells it of the toy's draws and
// draws it where this says, hands.cpp gives it the hands and the loose things' frame. Off: one relaxed read, nothing else reached.

#include <atomic>
#include <cstdint>

#include "loose.h"
#include "togetherpolicy.h"
#include "toygrab.h"

namespace toygrabrun {

extern std::atomic<int> g_mode;  // 0 off, 1 all of loosegrab, 2 the toy alone, 3 all but the pushing and carrying of the game's own things
inline bool On() { return togetherpolicy::On(togetherpolicy::Feature::kSolidWorld) && g_mode.load(std::memory_order_relaxed) != 0; }
inline bool Things() { return togetherpolicy::On(togetherpolicy::Feature::kSolidWorld) && g_mode.load(std::memory_order_relaxed) % 2 != 0; }  // (the small things the game moves: loosethingsrun.h)
// From the whole of weapon.txt (null: no file): its line blanked, so no other word sees it.
void ReadWord(char* text);

// ---- Its draws (skin.cpp, the thread that draws) ----
// A per-draw block just uploaded: whether it's the toy's by its place, so that all of it is to be kept (data: at least three rows).
bool WantsWhole(const void* data);
// One of its draws, rows its place in the world (null: not known, why). frame: skin.cpp's count.
void Note(const float* rows, const char* why);
// Its near colour draw as the game sent it is kept (block: the game's whole per-draw block).
void Kept(const void* block);
bool LeftOut(uint32_t frame);
struct Drawn {
    int hand = -1;               // in that hand (hold: its place on the palm's bone; bone and origin: where that was last, for a hand not drawn now), else lying
    float hold[12] = {};
    float bone[12] = {};         // lying: loose.h's place, with its origin
    int origin[3] = {};
    float block[toygrab::kMatrices * 12] = {};
};
bool DrawNow(Drawn& out);
void Drew(uint32_t frame, bool colour, int draws, const char* why);

// ---- The hands (hands.cpp, at Present) ----
struct HandIn {
    bool tracked = false, read = false, empty = false, down = false;  // down: the arm reached down at the floor
    float grip[12] = {}, glove[12] = {};                              // its grip, its glove as the controller puts it (the room)
    float squeeze = 0.0f;
};
struct HandsIn {
    float dt = 0.0f;
    bool scene = false;
    bool world = false;  // the room into the world known
    float roomToArms[12] = {};
    int origin[3] = {};
    HandIn hand[2];
};
void Hands(const HandsIn& in, bool (&busy)[2]);  // busy: that hand's squeeze is the toy's
bool Holding(int hand);
bool GripTable(int side, float (*table)[12], float& share);  // its fingers there (the left's layout), in by share
// The one in the hand held out of the floor and the walls, in the picture alone (charges::HoldOut's way). have: lift holds what the solid world moved already.
bool HoldOut(const float fromHead[12], float lift[3][3], bool have);
void BeforeStep(const loose::Frame& f);
void AfterStep(const loose::Result& r, const loose::Frame& f);
inline constexpr int kLooseKind = 20;  // loose.h's kind: none of skin.cpp's LooseKind, casings.h's, leverfeel.h's
void Clear();                          // a new life, a checkpoint, another level: the game's again

}  // namespace toygrabrun
