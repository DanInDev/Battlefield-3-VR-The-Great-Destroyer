#pragma once
// Things lying in the world (magazines, cases, shells, a gun let go of, the grenade on the ground) as they're drawn: hidden by what stands before them, and
// each with its own gun's look. The rules are looserules.h's; this runs them in the game (docs/research/loose-look.md). weapon.txt: "looseown 0/1",
// "loosedepth 0/1", "loosewalls 0/1" (all three on without a line), "loosetest AHEAD RIGHT DOWN", "loosesurvey N".
#include <d3d11.h>

#include <cstdint>
#include <optional>

#include "gunhost.h"
#include "loose.h"
#include "looserules.h"

namespace looselook {

// The reader's: the whole file's text ("" or null: none), and a line of these words, for the chain to pass over.
void ReadWords(const char* text);
bool Taken(const char* line);
bool Own();
bool Depth();
bool Walls();  // "loosewalls": landing.h's walls go by it too, and stand in for these where it's on (loose::Frame::about)
// What a draw of a kept gun's goes with in the stencil (gunhost::Fns::stencilRef): lying in the world, or in a hand.
int StencilFor(bool world);

// The draws from here to its end are of a thing lying in the world (world), or of one in a hand among such (not world): the state the game set for the
// draw, its number in the stencil the world's own (looserules.h). Put back at its end. Nothing's asked of the context for one in a hand by itself.
class InWorld {
public:
    InWorld(ID3D11DeviceContext* ctx, bool world);
    ~InWorld();
    InWorld(const InWorld&) = delete;
    InWorld& operator=(const InWorld&) = delete;

private:
    ID3D11DeviceContext* ctx_ = nullptr;
    ID3D11DepthStencilState* state_ = nullptr;
    unsigned ref_ = 0;
    bool was_ = false;
};

// One draw of a gun's the game draws now, for the copies of its loose things it draws (skin.cpp's loops): Take(id) for each, false one of another gun's (not
// drawn with this draw); then the copy drawn (DrawWithPalette), then Drawn with its frame where this draw places it. The first of each number is kept as
// it's drawn (gunhost), for when the game draws another gun.
class Live {
public:
    Live(ID3D11DeviceContext* ctx, const gunhost::Fns& fns, int family, uint32_t gun, bool extended, UINT count, UINT start, INT base, ID3D11Resource* palette,
         uint32_t frame)
        : ctx_(ctx), fns_(fns), family_(family), gun_(gun), extended_(extended), count_(count), start_(start), base_(base), palette_(palette), frame_(frame) {}
    ~Live();
    bool Take(int id);
    void Drawn(const float* frameInDraw);

private:
    ID3D11DeviceContext* ctx_;
    gunhost::Fns fns_;
    int family_;
    uint32_t gun_;
    bool extended_;
    UINT count_, start_;
    INT base_;
    ID3D11Resource* palette_;
    uint32_t frame_;
    uint32_t key_ = 0;
    uint32_t seen_[4] = {};
    bool noting_ = false;
    int counting_ = -1;  // weapon.txt "loosetest": this draw's count of what it puts in the picture
    std::optional<InWorld> world_;
};

// A magazine started (skin.cpp StartLooseMagazine): its gun and the parts it left with. Any other loose thing gets its number at its first Step.
void Started(int id, int family, uint32_t gun, bool extended, const bool* parts);
// The loose things as stepped this frame, in the arms' space with that origin (skin::SetLoose); the held gun drawn now, for those just begun.
void Step(const loose::Result& r, const int* origin, uint32_t heldGun);
// Another level, a new life: everything kept is let go of.
void LetGo();

// Whether something lies that this frame's gun doesn't draw in such a pass (colourPass: with colours, else depth alone), and those drawn there: right after a draw of
// the first person's (its arms', or another gun's), in that pass, once a pass (the caller's). drawnFromWorld and seenOrigin: this draw's way from the world.
bool Wanted(uint32_t frame, bool colourPass);
void Host(ID3D11DeviceContext* ctx, const gunhost::Fns& fns, const float* drawnFromWorld, const float* seenOrigin, int eye, uint32_t frame);

// hands.cpp's, round loose::Step: the test's magazine laid, and after it the walls asked for ahead of what flies, the test's lines.
void BeforeStep(const loose::Frame& f);
void AfterStep(const loose::Result& r, const loose::Frame& f);
// loose's floor (hands.cpp SoldierFloor): the walls about this place besides the n planes of the ground it has. How many planes in all.
int WithWalls(const float* at, const float* origin, loose::Plane* planes, int n, int most);

// "loosesurvey": every draw's depth and stencil state counted while it runs (the draw hooks; one relaxed load else).
bool Surveying();
void Survey(ID3D11DeviceContext* ctx, bool instanced);

}  // namespace looselook
