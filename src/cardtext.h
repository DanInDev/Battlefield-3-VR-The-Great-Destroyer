#pragma once
// A card's words, "RIGHT TRIGGER: FIRE", set by Windows' own text drawing (tutorialdraw.cpp's CoverOf: Bahnschrift, else Segoe UI, else Arial) at the size the
// picture is painted: on one line where they fit it large enough, else the control over what it does, each line as large as fits (cardart.h kFont). What it
// does over two lines of one size where one would be too small to read (the tank's cabin's).

#include <windows.h>

#include <cmath>
#include <string>

#include "cardart.h"
#include "tutorialdraw.h"

namespace cardtext {

inline bool Line(const std::string& text, float most, float least, float perUnit, tutorialart::Cover& out) {
    for (float font = most; font >= least - 0.01f; font -= 1.0f) {
        tutorialart::Cover c;
        if (!tutorialdraw::CoverOf(text.c_str(), static_cast<int>(std::lround(font * perUnit)), FW_SEMIBOLD, static_cast<int>(std::lround(font * 0.045f * perUnit)), c))
            return false;
        if (c.w <= cardart::kWordsWide * perUnit) {
            out = std::move(c);
            return true;
        }
    }
    return false;
}
constexpr float kLeastFont = 24.0f;  // under it a line doesn't fit: the card says only the control
// Two lines of one size, broken at the space that leaves them the most alike in length.
inline bool TwoLines(const std::string& text, float perUnit, tutorialart::Cover (&out)[cardart::kMostLines]) {
    size_t cut = std::string::npos, best = text.size();
    for (size_t i = text.find(' '); i != std::string::npos; i = text.find(' ', i + 1))
        if (const size_t longer = (std::max)(i, text.size() - i - 1); longer < best)
            cut = i, best = longer;
    if (cut == std::string::npos)
        return false;
    const std::string one = text.substr(0, cut), two = text.substr(cut + 1);
    for (float font = cardart::kFontOneLine; font >= kLeastFont - 0.01f; font -= 1.0f)
        if (Line(one, font, font, perUnit, out[1]) && Line(two, font, font, perUnit, out[2]))
            return true;
    return false;
}
inline bool Make(const char* name, const char* words, float perUnit, cardart::Text& t) {
    t = {};
    if (!words || !*words) {
        t.lines = Line(name, cardart::kFont, kLeastFont, perUnit, t.line[0]) ? 1 : 0;
        return t.lines == 1;
    }
    if (Line(std::string(name) + ": " + words, cardart::kFont, cardart::kFontOneLine, perUnit, t.line[0])) {
        t.lines = 1;
        return true;
    }
    if (!Line(name, cardart::kFont * 0.89f, kLeastFont, perUnit, t.line[0]))
        return false;
    t.lines = Line(words, cardart::kFont, kLeastFont, perUnit, t.line[1]) ? 2 : TwoLines(words, perUnit, t.line) ? 3 : 1;
    return t.lines >= 2;
}

}  // namespace cardtext
