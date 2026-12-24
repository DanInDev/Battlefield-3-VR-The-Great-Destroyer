// togethersights.h (#78): the Reflex's, the IRNV's and the ballistic scope's lenses in together mode, and that the campaign's are left alone.
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#include "../src/togethersights.h"

static int g_failed = 0;
static void Check(bool ok, const char* what) {
    std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
    g_failed += ok ? 0 : 1;
}
static std::string Read(const char* path) {
    std::ifstream f(path, std::ios::binary);
    std::stringstream s;
    s << f.rdbuf();
    std::string t = s.str();
    std::erase(t, '\r');
    return t;
}

int main() {
    using namespace togethersights;
    // 1. The dot: one for both sights, red, no dark part, its middle on the line, under half a degree across.
    const scopemarks::Marks* dot = Marks(Sight::kRx01);
    Check(dot && dot == Marks(Sight::kIrnv) && dot->brightCount > 0 && dot->darkCount == 0 && dot->color[0] == 1.0f && dot->color[1] == 0.0f, "1 one red dot for the Reflex and the IRNV");
    float low[2] = {1, 1}, high[2] = {-1, -1};
    for (int i = 0; dot && i < dot->brightCount; ++i) {
        const float at[2] = {dot->bright[i].x, dot->bright[i].y};
        for (int k = 0; k < 2; ++k)
            low[k] = std::fmin(low[k], at[k]), high[k] = std::fmax(high[k], at[k]);
    }
    char what[200];
    std::snprintf(what, sizeof(what), "2 its middle on the line (%.2f %.2f mrad), %.2f degrees across", (low[0] + high[0]) * 500.0f, (low[1] + high[1]) * 500.0f,
                  (high[0] - low[0]) * 57.29578f);
    Check(std::fabs(low[0] + high[0]) < 0.001f && std::fabs(low[1] + high[1]) < 0.001f && high[0] - low[0] > 0.003f && high[0] - low[0] < 0.0095f, what);
    // 3. The ballistic scope's reticle: both its parts, centred on the line within a milliradian, inside what a 10x lens shows (0.38 / 10.28 is the lens's own dark
    // edge; the frame round the cross reaches past it).
    const scopemarks::Marks* cross = Marks(Sight::kBallistic);
    low[0] = low[1] = 1, high[0] = high[1] = -1;
    for (int i = 0; cross && i < cross->darkCount; ++i) {
        const float at[2] = {cross->dark[i].x, cross->dark[i].y};
        for (int k = 0; k < 2; ++k)
            low[k] = std::fmin(low[k], at[k]), high[k] = std::fmax(high[k], at[k]);
    }
    std::snprintf(what, sizeof(what), "3 the ballistic scope's reticle: %d dark, %d in colour, middle (%.2f %.2f) mrad, reach %.4f", cross ? cross->darkCount : 0,
                  cross ? cross->brightCount : 0, (low[0] + high[0]) * 500.0f, (low[1] + high[1]) * 500.0f, cross ? cross->reach : 0.0f);
    Check(cross && cross->darkCount == 480 && cross->brightCount == 282 && std::fabs(low[0] + high[0]) < 0.002f && std::fabs(low[1] + high[1]) < 0.002f &&
              cross->reach > 0.035f && cross->reach < 0.06f, what);
    Check(!Marks(Sight::kOther), "4 any other sight: its own row's marks");
    Check(Night(Sight::kIrnv) && !Night(Sight::kRx01) && !Night(Sight::kBallistic) && !Night(Sight::kOther), "5 the IRNV's glass alone a night picture");
    // 6. skin.cpp: every one of the rules asked only in together mode.
    const std::string skin = Read("src/skin.cpp");
    const auto has = [&](const char* s) { return skin.find(s) != std::string::npos; };
    if (skin.empty()) {
        std::printf("SKIP  6 no src/skin.cpp here\n");
    } else {
        Check(has("InTogether() ? togethersights::Marks(TogetherSight(s)) : nullptr") && has("if (InTogether() && togethersights::Marks(TogetherSight(s)))") &&
                  has("zoomLens.night = InTogether() && togethersights::Night(TogetherSight(sight));") &&
                  has(": InTogether() ? std::tan(kind.up * 3.14159265f / 180.0f)") && has("    if (InTogether())\n        return true;\n    return !s.onlyOn"),
              "6 skin.cpp asks them in together mode alone");
    }
    // 7. The M416, drawn by the rifle's own path: a sight fitted to it asked for there in together mode alone, and the aim told of it.
    const std::string part = Read("src/skin_partlog.inl");
    if (part.empty() || skin.empty())
        std::printf("SKIP  7 no src/skin_partlog.inl here\n");
    else
        Check(part.find("if (InTogether() && RifleSightOf(ctx, {count, start, base}, bones, frameNow, sight))") != std::string::npos &&
                  has("if (!out.haveGlass && g_rifleGlass.have && frameNow - g_rifleGlass.frame <= 2)"),
              "7 the M416's fitted sight has its lens too, in together mode alone");
    std::printf(g_failed ? "togethersightstest: %d FAILED\n" : "togethersightstest: all passed\n", g_failed);
    return g_failed ? 1 : 0;
}
