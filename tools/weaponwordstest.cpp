// weapon.txt's words (src/weaponwords.h) and the reader's chain (src/skin.cpp's ReadWeaponSelection), without the game:
//   w1  WordAt: a word found only where it stands alone (at the line's start or after a space, a tab or a sign; before a space, a number's point, a CR or
//       the line's end), never inside another word ("fxhold 1" has no "xhold") nor glued to one by an underscore (a clip's name: "sound bolt_xhold"),
//       the first standing alone after one inside it, a null line or word none
//   w2  the reader's chain, read from src\skin.cpp (run from the project folder): each handler's word in its order (std::strstr's way, WordAt's way, the
//       eye passes' table, the pose tries' table); every word's own line ("word 1") taken by its own handler, the first in the chain to find it; no word
//       with two handlers; the review's lines of 2026-11-25: "fxhold 1" the eye passes' A/B, "xhold 2" and "xhold 0" the test's X held
//   w3  the chain as it was before that review (xhold found std::strstr's way): "fxhold 1" taken by xhold, so w2 would have found it
//   w4  tools\weaponkeep.ps1's words never carried from the weapon.txt a film found ($wkOnce): filmtrigger and xhold among them (each acts at every read
//       with its line: one left over held X, or fired, again at every film write)
//   w5  the clips the mod plays (tools\gamesounds.cpp's g_cuts and g_modClips, each by the name sounds::Play takes: its part and its shape, a "generic"
//       one its part alone), each written as weapon.txt's "sound <clip>" line: none taken by a word read standing alone (the review of 2026-12-02: the
//       M98B's word "m98b" took "sound bolt_up_m98b" as "m98b 1", the clip never played and the M98B made the mod's; "scarh" the same with
//       "sound bolt_scarh"); every clip of a gun whose word is read standing alone taken by the sound handler. (The loose magazines' landing clips,
//       "..._loose", are taken by "loose", a word found std::strstr's way: said with the numbers, the reader's own since before this row.)
//   w6  a word's line with more words after its number (the review of lane-seat3-1202: "seatarms 1 any", the gunner's arms in any seat the player
//       controls): taken by its own handler, never by a word earlier in the chain found in what follows (skipped where the sources have no "seatarms")
//   w7  the base grip's switch (the magazine held by its base, lane-magbase-1209): "magbase 0" (magazines held only the old way), "magbase 1" and
//       "magbase 1 <split>" taken by its own handler (skipped where the sources have no "magbase")
//   w8  the base grip's default, off again since 0.1.23 (the owner, 2026-12-11: "it needs more work", for the polishing stage; on in 0.1.22):
//       skin.cpp's read with no "magbase" line off ("int magBase = 0;"), its reset with no weapon.txt off ("handmag::SetBaseGrip(false, 0.5f);"),
//       neither written on, and the word alone still on (its handler sets 1 before it reads the number) (skipped where the sources have no "magbase")
//   w12 the sights' four words (2026-12-16): "sightsline", "kobraline", "rx01lens" and "eotechline" lines each taken by their own handler; each as
//       kSightWordsOnByDefault has it (on since 2026-12-23) at the start, with no line and with weapon.txt gone (before, the last line read stayed in force
//       with the file gone)
//   w9  the shotguns' shells (2026-12-16): "shellcatch", "shelltest" and "shelllog" lines each taken by their own handler; the forgiving catch on with
//       no line ("int shellCatch = 1;") and with no weapon.txt; a test's scripted hand and its state's lines off with no line and with no weapon.txt,
//       set after the whole file is read and never by their line itself (before, the last "shelltest N" stayed in force with its line gone); both
//       shotguns' hands on their shells by turns ("shellmix", 2026-12-17) taken by its own handler, on with no line and with no weapon.txt
//   w10 the HUD in each eye's square ("hudeye"), on for everyone since 2026-12-22: skin.cpp's read with no line 1, the word alone 1, handed over at every read
//       (so a line taken away is the default again), on with no weapon.txt and as the mod starts (overlay.cpp) (skipped where the sources have no "hudeye")
//   w10r README.md's item on "hudeye 1": there; "off by default" in it exactly while the code has it off (src\skin.cpp and src\overlay.cpp); the main menu
//       after a mission named; and that the menus' mouse isn't moved with them (without the laser), with what to use instead (the review of 2026-12-16: whoever puts the word
//       on by default has to have this said to the players first) (skipped where the sources have no "hudeye"; w10 is the row above, where the shotguns'
//       shells' w9 came first)
//   w11 the game's loading screens whole in both eyes ("loadeye"), off till they've been filmed: skin.cpp's read with no line 0, the word alone 1, handed
//       over at every read, off with no weapon.txt; its lines taken by its own handler (skipped where the sources have no "loadeye")
//   w13 the look's other slots after a weapon switch ("aimslots", 2026-12-16): its lines, the test's second number with them, taken by its own handler; on
//       and no test at the start, with no line and with no weapon.txt; handed over at every read (skipped where the sources have no "aimslots")
//   w14 the hands on the guns' front grips ("fronthold", 2026-12-16): its lines taken by its own handler; as src/fronthold.h's constant has them at the
//       start, with no line and with no weapon.txt (skipped where the sources have no "fronthold")
//   w15 guns off the floor with every slot full ("floorswap", 2026-12-22), and the two words it goes with ("twoholsters", "floorgrab"): their lines each
//       taken by their own handler; each as its header has it with no line and with no weapon.txt, set after the whole file is read and said at its first
//       read (skipped where the sources have no "floorswap")
// Usage: weaponwordstest   (from the project folder: it reads src\skin.cpp, src\overlay.cpp, src\aim.cpp, tools\weaponkeep.ps1, tools\gamesounds.cpp and
// README.md)
// The exit code is the number of failed checks.

