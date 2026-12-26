#pragma once
// The brass of the gun in the hands, heard where it lands (brass.h: weapon.txt "casingclink 0/1 [volume]", on without a line; "casingclinklog 1";
// "casingground <physics material> <ground>"), in the game. docs/research/casings.md.

namespace loose {
struct Frame;
struct Result;
}  // namespace loose

namespace brassrun {

// The reader's: the whole file's text ("" none), and whether a line is one of these words', for the chain to pass over.
void ReadWords(const char* text);
bool Taken(const char* line);

// hands.cpp StepLoose's, once a frame with its frame filled (the gun as held, the head, the room in the world), before loose::Step: the rounds fired, each
// one's casing thrown (unseen, or with "casings 2" one of loose's where its kind can be drawn), what lands heard.
void Before(const loose::Frame& f);
// After it: the seen ones handed to their drawing (casings.cpp), their touches heard.
void After(const loose::Result& r, const loose::Frame& f);
// Whether a loose thing's id was one of the casings thrown lately (they come and go without a word in the log).
bool Threw(int id);

}  // namespace brassrun
