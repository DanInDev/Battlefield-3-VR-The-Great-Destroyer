#pragma once
// VR SETTINGS: the panel to the right of the game's pause menu (and of its main menu). Its rows, what each does, where each stands on it. The owner, 2026-12-22:
// "I do like the VR comfort settings ... if they're side by side, then that's fine. As long as they're not blocking any wording". Only what changes at once is on
// it, and nothing of ammunition (his word). What isn't chosen stays as bf3vr.ini and weapon.txt have it: his own play changes by nothing till he picks.
// Pure: tools/vrmenutest.cpp; vrpaint.cpp paints it, vrkeep.h keeps what was chosen, vrmenu.cpp runs it.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace vrpanel {

enum Row : int { kTurn, kTurnSpeed, kVignette, kHeight, kVibration, kHud, kCamera, kTank, kResolution, kRecenter, kReset, kRows };

// Every setting's number: what it is without a choice (bf3vr.ini's, or the mod's own), or the choice.
struct Values {
    float turn = 0.0f;         // 0 smooth, 1 a snap of 30 degrees, 2 of 45
    float turnSpeed = 266.0f;  // degrees a second at the whole stick
    float vignette = 0.0f;     // 0 off, 1 soft, 2 strong
    float height = 0.0f;       // cm the player's eyes stand higher than they are
    float vibration = 1.0f;    // 0 to 1
    float hud = 0.0f;          // the game's own HUD in play
    float camera = 0.0f;       // the jet's targeting camera and the drone's: 0 all round the player, 1 on the flat screen
    float tank = 0.0f;         // in the tank's inside: 0 the thumbsticks alone, 1 the sticks in his hands tilted by the hands too (tankcontrols.h)
    float resolution = 0.0f;   // each eye's picture, from the game's next start: 0 75 %, 1 87 %, 2 100 % (resolution.h); -1 a size of bf3vr.ini's own
};
constexpr int kSettings = 9;  // rows kTurn to kResolution
inline float& Of(Values& v, int row) {
    switch (row) {
    case kTurn: return v.turn;
    case kTurnSpeed: return v.turnSpeed;
    case kVignette: return v.vignette;
    case kHeight: return v.height;
    case kVibration: return v.vibration;
    case kCamera: return v.camera;
    case kTank: return v.tank;
    case kResolution: return v.resolution;
    default: return v.hud;
    }
}
inline float Of(const Values& v, int row) { return Of(const_cast<Values&>(v), row); }

struct Range {
    float least, most, step;
};
constexpr Range kRange[kSettings] = {{0, 2, 1}, {60, 360, 10}, {0, 2, 1}, {-30, 30, 2}, {0, 1, 0.1f}, {0, 1, 1}, {0, 1, 1}, {0, 1, 1}, {0, 2, 1}};
inline bool Good(int row, float v) { return row >= 0 && row < kSettings && std::isfinite(v) && v >= kRange[row].least - 1e-4f && v <= kRange[row].most + 1e-4f; }
inline float Kept(int row, float v) {
    const Range& r = kRange[row];
    return std::clamp(r.least + std::round((v - r.least) / r.step) * r.step, r.least, r.most);
}

struct Choices {
    bool set[kSettings] = {};
    Values value;
    bool Any() const {
        for (const bool s : set)
            if (s)
                return true;
        return false;
    }
};
// What counts now: the choice where there is one, else as the files have it.
inline Values Now(const Choices& c, const Values& files) {
    Values v = files;
    for (int i = 0; i < kSettings; ++i)
        if (c.set[i])
            Of(v, i) = Of(c.value, i);
    return v;
}

inline const char* Name(int row) {
    static const char* const kNames[kRows] = {"TURN", "TURN SPEED", "VIGNETTE", "SEATED HEIGHT", "VIBRATION", "GAME HUD", "TARGET CAM", "TANK CONTROLS", "RESOLUTION", "RECENTER", "RETURN TO DEFAULT"};
    return row >= 0 && row < kRows ? kNames[row] : "";
}
inline int Options(int row, const char* const** words) {
    static const char* const kTurns[] = {"SMOOTH", "SNAP 30", "45"};
    static const char* const kRings[] = {"OFF", "SOFT", "STRONG"};
    static const char* const kOnOff[] = {"OFF", "ON"};
    static const char* const kCameras[] = {"FULL", "SCREEN"};
    static const char* const kTanks[] = {"THUMBSTICKS", "MOTION (EXPERIMENTAL)"};
    static const char* const kSizes[] = {"75%", "87%", "100%"};
    switch (row) {
    case kCamera: *words = kCameras; return 2;
    case kTank: *words = kTanks; return 2;
    case kResolution: *words = kSizes; return 3;
    case kTurn: *words = kTurns; return 3;
    case kVignette: *words = kRings; return 3;
    case kHud: *words = kOnOff; return 2;
    default: *words = nullptr; return 0;
    }
}
inline bool Slides(int row) { return row == kTurnSpeed || row == kVibration; }
inline bool Presses(int row) { return row == kRecenter || row == kReset; }
// A value in words, for the log and the file's reader.
inline std::string Word(int row, float v) {
    char text[40];
    const char* const* words = nullptr;
    if (row == kTurn && v > 1.5f)
        return "SNAP 45";
    if (row == kResolution && v < -0.5f)
        return "bf3vr.ini's own";
    if (const int n = Options(row, &words); n > 0)
        return words[std::clamp(static_cast<int>(std::lround(v)), 0, n - 1)];
    if (row == kTurnSpeed)
        std::snprintf(text, sizeof(text), "%.0f degrees a second", v);
    else if (row == kHeight)
        std::snprintf(text, sizeof(text), "%+.0f cm", v);
    else
        std::snprintf(text, sizeof(text), "%.0f%%", v * 100.0f);
    return std::fabs(v) < 0.5f && row == kHeight ? "0 cm" : text;
}

