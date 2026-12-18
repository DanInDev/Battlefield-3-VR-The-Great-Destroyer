// gunweights.h (the learned guns' own weights) against recoilguns.h and the hand-made rows, and its use (gunlearn.cpp, recoilrun.cpp).
//   1  every line names a gun in recoilguns.h, once
//   2  every gun of recoilguns.h with a magazine and a gun's kind, but no hand-made shape (the learner holds it), has a line; no line for one with a shape
//   3  the figures within a gun's: 0.5 to 15 kg empty, a round 5 to 120 g (the .50's 114), a shotgun's shell 30 g or more
//   4  gunlearn.cpp's Weigh writes the three to the learned body's spec and gunmechrun.cpp calls it with the held body and its slot's row once the
//      two have held still together a second
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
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
std::string ReadAll(const char* path) {
    std::ifstream f(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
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

    std::printf("4 its use\n");
    const std::string learn = ReadAll("src/gunlearn.cpp"), run = ReadAll("src/gunmechrun.cpp");
    Check(learn.find("spec.massEmpty = w->empty, spec.massRound = w->round, spec.capacity = magazine;") != std::string::npos,
          "gunlearn.cpp's Weigh sets the learned body's weight, round and magazine");
    Check(run.find("const uint32_t body = row ? skin::HeldBody() : 0; body != g_pairBody || row != g_pairRow") != std::string::npos &&
              run.find("GetTickCount64() - g_pairSince >= kWeighSteady") != std::string::npos &&
              run.find("gunlearn::Weigh(body, row->name, row->magazine);") != std::string::npos,
          "gunmechrun.cpp weighs the held body as its slot's row once the pair has held still (a switch changes them frames apart)");
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed;
}
