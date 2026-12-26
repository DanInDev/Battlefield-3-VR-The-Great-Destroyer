#pragma once
// Which card is seen, and how far (cardshow.h): one comes up in a quarter of a second, goes in 0.4 s, and another fades over it. Each is a painted picture's
// number (carddraw.h). Pure: tools/cardshowtest.cpp runs it.

#include <algorithm>

#include "gripicon.h"

namespace cardfade {

constexpr double kIn = 0.25, kOut = 0.40;  // s

struct Seen {
    int picture = -1;
    float up = 0.0f;     // 0..1, evenly: drawn softened
    double since = 0.0;  // its animation's beginning
    float Alpha() const { return gripicon::Soft(up); }
};
struct Fade {
    Seen now, old;
    // want: the picture that is to be seen, -1 none. True: one is seen, or comes up.
    bool Step(int want, double at, double dt) {
        if (want >= 0 && want != now.picture) {
            if (want == old.picture)
                std::swap(now, old);  // (it was only just going)
            else
                old = now, now = Seen{want, 0.0f, at};
        }
        const auto go = [&](Seen& s, bool in) {
            s.up = std::clamp(s.up + static_cast<float>(in ? dt / kIn : -dt / kOut), 0.0f, 1.0f);
            if (!in && s.up <= 0.0f)
                s = Seen{};
        };
        go(old, false);
        go(now, want >= 0 && now.picture == want);
        return now.picture >= 0 || old.picture >= 0;
    }
};

}  // namespace cardfade
