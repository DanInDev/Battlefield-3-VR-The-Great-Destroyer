// The laser in the game's menus and the VR SETTINGS panel beside them, without the game or a headset: src/menulaser.h, menumap.h, vrpanel.h, vrkeep.h,
// snapturn.h and vignette.h as src/vrmenu.cpp runs them, and what src/vrpaint.cpp and src/quaddraw.cpp paint and draw, on Windows' own software device.
//   vrmenutest                                 the checks
//   vrmenutest pictures FOLDER [menu.png]      the panel, and both eyes' view of it beside the game's pause menu (menu.png: the 1280x720 of its interface)

#include <windows.h>
#include <d3d11.h>
#include <objidl.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <random>
#include <string>
#include <vector>

namespace Gdiplus {
using std::max;
using std::min;
}
#include <gdiplus.h>

#include "../src/menulaser.h"
#include "../src/inputrules.h"
#include "../src/menumap.h"
#include "../src/mountgun.h"
#include "../src/quaddraw.h"
#include "../src/snapturn.h"
#include "../src/vignette.h"
#include "../src/resolution.h"
#include "../src/vrkeep.h"
#include "../src/vrpaint.h"
#include "../src/vrpanel.h"

#pragma comment(lib, "gdiplus.lib")

namespace {

using namespace menulaser;
int g_checks = 0, g_failed = 0;
void Check(bool ok, const char* what, const char* detail = "") {
    ++g_checks;
    if (!ok) {
        ++g_failed;
        std::printf("FAILED: %s %s\n", what, detail);
    }
}
#define CHECK(ok, ...)                                 \
    do {                                               \
        char text_[300];                               \
        std::snprintf(text_, sizeof(text_), __VA_ARGS__); \
        Check(ok, text_);                              \
    } while (0)

Turn About(const Vec& axis, float degrees) {
    const Vec a = Unit(axis);
    const float s = std::sin(0.5f * degrees * kDeg);
    return {a.x * s, a.y * s, a.z * s, std::cos(0.5f * degrees * kDeg)};
}
Turn Times(const Turn& a, const Turn& b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
            a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}

constexpr float kMenuShape = static_cast<float>(menumap::kShownWidth) / menumap::kShownHeight, kPanelShape = vrpanel::kWidth / vrpanel::kHeightAll;
constexpr float kRightAt = 0.5f + 0.5f * menumap::kUiWidth / menumap::kShownWidth;

// A player at a menu: 72 frames a second, both hands, the pause menu open.
struct Room {
    Vec eyes{0.1f, 1.2f, -0.2f};
    Turn head = About({0, 1, 0}, 20.0f);
    Sheet game, panel;
    menulaser::State s;
    In in;
    Out o;
    bool menu = true, gameShown = true, panelShown = true;
    Vec hand[2] = {{-0.1f, 0.9f, -0.45f}, {0.35f, 0.9f, -0.45f}}, to[2];
    float pull[2] = {};
    bool there[2] = {true, true};
    bool stick = false;
    int clicks = 0, buttonFrames = 0, presses = 0, lets = 0, missed = 0;
    float clickU = 0, clickV = 0, pointU = -1, pointV = -1, panelU = 0, panelV = 0;
    bool was = false;
    float buttonU = -1, buttonV = -1;
    Room() {
        game = PlaceMenu(eyes, head, kMenuShape);
        panel = PlacePanel(game, kMenuAway, kRightAt, kPanelShape);
        to[0] = to[1] = game.at;
    }
    void Frame(const Vec* shake = nullptr) {
        in.ms += 1000.0 / 72.0, in.dt = 1.0f / 72.0f, in.menu = menu, in.stick = stick;
        in.game = gameShown ? &game : nullptr, in.panel = panelShown ? &panel : nullptr;
        for (int i = 0; i < 2; ++i) {
            Vec way = Unit(to[i] - hand[i]);
            if (shake)
                way = Unit(way + shake[i]);
            in.hand[i] = {there[i], hand[i], way, pull[i]};
        }
        o = Step(s, in);
        if (o.move)
            pointU = o.moveU, pointV = o.moveV;
        if (o.button && !was)
            ++clicks, clickU = pointU, clickV = pointV;
        if (o.button)
            ++buttonFrames;
        was = o.button;
        if (o.press)
            ++presses, panelU = o.panelU, panelV = o.panelV;
        lets += o.let;
        missed += o.missed;
    }
    void Run(double seconds) {
        for (int i = 0; i < static_cast<int>(seconds * 72.0); ++i)
            Frame();
    }
    void Pull(int h, double held = 0.15) {
        for (const float v : {0.05f, 0.3f, 0.7f})
            pull[h] = v, Frame();
        pull[h] = 1.0f;
        Run(held);
        for (const float v : {0.5f, 0.2f, 0.0f})
            pull[h] = v, Frame();
        Run(0.2);
    }
};

// The game's own pointer (what a row is lit by) of a click on the menu, in its interface's pixels.
void InterfaceAt(float u, float v, float& x, float& y) {
    const menumap::Rect part = menumap::Shown(4800, 2400), ui = menumap::Interface(4800, 2400);
    menumap::ToPicture(part, u, v, x, y);
    x -= ui.x, y -= ui.y;
}

void Mapping() {
    // The pause menu's own numbers (2026-12-16): 1855 to 2940 across and 869 to 1303 down of 4800 x 2400.
    const menumap::Rect shown = menumap::Shown(4800, 2400), ui = menumap::Interface(4800, 2400);
    CHECK(ui == (menumap::Rect{1760, 840, 1280, 720}), "the interface in 4800x2400 at %d %d", ui.x, ui.y);
    CHECK(shown.x < 1855 && shown.y < 869 && shown.x + shown.width > 2940 && shown.y + shown.height > 1303, "the pause menu's pieces are all in what is shown");
    struct Size {
        int w, h, winW, winH;
    };
    for (const Size s : {Size{4800, 2400, 1920, 960}, Size{4320, 2160, 1920, 1080}, Size{2400, 2400, 1080, 1080}, Size{2160, 2160, 2160, 2160}, Size{1280, 720, 1280, 720},
                         Size{7200, 3600, 2560, 1440}, Size{1000, 1000, 1920, 1080}}) {
        const menumap::Rect whole{0, 0, s.w, s.h}, part = menumap::Shown(s.w, s.h), i = menumap::Interface(s.w, s.h);
        for (const menumap::Rect& p : {whole, part}) {
            float worst = 0.0f;
            for (float u = 0.02f; u < 1.0f; u += 0.07f)
                for (float v = 0.02f; v < 1.0f; v += 0.07f) {
                    float x, y;
                    menumap::ToPicture(p, u, v, x, y);
                    // On to the monitor's window as it shows that piece, and back as window.cpp tells the game.
                    const int wx = menumap::ToWindow(x, p.x, p.width, s.winW), wy = menumap::ToWindow(y, p.y, p.height, s.winH);
                    const int gx = p.x + MulDiv(wx, p.width, s.winW), gy = p.y + MulDiv(wy, p.height, s.winH);
                    worst = std::max({worst, std::fabs(gx - x), std::fabs(gy - y)});
                }
            const float dot = std::max(static_cast<float>(p.width) / s.winW, static_cast<float>(p.height) / s.winH);
            CHECK(worst <= dot + 1.01f, "%dx%d in a window of %dx%d, piece %d wide: the pointer %.1f pixels off (a dot of the window is %.1f)", s.w, s.h, s.winW, s.winH, p.width,
                  worst, dot);
            CHECK(worst < 18.0f || s.h > 3000, "... less than half a row");
        }
        CHECK(i.x + i.width / 2 == s.w / 2 && i.y + i.height / 2 == s.h / 2 && i.width <= s.w && i.height <= s.h, "%dx%d: the interface in the middle", s.w, s.h);
    }
    // The six rows of the pause menu, 36 pixels each.
    for (int r = 0; r < 6; ++r)
        CHECK(menumap::RowAt(ui, ui.x + 260.0f, ui.y + 97.0f + 36.0f * r + 18.0f) == r, "row %d", r);
    CHECK(menumap::RowAt(ui, ui.x + 700.0f, ui.y + 115.0f) == -1 && menumap::RowAt(ui, ui.x + 260.0f, ui.y + 50.0f) == -1, "no row beside the list or over it");
    // The flat screen: 2400 x 2400 on 3.2 m at 2.5 m, the laser on the middle of a row.
    const Sheet screen{{}, {0, 0, -2.5f}, 3.2f, 3.2f};
    const float x = 560 + 260.0f, y = 840 + 97.0f + 36.0f * 2 + 18.0f;
    const Vec at = screen.Point(x / 2400, y / 2400);
    const Hit h = Cast({0.2f, -0.3f, -0.4f}, Unit(at - Vec{0.2f, -0.3f, -0.4f}), screen);
    float px, py;
    menumap::ToPicture({0, 0, 2400, 2400}, h.u, h.v, px, py);
    CHECK(h.on && std::fabs(px - x) < 0.1f && std::fabs(py - y) < 0.1f, "the flat screen's row 3 at %.1f %.1f", px, py);
    CHECK(menumap::RowAt(menumap::Interface(2400, 2400), px, py) == 2, "the flat screen's row 3 found");
    // Beside the pointer's shape: a half of a row at the menu 1.6 m away in degrees, for the hand.
    const Room r;
    const float row = 36.0f / menumap::kShownWidth * r.game.width / kMenuAway / kDeg;
    CHECK(row > 1.2f, "a row of the menu is %.2f degrees tall", row);
}

void Places() {
    const float yaws[] = {0, 90, -170, 33}, pitches[] = {0, 40, -60, 10};
    for (int i = 0; i < 4; ++i) {
        const Vec eyes{0.3f * i, 1.1f + 0.2f * i, -0.2f * i};
        const Turn head = Times(Times(About({0, 1, 0}, yaws[i]), About({1, 0, 0}, pitches[i])), About({0, 0, 1}, 25.0f));
        const Sheet game = PlaceMenu(eyes, head, kMenuShape), panel = PlacePanel(game, kMenuAway, kRightAt, kPanelShape);
        CHECK(std::fabs(Length(game.at - eyes) - 1.6f) < 1e-3f && std::fabs(Length(panel.at - eyes) - 1.6f) < 1e-3f, "both 1.6 m away (%.3f, %.3f)", Length(game.at - eyes),
              Length(panel.at - eyes));
        for (const Sheet& s : {game, panel}) {
            const Vec n = Rotate(s.turn, {0, 0, 1}), right = Rotate(s.turn, {1, 0, 0});
            CHECK(Between(n, eyes - s.at) < 0.01f, "turned to the eyes (%.2f degrees off)", Between(n, eyes - s.at) / kDeg);
            CHECK(std::fabs(right.y) < 1e-3f || &s == &panel || std::fabs(right.y) < 0.2f, "level");
        }
        const Vec look = Rotate(head, {0, 0, -1});
        const float across = std::remainder(std::atan2(-look.x, -look.z) - std::atan2(-(game.at - eyes).x, -(game.at - eyes).z), 6.2831853f);
        CHECK(std::fabs(across) < 0.01f, "straight ahead (%.2f degrees off)", across / kDeg);
        // All the game's words inside 60 degrees (its interface's sides).
        const float words = 2.0f * std::atan((kRightAt - 0.5f) * game.width / kMenuAway) / kDeg;
        CHECK(words < 60.0f && words > 35.0f, "the menu's words %.1f degrees across", words);
        const float wide = Between(panel.Point(0, 0.5f) - eyes, panel.Point(1, 0.5f) - eyes) / kDeg;
        CHECK(std::fabs(wide - kPanelWide) < 0.1f, "the panel %.1f degrees across", wide);
        // The two together: the game's words begin as far left of straight ahead as the panel ends right of it, and both are inside what a Quest 2 shows.
        const Sheet pairGame = PlaceMenu(eyes, head, kMenuShape, kPairLeft), pairPanel = PlacePanel(pairGame, kMenuAway, kRightAt, kPanelShape);
        const auto side = [&](const Vec& p) {
            return std::remainder(std::atan2(-(p - eyes).x, -(p - eyes).z) - std::atan2(-(game.at - eyes).x, -(game.at - eyes).z), 6.2831853f) / kDeg;
        };
        const float from = side(pairGame.Point(kWordsFrom, 0.5f)), to = side(pairPanel.Point(1.0f, 0.5f));
        const bool tilted = std::fabs(Rotate(head, {0, 0, -1}).y) > 0.2f;  // (looked up or down as it opened: a little wider to the sides)
        CHECK(std::fabs(from + to) < (tilted ? 6.0f : 1.0f) && from < (tilted ? 50.0f : 44.0f) && to > (tilted ? -50.0f : -44.0f),
              "the two from %.1f degrees left to %.1f right", from, -to);
        // ... and their letters alike: the pause menu's capitals (22 of the 1408 units its sheet is wide, measured in the game's picture of 2026-12-22 03:45) and the panel's.
        const float words1 = 22.0f / menumap::kShownWidth * game.width / kMenuAway / kDeg, words2 = 0.70f * vrpanel::kLetter / vrpanel::kWidth * panel.width / kMenuAway / kDeg;
        CHECK(words1 / words2 > 0.8f && words1 / words2 < 1.25f, "the letters %.2f and %.2f degrees tall", words1, words2);
        const float letter = 0.70f * vrpanel::kLetter / vrpanel::kWidth * panel.width / kMenuAway / kDeg;
        CHECK(letter >= 1.0f, "the panel's capitals %.2f degrees tall", letter);
        // From anywhere he may lean to, no part of the panel over any part of the game's interface: seen from there, the menu's right edge stays left of the panel.
        // (In centimetres on the menu's plane: the gap is in degrees, so it is less of the sheet's width the wider the sheet is. 3.0 are the 0.02 of a sheet 50
        // degrees across that it was held to.)
        float least = 1e9f;
        const Vec r = Rotate(game.turn, {1, 0, 0}), b = Rotate(game.turn, {0, 0, 1});
        for (float dx = -0.5f; dx <= 0.51f; dx += 0.1f)
            for (float dy = -0.3f; dy <= 0.31f; dy += 0.15f)
                for (float dz = -0.4f; dz <= 0.41f; dz += 0.1f) {
                    const Vec from = eyes + r * dx + Vec{0, dy, 0} + b * dz;
                    for (float v = 0.0f; v <= 1.0f; v += 0.1f)
                        for (float u = 0.0f; u <= 1.0f; u += 0.1f) {
                            const Vec p = panel.Point(u, v);
                            const Hit h = Cast(from, p - from, game);  // where on the menu's plane it is seen
                            if (h.away > 0.0f)
                                least = std::min(least, (h.u - kRightAt) * game.width);
                        }
                }
        CHECK(least > 0.0298f, "leaning anywhere, the panel stays %.2f cm right of the menu", least * 100.0f);
    }
}

// The panel beside the flat screen: right of all of it, artwork and all, from anywhere he may lean to.
void FlatPlaces() {
    const Sheet screen{{}, {0, 0, -2.5f}, 3.2f, 3.2f}, panel = PlacePanel(screen, 2.5f, 1.0f, kPanelShape);
    float least = 1e9f;
    for (float dx = -0.5f; dx <= 0.51f; dx += 0.1f)
        for (float dy = -0.3f; dy <= 0.31f; dy += 0.15f)
            for (float dz = -0.4f; dz <= 0.41f; dz += 0.1f)
                for (float v = 0.0f; v <= 1.0f; v += 0.1f)
                    for (float u = 0.0f; u <= 1.0f; u += 0.1f) {
                        const Vec from{dx, dy, dz};
                        const Hit h = Cast(from, panel.Point(u, v) - from, screen);
                        if (h.away > 0.0f)
                            least = std::min(least, h.u - 1.0f);
                    }
    CHECK(least > 0.02f, "the flat screen: the panel stays %.3f of its width right of it", least);
    const float from = std::atan2(panel.Point(0, 0.5f).x, -panel.Point(0, 0.5f).z) / kDeg, to = std::atan2(panel.Point(1, 0.5f).x, -panel.Point(1, 0.5f).z) / kDeg;
    CHECK(from > 32.6f + 2.5f && to < 75.0f, "the flat screen ends at 32.6 degrees, the panel is at %.1f to %.1f", from, to);
}

void Rows() {
    // Every row of the game's list, from both hands and near its edges, the hand held still.
    for (int hand = 0; hand < 2; ++hand)
        for (int row = 0; row < 6; ++row)
            for (const float at : {4.0f, 18.0f, 32.0f}) {
                Room r;
                const float u = (64 + 260.0f) / menumap::kShownWidth, v = (36 + 97.0f + 36.0f * row + at) / menumap::kShownHeight;
                r.to[0] = r.to[1] = r.game.Point(u, v);
                r.Run(0.4);
                if (hand == 0) {
                    r.Pull(0);  // (it takes the line over, and clicks nothing)
                    CHECK(r.clicks == 0 && r.o.hand == 0, "the left trigger's first pull takes the line over");
                }
                r.Pull(hand);
                float x, y;
                InterfaceAt(r.clickU, r.clickV, x, y);
                CHECK(r.clicks == 1 && menumap::RowAt({0, 0, 1280, 720}, x, y) == row, "hand %d row %d at %.0f: %d clicks at %.0f %.0f", hand, row, at, r.clicks, x, y);
            }
    // A hand that shakes 0.3 degrees at 9 Hz and more, and dips as the finger pulls: the middle third of a row is hit every time.
    std::mt19937 random(5);
    std::uniform_real_distribution<float> any(0.0f, 1.0f);
    int hits = 0;
    float worst = 0.0f;
    constexpr int kTries = 400;
    for (int i = 0; i < kTries; ++i) {
        Room r;
        const int row = i % 6;
        const float phase = any(random) * 6.28f, hz = 8.0f + 4.0f * any(random), v = (36 + 97.0f + 36.0f * row + 12.0f + 12.0f * any(random)) / menumap::kShownHeight;
        r.to[1] = r.game.Point((64 + 260.0f) / menumap::kShownWidth, v);
        for (int f = 0; f < 90; ++f) {
            const float t = f / 72.0f, a = 0.3f * kDeg;
            Vec shake[2]{};
            shake[1] = {a * std::sin(6.283f * hz * t + phase) + 0.1f * kDeg * (any(random) - 0.5f), a * std::sin(6.283f * hz * 1.17f * t) + 0.1f * kDeg * (any(random) - 0.5f), 0};
            const float pull = f < 60 ? 0.0f : std::min(1.0f, (f - 59) * 0.14f);
            shake[1].y -= pull * 0.9f * kDeg;  // (the pull tips the hand down)
            r.pull[1] = pull;
            r.Frame(shake);
            if (f > 40 && f < 59) {
                const Hit h = Cast(r.hand[1], r.to[1] - r.hand[1], r.game);
                worst = std::max(worst, std::fabs(r.o.v - h.v) * r.game.height / kMenuAway / kDeg);
            }
        }
        r.pull[1] = 0;
        r.Run(0.2);
        float x, y;
        InterfaceAt(r.clickU, r.clickV, x, y);
        hits += r.clicks == 1 && menumap::RowAt({0, 0, 1280, 720}, x, y) == row;
    }
    CHECK(hits == kTries, "a shaking hand: %d of %d rows", hits, kTries);
    CHECK(worst < 0.15f, "a shake of 0.3 degrees leaves %.2f on the line", worst);
    // ... and it isn't slow: a swing of 20 degrees is followed to within half a degree 0.12 s after it ends.
    Room q;
    q.to[1] = q.game.Point(0.1f, 0.5f);
    q.Run(0.5);
    for (int i = 0; i < 14; ++i)
        q.to[1] = q.game.Point(0.1f + 0.8f * (i + 1) / 14.0f, 0.5f), q.Frame();
    q.Run(0.125);
    const float off = Between(q.o.way, q.to[1] - q.hand[1]) / kDeg;
    CHECK(off < 0.5f, "a quick swing: %.2f degrees behind 0.12 s after it", off);
}

void Clicks() {
    {  // the game carries a pointer left alone up a row and more a frame (the sitting of 2026-12-22): a still hand keeps its row, and a click goes down and up on it
        Room r;
        r.to[1] = r.game.Point(0.3f, 0.4f);
        r.Run(0.5);
        int frames = 0, right = 0, ups = 0, downs = 0;
        bool was = false;
        const auto frame = [&] {
            r.pointV -= 0.06f;
            r.Frame();
            ++frames, right += std::fabs(r.pointU - 0.3f) < 0.002f && std::fabs(r.pointV - 0.4f) < 0.002f;
            ups += was && !r.o.button, downs += r.o.button && !was;
            was = r.o.button;
        };
        for (int i = 0; i < 72; ++i)
            frame();
        CHECK(right == frames, "a still hand: the pointer on its row %d of %d frames", right, frames);
        // The pull dips the hand by a degree, and it stays so: the button's way down, its way up and all between are where the finger began to pull.
        r.pull[1] = 0.3f, frame();
        r.to[1] = r.game.Point(0.3f, 0.424f);
        r.pull[1] = 1.0f;
        for (int i = 0; i < 9; ++i)
            frame();
        r.pull[1] = 0.0f;
        for (int i = 0; i < 40 && !ups; ++i)
            frame();
        CHECK(downs == 1 && ups == 1 && right == frames, "a click: the pointer where the finger began to pull %d of %d frames, down %d, up %d", right, frames, downs, ups);
    }
    {  // the pointer is there before the button goes down, and stays put under it
        Room r;
        r.to[1] = r.game.Point(0.3f, 0.4f);
        r.Run(0.5);
        CHECK(std::fabs(r.pointU - 0.3f) < 0.002f && std::fabs(r.pointV - 0.4f) < 0.002f, "the pointer with the line: %.3f %.3f", r.pointU, r.pointV);
        r.pull[1] = 1.0f;
        r.Frame();
        CHECK(!r.o.button && r.o.move && r.o.clicked, "the pointer first");
        double wait = r.in.ms;
        while (!r.o.button && r.in.ms - wait < 500)
            r.Frame();
        CHECK(r.o.button && r.in.ms - wait >= kFirstMs - 1 && r.in.ms - wait < 60, "the button %.0f ms after it", r.in.ms - wait);
        r.to[1] = r.game.Point(0.305f, 0.41f);
        const float u = r.pointU;
        r.Run(0.3);
        CHECK(r.o.button && r.pointU == u, "a held trigger's small wander moves nothing");
        r.to[1] = r.game.Point(0.6f, 0.4f);
        r.Run(0.4);
        CHECK(r.o.button && std::fabs(r.pointU - 0.6f) < 0.01f, "a drag goes with the line (%.3f)", r.pointU);
        r.pull[1] = 0.0f;
        r.Frame();
        CHECK(!r.o.button && r.clicks == 1, "let go");
    }
    {  // a quick pull still holds the button long enough for the game to see it
        Room r;
        r.Run(0.5);
        r.pull[1] = 1.0f, r.Frame();
        r.pull[1] = 0.0f, r.Run(0.4);
        CHECK(r.clicks == 1 && r.buttonFrames >= 6 && r.buttonFrames <= 9, "a flick of the finger: %d clicks, %d frames down", r.clicks, r.buttonFrames);
    }
    {  // begun outside: nothing, and nothing as it comes onto the menu held
        Room r;
        r.to[1] = r.game.Point(-0.3f, 0.5f);
        r.Run(0.5);
        CHECK(r.o.line && r.o.on == On::kNothing, "the line there, on nothing");
        r.pull[1] = 1.0f;
        r.Run(0.2);
        r.to[1] = r.game.Point(0.3f, 0.5f);
        r.Run(0.5);
        CHECK(r.clicks == 0 && r.presses == 0 && r.missed == 1, "a pull begun outside clicks nothing (%d, %d, missed %d)", r.clicks, r.presses, r.missed);
        r.to[1] = r.panel.Point(0.5f, 0.5f);
        r.Run(0.5);
        CHECK(r.presses == 0, "nor on the panel");
        r.pull[1] = 0.0f;
        r.Run(0.1);
        r.to[1] = r.game.Point(0.3f, 0.5f);
        r.Run(0.4);
        r.Pull(1);
        CHECK(r.clicks == 1, "let go and pulled again: a click");
    }
    {  // begun on the menu, dragged off its edge: along the edge
        Room r;
        r.to[1] = r.game.Point(0.9f, 0.5f);
        r.Run(0.5);
        r.pull[1] = 1.0f;
        r.Run(0.1);
        r.to[1] = r.game.Point(1.3f, 0.5f);
        r.Run(0.5);
        CHECK(r.o.button && r.pointU == 1.0f && r.presses == 0, "dragged off the menu onto the panel: still the menu's (%.2f)", r.pointU);
    }
    {  // held from play as the menu opens
        Room r;
        r.menu = false;
        r.pull[1] = 1.0f;
        r.Run(0.5);
        CHECK(!Owns(r.s, 1), "in play the trigger is play's");
        r.menu = true;
        r.Run(1.0);
        CHECK(r.clicks == 0 && r.presses == 0 && Owns(r.s, 1), "a trigger held from before the menu clicks nothing");
        r.pull[1] = 0.0f;
        r.Run(0.1);
        r.Pull(1);
        CHECK(r.clicks == 1, "let go and pulled: a click");
    }
    {  // pulled the very moment it opens
        Room r;
        r.menu = false;
        r.Run(0.5);
        r.menu = true;
        r.Frame();
        r.Pull(1, 0.05);
        CHECK(r.clicks == 0, "a pull as the menu comes up clicks nothing");
    }
    {  // RETURN TO GAME: the menu goes on the button's way down, or on its way up
        for (const bool down : {true, false}) {
            Room r;
            r.Run(0.5);
            r.pull[1] = 1.0f;
            while (!r.o.button)
                r.Frame();
            if (!down) {
                r.pull[1] = 0.0f;
                while (r.o.button)
                    r.Frame();
            }
            r.menu = false;
            r.Frame();
            CHECK(!r.o.button && !r.o.line && r.s.guard[1] == down, "gone: no button, no line");
            r.Run(1.0);
            CHECK(Owns(r.s, 1) == down, "the trigger still held isn't play's a second on");
            r.pull[1] = 0.0f;
            r.Run(0.05);
            CHECK(!Owns(r.s, 1) && !OwnsAny(r.s), "let go: play's again");
        }
    }
    {  // a finger resting on the trigger after RETURN TO GAME: play has it again as the fire button would be let go of, not only once it's off it
        Room r;
        r.Run(0.5);
        r.Pull(1, 0.05);
        r.pull[1] = 1.0f, r.Run(0.1);
        r.menu = false, r.Frame();
        CHECK(Owns(r.s, 1), "held: not play's");
        r.pull[1] = 0.45f, r.Run(0.1);
        CHECK(Owns(r.s, 1), "at 0.45 still down for the fire button: not play's");
        r.pull[1] = 0.3f, r.Run(0.1);
        CHECK(!Owns(r.s, 1), "eased back to 0.3 and rested there: play's");
        r.pull[1] = 1.0f, r.Run(0.1);
        CHECK(!Owns(r.s, 1), "pulled from there: it fires");
        r.pull[1] = 0.3f, r.menu = true, r.Run(0.5), r.menu = false, r.Frame();
        CHECK(!Owns(r.s, 1), "resting as the menu closes: play's at once");
    }
    {  // in play: no line, ever
        Room r;
        r.menu = false;
        bool any = false;
        for (int i = 0; i < 500; ++i) {
            r.pull[i % 2] = (i / 20) % 2 ? 1.0f : 0.0f;
            r.Frame();
            any |= r.o.line || r.o.button || r.o.move || r.o.press || OwnsAny(r.s);
        }
        CHECK(!any, "in play no line, no click, nothing held off");
    }
    {  // the stick and the laser side by side
        Room r;
        r.to[1] = r.game.Point(0.3f, 0.4f);
        r.Run(0.5);
        r.stick = true, r.Frame(), r.stick = false;
        r.pointU = -1;
        r.to[1] = r.game.Point(0.305f, 0.405f);
        r.Run(0.5);
        CHECK(r.pointU == -1 && r.o.resting, "the stick used last: the pointer rests");
        r.to[1] = r.game.Point(0.36f, 0.45f);
        r.Run(0.5);
        CHECK(!r.o.resting && std::fabs(r.pointU - 0.36f) < 0.003f, "the hand moved: the line has it again");
        r.stick = true, r.Frame(), r.stick = false;
        const double from = r.in.ms;
        r.pull[1] = 1.0f;
        while (!r.o.button && r.in.ms - from < 500)
            r.Frame();
        CHECK(r.clicks == 1 && r.in.ms - from >= kWakeMs - 1, "a pull wakes it: the click where the line is, %.0f ms after the pointer", r.in.ms - from);
    }
    {  // hands lost
        Room r;
        r.Run(0.5);
        r.pull[1] = 1.0f;
        r.Run(0.1);
        r.there[1] = false;
        r.Run(0.3);
        CHECK(!r.o.button && r.o.line && r.o.hand == 0, "the right hand lost: the button let go, the line the left's");
        r.there[0] = false;
        r.Run(0.1);
        CHECK(!r.o.line && !r.o.button, "both lost: no line");
        r.there[1] = true, r.pull[1] = 0;
        r.Run(0.3);
        r.Pull(1);
        CHECK(r.o.hand == 1 && r.clicks == 2, "back: it points and clicks (%d)", r.clicks);
        Room n;
        n.in.hand[1].way = {NAN, 0, 0};
        n.to[1] = {NAN, NAN, NAN};
        n.Run(0.2);
        CHECK(!n.o.move || (n.o.moveU >= 0.0f && n.o.moveU <= 1.0f && n.o.moveV >= 0.0f && n.o.moveV <= 1.0f), "a place that is no number never puts the pointer at one: %.3f %.3f",
              n.o.moveU, n.o.moveV);
        for (const bool place : {true, false}) {  // (both hands' handed over as they are: the room's own get a way from Unit whatever they point at)
            Room lost;
            lost.Run(0.3);
            In bad = lost.in;
            bad.ms = lost.in.ms += 1000.0 / 72.0;
            for (menulaser::Hand& hand : bad.hand)
                (place ? hand.from : hand.way) = {NAN, NAN, NAN};
            const Out o = menulaser::Step(lost.s, bad);
            CHECK(!o.move && !o.line && !o.button, "a %s that is no number is a hand that isn't there", place ? "place" : "way");
            lost.Run(0.1);
            CHECK(lost.o.move && lost.o.on == On::kGame && std::isfinite(lost.o.from.x), "... and nothing of it is left in the next that is one");
        }
    }
    {  // a left-hander's starts in the left
        Room r;
        r.in.leftFirst = true;
        r.Run(0.3);
        CHECK(r.o.hand == 0, "a left-hander's");
        r.Pull(0);
        CHECK(r.clicks == 1, "its first pull clicks");
        r.menu = false, r.Run(0.2), r.in.leftFirst = false, r.menu = true, r.Run(0.3);
        CHECK(r.o.hand == 0, "the next menu's: the hand last used");
        r.Pull(1), r.Pull(1);
        CHECK(r.o.hand == 1 && r.clicks == 2, "the right one's trigger: the right one's (%d)", r.clicks);
        r.menu = false, r.Run(0.2), r.in.leftFirst = true, r.menu = true, r.Run(0.3);
        CHECK(r.o.hand == 0, "his gun in the left hand again: the left's, whatever the last menu had");
    }
    {  // given up on only over frames somebody got
        Standing w;
        double ms = 0.0;
        int gave = 0;
        const auto run = [&](double seconds, bool shown, bool there) {
            for (double to = ms + 1000.0 * seconds; ms < to; ms += 1000.0 / 72.0)
                gave += Stand(w, ms, shown, there);
        };
        run(60.0, false, false);
        CHECK(!gave && !w.gaveUp, "a minute with the headset on the desk: not given up on");
        run(0.6, true, false);
        CHECK(!gave, "0.6 s of frames got: not yet");
        run(0.2, true, false);
        CHECK(gave == 1 && w.gaveUp, "0.8 s: given up on, once");
        run(1.0, true, false), run(0.5, false, false);
        CHECK(gave == 1 && !w.gaveUp, "the headset off a moment: afresh");
        ms += 5000.0;
        run(0.5, true, false), run(5.0, true, true);
        CHECK(gave == 1 && !w.gaveUp, "a stall of 5 s is one frame; there: never");
    }
    {  // the grips, through a menu
        Grips g;
        bool was = false;
        const auto at = [&](bool menu, float now) {
            const float v = KeepGrip(g, 1, menu, was, now);
            was = menu;
            return v;
        };
        CHECK(at(false, 0.9f) == 0.9f && at(false, 0.1f) == 0.1f && at(false, 1.0f) == 1.0f, "in play as read");
        CHECK(at(true, 1.0f) == 1.0f && at(true, 0.0f) == 1.0f && at(true, 0.0f) == 1.0f, "held as the menu came, held through it");
        CHECK(at(false, 0.0f) == 1.0f && at(false, 0.3f) == 1.0f && at(false, 0.5f) == 1.0f, "after it held on with the hand open");
        CHECK(at(false, 0.8f) == 0.8f && at(false, 0.1f) == 0.1f, "squeezed again: the hand's own, and let go");
        CHECK(at(true, 0.0f) == 0.0f && at(true, 1.0f) == 0.0f && at(false, 1.0f) == 0.0f, "squeezed in the menu: takes nothing, nor after it");
        CHECK(at(false, 0.2f) == 0.2f && at(false, 1.0f) == 1.0f, "let go and squeezed: takes");
        CHECK(at(true, 1.0f) == 1.0f && at(false, 0.0f) == 1.0f && at(true, 0.0f) == 1.0f && at(false, 0.0f) == 1.0f, "a second menu straight after: still held");
    }
}

void Panel() {
    using namespace vrpanel;
    const Values files;  // as bf3vr.ini has them
    Choices c;
    vrpanel::State s;
    // Every row whole on the panel, none over another, everything on it inside it.
    for (int r = 0; r < kRows; ++r) {
        const Box b = RowBox(r);
        CHECK(b.left >= 0 && b.right <= kWidth && b.top >= kHead - 1 && b.bottom <= kHeightAll && (r == 0 || b.top >= RowBox(r - 1).bottom - 0.01f), "row %d's box", r);
        const char* const* words;
        for (int i = 0, n = Options(r, &words); i < n; ++i) {
            const Box o = OptionBox(r, i);
            // (Beside the row's name; TANK CONTROLS' two on a line of their own under it.)
            const bool clear = r == kHud || (r == kTank ? o.left >= b.left && o.top > b.top + kTankHelp : o.left > kSide + std::strlen(Name(r)) * 29.0f);
            CHECK(o.right <= kWidth - 8 + 1 && clear && (i == 0 || o.left >= OptionBox(r, i - 1).right - 0.01f) && (r == kHud || (o.top >= b.top && o.bottom <= b.bottom)),
                  "row %d's choice %d at %.0f", r, i, o.left);
        }
        const float tall = std::atan(kRowTall / kWidth * 2.0f * std::tan(0.5f * menulaser::kPanelWide * kDeg)) / kDeg;
        CHECK(tall > 2.8f, "a row of the panel is %.1f degrees tall", tall);
    }
    const auto press = [&](int row, float x) {
        const Change ch = vrpanel::Press(s, x, RowBox(row).Middle(), Now(c, files), c.Any());
        Apply(c, ch);
        return ch;
    };
    const auto middle = [](const Box& b) { return 0.5f * (b.left + b.right); };
    CHECK(!c.Any() && Now(c, files).turnSpeed == 266.0f && Now(c, files).turn == 0.0f && Now(c, files).vignette == 0.0f && Now(c, files).hud == 0.0f &&
              Now(c, files).height == 0.0f && Now(c, files).vibration == 1.0f, "nothing chosen: today's values");
    CHECK(press(kTurn, middle(OptionBox(kTurn, 1))).value == 1.0f && Now(c, files).turn == 1.0f, "SNAP 30");
    CHECK(press(kTurn, middle(OptionBox(kTurn, 1))).what == Do::kNothing, "SNAP 30 again: nothing");
    CHECK(press(kTurnSpeed, 600.0f).what == Do::kNothing && s.sliding == -1, "the turn's speed is no use with a snap");
    CHECK(press(kTurn, middle(OptionBox(kTurn, 2))).value == 2.0f, "SNAP 45");
    CHECK(press(kTurn, 60.0f).value == 0.0f, "on its name: the next one round");
    CHECK(press(kTurnSpeed, kSlideLeft).value == 60.0f && s.sliding == kTurnSpeed, "the slider's left end");
    Apply(c, Hold(s, kSlideRight + 200.0f, Now(c, files)));
    CHECK(Now(c, files).turnSpeed == 360.0f, "dragged past its right end");
    Apply(c, Hold(s, 0.5f * (kSlideLeft + kSlideRight), Now(c, files)));
    CHECK(Now(c, files).turnSpeed == 210.0f, "its middle: %.0f", Now(c, files).turnSpeed);
    Let(s);
    CHECK(Hold(s, kSlideLeft, Now(c, files)).what == Do::kNothing, "let go: it stays");
    CHECK(press(kTurnSpeed, 100.0f).what == Do::kNothing, "on its name: no jump");
    CHECK(press(kVignette, middle(OptionBox(kVignette, 2))).value == 2.0f && press(kHud, 700.0f).value == 1.0f, "vignette STRONG, the HUD on");
    for (int i = 0; i < 20; ++i)
        press(kHeight, middle(MoreBox(kHeight)));
    CHECK(Now(c, files).height == 30.0f, "the height goes up to %.0f", Now(c, files).height);
    press(kHeight, middle(LessBox(kHeight)));
    CHECK(Now(c, files).height == 28.0f && press(kHeight, 0.5f * (LessBox(kHeight).right + MoreBox(kHeight).left)).what == Do::kNothing, "down one; its number does nothing");
    CHECK(Now(c, files).camera == 0.0f && press(kCamera, middle(OptionBox(kCamera, 1))).value == 1.0f && c.set[kCamera] && Word(kCamera, 1) == "SCREEN" &&
              press(kCamera, middle(OptionBox(kCamera, 0))).value == 0.0f && Word(kCamera, 0) == "FULL",
          "TARGET CAM: all round him, the flat screen, and back");
    {  // TANK CONTROLS: the thumbsticks alone as the mod comes; MOTION by its word, on the row's name the next one round, by the stick and by A
        const auto pick = [&](int which) {
            const Box o = OptionBox(kTank, which);
            const Change ch = vrpanel::Press(s, middle(o), o.Middle(), Now(c, files), c.Any());
            Apply(c, ch);
            return ch;
        };
        CHECK(Now(c, files).tank == 0.0f && Word(kTank, 0) == "THUMBSTICKS" && Word(kTank, 1) == "MOTION (EXPERIMENTAL)" && !std::strcmp(Name(kTank), "TANK CONTROLS"), "TANK CONTROLS: THUMBSTICKS");
        CHECK(pick(0).what == Do::kNothing && pick(1).value == 1.0f && c.set[kTank] && Now(c, files).tank == 1.0f, "MOTION by its word");
        CHECK(pick(1).what == Do::kNothing && pick(0).value == 0.0f && Now(c, files).tank == 0.0f, "... and THUMBSTICKS by its own");
        const Box row = RowBox(kTank);
        for (const float down : {kTankName, kTankHelp}) {  // (his line on the name or on the words under it, not on a pick)
            const Change ch = vrpanel::Press(s, 60.0f, row.top + down, Now(c, files), c.Any());
            Apply(c, ch);
            CHECK(ch.what == Do::kSet && ch.row == kTank, "on its name and its help: the next one round");
        }
        CHECK(Now(c, files).tank == 0.0f, "twice round: THUMBSTICKS again");
        vrpanel::State at;
        at.lit = kTank;
        CHECK(StickSide(at, 1, Now(c, files), false).value == 1.0f && StickSide(at, -1, Now(c, files), false).what == Do::kNothing && StickPick(at, Now(c, files), false).value == 1.0f,
              "the stick to the right and A: MOTION; left of THUMBSTICKS is nothing");
        Values on = files;
        on.tank = 1.0f;
        CHECK(StickSide(at, 1, on, true).what == Do::kNothing && StickSide(at, -1, on, true).what == Do::kSet && StickSide(at, -1, on, true).value == 0.0f && StickPick(at, on, true).what == Do::kSet &&
                  StickPick(at, on, true).value == 0.0f,
              "from MOTION: back by the stick and by A");
        CHECK(pick(1).what == Do::kSet, "MOTION picked, for RETURN TO DEFAULT below");
    }
    CHECK(Now(c, files).resolution == 0.0f && press(kResolution, middle(OptionBox(kResolution, 2))).value == 2.0f && c.set[kResolution] && Word(kResolution, 2) == "100%" &&
              press(kResolution, 60.0f).value == 0.0f && press(kResolution, middle(OptionBox(kResolution, 1))).value == 1.0f && Word(kResolution, 1) == "87%" && Word(kResolution, 0) == "75%",
          "RESOLUTION: 100%%, on its name round to 75%%, 87%%");
    CHECK(press(kRecenter, 400).what == Do::kRecenter, "RECENTER");
    CHECK(press(kReset, 400).what == Do::kReset && !c.Any() && Now(c, files).turnSpeed == 266.0f && Now(c, files).tank == 0.0f, "RETURN TO DEFAULT");
    CHECK(press(kReset, 400).what == Do::kNothing, "... with nothing chosen: nothing");
    CHECK(vrpanel::Press(s, 400, 20, Now(c, files), false).what == Do::kNothing, "the title does nothing");
    CHECK(AheadIn(1000.0, 1000.0 + kAheadMs) == 3 && AheadIn(3999.0, 4000.0) == 1 && AheadIn(4000.0, 4000.0) == 0 && AheadIn(9.0, 0.0) == 0, "RECENTER counts 3, 2, 1");
    // The stick: every row that lives once round, and each changed by it.
    s = vrpanel::State{};
    int seen = 0;
    for (int i = 0; i < kRows - 1; ++i)
        StickRow(s, 1, Now(c, files), c.Any()), seen |= 1 << s.lit;
    CHECK(kRows == 11 && seen == 0x3FF, "the stick down goes through all ten (RETURN TO DEFAULT has nothing to do): %03X", seen);
    StickRow(s, 1, Now(c, files), c.Any());
    CHECK(s.lit == kTurn, "and round to the first");
    s.lit = kTurnSpeed;
    CHECK(StickSide(s, 1, Now(c, files), false).value == 270.0f && StickSide(s, -1, Now(c, files), false).value == 260.0f, "266 to 270 or 260 by the stick");
    s.lit = kHud;
    CHECK(StickPick(s, Now(c, files), false).value == 1.0f && StickSide(s, -1, Now(c, files), false).what == Do::kNothing, "A turns the HUD on; left of OFF is nothing");
    // RESOLUTION with a size of bf3vr.ini's own (2000, 4000): none of the three is his, and each can be picked, the first too.
    Values own = files;
    own.resolution = static_cast<float>(resolution::StepOf(2000));
    s.lit = kResolution;
    CHECK(own.resolution == -1.0f && Word(kResolution, -1.0f) == "bf3vr.ini's own" && vrpanel::Press(s, middle(OptionBox(kResolution, 0)), RowBox(kResolution).Middle(), own, false).value == 0.0f &&
              vrpanel::Press(s, middle(OptionBox(kResolution, 0)), RowBox(kResolution).Middle(), own, false).what == Do::kSet && StickSide(s, 1, own, false).value == 0.0f &&
              StickSide(s, 1, own, false).what == Do::kSet && StickPick(s, own, false).what == Do::kSet && StickSide(s, 1, files, false).value == 1.0f,
          "RESOLUTION from a size of the player's own");
    for (int i = 0; i < resolution::kSteps; ++i) {
        const float half = std::atan(0.5f * resolution::kSize[i] / resolution::PixelsPerTangent(i)) / kDeg;
        CHECK(resolution::StepOf(resolution::kSize[i]) == i && std::fabs(2.0f * half - 105.89f) < 0.02f, "RESOLUTION %d: %d pixels, the view %.2f degrees wide", i, resolution::kSize[i], 2.0f * half);
    }
    CHECK(Word(kTurn, 2) == "SNAP 45" && Word(kHeight, 0) == "0 cm" && Word(kHeight, -4) == "-4 cm" && Word(kVibration, 0.5f) == "50%", "the log's words");
}

std::wstring TestFolder(const wchar_t* name) {
    wchar_t temp[MAX_PATH];
    GetTempPathW(MAX_PATH, temp);
    static const ULONGLONG s_run = GetTickCount64();  // (Windows gives a process's number again: an older run's folder had its settings still, 2026-12-23)
    const std::wstring base = std::wstring(temp) + L"vrmenutest" + std::to_wstring(GetCurrentProcessId()) + L"_" + std::to_wstring(s_run);
    CreateDirectoryW(base.c_str(), nullptr);
    const std::wstring folder = base + L"\\" + name;
    CreateDirectoryW(folder.c_str(), nullptr);
    return folder;
}
void PutFile(const std::wstring& path, const std::string& text) {
    HANDLE f = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    DWORD put = 0;
    WriteFile(f, text.data(), static_cast<DWORD>(text.size()), &put, nullptr);
    CloseHandle(f);
}

void Keeping() {
    using namespace vrpanel;
    const std::wstring first = TestFolder(L"release one") + L"\\", second = TestFolder(L"release two") + L"\\", local = TestFolder(L"local");
    vrkeep::From from;
    const vrkeep::Places a = vrkeep::PlacesFor(first, local);
    vrkeep::Kept k = vrkeep::Start(a, from);
    CHECK(from == vrkeep::From::kNone && !k.choices.Any() && GetFileAttributesW(a.beside.c_str()) == INVALID_FILE_ATTRIBUTES, "nothing kept yet, and no file made for it");
    Apply(k.choices, {Do::kSet, kTurn, 2.0f});
    Apply(k.choices, {Do::kSet, kTurnSpeed, 210.0f});
    Apply(k.choices, {Do::kSet, kHeight, -8.0f});
    Apply(k.choices, {Do::kSet, kVibration, 0.3f});
    CHECK(vrkeep::Save(a, k) == 2, "both files written");
    for (int start = 0; start < 2; ++start) {
        const vrkeep::Kept again = vrkeep::Start(a, from);
        CHECK(from == vrkeep::From::kBeside && again.choices.set[kTurn] && again.choices.value.turn == 2.0f && again.choices.value.turnSpeed == 210.0f &&
                  again.choices.value.height == -8.0f && std::fabs(again.choices.value.vibration - 0.3f) < 1e-4f && !again.choices.set[kHud] && !again.choices.set[kVignette],
              "start %d: all as chosen", start + 1);
    }
    // TANK CONTROLS is kept by a name of its own in both files, whatever row it stands in, and a number that is no pick isn't one.
    {
        vrkeep::Kept tank = k;
        Apply(tank.choices, {Do::kSet, kTank, 1.0f});
        CHECK(vrkeep::Save(a, tank) == 2 && vrkeep::Text(tank).find("\r\ntank_motion=1\r\n") != std::string::npos, "TANK CONTROLS: MOTION written");
        for (const std::wstring& file : {a.beside, a.copy}) {
            const vrkeep::Kept again = vrkeep::Read(file);
            CHECK(again.read && again.choices.set[kTank] && again.choices.value.tank == 1.0f && !again.choices.set[kCamera] && !again.choices.set[kResolution], "... and read again, alone of its neighbours");
        }
        CHECK(!vrkeep::Parse("saved=3\ntank_motion=2\nend=1\n").choices.set[kTank] && vrkeep::Parse("saved=3\ntank_motion=0\nend=1\n").choices.set[kTank], "a number that is no pick");
        k = tank;
        k.choices.set[kTank] = false;
        CHECK(vrkeep::Save(a, k) == 2 && !vrkeep::Start(a, from).choices.set[kTank], "... and out again");
    }
    // RESOLUTION counts before there is a panel: the newer file read, neither written.
    {
        const std::wstring lone = TestFolder(L"release three") + L"\\";
        vrkeep::Kept sharp = k;
        Apply(sharp.choices, {Do::kSet, kResolution, 2.0f});
        CHECK(vrkeep::Save(a, sharp) == 2 && vrkeep::Newest(a).choices.value.resolution == 2.0f && vrkeep::Newest(a).choices.set[kResolution], "RESOLUTION kept and read again");
        const vrkeep::Places c = vrkeep::PlacesFor(lone, local);
        CHECK(vrkeep::Newest(c).choices.set[kResolution] && GetFileAttributesW(c.beside.c_str()) == INVALID_FILE_ATTRIBUTES, "a new folder: from the copy, nothing written");
        CHECK(!vrkeep::Newest({}).choices.Any(), "no file, no pick");
        k = sharp;
        Apply(k.choices, {Do::kSet, kResolution, 0.0f});
        CHECK(vrkeep::Save(a, k) == 2 && vrkeep::Newest(a).choices.value.resolution == 0.0f, "... and back to 75%%");
    }
    // A new release in a new folder.
    const vrkeep::Places b = vrkeep::PlacesFor(second, local);
    vrkeep::Kept n = vrkeep::Start(b, from);
    CHECK(from == vrkeep::From::kCopy && n.choices.value.turn == 2.0f && vrkeep::Read(b.beside).read, "a new folder starts with it, and has its own file");
    // Changed there; the old folder started again has the newer.
    Apply(n.choices, {Do::kSet, kTurn, 1.0f});
    vrkeep::Save(b, n);
    CHECK(vrkeep::Start(a, from).choices.value.turn == 1.0f && from == vrkeep::From::kCopy, "the old folder has the newer choice");
    // Broken files.
    PutFile(b.beside, vrkeep::Text(n).substr(0, 260));
    CHECK(vrkeep::Start(b, from).choices.value.turn == 1.0f && from == vrkeep::From::kCopy && vrkeep::Read(b.beside).read, "one cut short: the copy, and it is whole again");
    PutFile(b.beside, std::string("\x00\xff\x13junk", 7));
    PutFile(b.copy, "");
    CHECK(!vrkeep::Start(b, from).choices.Any() && from == vrkeep::From::kNone, "both broken: as with none");
    const vrkeep::Kept odd = vrkeep::Parse("[panel]\nsaved=9\nturn=7\nturn_degrees=abc\nvignette=1\nnew_word=3\nseated_height_cm=nan\nvibration=1e30\nend=1\n");
    CHECK(odd.read && odd.number == 9 && odd.choices.set[kVignette] && !odd.choices.set[kTurn] && !odd.choices.set[kTurnSpeed] && !odd.choices.set[kHeight] &&
              !odd.choices.set[kVibration], "lines it can't take are left out alone");
    CHECK(!vrkeep::Parse("[panel]\nsaved=9\nturn=1\n").read && !vrkeep::Parse("turn=1\nend=1\n").read, "no end, or no number: not read");
    // RETURN TO DEFAULT: an older copy never brings one back.
    vrkeep::Kept r = vrkeep::Start(a, from);
    Apply(r.choices, {Do::kSet, kTurn, 1.0f});
    vrkeep::Save(a, r);
    PutFile(b.beside, vrkeep::Text(r));
    Apply(r.choices, {Do::kReset, kReset, 0.0f});
    vrkeep::Save(a, r);
    CHECK(!vrkeep::Start(b, from).choices.Any() && from == vrkeep::From::kCopy && !vrkeep::Start(b, from).choices.Any(), "RETURN TO DEFAULT stays so in every folder");
    // The file beside can't be written (a read-only folder): the copy alone, said as one.
    vrkeep::Places half = a;
    half.beside = first + L"no such folder\\" + vrkeep::kFile;
    CHECK(vrkeep::Save(half, r) == 1, "one file only");
    CHECK(vrkeep::PlacesFor(first, L"").copy.empty() && vrkeep::PlacesFor(L"", L"").beside.empty(), "no folder known: none written");
}

void Comfort() {
    snapturn::State s;
    float turned = 0.0f;
    int steps = 0;
    const auto at = [&](float x, int frames) {
        for (int i = 0; i < frames; ++i) {
            const float d = snapturn::Step(s, x, 30.0f);
            turned += d, steps += d != 0.0f;
        }
    };
    at(0.0f, 5), at(0.3f, 5), at(0.9f, 60);
    CHECK(steps == 1 && turned == 30.0f, "a push held: one step (%d)", steps);
    at(0.5f, 10), at(0.9f, 10);
    CHECK(steps == 1, "not let go of far enough: none");
    at(0.1f, 2), at(-1.0f, 10);
    CHECK(steps == 2 && turned == 0.0f, "the other way: back");
    at(NAN, 3);
    CHECK(steps == 2, "no number: none");

    CHECK(vignette::Wanted(0.0f, 0.0f) == 0.0f && vignette::Wanted(0.08f, 0.05f) < 0.2f && vignette::Wanted(1.0f, 0.0f) == 1.0f && vignette::Wanted(0.0f, -0.8f) == 1.0f,
          "nothing standing still, whole walking or turning");
    // Where the sticks do nothing there is no ring, and where they do a little there is one soon after.
    for (float x = -0.2f; x <= 0.2f; x += 0.01f)
        CHECK(vignette::Wanted(0.0f, x) == 0.0f && mountgun::StickAmount(x) == 0.0f, "the right stick at %.2f turns nothing and darkens nothing", x);
    CHECK(vignette::kWalkFrom == inputrules::kMoveDeadZone && vignette::Wanted(0.14f, 0.0f) == 0.0f && vignette::StepOf(vignette::Wanted(0.3f, 0.0f)) > 0 &&
              vignette::StepOf(vignette::Wanted(0.0f, 0.3f)) > 0, "the left stick's own dead zone; a slow walk and a slow turn have their ring");
    float v = 0.0f;
    for (int i = 0; i < 20; ++i)
        v = vignette::Ease(v, 1.0f, 1.0f / 72.0f);
    CHECK(v == 1.0f, "there within 0.28 s");
    for (int i = 0; i < 25; ++i)
        v = vignette::Ease(v, 0.0f, 1.0f / 72.0f);
    CHECK(v == 0.0f && vignette::StepOf(v) == 0, "gone 0.35 s after he stops: no layer at all");
    for (int kind = 1; kind <= 2; ++kind) {
        float last = 0.0f;
        bool grows = true;
        for (float d = 0.0f; d < 80.0f; d += 0.5f) {
            const float a = vignette::Dark(kind, 1.0f, d);
            grows &= a >= last;
            last = a;
        }
        CHECK(grows && vignette::Dark(kind, 1.0f, 15.0f) == 0.0f && vignette::Dark(kind, 1.0f, 55.0f) > 0.8f, "kind %d: clear in the middle, dark at the edge", kind);
    }
    CHECK(vignette::Dark(0, 1.0f, 70.0f) == 0.0f && vignette::Dark(2, 0.0f, 70.0f) == 0.0f, "off: nothing");
}

template <class T>
void Drop(T*& p) {
    if (p)
        p->Release();
    p = nullptr;
}

struct Card {
    ID3D11Device* d = nullptr;
    ID3D11DeviceContext* c = nullptr;
    bool Make() { return SUCCEEDED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &d, nullptr, &c)); }
    ID3D11ShaderResourceView* View(const vrpaint::Picture& p) {
        D3D11_TEXTURE2D_DESC t{};
        t.Width = p.width, t.Height = p.height, t.MipLevels = t.ArraySize = t.SampleDesc.Count = 1;
        t.Format = DXGI_FORMAT_B8G8R8A8_UNORM, t.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        const D3D11_SUBRESOURCE_DATA data{p.dots.data(), static_cast<UINT>(p.width) * 4, 0};
        ID3D11Texture2D* x = nullptr;
        ID3D11ShaderResourceView* v = nullptr;
        if (SUCCEEDED(d->CreateTexture2D(&t, &data, &x)))
            d->CreateShaderResourceView(x, nullptr, &v);
        Drop(x);
        return v;
    }
    ID3D11Texture2D* Target(int w, int h, const float* colour) {
        D3D11_TEXTURE2D_DESC t{};
        t.Width = w, t.Height = h, t.MipLevels = t.ArraySize = t.SampleDesc.Count = 1;
        t.Format = DXGI_FORMAT_B8G8R8A8_UNORM, t.BindFlags = D3D11_BIND_RENDER_TARGET;
        ID3D11Texture2D* x = nullptr;
        ID3D11RenderTargetView* v = nullptr;
        if (SUCCEEDED(d->CreateTexture2D(&t, nullptr, &x)) && SUCCEEDED(d->CreateRenderTargetView(x, nullptr, &v)))
            c->ClearRenderTargetView(v, colour);
        Drop(v);
        return x;
    }
    vrpaint::Picture Read(ID3D11Texture2D* x) {
        D3D11_TEXTURE2D_DESC t;
        x->GetDesc(&t);
        t.Usage = D3D11_USAGE_STAGING, t.BindFlags = 0, t.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        ID3D11Texture2D* s = nullptr;
        d->CreateTexture2D(&t, nullptr, &s);
        c->CopyResource(s, x);
        D3D11_MAPPED_SUBRESOURCE m;
        vrpaint::Picture p;
        p.width = t.Width, p.height = t.Height;
        p.dots.resize(static_cast<size_t>(t.Width) * t.Height);
        if (SUCCEEDED(c->Map(s, 0, D3D11_MAP_READ, 0, &m))) {
            for (UINT y = 0; y < t.Height; ++y)
                std::memcpy(p.dots.data() + static_cast<size_t>(y) * t.Width, static_cast<const uint8_t*>(m.pData) + static_cast<size_t>(y) * m.RowPitch, t.Width * 4);
            c->Unmap(s, 0);
        }
        Drop(s);
        return p;
    }
};