#include <algorithm>
#include <cctype>
#include <cstdarg>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>
#include <vector>

#include "../src/loadeye.h"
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
        // (Glued to a name by an underscore: a clip's, "<part>_<gun>", or a gun's word before one; one standing alone after them.)
        {"sound bolt_xhold", -1}, {"sound xhold_bolt", -1}, {"xhold_2", -1}, {"_xhold 2", -1}, {"sound bolt_xhold xhold 2", 17},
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
    Report("w1", "WordAt: a word only where it stands alone, never inside another (\"fxhold 1\" has no \"xhold\") nor glued on by an underscore "
                 "(\"sound bolt_xhold\"), the first alone after one inside",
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
    // (A word read by its own header, the namespace named as the word is: f2000base.h's Parse, floorswap.h's ParseWord; standing alone.)
    static const char* const kParses[] = {"::Parse(line, ", "::ParseWord(line, "};
    for (size_t at = from; at < to;) {
        const char* kParse = code.find(kParses[0], at) < code.find(kParses[1], at) ? kParses[0] : kParses[1];
        if (const size_t own = code.find(kParse, at); own < std::min({code.find(kStrstr, at), code.find(kWordAt, at), code.find(kWords, at), code.find(kTries, at), to})) {
            size_t name = own;
            while (name > at && (std::isalnum(static_cast<unsigned char>(code[name - 1])) || code[name - 1] == '_'))
                --name;
            chain.push_back({code.substr(name, own - name), true, lineOf(own)});
            at = own + std::strlen(kParse);
            continue;
        }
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
                                 "poserate", "heldtest", "dump", "f2000base", "lightmove", "nearslab", "scarhhook", "twoholsters", "floorgrab"};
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

// ---- w5: the clips' "sound" lines ----
struct Clip {
    std::string name, shape;
};
// The clips the mod plays (gamesounds' --list: each row of g_cuts and g_modClips, each name once), by the name sounds::Play takes (gamesounds'
// soundsName): "<part>_<shape>", a "generic" row's its part alone.
std::vector<Clip> ReadClips(const std::string& sounds) {
    std::vector<Clip> clips;
    for (const char* table : {"static const Cut g_cuts[] = {", "static const Cut g_modClips[] = {"}) {
        const size_t from = sounds.find(table);
        const size_t to = from == std::string::npos ? from : sounds.find("\n};", from);
        if (to == std::string::npos)
            continue;
        for (size_t at = sounds.find("\n    {\"", from); at != std::string::npos && at < to; at = sounds.find("\n    {\"", at + 1)) {
            const size_t p0 = at + 7, p1 = sounds.find('"', p0);                                     // its part
            const size_t s0 = p1 == std::string::npos ? p1 : sounds.find('"', p1 + 1);               // its shape's opening quote
            const size_t s1 = s0 == std::string::npos ? s0 : sounds.find('"', s0 + 1);
            if (s1 == std::string::npos || s1 > to || sounds.compare(p1, 3, "\", ") != 0)
                continue;
            const std::string part = sounds.substr(p0, p1 - p0), shape = sounds.substr(s0 + 1, s1 - s0 - 1);
            const std::string name = shape == "generic" ? part : part + "_" + shape;
            if (std::none_of(clips.begin(), clips.end(), [&](const Clip& c) { return c.name == name; }))
                clips.push_back({name, shape});
        }
    }
    return clips;
}

void RowClips(const std::string& code, const std::string& sounds) {
    const std::vector<Handler> chain = ReadChain(code);
    const std::vector<Clip> clips = ReadClips(sounds);
    const int sound = Own(chain, "sound");
    int alone = 0, guns = 0, gunsHeard = 0, other = 0;
    std::string aloneList, gunList, otherWords;
    for (const Clip& c : clips) {
        const int taker = Taker(chain, ("sound " + c.name).c_str());
        // A gun whose word the reader reads standing alone (its opt-in word: "scarh", "m98b"): its clips are the sound handler's.
        const int gunWord = Own(chain, c.shape.c_str());
        if (gunWord >= 0 && chain[gunWord].alone) {
            ++guns;
            gunsHeard += taker == sound;
            if (taker != sound) {
                char one[160];
                std::snprintf(one, sizeof(one), "%s\"sound %s\" by %s", gunList.empty() ? "" : ", ", c.name.c_str(), WordOf(chain, taker));
                gunList += one;
            }
        }
        if (taker == sound)
            continue;
        if (taker >= 0 && chain[taker].alone) {
            ++alone;
            char one[160];
            std::snprintf(one, sizeof(one), "%s\"sound %s\" by %s (line %d)", aloneList.empty() ? "" : ", ", c.name.c_str(), WordOf(chain, taker),
                          chain[taker].line);
            aloneList += one;
        } else {
            ++other;
            const std::string w = WordOf(chain, taker);
            if (otherWords.find(w) == std::string::npos)
                otherWords += otherWords.empty() ? w : ", " + w;
        }
    }
    // The review's lines: the M98B's and the SCAR-H's clips the sound handler's (where their tables have them: the M98B's from this branch on).
    const int m98b = Taker(chain, "sound bolt_up_m98b"), scarh = Taker(chain, "sound bolt_scarh");
    Report("w5", "the clips' \"sound <clip>\" lines: none taken by a word read standing alone; a gun's clips (its word read alone) the sound handler's",
           clips.size() >= 150 && sound >= 0 && alone == 0 && guns >= 4 && gunsHeard == guns && m98b == sound && scarh == sound,
           "%d clips read from tools\\gamesounds.cpp; the sound handler %s; %d taken by a word read standing alone%s%s; %d of %d clips of a gun with its word "
           "read alone the sound handler's%s%s; \"sound bolt_up_m98b\" by %s, \"sound bolt_scarh\" by %s; %d taken by a word found std::strstr's way (%s: "
           "not a gun's word, the reader's since before this row)",
           static_cast<int>(clips.size()), sound >= 0 ? "found" : "NOT found", alone, aloneList.empty() ? "" : ": ", aloneList.c_str(), gunsHeard, guns,
           gunList.empty() ? "" : "; not: ", gunList.c_str(), WordOf(chain, m98b), WordOf(chain, scarh), other, otherWords.empty() ? "none" : otherWords.c_str());
}

// ---- w6: a line with more words after its number ----
void RowMoreWords(const std::string& code) {
    const std::vector<Handler> chain = ReadChain(code);
    const int seat = Own(chain, "seatarms");
    if (seat < 0) {
        std::printf("%-4s %-5s %s\n", "w6", "SKIP", "no \"seatarms\" in these sources (main before the seat3 lane): nothing to check");
        return;
    }
    const char* const lines[] = {"seatarms 1 any", "seatarms 2 any", "seatarms 1", "seatarms 0 any"};
    int wrong = 0;
    std::string list;
    for (const char* line : lines) {
        const int taker = Taker(chain, line);
        if (taker != seat) {
            ++wrong;
            char one[128];
            std::snprintf(one, sizeof(one), "%s\"%s\" by %s", list.empty() ? "" : ", ", line, WordOf(chain, taker));
            list += one;
        }
    }
    Report("w6", "a word's line with more words after its number taken by its own handler: \"seatarms 1 any\" and the like by seatarms", wrong == 0,
           "%d of %d lines taken by another%s%s", wrong, static_cast<int>(sizeof(lines) / sizeof(lines[0])), list.empty() ? "" : ": ", list.c_str());
}

// ---- w7: the base grip's switch ----
void RowMagBase(const std::string& code) {
    const std::vector<Handler> chain = ReadChain(code);
    const int own = Own(chain, "magbase");
    if (own < 0) {
        std::printf("%-4s %-5s %s\n", "w7", "SKIP", "no \"magbase\" in these sources (main before the magbase lane): nothing to check");
        return;
    }
    const char* const lines[] = {"magbase 0", "magbase 1", "magbase 1 0.6", "magbase 1 0.35", "magbase 0 0.5"};
    int wrong = 0;
    std::string list;
    for (const char* line : lines) {
        const int taker = Taker(chain, line);
        if (taker != own) {
            ++wrong;
            char one[128];
            std::snprintf(one, sizeof(one), "%s\"%s\" by %s", list.empty() ? "" : ", ", line, WordOf(chain, taker));
            list += one;
        }
    }
    Report("w7", "the base grip's switch: \"magbase 0\", \"magbase 1\" and \"magbase 1 <split>\" taken by its own handler", wrong == 0,
           "%d of %d lines taken by another%s%s", wrong, static_cast<int>(sizeof(lines) / sizeof(lines[0])), list.empty() ? "" : ": ", list.c_str());
}

// ---- w8: the base grip's default ----
void RowMagBaseDefault(const std::string& code) {
    if (code.find("\"magbase\"") == std::string::npos) {
        std::printf("%-4s %-5s %s\n", "w8", "SKIP", "no \"magbase\" in these sources (main before the magbase lane): nothing to check");
        return;
    }
    const auto has = [&](const char* text) { return code.find(text) != std::string::npos; };
    const bool read = has("    int magBase = 0;") && !has("int magBase = 1;");
    const bool reset = has("handmag::SetBaseGrip(false, 0.5f);") && !has("handmag::SetBaseGrip(true, 0.5f);");
    const bool alone = has("magBase = 1;\n            sscanf_s(mb + 7, \"%d %f\", &magBase, &magBaseSplit);");
    Report("w8", "the base grip off by default again since 0.1.23: skin.cpp's read with no line off, its reset with no weapon.txt off, the word alone on",
           read && reset && alone, "the read's default off %d, the reset off %d, the word alone on %d", read, reset, alone);
}

// ---- w12: the sights' four words: as built in at the start, without their lines and without weapon.txt ----
void RowSightWords(const std::string& code) {
    struct Word {
        const char *word, *flag, *value;  // weapon.txt's, skin.cpp's flag, its reader's number
    };
    const Word words[] = {{"sightsline", "g_sightsLineAll", "sightsLine"}, {"kobraline", "g_kobraLine", "kobraLine"}, {"rx01lens", "g_rx01Lens", "rx01Lens"},
                          {"eotechline", "g_eotechLine", "eotechLine"}};
    const std::vector<Handler> chain = ReadChain(code);
    const size_t read = code.find("void ReadWeaponSelection() {"), gone = code.find("        lastWrite = {};\n        return;\n", read);
    const size_t end = code.find("\n}\n", read);
    const std::string none = read != std::string::npos && gone != std::string::npos ? code.substr(read, gone - read) : std::string();
    const std::string reader = read != std::string::npos && end != std::string::npos ? code.substr(read, end - read) : std::string();
    const auto times = [](const std::string& in, const std::string& text) {
        int n = 0;
        for (size_t at = in.find(text); at != std::string::npos; at = in.find(text, at + 1))
            ++n;
        return n;
    };
    int taken = 0, starts = 0, noLine = 0, set = 0, noFile = 0;
    std::string kept;  // (the words weapon.txt's going leaves on)
    for (const Word& w : words) {
        const std::string word = w.word, flag = w.flag, value = w.value;
        const int own = Own(chain, w.word);
        taken += own >= 0 && Taker(chain, (word + " 1").c_str()) == own && Taker(chain, (word + " 0").c_str()) == own && Taker(chain, word.c_str()) == own;
        starts += times(code, "std::atomic<bool> " + flag + "{kSightWordsOnByDefault};") == 1;
        noLine += times(reader, " " + value + " = kSightWordsOnByDefault") == 1 && times(reader, " " + value + " = ") == 1;
        set += times(reader, "if (" + flag + ".exchange(" + value + " != 0) != (" + value + " != 0))") == 1;
        const bool back = times(none, flag + ".store(kSightWordsOnByDefault, std::memory_order_relaxed);") == 1;
        noFile += back;
        if (!back)
            kept += (kept.empty() ? "" : ", ") + word;
    }
    const int all = static_cast<int>(sizeof(words) / sizeof(words[0]));
    Report("w12", "the sights' four words (sightsline, kobraline, rx01lens, eotechline): each on, by the one constant, at the start, with no line and with weapon.txt gone",
           taken == all && starts == all && noLine == all && set == all && noFile == all && times(code, "constexpr bool kSightWordsOnByDefault = true;") == 1,
           "of %d: their lines taken by their own handlers %d, by the constant at the start %d, with no line %d, set after the whole file is read %d, with no "
           "weapon.txt %d%s%s", all, taken, starts, noLine, set, noFile, kept.empty() ? "" : ", left as they were: ", kept.c_str());
}

// ---- w9: the shotguns' shells: the forgiving catch's default, a test's words off without their lines ----
void RowShells(const std::string& code) {
    const std::vector<Handler> chain = ReadChain(code);
    struct Line { const char* line; const char* word; };
    const Line lines[] = {{"shellcatch 0", "shellcatch"}, {"shellcatch 1", "shellcatch"}, {"shellcatch", "shellcatch"}, {"shelltest 0", "shelltest"},
                          {"shelltest 1", "shelltest"},   {"shelltest 5", "shelltest"},   {"shelllog 1", "shelllog"},
                          // (The 870's two hands, on its shells and on its fore-end, 2026-12-16: "pump870" never "pumpbyhand"'s, nor "shell870" another's.)
                          {"shell870 0", "shell870"},     {"shell870 1", "shell870"},     {"shell870", "shell870"},
                          {"pump870 0", "pump870"},       {"pump870 1", "pump870"},       {"pump870", "pump870"},
                          // (The M1014's hand on its shells: never the 870's word, nor it this one's.)
                          {"shell1014 0", "shell1014"},   {"shell1014 1", "shell1014"},   {"shell1014", "shell1014"},
                          // (Both hands by turns, 2026-12-17: "shellmix" never "shell870"'s or "shell1014"'s, nor they this one's.)
                          {"shellmix 0", "shellmix"},     {"shellmix 1", "shellmix"},     {"shellmix", "shellmix"},
                          {"pumpbyhand 1", "pumpbyhand"}};
    int wrong = 0;
    std::string list;
    for (const Line& l : lines) {
        const int own = Own(chain, l.word), taker = Taker(chain, l.line);
        if (own < 0 || taker != own) {
            ++wrong;
            char one[128];
            std::snprintf(one, sizeof(one), "%s\"%s\" by %s", list.empty() ? "" : ", ", l.line, WordOf(chain, taker));
            list += one;
        }
    }
    const auto has = [&](const char* text) { return code.find(text) != std::string::npos; };
    const size_t read = code.find("void ReadWeaponSelection() {"), gone = code.find("        lastWrite = {};\n        return;\n", read);
    const std::string none = read != std::string::npos && gone != std::string::npos ? code.substr(read, gone - read) : std::string();
    const auto reset = [&](const char* text) { return none.find(text) != std::string::npos; };
    const bool catchOn = has("    int shellCatch = 1;") && has("if (g_shellCatch.exchange(shellCatch != 0) != (shellCatch != 0)") &&
                         reset("g_shellCatch.store(true, std::memory_order_relaxed);");
    const bool testOff = has("    int shellTest = 0, shellLog = 0;") && has("if (g_shellTest.exchange(shellTest) != shellTest)") &&
                         has("    g_shellLog = shellLog != 0;") && reset("g_shellTest.store(0, std::memory_order_relaxed);") &&
                         reset("g_shellLog.store(false, std::memory_order_relaxed);");
    const bool sticky = has("g_shellTest = mode;") || has("g_shellLog = on != 0;");
    // (Their defaults the rows' two constants, with no line and with no file: tools/pumptest.cpp S4 and S8 have the rest.)
    const bool hands870 = has("    int shell870 = r870rows::kShellHoldFitted ? 1 : 0;") && has("    int pump870 = r870rows::kFrontHoldFitted ? 1 : 0;") &&
                          reset("g_shell870.store(r870rows::kShellHoldFitted, std::memory_order_relaxed);") &&
                          reset("g_pump870.store(r870rows::kFrontHoldFitted, std::memory_order_relaxed);");
    const bool hand1014 = has("    int shell1014 = m1014rows::kShellHoldFitted ? 1 : 0;") &&
                          reset("g_shell1014.store(m1014rows::kShellHoldFitted, std::memory_order_relaxed);");
    const bool mixOn = has("    int shellMix = 1;") && has("if (g_shellMix.exchange(shellMix != 0) != (shellMix != 0)") &&
                       reset("g_shellMix.store(true, std::memory_order_relaxed);");
    Report("w9", "the shotguns' shells: the forgiving catch on with no line and no file, a test's scripted hand and its lines off without theirs",
           wrong == 0 && catchOn && testOff && !sticky && hands870 && hand1014 && mixOn,
           "%d of %d lines taken by another%s%s; the catch on by default %d; shelltest and shelllog off without "
           "their lines %d, set by the line itself %d; the 870's two hands as their constants have them without theirs %d, the M1014's on its shells %d; "
           "both hands by turns on by default %d", wrong,
           static_cast<int>(sizeof(lines) / sizeof(lines[0])), list.empty() ? "" : ": ", list.c_str(), catchOn, testOff, sticky, hands870, hand1014, mixOn);
}

}  // namespace

