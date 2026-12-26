#pragma once
// The player's own hands in the jet's back seat (Going Hunting, Levels/SP_Jet; docs/research/jet-hands.md): the pilot's own first-person arms
// (pilotarms.h), drawn with bones made from the tracked controllers (seathands.h) instead of where the game has them.
//
// The owner's rule: his own tracked hands are shown always, but in the game's own scripted scenes. In this seat there were none: on the deck the game's own
// arm lay on the cockpit's edge, in flight nothing was seen of them. Yet the game draws her arms every frame of the player's own camera, for each eye: 144
// first-person draws a second each of her five sections in free flight (build\logs\bf3vr_1218_jetv1_pilot.log, 13:02:49 to 13:03:01, weapon.txt
// "fpbatchlog 1": four first-person views a frame, two an eye, the depth's two draws and the colour's three after them). So no draw is made up and none is
// kept: each of her five is drawn when the game draws it, in its own pass, with its own view, shaders, textures and light, only its bones are the hands'.
// They hold in every run and phase that draws her arms, a checkpoint loaded straight into flight too.
//
// Where: by the view each draw is drawn with (seathands::ToDraw), so it doesn't matter where the game holds her arms, that its view looks along the seat's
// gimbal and not along the head, nor that the draws' origin jumps with the jet at 95 m/s. The head the picture is drawn from (camera::HandsOffDrawn) and whether
// it is a shot's are taken once a picture, at her first draw, for all ten. Which eye that view is for: the eyes' pictures gone onto the
// window so far this frame (eyeorder.h), as for every other first-person draw.
// When (TellWay): the back seat (mountseat::Jet), weapon.txt "jethands" on (the default), the hands handed over this frame or the last, the picture the
// player's own camera's. In a scripted shot, or with the mod's hands off (F8), or "jethands 0", the game's arms as it draws them. A hand whose controller
// isn't seen folded away with its arm; neither seen, her arms not drawn: never a hand that isn't the player's.
//
// weapon.txt: "jethands 1" (the default without a line), "jethands 0" the game's arms as before; "jethands 2" a test: both hands held still 40 cm ahead with
// no controller, for a film of both eyes; "jethandslog 1" a line a second (off by default) with what became of her draws.
// The rules below are pure (tools/pilotarmstest.cpp); src/jethands.cpp has what the game's threads share.

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "jetwhole.h"
#include "seathands.h"
#include "weaponwords.h"