// Two eyes 64 mm apart, each its half of a window, 90 degrees or as wanted.
void Eyes(const Vec& head, const Turn& turn, int half, int tall, float across, float up, quaddraw::Eye out[2]) {
    for (int e = 0; e < 2; ++e) {
        const float side = std::tan(0.5f * across * kDeg), top = std::tan(0.5f * up * kDeg);
        out[e] = {head + Rotate(turn, {e ? 0.032f : -0.032f, 0, 0}), turn, -side, side, top, -top,
                  {static_cast<float>(e * half), 0, static_cast<float>(half), static_cast<float>(tall), 0, 1}};
    }
}

void Drawing() {
    Card card;
    CHECK(card.Make(), "Windows' software device");
    if (!card.d)
        return;
    vrpaint::Picture panel;
    vrpanel::State lit;
    lit.lit = 1;
    CHECK(vrpaint::Panel(panel, vrpanel::Values{}, false, lit, -1) && panel.width == 1000 && !panel.dots.empty(), "the panel painted, %dx%d", panel.width, panel.height);
    {
        LARGE_INTEGER f, from, to;
        QueryPerformanceFrequency(&f), QueryPerformanceCounter(&from);
        for (int i = 0; i < 20; ++i)
            vrpaint::Panel(panel, vrpanel::Values{}, false, lit, -1);
        QueryPerformanceCounter(&to);
        std::printf("the panel painted in %.1f ms (once a change, a menu up)\n", 1000.0 * (to.QuadPart - from.QuadPart) / f.QuadPart / 20.0);
    }
    int bright = 0, solid = 0, bad = 0;
    for (const uint32_t d : panel.dots) {
        const int a = d >> 24, r = d >> 16 & 255, g = d >> 8 & 255, b = d & 255;
        bright += r > 200 && g > 200 && b > 200;
        solid += a > 215;
        bad += std::max({r, g, b}) > 2 + static_cast<int>(255.0f * std::pow(a / 255.0f, 1.0f / 2.4f));  // (premultiplied in linear light: never more than its alpha has)
    }
    CHECK(bright > 5000 && solid > static_cast<int>(panel.dots.size() * 0.97) && !bad, "words on dark glass: %d bright dots, %d of %zu solid, %d wrong", bright, solid,
          panel.dots.size(), bad);
    // The words of each row stay in its own box: a row painted with a word in it, none of it past the panel's frame.
    for (int r = 0; r < vrpanel::kRows; ++r) {
        const vrpanel::Box b = vrpanel::RowBox(r);
        int in = 0;
        for (int y = static_cast<int>(b.top * 1.25f); y < static_cast<int>(b.bottom * 1.25f); ++y)
            for (int x = static_cast<int>(vrpanel::kSide * 1.25f); x < 400; ++x)
                in += (panel.dots[static_cast<size_t>(y) * panel.width + x] >> 8 & 255) > 120;
        CHECK(in > 200 || r == vrpanel::kReset, "row %d has its name (%d dots)", r, in);
    }
    // Every row of picks, whichever is picked (its letters are bolder), pointed at or not: each word inside its own box, none past the panel's side.
    for (int r = 0; r < vrpanel::kSettings; ++r) {
        const char* const* words = nullptr;
        const int n = r == vrpanel::kHud ? 0 : vrpanel::Options(r, &words);
        for (int state = 0; state < 2 * n; ++state) {
            vrpanel::Values v;
            vrpanel::Of(v, r) = static_cast<float>(state / 2);
            vrpanel::State at;
            at.lit = state % 2 ? r : -1;
            vrpaint::Picture p;
            CHECK(vrpaint::Panel(p, v, true, at, -1), "the panel painted");
            // The letters between two heights: how far left and right they reach, in the panel's units (nothing there: left over right).
            const auto letters = [&](float top, float bottom, float from, float to, float& least, float& most) {
                least = 1e9f, most = -1e9f;
                for (int y = static_cast<int>(top * 1.25f); y < static_cast<int>(bottom * 1.25f); ++y)
                    for (int x = static_cast<int>(from * 1.25f); x < static_cast<int>(to * 1.25f); ++x)
                        if ((p.dots[static_cast<size_t>(y) * p.width + x] >> 8 & 255) > 150)
                            least = std::min(least, x / 1.25f), most = std::max(most, (x + 1) / 1.25f);
            };
            float least = 0.0f, most = 0.0f;
            for (int i = 0; i < n; ++i) {
                const vrpanel::Box o = vrpanel::OptionBox(r, i);
                letters(o.top + 2.0f, o.bottom - 2.0f, o.left, o.right, least, most);
                CHECK(least > o.left + 4.0f && most < o.right - 4.0f && most > least + 30.0f, "%s with %s picked%s: \"%s\" from %.0f to %.0f, its box from %.0f to %.0f", vrpanel::Name(r), words[state / 2],
                      state % 2 ? " and pointed at" : "", words[i], least, most, o.left, o.right);
            }
            if (r != vrpanel::kTank)
                continue;
            // TANK CONTROLS' three lines: the help ends before the panel's side, and there is air between each two.
            const float top = vrpanel::RowBox(r).top, side = vrpanel::kSide - 6.0f, end = vrpanel::kWidth - side;
            letters(top + vrpanel::kTankHelp - 12.0f, top + vrpanel::kTankHelp + 12.0f, side, vrpanel::kWidth - 14.0f, least, most);
            CHECK(least > side && most > 600.0f && most <= vrpanel::kWidth - vrpanel::kSide + 2.0f, "TANK CONTROLS' help from %.0f to %.0f", least, most);
            for (const float gap : {0.5f * (vrpanel::kTankName + vrpanel::kTankHelp) + 4.0f, 0.5f * (vrpanel::kTankHelp + vrpanel::kTankPicks) - 3.0f}) {
                letters(top + gap - 2.5f, top + gap + 2.5f, side, end, least, most);
                CHECK(least > most, "TANK CONTROLS: air between its lines at %.0f (%.0f to %.0f)", gap, least, most);
            }
        }
    }
    // A picture of four colours on the menu's sheet lands in each eye where the sheet's corners are, and nowhere else.
    Room room;
    vrpaint::Picture four;
    four.width = four.height = 2;
    four.dots = {0xFFFF0000u, 0xFF00FF00u, 0xFF0000FFu, 0xFFFFFFFFu};
    ID3D11ShaderResourceView* view = card.View(four);
    const float grey[4] = {0.2f, 0.2f, 0.2f, 1.0f};
    ID3D11Texture2D* target = card.Target(1200, 600, grey);
    quaddraw::Eye eyes[2];
    Eyes(room.eyes, room.head, 600, 600, 90, 90, eyes);
    const quaddraw::Quad quad{view, room.game, 0, 0, 1, 1, true};
    CHECK(view && target && quaddraw::Draw(card.d, target, eyes, 2, &quad, 1), "drawn");
    const vrpaint::Picture got = card.Read(target);
    float shift = 0.0f;
    for (int e = 0; e < 2; ++e) {
        const float corner[4][2] = {{0.02f, 0.03f}, {0.98f, 0.03f}, {0.02f, 0.97f}, {0.98f, 0.97f}};
        for (int i = 0; i < 4; ++i) {
            float x, y;
            const bool seen = quaddraw::Project(eyes[e], room.game.Point(corner[i][0], corner[i][1]), x, y);
            const uint32_t d = seen ? got.dots[static_cast<size_t>(y) * 1200 + static_cast<size_t>(x)] : 0;
            CHECK(seen && (d & 0xF0F0F0u) == (four.dots[i] & 0xF0F0F0u), "eye %d corner %d at %.0f %.0f: %06X", e, i, x, y, d & 0xFFFFFFu);
            const bool out = quaddraw::Project(eyes[e], room.game.Point(corner[i][0] < 0.5f ? -0.02f : 1.02f, corner[i][1]), x, y);
            const uint32_t g = out ? got.dots[static_cast<size_t>(y) * 1200 + static_cast<size_t>(x)] : 0;
            CHECK((g & 0xFFFFFFu) == 0x333333u, "eye %d beside corner %d: %06X", e, i, g & 0xFFFFFFu);
        }
        float x, y;
        quaddraw::Project(eyes[e], room.game.at, x, y);
        shift += (e ? -1.0f : 1.0f) * (x - e * 600);
    }
    // Its depth: 64 mm at 1.6 m on 600 pixels of 90 degrees.
    CHECK(std::fabs(shift - 0.064f / 1.6f * 300.0f) < 0.05f, "the two eyes see it %.2f pixels apart (%.2f at 1.6 m)", shift, 0.064f / 1.6f * 300.0f);
    // The line ends in its dot on the row in both eyes.
    Room r;
    r.to[1] = r.game.Point(0.23f, 0.35f);
    r.Run(0.5);
    Sheet line, dot;
    CHECK(Line(r.o, r.game, r.eyes, line, dot), "a line");
    for (int e = 0; e < 2; ++e) {
        float x0, y0, x1, y1, x2, y2;
        quaddraw::Project(eyes[e], line.Point(0.5f, 0.0f), x0, y0), quaddraw::Project(eyes[e], dot.at, x1, y1), quaddraw::Project(eyes[e], r.game.Point(0.23f, 0.35f), x2, y2);
        CHECK(std::hypot(x0 - x1, y0 - y1) < 1.0f && std::hypot(x1 - x2, y1 - y2) < 1.0f, "eye %d: the line's end, its dot and the row's place within %.1f and %.1f pixels", e,
              std::hypot(x0 - x1, y0 - y1), std::hypot(x1 - x2, y1 - y2));
    }
    const Vec n = Rotate(line.turn, {0, 0, 1});
    CHECK(Between(n, r.eyes - line.at) < 1.2f, "its flat side to the eyes");
    vrpaint::Picture ring;
    vrpaint::Vignette(ring, 2);
    const auto dark = [&](int step, float u) {  // in the step's cell, u of the way from its middle to its side
        const int i = step - 1, cx = (i % 4) * 256 + 128, cy = (i / 4) * 256 + 128;
        return ring.dots[static_cast<size_t>(cy) * ring.width + cx + static_cast<int>(u * 127)] >> 24;
    };
    CHECK(dark(12, 0.0f) == 0 && dark(12, 0.9f) == 255 && dark(3, 0.9f) < 80 && dark(1, 0.9f) > 0, "the vignette's steps: %u %u %u", dark(12, 0.0f), dark(12, 0.9f), dark(3, 0.9f));
    Drop(view), Drop(target), Drop(card.c), Drop(card.d);
}

