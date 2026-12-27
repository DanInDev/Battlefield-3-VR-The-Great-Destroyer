#pragma once
// The knife as tools/fistcheck.h measures a blade in a hand, for its second hold (src/knifeup.h): tools/knifeup.cpp fits it, tools/knifehandtest.cpp UP measures it.

#include <string>

#include "fistcheck.h"
#include "knifegripfit.h"

namespace knifeupcheck {

// The knife as fistcheck measures a blade: its colour draw, the handle, the guard, the blade.
inline bool LoadBlade(const std::string& dir, fistcheck::Machete& m) {
    knifegrip::Knife k;
    if (!knifegrip::LoadKnife(dir, k))
        return false;
    m = fistcheck::Machete{};
    for (size_t t = 0; t + 2 < k.tris.size(); t += 3) {
        const float *a = &k.pos[static_cast<size_t>(k.tris[t]) * 3], *b = &k.pos[static_cast<size_t>(k.tris[t + 1]) * 3], *c = &k.pos[static_cast<size_t>(k.tris[t + 2]) * 3];
        const float y = (a[1] + b[1] + c[1]) / 3.0f;
        const fistcheck::Piece p = y > kniferows::kKnife.guard[1] ? fistcheck::kHandle : y > kniferows::kKnife.guard[0] ? fistcheck::kGuard : fistcheck::kBlade;
        m.whole.Add(a, b, c, p), m.piece[p].Add(a, b, c, p);
    }
    m.whole.Build();
    for (fistcheck::Skin& s : m.piece)
        s.Build();
    return true;
}

}  // namespace knifeupcheck
