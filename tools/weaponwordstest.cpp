// weapon.txt's words (src/weaponwords.h) and the reader's chain (src/skin.cpp's ReadWeaponSelection), without the game:
//   w1  WordAt: a word found only where it stands alone (at the line's start or after a space, a tab or a sign; before a space, a number's point, a CR or
//       the line's end), never inside another word ("fxhold 1" has no "xhold"), the first standing alone after one inside it, a null line or word none
//   w2  the reader's chain, read from src\skin.cpp (run from the project folder): each handler's word in its order (std::strstr's way, WordAt's way, the
//       eye passes' table, the pose tries' table); every word's own line ("word 1") taken by its own handler, the first in the chain to find it; no word
//       with two handlers; the review's lines of 2026-11-25: "fxhold 1" the eye passes' A/B, "xhold 2" and "xhold 0" the test's X held
//   w3  the chain as it was before that review (xhold found std::strstr's way): "fxhold 1" taken by xhold, so w2 would have found it
//   w4  tools\weaponkeep.ps1's words never carried from the weapon.txt a film found ($wkOnce): filmtrigger and xhold among them (each acts at every read
//       with its line: one left over held X, or fired, again at every film write)
// Usage: weaponwordstest   (from the project folder: it reads src\skin.cpp and tools\weaponkeep.ps1)
// The exit code is the number of failed checks.

#include <algorithm>
#include <cstdarg>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../src/weaponwords.h"

namespace {

int g_failed = 0, g_counted = 0;

void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[4096];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-4s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted;
    g_failed += !pass;
}

std::string ReadText(const char* path) {
    std::string text;
    FILE* f = nullptr;
    if (fopen_s(&f, path, "rb") != 0 || !f)
        return text;
    char buffer[65536];
    for (size_t n; (n = std::fread(buffer, 1, sizeof(buffer), f)) > 0;)
        text.append(buffer, n);
    std::fclose(f);
    std::string out;  // (CRs out: the source's lines as the compiler reads them)
    out.reserve(text.size());
    for (char c : text)
        if (c != '\r')
            out += c;
    return out;
}

// ---- w1: WordAt ----
long At(const char* line, const char* word) {
    const char* at = weaponwords::WordAt(line, word);
    return at ? static_cast<long>(at - line) : -1;
}
void RowWordAt() {
    struct Case {
        const char* line;
        long at;  // where "xhold" stands alone, -1 nowhere
    };
    const Case cases[] = {
        {"xhold 2", 0},        {"xhold", 0},          {"xhold\r", 0},      {"  xhold\t0.5", 2},   {"-xhold 1", 1},       {"fxhold 1", -1},
        {"fxhold", -1},        {"xholds 1", -1},      {"xhold2", -1},      {"1xhold 2", -1},      {"fxhold 1 xhold 2", 9}, {"fxholdxhold 2", -1},
        {"standin 1 -70", -1}, {"", -1},
    };
    int wrong = 0;
    std::string list;
    for (const Case& c : cases) {
        const long got = At(c.line, "xhold");
        if (got != c.at) {
            ++wrong;
            char one[96];
            std::snprintf(one, sizeof(one), "%s\"%s\" at %ld (wanted %ld)", list.empty() ? "" : ", ", c.line, got, c.at);
            list += one;
        }
    }
    const bool nulls = !weaponwords::WordAt(nullptr, "xhold") && !weaponwords::WordAt("xhold 2", "") && !weaponwords::WordAt("xhold 2", nullptr);
    Report("w1", "WordAt: a word only where it stands alone, never inside another (\"fxhold 1\" has no \"xhold\"), the first alone after one inside",
           wrong == 0 && nulls, "%d of %d lines found wrong%s%s; a null line, an empty or null word: %s", wrong, static_cast<int>(sizeof(cases) / sizeof(cases[0])),
           list.empty() ? "" : ": ", list.c_str(), nulls ? "none found" : "FOUND");
}

// ---- w2, w3: the reader's chain ----
struct Handler {
    std::string word;
    bool alone = false;  // found by WordAt (standing alone), else std::strstr's way
    int line = 0;        // in src\skin.cpp
};