// ---- Where everything stands: the panel's own units, 800 across (35 degrees: a capital of kLetter's height is 1.5 degrees), as the owner's
// drawing has them (2026-12-22, "I like it"): what is picked underlined, sliders with their marks, a switch, buttons at the foot ----
struct Box {
    float left = 0.0f, top = 0.0f, right = 0.0f, bottom = 0.0f;
    bool Has(float x, float y) const { return x >= left && x < right && y >= top && y < bottom; }
    float Middle() const { return 0.5f * (top + bottom); }
};
constexpr float kWidth = 800.0f, kHead = 124.0f, kRowTall = 91.0f, kFoot = 26.0f, kSide = 38.0f;
// TANK CONTROLS' picks are too long to stand beside its name: they have a line of their own, under the name and its line of help. The row, and the three
// lines' middles from its top; where the first pick's box ends and the second's begins.
constexpr float kTankTall = 164.0f, kTankName = 31.5f, kTankHelp = 70.5f, kTankPicks = 116.0f, kTankSplit = 356.0f;
constexpr float kHeightAll = kHead + (static_cast<int>(kRows) - 1) * kRowTall + kTankTall + kFoot;
constexpr float kLetter = 48.0f, kPick = 44.0f;        // the letters' size (their capitals 0.70 of it), and the choices'
constexpr float kSlideLeft = 446.0f, kSlideRight = 750.0f;  // the sliders and the arrows
constexpr float kArrow = 84.0f;         // each arrow's box
inline Box RowBox(int row) {
    const float top = kHead + row * kRowTall + (row > kTank ? kTankTall - kRowTall : 0.0f);
    return {8.0f, top, kWidth - 8.0f, top + (row == kTank ? kTankTall : kRowTall)};
}
// The choices of a row beside each other, the last at the right edge: each a box as wide as its word wants.
inline Box OptionBox(int row, int which) {
    const char* const* words = nullptr;
    const int n = Options(row, &words);
    if (which < 0 || which >= n || row == kHud)  // (a switch: the whole row turns it over)
        return {};
    float right = kWidth - kSide + 15.0f;
    if (row == kTank) {  // (its two share their line: the first under the row's name, the second out to the right edge)
        const Box b = RowBox(row);
        return {which ? kTankSplit : kSide - 15.0f, b.top + 0.5f * (kTankHelp + kTankPicks) - 8.0f, which ? right : kTankSplit, b.bottom - 5.0f};
    }
    for (int i = n - 1; i >= 0; --i) {
        const float wide = static_cast<float>(std::char_traits<char>::length(words[i])) * 28.5f + 32.0f;
        if (i == which)
            return {right - wide, RowBox(row).top + 5.0f, right, RowBox(row).bottom - 5.0f};
        right -= wide;
    }
    return {};
}
inline Box LessBox(int row) { return {kSlideLeft - 14.0f, RowBox(row).top, kSlideLeft - 14.0f + kArrow, RowBox(row).bottom}; }
inline Box MoreBox(int row) { return {kWidth - kSide + 12.0f - kArrow, RowBox(row).top, kWidth - kSide + 12.0f, RowBox(row).bottom}; }
inline int RowAt(float x, float y) {
    for (int i = 0; i < kRows; ++i)
        if (RowBox(i).Has(x, y))
            return i;
    return -1;
}

