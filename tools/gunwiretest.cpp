// The gun line for the server mod's client Lua (src/gunwire.h, #78): see CMakeLists.txt.
#include <cstdio>
#include <cstring>
#include <string>

#include "../src/gunwire.h"

static int g_failed = 0, g_counted = 0;
static void Check(const char* what, bool ok) {
    ++g_counted;
    if (!ok)
        ++g_failed;
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
}

int main() {
    // A turn of 90 degrees about up at the gun 500 m out, and 0.3 m up: x' = R (x - b) + b + s.
    const float b[3] = {-500.25f, 60.5f, -560.75f}, s[3] = {0.1f, 0.3f, -0.2f};
    const float R[9] = {0, 0, 1, 0, 1, 0, -1, 0, 0};
    float delta[16] = {};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c)
            delta[r * 4 + c] = R[r * 3 + c];
        delta[r * 4 + 3] = b[r] + s[r] - (R[r * 3] * b[0] + R[r * 3 + 1] * b[1] + R[r * 3 + 2] * b[2]);
    }
    delta[15] = 1;
    const float body[12] = {1, 0, 0, b[0], 0, 1, 0, b[1], 0, 0, 1, b[2]};
    char line[256];
    const int n = gunwire::Format(line, sizeof(line), delta, body);
    float v[15] = {};
    const int got = std::sscanf(line, "gun %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7], &v[8],
                                &v[9], &v[10], &v[11], &v[12], &v[13], &v[14]);
    Check("15 numbers after the word", n > 0 && got == 15);
    // A light 0.4 m ahead of the gun and 0.05 up, as the Lua carries it: its offset turned, put at the drawn gun.
    const float off[3] = {0, 0.05f, 0.4f};
    float at[3];
    for (int r = 0; r < 3; ++r)
        at[r] = v[3 + r] + v[6 + r * 3] * off[0] + v[7 + r * 3] * off[1] + v[8 + r * 3] * off[2];
    Check("a light on the gun lands on the drawn gun to a millimetre", std::fabs(at[0] - (b[0] + s[0] + 0.4f)) < 0.001f &&
          std::fabs(at[1] - (b[1] + s[1] + 0.05f)) < 0.001f && std::fabs(at[2] - (b[2] + s[2])) < 0.001f);
    Check("a buffer too small: nothing", gunwire::Format(line, 40, delta, body) == 0);
    delta[3] = std::nanf("");
    Check("no number: nothing", gunwire::Format(line, sizeof(line), delta, body) == 0);
    std::printf("gunwiretest: %d of %d checks passed\n", g_counted - g_failed, g_counted);
    return g_failed;
}