// ---- w10: the HUD in each eye's square ----
void RowHudEyeDefault(const std::string& code, const std::string& overlay) {
    if (code.find("\"hudeye\"") == std::string::npos) {
        std::printf("%-4s %-5s %s\n", "w10", "SKIP", "no \"hudeye\" in these sources (main before the hudeye lane): nothing to check");
        return;
    }
    const auto times = [](const std::string& in, const char* text) {
        int n = 0;
        for (size_t at = in.find(text); at != std::string::npos; at = in.find(text, at + 1))
            ++n;
        return n;
    };
    const int on = times(code, " hudEye = 1;"), any = times(code, " hudEye = "), alone = times(code, "{\"hudeye\", &hudEye, 1}"),
              handed = times(code, "overlay::SetHudEye(hudEye);"), start = times(overlay, "std::atomic<int> g_hudEye{1};");
    const size_t read = code.find("void ReadWeaponSelection() {"), gone = code.find("        lastWrite = {};\n        return;\n", read);
    const int none = read != std::string::npos && gone != std::string::npos ? times(code.substr(read, gone - read), "overlay::SetHudEye(1)") : 0;
    Report("w10", "the HUD in each eye's square for everyone: skin.cpp's read with no \"hudeye\" line 1, the word alone 1, handed over at every read; on with no file and as the mod starts",
           on == 1 && any == 1 && alone == 1 && handed == 1 && none == 1 && start == 1, "1 with no line %d time(s) of %d, the word alone 1 %d, handed over %d, on with no file %d, at the start %d", on, any,
           alone, handed, none, start);
}

