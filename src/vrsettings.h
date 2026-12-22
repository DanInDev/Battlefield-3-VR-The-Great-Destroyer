#pragma once
// The in-VR settings panel (#26): together mode's flat screen (the menus, the deploy screen) shows a "VR SETTINGS" tab at its top right; the menu
// pointer and the right trigger open it and change its rows there, in the headset, where nothing could be changed before. Each row is a weapon.txt
// line (the live file beside the DLL, re-read whenever it changes: skin.cpp ReadWeaponSelection), so a change takes at once and is kept for the next
// game, and the bench's `set` and a hand-edited file stay the same store. Engine-free: the rows, the layout on the picture, where a click lands, the
// values read from the file's text and the text edited. tools/vrsettingstest.cpp checks it; vrsettings.cpp draws it and takes the clicks.
//
// weapon.txt is read only as far as its first 1023 bytes (ReadWeaponSelection's buffer): a row's line not yet in the file goes in at its top, never at
// its end, so it is always read.

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace vrsettings {

struct Row {
    const char* key;    // the weapon.txt word
    const char* label;  // as the panel says it
    int fallback;       // the mod's own value with no line
    std::vector<int> steps;  // the values a click goes through in turn; {0, 1} a switch
};

inline const std::vector<Row>& Rows() {
    static const std::vector<Row> rows = {
        {"hitpulse", "Pulse when hit", 1, {0, 1}},
        {"gamerumble", "Game's rumble", 1, {0, 1}},
        {"menuwide", "Menus 16:9", 1, {0, 1}},
        {"steadyhands", "Steady hands", 1, {0, 1}},
        {"turnspeed", "Turn speed", 15, {5, 10, 15, 20, 30, 45, 60}},
    };
    return rows;
}

inline bool IsSwitch(const Row& r) { return r.steps.size() == 2 && r.steps[0] == 0 && r.steps[1] == 1; }

inline std::string Says(const Row& r, int value) {
    if (IsSwitch(r))
        return value ? "ON" : "OFF";
    return std::to_string(value);
}

// The next value a click gives: the step after the one now (or after the nearest below it), round to the first.
inline int Next(const Row& r, int value) {
    for (size_t i = 0; i < r.steps.size(); ++i)
        if (r.steps[i] > value)
            return r.steps[i];
    return r.steps.empty() ? value : r.steps[0];
}

// A line's first word is key (the rest its value): ReadWeaponSelection's strstr finds a key anywhere on a line, but the panel only counts and edits
// lines that start with it, followed by a space or the line's end.
inline bool LineIs(const std::string& line, const char* key) {
    size_t at = 0;
    while (at < line.size() && (line[at] == ' ' || line[at] == '\t'))
        ++at;
    const size_t n = std::strlen(key);
    return line.compare(at, n, key) == 0 && (at + n == line.size() || line[at + n] == ' ' || line[at + n] == '\t' || line[at + n] == '\r');
}

inline std::vector<std::string> Lines(const std::string& text) {
    std::vector<std::string> out;
    size_t from = 0;
    while (from <= text.size()) {
        const size_t nl = text.find('\n', from);
        if (nl == std::string::npos) {
            if (from < text.size())
                out.push_back(text.substr(from));
            break;
        }
        out.push_back(text.substr(from, nl - from));
        from = nl + 1;
    }
    return out;
}

// The row's value as the file has it: the first line that starts with its key within the part the mod reads (limit bytes), else its fallback.
inline int ValueIn(const std::string& text, const Row& r, size_t limit = 1023) {
    const std::string read = text.substr(0, limit);
    for (const std::string& line : Lines(read)) {
        if (!LineIs(line, r.key))
            continue;
        const char* v = line.c_str() + line.find(r.key) + std::strlen(r.key);
        char* end = nullptr;
        const long n = std::strtol(v, &end, 10);
        return end == v ? r.fallback : static_cast<int>(n);
    }
    return r.fallback;
}

// The file's text with the row set to value: its first line (within limit) replaced, other lines of the key left out (so the mod reads one), every other
// line as it was; with none, the line put at the top. The file's own line ending kept.
inline std::string Set(const std::string& text, const Row& r, int value, size_t limit = 1023) {
    const bool crlf = text.find("\r\n") != std::string::npos;
    const std::string nl = crlf ? "\r\n" : "\n";
    const std::string mine = std::string(r.key) + " " + std::to_string(value);
    std::string out;
    bool put = false;
    size_t at = 0;
    for (std::string line : Lines(text)) {
        const size_t start = at;
        at += line.size() + 1;
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (LineIs(line, r.key)) {
            if (!put && start < limit) {
                out += mine + nl;
                put = true;
            }
            continue;
        }
        out += line + nl;
    }
    if (!put)
        out = mine + nl + out;
    return out;
}

// ---- On the picture (fractions of its width and height: u from the left, v from the top) ----

struct Box {
    float u0 = 0, v0 = 0, u1 = 0, v1 = 0;
    bool In(float u, float v) const { return u >= u0 && u <= u1 && v >= v0 && v <= v1; }
};
struct Layout {
    Box tab;              // "VR SETTINGS", always there on the flat screen
    Box panel;            // the open panel under it
    std::vector<Box> rows;
    Box close;
};
constexpr float kRight = 0.985f, kTop = 0.02f, kTabW = 0.13f, kTabH = 0.045f, kPanelW = 0.30f, kRowH = 0.06f, kGap = 0.008f;

inline Layout LayoutFor(size_t rows) {
    Layout l;
    l.tab = {kRight - kTabW, kTop, kRight, kTop + kTabH};
    const float top = l.tab.v1 + kGap;
    l.panel = {kRight - kPanelW, top, kRight, top + kGap + (kRowH + kGap) * static_cast<float>(rows + 1)};
    for (size_t i = 0; i < rows; ++i) {
        const float v = top + kGap + (kRowH + kGap) * static_cast<float>(i);
        l.rows.push_back({l.panel.u0 + kGap, v, l.panel.u1 - kGap, v + kRowH});
    }
    const float v = top + kGap + (kRowH + kGap) * static_cast<float>(rows);
    l.close = {l.panel.u0 + kGap, v, l.panel.u1 - kGap, v + kRowH};
    return l;
}

enum Hit { kNothing = -3, kTab = -2, kClose = -1 };  // or a row's index
inline int HitAt(const Layout& l, bool open, float u, float v) {
    if (l.tab.In(u, v))
        return kTab;
    if (!open || !l.panel.In(u, v))
        return kNothing;
    for (size_t i = 0; i < l.rows.size(); ++i)
        if (l.rows[i].In(u, v))
            return static_cast<int>(i);
    return l.close.In(u, v) ? kClose : kNothing;
}

// A press of the trigger on the flat screen: the panel's (true: the game never sees it, nor its release) when it lands on the tab or, open, anywhere on
// the panel; what it does then. A press that started on the game's picture stays the game's till it's let go.
struct Press {
    bool down = false;
    bool mine = false;
};
struct Did {
    bool take = false;  // the game doesn't get this press or release
    bool toggleOpen = false;
    bool close = false;
    int row = -1;  // a row clicked: set it to its next value
};
inline Did Step(Press& p, bool down, const Layout& l, bool open, bool shown, float u, float v) {
    Did d;
    if (down && !p.down) {
        const int hit = shown ? HitAt(l, open, u, v) : kNothing;
        p.mine = hit != kNothing || (shown && open && l.panel.In(u, v));
        if (hit == kTab)
            d.toggleOpen = true;
        else if (hit == kClose)
            d.close = true;
        else if (hit >= 0)
            d.row = hit;
    }
    d.take = p.mine && (down || p.down);
    if (!down && p.down)
        p.mine = false;
    p.down = down;
    return d;
}

}  // namespace vrsettings
