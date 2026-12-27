#pragma once
// A magazine whose hand isn't seen (weapon.txt "lostfall 1"; docs/research/small-fixes.md, 3).
//
// Two things left a magazine out of the world when the controllers weren't tracked:
//   - one in a hand not seen for a second, or let go of while not seen, was gone without a fall (pouch.cpp's and handmag.cpp's kLost): it falls from
//     where it was last drawn now, at no speed of its own, as any let-go one (loose.h);
//   - with neither hand seen nothing of the hands is drawn, and what lay or flew was drawn only by the hands' own draws: it stood out of the world till
//     a controller was seen again, then stood where its fall had got to. It's drawn on by its gun's draws now, placed from the world.
//
// Pure: tools/smallfixestest.cpp runs it.

namespace lostfall {

constexpr double kKept = 1.3;  // s since it was last drawn in the hand: the modules' second not seen, and a frame's change

// Whether the magazine the hand works is loose in it (taken fresh, or pulled free): the seated one the hand only holds stays in its gun.
class Free {
public:
    void Note(bool cameFree, bool ended) {
        if (cameFree)
            free_ = true;
        if (ended)
            free_ = false;
    }
    bool Is() const { return free_; }

private:
    bool free_ = false;
};
// Gone with no fall as the module has it (cancelled): it falls instead if its hand, or the hand with the gun, wasn't seen.
inline bool Falls(bool on, bool free, bool cancelled, bool handSeen, bool gunSeen) {
    return on && free && cancelled && (!handSeen || !gunSeen);
}

}  // namespace lostfall