void Cost() {
    // What a frame of play pays: the laser's step with no menu, the grips, the snap's and the vignette's.
    Room r;
    r.menu = false;
    Grips g;
    snapturn::State snap;
    float sum = 0.0f;
    LARGE_INTEGER f, a, b;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&a);
    constexpr int kFrames = 2000000;
    for (int i = 0; i < kFrames; ++i) {
        r.in.ms += 13.9;
        r.in.menu = false;
        const Out o = Step(r.s, r.in);
        sum += KeepGrip(g, 0, false, false, i * 1e-7f) + KeepGrip(g, 1, false, false, 0.3f) + snapturn::Step(snap, 0.1f, 30.0f) + (o.line ? 1.0f : 0.0f);
    }
    QueryPerformanceCounter(&b);
    const double each = 1e6 * static_cast<double>(b.QuadPart - a.QuadPart) / static_cast<double>(f.QuadPart) / kFrames;
    CHECK(each < 1.0 && sum >= 0.0f, "in play %.3f microseconds a frame", each);
    std::printf("in play: %.3f microseconds a frame\n", each);
}

// ---- Pictures ----
int Encoder(const wchar_t* type, CLSID& id) {
    UINT n = 0, size = 0;
    Gdiplus::GetImageEncodersSize(&n, &size);
    std::vector<char> room(size);
    auto* all = reinterpret_cast<Gdiplus::ImageCodecInfo*>(room.data());
    Gdiplus::GetImageEncoders(n, size, all);
    for (UINT i = 0; i < n; ++i)
        if (!std::wcscmp(all[i].MimeType, type)) {
            id = all[i].Clsid;
            return 1;
        }
    return 0;
}
bool Save(const vrpaint::Picture& p, const std::wstring& path, bool solid) {
    std::vector<uint32_t> dots(p.dots);
    if (solid)
        for (uint32_t& d : dots)
            d |= 0xFF000000u;
    Gdiplus::Bitmap map(p.width, p.height, p.width * 4, PixelFormat32bppPARGB, reinterpret_cast<BYTE*>(dots.data()));
    CLSID id;
    return Encoder(L"image/png", id) && map.Save(path.c_str(), &id, nullptr) == Gdiplus::Ok;
}

