#pragma once
// The hands one frame late at a weapon switch (weapon.txt "handswait 1"; docs/research/small-fixes.md, 1).
//
// Which gun is in the hands is known only by its draws, and the hands' targets for a picture are made before it is drawn: so in the first picture the
// new gun is drawn in, the targets are still those made for the gun before (the new rifle at the launcher's hold, a held gun unplaced). Neither draw
// reads an old palette: both are given what was made for the other gun. The game's own current slot can't say which picture that is (it changes at the
// key, 0.7 s before the new gun is first drawn). So the new gun waits: drawn nowhere in that one picture, it's first seen in the hands made for it.
// The hands themselves are drawn in that picture as the old gun had them (as they were already), closed on nothing: the arms' draws can come before the
// new gun's first one in the same picture, so a pose changed on that draw would reach some passes and one eye and not the others.
//
// And which gun was drawn last was told by the clock's milliseconds, which stand still for up to 16 ms: two pictures in one step tied, and the launcher
// kept the hands for a second picture. Last tells it by the pictures' numbers instead.
//
// Pure: tools/smallfixestest.cpp runs it; skin.cpp holds the lock.

#include <cstdint>

namespace switchframe {

// Each gun's run of pictures, by its kind (its colour draw's index count): when it began and when it was last drawn.
class Tracker {
public:
    void Drawn(uint32_t gun, uint32_t frame) {
        Row* free = &rows_[0];
        for (Row& r : rows_) {
            if (r.gun == gun && r.used) {
                if (frame - r.last > 1)
                    r.first = frame;
                r.last = frame;
                return;
            }
            if (!r.used || (free->used && frame - r.last > frame - free->last))
                free = &r;
        }
        *free = Row{gun, frame, frame, true};
    }
    // Whether frame is the first picture of the gun's run.
    bool First(uint32_t gun, uint32_t frame) const {
        for (const Row& r : rows_)
            if (r.used && r.gun == gun)
                return r.first == frame && r.last == frame;
        return false;
    }

private:
    struct Row {
        uint32_t gun = 0, first = 0, last = 0;
        bool used = false;
    };
    Row rows_[8];
};

struct In {
    bool on = false;         // the word
    bool first = false;      // the gun's first picture (Tracker::First)
    bool handsOn = false;    // the mod's hands are drawn
    bool throwing = false;   // through the mod's grenade throw the gun's drawn by its own rules
    uint32_t gun = 0;        // the gun drawn
    uint32_t handsGun = 0;   // the gun this picture's hands were made for (0 none)
    uint32_t arriving = 0;   // the gun due in a hand off the ground: its first picture is where it lay
};
// The gun waits this picture. Never two in a run: `first` is one picture's.
inline bool Waits(const In& in) {
    return in.on && in.first && in.handsOn && !in.throwing && in.gun != in.handsGun && in.gun != in.arriving;
}

// The gun drawn last by the pictures' numbers: at, its own last picture; the other two's. A tie is no "since": both stand, as by the clock.
inline bool Last(uint32_t now, uint32_t at, bool otherSeen, uint32_t other, bool thirdSeen, uint32_t third) {
    return (!otherSeen || now - at <= now - other) && (!thirdSeen || now - at <= now - third);
}

}  // namespace switchframe
