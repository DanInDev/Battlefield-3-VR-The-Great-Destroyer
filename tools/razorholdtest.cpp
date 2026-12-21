// The multiplayer's knife in the hand and nothing of it left where the game holds it (src/razorhold.h, itemrows.h's LeftOut and Hosts; #118, #119).
// Prints PASS, FAIL or SKIP a check; the exit code is the number failed.
//   1  the hand: rigid bones, the palm, wrist and cuff the game's own, and the knife fixed on the glove at the game's rest whichever way that turns
//   2  the fingers on the knife's own mesh (SKIP without the dumps): every middle and last segment within 1.5 mm of the handle, none deeper than that in
//      it, the first segments no deeper than the game's own less 1 mm, the row the numbers measured; the hold the game's, from the recording
//   3  the draws beside an item's own (the knife's depth pass 5802 from 6102, its tags): left out with it, the arms' never, a gun's never
//   4  when the game's own draw of a kept item is left out: through a switch, not once a hand has failed to take it for a second
// Usage: razorholdtest

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "../src/itemrows.h"
#include "../src/razorhold.h"
#include "knifegripfit.h"

namespace {
int g_failed = 0;
void Check(bool ok, const char* what) {
    std::printf("  %s  %s\n", ok ? "PASS" : "FAIL", what);
    g_failed += !ok;
}
bool There(const std::string& path) {
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "rb") || !f)
        return false;
    std::fclose(f);
    return true;
}
}  // namespace