// Each handler of ReadWeaponSelection's chain in its order, from the loop over the file's lines to the generic tail (the "watch" and "pass" lines, which
// take whatever is left). The chain's ways of finding a word: std::strstr(line, "word"), weaponwords::WordAt(line, "word"), the eye passes' table
// (Word words[]: each name by std::strstr), the pose tries' table (kTries: each by std::strstr).
std::vector<Handler> ReadChain(const std::string& code) {
    std::vector<Handler> chain;
    const size_t fn = code.find("void ReadWeaponSelection()");
    if (fn == std::string::npos)
        return chain;
    const size_t from = code.find("for (char* line = text; line && *line;)", fn);
    const size_t to = from == std::string::npos ? std::string::npos : code.find("watch |= std::strstr(line, \"watch\")", from);
    if (from == std::string::npos || to == std::string::npos)
        return chain;
    auto lineOf = [&](size_t at) { return 1 + static_cast<int>(std::count(code.begin(), code.begin() + static_cast<std::ptrdiff_t>(at), '\n')); };
    auto quoted = [&](size_t at, std::string& word) {  // the string literal starting at at (its opening quote): its end, or npos
        if (at >= code.size() || code[at] != '"')
            return std::string::npos;
        const size_t end = code.find('"', at + 1);
        if (end == std::string::npos)
            return end;
        word = code.substr(at + 1, end - at - 1);
        return end + 1;
    };
    // A table's names, in order: each string literal from its opening brace to its "};".
    auto table = [&](size_t open, bool firstOfEach) {
        const size_t close = code.find("};", open);
        size_t at = open;
        while (at < close) {
            const size_t q = firstOfEach ? code.find("{\"", at) : code.find('"', at);
            if (q == std::string::npos || q >= close)
                break;
            std::string word;
            const size_t end = quoted(firstOfEach ? q + 1 : q, word);
            if (end == std::string::npos)
                break;
            chain.push_back({word, false, lineOf(q)});
            at = end;
        }
        return close == std::string::npos ? close : close + 2;
    };
    static const char* const kStrstr = "std::strstr(line, \"";
    static const char* const kWordAt = "WordAt(line, \"";
    static const char* const kWords = "const Word words[] = {";
    static const char* const kTries = "kTries[camera::kPoseTryCount] = {";
    for (size_t at = from; at < to;) {
        const size_t s = code.find(kStrstr, at), w = code.find(kWordAt, at), t = code.find(kWords, at), p = code.find(kTries, at);
        const size_t next = std::min(std::min(s, w), std::min(t, p));
        if (next == std::string::npos || next >= to)
            break;
        if (next == s || next == w) {
            const bool alone = next == w;
            std::string word;
            const size_t end = quoted(next + std::strlen(alone ? kWordAt : kStrstr) - 1, word);
            if (end == std::string::npos)
                break;
            chain.push_back({word, alone, lineOf(next)});
            at = end;
        } else {
            at = table(next + std::strlen(next == t ? kWords : kTries) - 1, next == t);
            if (at == std::string::npos)
                break;
        }
    }
    return chain;
}

// The handler that takes a line: the first in the chain to find its word, -1 none.
int Taker(const std::vector<Handler>& chain, const char* line) {
    for (size_t k = 0; k < chain.size(); ++k)
        if (chain[k].alone ? weaponwords::WordAt(line, chain[k].word.c_str()) != nullptr : std::strstr(line, chain[k].word.c_str()) != nullptr)
            return static_cast<int>(k);
    return -1;
}
int Own(const std::vector<Handler>& chain, const char* word) {
    for (size_t k = 0; k < chain.size(); ++k)
        if (chain[k].word == word)
            return static_cast<int>(k);
    return -1;
}
const char* WordOf(const std::vector<Handler>& chain, int k) {
    return k >= 0 && k < static_cast<int>(chain.size()) ? chain[k].word.c_str() : "nothing";
}

