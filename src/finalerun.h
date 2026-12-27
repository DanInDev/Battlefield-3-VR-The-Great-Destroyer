#pragma once
// The Great Destroyer's own moments in the game (the rules: finale.h; docs/research/great-destroyer.md): the jumps by a grip, the last fight's mash for slow
// hands, the climb out of the sewer by the hands or by W, the car ride's pistol. Render thread, but RidePistol (any).

namespace qte {
struct In;
}
namespace qtewatch {
struct Frame;
}

namespace finalerun {

// The whole of weapon.txt ("" without the file): each word its default without its line; said as one changes.
void ReadWords(const char* text);

// input.cpp's QteStep, each frame with "qte 2". Jump: a jump prompt of the game's a grip may answer: Space put into what the frame awaits (true).
// seated: in a gun's or vehicle's seat, none. Ease, right before the grips' step: that Space once a squeeze; a mash's grip kept squeezed a while after it
// is let go.
bool Jump(qtewatch::Frame& awaited, bool seated);
void Ease(qte::In& in, const qtewatch::Frame& awaited, bool jump, bool tap);  // tap: a single event the grip icon has as [TAP GRIP]

// WalkStick's, with the stick's own forward: with "climbhands 1" in a climb on the game's Throttle, the hands' pull into it. Each frame (climb false: over).
void Climb(bool climb, float& forward, float& gameForward, bool throttleRead, float throttle);
// W to be down as well: the climb's stick pushed and the game not showing it.
bool ClimbW(bool climb, float gameForward, bool throttleRead, float throttle);

// The car ride's M9 left to the game: its rounds and its reload (weapon.txt "ridepistol": 1 from the climb on, 2 once it has none left).
bool RidePistol();

}  // namespace finalerun