// ---- w10r: what README.md says of it ----
void RowHudEyeReadme(const std::string& code, const std::string& overlay, const std::string& readme) {
    if (code.find("\"hudeye\"") == std::string::npos) {
        std::printf("%-4s %-5s %s\n", "w10r", "SKIP", "no \"hudeye\" in these sources (main before the hudeye lane): nothing to check");
        return;
    }
    // Its item of the list, from its own "- **" to the next, the lines' breaks and indents one space each (the words may be wrapped anywhere).
    const size_t at = readme.find("`hudeye 1`");
    const size_t from = at == std::string::npos ? at : readme.rfind("\n- **", at), to = at == std::string::npos ? at : readme.find("\n- **", at);
    std::string item;
    if (from != std::string::npos)
        for (char c : readme.substr(from, to == std::string::npos ? to : to - from))
            if (c != '\n' && (c != ' ' || item.empty() || item.back() != ' '))
                item += c;
            else if (c == '\n' && !item.empty() && item.back() != ' ')
                item += ' ';
    const auto says = [&](const char* text) { return item.find(text) != std::string::npos; };
    const bool codeOff = code.find(" hudEye = 0;") != std::string::npos || overlay.find("std::atomic<int> g_hudEye{0};") != std::string::npos;
    // (With the menus' laser, vrmenu.cpp, the window shows the menu and the mouse finds its rows: it's without the laser that it doesn't.)
    const bool laser = !ReadText("src\\vrmenu.cpp").empty();
    const bool off = says("off by default"), menu = says("the main menu after a mission"),
               mouse = laser ? says("With `menulaser 0` the mouse doesn't move with the menus") : says("The mouse doesn't move with the menus"),
               instead = says("either stick") && says("**A**") && says("arrow keys") && says("Enter") && says("F8");
    Report("w10r", "README.md on \"hudeye 1\": off by default exactly while the code has it off; the main menu after a mission named; the menus' mouse not moved, and what to use instead",
           !item.empty() && off == codeOff && menu && mouse && instead, "%s; \"off by default\" %s, the code's %s; the main menu %s; the mouse %s; the stick and A, the arrow keys and Enter, and F8 %s",
           item.empty() ? "NO item names the word" : "its item read", off ? "said" : "not said", codeOff ? "off" : "on", menu ? "named" : "NOT named",
           mouse ? "said" : "NOT said", instead ? "said" : "NOT said");
}

