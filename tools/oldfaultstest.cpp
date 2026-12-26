// The old faults' words of weapon.txt (src/oldfaults.h): each off without its line, on with it, its line taken out of the text and nothing else's,
// a word inside another word not taken. And where the DLL's own sources have them. (Whichever way each kOnByDefault stands, but for d7: levelfixes on.)
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#include "../src/oldfaults.h"

namespace {
int g_checks = 0, g_failed = 0;
void Check(const char* row, bool ok, const char* what) {
    ++g_checks;
    if (!ok)
        ++g_failed;
    std::printf("%s %s %s\n", ok ? "ok  " : "FAIL", row, what);
}
std::string File(const char* path) {
    std::ifstream f(path, std::ios::binary);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
bool Has(const std::string& text, const char* part) { return text.find(part) != std::string::npos; }
oldfaults::Words Read(std::string& text) {
    text.push_back('\0');
    const oldfaults::Words w = oldfaults::TakeLines(text.data(), {});
    text.pop_back();
    return w;
}
}  // namespace

int main() {
    std::string t;
    Check("w1", !Read(t).levelFixes && !oldfaults::TakeLines(nullptr, {}).levelFixes, "no text, no file: every word off");
    t = "recoil 1\r\nlevelfixes 1\r\nsteer 0\r\n";
    Check("w2", Read(t).levelFixes == 1 && t == "recoil 1\r\n            \r\nsteer 0\r\n", "levelfixes 1: on, its line blanked, the others as they were");
    t = "levelfixes";
    Check("w3", Read(t).levelFixes && t == "          ", "no number, no line end: on");
    t = "levelfixes 2\n";
    Check("w3", Read(t).levelFixes == 2, "levelfixes 2: that (the triggers too)");
    t = "levelfixes 0\n";
    Check("w4", !Read(t).levelFixes, "levelfixes 0: off");
    t = "xlevelfixes 1\nlevelfixes_b 1\n";
    Check("w5", !Read(t).levelFixes && t == "xlevelfixes 1\nlevelfixes_b 1\n", "inside another word: not taken, the text as it was");
    t = "pouchshade 1\nmagbase 1\n";
    Check("w7", Read(t).pouchShade == 1.0f && t == "            \nmagbase 1\n", "pouchshade 1: on, its line alone blanked");
    t = "pouchshade 70\nlevelfixes 1\n";
    const oldfaults::Words both = Read(t);
    Check("w8", both.pouchShade == 70.0f && both.levelFixes, "pouchshade 70 and levelfixes 1: both");
    t = "unseenhands 3\n";
    Check("w9", Read(t).unseenHands == 3 && oldfaults::Words{}.unseenHands == 0, "unseenhands 3: that number; 0 without its line");
    t = "lodfov 80\nfardetail 1.25\n";
    Check("w10", Read(t).farDetail == 1.25f && t == "lodfov 80\n              \n", "fardetail 1.25: that number, lodfov's line left to its reader");
    oldfaults::Words on;
    on.levelFixes = 1;
    char other[] = "recoil 1\n";
    Check("w6", oldfaults::TakeLines(other, on).levelFixes, "a default flipped to on stays on without a line");
    const std::string fix = File("src\\levelfix.h"), skin = File("src\\skin.cpp"), pick = File("src\\pickups.cpp"), xr = File("src\\xr_runtime.cpp");
    if (fix.empty() || skin.empty()) {
        std::printf("SKIP d1 the sources aren't here (run it from the project's folder)\n");
    } else {
        const std::string words = File("src\\oldfaults.cpp");
        Check("d1", Has(fix, "constexpr bool kOnByDefault = ") && Has(words, "levelfix::kOnByDefault") && Has(words, "pouchshade::kOnByDefault") &&
                        Has(words, "unseen::kOnByDefault") && Has(words, "fardetail::kOnByDefault"),
              "with no line each word is its own one constant");
        Check("d7", Has(fix, "constexpr bool kOnByDefault = true;") && Has(words, "defaults.levelFixes = levelfix::kOnByDefault ? 1 : 0;"),
              "levelfixes with no line: the door, not the triggers (levelfixes 2)");
        Check("d2", Has(skin, "oldfaults::ReadWords(nullptr);") && Has(skin, "oldfaults::ReadWords(text);"), "skin.cpp reads the words, and lets them go with the file");
        const std::string hands = File("src\\hands.cpp");
        Check("d4", Has(hands, "    UnseenStep(t, {trackedLeft") && Has(skin, "|| t.leftHidden;") &&
                        Has(skin, "!t.leftHidden && !RigLeftAway"),
              "unseenhands: its step and both of skin.cpp's places in");
        Check("d5", Has(skin, "KeepEffects(g_gunEffect, t, ctx, bones + 2 * 12)") && Has(skin, "KeepEffects(g_launcherEffect, t, ctx, game)") &&
                        Has(skin, "KeepEffects(g_launcherEffect, t, ctx, frame)") && Has(hands, "rocketOut.holding && !rocketOut.onFrame, rocketOut.onFrame}});"),
              "a hidden gun's flash, smoke and casings kept in all three guns' draws; the launcher's case told by whether the hand has it");
        Check("d6", Has(xr, "whole && s_frames && s_shown * 2 > s_frames && g_sessionState == XR_SESSION_STATE_FOCUSED &&\r\n") ||
                        Has(xr, "whole && s_frames && s_shown * 2 > s_frames && g_sessionState == XR_SESSION_STATE_FOCUSED &&\n"),
              "fardetail's guard judges focused seconds of play alone");
        Check("d3", Has(pick, "levelfix::GameTick(own);") && Has(xr, "levelfix::OnFrame();"), "the level fixes ride the pickups' hook and say their lines each frame");
    }
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
