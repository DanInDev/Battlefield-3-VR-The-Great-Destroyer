#pragma once

// The gun kept in the right hand while the left holds a grenade (#120, together mode; BF4-VR's: the gun stays in its hand). To throw the M67 the game must
// have it as its weapon, so its own draw of the gun goes; the mod's kept draw of it (the sling's) is put at the right hand meanwhile, not on the sling, for
// as long as that grip is closed. Opened, it may be on its way to the pin (open, close on the ring): only open for kOpenSeconds is it let go of. Engine-free: tools/gunkepttest.cpp checks it. Stepped once a frame by hands_grenades.inl, read by hands_hangs.inl.

namespace gunkept {

constexpr float kBackSeconds = 4.0f;  // the gun not back this long after the grenade: no longer kept (the throw's 1.2 s, the game's switch, its key asked again)
constexpr float kOpenSeconds = 0.8f;  // the hand open this long: the gun let go of, not the pin reached for
constexpr float kSettleSeconds = 0.6f;  // the gun still the game's just after a quick let-go: the grenade it was already bringing out may yet come

struct Frame {
    float seconds = 0.0f;
    bool valid = false;      // a soldier, both hands seen, the holsters on
    bool holding = false;    // a VR hand holds a grenade
    int hand = 0;            // which: 0 the left, 1 the right
    bool gripped = false;    // the right hand's own grip closed (not the one frozen for the gun through a hold)
    bool gunInRight = false; // the right hand holds the gun by its pistol grip, as the hands' step before left it
    bool stowed = false;     // the hands have the gun on the body
    bool asked = false;      // the player asked for a gun this frame (a grab at the sling or the hip, a pick by its key)
    int slot = -1;           // the game's slot in hand (0 the primary, 1 the sidearm)
};

class Kept {
public:
    // The slot whose gun is in the right hand though the game has another weapon out, -1 none.
    int Update(const Frame& f) {
        const bool began = f.valid && f.holding && !was_;
        was_ = f.valid && f.holding;
        if (!f.valid) {
            slot_ = letGo_ = -1;
            return -1;
        }
        if (began) {
            // (A second grenade before the gun came back: still the same gun in the same grip.)
            if (f.hand != 0 || !f.gripped)
                slot_ = -1;
            else if (slot_ < 0 && letGo_ < 0 && f.gunInRight && (f.slot == 0 || f.slot == 1))
                slot_ = f.slot;
            back_ = open_ = 0.0f;
        }
        if (letGo_ >= 0) {
            back_ = f.holding ? 0.0f : back_ + f.seconds;
            if (f.asked || (f.stowed && f.slot == letGo_) || back_ > kBackSeconds)
                letGo_ = -1;  // (asked for again: what the player wants now wins)
        }
        if (slot_ < 0)
            return -1;
        open_ = f.gripped ? 0.0f : open_ + f.seconds;
        if (open_ >= kOpenSeconds || (f.holding && f.hand != 0)) {
            if (open_ >= kOpenSeconds)
                letGo_ = slot_, back_ = 0.0f;
            slot_ = -1;  // (let go of: the sling has it from here)
            return -1;
        }
        if (f.holding)
            back_ = 0.0f;
        else if (back_ += f.seconds; (f.slot == slot_ && back_ > kSettleSeconds) || back_ > kBackSeconds)
            slot_ = -1;  // (the game's own again, or it never came)
        return slot_ >= 0 && f.slot != slot_ ? slot_ : -1;
    }

    // Let go of while the game had the grenade: the hands, told of no let-go through a hold, still count it held. Its slot till they have put it away (-1 none)
    // (hands.cpp's grasp is told to, grasp::Frame::stowSide, on its first frame awake with the gun; the game's own draw of it is left out till then), so it
    // never comes back into that hand, open or closed on nothing.
    int LetGo() const { return letGo_; }

private:
    int slot_ = -1, letGo_ = -1;
    bool was_ = false;
    float back_ = 0.0f, open_ = 0.0f;
};

}  // namespace gunkept