// ---- w11: the game's loading screens whole in both eyes ----
void RowLoadEyeDefault(const std::string& code) {
    if (code.find("\"loadeye\"") == std::string::npos) {
        std::printf("%-4s %-5s %s\n", "w11", "SKIP", "no \"loadeye\" in these sources (main before the loadeye lane): nothing to check");
        return;
    }
    const auto times = [](const std::string& in, const char* text) {
        int n = 0;
        for (size_t at = in.find(text); at != std::string::npos; at = in.find(text, at + 1))
            ++n;
        return n;
    };
    const std::vector<Handler> chain = ReadChain(code);
    const int own = Own(chain, "loadeye");
    int wrong = 0;
    for (const char* line : {"loadeye 1", "loadeye 0", "loadeye", "  loadeye 1\r"})
        wrong += own < 0 || Taker(chain, line) != own;
    const int standard = times(code, " loadEye = loadeye::kOnByDefault;"), any = times(code, " loadEye = "), alone = times(code, "{\"loadeye\", &loadEye, 1}"),
              handed = times(code, "vr::SetLoadEye(loadEye != 0);");
    const size_t read = code.find("void ReadWeaponSelection() {"), gone = code.find("        lastWrite = {};\n        return;\n", read);
    const std::string none = read != std::string::npos && gone != std::string::npos ? code.substr(read, gone - read) : std::string();
    const int reset = times(none, "vr::SetLoadEye(loadeye::kOnByDefault);");
    Report("w11", "the loading screens whole in both eyes with no \"loadeye\" line and with no file (loadeye.h's kOnByDefault), the word alone 1, handed over at every read",
           wrong == 0 && loadeye::kOnByDefault && standard == 1 && any == 1 && alone == 1 && handed == 1 && reset == 1,
           "%d of 4 lines taken by another; the default with no line %d time(s) of %d, the word alone 1 %d, handed over %d, the default with no file %d", wrong, standard, any, alone, handed, reset);
}