int main() {
    std::printf("1 the hand\n");
    float hand[knifehand::kBones][12];
    razorhold::Hand(hand);
    float off = 0.0f, still = 0.0f;
    for (const auto& b : hand)
        off = std::fmax(off, std::fabs(knifehand::Det(b) - 1.0f));
    for (const int b : {knifehand::kPalm - 23, knifehand::kWrist - 23, 44 - 23})
        for (int e = 0; e < 12; ++e)
            still = std::fmax(still, std::fabs(hand[b][e] - kniferows::kHoldHand[b][e]));
    Check(off < 1e-4f, "every bone rigid");
    Check(still == 0.0f, "the palm, the wrist and the cuff the game's own");
    {
        const float glove[12] = {0, -1, 0, 0.3f, 1, 0, 0, -0.2f, 0, 0, 1, -0.4f};
        float placed[12], inverse[12], back[12], most = 0.0f;
        razorhold::Place(glove, placed);
        const bool ok = knifehand::Invert(glove, inverse);
        knifehand::Compose(inverse, placed, back);
        for (int e = 0; e < 12; ++e)
            most = std::fmax(most, std::fabs(back[e] - kniferows::kHold.rel[e]));
        Check(ok && most < 1e-5f, "the knife fixed on the glove at the game's rest, a turned glove too");
    }

    std::printf("2 the fingers on the handle\n");
    std::string dir;
    for (const char* d : {"build", "..\\build", "."})
        if (dir.empty() && There(std::string(d) + "\\razor\\mesh_4182_1920_vb0.bin") && There(std::string(d) + "\\mesh_13755_15051_vb0.bin"))
            dir = d;
    std::vector<knifegrip::Vertex> glove;
    std::vector<int> tris;
    knifegrip::Knife knife;
    if (dir.empty() || !knifegrip::LoadRightGlove(dir, glove, tris) || !knifegrip::LoadKnife(dir + "\\razor", knife, razorhold::kMesh)) {
        std::printf("  SKIP  build\\razor\\mesh_4182_1920_* (weapon.txt \"dump 4182 1920\") or build\\mesh_13755_15051_* not here\n");
    } else {
        const knifegrip::Gaps before = knifegrip::Measure(glove, kniferows::kHoldHand, kniferows::kHold.rel, knife),
                              after = knifegrip::Measure(glove, hand, kniferows::kHold.rel, knife);
        bool on = true, deeper = false;
        float row = 0.0f;
        for (int f = 0; f < 5; ++f) {
            for (int s = 0; s < 3; ++s) {
                const float a = after.seg[f][s] * 1000.0f;
                on = on && (s == 0 || (a <= 1.5f && a >= -1.5f));
                row = std::fmax(row, std::fmax(std::fabs(a - razorhold::kGrip.after[f][s]), std::fabs(before.seg[f][s] * 1000.0f - razorhold::kGrip.before[f][s])));
            }
            deeper = deeper || after.seg[f][0] < before.seg[f][0] - 0.001f;
            std::printf("        %s: %.1f %.1f %.1f mm (the game's %.1f %.1f %.1f)\n", knifegrip::kFingerName[f], after.seg[f][0] * 1000.0f, after.seg[f][1] * 1000.0f,
                        after.seg[f][2] * 1000.0f, before.seg[f][0] * 1000.0f, before.seg[f][1] * 1000.0f, before.seg[f][2] * 1000.0f);
        }
        Check(on, "every middle and last segment within 1.5 mm of the handle's surface");
        Check(!deeper, "the first segments no deeper than the game's own less 1 mm");
        Check(row <= 0.15f, "kGrip's rows the numbers measured (within 0.15 mm)");
        knifegrip::Idle idle;
        const std::string rec = dir + "\\survey\\Razor_idle.bin";
        if (!There(rec) || !knifegrip::LoadIdle(rec.c_str(), idle, razorhold::kMesh.colourCount, razorhold::kMesh.colourStart, 1 << 30)) {
            std::printf("  SKIP  %s not here\n", rec.c_str());
        } else {
            float metres = 1.0f, degrees = 180.0f;
            knifehand::Apart(idle.rel, kniferows::kHold.rel, &metres, &degrees);
            Check(idle.frames > 100 && metres < 0.0005f && degrees < 0.1f, "the game's hold on it, as recorded, is kHold's (within 0.5 mm and 0.1 degrees)");
        }
    }

    std::printf("3 the draws beside the item's own\n");
    using itemrows::LeftOut;
    Check(!itemrows::ByDraw(5802, 6102) && !itemrows::ByDraw(1620, 0) && !itemrows::ByDraw(300, 1620), "the knife's depth pass and its tags are no row's own draw");
    Check(LeftOut(true, false, -1) && LeftOut(true, false, 40), "with the item the mod's, no gun lately: left out");
    Check(!LeftOut(false, false, 40), "the item the game's: drawn");
    Check(!LeftOut(true, true, 40), "the arms': drawn");
    Check(!LeftOut(true, false, 0) && !LeftOut(true, false, 1), "a gun drawn this frame or the last (a switch): drawn, they may be the gun's");
    Check(LeftOut(true, false, 2), "two frames after the gun: left out");

    std::printf("4 the game's own draw through a switch\n");
    Check(itemrows::Holdable(4182) && itemrows::Holdable(7065) && itemrows::Holdable(3636), "a VR hand can hold the knife, the M67 and the repair tool");
    bool all = true;
    for (const itemrows::Row& r : itemrows::kRows)
        all = all && itemrows::Holdable(r.count) == (r.hands || r.place != itemrows::kGadget);
    Check(all, "every row by whether it has a hand's place");
    Check(!itemrows::Holdable(5802) && !itemrows::Holdable(0), "not what is no item's own draw");
    itemrows::Hosts h;
    Check(h.Step(true, false, false, 1000), "no item up yet (its draws run ahead of the slot): left out");
    Check(h.Step(true, true, false, 1100), "just up, not in the hand yet: left out");
    Check(h.Step(true, true, true, 1300) && h.Step(true, true, true, 9000), "in the hand: left out");
    Check(h.Step(true, true, false, 9100) && !h.Step(true, true, false, 10200), "a hand that hasn't held it for a second: the game's drawn again");
    Check(h.Step(true, true, true, 10300), "back in the hand: left out again");
    Check(!h.Step(false, true, true, 10400), "the hands off or the right controller not seen: the game's");
    std::printf("%d failed\n", g_failed);
    return g_failed;
}
