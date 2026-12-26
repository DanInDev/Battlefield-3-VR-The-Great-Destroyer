#pragma once
// An open hand laid on a wall, a floor, a desk, a car lies flat on it, finger by finger; any other touch bends the fingers that meet it (palmflat.h has the
// rules; docs/research/palm-flat.md). In the game it goes with the solid world (solidrun.h): its frame, its rays, its gates; the free hands' own stops at
// walls come with it. weapon.txt, off without its line: "palmflat 1", "palmflat 1 log". With it off On() is one relaxed load and nothing else is reached.

namespace ground {
struct FanAnswer;
struct Segment;
}
namespace skin {
struct HandTargets;
}
namespace solid {
struct FrameIn;
struct World;
}
namespace solidrun {
struct HandIn;
}

namespace palmflatrun {

// The word from weapon.txt's whole text, "" with no file; whether a line is its own.
void ReadWords(const char* text);
bool Taken(const char* line);
bool On();
bool Slides();  // ... and it slides along what it touches (palmslide.h, weapon.txt "handslide"): its hold is its own, none of the solid world's

// solidrun.cpp's: each fan of rays back; the hands of the frame, once the solid world has said what it would move them by (which this takes over for a hand it
// draws itself: moved then false); its own rays added to the frame's (the count back).
void Answered(const ground::FanAnswer& answer);
void Hands(const solid::World& w, const solid::FrameIn& f, float handMost, const solidrun::HandIn in[2], bool moved[2], const float move[2][3]);
bool ByFaces(int side);  // that hand goes by the faces round it: no rays of its own
int Ask(ground::Segment* ask, int count);

// hands.cpp's, straight after: the hands this draws itself, put where they lie, before the arms are solved. palm: the left's, in the gloves' bind space.
void Put(skin::HandTargets& t, const float* palm);

// solidmenrun.cpp's, between Hands and Put: a hand this draws itself this picture as it will be drawn (the head's space, less the floor's lift), and the face it's at (the world's axes; false in
// at: none known). False: this doesn't draw it. And that hand so much further on (the head's space): a man has it there.
bool Drawn(int side, const float*& glove, const float (*&bones)[12], float normal[3], bool& at);
void Further(int side, const float by[3]);

}  // namespace palmflatrun