// ---- w13: the look's other slots after a weapon switch ----
void RowAimSlots(const std::string& code, const std::string& aim) {
    if (code.find("\"aimslots\"") == std::string::npos) {
        std::printf("%-4s %-5s %s\n", "w13", "SKIP", "no \"aimslots\" in these sources (main before the aimslots lane): nothing to check");
        return;
    }
    const auto times = [](const std::string& in, const char* text) {
        int n = 0;
        for (size_t at = in.find(text); at != std::string::npos; at = in.find(text, at + 1))
            ++n;
        return n;
    };
    const std::vector<Handler> chain = ReadChain(code);
    const int own = Own(chain, "aimslots");
    int wrong = 0, lines = 0;
    for (const char* line : {"aimslots 0", "aimslots 1", "aimslots 0 1", "aimslots 1 1", "aimslots 1 2", "aimslots 1 3\r", "  aimslots"})
        wrong += own < 0 || Taker(chain, line) != own, ++lines;
    const int noLine = times(code, "    int aimSlots[2] = {1, 0};"), reads = times(code, "sscanf_s(as + 8, \"%d %d\", &aimSlots[0], &aimSlots[1]);"),
              uses = times(code, "aimSlots"), handed = times(code, "\n    aim::SetSlots(aimSlots[0] != 0, aimSlots[1]);"), start = times(aim, "std::atomic<int> g_slotsWord{1};");
    const size_t read = code.find("void ReadWeaponSelection() {"), gone = code.find("        lastWrite = {};\n        return;\n", read);
    const std::string none = read != std::string::npos && gone != std::string::npos ? code.substr(read, gone - read) : std::string();
    const int reset = times(none, "aim::SetSlots(true, 0);");
    Report("w13", "the look's other slots after a weapon switch on and no test with no \"aimslots\" line, with no file and at the start, handed over at every read",
           wrong == 0 && noLine == 1 && reads == 1 && uses == 5 && handed == 1 && start == 1 && reset == 1,
           "%d of %d lines taken by another; on with no line %d, both numbers read %d, handed over %d (its %d mentions), on at the start %d, with no file %d", wrong, lines,
           noLine, reads, handed, uses, start, reset);
}

