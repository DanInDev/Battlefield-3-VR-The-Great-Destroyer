#pragma once
// The in-VR settings panel (#26): together mode's flat screen (the menus, the deploy screen) shows a "VR SETTINGS" tab at its top right; the menu
// pointer and the right trigger open it and change its rows there, in the headset, where nothing could be changed before. Each row is a weapon.txt
// line (the live file beside the DLL, re-read whenever it changes: skin.cpp ReadWeaponSelection), so a change takes at once and is kept for the next
// game, and the bench's `set` and a hand-edited file stay the same store. Engine-free: the rows, the layout on the picture, where a click lands, the
// values read from the file's text and the text edited. tools/vrsettingstest.cpp checks it; vrsettings.cpp draws it and takes the clicks.
//
// weapon.txt is read only as far as its first weaponwords::kTextMost bytes (ReadWeaponSelection's buffer): a row's line not yet in the file goes at its end when the file
// still fits in that, else at its top (where it is read, though a hand-made line at the very end may then fall past it).
// The panel reads a row as the mod does: any line containing its word (a "# hitpulse 0" comment too: the mod has no comments), the last such line winning,
// the number after the word; a line it can't read a number from is the mod's own default.

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "copybutton.h"
#include "weaponwords.h"

namespace vrsettings {

struct Row {
    const char* key;    // the weapon.txt word
    const char* label;  // as the panel says it
    int fallback;       // the mod's own value with no line
    std::vector<int> steps;  // the values a click goes through in turn; {0, 1} a switch
    int page = 0;            // the panel's page it's on (kPages)
    bool own = false;        // read by vrsettings::On or Value (vrsettings_draw.h), not by skin.cpp's reader: the key's its own word, none of the mod's others in it
    bool session = false;    // not in weapon.txt: the server's answer (copybutton.h), gone with the game
};

// The panel's pages (the owner, 2026-12-27: "other accessibility items such as the HUD elements").
inline constexpr const char* kPages[] = {"CONTROLS", "HUD", "COMFORT", "TEST"};
inline constexpr int kPageCount = 4;

inline const std::vector<Row>& Rows() {
    static const std::vector<Row> rows = {
        {"hitpulse", "Pulse when hit", 1, {0, 1}},
        {"gamerumble", "Game's rumble", 1, {0, 1}},
        {"menuwide", "Menus 16:9", 1, {0, 1}},
        {"steadyhands", "Steady hands", 1, {0, 1}},
        {"turnspeed", "Turn speed", 15, {5, 10, 15, 20, 30, 45, 60}},
        // The game's HUD, part by part (hudparts.h says which of its widgets each is), and whether the parts come by a gesture ([together] wrist_panels).
        {"panelgesture", "HUD by gesture", 1, {0, 1}, 1, true},
        {"panelmap", "Minimap", 1, {0, 1}, 1, true},
        {"panelammo", "Ammo and health", 1, {0, 1}, 1, true},
        {"panelscore", "Tickets and score", 1, {0, 1}, 1, true},
        {"panelflags", "Objective icons", 1, {0, 1}, 1, true},
        {"panelnames", "Names over people", 1, {0, 1}, 1, true},
        {"panelaimdot", "Crosshair", 1, {0, 1}, 1, true},
        {"panelhits", "Hit marker", 1, {0, 1}, 1, true},
        {"panelharm", "Damage direction", 1, {0, 1}, 1, true},
        {"panelpoints", "Points", 1, {0, 1}, 1, true},
        {"pointssecs", "Points: seconds shown", 4, {2, 3, 4, 5, 6, 8, 10, 15}, 1, true},  // (worldmarks.h Score::kShow)
        {"panelkills", "Kill feed", 1, {0, 1}, 1, true},
        {"panelsquad", "Squad list", 1, {0, 1}, 1, true},
        {"panelchat", "Chat", 1, {0, 1}, 1, true},
        // What dazzles or makes ill. (No line: bf3vr.ini's, FallbackOf.)
        {"panelflare", "Lens flares", 0, {0, 1}, 2, true},
        {"panelglare", "Lights' glare", 0, {0, 1}, 2, true},
        {"panelblur", "Suppression blur", 1, {0, 1}, 2, true},
        {"horizon", "Vehicles: level horizon", 0, {0, 25, 50, 75, 100}, 2},
        {"darkedge", "Vehicles: dark edge", 0, {0, 25, 50, 75, 100}, 2},
        // A bot that does what this player does, to see how the others see them (copybutton.h; docs/TOGETHER.md "A bot that copies you").
        {"panelmirror", "Copy of you", 0, {0, 1, 2}, 3, true, true},
        {"panelcopyfar", "Copy: metres away", 4, {2, 4, 8, 15, 40}, 3, true},
        {"panelcopyshoot", "Copy shoots too", 1, {0, 1}, 3, true},
    };
    return rows;
}

// The rows on a page, as indices into Rows().
inline std::vector<int> RowsOn(int page) {
    std::vector<int> out;
    for (size_t i = 0; i < Rows().size(); ++i)
        if (Rows()[i].page == page)
            out.push_back(static_cast<int>(i));
    return out;
}

inline bool IsSwitch(const Row& r) { return r.steps.size() == 2 && r.steps[0] == 0 && r.steps[1] == 1; }

inline std::string Says(const Row& r, int value) {
    if (r.session)
        return value >= 0 && value < copybutton::kStates ? copybutton::kSays[value] : "?";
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

// The mod's own test (ReadWeaponSelection's strstr): the key anywhere on the line.
inline bool LineHas(const std::string& line, const char* key) { return line.find(key) != std::string::npos; }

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

constexpr int kModDefault = -1000000;  // ValueIn's fallback argument unset: the row's own

// The row's value as the mod reads it: the last line containing its key within the part the mod reads (limit bytes), the number after the key; a line
// with no number gives what the mod then takes (a switch on, "turnspeed" bf3vr.ini's: fallback), a turn speed of 0 or less the same; no line, fallback.
// fallback: the row's own unless given (vrsettings.cpp passes bf3vr.ini's turn_speed for the turn speed).
inline int ValueIn(const std::string& text, const Row& r, size_t limit = weaponwords::kTextMost, int fallback = kModDefault) {
    const int none = fallback == kModDefault ? r.fallback : fallback;
    int value = none;
    for (const std::string& line : Lines(text.substr(0, limit))) {
        if (!LineHas(line, r.key))
            continue;
        const char* v = line.c_str() + line.find(r.key) + std::strlen(r.key);
        char* end = nullptr;
        const double n = std::strtod(v, &end);
        if (end == v)
            value = IsSwitch(r) ? 1 : none;  // (the mod's sscanf left its "on = 1" / speed 0)
        else if (IsSwitch(r))
            value = static_cast<int>(n) != 0 ? 1 : 0;
        else
            value = n > 0.0 ? static_cast<int>(n + 0.5) : n == 0.0 && !r.steps.empty() && r.steps[0] == 0 ? 0 : none;  // (0 a value of its own where a step)
    }
    return value;
}

// The file's text with the row set to value: the first line containing its key replaced (lines starting there within limit), every other line containing
// it left out (so the mod reads only this one), every other line as it was; with none, the line put at the end if the whole still fits in limit, else at
// the top. The file's own line ending kept.
inline std::string Set(const std::string& text, const Row& r, int value, size_t limit = weaponwords::kTextMost) {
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
        if (LineHas(line, r.key)) {
            if (!put && start < limit) {
                out += mine + nl;
                put = true;
            }
            continue;
        }
        out += line + nl;
    }
    if (!put)
        out = out.size() + mine.size() + nl.size() <= limit ? out + mine + nl : mine + nl + out;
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
    std::vector<Box> pages;  // the pages' names along its top
    std::vector<Box> rows;
    Box close;
};
constexpr float kRight = 0.985f, kTop = 0.02f, kTabW = 0.13f, kTabH = 0.045f, kPanelW = 0.30f, kRowH = 0.046f, kGap = 0.008f;

// rows: how many the page shown has.
inline Layout LayoutFor(size_t rows) {
    Layout l;
    l.tab = {kRight - kTabW, kTop, kRight, kTop + kTabH};
    const float top = l.tab.v1 + kGap;
    l.panel = {kRight - kPanelW, top, kRight, top + kGap + (kRowH + kGap) * static_cast<float>(rows + 2)};
    const float wide = (kPanelW - kGap) / kPageCount;
    for (int i = 0; i < kPageCount; ++i) {
        const float u = l.panel.u0 + kGap + wide * static_cast<float>(i);
        l.pages.push_back({u, top + kGap, u + wide - kGap, top + kGap + kRowH});
    }
    for (size_t i = 0; i <= rows; ++i) {
        const float v = top + kGap + (kRowH + kGap) * static_cast<float>(i + 1);
        const Box b = {l.panel.u0 + kGap, v, l.panel.u1 - kGap, v + kRowH};
        if (i < rows)
            l.rows.push_back(b);
        else
            l.close = b;
    }
    return l;
}

enum Hit { kPage0 = -10, kNothing = -3, kTab = -2, kClose = -1 };  // or a row's index on its page; kPage0 + i: page i's name
inline int HitAt(const Layout& l, bool open, float u, float v) {
    if (l.tab.In(u, v))
        return kTab;
    if (!open || !l.panel.In(u, v))
        return kNothing;
    for (size_t i = 0; i < l.pages.size(); ++i)
        if (l.pages[i].In(u, v))
            return kPage0 + static_cast<int>(i);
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
    int row = -1;  // a row clicked (its index on the page): set it to its next value
    int page = -1;  // a page's name clicked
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
        else if (hit >= kPage0 && hit < kPage0 + kPageCount)
            d.page = hit - kPage0;
    }
    d.take = p.mine && (down || p.down);
    if (!down && p.down)
        p.mine = false;
    p.down = down;
    return d;
}

}  // namespace vrsettings