namespace jethands {

// ---- weapon.txt ----
struct Words {
    bool on = true;     // "jethands 0": off
    bool test = false;  // "jethands 2": the test's hands
    bool log = false;   // "jethandslog 1"
    bool body = true;   // "jetbody 0": her body in the game's own shots drawn with an eye at it too (pilotbody.h)
};
// This feature's lines of weapon.txt's whole text, before its reader goes line by line: read into the words (the last line of each word stands) and blanked
// out in the text, so that no other word of the reader's finds itself in them. No text (no file): the defaults.
inline Words TakeLines(char* text) {
    Words w;
    for (char* line = text; line && *line;) {
        char* end = std::strchr(line, '\n');
        const size_t n = end ? static_cast<size_t>(end - line) : std::strlen(line);
        const char kept = line[n];
        line[n] = 0;
        bool own = false;
        if (const char* at = weaponwords::WordAt(line, "jethands")) {
            int v = 1;
            std::sscanf(at + 8, "%d", &v);
            w.on = v != 0;
            w.test = v == 2;
            own = true;
        } else if (const char* log = weaponwords::WordAt(line, "jethandslog")) {
            int v = 1;
            std::sscanf(log + 11, "%d", &v);
            w.log = v != 0;
            own = true;
        } else if (const char* body = weaponwords::WordAt(line, "jetbody")) {
            int v = 1;
            std::sscanf(body + 7, "%d", &v);
            w.body = v != 0;
            own = true;
        }
        if (own)
            std::memset(line, ' ', n);
        line[n] = kept;
        line = end ? end + 1 : nullptr;
    }
    return w;
}

// ---- what becomes of one of her draws ----
enum class Way : int {
    kGame,     // as the game draws it
    kHands,    // on the player's hands
    kNothing,  // not drawn: neither hand seen
};
enum class Why : int { kPlaced, kNoneSeen, kScripted, kNoHands, kNoView, kNoBlock, kNotFinite, kNotDrawn, kAtBody, kBodyAlone, kShotWhole, kWhys };
inline const char* WhyWords(Why w) {
    switch (w) {
    case Why::kPlaced: return "on your hands";
    case Why::kNoneSeen: return "not drawn, neither hand seen";
    case Why::kScripted: return "the game's, a scripted shot";
    case Why::kNoHands: return "the game's, no hands handed over";
    case Why::kNoView: return "the game's, its view not known";
    case Why::kNoBlock: return "the game's, its bones' block not known";
    case Why::kNotFinite: return "the game's, a number not finite";
    case Why::kNotDrawn: return "the game's, its bones' block not bound";
    case Why::kAtBody: return "the game's without her body, a scripted shot with an eye right at it";
    case Why::kBodyAlone: return "her body alone, neither hand seen";
    case Why::kShotWhole: return "the game's, a scripted shot, on her body where she sits for your eyes";
    default: return "?";
    }
}
// How old the hands may be, in frames shown: they are made once a frame, before the pictures of it are drawn.
constexpr uint32_t kFramesFresh = 2;

// Whether the picture being drawn is the game's own scripted camera's. named: its view build is known (camera::DrawnScripted), drawn: that one's camera was; newest:
// the newest build's was (camera::BodyTurnWanted), which as a shot begins can be the next picture's already, this one still the player's own (his hands had
// gone a picture before the cut); run: the run of scripted pictures as the frame's thread has it (input::InCutscene), which holds a shot's end, and one whose
// cameras no build tells.
constexpr bool Scripted(bool named, bool drawn, bool newest, bool run) { return run || (named ? drawn : newest); }

struct Case {
    bool scripted = false;   // the picture is the game's own scripted camera's
    bool have = false;       // hands were handed over
    uint32_t age = 0;        // ... so many frames ago
    bool anySeen = false;    // ... with a hand seen among them
    bool haveView = false;   // the view the draw is drawn with is known
    bool haveBlock = false;  // the draw's own block of bones is known, whole
};
inline Way TellWay(const Case& c, Why& why) {
    if (c.scripted)
        return why = Why::kScripted, Way::kGame;
    if (!c.have || c.age > kFramesFresh)
        return why = Why::kNoHands, Way::kGame;
    if (!c.anySeen)
        return why = Why::kNoneSeen, Way::kNothing;
    if (!c.haveView)
        return why = Why::kNoView, Way::kGame;
    if (!c.haveBlock)
        return why = Why::kNoBlock, Way::kGame;
    return why = Why::kPlaced, Way::kHands;
}

// ---- the test's hands ("jethands 2") ----
// A controller's grip pose in the head's space for the test: 40 cm ahead, 18 cm to its side, 16 cm below the eyes, its handle tilted 35 degrees up from
// straight ahead and rolled 20 degrees about itself, the palms turned in and down as resting hands hold it. A grip pose's axes are the runtime's: x right
// (out of the right hand's back, into the left's palm), y up, z back along the handle.
inline void TestGrip(int side, float* pose) {
    const float s = side == 0 ? -1.0f : 1.0f, cr = 0.9396926f, sr = 0.3420201f * s, cp = 0.8191520f, sp = 0.5735764f;
    const float m[12] = {cr, -sr, 0.0f, 0.18f * s, cp * sr, cp * cr, -sp, -0.16f, sp * sr, sp * cr, cp, -0.40f};
    std::memcpy(pose, m, sizeof(m));
}

// ------------------------------------------------- the game's side (src/jethands.cpp) -------------------------------------------------

// weapon.txt's reader (skin.cpp), with the file's whole text (null: no file): its words, said as they change.
void ReadWords(char* text);
bool On();
bool Test();

// The frame's hands from hands.cpp's update (null: none this frame). Not called (the mod's hands off): the last ones are old after kFramesFresh frames.
// worn: her whole body where she sits with those arms on it (jetwhole.h; null: her arms alone, as with "jetwhole 0").
void SetHands(const seathands::Hands* hands, const jetwhole::Worn* worn = nullptr);

// One of her draws in the back seat, from skin.cpp's DrawIndexed: section (pilotarms::kDraws), the frame shown (skin.cpp's count), view (the 352 bytes of per-view constants bound to
// it, as the card has them; null if not known), palette (this draw's own copy of the game's block of bones, null if not known whole). kHands: the palette's
// bones are the hands'.
Way Place(int section, uint32_t frame, const float* view, float* palette);
// ... with her whole body in it: its open rings are to be closed (jetwholedraw.h).
bool Whole();
// ... in a shot of the game's with its own arms: the near cut stays as the game has it (a hand of hers goes right by the eyes there, her visor's).
bool ShotsOwnArms();
// ... and whether it was drawn so.
void NoteDrawn(int section, bool drawn);

// The seat's hands as they are, once a frame (hands.cpp): their lines, as the seat, a hand or the draws' way changes, and with "jethandslog 1" one a second.
// headYaw, headPitch: where the head looks in the seat (degrees, left and up positive), for those lines. off: why they are off where it isn't the seat or the
// word (the mod's hands off: F8).
void Say(bool inSeat, const seathands::Hands* hands, float headYaw, float headPitch, const char* off = nullptr);

}  // namespace jethands