// ---- w14: the hand on the guns' front grips ----
void RowFrontHold(const std::string& code) {
    if (code.find("\"fronthold\"") == std::string::npos) {
        std::printf("%-4s %-5s %s\n", "w14", "SKIP", "no \"fronthold\" in these sources (before 2026-12-16's front hands): nothing to check");
        return;
    }
    const std::vector<Handler> chain = ReadChain(code);
    const int own = Own(chain, "fronthold");
    int wrong = 0, lines = 0;
    for (const char* line : {"fronthold 0", "fronthold 1", "fronthold", "  fronthold 1\r"})
        wrong += own < 0 || Taker(chain, line) != own, ++lines;
    const auto has = [](const std::string& in, const char* text) { return in.find(text) != std::string::npos; };
    const size_t read = code.find("void ReadWeaponSelection() {"), gone = code.find("        lastWrite = {};\n        return;\n", read);
    const std::string none = read != std::string::npos && gone != std::string::npos ? code.substr(read, gone - read) : std::string();
    const bool start = has(code, "std::atomic<bool> g_frontHold{fronthold::kOnByDefault};"), noLine = has(code, "    int frontHold = fronthold::kOnByDefault ? 1 : 0;"),
               set = has(code, "if (g_frontHold.exchange(frontHold != 0) != (frontHold != 0)) {"),
               noFile = has(none, "g_frontHold.store(fronthold::kOnByDefault, std::memory_order_relaxed);");
    Report("w14", "the hands on the guns' front grips as src/fronthold.h's constant has them at the start, with no \"fronthold\" line and with no file", wrong == 0 && start && noLine && set && noFile,
           "%d of %d lines taken by another; at the start %d, with no line %d, set after the whole file is read %d, with no file %d", wrong, lines, start, noLine, set, noFile);
}

