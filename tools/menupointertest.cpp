// src/menupointer.h: the right controller's ray onto theater mode's flat screen (issue #1). Exit code: failed checks.

#include <cmath>
#include <cstdio>

#include "../src/menupointer.h"

namespace {
int g_failed = 0, g_counted = 0;
void Check(const char* name, bool ok) {
    ++g_counted;
    if (!ok) {
        ++g_failed;
        std::printf("FAIL %s\n", name);
    }
}
bool Near(float a, float b) { return std::fabs(a - b) < 1e-3f; }
menupointer::Qn AboutY(float a) { return {0, std::sin(a / 2), 0, std::cos(a / 2)}; }
menupointer::Qn AboutX(float a) { return {std::sin(a / 2), 0, 0, std::cos(a / 2)}; }
constexpr float kPi = 3.14159265f;
}  // namespace

int main() {
    using menupointer::Aim;
    const float d = 2.5f, w = 3.2f, h = 3.2f;  // the default screen: 2.5 m ahead, 3.2 m wide, square (a 2400x2400 picture)

    auto centre = Aim({0, 0, 0}, {}, d, w, h);
    Check("straight ahead from the middle: the centre", centre.on && Near(centre.u, 0.5f) && Near(centre.v, 0.5f));

    auto shifted = Aim({0.8f, 0.4f, 0}, {}, d, w, h);
    Check("from 0.8 m right, 0.4 m up: right of and above the centre", shifted.on && Near(shifted.u, 0.75f) && Near(shifted.v, 0.375f));

    // turned 45 degrees left (about +y): the ray meets the plane 2.5 m to the left, past the screen's left edge (1.6 m)
    auto left = Aim({0, 0, 0}, AboutY(kPi / 4), d, w, h);
    Check("45 degrees left: off the screen's left edge", !left.on && left.u < 0);

    // 20 degrees down: y = -2.5 tan 20 = -0.91 -> v = 0.5 + 0.91 / 3.2
    auto down = Aim({0, 0, 0}, AboutX(-kPi / 9), d, w, h);
    Check("20 degrees down: lower half", down.on && Near(down.v, 0.5f + 2.5f * std::tan(kPi / 9) / 3.2f));

    Check("pointing backwards: nothing", !Aim({0, 0, 0}, AboutY(kPi), d, w, h).on);
    Check("past the screen: nothing", !Aim({0, 0, -3.0f}, {}, d, w, h).on);
    Check("no screen size: nothing", !Aim({0, 0, 0}, {}, d, 0, h).on);

    // stillness: a moving spot moves the cursor; one held still stops after 2 s; moving again takes it back
    menupointer::Stillness s;
    menupointer::Spot a{true, 0.5f, 0.5f}, b{true, 0.6f, 0.5f};
    Check("first spot moves", menupointer::Moving(s, a, 0.011));
    bool still = true;
    for (int i = 0; i < 150; ++i)
        still = menupointer::Moving(s, a, 0.011);  // 1.65 s
    Check("still 1.65 s: still moving the cursor", still);
    for (int i = 0; i < 60; ++i)
        still = menupointer::Moving(s, a, 0.011);  // 2.3 s in all
    Check("still past 2 s: no longer", !still);
    Check("moved again: takes it back", menupointer::Moving(s, b, 0.011));
    Check("off the screen: no", !menupointer::Moving(s, menupointer::Spot{}, 0.011));

    std::printf("menupointertest: %d of %d checks passed\n", g_counted - g_failed, g_counted);
    return g_failed;
}
