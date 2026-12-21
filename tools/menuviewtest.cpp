// Together mode's flat view follows the game's menu (src/menuview.h, #102). Prints PASS or FAIL a check; the exit code is the number failed.
//   1  the screens' names, as the bench logged them
//   3  the hands gone while alive, taken by itself (src/handsgone.h)
//   2  open and close by the button, by RESUME, by a suicide and a new life; a view the player switched left alone
#include <cstdio>

#include "../src/handsgone.h"
#include "../src/menuview.h"

namespace {
int g_failed = 0;
void Check(bool ok, const char* what) {
    std::printf("  %s  %s\n", ok ? "PASS" : "FAIL", what);
    g_failed += !ok;
}
// The view as PollHotkeys keeps it.
struct View {
    menuview::State s;
    bool flat = false, open = false, alive = true;
    void Frame() {
        const menuview::Do d = menuview::Step(s, open, alive, flat);
        if (d != menuview::Do::kNothing)
            flat = d == menuview::Do::kFlat;
    }
    void Frames(int n) {
        while (n-- > 0)
            Frame();
    }
    void Told(const char* name) {
        const menuview::Screen k = menuview::Of(name);
        if (k != menuview::Screen::kOther)
            open = k == menuview::Screen::kMenu;
        Frames(3);
    }
    void Alive(bool now) {  // (a death and a spawn switch it themselves)
        alive = now;
        flat = !now;
        Frames(3);
    }
};
}  // namespace

int main() {
    using menuview::Of;
    using menuview::Screen;
    std::printf("1 the names\n");
    Check(Of("IngameMenuMP") == Screen::kMenu, "the menu");
    Check(Of("HudScreen") == Screen::kHud && Of("HudMPScreen") == Screen::kHud && Of("HudTDMScreen") == Screen::kHud && Of("HudConquestScreen") == Screen::kHud, "the HUD's");
    Check(Of("CrosshairDefault") == Screen::kOther && Of("DefaultTrackingScreen") == Screen::kOther && Of("TabListenerScreen") == Screen::kOther &&
              Of("ScoreboardTwoTeamsHUD32Screen") == Screen::kOther && Of("Hud") == Screen::kOther && Of("") == Screen::kOther && Of(nullptr) == Screen::kOther,
          "the rest say nothing");

    std::printf("2 the view\n");
    View v;
    v.Frames(5);
    Check(!v.flat, "no menu: the headset's view");
    for (int i = 0; i < 3; ++i) {
        v.Told("IngameMenuMP");
        const bool up = v.flat;
        v.Told("ScoreboardTwoTeamsHUD32Screen");
        const bool page = v.flat;
        v.Told("HudScreen");
        v.Told("HudMPScreen");
        Check(up && page && !v.flat, "opened: flat, on its pages too; closed, whatever closed it: the headset's view");
    }
    v.Told("IngameMenuMP");
    v.Alive(false);
    Check(v.flat, "a suicide from it: the deploy screen, flat");
    v.Told("HudScreen");
    Check(v.flat, "the HUD's screens before the spawn: still flat");
    v.Alive(true);
    Check(!v.flat, "the new life: the headset's view");
    v.Told("IngameMenuMP");
    const bool again = v.flat;
    v.Told("HudScreen");
    Check(again && !v.flat, "... and the menu opens flat and closes to the headset's view as before");
    v.Told("IngameMenuMP");
    v.flat = false;
    v.Frames(5);
    Check(!v.flat, "switched back by hand (F8, B held) with the menu up: left so");
    v.Told("HudScreen");
    Check(!v.flat, "... and closing it changes nothing");
    v.flat = true;
    v.Frames(3);
    v.Told("IngameMenuMP");
    v.Told("HudScreen");
    Check(v.flat, "flat by hand before the menu: flat after it");
    std::printf("3 the hands gone\n");
    handsgone::State g;
    int taken = 0;
    for (int second = 0; second < 60; ++second)
        taken += handsgone::Step(g, true, second % 4 == 3 ? 500 : 0);
    Check(taken == 0, "gaps of 3 s: nothing");
    for (int second = 0; second < 60; ++second)
        taken += handsgone::Step(g, false, 0);
    Check(taken == 0, "dead or flat: nothing");
    for (int second = 0; second < 60; ++second)
        taken += handsgone::Step(g, true, 0);
    Check(taken == 1, "a minute without: taken once");
    for (int life = 0; life < 10; ++life) {
        handsgone::Step(g, true, 300);
        for (int second = 0; second < 10; ++second)
            taken += handsgone::Step(g, true, 0);
    }
    Check(taken == handsgone::kTimes, "again and again: a few times a launch, no more");
    std::printf("%d failed\n", g_failed);
    return g_failed;
}
