#pragma once
// The takeoff by a thumbs up in the game (src/takeoff.h). weapon.txt "takeoffthumb 0/1" (1 without a line; [Y] works either way).

namespace seathands {
struct Hands;
}

namespace takeoffrun {

void ReadWords(char* text);  // the whole file's text, its own lines taken out (null: no file)
// Once a picture on the drawing thread (hands.cpp's JetHands). hands: the back seat's own, in the head's space; null: none, or not in that seat.
void Step(const seathands::Hands* hands);
// The game waits for the takeoff's E and a thumbs up gives it (as of the last picture): a fist with its thumb up is that then, and no hold of a grab handle (jetgrips.h).
bool Awaited();
// The takeoff's E has been given: for as long as the game's shot has her own thumbs up the hands stay the player's (takeoff.h kOwnHands; never with "takeoffthumb 0"). Any thread.
bool HandsStay();
// The trigger of that hand as the seat may use it (input.cpp, before jetseat::RouteButtons): 0 while its fist waits to start the takeoff (takeoff.h).
float Trigger(int side, float pull, float squeeze);

}  // namespace takeoffrun
