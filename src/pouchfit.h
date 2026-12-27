#pragma once
// A fitted hand for the M416's magazine in place of pouch.cpp's own hold and hands.cpp's FingersOnMagazine (weapon.txt "fits1223": fits1223.h gives it): where it's
// held in each glove, and the glove's bones. None given (the default): both as they were. pouch.cpp's HoldOf reads the one, hands.cpp the other.

#include <atomic>

namespace pouchfit {

struct Hand {
    float hold[2][12];           // from the gun's model space with it seated to the gloves' bind space: the left's, and the right's, its mirror image
    const float (*fingers)[12];  // the left glove's bones
};
inline std::atomic<const Hand*> g_hand{nullptr};

inline const float* Hold(int side) {
    const Hand* const h = g_hand.load(std::memory_order_acquire);
    return h ? h->hold[side == 1 ? 1 : 0] : nullptr;
}
inline const float (*Fingers())[12] {
    const Hand* const h = g_hand.load(std::memory_order_acquire);
    return h ? h->fingers : nullptr;
}
// Its bones where that side's hand has the magazine this frame (r: pouch::Result), else null: hands.cpp's EaseFingers eases them in and out.
template <typename Result>
const float (*On(const Result& r, int side))[12] {
    return r.side == side && (r.took || r.grabbed || r.holding) ? Fingers() : nullptr;
}
// All of it from the frame it's taken (a hand closing would go through it), as a held gun's own.
template <typename Fingers1, typename Result>
void AtOnce(Fingers1& h, const Result& r, int side) {
    if ((r.took || r.grabbed) && On(r, side))
        h.share = 1.0f;
}

}  // namespace pouchfit
