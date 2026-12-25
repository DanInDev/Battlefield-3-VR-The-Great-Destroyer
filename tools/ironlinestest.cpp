// ironlines.h: the lines of the irons whose gun's row is an optic's or its rail's.
#include <cmath>
#include <cstdio>
#include <iterator>

#include "../src/acrrows.h"
#include "../src/asvalrows.h"
#include "../src/ironlines.h"
#include "../src/l85a2rows.h"
#include "../src/m27rows.h"
#include "../src/m39rows.h"
#include "../src/m60rows.h"

namespace {
int g_failed = 0;
void Check(bool ok, const char* what) {
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    g_failed += !ok;
}
}  // namespace

int main() {
    using namespace ironlines;
    Check(On(18435, false) && !On(18435, true), "the L85A2's irons with nothing on it, its row's line with an optic");
    Check(!On(0, false) && !On(23064, false), "no gun, and a gun whose row is its irons' (the G3A3): none");
    bool angles = true, once = true;
    for (size_t n = 0; n < std::size(kIrons); ++n) {
        angles = angles && std::fabs(std::atan(kIrons[n].fall) * 57.29578f - kIrons[n].up) < 0.01f;
        for (size_t m = n + 1; m < std::size(kIrons); ++m)
            once = once && kIrons[n].body != kIrons[m].body;
    }
    Check(angles, "each tilt in degrees is its fall per metre");
    Check(once, "each gun once");
    const struct { unsigned body; const float* sights; } rows[] = {
        {l85a2rows::kBody, l85a2rows::kSights}, {acrrows::kBody, acrrows::kSights}, {m27rows::kBody, m27rows::kSights},
        {m39rows::kBody, m39rows::kSights},     {m60rows::kBody, m60rows::kSights}, {asvalrows::kBody, asvalrows::kSights}};
    bool same = true;
    for (const auto& r : rows) {
        const Irons* i = On(r.body, false);
        same = same && i && i->muzzleZ == r.sights[2];
    }
    Check(same, "each with a rows header at its muzzle distance there, so a bullet starts as far out as before");
    Check(On(12456, false) && On(12456, false)->muzzleZ == 1.004f, "the Mk11 (its row is in skin.cpp, 1.004)");
    float at[3];
    AtMuzzle(*On(18435, false), at);
    Check(std::fabs(at[1] - 0.0885f) < 0.0005f && at[2] == 0.7354f, "the L85A2's line meets its muzzle's distance at 88.5 mm");
    AtMuzzle(*On(15012, false), at);
    Check(at[1] == 0.059f, "a level line keeps its height (the AS Val)");
    std::printf("%d failed\n", g_failed);
    return g_failed ? 1 : 0;
}