// ---- What the hand does on it ----
enum class Do : uint8_t { kNothing, kSet, kRecenter, kReset };
struct Change {
    Do what = Do::kNothing;
    int row = -1;
    float value = 0.0f;
};
struct State {
    int lit = -1;       // the row under the laser, or the stick's
    int sliding = -1;   // the slider held
    int ahead = 0;      // RECENTER picked: the seconds left till it's done (AheadIn), on its button
    bool restart = false;  // RESOLUTION: what's picked isn't what this start runs at: the words under its name say to start the game again
};
// RECENTER takes straight ahead from where the head looks, and to pick it he looks at the panel, 40 degrees to the side: so it's done this long after the
// pick, its button counting down with "LOOK AHEAD" on it.
constexpr double kAheadMs = 3000.0;
inline int AheadIn(double ms, double dueAt) { return dueAt > ms ? static_cast<int>(std::ceil((dueAt - ms) / 1000.0)) : 0; }
// Whether a row does anything now: the speed only turns a smooth turn, RETURN TO DEFAULT needs something changed.
inline bool Live(int row, const Values& now, bool any) {
    return !(row == kTurnSpeed && now.turn > 0.5f) && !(row == kReset && !any);
}
inline float SlideValue(int row, float x) {
    const Range& r = kRange[row];
    return Kept(row, r.least + std::clamp((x - kSlideLeft) / (kSlideRight - kSlideLeft), 0.0f, 1.0f) * (r.most - r.least));
}
inline Change Set(int row, float value, const Values& now) {
    if (std::fabs(value - Of(now, row)) < 1e-4f)
        return {};
    return {Do::kSet, row, value};
}
// The trigger pulled with the line at (x, y).
inline Change Press(State& s, float x, float y, const Values& now, bool any) {
    s.sliding = -1;
    const int row = RowAt(x, y);
    s.lit = row >= 0 ? row : s.lit;
    if (row < 0 || !Live(row, now, any))
        return {};
    if (row == kRecenter)
        return {Do::kRecenter, row, 0.0f};
    if (row == kReset)
        return {Do::kReset, row, 0.0f};
    if (Slides(row)) {
        if (x < kSlideLeft - 24.0f)
            return {};  // (on its name: nothing jumps)
        s.sliding = row;
        return Set(row, SlideValue(row, x), now);
    }
    if (row == kHeight) {
        if (LessBox(row).Has(x, y))
            return Set(row, Kept(row, now.height - kRange[row].step), now);
        if (MoreBox(row).Has(x, y))
            return Set(row, Kept(row, now.height + kRange[row].step), now);
        return {};
    }
    const char* const* words = nullptr;
    const int n = Options(row, &words);
    for (int i = 0; i < n; ++i)
        if (OptionBox(row, i).Has(x, y))
            return Set(row, static_cast<float>(i), now);
    // (Anywhere else on the row: the next one.)
    return Set(row, static_cast<float>((static_cast<int>(std::lround(Of(now, row))) + 1) % n), now);
}
// Held: a slider goes with the line.
inline Change Hold(State& s, float x, const Values& now) {
    return s.sliding >= 0 ? Set(s.sliding, SlideValue(s.sliding, x), now) : Change{};
}
inline void Let(State& s) { s.sliding = -1; }
// The stick: up or down a row (way -1, 1), left or right changes it, the pick does what a pull on it would.
inline void StickRow(State& s, int way, const Values& now, bool any) {
    if (s.lit < 0) {
        s.lit = way > 0 ? 0 : kRows - 1;
        return;
    }
    for (int i = 0, row = s.lit; i < kRows; ++i) {
        row = (row + way + kRows) % kRows;
        if (Live(row, now, any)) {
            s.lit = row;
            return;
        }
    }
}
inline Change StickSide(const State& s, int way, const Values& now, bool any) {
    if (s.lit < 0 || s.lit >= kSettings || !Live(s.lit, now, any))
        return {};
    // (From a number of the files' own between two steps: to the next step that way.)
    const Range& r = kRange[s.lit];
    const float at = (Of(now, s.lit) - r.least) / r.step;
    const float to = way > 0 ? std::floor(at + 1e-3f) + 1.0f : std::ceil(at - 1e-3f) - 1.0f;
    return Set(s.lit, std::clamp(r.least + to * r.step, r.least, r.most), now);
}
inline Change StickPick(const State& s, const Values& now, bool any) {
    if (s.lit < 0 || !Live(s.lit, now, any))
        return {};
    if (s.lit == kRecenter)
        return {Do::kRecenter, s.lit, 0.0f};
    if (s.lit == kReset)
        return {Do::kReset, s.lit, 0.0f};
    const char* const* words = nullptr;
    const int n = Options(s.lit, &words);
    return n ? Set(s.lit, static_cast<float>((static_cast<int>(std::lround(Of(now, s.lit))) + 1) % n), now) : Change{};
}
inline void Apply(Choices& c, const Change& change) {
    if (change.what == Do::kSet && Good(change.row, change.value))
        c.set[change.row] = true, Of(c.value, change.row) = change.value;
    else if (change.what == Do::kReset)
        c = Choices{};
}

}  // namespace vrpanel
