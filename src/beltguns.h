#pragma once
// The belt fed guns' small repairs of 2026-12-23, their words and their lines in the log: what hangs on the feed cover goes up with it (lidmounts.h, "lidrides");
// an empty box or magazine pulled off stays off (emptymag.h, "emptystays"); a player who doesn't know the cover comes first is told (lidsign.h, "lidsign").
// The rules are in the pure headers; this keeps what weapon.txt says and says once what was seen.

namespace handmag {
struct Frame;
struct Result;
}
namespace lidsign {
struct Seen;
}

namespace beltguns {

// weapon.txt's words, their lines taken out of the text; null: as with no line.
void ReadWords(char* text);

// "lidrides": the game's own places on a cover are known.
bool LidRides();
// This gun has such a cover (and the word is on).
bool LidRides(unsigned body);
// A draw's bone tried against the lifted cover (both on the gun's frame): whether it hangs there, said once a launch for each draw; the PKP's leaf not there, said too.
bool OnLid(unsigned body, unsigned count, unsigned start, const float* lidOnFrame, const float* boneOnFrame, bool first);

// "emptystays": an empty magazine or box pulled off by hand isn't taken home before it has been well away (emptymag.h). Said once for each: it would have been.
bool EmptyStays();
void SayStays(const char* who);

// "lidsign": the cover and the box as handmag's step has just had them (hands.cpp, each frame it runs), and what was seen since the last call (tutorial_run.cpp's
// step, later in the same frame; nothing seen: no such gun).
void SeeLid(const handmag::Frame& f, const handmag::Result& r);
lidsign::Seen TakeLid();

}  // namespace beltguns
