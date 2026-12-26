#pragma once

// The pretend headset's (tools/pretendxr.cpp) own block of shared memory, "Local\bf3vr_pretend2": a test's program writes what the pretend player does
// (the headset's state, the head, both controllers with their grips, triggers, sticks and buttons), the runtime writes back what the game did with it
// (frames, buzzes). With nobody writing, the headset lies asleep (state 3) and no controller is there: what a film with the stand-in has always had.
// Places in metres and quaternions (x y z w) in the runtime's LOCAL space: y up, -z ahead, the origin where a player's eyes are as the game starts.

#include <cstdint>

namespace pretendxr {

constexpr const wchar_t* kName = L"Local\\bf3vr_pretend2";
// A process whose environment has this word has the block it names instead: tools/pretendxrtest.cpp's, so that the test never wakes the headset of a game
// that runs beside it (it did on 2026-12-16 23:26, states 4 and 5 for 17 ms in the middle of a film: the film script stopped, as if somebody were there).
constexpr const wchar_t* kNameWord = L"BF3VR_PRETEND_BLOCK";
constexpr uint32_t kMagic = 0x31525850;  // "PXR1"
// More such words, read as the instance is made; without them the headset is what it always was (tools/buzzxrtest.cpp: every controller in turn).
constexpr const wchar_t* kProfileWord = L"BF3VR_PRETEND_PROFILE";  // the controllers' interaction profile (the Steam Frame's)
constexpr const wchar_t* kRuntimeWord = L"BF3VR_PRETEND_RUNTIME";  // what the runtime calls itself
constexpr const wchar_t* kRefuseWord = L"BF3VR_PRETEND_REFUSE";    // paths it doesn't know, a ';' between two: a suggestion with one in it is refused whole,
                                                                   // as the specification has it; an interaction profile's: each suggestion for it
constexpr const wchar_t* kUnboundWord = L"BF3VR_PRETEND_UNBOUND";  // paths a binding the player saved leaves out: taken, and bound to nothing
constexpr const wchar_t* kSilentWord = L"BF3VR_PRETEND_SILENT";    // "1": no source named for an output, SteamVR's way
constexpr const wchar_t* kLeastWord = L"BF3VR_PRETEND_LEAST";      // ms: a motor that gives nothing for a shorter pulse (Pulses' felt)

// Buttons, each hand's own.
enum Button : uint32_t {
    kA = 1u << 0,
    kB = 1u << 1,
    kX = 1u << 2,
    kY = 1u << 3,
    kMenu = 1u << 4,
    kView = 1u << 5,
    kStickClick = 1u << 6,
    kStickTouch = 1u << 7,
    kDpadUp = 1u << 8,
    kDpadDown = 1u << 9,
    kDpadLeft = 1u << 10,
    kDpadRight = 1u << 11,
};

struct Pose {
    float place[3];
    float turn[4];  // x y z w
};

#pragma pack(push, 4)
struct Block {
    uint32_t magic;        // kMagic once the runtime (or the test's program) has made it
    uint32_t size;         // sizeof(Block)
    volatile int32_t turn;  // odd while it's being written: read again
    int32_t state;         // 3 the headset asleep, 4 its picture seen, 5 worn (the controllers read only then);
                           // 7 the link lost: the session told so (LOSS_PENDING) and nothing after it till a new one is made
    float hz;              // the headset's refresh: no more frames a second than this (0: 72)
    int32_t beats;         // 1: a frame late for its beat waits for the next one (as a real headset's), 0: it goes on at once
    Pose head;
    Pose grip[2];  // left, right
    Pose aim[2];
    float linear[2][3];   // metres a second
    float angular[2][3];  // radians a second
    int32_t tracked[2];
    float squeeze[2], trigger[2];
    float stick[2][2];
    uint32_t buttons[2];
    // Written by the runtime.
    int32_t frames;       // frames handed over since the session was made
    int32_t buzzes[2];    // buzzes asked for
    float buzz[2];        // the last one's strength
    int32_t stateNow;     // the session's state as the game was last told it
    int64_t displayTime;  // the last frame's display time, ns
};
// The pulses themselves, the newest last (its block's name with "_pulses" at its end: Block stays what other programs write).
constexpr int kPulsesKept = 64;
struct Pulse {
    int32_t hand;                      // 0 left, 1 right
    float seconds, amplitude, hertz;   // as asked for
    int64_t at;                        // when, ns
    int32_t felt;                      // long enough for this motor
};
struct Pulses {
    int32_t count;  // since the block was made: the newest is pulse[(count - 1) % kPulsesKept]
    Pulse pulse[kPulsesKept];
};
#pragma pack(pop)

}  // namespace pretendxr