// ---- w15: guns off the floor with every slot full, and the two words it goes with ----
void RowFloorSwap(const std::string& code) {
    if (code.find("floorswap::ParseWord(line, ") == std::string::npos) {
        std::printf("%-4s %-5s %s\n", "w15", "SKIP", "no \"floorswap\" in these sources (before 2026-12-22): nothing to check");
        return;
    }
    const std::vector<Handler> chain = ReadChain(code);
    int wrong = 0, lines = 0;
    const auto own = [&](const char* word, std::initializer_list<const char*> each) {
        const int k = Own(chain, word);
        for (const char* line : each)
            wrong += k < 0 || Taker(chain, line) != k, ++lines;
    };
    own("floorswap", {"floorswap 0", "floorswap 1", "floorswap", "  floorswap 1\r", "floorswap 0 // the game's own swap"});
    own("floorgrab", {"floorgrab 0", "floorgrab 1", "floorgrab 2 1.2", "floorgrab"});
    own("twoholsters", {"twoholsters 0", "twoholsters 1", "twoholsters"});
    const auto has = [](const std::string& in, const char* text) { return in.find(text) != std::string::npos; };
    const size_t read = code.find("void ReadWeaponSelection() {"), gone = code.find("        lastWrite = {};\n        return;\n", read);
    const std::string none = read != std::string::npos && gone != std::string::npos ? code.substr(read, gone - read) : std::string();
    const bool noLine = has(code, "    int floorSwap = floorswap::kOnByDefault ? 1 : 0;") && has(code, "    int twoHolsters = twoholsters::kOnByDefault ? 1 : 0;") &&
                        has(code, "    floorgrab::Asked floorGrab;"),
               set = has(code, "if (floorswap::On() != (floorSwap != 0) || !s_floorSaid) {") && has(code, "floorswap::g_on.store(floorSwap != 0, std::memory_order_relaxed);"),
               noFile = has(none, "floorswap::g_on.store(floorswap::kOnByDefault, std::memory_order_relaxed);");
    Report("w15", "guns off the floor with every slot full, and the two words it goes with: their own lines, as their headers have them with no line and with no file",
           wrong == 0 && noLine && set && noFile, "%d of %d lines taken by another; with no line %d, set after the whole file is read %d, with no file %d", wrong, lines, noLine, set,
           noFile);
}

int main() {
    RowWordAt();
    const std::string code = ReadText("src\\skin.cpp"), keep = ReadText("tools\\weaponkeep.ps1"), sounds = ReadText("tools\\gamesounds.cpp");
    if (code.empty() || keep.empty() || sounds.empty()) {
        Report("w2", "the sources read (run from the project folder)", false, "src\\skin.cpp %s, tools\\weaponkeep.ps1 %s, tools\\gamesounds.cpp %s",
               code.empty() ? "not read" : "read", keep.empty() ? "not read" : "read", sounds.empty() ? "not read" : "read");
    } else {
        RowChain(code);
        RowKeep(keep);
        RowClips(code, sounds);
        RowMoreWords(code);
        RowMagBase(code);
        RowMagBaseDefault(code);
        RowSightWords(code);
        RowShells(code);
        RowHudEyeDefault(code, ReadText("src\\overlay.cpp"));
        RowHudEyeReadme(code, ReadText("src\\overlay.cpp"), ReadText("README-CAMPAIGN.md"));
        RowLoadEyeDefault(code);
        RowAimSlots(code, ReadText("src\\aim.cpp"));
        RowFrontHold(code);
        RowFloorSwap(code);
    }
    std::printf("%d of %d checks failed\n", g_failed, g_counted);
    return g_failed;
}
