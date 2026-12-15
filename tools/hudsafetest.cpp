// The game's soldier HUD in the stereo picture (src/hudsafe.h, 2026-12-15): the safe area "auto" gives for [window] size, where the game's
// minimap and counter then sit, and the rectangles the wrist and the magazine draw them from. Each check prints PASS or FAIL; the exit code
// is the number failed.
//   1  the margin fit against every bench measurement (within 0.006 of the width)
//   2  SafeAreaFor: 0.825 at 2400, 0.695 at 2900, 0.783 at 2560, the usual 0.95 at 1600 and below, 0.60 at the most; with it the margin
//      stays 0.05-0.07 from size 2400 to 3300
//   3  tools/gamesettings.ps1 says the same line ("hudsafe: 0.825 0.00026 2400 0.60 0.95")
//   4  the rectangles: each measured corner inside its rectangle at 2900 and 2560; both inside the band; the band within the viewport;
//      hudgrab::PartOf gives each one's place in the band's picture
//   5  Usable: 0.95 at 2900 (-0.10) not; auto at 1600-3300 yes; 0.60 at 2400 (0.20) not
// Usage: hudsafetest

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#include "../src/hudsafe.h"

#ifndef HUDSAFE_PS1
#define HUDSAFE_PS1 "tools/gamesettings.ps1"
#endif

namespace {

int g_failed = 0;

void Check(bool ok, const char* fmt, ...) {
    char text[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof text, fmt, args);
    va_end(args);
    printf("  %s  %s\n", ok ? "PASS" : "FAIL", text);
    if (!ok)
        ++g_failed;
}

bool Near(float a, float b, float within) {
    return std::fabs(a - b) <= within;
}

struct Measured {
    int size;
    float safe;
    float margin;  // the counter's right edge in from the picture's, a share of its width
};
// The bench, 2026-12-15 (the counter's right edge in "wristtest 3"'s 1200-wide grab).
const Measured kMeasured[] = {{2900, 0.70f, 68.0f / 1200}, {2560, 0.78f, 76.0f / 1200}, {2900, 0.75f, 30.0f / 1200},
                              {2900, 0.60f, 145.0f / 1200}, {2400, 0.75f, 129.0f / 1200}};

bool Inside(const hudgrab::Rect& r, float x0, float y0, float x1, float y1) {
    return r.x0 <= x0 && r.y0 <= y0 && r.x1 >= x1 && r.y1 >= y1;
}

}  // namespace