void RowChain(const std::string& code) {
    const std::vector<Handler> chain = ReadChain(code);
    // The words every build of the chain has had since the review (each kind of handler among them).
    const char* const known[] = {"bodystereo", "filmtrigger", "xhold", "standin", "fxhold", "hudscale", "forceheadless", "stretchcheck", "posefilter",
                                 "poserate", "heldtest", "dump"};
    int missing = 0;
    std::string missed;
    for (const char* k : known)
        if (Own(chain, k) < 0) {
            ++missing;
            missed += missed.empty() ? k : std::string(", ") + k;
        }
    const int xh = Own(chain, "xhold"), fx = Own(chain, "fxhold");
    const bool xholdAlone = xh >= 0 && chain[xh].alone;
    // Every word's own line taken by its own handler; no word with two handlers.
    int wrong = 0, twice = 0;
    std::string wrongList, twiceList;
    for (size_t k = 0; k < chain.size(); ++k) {
        const int own = Own(chain, chain[k].word.c_str());
        if (own != static_cast<int>(k)) {
            ++twice;
            char one[128];
            std::snprintf(one, sizeof(one), "%s%s (lines %d and %d)", twiceList.empty() ? "" : ", ", chain[k].word.c_str(), chain[own].line, chain[k].line);
            twiceList += one;
            continue;
        }
        const std::string line = chain[k].word + " 1";
        const int taker = Taker(chain, line.c_str());
        if (taker != own) {
            ++wrong;
            char one[160];
            std::snprintf(one, sizeof(one), "%s\"%s\" (line %d) taken by %s (line %d)", wrongList.empty() ? "" : ", ", line.c_str(), chain[k].line,
                          WordOf(chain, taker), taker >= 0 ? chain[taker].line : 0);
            wrongList += one;
        }
    }
    const int fxTaker = Taker(chain, "fxhold 1"), xhTaker = Taker(chain, "xhold 2"), xhStop = Taker(chain, "xhold 0");
    Report("w2", "the reader's chain: every word's own line taken by its own handler, none with two; \"fxhold 1\" the eye passes', \"xhold 2\" the test's X held",
           chain.size() >= 150 && missing == 0 && xholdAlone && wrong == 0 && twice == 0 && fx >= 0 && fxTaker == fx && xh >= 0 && xhTaker == xh && xhStop == xh,
           "%d handlers read from src\\skin.cpp (xhold %s); %d known words missing%s%s; %d lines taken by another%s%s; %d words with two handlers%s%s; "
           "\"fxhold 1\" by %s, \"xhold 2\" by %s, \"xhold 0\" by %s",
           static_cast<int>(chain.size()), xh < 0 ? "not found" : xholdAlone ? "found standing alone" : "found std::strstr's way", missing,
           missed.empty() ? "" : ": ", missed.c_str(), wrong, wrongList.empty() ? "" : ": ", wrongList.c_str(), twice, twiceList.empty() ? "" : ": ",
           twiceList.c_str(), WordOf(chain, fxTaker), WordOf(chain, xhTaker), WordOf(chain, xhStop));

    // w3: the chain as it was (xhold by std::strstr, early): the eye passes' A/B taken by the test's X held.
    std::vector<Handler> old = chain;
    for (Handler& h : old)
        if (h.word == "xhold")
            h.alone = false;
    const int oldFx = Taker(old, "fxhold 1");
    int oldWrong = 0;
    for (size_t k = 0; k < old.size(); ++k)
        if (Own(old, old[k].word.c_str()) == static_cast<int>(k) && Taker(old, (old[k].word + " 1").c_str()) != static_cast<int>(k))
            ++oldWrong;
    Report("w3", "the chain as it was before the review (xhold std::strstr's way): \"fxhold 1\" taken by the test's X held, the one line taken by another",
           xh >= 0 && oldFx == xh && oldWrong == 1, "\"fxhold 1\" by %s; %d lines taken by another", WordOf(old, oldFx), oldWrong);
}

// ---- w4: the film scripts' words never carried ----
void RowKeep(const std::string& keep) {
    const size_t at = keep.find("$wkOnce = @(");
    const size_t end = at == std::string::npos ? at : keep.find(')', at);
    const std::string list = at == std::string::npos || end == std::string::npos ? std::string() : keep.substr(at, end - at + 1);
    const bool film = list.find("'filmtrigger'") != std::string::npos, x = list.find("'xhold'") != std::string::npos;
    Report("w4", "tools\\weaponkeep.ps1: filmtrigger and xhold never carried from the weapon.txt a film found ($wkOnce)", !list.empty() && film && x,
           "%s; filmtrigger %s, xhold %s", list.empty() ? "no $wkOnce line read" : list.c_str(), film ? "in it" : "NOT in it", x ? "in it" : "NOT in it");
}

}  // namespace

int main() {
    RowWordAt();
    const std::string code = ReadText("src\\skin.cpp"), keep = ReadText("tools\\weaponkeep.ps1");
    if (code.empty() || keep.empty()) {
        Report("w2", "the sources read (run from the project folder)", false, "src\\skin.cpp %s, tools\\weaponkeep.ps1 %s", code.empty() ? "not read" : "read",
               keep.empty() ? "not read" : "read");
    } else {
        RowChain(code);
        RowKeep(keep);
    }
    std::printf("%d of %d checks failed\n", g_failed, g_counted);
    return g_failed;
}
