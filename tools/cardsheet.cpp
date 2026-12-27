// Sheets of the cards' pictures (src/cardart.h), to be looked at: every card of every controller at four moments of its animation, and the tank's and the jet's
// lessons as they are seen on a Steam Frame over a bright desert and a dark cockpit.
//   cardsheet FOLDER [family]            sheet_<family>.png each, sheet_tank.png, sheet_jet.png
//   cardsheet FOLDER one FAMILY ACT [N]  one card large, N moments of it (12)
#include <windows.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../src/cardart.h"
#include "../src/cardtext.h"
#include "dimaview.h"

namespace {

using namespace cardart;
using cardshow::Act;
constexpr const char* kFiles[cardkeys::kFamilies] = {"frame", "quest", "index", "pico", "vive", "wmr", "plain"};

struct Sheet {
    int w, h;
    std::vector<uint8_t> rgb;
    Sheet(int w_, int h_) : w(w_), h(h_), rgb(static_cast<size_t>(w_) * h_ * 3, 0) {}
    uint8_t* At(int x, int y) { return &rgb[(static_cast<size_t>(y) * w + x) * 3]; }
};
void Lay(Sheet& s, const ga::Picture& p, int x0, int y0) {
    for (int y = 0; y < p.f.h; ++y)
        for (int x = 0; x < p.f.w; ++x) {
            if (x + x0 < 0 || y + y0 < 0 || x + x0 >= s.w || y + y0 >= s.h)
                continue;
            const float* a = &p.at[(static_cast<size_t>(y) * p.f.w + x) * 4];
            uint8_t* t = s.At(x + x0, y + y0);
            for (int k = 0; k < 3; ++k)
                t[k] = static_cast<uint8_t>(std::clamp(a[k] + t[k] / 255.0f * (1.0f - a[3]), 0.0f, 1.0f) * 255.0f + 0.5f);
        }
}
void Say(Sheet& s, const char* text, int x, int y, int high, float grey = 0.8f) {
    ta::Cover c;
    if (!tutorialdraw::CoverOf(text, high, FW_NORMAL, 1, c))
        return;
    for (int cy = 0; cy < c.h; ++cy)
        for (int cx = 0; cx < c.w; ++cx)
            if (x + cx >= 0 && x + cx < s.w && y + cy - c.h / 2 >= 0 && y + cy - c.h / 2 < s.h) {
                uint8_t* t = s.At(x + cx, y + cy - c.h / 2);
                const float a = c.at[static_cast<size_t>(cy) * c.w + cx];
                for (int k = 0; k < 3; ++k)
                    t[k] = static_cast<uint8_t>(t[k] + (grey * 255.0f - t[k]) * a);
            }
}
Art Card(cardkeys::Family f, Act a, const char* words, float perUnit) {
    const cardkeys::Key k = cardkeys::KeyOf(f, a);
    Text t;
    if (!cardtext::Make(k.name, words, perUnit, t))
        std::printf("words don't fit: %s: %s\n", k.name, words);
    static const Alike s_near(2.0f), s_seen(1.4f);
    return Paint(f, k, cardkeys::SideOf(words), t, perUnit, perUnit > 1.7f ? s_near : s_seen);
}
ga::Picture Moment(const Art& art, float t, float perUnit) {
    ga::Picture p(Canvas(perUnit));
    Compose(art, At(art.key, art.spot, art.side, t), 1.0f, p);
    return p;
}
// The moments that tell: at rest, on its way, there, and further on.
void Moments(const Key& k, float (&t)[4]) {
    const auto put = [&](float a, float b, float c, float d) { t[0] = a, t[1] = b, t[2] = c, t[3] = d; };
    if (k.part == Part::kHead)
        put(0.05f, 0.95f, 1.65f, 2.4f);
    else if (k.part == Part::kThumb)
        put(0.1f, 0.42f, 0.52f, 1.2f);
    else if (k.how == How::kMove)
        put(0.45f, 1.35f, 2.25f, 3.15f);
    else if (k.how == How::kPush || k.how == How::kPull)
        put(0.35f, 0.8f, 1.5f, 2.6f);
    else if (k.how == How::kHold || k.how == How::kHoldDown)
        put(0.1f, 0.65f, 1.3f, 2.2f);
    else if (k.how != How::kPress)
        put(0.2f, 0.47f, 0.56f, 0.8f);
    else
        put(0.1f, 0.45f, 0.62f, 0.85f);
}

// A bright desert and a dark cockpit, plainly: a sky, sand and a gun barrel; and a panel with its lamps.
void Ground(Sheet& s, int x0, int y0, int w, int h, bool desert) {
    unsigned seed = 7;
    const auto noise = [&] { return static_cast<int>((seed = seed * 1103515245u + 12345u) >> 16 & 15) - 7; };
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const float v = static_cast<float>(y) / h, u = static_cast<float>(x) / w;
            float c[3];
            if (desert) {
                const float hill = 0.40f + 0.03f * std::sin(u * 9.0f) + 0.015f * std::sin(u * 31.0f);
                if (v < hill)
                    c[0] = 196 + 50 * v / hill, c[1] = 214 + 26 * v / hill, c[2] = 236 - 10 * v / hill;
                else
                    c[0] = 226 - 40 * (v - hill), c[1] = 196 - 46 * (v - hill), c[2] = 150 - 44 * (v - hill);
            } else {
                c[0] = 13 + 10 * (1 - v), c[1] = 16 + 13 * (1 - v), c[2] = 19 + 18 * (1 - v);
                if (std::fabs(std::fmod(u * 8.0f, 1.0f) - 0.5f) > 0.47f || std::fabs(std::fmod(v * 5.0f, 1.0f) - 0.5f) > 0.46f)
                    c[0] += 9, c[1] += 10, c[2] += 11;
            }
            const int n = noise();
            uint8_t* t = s.At(x0 + x, y0 + y);
            for (int k = 0; k < 3; ++k)
                t[k] = static_cast<uint8_t>(std::clamp(static_cast<int>(c[k]) + n / (desert ? 1 : 3), 0, 255));
        }
}