int main() {
    printf("hudsafetest: the game's soldier HUD in the stereo picture (src/hudsafe.h)\n");

    printf("1  the margin fit\n");
    for (const Measured& m : kMeasured) {
        const float fit = hudsafe::MarginFor(m.safe, m.size);
        Check(Near(fit, m.margin, 0.006f), "size %d, safe %.2f: measured %.3f, fitted %.3f", m.size, m.safe, m.margin, fit);
    }

    printf("2  SafeAreaFor\n");
    Check(Near(hudsafe::SafeAreaFor(2400), 0.825f, 1e-4f) && Near(hudsafe::SafeAreaFor(2900), 0.695f, 1e-4f) &&
              Near(hudsafe::SafeAreaFor(2560), 0.7834f, 1e-3f),
          "2400 %.3f, 2900 %.3f, 2560 %.3f", hudsafe::SafeAreaFor(2400), hudsafe::SafeAreaFor(2900), hudsafe::SafeAreaFor(2560));
    Check(hudsafe::SafeAreaFor(1600) == 0.95f && hudsafe::SafeAreaFor(800) == 0.95f && hudsafe::SafeAreaFor(5000) == 0.60f,
          "1600 %.2f, 800 %.2f, 5000 %.2f", hudsafe::SafeAreaFor(1600), hudsafe::SafeAreaFor(800), hudsafe::SafeAreaFor(5000));
    float least = 1.0f, most = 0.0f;
    for (int size = 2400; size <= 3300; size += 50) {
        const float m = hudsafe::MarginFor(hudsafe::SafeAreaFor(size), size);
        least = std::fmin(least, m), most = std::fmax(most, m);
    }
    Check(least >= 0.05f && most <= 0.07f, "with it, sizes 2400-3300: the margin %.3f-%.3f", least, most);

    printf("3  the PowerShell's line\n");
    std::ifstream f(HUDSAFE_PS1);
    std::stringstream text;
    text << f.rdbuf();
    char want[128];
    snprintf(want, sizeof want, "hudsafe: %.3f %.5f %.0f %.2f %.2f", hudsafe::kSafeAt, hudsafe::kSafePerPixel, hudsafe::kSafeSize,
             hudsafe::kSafeLeast, hudsafe::kSafeMost);
    const std::string s = text.str();
    Check(f.good() || !s.empty(), "%s read (%zu bytes)", HUDSAFE_PS1, s.size());
    Check(s.find(want) != std::string::npos && s.find("0.825 - 0.00026 * ($size - 2400)") != std::string::npos &&
              s.find("[Math]::Min(0.95, [Math]::Max(0.60, $s))") != std::string::npos,
          "it says \"%s\" and works it out the same", want);

    printf("4  the rectangles\n");
    const float m2900 = hudsafe::MarginFor(0.70f, 2900), m2560 = hudsafe::MarginFor(0.78f, 2560);
    // (The measured boxes, shares of 1200x600: the minimap's square, the counter.)
    Check(Inside(hudsafe::Minimap(m2900), 66.0f / 1200, 503.0f / 600, 113.0f / 1200, 555.0f / 600) &&
              Inside(hudsafe::Minimap(m2560), 74.0f / 1200, 499.0f / 600, 121.0f / 1200, 555.0f / 600),
          "the minimap's square inside its rectangle at 2900 and 2560");
    Check(Inside(hudsafe::Counter(m2900), 1086.0f / 1200, 531.0f / 600, 1132.0f / 1200, 564.0f / 600) &&
              Inside(hudsafe::Counter(m2560), 1078.0f / 1200, 527.0f / 600, 1124.0f / 1200, 559.0f / 600),
          "the counter inside its rectangle at 2900 and 2560");
    // #68: the points hole in the middle, clear of the squad list (seen on the bench) and of the minimap's and counter's rectangles at any margin.
    {
        const float* p = hudsafe::kPoints;
        const auto apart = [p](const hudgrab::Rect& r) { return p[2] <= r.x0 || r.x1 <= p[0] || p[3] <= r.y0 || r.y1 <= p[1]; };
        bool clear = p[0] < 0.5f && p[2] > 0.5f && p[1] > 0.5f && p[3] <= 0.80f;
        for (float m : {m2900, m2560, 0.02f, 0.16f})
            clear = clear && apart(hudsafe::Minimap(m)) && apart(hudsafe::Counter(m));
        clear = clear && apart(hudgrab::Rect{0.39f, 0.80f, 0.46f, 0.83f});
        Check(clear, "the points hole %.2f %.2f to %.2f %.2f: across the middle below the crosshair, clear of the squad list, the minimap and the counter", p[0],
              p[1], p[2], p[3]);
    }
    for (float m : {m2900, m2560, 0.02f, 0.16f}) {
        const hudgrab::Rect band = hudsafe::Band(m);
        float uv[4];
        const bool mapIn = hudgrab::PartOf(band, hudsafe::Minimap(m), uv);
        const float mapU0 = uv[0];
        const bool counterIn = hudgrab::PartOf(band, hudsafe::Counter(m), uv);
        Check(mapIn && counterIn && band.x0 >= 0.0f && band.x1 <= 1.0f && mapU0 >= 0.0f && uv[2] <= 1.0f,
              "margin %.3f: both inside the band %.3f-%.3f (the minimap from u %.3f, the counter to u %.3f)", m, band.x0, band.x1, mapU0, uv[2]);
    }

    printf("5  Usable\n");
    Check(!hudsafe::Usable(hudsafe::MarginFor(0.95f, 2900)), "0.95 at 2900 (%.3f): not", hudsafe::MarginFor(0.95f, 2900));
    bool all = true;
    for (int size = 1600; size <= 3300; size += 100)
        all = all && hudsafe::Usable(hudsafe::MarginFor(hudsafe::SafeAreaFor(size), size));
    Check(all, "auto at every size 1600-3300: yes");
    Check(!hudsafe::Usable(hudsafe::MarginFor(0.60f, 2400)), "0.60 at 2400 (%.3f): not", hudsafe::MarginFor(0.60f, 2400));

    printf("hudsafetest: %d failed\n", g_failed);
    return g_failed;
}