int Pictures(const std::wstring& folder, const std::wstring& menuFile) {
    Card card;
    if (!card.Make())
        return 1;
    vrpaint::Picture panel, beam, dot, wand, menu;
    vrpanel::State lit;
    vrpanel::Values now;
    vrpaint::Panel(panel, now, false, lit, -1);
    Save(panel, folder + L"\\panel.png", false);
    {  // TANK CONTROLS in each of its states, four panels beside each other: as the mod comes, pointed at, MOTION picked and pointed at, MOTION with all else changed
        struct {
            float tank, resolution;
            int lit;
        } const four[] = {{0, 0, -1}, {0, 0, vrpanel::kTank}, {1, 0, vrpanel::kTank}, {1, 2, -1}};
        vrpaint::Picture all;
        all.width = 4 * panel.width + 100, all.height = panel.height;
        all.dots.assign(static_cast<size_t>(all.width) * all.height, 0xFF20262Bu);
        for (int i = 0; i < 4; ++i) {
            vrpanel::Values v;
            v.tank = four[i].tank, v.resolution = four[i].resolution;
            vrpanel::State state;
            state.lit = four[i].lit, state.restart = four[i].resolution > 0.0f;
            vrpaint::Panel(panel, v, v.tank > 0.0f, state, -1);
            for (int y = 0; y < panel.height; ++y)
                std::copy_n(&panel.dots[static_cast<size_t>(y) * panel.width], panel.width, &all.dots[static_cast<size_t>(y) * all.width + i * (panel.width + 33)]);
        }
        Save(all, folder + L"\\panel_states.png", true);
    }
    vrpaint::Beam(beam), vrpaint::Dot(dot), vrpaint::Wand(wand);
    menu.width = menumap::kShownWidth, menu.height = menumap::kShownHeight;
    menu.dots.assign(static_cast<size_t>(menu.width) * menu.height, 0xFF030C15u);
    if (!menuFile.empty()) {
        Gdiplus::Bitmap in(menuFile.c_str()), out(menu.width, menu.height, menu.width * 4, PixelFormat32bppPARGB, reinterpret_cast<BYTE*>(menu.dots.data()));
        Gdiplus::Graphics g(&out);
        g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        g.DrawImage(&in, 64, 36, menumap::kUiWidth, menumap::kUiHeight);
        g.Flush(Gdiplus::FlushIntentionSync);
    }
    ID3D11ShaderResourceView *mv = card.View(menu), *bv = card.View(beam), *dv = card.View(dot), *wv = card.View(wand);
    struct Shot {
        const wchar_t* name;
        float yaw, across;
        bool onPanel;
        float u, v;
    };
    const float rowV = (36 + 97 + 36 + 18.0f) / menumap::kShownHeight, rowU = (64 + 300.0f) / menumap::kShownWidth;
    // One view of it: the head turned right by yaw, a field of `across` degrees, both eyes or the left one's alone.
    const auto view = [&](float yaw, float down, float across, int eyeCount, int half, int tall, bool onPanel, vrpaint::Picture& out) {
        Room r;
        r.head = {};
        r.eyes = {0, 1.2f, 0};
        r.hand[1] = {onPanel ? 0.34f : 0.12f, 0.92f, onPanel ? -0.40f : -0.48f};
        r.game = PlaceMenu(r.eyes, r.head, kMenuShape, kPairLeft), r.panel = PlacePanel(r.game, kMenuAway, kRightAt, kPanelShape);
        r.to[1] = onPanel ? r.panel.Point(0.68f, vrpanel::RowBox(vrpanel::kTurn).Middle() / vrpanel::kHeightAll) : r.game.Point(rowU, rowV);
        r.Run(0.5);
        vrpanel::State state;
        state.lit = onPanel ? vrpanel::kTurn : -1;
        vrpaint::Panel(panel, now, false, state, -1);
        ID3D11ShaderResourceView* pv = card.View(panel);
        Sheet line, spot, held;
        Wand(r.o, r.eyes, held);
        Line(r.o, onPanel ? r.panel : r.game, r.eyes, line, spot);
        const quaddraw::Quad quads[5] = {{mv, r.game, 0, 0, 1, 1, true}, {pv, r.panel}, {bv, line}, {dv, spot}, {wv, held}};
        quaddraw::Eye eyes[2];
        Eyes(r.eyes, Times(About({0, 1, 0}, -yaw), About({1, 0, 0}, -down)), half, tall, across, 2.0f * std::atan(std::tan(0.5f * across * kDeg) * tall / half) / kDeg, eyes);
        const float room[4] = {0.13f, 0.15f, 0.17f, 1.0f};
        ID3D11Texture2D* target = card.Target(half * eyeCount, tall, room);
        quaddraw::Draw(card.d, target, eyes, eyeCount, quads, 5);
        out = card.Read(target);
        for (uint32_t& d : out.dots)
            d |= 0xFF000000u;
        Drop(target), Drop(pv);
    };
    vrpaint::Picture shot;
    view(0, 4, 100, 2, 1600, 900, false, shot);
    Save(shot, folder + L"\\both.png", true);
    view(28, 4, 60, 2, 1600, 1000, true, shot);
    Save(shot, folder + L"\\panel_row.png", true);
    view(-20, 4, 62, 2, 1600, 1000, false, shot);
    Save(shot, folder + L"\\menu_row.png", true);
    // The sheet: three of the left eye's views under each other, a line of words over each.
    vrpaint::Picture sheet;
    sheet.width = 1400, sheet.height = 3350;
    sheet.dots.assign(static_cast<size_t>(sheet.width) * sheet.height, 0xFF0A0F14u);
    Gdiplus::Bitmap map(sheet.width, sheet.height, sheet.width * 4, PixelFormat32bppPARGB, reinterpret_cast<BYTE*>(sheet.dots.data()));
    Gdiplus::Graphics g(&map);
    g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAlias);
    const Gdiplus::Font big(L"Bahnschrift", 44, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    const Gdiplus::SolidBrush white(Gdiplus::Color(255, 244, 250, 255));
    float y = 24;
    const auto part = [&](const wchar_t* words, float yaw, float down, float across, int tall, bool onPanel) {
        g.DrawString(words, -1, &big, Gdiplus::PointF(28, y), &white);
        y += 66;
        view(yaw, down, across, 1, sheet.width, tall, onPanel, shot);
        Gdiplus::Bitmap one(shot.width, shot.height, shot.width * 4, PixelFormat32bppPARGB, reinterpret_cast<BYTE*>(shot.dots.data()));
        g.DrawImage(&one, 0.0f, y, static_cast<float>(shot.width), static_cast<float>(shot.height));
        y += tall + 26.0f;
    };
    part(L"Hold B: the game's menu, VR SETTINGS to its right", 0, 5, 98, 780, false);
    part(L"Point and pull the trigger: the game's own row", -19, 7, 62, 1000, false);
    part(L"The same on VR SETTINGS", 30, 3, 50, 1240, true);
    const Gdiplus::Font little(L"Bahnschrift", 27, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    g.DrawString(L"Drawn by the mod's own code, one eye's view. The game's menu in it is the drawing's.", -1, &little, Gdiplus::PointF(28, y - 8), &white);
    g.Flush(Gdiplus::FlushIntentionSync);
    if (!Save(sheet, folder + L"\\vrmenu_sheet.png", true))
        return 1;
    Drop(mv), Drop(bv), Drop(dv), Drop(wv);
    return 0;
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
    ULONG_PTR token = 0;
    Gdiplus::GdiplusStartupInput start;
    Gdiplus::GdiplusStartup(&token, &start, nullptr);
    if (argc >= 3 && !std::wcscmp(argv[1], L"pictures"))
        return Pictures(argv[2], argc > 3 ? argv[3] : L"");
    Mapping();
    Places();
    FlatPlaces();
    Rows();
    Clicks();
    Panel();
    Keeping();
    Comfort();
    Drawing();
    Cost();
    std::printf("vrmenutest: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