void Family_(const std::string& folder, cardkeys::Family f) {
    const float seen = 0.92f, paint = 1.4f;
    const ga::Frame c = Canvas(seen);
    const int across = 2, gap = 14, cellW = 4 * c.w + 40, cellH = c.h + 46;
    const int rows = (cardkeys::kActs - 1 + across - 1) / across;
    Sheet s(across * cellW + gap, rows * cellH + 80);
    for (size_t i = 0; i < s.rgb.size(); i += 3)
        s.rgb[i] = 22, s.rgb[i + 1] = 27, s.rgb[i + 2] = 32;
    char head[160];
    snprintf(head, sizeof(head), "The cards on %s%s controller", cardkeys::FamilyName(f), f == cardkeys::Family::kVive ? ", each a" : "");
    Say(s, head, 24, 40, 40, 1.0f);
    for (int a = 1; a < cardkeys::kActs; ++a) {
        const int cell = a - 1, x0 = gap + (cell % across) * cellW, y0 = 74 + (cell / across) * cellH;
        const Act act = static_cast<Act>(a);
        char line[160];
        snprintf(line, sizeof(line), "%s%s", cardkeys::ActName(act), cardkeys::Has(f, act) ? "" : ": this controller has no such button: no card");
        Say(s, line, x0 + 8, y0 + 18, 22);
        if (!cardkeys::Has(f, act))
            continue;
        const Art art = Card(f, act, cardkeys::Sample(static_cast<Act>(a)), paint);
        float t[4];
        Moments(art.key, t);
        for (int m = 0; m < 4; ++m)
            Lay(s, Moment(art, t[m], seen), x0 + m * (c.w + 6), y0 + 34);
    }
    dimaview::WritePng(folder + "\\sheet_" + kFiles[static_cast<int>(f)] + ".png", s.w, s.h, s.rgb);
    std::printf("sheet_%s.png %d x %d\n", kFiles[static_cast<int>(f)], s.w, s.h);
}

