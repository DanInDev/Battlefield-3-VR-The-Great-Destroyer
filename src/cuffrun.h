#pragma once
// The open handcuff on Blackburn's right wrist in the game (cuffpart.h the piece, cuffswing.h its movement, cuffdraw.h its draw): hands.cpp steps it once a
// picture with the arm it has solved, skin.cpp hangs it on the bare arms' own draws. Where there are no bare arms (every other level) nothing is done but one
// atomic read a frame.
//
// weapon.txt: "cuff 0" as the game has it, "cuff 1" (no line too) the open cuff on its chain in both missions with bare arms, its closed ring too once the game
// draws none, "cuff 2" only while the game draws the closed ring itself; "cuffscene 0" never in the game's own scenes; "cuffsound 0..100" how loud its steel clinks (cuffpart's own default without a line);
// "cufflog 1" a line every 5 s with its numbers.

#include <cstdint>
#include <functional>

struct ID3D11DeviceContext;

namespace skin {
struct HandTargets;
}

namespace cuffrun {

// The words from weapon.txt's whole text, its lines taken out of it (null: no file).
void ReadWords(char* text);

// Once a frame, as the hands are handed to the draws (t null: they aren't, a scene's as a rule: by the game's own arm as last drawn then): one step of its movement.
// headPose: the head -> the room; gap: seconds since the last frame; gun: what's really in the hands, its own space -> the head's, while its shape is known (else
// null), the train pistol's frame with pistol. Nothing of what it's given is changed.
void Step(const skin::HandTargets* t, const float* headPose, float gap, const float* gun, bool pistol);

// A bare arms' draw (or the closed ring's) about to be drawn with the mod's bones (skin.cpp's DrawBareArms, under its lock): its bones as they'll be drawn and as
// the game sent them, the game's wrist bone in that view's arms (gameWrist, null: not known). games: the right arm is where the game has it, only the left one moved.
void Note(uint32_t count, bool ring, const float* bones, const float* sent, const float* gameWrist, uint32_t frame, bool games);
// A draw of the bare arms' levels just drawn as the game sends it, the player's own bones: a scene's arms, its ring (true: Draw it now), its own chain, others.
bool NoteGames(uint32_t count, uint32_t start, const float* bones, uint32_t frame);

// Right after that draw, everything it has bound still so: the piece hung on it. block: that draw's own bones block as the game sent it. draw(count, block): as
// skin.cpp's DrawWithPalette, from index 0.
using DrawFn = std::function<bool(uint32_t count, const uint8_t* block)>;
void Draw(ID3D11DeviceContext* ctx, uint32_t count, bool gameHasRing, const uint8_t* block, size_t bytes, size_t paletteBones, uint32_t frame, const DrawFn& draw);

}  // namespace cuffrun
