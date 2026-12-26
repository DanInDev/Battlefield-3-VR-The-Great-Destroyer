#pragma once

// The mod's own sounds made inside the mod (2026-12-22, the owner: "make sure sounds work for everyone who downloads the build"): every clip of the table
// (src/soundtable.h) cut from the player's own copy of the game on the player's own PC, by a thread of the mod's own while the game runs. No other
// program is started, so there's none a virus scanner could take away: until then build\gamesounds.exe did it, and where it was blocked every one of the
// mod's sounds was silent. How: the game's catalogue is read through once for the keys of the chunks wanted (src/soundaddr.h: which bytes), each chunk
// read and proved by its SHA-1 (src/gamefiles.h), decoded and cut (src/xasclip.h), the clips bit for bit the ones gamesounds.exe made. They're played
// from memory (about 8 MB, all of them), and kept as files for the next start where there's a folder to write (src/soundkeep.h), each checked at every start. The pieces of the game's meshes the mod draws itself (src/ownmag.h: the MP7's magazine) are cut the same way.
//
// In this order: a clip asked for that isn't there yet; the gun's in the hands; the shared ones (the empty trigger, a gun taken and put away, the M9's);
// every magazine, handle and bolt; the rest; the pieces.
//
// The mod starts no program for any of it, and there's no other way: what can't be made is silent, and said.

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "ownmag.h"

namespace soundmake {

using Bytes = std::vector<uint8_t>;  // a clip's samples: 16 bits, one channel, 48 kHz

// What the maker is given: the player's folders, who is told, and a test's hands in it (null in the game).
struct Setup {
    std::wstring game;                    // bf3.exe's folder
    std::wstring mod;                     // the mod's build folder
    void (*line)(const char*) = nullptr;  // a line of the launch report
    void (*warn)(const char*) = nullptr;  // ... a problem's
    void (*log)(const char*) = nullptr;   // the mod's own log
    void (*made)() = nullptr;             // after each wave: clips may have come (the sounds' thread woken)
    unsigned outputWaitMs = 30000;        // the sentence waits so long for the output's name
    bool keep = true;                     // the clips read from where an earlier start kept them, and kept for the next
    // A test's: before each wave (its number; it may fault or wait), after each piece read, and the SHA-1 not asked (damaged bytes let through).
    void (*onWave)(int number) = nullptr;
    void (*onRead)(uint32_t bytes) = nullptr;
    bool checkSha = true;
};

// How it went, for the log and the tests.
struct Tally {
    int clips = 0, ready = 0, failed = 0;  // of the table's
    int made = 0, kept = 0;                // ... made in this start, and kept from an earlier one
    int written = 0, aside = 0;            // files written for the next start; others' waves moved to "replaced" for them
    bool saved = false;                    // the keeping is through
    int faults = 0;                        // waves whose reading faulted (each failed alone)
    uint64_t read = 0, held = 0, peak = 0; // bytes: read from the game's files, held by the clips, held at the most with everything on the way
    double firstSeconds = -1.0, seconds = -1.0;  // from Begin till the first clips were there, and till it was through (-1: not yet)
    std::string words;                     // the sentence's first half, once it's through
};

class Maker {
public:
    Maker();
    ~Maker();  // (a test's: its thread stopped and waited for. The mod's own is never destroyed)
    Maker(const Maker&) = delete;
    Maker& operator=(const Maker&) = delete;

    void Begin(const Setup& setup);  // once: its thread starts, nothing is waited for
    void Stop();                     // stopped after the wave it's at, and waited for
    bool Wait(unsigned ms);          // till it's through (a test's)

    bool Known(const char* name) const;  // one of the table's, there or still coming (not one that can't be made)
    bool Ready(const char* name) const;  // ... there now
    void Ask(const char* name);          // wanted now: ahead of the others
    std::shared_ptr<Bytes> Get(const char* name) const;  // its samples, null while it isn't there
    double Loudest(const char* name) const;  // the loudest 50 ms (dB) of its own gun's whole waves at the cuts' gain, of those read so far (handlevels.h)
    void HeldGun(const char* shape);     // the gun in the hands (skin::HeldShape), each frame: its clips first
    bool Part(const ownmag::Part& part, std::vector<uint8_t>& vertices, std::vector<uint8_t>& indices, std::string& said) const;
    bool PartsMaking() const;            // a piece may still come
    void OnOutput(const char* device);   // the output the sounds play on, for the sentence
    Tally Now() const;

private:
    struct State;
    std::unique_ptr<State> s_;
};

// ---- The mod's one ----
// At the mod's start (sounds::MakeMissing).
void Begin(const Setup& setup);
bool Inside();  // begun: the clips are made here
bool Known(const char* name);
bool Ready(const char* name);
void Ask(const char* name);
std::shared_ptr<Bytes> Get(const char* name);
double Loudest(const char* name);
void HeldGun(const char* shape);
bool Part(const ownmag::Part& part, std::vector<uint8_t>& vertices, std::vector<uint8_t>& indices, std::string& said);
bool PartsMaking();
void OnOutput(const char* device);
int Count();  // how many are there

// weapon.txt's text at a read (skin.cpp's ReadWeaponSelection; null: no file): a line of the old word "soundsinside" taken out of it (the reader's chain would
// take it for "sound"), said once.
void ReadWords(char* text);

}  // namespace soundmake
