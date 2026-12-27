#pragma once
// The judge of the solid world in the game (solidjudge.h has what it looks for and how; docs/research/solid-judge.md): hands.cpp shows it each picture's gun and gloves as they're drawn and as
// the hands have them, ground.cpp's step lends it its rays, and it says what it found: a line a second at most, a summary, and every picture to build\solidjudge\<date>_<time>.bin.
// It changes nothing. weapon.txt: "solidjudge 0/1/2" (off without a line; 1 every picture, 2 every third, for playing). Off, On() is one relaxed load and nothing else here is reached.

#include <atomic>
#include <cstdint>

namespace skin {
struct HandTargets;
}
namespace gunprofile {
struct Profile;
}

namespace solidjudgerun {

inline std::atomic<int> g_level{0};
inline bool On() { return g_level.load(std::memory_order_relaxed) != 0; }

// weapon.txt's whole text before its reader's lines (null: no file): its own line taken out. The drawing thread's, as all that follows.
void ReadWord(char* text);

// This picture's gun (0), left (1) or right glove (2) where the hands have it, before the solid world moves it (the head's space; the gun's own space, the gloves' bind space).
void Wanted(int thing, uint32_t serial, const float* pose);

// The picture as it goes to the draws.
struct In {
    uint32_t serial = 0;                                   // hands::Update's count: one missed, and everything starts afresh
    float seconds = 0.0f;
    const float *headPose = nullptr, *fromHead = nullptr;  // the head -> the room, and back
    bool scene = false;                                    // a scripted moment: not judged
    const skin::HandTargets* hands = nullptr;              // null: nothing of the mod's drawn
    const float* gun = nullptr;                            // the gun really in the hands, its space -> the head's; null: none
    const char* shape = nullptr;                           // gunshape.h's, loaded
    const gunprofile::Profile* profile = nullptr;
    bool busy = false;                                     // a hand at its magazine or its handle
    bool onGun[2] = {};                                    // each hand on the gun (its front, its grip, its handle, its magazine): goes where that goes
    uint32_t self = 0;                                     // the player's own body in the game's physics
};
void Step(const In& in);

// How far that thing (0 to 2, as above) was kept from where the hands had it when last drawn (the head's space, m): what solidfuzz.h presses by. False: off, or it isn't there.
bool Held(int thing, float (&out)[3]);
#ifdef SOLIDJUDGE_TEST
inline double g_testClock = 0.0;  // tools/solidjudgetest.cpp's own time (seconds; 0: the real one)
inline void (*g_testRecord)(const void* record) = nullptr;  // each picture's solidjudge::Record as it's closed
#endif

}  // namespace solidjudgerun
