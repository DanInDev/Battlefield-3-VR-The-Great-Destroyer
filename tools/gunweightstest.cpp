// gunweights.h (the learned guns' own weights) against recoilguns.h and the hand-made rows.
//   1  every line names a gun in recoilguns.h, once
//   2  every gun of recoilguns.h with a magazine and a gun's kind, but no hand-made shape (the learner holds it), has a line; no line for one with a shape
//   3  the figures within a gun's: 0.5 to 15 kg empty, a round 5 to 120 g (the .50's 114), a shotgun's shell 30 g or more
#include <cstdio>
#include <cstring>
#include <string>

#include "../src/gunweights.h"
#include "../src/recoilguns.h"

namespace {
int g_checks = 0, g_failed = 0;
void Check(bool ok, const char* what) {
    ++g_checks;
    g_failed += ok ? 0 : 1;
    std::printf("  %s  %s\n", ok ? "PASS" : "FAIL", what);
}
bool Gun(recoil::Kind k) {
    return k == recoil::Kind::kPistol || k == recoil::Kind::kSmg || k == recoil::Kind::kRifle || k == recoil::Kind::kMg || k == recoil::Kind::kShotgun ||
           k == recoil::Kind::kMarksman || k == recoil::Kind::kBolt;
}
}  // namespace

int main() {
    std::printf("1 every line a gun of recoilguns.h\n");
    bool named = true;
    for (const gunweights::Weight& w : gunweights::kWeights) {
        int found = 0;
        for (const recoilguns::Row& r : recoilguns::kRows)
            found += std::strcmp(r.name, w.name) == 0;
        if (found != 1)
            std::printf("    %s: %d rows\n", w.name, found), named = false;
    }
    Check(named, "each names one row");

    std::printf("2 every learned gun a line\n");
    bool all = true;
    int learned = 0;
    for (const recoilguns::Row& r : recoilguns::kRows) {
        if (!Gun(r.kind) || r.magazine < 1 || std::strchr(r.name, '('))
            continue;
        const bool listed = gunweights::Find(r.name) != nullptr;
        learned += r.shape ? 0 : 1;
        if (listed == (r.shape != nullptr))
            std::printf("    %s: shape %s, %s\n", r.name, r.shape ? r.shape : "none", listed ? "listed" : "not listed"), all = false;
    }
    std::printf("    %d guns with no hand-made shape\n", learned);
    Check(all && learned == static_cast<int>(sizeof(gunweights::kWeights) / sizeof(gunweights::kWeights[0])),
          "a line for each gun with no hand-made shape, none for one with a shape");

    std::printf("3 the figures\n");
    bool sane = true;
    for (const gunweights::Weight& w : gunweights::kWeights) {
        const recoilguns::Row* r = nullptr;
        for (const recoilguns::Row& x : recoilguns::kRows)
            if (std::strcmp(x.name, w.name) == 0)
                r = &x;
        const bool shell = r && r->kind == recoil::Kind::kShotgun;
        if (w.empty < 0.5f || w.empty > 15.0f || w.round < 0.005f || w.round > 0.12f || (shell && w.round < 0.03f))
            std::printf("    %s: %.2f kg, %.0f g\n", w.name, w.empty, w.round * 1000), sane = false;
    }
    Check(sane, "within a gun's");

    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed;
}
