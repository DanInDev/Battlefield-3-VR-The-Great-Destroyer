#pragma once
// The whole gun on tops of every kind, the mod's side (guntops.h has the rules, gunlow.h what each gun is from below): weapon.txt "solidtops 0/1", on with no line (a repair; 0: the gun's four places
// alone, as before it), and the outline of the gun in hand for solid.h's step. src/solidrun.cpp's own; that word's reader is pure (tools/guntopstest.cpp).

#include <cstdio>
#include <cstring>

#include "gunlow.h"
#include "guntops.h"

namespace guntopsrun {

// Whether this line is the word's own (blanks before it allowed; a line commented out isn't).
inline bool Taken(const char* line) {
    while (line && (*line == ' ' || *line == '\t'))
        ++line;
    return line && std::strncmp(line, "solidtops", 9) == 0 && (line[9] == 0 || line[9] == ' ' || line[9] == '\t' || line[9] == '\r' || line[9] == '\n');
}
// What the text says: its last such line; none, on.
inline bool Read(const char* text) {
    bool on = guntops::kOnByDefault;
    for (const char* line = text; line && *line;) {
        const char* const end = std::strchr(line, '\n');
        if (Taken(line)) {
            const char* at = std::strstr(line, "solidtops") + 9;
            while (*at == ' ' || *at == '\t')
                ++at;
            on = *at != '0';
        }
        line = end ? end + 1 : nullptr;
    }
    return on;
}

// The gun in hand from below.
struct Low {
    gunlow::Whole whole;
    solid::Probe part[solid::kProbes];
    int parts = 0;
    bool known = false, foregrip = false;
    float bone[3] = {};  // ... and where that is on it
};
// shape: its row's (gunbodies::Body::shape, "m416"), nullptr not known; launcher: its M320 under it; foregrip: that's place on it, or nullptr.
inline void Make(Low& l, const char* shape, bool launcher, const float* foregrip, float muzzle) {
    l.known = shape && gunlow::Make(l.whole, shape, launcher, foregrip);
    l.foregrip = foregrip != nullptr;
    l.parts = l.known ? gunlow::Parts(l.whole, muzzle, l.part) : 0;
    l.known = l.parts > 0;
}
// How low its lowest is under its bore.
inline float Deepest(const Low& l, float bore) {
    float low = bore;
    for (int i = 0; i < l.whole.n; ++i)
        low = l.whole.at[i][1] < low ? l.whole.at[i][1] : low;
    return bore - low;
}
// Into the step's own: all of it, and its parts by that in place of the four guessed at.
inline void Into(const Low& l, solid::FrameIn& f) {
    if (!l.known)
        return;
    f.low = l.whole.at, f.lows = l.whole.n, f.probes = l.parts;
    for (int k = 0; k < l.parts; ++k)
        f.probe[k] = l.part[k];
}

}  // namespace guntopsrun