struct Lesson {
    Act act;
    const char* words;
};
void Seen(const std::string& folder, const char* name, const char* title, const Lesson* l, int count) {
    // (24 pixels a degree on the Frame; a card 14 degrees across for its 440 units. Twice as large here, to be looked at on a screen.)
    const float seen = 14.0f * 24.0f / 440.0f * 1.35f, paint = 1.4f;
    const ga::Frame c = Canvas(seen);
    const int across = 4, rows = (count + across - 1) / across, gap = 10, w = across * (c.w + gap) + gap, block = rows * (c.h + gap) + gap;
    Sheet s(w, 2 * block + 70);
    for (size_t i = 0; i < s.rgb.size(); i += 3)
        s.rgb[i] = 22, s.rgb[i + 1] = 27, s.rgb[i + 2] = 32;
    Say(s, title, 20, 36, 34, 1.0f);
    for (int ground = 0; ground < 2; ++ground)
        Ground(s, 0, 70 + ground * block, w, block - (ground ? 0 : 6), ground == 0);
    for (int i = 0; i < count; ++i) {
        const Art art = Card(cardkeys::Family::kFrame, l[i].act, l[i].words, paint);
        float t[4];
        Moments(art.key, t);
        const bool move = art.key.how == How::kMove && art.key.part != Part::kHead;
        const ga::Picture p = Moment(art, art.key.part == Part::kHead ? (art.side ? 0.95f : 0.95f) : move ? t[0] : t[2], seen);
        for (int ground = 0; ground < 2; ++ground)
            Lay(s, p, gap + (i % across) * (c.w + gap), 70 + ground * block + gap + (i / across) * (c.h + gap));
    }
    dimaview::WritePng(folder + "\\" + name + ".png", s.w, s.h, s.rgb);
    std::printf("%s.png %d x %d\n", name, s.w, s.h);
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::printf("cardsheet FOLDER [family | tank | jet | one FAMILY ACT [N]]\n");
        return 1;
    }
    const std::string folder = argv[1], what = argc > 2 ? argv[2] : "";
    if (what == "one" && argc > 4) {
        const cardkeys::Family f = static_cast<cardkeys::Family>(std::atoi(argv[3]));
        const int a = std::atoi(argv[4]), n = argc > 5 ? std::atoi(argv[5]) : 12;
        const float seen = 1.3f;
        const Art art = Card(f, static_cast<Act>(a), cardkeys::Sample(static_cast<Act>(a)), 2.0f);
        const ga::Frame c = Canvas(seen);
        Sheet s(4 * c.w, ((n + 3) / 4) * c.h);
        for (int i = 0; i < n; ++i)
            Lay(s, Moment(art, Period(art.key) * i / n, seen), (i % 4) * c.w, (i / 4) * c.h);
        dimaview::WritePng(folder + "\\one.png", s.w, s.h, s.rgb);
        return 0;
    }
    for (int f = 0; f < cardkeys::kFamilies; ++f)
        if (what.empty() || what == kFiles[f])
            Family_(folder, static_cast<cardkeys::Family>(f));
    static const Lesson kTank[] = {{Act::kLeftStickMove, "DRIVE"}, {Act::kRightStickMove, "TURN THE TURRET"}, {Act::kRightTrigger, "FIRE"}, {Act::kLeftTrigger, "ZOOM"},
        {Act::kRightStickClick, "THERMAL VIEW"}, {Act::kButtonA, "CHANGE GUN"}, {Act::kLeftStickClick, "BOOST"}, {Act::kBothGrips, "HOLD THE ROOF GUN"},
        {Act::kSitBack, cardkeys::Sample(Act::kSitBack)}, {Act::kSitIn, cardkeys::Sample(Act::kSitIn)}};
    static constexpr Lesson kJet[] = {{Act::kButtonY, "CLOSE CANOPY"}, {Act::kTurnHead, "LOOK LEFT"}, {Act::kTurnHead, "LOOK RIGHT"}, {Act::kButtonY, "HELMET ON"},
        {Act::kLeftStickFlickLeft, "GUN"}, {Act::kLeftStickFlickRight, "MISSILE"}, {Act::kRightTrigger, "FIRE"}, {Act::kLeftTrigger, "FLARES"},
        {Act::kThumbUp, "TAKE OFF"}, {Act::kLeftStickFlickDown, "BOMBS"}, {Act::kRightStickMove, "AIM THE CAMERA"}, {Act::kLeftTrigger, "ZOOM"}};
    if (what.empty() || what == "tank")
        Seen(folder, "sheet_tank", "The tank, on a Steam Frame: over a bright desert and in the dark", kTank, static_cast<int>(std::size(kTank)));
    if (what.empty() || what == "jet")
        Seen(folder, "sheet_jet", "The jet and its pod, on a Steam Frame: over a bright desert and in the dark", kJet, static_cast<int>(std::size(kJet)));
    return 0;
}
