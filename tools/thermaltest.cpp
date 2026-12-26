// The thermal picture in a night scope's glass (src/thermallook.h, src/thermalview.cpp, docs/research/thermal.md) without the game:
//   t1  the words: "thermal" alone 2, 0 to 2, clamped; each word only where it starts its line and stands alone; the last line wins; a line gone is the
//       built-in, the look 2; CRLF; all of the text there is
//   t2  skin.cpp's chain: each of the words' lines taken by their own skip and by nothing before it; no other word's line taken by it; the text read
//       whole before the chain's loop writes into it
//   t3  the environment written: only the listed bytes change; FLIRData added, or the game's own overwritten; anything not as measured refused with
//       nothing written; no fog, or the game's own
//   t4  the tone map's curve and its inverse, both filmic kinds
//   t5  the look against the game's own flir colour table (build\thermal\flir_table.bin; SKIP without it) and the shader's text against its C++ twin
//   t6  the lens shader without THERMAL is byte for byte the one compiled without the look's block; both thermal ones compile
//   t7  pictures through the real lens shader on a software graphics card (WARP), as the eye sees them after its tone map: build\thermal\*.png, to LOOK at
//   t8  numbers off those pictures: warm men against what's round them, in shadow and half hidden; a cold man and a bush not hot; the world dark but
//       readable; the same glass at any exposure of the eye; dark where the glass is dark; no picture of numbers that aren't
//   t9  the look on a picture with no heat in it, and look 1 on one with heat: neither ugly; purple light not taken for heat where no key can be; which
//       look a glass has from its raising on, and how dark its first frames are
//   t10 the night sight: which draw it is (none of the other sights'), its power on each gun, its cross
//   t11 the wiring, read from src
//   t12 the game's own thermal environment passed over for one blend of them, and put back; none other's touched; from the glass till the zoom's end
// Usage: thermaltest        (from the project's folder or the worktree). The exit code is the number of failed checks.
//        thermaltest cost   what the four lens shaders take on this computer's own graphics card (no check: a number to read; nobody in the headset)

#include <windows.h>
#include <d3d11.h>
#include <d3d11shader.h>
#include <d3dcompiler.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <limits>
#include <map>
#include <string>
#include <vector>

#include "../src/gunshaders.h"
#include "../src/irnvsight.h"
#include "../src/moresights.h"
#include "../src/thermallook.h"
#include "dimaview.h"

namespace {

int g_failed = 0, g_counted = 0, g_skipped = 0;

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
void Skip(const char* id, const char* what) {
    std::printf("%-4s SKIP  %s\n", id, what);
    ++g_skipped;
}

// ---- The project's files ----
bool SlurpFile(const std::string& path, std::string& out, bool text = true) {
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "rb") || !f)
        return false;
    out.clear();
    char buffer[65536];
    for (size_t n; (n = std::fread(buffer, 1, sizeof(buffer), f)) > 0;)
        out.append(buffer, n);
    std::fclose(f);
    if (text)
        out.erase(std::remove(out.begin(), out.end(), '\r'), out.end());
    return true;
}
std::string BuildFolder() {  // where this program is
    char self[MAX_PATH] = {};
    const DWORD n = GetModuleFileNameA(nullptr, self, MAX_PATH);
    std::string dir(self, n);
    const size_t at = dir.find_last_of("\\/");
    return at == std::string::npos ? std::string() : dir.substr(0, at + 1);
}
bool SlurpSource(const char* relative, std::string& out) {
    return SlurpFile(BuildFolder() + "..\\" + relative, out) || SlurpFile(relative, out);
}
bool Has(const std::string& text, const char* what) { return text.find(what) != std::string::npos; }
int Count(const std::string& text, const char* what) {
    int n = 0;
    for (size_t at = text.find(what); at != std::string::npos; at = text.find(what, at + 1))
        ++n;
    return n;
}
// The body of the function whose first line this is, to the next line that is only "}".
std::string Body(const std::string& text, const char* first) {
    const size_t at = text.find(first);
    if (at == std::string::npos)
        return {};
    const size_t end = text.find("\n}\n", at);
    return text.substr(at, end == std::string::npos ? end : end - at);
}

// ---- t1 ----
void Words() {
    struct Case {
        const char* text;
        thermallook::Words want;
    };
    const auto w = [](int look, float gain = 1.0f, bool force = false, int color = 0, bool fog = false, bool log = false, bool eyes = true) {
        thermallook::Words v;
        v.look = look, v.gain = gain, v.force = force, v.color = color, v.fog = fog, v.log = log, v.eyes = eyes;
        return v;
    };
    const int none = thermallook::kBuiltIn;
    const Case cases[] = {
        {"thermal", w(2)},
        {"thermal 0", w(0)},
        {"thermal 1", w(1)},
        {"thermal 2", w(2)},
        {"thermal 9", w(2)},
        {"thermal -3", w(0)},
        {"thermal\t1\r\n", w(1)},
        {"thermal\r\n", w(2)},
        {"  thermal 1 (a try)", w(1)},
        {"", w(none)},
        {"standin 0\nstreamview 1\n", w(none)},
        {"thermalgain 2\n", w(none, 2.0f)},
        {"thermalgain 0.01\n", w(none, 0.1f)},
        {"thermalgain 100\n", w(none, 10.0f)},
        {"thermalgain nan\n", w(none, 1.0f)},
        {"thermalforce 1\n", w(none, 1.0f, true)},
        {"thermalforce\n", w(none, 1.0f, true)},
        {"thermalforce 1\nthermalforce 0\n", w(none)},
        {"thermalcolor 1\n", w(none, 1.0f, false, 1)},
        {"thermalcolor 0\n", w(none)},
        {"thermalfog 1\n", w(none, 1.0f, false, 0, true)},
        {"thermallog 1\n", w(none, 1.0f, false, 0, false, true)},
        {"thermaleyes 1\n", w(none)},
        {"thermaleyes 0\n", w(none, 1.0f, false, 0, false, false, false)},
        {"thermal\n0\n", w(2)},
        {"thermal \n1\n", w(2)},
        {"standin 0 (for the thermal test)\n", w(none)},
        {"scopeview 720 thermal 1\n", w(none)},
        {"(thermal 2)\n", w(none)},
        {"thermal 1 (thermaleyes 0 later)\n", w(1)},
        {"thermal 1\r\nthermalgain 1.5\r\nthermalforce 1\r\nthermalcolor 1\r\nthermalfog 1\r\nthermallog 1\r\nthermaleyes 0\r\n", w(1, 1.5f, true, 1, true, true, false)},
        {"thermal 1\nthermal 2\n", w(2)},
        {"thermal 2\nthermal 0\n", w(0)},
        {"xthermal 2", w(none)},
        {"thermal_x 2", w(none)},
        {"thermals 2", w(none)},
        {"sound bolt_thermal", w(none)},
    };
    int wrong = 0;
    std::string list;
    for (const Case& c : cases) {
        const thermallook::Words got = thermallook::WordsIn(c.text);
        if (!(got == c.want)) {
            ++wrong;
            list += std::string(list.empty() ? "" : ", ") + "\"" + c.text + "\" look " + std::to_string(got.look);
        }
    }
    const auto padded = [](int lines) {
        std::string t;
        for (int i = 0; i < lines; ++i)
            t += "standin 0\n";  // (10 bytes)
        return t + "thermal 1\n";
    };
    // (No size of its own: whatever skin.cpp's reader hands in is read to its end; a line longer than a word needs is passed over whole.)
    const int deep = thermallook::WordsIn(padded(5000).c_str()).look, after = thermallook::WordsIn((std::string(300, 'x') + " thermal 2\nthermal 1").c_str()).look;
    Report("t1", "the words: alone 2, clamped, each only where it starts its line and stands alone, the last line wins, a line gone the built-in, CRLF, all of the text",
           wrong == 0 && deep == 1 && after == 1 && thermallook::WordsIn(nullptr) == thermallook::Words{} && thermallook::kBuiltIn == 2,
           "%d of %d read wrong%s%s; a line at byte 50000 %d, after a long one %d; the built-in %d", wrong, static_cast<int>(std::size(cases)), list.empty() ? "" : ": ", list.c_str(), deep, after,
           thermallook::kBuiltIn);
}

// ---- t2 ----
struct Handler {
    std::string word;
    bool alone = false;
    size_t at = 0;
};
// ReadWeaponSelection's chain in its order (as tools\weaponwordstest.cpp and scopeglaretest.cpp read it): std::strstr(line, "word"), WordAt(line, "word"),
// and the two tables of words.
std::vector<Handler> ReadChain(const std::string& code, size_t from, size_t to) {
    std::vector<Handler> chain;
    static const char* const kinds[] = {"std::strstr(line, \"", "WordAt(line, \"", "const Word words[] = {", "kTries[camera::kPoseTryCount] = {"};
    for (size_t at = from; at < to;) {
        size_t next = std::string::npos;
        int kind = -1;
        for (int k = 0; k < 4; ++k)
            if (const size_t f = code.find(kinds[k], at); f < next)
                next = f, kind = k;
        if (next == std::string::npos || next >= to)
            break;
        at = next + std::strlen(kinds[kind]);
        if (kind < 2) {
            const size_t end = code.find('"', at);
            chain.push_back({code.substr(at, end - at), kind == 1, next});
            at = end + 1;
        } else {
            const size_t close = code.find("};", at);
            while (true) {
                const size_t q = code.find(kind == 2 ? "{\"" : "\"", at);
                if (q == std::string::npos || q >= close)
                    break;
                const size_t open = q + (kind == 2 ? 2 : 1), end = code.find('"', open);
                chain.push_back({code.substr(open, end - open), false, q});
                at = end + 1;
            }
            at = close + 2;
        }
    }
    return chain;
}
void Chain() {
    std::string code;
    if (!SlurpSource("src\\skin.cpp", code)) {
        Skip("t2", "skin.cpp's chain: the sources aren't here");
        return;
    }
    const size_t fn = code.find("void ReadWeaponSelection()"), loop = code.find("for (char* line = text; line && *line;)", fn), tail = code.find("watch |= std::strstr(line, \"watch\")", loop);
    const size_t skip = code.find("if (thermallook::TakesLine(line)) {", loop);
    const bool there = fn != std::string::npos && loop != std::string::npos && tail != std::string::npos && skip != std::string::npos && skip < tail;
    if (!there) {
        Report("t2", "skin.cpp's chain has the thermal words' skip", false, "not found");
        return;
    }
    const std::vector<Handler> chain = ReadChain(code, loop, tail);
    int taken = 0, wrong = 0, theirs = 0;
    std::string list;
    for (const char* word : thermallook::kWords)
        for (const char* number : {"", " 1", " 0", "\t2", " 1.5\r"}) {
            const std::string line = std::string(word) + number;
            ++taken;
            bool ok = thermallook::TakesLine(line.c_str());
            for (const Handler& h : chain)
                if (h.at < skip && (h.alone ? weaponwords::WordAt(line.c_str(), h.word.c_str()) != nullptr : std::strstr(line.c_str(), h.word.c_str()) != nullptr)) {
                    ok = false;
                    list += " \"" + line + "\" by " + h.word;
                }
            wrong += !ok;
        }
    for (const Handler& h : chain)
        if (thermallook::TakesLine((h.word + " 1").c_str()) || thermallook::TakesLine((h.word + " 1 (for the thermal test)").c_str())) {
            ++theirs;
            list += " " + h.word;
        }
    std::string compact;
    for (size_t i = code.find('{', skip) + 1; i < code.size() && code[i] != '}'; ++i)
        if (code[i] == '\n') {
        } else if (!std::isspace(static_cast<unsigned char>(code[i])))
            compact += code[i];
    const size_t comment = compact.find("//");
    const bool skipOnly = compact.size() >= 19 && compact.substr(compact.size() - 19) == "line=next;continue;" && (comment == std::string::npos || comment == 0);
    const size_t read = code.find("    thermalview::ReadWords(text);", fn), none = code.find("        thermalview::ReadWords(\"\");", fn);
    const bool before = read != std::string::npos && read < loop && none != std::string::npos && none < read && Count(code, "thermalview::ReadWords(") == 2;
    Report("t2", "skin.cpp's chain: the seven words' lines taken by their own skip, by nothing before it; no other word's line taken by it; the text read "
                 "whole before the loop, and with no file the built-ins",
           chain.size() > 100 && wrong == 0 && theirs == 0 && skipOnly && before, "%zu handlers; %d of %d lines taken otherwise; %d other words taken;%s the skip only a skip %s; read before the loop %s",
           chain.size(), wrong, taken, theirs, list.c_str(), skipOnly ? "yes" : "NO", before ? "yes" : "NO");
}

// ---- t3 ----
bool Reads(const char* from, char* out, size_t size) {
    if (reinterpret_cast<uintptr_t>(from) < 0x10000)
        return false;
    strncpy_s(out, size, from, _TRUNCATE);
    return true;
}
struct State {
    std::vector<uint8_t> b = std::vector<uint8_t>(thermallook::kStateSize);
    State() {
        for (size_t i = 0; i < b.size(); ++i)
            b[i] = static_cast<uint8_t>(i * 7 + 3);
        using namespace thermallook;
        for (uint32_t at : {kSunColor, kSkyColor, kGroundColor})
            for (int i = 0; i < 3; ++i)
                Put(b.data(), at + 4 * i, 0.25f + i);
        Put(b.data(), kSunUp, 35.0f);
        Put(b.data(), kSunAround, -140.0f);
        b[kLightOn] = 1;
        b[kFogBytes] = 1, b[kFogBytes + 1] = 1, b[kFogBytes + 2] = 0, b[kFogBytes + 3] = 1;
        Put(b.data(), kToneMethod, 2);
        Put(b.data(), kMaxExposure, 8.0f);
        Params({"CamoBrightness", "WindDirection"});
    }
    void Params(const std::vector<const char*>& names) {
        using namespace thermallook;
        Put(b.data(), kParamCount, static_cast<uint32_t>(names.size()));
        for (size_t i = 0; i < names.size() && i < 16; ++i)
            Put(b.data(), static_cast<uint32_t>(kParams + kParamStride * i + kParamName), names[i]);
    }
};
void Environment() {
    using namespace thermallook;
    // The bytes each way writes.
    std::vector<uint8_t> mine(kStateSize, 0);
    const auto mark = [&](uint32_t at, uint32_t n) { std::fill_n(mine.begin() + at, n, static_cast<uint8_t>(1)); };
    mark(kSunColor, 12), mark(kSkyColor, 12), mark(kGroundColor, 12), mark(kSunUp, 8), mark(kSkyAngle, 8), mark(kShadowHeight, 4), mark(kLightOn, 1), mark(kFogBytes + 1, 1);
    const std::vector<uint8_t> plain = mine;
    const auto changedElsewhere = [&](const State& was, const State& now, const std::vector<uint8_t>& may) {
        int n = 0;
        for (size_t i = 0; i < was.b.size(); ++i)
            n += was.b[i] != now.b[i] && !may[i];
        return n;
    };
    const auto lit = [&](const State& s) {
        const uint8_t* p = s.b.data();
        return At<float>(p, kSunColor) == 0.1f && At<float>(p, kSunColor + 8) == 0.1f && At<float>(p, kSkyColor + 4) == 0.04f && At<float>(p, kGroundColor) == 0.03f && At<float>(p, kSunUp) == 60.0f &&
               At<float>(p, kSunAround) == 0.0f && At<float>(p, kSunShine) == 0.0f && At<float>(p, kSkyAngle) == 0.0f && At<float>(p, kShadowHeight) == 0.05f && p[kLightOn] == 1;
    };
    const auto heat = [&](const State& s, uint32_t entry) {
        const uint8_t* p = s.b.data() + kParams + kParamStride * entry;
        return At<float>(p, 0) == 1.0f && At<float>(p, 4) == 1.0f && At<float>(p, 8) == 1.0f && At<float>(p, 12) == 1.0f && SameName(At<const char*>(p, kParamName), "flirdata");
    };
    const char* why = nullptr;
    Written w;
    int bad = 0;
    std::string list;
    const auto check = [&](const char* what, bool ok) {
        if (!ok) {
            ++bad;
            list += std::string(" ") + what + (why ? std::string(" (") + why + ")" : std::string()) + ";";
        }
    };
    const auto withEntry = [&](uint32_t entry, bool added) {
        std::vector<uint8_t> may = plain;
        std::fill_n(may.begin() + kParams + kParamStride * entry, added ? kParamStride : 16, static_cast<uint8_t>(1));
        if (added)
            std::fill_n(may.begin() + kParamCount, 4, static_cast<uint8_t>(1));
        return may;
    };
    {
        State s, was;
        const bool ok = Apply(s.b.data(), false, &Reads, why, w);
        check("two parameters, FLIRData added third", ok && w.added && w.entry == 2 && w.count == 3 && At<uint32_t>(s.b.data(), kParamCount) == 3 && lit(s) && heat(s, 2) && s.b[kFogBytes + 1] == 0 &&
                                                          s.b[kFogBytes] == 1 && changedElsewhere(was, s, withEntry(2, true)) == 0);
        State again = s;
        check("written over its own", Apply(again.b.data(), false, &Reads, why, w) && !w.added && w.entry == 2 && again.b == s.b);
    }
    {
        State s;
        s.Params({});
        check("none, FLIRData the first", Apply(s.b.data(), false, &Reads, why, w) && w.entry == 0 && w.count == 1 && heat(s, 0));
        State f;
        f.Params(std::vector<const char*>(15, "Other"));
        check("fifteen, FLIRData the sixteenth", Apply(f.b.data(), false, &Reads, why, w) && w.entry == 15 && w.count == 16 && heat(f, 15));
        State g, was;
        std::vector<const char*> names(16, "Other");
        names[9] = "flirDATA";
        g.Params(names), was.Params(names);
        check("sixteen, the game's own overwritten", Apply(g.b.data(), false, &Reads, why, w) && !w.added && w.entry == 9 && w.count == 16 && heat(g, 9) && changedElsewhere(was, g, withEntry(9, false)) == 0);
    }
    {
        State s, was;
        std::vector<uint8_t> may = withEntry(2, true);
        std::fill_n(may.begin() + kFogCurve, 0x30, static_cast<uint8_t>(1));  // the curves, the colour
        for (uint32_t at : {kFogColorStart, kFogEnd, kFogStart, kFogColorEnd, kFogBytes})
            std::fill_n(may.begin() + at, 4, static_cast<uint8_t>(1));
        const bool ok = Apply(s.b.data(), true, &Reads, why, w);
        // (the colour's fourth number isn't ours)
        const bool fourth = At<float>(s.b.data(), kFogColor + 12) == At<float>(was.b.data(), kFogColor + 12) || std::memcmp(&s.b[kFogColor + 12], &was.b[kFogColor + 12], 4) == 0;
        check("the game's fog", ok && lit(s) && heat(s, 2) && fourth && s.b[kFogBytes] == 1 && s.b[kFogBytes + 1] == 1 && s.b[kFogBytes + 2] == 0 && s.b[kFogBytes + 3] == 1 &&
                                    At<float>(s.b.data(), kFogColor + 4) == 1.0f && At<float>(s.b.data(), kFogEnd) == 800.0f && At<float>(s.b.data(), kFogColorEnd) == 1000.0f &&
                                    changedElsewhere(was, s, may) == 0);
    }
    const float nan = std::numeric_limits<float>::quiet_NaN(), inf = std::numeric_limits<float>::infinity();
    const std::pair<const char*, std::function<void(State&)>> broken[] = {
        {"the light's switch 2", [](State& s) { s.b[kLightOn] = 2; }},
        {"a fog switch 255", [](State& s) { s.b[kFogBytes + 3] = 255; }},
        {"an angle not a number", [&](State& s) { Put(s.b.data(), kSunUp, nan); }},
        {"an angle of 1e6", [](State& s) { Put(s.b.data(), kSunAround, 1e6f); }},
        {"a colour under 0", [](State& s) { Put(s.b.data(), kSkyColor + 4, -0.1f); }},
        {"a colour without end", [&](State& s) { Put(s.b.data(), kSunColor + 8, inf); }},
        {"17 parameters", [](State& s) { Put(s.b.data(), kParamCount, 17u); }},
        {"tone method 9", [](State& s) { Put(s.b.data(), kToneMethod, 9); }},
        {"tone method -1", [](State& s) { Put(s.b.data(), kToneMethod, -1); }},
        {"a name that can't be read", [](State& s) { Put(s.b.data(), kParams + kParamStride + kParamName, reinterpret_cast<const char*>(uintptr_t{0x40})); }},
        {"16 without FLIRData", [](State& s) { s.Params(std::vector<const char*>(16, "Other")); }},
    };
    int refused = 0;
    for (const auto& [what, spoil] : broken) {
        State s;
        spoil(s);
        const State was = s;
        const bool ok = !Apply(s.b.data(), false, &Reads, why, w) && why && s.b == was.b;
        refused += ok;
        if (!ok)
            why = nullptr, check(what, false);
    }
    Report("t3", "the environment written into the scope's own copy: its light, no fog (or the game's), the heat key added or overwritten, nothing else; anything not as measured refused, "
                 "nothing written",
           bad == 0 && refused == static_cast<int>(std::size(broken)), "%d wrong%s%s; %d of %d spoilt states refused untouched", bad, list.empty() ? "" : ":", list.c_str(), refused,
           static_cast<int>(std::size(broken)));
}

// ---- t4 ----
float Filmic(float x) {
    const float c = std::fmax(0.0f, x - 0.004f);
    return (c * (6.2f * c + 0.5f)) / (c * (6.2f * c + 1.7f) + 0.06f);
}
void Curve() {
    float worst[2] = {}, last[4] = {-1, -1, -1, -1};
    bool rising = true, finite = true;
    for (int i = 0; i <= 1000; ++i) {
        const float T = i / 1000.0f;
        for (int method = 0; method <= 3; ++method) {
            const float x = thermallook::InverseTone(T, method);
            finite = finite && std::isfinite(x) && x >= 0.0f;
            rising = rising && x >= last[method];
            last[method] = x;
            if (T <= 0.9f && method >= 2)
                worst[method - 2] = std::fmax(worst[method - 2], std::fabs((method == 3 ? thermallook::Tone(x) : Filmic(x)) - T));
        }
    }
    bool toneRises = true;
    float was = -1.0f;
    for (float x = 0.0f; x < 100.0f; x += 0.01f) {
        const float t = thermallook::Tone(x);
        toneRises = toneRises && t >= was && t <= 1.0f;
        was = t;
    }
    const float odd = thermallook::Tone(std::numeric_limits<float>::quiet_NaN());
    Report("t4", "the tone map's curve and its inverse: there and back within 0.002 to 0.9 in both filmic kinds, rising, never not a number",
           worst[0] < 0.002f && worst[1] < 0.002f && rising && finite && toneRises && odd == 0.0f, "Filmic %.5f, FilmicNeutral %.5f off at most; rising %d %d; finite %d; the light at 0.98: %.2f",
           worst[0], worst[1], rising, toneRises, finite, thermallook::InverseTone(0.98f, 3));
}

// ---- Windows' software graphics card ----
template <class T>
void Drop(T*& p) {
    if (p)
        p->Release();
    p = nullptr;
}
struct Rgba {
    float c[4];
};
uint16_t Half(float v) {
    if (std::isnan(v))
        return 0x7E00;
    const uint16_t sign = std::signbit(v) ? 0x8000 : 0;
    v = std::fabs(v);
    if (v >= 65520.0f)
        return sign | 0x7C00;
    if (v < 6.103515625e-5f)
        return sign | static_cast<uint16_t>(std::lround(v * 16777216.0f));
    int e = 0;
    const float m = std::frexp(v, &e);  // 0.5 to 1
    const int mantissa = static_cast<int>(std::lround((m * 2.0f - 1.0f) * 1024.0f));
    return sign | static_cast<uint16_t>(((e + 14) << 10) + mantissa);
}
float Unhalf(uint16_t h) {
    const int e = h >> 10 & 31, m = h & 1023;
    const float s = h & 0x8000 ? -1.0f : 1.0f;
    if (e == 31)
        return m ? std::numeric_limits<float>::quiet_NaN() : s * std::numeric_limits<float>::infinity();
    return e ? s * std::ldexp(1.0f + m / 1024.0f, e - 15) : s * std::ldexp(m / 1024.0f, -14);
}

// The lens shader's constants (scopezoom.cpp's Constants), set by name off the compiled shader itself.
struct LensConstants {
    float vp[16], inverseVp[16], x[4], y[4], z[4], eye[4], middle[4], view[4], size[4], marksAt[4], sharpen[4], second[12];
};
constexpr int kSide = 720;            // the glass's picture drawn here, and the second renderer's
constexpr float kGlass = 0.0124f;     // the eyepiece's radius ...
constexpr float kAway = 0.06f;        // ... this far from the eye
constexpr float kOutTan = kGlass / kAway * 1.08f;  // half the drawn picture's width, as a slope
constexpr float kPictureTan = 0.0465f;             // half the second renderer's picture's, at 8.51x

struct Card {
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    ID3D11VertexShader* vs = nullptr;
    ID3D11PixelShader* ps[4] = {};  // today's, today's with its own picture, thermal, thermal with its own picture
    ID3D11PixelShader* table = nullptr;
    ID3D11SamplerState *linear = nullptr, *marks = nullptr;
    ID3D11Buffer* constants = nullptr;
    std::string error;

    static ID3DBlob* Build(const std::string& text, const char* entry, const char* profile, const D3D_SHADER_MACRO* macros, std::string& error) {
        ID3DBlob *code = nullptr, *errors = nullptr;
        if (FAILED(D3DCompile(text.data(), text.size(), "thermaltest", macros, nullptr, entry, profile, D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &errors)))
            error = errors ? static_cast<const char*>(errors->GetBufferPointer()) : "no words";
        Drop(errors);
        return code;
    }
    bool Open(D3D_DRIVER_TYPE kind = D3D_DRIVER_TYPE_WARP) {
        if (FAILED(D3D11CreateDevice(nullptr, kind, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &ctx))) {
            error = "no software graphics card";
            return false;
        }
        const std::string lens = std::string(thermallook::kHlsl) + gunshaders::kScopeZoom;
        const D3D_SHADER_MACRO own[] = {{"OWN_PICTURE", "1"}, {nullptr, nullptr}}, hot[] = {{"THERMAL", "1"}, {nullptr, nullptr}}, both[] = {{"OWN_PICTURE", "1"}, {"THERMAL", "1"}, {nullptr, nullptr}};
        const D3D_SHADER_MACRO* const macros[4] = {nullptr, own, hot, both};
        for (int k = 0; k < 4; ++k) {
            ID3DBlob* code = Build(k < 2 ? std::string(gunshaders::kScopeZoom) : lens, "PS", "ps_5_0", macros[k], error);
            if (!code || FAILED(device->CreatePixelShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &ps[k])))
                return false;
            if (k == 3 && !Offsets(code))
                return false;
            Drop(code);
        }
        const std::string help = std::string(thermallook::kHlsl) + R"(
float4 VS(uint id : SV_VertexID) : SV_Position { return float4(id == 1 ? 3.0 : -1.0, id == 2 ? -3.0 : 1.0, 0.0, 1.0); }
cbuffer Given : register(b0) { float4 given; float4 eyes; };
Texture2D colours : register(t0);
float4 Table(float4 pos : SV_Position) : SV_Target { return float4(Thermal(colours.Load(int3(pos.xy, 0)).rgb, given, eyes.xy), 1.0); }
)";
        ID3DBlob *v = Build(help, "VS", "vs_5_0", nullptr, error), *t = Build(help, "Table", "ps_5_0", nullptr, error);
        bool ok = v && t && SUCCEEDED(device->CreateVertexShader(v->GetBufferPointer(), v->GetBufferSize(), nullptr, &vs)) &&
                  SUCCEEDED(device->CreatePixelShader(t->GetBufferPointer(), t->GetBufferSize(), nullptr, &table));
        Drop(v), Drop(t);
        D3D11_SAMPLER_DESC sd{};
        sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        sd.MaxLOD = D3D11_FLOAT32_MAX;
        D3D11_SAMPLER_DESC md = sd;
        md.Filter = D3D11_FILTER_ANISOTROPIC;
        md.MaxAnisotropy = 8;
        const D3D11_BUFFER_DESC cb{sizeof(LensConstants), D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0};
        return ok && SUCCEEDED(device->CreateSamplerState(&sd, &linear)) && SUCCEEDED(device->CreateSamplerState(&md, &marks)) && SUCCEEDED(device->CreateBuffer(&cb, nullptr, &constants));
    }
    // This test's constants lie where the shader reads them.
    bool Offsets(ID3DBlob* code) {
        ID3D11ShaderReflection* r = nullptr;
        if (FAILED(D3DReflect(code->GetBufferPointer(), code->GetBufferSize(), __uuidof(ID3D11ShaderReflection), reinterpret_cast<void**>(&r))))
            return false;
        const std::pair<const char*, size_t> want[] = {{"vp", offsetof(LensConstants, vp)}, {"inverseVp", offsetof(LensConstants, inverseVp)}, {"scopeX", offsetof(LensConstants, x)},
                                                       {"scopeZ", offsetof(LensConstants, z)}, {"eye", offsetof(LensConstants, eye)}, {"middle", offsetof(LensConstants, middle)},
                                                       {"view", offsetof(LensConstants, view)}, {"size", offsetof(LensConstants, size)}, {"marksAt", offsetof(LensConstants, marksAt)},
                                                       {"sharpen", offsetof(LensConstants, sharpen)}, {"secondX", offsetof(LensConstants, second)}};
        bool ok = true;
        for (const auto& [name, at] : want) {
            D3D11_SHADER_VARIABLE_DESC d{};
            ID3D11ShaderReflectionVariable* v = r->GetVariableByName(name);
            if (!v || FAILED(v->GetDesc(&d)) || d.StartOffset != at) {
                error = std::string("the lens's constant ") + name + " isn't where this test has it";
                ok = false;
            }
        }
        r->Release();
        return ok;
    }
    ID3D11ShaderResourceView* Texture(const std::vector<Rgba>& p, int w, int h, bool full = false) {
        std::vector<uint16_t> half;
        D3D11_TEXTURE2D_DESC d{};
        d.Width = w, d.Height = h;
        d.MipLevels = d.ArraySize = d.SampleDesc.Count = 1;
        d.Format = full ? DXGI_FORMAT_R32G32B32A32_FLOAT : DXGI_FORMAT_R16G16B16A16_FLOAT;
        d.Usage = D3D11_USAGE_IMMUTABLE;
        d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA init{p.data(), static_cast<UINT>(w) * 16u, 0};
        if (!full) {
            half.reserve(p.size() * 4);
            for (const Rgba& c : p)
                for (float v : c.c)
                    half.push_back(Half(v));
            init = {half.data(), static_cast<UINT>(w) * 8u, 0};
        }
        ID3D11Texture2D* t = nullptr;
        ID3D11ShaderResourceView* view = nullptr;
        if (SUCCEEDED(device->CreateTexture2D(&d, &init, &t)))
            device->CreateShaderResourceView(t, nullptr, &view);
        Drop(t);
        return view;
    }
    // A full-screen draw of that shader into a w x h picture, read back.
    std::vector<Rgba> Draw(ID3D11PixelShader* shader, ID3D11ShaderResourceView* picture, ID3D11ShaderResourceView* map, const void* cb, size_t size, int w, int h, bool full = false) {
        D3D11_TEXTURE2D_DESC d{};
        d.Width = w, d.Height = h;
        d.MipLevels = d.ArraySize = d.SampleDesc.Count = 1;
        d.Format = full ? DXGI_FORMAT_R32G32B32A32_FLOAT : DXGI_FORMAT_R16G16B16A16_FLOAT;
        d.BindFlags = D3D11_BIND_RENDER_TARGET;
        ID3D11Texture2D *target = nullptr, *staging = nullptr;
        ID3D11RenderTargetView* rtv = nullptr;
        std::vector<Rgba> out(static_cast<size_t>(w) * h);
        device->CreateTexture2D(&d, nullptr, &target);
        device->CreateRenderTargetView(target, nullptr, &rtv);
        d.BindFlags = 0;
        d.Usage = D3D11_USAGE_STAGING;
        d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        device->CreateTexture2D(&d, nullptr, &staging);
        std::vector<uint8_t> bytes(sizeof(LensConstants), 0);
        std::memcpy(bytes.data(), cb, size);
        ctx->UpdateSubresource(constants, 0, nullptr, bytes.data(), 0, 0);
        const FLOAT none[4] = {};
        ctx->ClearRenderTargetView(rtv, none);
        ctx->OMSetRenderTargets(1, &rtv, nullptr);
        const D3D11_VIEWPORT vp{0, 0, static_cast<float>(w), static_cast<float>(h), 0, 1};
        ctx->RSSetViewports(1, &vp);
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        ctx->VSSetShader(vs, nullptr, 0);
        ctx->PSSetShader(shader, nullptr, 0);
        ID3D11ShaderResourceView* views[2] = {picture, map};
        ctx->PSSetShaderResources(0, 2, views);
        ID3D11SamplerState* samplers[2] = {linear, marks};
        ctx->PSSetSamplers(0, 2, samplers);
        ctx->PSSetConstantBuffers(0, 1, &constants);
        ctx->Draw(3, 0);
        ctx->OMSetRenderTargets(0, nullptr, nullptr);
        ctx->CopyResource(staging, target);
        D3D11_MAPPED_SUBRESOURCE m{};
        if (SUCCEEDED(ctx->Map(staging, 0, D3D11_MAP_READ, 0, &m))) {
            for (int y = 0; y < h; ++y) {
                const auto* row = static_cast<const uint8_t*>(m.pData) + static_cast<size_t>(y) * m.RowPitch;
                for (int x = 0; x < w; ++x)
                    for (int k = 0; k < 4; ++k)
                        out[static_cast<size_t>(y) * w + x].c[k] = full ? reinterpret_cast<const float*>(row)[x * 4 + k] : Unhalf(reinterpret_cast<const uint16_t*>(row)[x * 4 + k]);
            }
            ctx->Unmap(staging, 0);
        }
        Drop(staging), Drop(rtv), Drop(target);
        return out;
    }
};

// ---- t5 ----
void LookAgainstTable() {
    std::string table;
    if (!SlurpFile(BuildFolder() + "thermal\\flir_table.bin", table, false) || table.size() != 32 * 32 * 32 * 4) {
        Skip("t5", "the game's flir colour table isn't here (build\\thermal\\flir_table.bin: 32 x 32 x 32, 4 bytes, red fastest; docs/research/thermal.md)");
        return;
    }
    double off[2] = {};
    int cells[2] = {}, swapped = 0;
    for (int b = 0; b < 32; ++b)
        for (int g = 0; g < 32; ++g)
            for (int r = 0; r < 32; ++r) {
                const int key = std::min(r, b) - g;
                if (key > 0 && key < 4)
                    continue;
                const auto* t = reinterpret_cast<const uint8_t*>(table.data()) + (static_cast<size_t>(b) * 1024 + g * 32 + r) * 4;
                const float e[3] = {r / 31.0f, g / 31.0f, b / 31.0f}, none[3] = {};
                float got[3];
                thermallook::Look(e, none, 2, 0, got);
                const int hot = key > 0;
                for (int i = 0; i < 3; ++i)
                    off[hot] += std::fabs(got[i] - t[i] / 255.0f) / 3.0;
                ++cells[hot];
                swapped += (key <= 0 || key > 4) && (got[0] > 0.6f) != (t[0] > 153);  // (4: the table's own soft edge)
            }
    Report("t5", "the look's colours against the game's own flir table: hot and cold each within 0.05 on average, never one for the other", off[0] / cells[0] < 0.05 && off[1] / cells[1] < 0.05 && swapped == 0,
           "cold %.4f off (%d colours), hot %.4f (%d), %d swapped", off[0] / cells[0], cells[0], off[1] / cells[1], cells[1], swapped);
}
void ShaderAgainstTwin(Card& card) {
    constexpr int side = 96;
    std::vector<Rgba> in(side * side);
    uint32_t seed = 12345;
    const auto random = [&] { return (seed = seed * 1664525u + 1013904223u) >> 8; };
    const auto unit = [&] { return static_cast<float>(random() & 0xFFFF) / 65535.0f; };
    for (Rgba& p : in) {
        const float scale = std::pow(10.0f, unit() * 6.0f - 4.0f), key = unit() < 0.4f ? 0.05f : 1.0f;  // (four in ten magenta)
        p = {{unit() * scale, unit() * scale * key, unit() * scale, 1.0f}};
    }
    const float nan = std::numeric_limits<float>::quiet_NaN(), inf = std::numeric_limits<float>::infinity();
    in[0] = {{nan, nan, nan, 1}}, in[1] = {{inf, inf, inf, 1}}, in[2] = {{-1, -1, -1, 1}}, in[3] = {{inf, 0, inf, 1}}, in[4] = {{0, 0, 0, 1}}, in[5] = {{nan, 1, -inf, 1}};
    ID3D11ShaderResourceView* view = card.Texture(in, side, side, true);
    float worst = 0.0f;
    bool finite = true;
    int cases = 0;
    for (int look : {1, 2, -1, -2})  // (under 0: no heat key)
        for (int color = 0; color <= 1; ++color)
            for (int method = 1; method <= 3; ++method)
                for (float eye : {0.6f, 8.0f}) {
                    thermallook::Given given;
                    given.look = std::abs(look), given.heat = look > 0, given.color = color, given.method = method, given.eyeExposure = eye;
                    float sharpen[4] = {0.35f, 0, 0, 0}, marksAt[4] = {};
                    thermallook::Fill(given, sharpen, marksAt);
                    const float cb[8] = {sharpen[0], sharpen[1], sharpen[2], sharpen[3], marksAt[2], marksAt[3], 0, 0};
                    const std::vector<Rgba> got = card.Draw(card.table, view, nullptr, cb, sizeof(cb), side, side, true);
                    ++cases;
                    for (size_t i = 0; i < in.size(); ++i) {
                        float want[3];
                        thermallook::Thermal(in[i].c, sharpen, marksAt + 2, want);
                        for (int k = 0; k < 3; ++k) {
                            finite = finite && std::isfinite(got[i].c[k]) && got[i].c[k] >= 0.0f && std::isfinite(want[k]);
                            const auto shown = [&](float light) { return method == 3 ? thermallook::Tone(light * eye) : method == 2 ? Filmic(light * eye) : std::sqrt(light * eye); };
                            worst = std::fmax(worst, std::fabs(shown(got[i].c[k]) - shown(want[k])));
                        }
                    }
                }
    Drop(view);
    Report("t5", "the lens shader's text gives what its C++ gives, on screen within 1/255, and a number for whatever it's handed", worst < 1.0f / 255.0f && finite, "%d settings of %d colours: %.5f off at most; finite %s", cases,
           side * side, worst, finite ? "yes" : "NO");
}

// ---- t6 ----
void SameBytes() {
    const std::string text = gunshaders::kScopeZoom;
    const size_t open = text.find("#ifdef THERMAL\n"), end = text.find("#endif\n#endif\n", open);
    if (open == std::string::npos || end == std::string::npos) {
        Report("t6", "gunshaders.h's lens shader has the look's block", false, "not found");
        return;
    }
    const std::string without = text.substr(0, open) + text.substr(end + 14);
    std::string error;
    int same = 0;
    size_t sizes[2] = {};
    for (int own = 0; own < 2; ++own) {
        const D3D_SHADER_MACRO* const macros = own ? gunshaders::kOwnPicture : nullptr;
        ID3DBlob *a = Card::Build(text, "PS", "ps_5_0", macros, error), *b = Card::Build(without, "PS", "ps_5_0", macros, error);
        if (a && b && a->GetBufferSize() == b->GetBufferSize() && !std::memcmp(a->GetBufferPointer(), b->GetBufferPointer(), a->GetBufferSize()))
            ++same;
        sizes[own] = a ? a->GetBufferSize() : 0;
        Drop(a), Drop(b);
    }
    bool inAll = false;
    for (const shadercache::Shader* s : gunshaders::kAll)
        for (const D3D_SHADER_MACRO* m = s->macros; m && m->Name; ++m)
            inAll = inAll || !std::strcmp(m->Name, "THERMAL");
    Report("t6", "the lens shader of every other sight byte for byte as without the look's block (the eye's picture, the scope's own); the thermal ones never among those every player compiles",
           same == 2 && Count(text, "THERMAL") == 1 && !inAll, "%d of 2 the same (%zu and %zu bytes); THERMAL named %d time(s) in it; in kAll %s %s", same, sizes[0], sizes[1], Count(text, "THERMAL"), inAll ? "YES" : "no",
           error.c_str());
}

// ---- A night scene, in slopes off the scope's line (right, up) ----
enum Thing { kSky, kWall, kWindow, kGround, kBarrier, kManNear, kManMiddle, kManShadow, kManCold, kBush, kEngine, kCar, kFire, kLamp, kThings };
const char* const kThingNames[kThings] = {"sky", "wall", "window", "ground", "barrier", "man at 50 m", "man at 77 m, half hidden", "man at 110 m in shadow", "cold man", "bush", "engine", "car", "fire", "lamp"};
bool InMan(float x, float y, float at, float foot, float tall, float& round) {
    const float u = (x - at) / tall, v = (y - foot) / tall;  // (1 = his height)
    const auto oval = [&](float cx, float cy, float rx, float ry) {
        const float a = (u - cx) / rx, b = (v - cy) / ry;
        round = std::fmin(a * a + b * b, 1.0f);
        return a * a + b * b < 1.0f;
    };
    return oval(0.0f, 0.93f, 0.055f, 0.075f) || oval(0.0f, 0.68f, 0.13f, 0.20f) || oval(-0.07f, 0.25f, 0.06f, 0.27f) || oval(0.07f, 0.25f, 0.06f, 0.27f) || oval(0.17f, 0.66f, 0.13f, 0.045f);
}
Thing ThingAt(float x, float y, float& round) {
    round = 0.0f;
    // (What an eye 6 cm behind the glass sees through it at 8.51 times: 0.024 round the middle, a man of 1.8 m at 50, 77 and 110 m.)
    if (InMan(x, y, -0.0105f, -0.0190f, 0.0360f, round))
        return kManNear;
    if (InMan(x, y, 0.0165f, -0.0120f, 0.0170f, round))
        return kManCold;
    if (y < -0.0060f && y > -0.0125f && x > -0.0030f && x < 0.0050f)
        return kBarrier;
    if (InMan(x, y, 0.0010f, -0.0150f, 0.0234f, round))
        return kManMiddle;
    if (InMan(x, y, 0.0093f, -0.0080f, 0.0164f, round))
        return kManShadow;
    if (std::hypot(x + 0.0185f, y + 0.0060f) < 0.0038f)
        return kBush;
    if (std::fabs(x - 0.0098f) < 0.0018f && std::fabs(y + 0.0140f) < 0.0016f)
        return kEngine;
    if (std::fabs(x - 0.0070f) < 0.0060f && std::fabs(y + 0.0142f) < 0.0024f)
        return kCar;
    if (std::hypot((x + 0.0010f) / 0.6f, y + 0.0168f) < 0.0020f)
        return kFire;
    if (std::hypot(x + 0.0003f, y - 0.0155f) < 0.0007f)
        return kLamp;
    if (y < -0.0045f)
        return kGround;
    if (y < 0.0175f && x > -0.0195f) {
        const float wx = std::fmod(x + 0.1f, 0.0075f), wy = std::fmod(y + 0.1f, 0.0065f);
        return wx < 0.0028f && wy < 0.0030f && y > 0.0f ? kWindow : kWall;
    }
    return kSky;
}
enum Kind { kNight, kHeat, kHeatFog, kFlatNoHeat };
// The light the second renderer's picture has there: the level's own night, or the flat light with (or without) the heat key, with the game's fog or none.
void LightAt(float x, float y, Kind kind, float* c) {
    float round = 0.0f;
    const Thing t = ThingAt(x, y, round);
    struct Mat {
        float r, g, b, metres;
    };
    static const Mat mats[kThings] = {{0, 0, 0, 900}, {.32f, .30f, .27f, 140}, {.05f, .05f, .06f, 141}, {.22f, .20f, .16f, 60}, {.35f, .34f, .32f, 70}, {.14f, .13f, .10f, 50}, {.14f, .13f, .10f, 77},
                                      {.14f, .13f, .10f, 110}, {.14f, .13f, .10f, 50}, {.06f, .16f, .05f, 45}, {.20f, .20f, .22f, 40}, {.20f, .20f, .22f, 40}, {0, 0, 0, 35}, {0, 0, 0, 120}};
    float a[3] = {mats[t].r, mats[t].g, mats[t].b};
    const bool warm = t == kManNear || t == kManMiddle || t == kManShadow || t == kEngine;
    if (warm && (kind == kHeat || kind == kHeatFog)) {
        // (A soldier's shader goes to 3.3; a vehicle's to its heat map + 0.3, 1 at most: a warm engine's 1, its hull's 0.3, by the vehicle's own FLIRScale: here 1 on
        // the engine, 0 on the hull of a car that stands.)
        const float key[3] = {t == kEngine ? 1.0f : 3.3f, 0.0f, t == kEngine ? 1.0f : 3.3f};
        for (int i = 0; i < 3; ++i)
            a[i] = key[i];
    }
    const float facing = t == kGround ? 0.85f : t == kWall || t == kWindow || t == kBarrier || t == kCar ? 0.45f : 1.0f - 0.7f * round, pi = 3.14159265f;
    const bool shadow = t == kManShadow || (t == kWall && x > 0.0060f && x < 0.0140f);
    if (kind == kNight) {
        const float moon[3] = {.012f, .015f, .022f}, sky[3] = {.0009f, .0011f, .0018f};
        const float lamp = 0.05f / (1.0f + 1.5e6f * (x * x + (y - 0.0155f) * (y - 0.0155f))), glow[3] = {1.0f, 0.75f, 0.45f};
        for (int i = 0; i < 3; ++i)
            c[i] = t == kSky ? sky[i] : a[i] * (moon[i] * (shadow ? 0.35f : facing + 0.35f) + (t == kWall ? lamp * glow[i] : 0.0f));
    } else {
        for (int i = 0; i < 3; ++i)
            c[i] = t == kSky ? 0.0015f : a[i] * ((shadow ? 0.0f : 0.1f * facing) + 0.035f) / pi;
        if (kind == kHeatFog) {
            const float d = t == kSky ? 1.0f : mats[t].metres / 800.0f, m = mats[t].metres / 1000.0f;
            const float f = std::fmin(std::fmax(((3.10895f * d - 4.22019f) * d + 2.09707f) * d - 0.00166f, 0.0f), 1.0f);
            const float g = std::fmin(std::fmax(((4.85817f * m - 6.21344f) * m + 3.2028f) * m - 0.0264f, 0.0f), 1.0f);
            const float fog[3] = {0.0f, 0.045f * g, 0.0f};
            for (int i = 0; i < 3; ++i)
                c[i] += (fog[i] - c[i]) * f;
        }
    }
    if (t == kFire)
        c[0] = 9.0f, c[1] = 4.0f, c[2] = 0.8f;
    if (t == kLamp)
        c[0] = 6.0f, c[1] = 5.2f, c[2] = 3.8f;
}

// The lens looked into straight along its line, from kAway behind it: the arms' space with x left, y up, z ahead (the scope's own axes).
LensConstants Lens(float power, float pictureTan, const thermallook::Given* given, bool own, float outTan = kOutTan, const scopemarks::Marks* marks = nullptr) {
    LensConstants k{};
    const float cot = 1.0f / outTan, n = 0.01f;
    // rows: right is -x. depth: w - n.
    const float vp[16] = {-cot, 0, 0, 0, 0, cot, 0, 0, 0, 0, 1, -n, 0, 0, 1, 0};
    const float inverse[16] = {-outTan, 0, 0, 0, 0, outTan, 0, 0, 0, 0, 0, 1, 0, 0, -1 / n, 1 / n};
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) {
            k.vp[i * 4 + j] = vp[j * 4 + i];
            k.inverseVp[i * 4 + j] = inverse[j * 4 + i];
        }
    k.x[0] = k.y[1] = k.z[2] = 1.0f;
    k.eye[3] = power;
    k.middle[2] = kAway, k.middle[3] = kGlass;
    k.view[2] = k.view[3] = static_cast<float>(kSide);
    k.size[0] = k.size[1] = static_cast<float>(kSide);
    k.size[3] = 1.0f;
    k.sharpen[0] = 0.35f;
    const float t = own ? pictureTan : outTan;
    const float rows[12] = {-1.0f / t, 0, 0, 0, 0, 1.0f / t, 0, 0, 0, 0, 1, 0};
    std::memcpy(k.second, rows, sizeof(rows));
    if (marks)
        k.marksAt[0] = 0.5f / (marks->reach * 1.02f), k.marksAt[1] = 1.0f;  // (as scopezoom.cpp's Begin)
    if (given)
        thermallook::Fill(*given, k.sharpen, k.marksAt);
    return k;
}
std::vector<Rgba> Scene(Kind kind, float tan, float shrink = 1.0f) {
    std::vector<Rgba> p(static_cast<size_t>(kSide) * kSide);
    for (int j = 0; j < kSide; ++j)
        for (int i = 0; i < kSide; ++i) {
            float sum[3] = {};
            for (int s = 0; s < 4; ++s) {  // (four places a pixel, as the renderer's anti-aliasing smooths an edge)
                float c[3];
                LightAt(((i + 0.25f + 0.5f * (s & 1)) / kSide * 2 - 1) * tan * shrink, (1 - (j + 0.25f + 0.5f * (s >> 1)) / kSide * 2) * tan * shrink, kind, c);
                for (int k = 0; k < 3; ++k)
                    sum[k] += c[k] * 0.25f;
            }
            p[static_cast<size_t>(j) * kSide + i] = {{sum[0], sum[1], sum[2], 1.0f}};
        }
    return p;
}
// As the eye's tone map puts it on the screen.
struct Shown {
    std::vector<float> c;  // three a pixel, 0 to 1
    void Save(const std::string& name) const {
        std::vector<uint8_t> rgb(c.size());
        for (size_t i = 0; i < c.size(); ++i)
            rgb[i] = static_cast<uint8_t>(std::lround(thermallook::Saturate(c[i]) * 255.0f));
        dimaview::WritePng(BuildFolder() + "thermal\\" + name + ".png", kSide, kSide, rgb);
    }
    float Bright(size_t p) const {  // relative luminance
        const auto lin = [](float v) { return std::pow(v, 2.2f); };
        return 0.2126f * lin(c[p * 3]) + 0.7152f * lin(c[p * 3 + 1]) + 0.0722f * lin(c[p * 3 + 2]);
    }
};
Shown Screen(const std::vector<Rgba>& light, float exposure) {
    Shown s;
    for (const Rgba& p : light)
        for (int k = 0; k < 3; ++k)
            s.c.push_back(thermallook::Tone(p.c[k] * exposure));
    return s;
}

struct Seen {
    double bright[kThings] = {};  // each thing's middling brightness in the glass's clear middle
    int count[kThings] = {};
    double round[kThings] = {};  // and what's just round it
    int roundCount[kThings] = {};
    float middle = 0.0f;  // the median of what's shown (coded) of the cold world there
    int bad = 0;
};
Seen Measure(const Shown& s, float power) {
    Seen m;
    std::vector<Thing> what(static_cast<size_t>(kSide) * kSide, kThings);
    std::vector<float> world;
    for (int j = 0; j < kSide; ++j)
        for (int i = 0; i < kSide; ++i) {
            const float x = ((i + 0.5f) / kSide * 2 - 1) * kOutTan, y = (1 - (j + 0.5f) / kSide * 2) * kOutTan;
            const size_t p = static_cast<size_t>(j) * kSide + i;
            for (int k = 0; k < 3; ++k)
                m.bad += !std::isfinite(s.c[p * 3 + k]);
            if (std::hypot(x, y) * kAway > 0.82f * kGlass)
                continue;  // (the glass's own dark edge)
            float round;
            what[p] = ThingAt(x / power, y / power, round);
            if (what[p] == kWall || what[p] == kGround || what[p] == kBarrier)
                world.push_back(thermallook::Luma(&s.c[p * 3]));
        }
    for (int j = 0; j < kSide; ++j)
        for (int i = 0; i < kSide; ++i) {
            const size_t p = static_cast<size_t>(j) * kSide + i;
            if (what[p] == kThings)
                continue;
            m.bright[what[p]] += s.Bright(p), ++m.count[what[p]];
            // Round a thing: a pixel of another within 8 pixels of it.
            for (int d = 0; d < 4; ++d) {
                const int a = i + (d == 0 ? 8 : d == 1 ? -8 : 0), b = j + (d == 2 ? 8 : d == 3 ? -8 : 0);
                if (a < 0 || b < 0 || a >= kSide || b >= kSide)
                    continue;
                const Thing other = what[static_cast<size_t>(b) * kSide + a];
                if (other != kThings && other != what[p])
                    m.round[other] += s.Bright(p), ++m.roundCount[other];
            }
        }
    for (int t = 0; t < kThings; ++t) {
        if (m.count[t])
            m.bright[t] /= m.count[t];
        if (m.roundCount[t])
            m.round[t] /= m.roundCount[t];
    }
    if (!world.empty()) {
        std::nth_element(world.begin(), world.begin() + world.size() / 2, world.end());
        m.middle = world[world.size() / 2];
    }
    return m;
}

void Pictures(Card& card) {
    CreateDirectoryA((BuildFolder() + "thermal").c_str(), nullptr);
    constexpr float power = 8.51f;
    ID3D11ShaderResourceView* scenes[4] = {};
    for (int k = 0; k < 4; ++k)
        scenes[k] = card.Texture(Scene(static_cast<Kind>(k), kPictureTan), kSide, kSide);
    const auto glass = [&](Kind kind, int look, int color, float exposure, int method = 3, bool lit = true, bool heat = true) {
        thermallook::Given g;
        g.look = look, g.color = color, g.eyeExposure = exposure, g.method = method, g.lit = lit, g.heat = heat;
        const LensConstants k = Lens(power, kPictureTan, look ? &g : nullptr, true);
        return card.Draw(card.ps[look ? 3 : 1], scenes[kind], nullptr, &k, sizeof(k), kSide, kSide);
    };
    constexpr float night = 8.0f;
    const Shown today = Screen(glass(kNight, 0, 0, night), night), one = Screen(glass(kNight, 1, 0, night), night), two = Screen(glass(kHeat, 2, 0, night), night),
                fog = Screen(glass(kHeatFog, 2, 0, night), night), grey = Screen(glass(kHeat, 2, 1, night), night), noHeat = Screen(glass(kFlatNoHeat, 2, 0, night), night),
                nightInTwo = Screen(glass(kNight, 2, 0, night, 3, false, false), night), heatInOne = Screen(glass(kHeat, 1, 0, night), night);
    today.Save("0_as_today"), one.Save("1_look1"), two.Save("2_look2"), fog.Save("3_look2_game_fog"), grey.Save("4_look2_white"), noHeat.Save("5_look2_no_heat"), nightInTwo.Save("6_look2_not_lit_yet"),
        heatInOne.Save("7_look1_on_heat");

    const Seen mToday = Measure(today, power), m1 = Measure(one, power), m2 = Measure(two, power), mFog = Measure(fog, power), mGrey = Measure(grey, power), mCold = Measure(noHeat, power),
               mHot1 = Measure(heatInOne, power);
    const auto ratio = [](const Seen& m, Thing t) { return m.roundCount[t] ? m.bright[t] / std::fmax(m.round[t], 1e-6) : 0.0; };
    const Thing men[] = {kManNear, kManMiddle, kManShadow};
    bool stand = true, standFog = true, standGrey = true;
    for (Thing t : men)
        stand = stand && ratio(m2, t) >= 3.0, standFog = standFog && ratio(mFog, t) >= 3.0, standGrey = standGrey && ratio(mGrey, t) >= 3.0;
    Report("t8", "look 2: every warm man at least 3 times as bright as what's round him: near, half hidden, in shadow", stand, "%.1f, %.1f, %.1f times (as today %.2f, %.2f, %.2f)",
           ratio(m2, kManNear), ratio(m2, kManMiddle), ratio(m2, kManShadow), ratio(mToday, kManNear), ratio(mToday, kManMiddle), ratio(mToday, kManShadow));
    Report("t8", "... in white on grey too", standGrey, "%.1f, %.1f, %.1f times", ratio(mGrey, kManNear), ratio(mGrey, kManMiddle), ratio(mGrey, kManShadow));
    std::printf("t8   note  with the game's own fog (as guessed here): %.1f, %.1f, %.1f times%s\n", ratio(mFog, kManNear), ratio(mFog, kManMiddle), ratio(mFog, kManShadow), standFog ? "" : " (a man lost in it)");
    // A vehicle's shader at a FLIRScale of 1, in the look's light at its dimmest (the sky's alone) and full: its engine, and its hull with no heat of its own in the map.
    float engine = 1.0f, hull = 1.0f;
    for (const float light : {0.035f / 3.14159265f, 0.135f / 3.14159265f})
        for (float* h : {&engine, &hull}) {
            const float key = h == &engine ? 1.0f : 0.3f, t = thermallook::Tone(key * light * thermallook::kSceneExposure), e[3] = {t, 0.0f, t};
            *h = std::fmin(*h, thermallook::Heat(e));
        }
    Report("t8", "a warm engine hot too, by the numbers of the game's vehicle shaders, in shadow as in the light", ratio(m2, kEngine) >= 3.0 && engine > 0.95f, "%.1f times what's round it; as heat %.2f (its hull with the same FLIRScale: %.2f)", ratio(m2, kEngine), engine,
           hull);
    const double coldest = std::fmin(std::fmin(m2.bright[kManNear], m2.bright[kManMiddle]), m2.bright[kManShadow]);
    Report("t8", "a cold man and a bush aren't hot", m2.bright[kManCold] < 0.25 * coldest && m2.bright[kBush] < 0.25 * coldest, "cold man %.3f, bush %.3f, the dimmest warm man %.3f", m2.bright[kManCold], m2.bright[kBush], coldest);
    Report("t8", "the world dark but readable (its middle between 0.05 and 0.35 on the screen), the ground told from the wall", m2.middle > 0.05f && m2.middle < 0.35f && m2.bright[kGround] != m2.bright[kWall] && mGrey.middle > 0.05f && mGrey.middle < 0.35f,
           "look 2 %.3f (white on grey %.3f), look 1 %.3f, as today %.3f; ground %.4f, wall %.4f, window %.4f", m2.middle, mGrey.middle, m1.middle, mToday.middle, m2.bright[kGround], m2.bright[kWall], m2.bright[kWindow]);
    Report("t8", "look 1 brighter than today by a good way, a fire and a lamp still the brightest", m1.middle > 1.4f * mToday.middle && m1.bright[kLamp] > 4 * m1.bright[kWall], "the world %.3f against %.3f; the lamp %.2f, the fire %.2f", m1.middle,
           mToday.middle, m1.bright[kLamp], m1.bright[kFire]);
    // The same glass whatever the eye's exposure, and with the other filmic tone map.
    float apart = 0.0f;
    const Shown *base = &two, dim = Screen(glass(kHeat, 2, 0, 0.6f), 0.6f), day = Screen(glass(kHeat, 2, 0, 2.0f), 2.0f);
    for (size_t i = 0; i < base->c.size(); ++i)
        apart = std::fmax(apart, std::fmax(std::fabs(base->c[i] - dim.c[i]), std::fabs(base->c[i] - day.c[i])));
    // (the vignette darkens light, which the curve shows the same at any exposure)
    const std::vector<Rgba> other = glass(kHeat, 2, 0, 2.0f, 2);
    float kinds = 0.0f;
    for (size_t i = 0; i < other.size(); ++i)
        for (int k = 0; k < 3; ++k)
            if (base->c[i * 3 + k] < 0.9f && std::hypot((i % kSide + 0.5f) / kSide * 2 - 1, (i / kSide + 0.5f) / kSide * 2 - 1) < 0.6f)
                kinds = std::fmax(kinds, std::fabs(Filmic(other[i].c[k] * 2.0f) - base->c[i * 3 + k]));
    Report("t8", "the same glass within 0.02 at the eye's exposures 0.6, 2 and 8, and through the other filmic tone map", apart < 0.02f && kinds < 0.02f, "%.4f and %.4f apart at most", apart, kinds);
    // Dark where today's glass is: past the wide a scope shows (0.38 off its line as the eye sees it), outside its picture, a line nowhere in the picture;
    // and no picture of numbers that aren't.
    thermallook::Given g;
    g.look = 2;
    const LensConstants wide = Lens(power, kPictureTan, &g, true, 0.45f);
    const std::vector<Rgba> all = card.Draw(card.ps[3], scenes[kHeat], nullptr, &wide, sizeof(wide), kSide, kSide);
    float edge = 0.0f, inside = 0.0f;
    for (size_t i = 0; i < all.size(); ++i) {
        const float off = std::hypot((i % kSide + 0.5f) / kSide * 2 - 1, (i / kSide + 0.5f) / kSide * 2 - 1) * 0.45f;
        for (int k = 0; k < 3; ++k)
            (off > 0.381f ? edge : inside) = std::fmax(off > 0.381f ? edge : inside, all[i].c[k]);
    }
    LensConstants narrow = Lens(power, 0.02f, &g, true), lost = Lens(power, 0.0f, &g, false);
    lost.size[2] = 1.0f;
    const std::vector<Rgba> past = card.Draw(card.ps[3], scenes[kHeat], nullptr, &narrow, sizeof(narrow), kSide, kSide), dark = card.Draw(card.ps[2], scenes[kHeat], nullptr, &lost, sizeof(lost), kSide, kSide);
    float pastEdge = 0.0f, nowhere = 0.0f;
    for (size_t i = 0; i < past.size(); ++i) {
        const float x = std::fabs((i % kSide + 0.5f) / kSide * 2 - 1) * kOutTan / power, y = std::fabs((i / kSide + 0.5f) / kSide * 2 - 1) * kOutTan / power;
        for (int k = 0; k < 3; ++k) {
            if (std::fmax(x, y) > 0.0201f)
                pastEdge = std::fmax(pastEdge, past[i].c[k]);
            nowhere = std::fmax(nowhere, dark[i].c[k]);
        }
    }
    std::vector<Rgba> odd = Scene(kHeat, kPictureTan);
    const float values[] = {std::numeric_limits<float>::infinity(), std::numeric_limits<float>::quiet_NaN(), -1.0f, 65000.0f};
    for (size_t i = 0; i < odd.size(); i += 997)
        for (int k = 0; k < 3; ++k)
            odd[i].c[k] = values[(i / 997 + k) % 4];
    ID3D11ShaderResourceView* oddView = card.Texture(odd, kSide, kSide);
    int notNumbers = 0;
    for (int look = 1; look <= 2; ++look) {
        g.look = look;
        const LensConstants k = Lens(power, kPictureTan, &g, true);
        for (const Rgba& p : card.Draw(card.ps[3], oddView, nullptr, &k, sizeof(k), kSide, kSide))
            for (int c = 0; c < 3; ++c)
                notNumbers += !std::isfinite(p.c[c]) || p.c[c] < 0.0f;
    }
    Report("t8", "dark past the wide a scope shows, past the picture's edge and with the scope's line nowhere in the picture, as today; nothing but numbers out of infinities and not-numbers",
           edge == 0.0f && inside > 0.0f && pastEdge == 0.0f && nowhere == 0.0f && notNumbers == 0 && m2.bad == 0, "edge %.3f, past the picture %.4f, nowhere %.4f, %d not numbers", edge, pastEdge, nowhere, notNumbers);
    Drop(oddView);

    // The cross on it, and at 1.43 times none (the gun's own dot is moresights.h's).
    const auto marked = [&](const scopemarks::Marks* marks, float at, float tan, const char* name, ID3D11ShaderResourceView* scene, int color) {
        const irnvsight::Map map = irnvsight::Make(irnvsight::kCross);
        D3D11_TEXTURE2D_DESC d{};
        d.Width = d.Height = irnvsight::kSize;
        d.MipLevels = static_cast<UINT>(map.levels);
        d.ArraySize = d.SampleDesc.Count = 1;
        d.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        d.Usage = D3D11_USAGE_IMMUTABLE;
        d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA init[16] = {};
        for (int l = 0; l < map.levels; ++l)
            init[l] = {map.texels.data() + map.offset[l], static_cast<UINT>(map.side[l]) * 4u, 0};
        ID3D11Texture2D* texture = nullptr;
        ID3D11ShaderResourceView* view = nullptr;
        if (SUCCEEDED(card.device->CreateTexture2D(&d, init, &texture)))
            card.device->CreateShaderResourceView(texture, nullptr, &view);
        Drop(texture);
        thermallook::Given given;
        given.look = 2, given.color = color, given.eyeExposure = night;
        const LensConstants k = Lens(at, tan, &given, true, kOutTan, marks);
        const Shown s = Screen(card.Draw(card.ps[3], scene, view, &k, sizeof(k), kSide, kSide), night);
        s.Save(name);
        Drop(view);
        return s;
    };
    const Shown cross = marked(&irnvsight::kMarks, power, kPictureTan, "8_cross", scenes[kHeat], 0);
    marked(&irnvsight::kMarks, power, kPictureTan, "9_cross_white", scenes[kHeat], 1);
    constexpr float wideTan = 0.30f;  // (1.43 times: the scene as wide as its picture is)
    ID3D11ShaderResourceView* wideScene = card.Texture(Scene(kHeat, wideTan, 0.13f), kSide, kSide);
    marked(nullptr, 1.43f, wideTan, "10_at_143", wideScene, 0);
    Drop(wideScene);
    int crossed = 0, lines = 0;
    for (int i = kSide / 6; i < kSide * 5 / 6; ++i)
        for (const size_t p : {static_cast<size_t>(kSide / 2) * kSide + i, static_cast<size_t>(i) * kSide + kSide / 2}) {
            ++lines;
            crossed += std::fabs(thermallook::Luma(&cross.c[p * 3]) - thermallook::Luma(&two.c[p * 3])) > 0.08f;
        }
    Report("t10", "the cross seen over the whole glass, on the cold world and on a hot man alike", crossed > lines * 9 / 10, "%d of %d places along its arms changed by it", crossed, lines);

    // t9: a write refused, or a frame's picture not the one the look is for.
    double hottest = 0.0;
    for (int t = 0; t < kThings; ++t)
        if (t != kFire && t != kLamp && mCold.count[t])
            hottest = std::fmax(hottest, mCold.bright[t]);
    Report("t9", "look 2 on a picture with no heat in it: the plain dark world, nothing hot, nothing lost", hottest < 0.1 && mCold.middle > 0.05f && mCold.middle < 0.35f, "its brightest %.3f, its middle %.3f", hottest, mCold.middle);
    Report("t9", "look 1 on a picture with the heat key in it (the game's own zoom held, a frame late): the men hot, not dark or magenta", ratio(mHot1, kManNear) >= 1.5 && ratio(mHot1, kManShadow) >= 1.5, "%.1f and %.1f times what's round them",
           ratio(mHot1, kManNear), ratio(mHot1, kManShadow));
    // The level's own light in the glass before the scope's own picture is lit: look 2's dark world, near the lit one's, by night and by day; look 1 there would flash.
    ID3D11ShaderResourceView* daylight = nullptr;
    {
        std::vector<Rgba> p = Scene(kNight, kPictureTan);
        for (Rgba& c : p)
            for (int k = 0; k < 3; ++k)
                c.c[k] *= 12.0f;  // (the wall as an eye by day has it, about half way up its picture)
        daylight = card.Texture(p, kSide, kSide);
    }
    thermallook::Given early;
    early.look = 2, early.lit = early.heat = false, early.eyeExposure = night;
    const LensConstants dayLens = Lens(power, kPictureTan, &early, true);
    const Shown dayInTwo = Screen(card.Draw(card.ps[3], daylight, nullptr, &dayLens, sizeof(dayLens), kSide, kSide), night);
    dayInTwo.Save("11_look2_not_lit_yet_by_day");
    Drop(daylight);
    const Seen mNight2 = Measure(nightInTwo, power), mDay2 = Measure(dayInTwo, power);
    double hottestEarly = 0.0;
    for (const Seen* m : {&mNight2, &mDay2})
        for (Thing t : {kManNear, kManMiddle, kManShadow, kManCold, kEngine, kWall, kGround})
            hottestEarly = std::fmax(hottestEarly, m->bright[t]);
    Report("t9", "look 2 while its own picture isn't lit yet: a dark world near the lit one's by night and by day, nothing of it hot; no flash", mNight2.middle > 0.05f && mNight2.middle < 1.5f * m2.middle && mDay2.middle < 2.5f * m2.middle && hottestEarly < 0.25,
           "its middle %.3f by night, %.3f by day, lit %.3f (look 1: %.3f); its brightest %.3f", mNight2.middle, mDay2.middle, m2.middle, m1.middle, hottestEarly);
    // Purple light: red and blue over green with no key there.
    {
        const Rgba lamp{{0.030f, 0.018f, 0.034f, 1.0f}};
        ID3D11ShaderResourceView* const purple = card.Texture(std::vector<Rgba>(16, lamp), 4, 4, true);
        float offs[2] = {}, reds[2] = {};
        for (int heat = 0; heat <= 1; ++heat) {
            thermallook::Given q;
            q.look = 1, q.heat = heat != 0, q.eyeExposure = night;
            float sharpen[4] = {}, marksAt[4] = {};
            thermallook::Fill(q, sharpen, marksAt);
            const float cb[8] = {sharpen[0], sharpen[1], sharpen[2], sharpen[3], marksAt[2], marksAt[3], 0, 0};
            const std::vector<Rgba> got = card.Draw(card.table, purple, nullptr, cb, sizeof(cb), 4, 4, true);
            for (int k = 0; k < 3; ++k)
                offs[heat] = std::fmax(offs[heat], std::fabs(thermallook::Tone(got[5].c[k] * night) - thermallook::Tone(lamp.c[k] * thermallook::kBrighter * night)));
            reds[heat] = thermallook::Tone(got[5].c[0] * night) - thermallook::Tone(got[5].c[2] * night);
        }
        ID3D11ShaderResourceView* v = purple;
        Drop(v);
        Report("t9", "look 1 on the eye's own picture of a wall in purple light: the wall brighter, its colour kept, nothing painted warm", offs[0] < 0.005f, "%.4f off its own colour (were the key looked for there: %.3f, red over blue %.2f)", offs[0], offs[1], reds[1]);
    }
    Report("t7", "the pictures written", true, "%sthermal\\*.png: LOOK at them", BuildFolder().c_str());
    for (auto*& s : scenes)
        Drop(s);
}

// ---- What the look costs the graphics card: the glass over a whole picture of 1600 x 1600, the second renderer's 720 one in it ----
int Cost() {
    Card card;
    if (!card.Open(D3D_DRIVER_TYPE_HARDWARE)) {
        std::printf("no graphics card, or it won't take the shaders: %s\n", card.error.c_str());
        return 1;
    }
    constexpr int side = 1600, draws = 200, turns = 9;
    ID3D11ShaderResourceView* scene = card.Texture(Scene(kHeat, kPictureTan), kSide, kSide);
    D3D11_TEXTURE2D_DESC d{};
    d.Width = d.Height = side;
    d.MipLevels = d.ArraySize = d.SampleDesc.Count = 1;
    d.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
    d.BindFlags = D3D11_BIND_RENDER_TARGET;
    ID3D11Texture2D* target = nullptr;
    ID3D11RenderTargetView* rtv = nullptr;
    ID3D11Query *whole = nullptr, *from = nullptr, *to = nullptr;
    const D3D11_QUERY_DESC joint{D3D11_QUERY_TIMESTAMP_DISJOINT, 0}, stamp{D3D11_QUERY_TIMESTAMP, 0};
    if (!scene || FAILED(card.device->CreateTexture2D(&d, nullptr, &target)) || FAILED(card.device->CreateRenderTargetView(target, nullptr, &rtv)) || FAILED(card.device->CreateQuery(&joint, &whole)) ||
        FAILED(card.device->CreateQuery(&stamp, &from)) || FAILED(card.device->CreateQuery(&stamp, &to)))
        return 1;
    double best[4] = {1e9, 1e9, 1e9, 1e9};
    for (int turn = 0; turn < turns; ++turn)
        for (int k = 0; k < 4; ++k) {
            thermallook::Given g;
            g.look = 2;
            LensConstants c = Lens(8.51f, kPictureTan, k >= 2 ? &g : nullptr, (k & 1) != 0);
            c.view[2] = c.view[3] = side, c.size[0] = c.size[1] = static_cast<float>(kSide);
            card.ctx->UpdateSubresource(card.constants, 0, nullptr, &c, 0, 0);
            card.ctx->OMSetRenderTargets(1, &rtv, nullptr);
            const D3D11_VIEWPORT vp{0, 0, side, side, 0, 1};
            card.ctx->RSSetViewports(1, &vp);
            card.ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
            card.ctx->VSSetShader(card.vs, nullptr, 0);
            card.ctx->PSSetShader(card.ps[k], nullptr, 0);
            ID3D11ShaderResourceView* views[2] = {scene, nullptr};
            card.ctx->PSSetShaderResources(0, 2, views);
            ID3D11SamplerState* samplers[2] = {card.linear, card.marks};
            card.ctx->PSSetSamplers(0, 2, samplers);
            card.ctx->PSSetConstantBuffers(0, 1, &card.constants);
            card.ctx->Begin(whole);
            card.ctx->End(from);
            for (int i = 0; i < draws; ++i)
                card.ctx->Draw(3, 0);
            card.ctx->End(to);
            card.ctx->End(whole);
            D3D11_QUERY_DATA_TIMESTAMP_DISJOINT clock{};
            UINT64 a = 0, b = 0;
            while (card.ctx->GetData(whole, &clock, sizeof(clock), 0) == S_FALSE || card.ctx->GetData(from, &a, sizeof(a), 0) == S_FALSE || card.ctx->GetData(to, &b, sizeof(b), 0) == S_FALSE)
                Sleep(1);
            if (!clock.Disjoint && clock.Frequency && b > a)
                best[k] = std::fmin(best[k], static_cast<double>(b - a) * 1e6 / static_cast<double>(clock.Frequency) / draws);
        }
    const char* const names[4] = {"the eye's picture magnified, as today", "the scope's own picture, as today", "the eye's picture, thermal", "the scope's own picture, thermal"};
    for (int k = 0; k < 4; ++k)
        std::printf("%-40s %7.1f microseconds a glass of %d x %d\n", names[k], best[k], side, side);
    Drop(scene), Drop(whole), Drop(from), Drop(to), Drop(rtv), Drop(target);
    return 0;
}

// ---- t10 ----
void Sight() {
    std::string skin;
    int its = 0, wrong = 0, rows = 0;
    if (SlurpSource("src\\skin.cpp", skin)) {
        // The rows of kHeldSights: the night sight's own, when the guns' lanes have brought them, 8.51 times only on the two rifles (HeldSight::onlyOn), else
        // 1.43: one row for every gun would make a dropped gun's 8.51 too.
        const size_t from = skin.find("constexpr HeldSight kHeldSights["), to = skin.find("\n};", from);
        for (size_t at = skin.find("\n    {{", from); at < to; at = skin.find("\n    {{", at + 1)) {
            std::string row = skin.substr(at, std::min(skin.find("\n    {{", at + 1), to) - at);
            if (const size_t words = row.find("\n    //"); words != std::string::npos)
                row.resize(words);  // (what follows is said of the next row)
            unsigned count = 0, start = 0;
            ++rows;
            if (!Has(row, "irnvsight::kBody") && !Has(row, "moresights::kIrnvBody") && !Has(row, "nightscope::kBody") &&
                !(sscanf_s(row.c_str() + 7, "%u, %u", &count, &start) == 2 && irnvsight::IsThermal(count, start)))
                continue;
            ++its;
            const bool rifle = Has(row, "14127") || Has(row, "17022") || Has(row, "kM40A5") || Has(row, "kM82A3") || Has(row, "m40a5rows::kBody") || Has(row, "m82a3rows::kBody");
            const bool scope = Has(row, "8.51") || Has(row, "nightscope::kPower") || Has(row, "m40a5rows::kPower") || Has(row, "m82a3rows::kPower");
            // (moresights.h's row, every other gun's: its numbers held to this header's below)
            wrong += scope ? !rifle : !Has(row, "1.43") && !Has(row, "irnvsight::PowerOn") && !Has(row, "moresights::kIrnvPower");
        }
    }
    using namespace irnvsight;
    const auto deg = [](double d) { return std::tan(d * 3.14159265358979 / 180.0); };
    const double eight = deg(27.5) / deg(3.5), one = deg(27.5) / deg(20.0);
    Report("t10", "the night sight by its body's draw alone; 8.51 times on the M40A5 and the M82A3 (field of view 7 against 55), 1.43 on any other gun (40)",
           IsThermal(6441, 24) && !IsThermal(6441, 6465) && !IsThermal(24, 0) && !IsThermal(6441, 0) && !IsThermal(0, 0) && wrong == 0 && rows >= 6 && std::fabs(PowerOn(14127) - eight) < 0.01 &&
               std::fabs(PowerOn(17022) - eight) < 0.01 && std::fabs(PowerOn(5000) - one) < 0.01,
           "%d rows of sights read, %d its (%d with a wrong power); %.3f and %.3f by the fields of view", rows, its, wrong, eight, one);
    Report("t10", "the cross is the two rifles' alone, whatever their rows say; moresights.h's row of the same sight on other guns has this one's draws, place and power, and never these two rifles",
           CrossOn(6441, 24, 14127) == &kMarks && CrossOn(6441, 24, 17022) == &kMarks && !CrossOn(6441, 24, 24492) && !CrossOn(12642, 156, 14127) && !CrossOn(17274, 0, 14127) && &moresights::kIrnvBody == &irnvsight::kBody &&
               &moresights::kIrnvDepth == &irnvsight::kDepth && &moresights::kIrnvGlass == &irnvsight::kGlass && &moresights::kIrnvEyepiece == &irnvsight::kEyepiece && moresights::kIrnvRadius == kRadius &&
               moresights::kIrnvPower == PowerOn(24492) && moresights::kIrnvNotOn[0] == kM40A5 && moresights::kIrnvNotOn[1] == kM82A3 && moresights::OwnPicture(kBody[0], kBody[1]),
           "%.4f and %.4f m round, %.2f and %.2f times", kRadius, moresights::kIrnvRadius, PowerOn(24492), moresights::kIrnvPower);
    {
        const Shape* const s = &kCross;
        Map m;
        LARGE_INTEGER t0, t1, f;
        QueryPerformanceFrequency(&f);
        double ms = 1e9;
        for (int i = 0; i < 5; ++i) {  // (the quickest of five: the machine is shared)
            QueryPerformanceCounter(&t0);
            m = Make(*s);
            QueryPerformanceCounter(&t1);
            ms = std::fmin(ms, static_cast<double>(t1.QuadPart - t0.QuadPart) * 1000.0 / static_cast<double>(f.QuadPart));
        }
        const auto at = [&](int i, int j) { return m.texels[static_cast<size_t>(j) * kSize + i]; };
        int uneven = 0, border = 0, lit = 0;
        for (int j = 0; j < kSize; ++j)
            for (int i = 0; i < kSize; ++i) {
                uneven += at(i, j) != at(kSize - 1 - i, j) || at(i, j) != at(i, kSize - 1 - j) || at(i, j) != at(j, i);
                border += (i == 0 || j == 0 || i == kSize - 1 || j == kSize - 1) && at(i, j) != 0;
                lit += (at(i, j) & 255) > 0;
            }
        const float texel = 2.0f * s->reach * 1.02f / kSize, line = s->core / texel;
        const bool sizes = m.levels == 10 && m.side[9] == 1 && m.texels.size() == static_cast<size_t>(m.offset[9]) + 1;
        Report("t10", "the cross's map: on the middle, the same every way, inside its reach, its line over 2 texels wide",
               uneven == 0 && border == 0 && lit > 100 && line >= 2.0f && sizes && (at(kSize / 2, kSize / 2) >> 24) == 255 && at(kSize / 8, kSize / 8) == 0,
               "%d uneven, %d on the border, %d lit, %.1f texels across, made in %.1f ms", uneven, border, lit, line, ms);
    }
}

// ---- t12 ----
bool Bytes(const void* from, void* out, size_t size) {
    if (reinterpret_cast<uintptr_t>(from) < 0x10000)
        return false;
    std::memcpy(out, from, size);
    return true;
}
void Blend() {
    using namespace thermallook;
    struct Param {
        float value[4];
        const char* name;
    };
    struct Entry {
        uint8_t b[0x100] = {};
        void Give(const std::vector<Param*>& params) {
            for (size_t i = 0; i < params.size() && i < 16; ++i)
                Put(b, static_cast<uint32_t>(kEntryParams + 4 * i), params[i]);
            Put(b, kEntryCount, static_cast<uint32_t>(params.size()));
            Put(b, 0, 1.0f);
        }
    };
    static_assert(sizeof(void*) == 4 && offsetof(Param, name) == kParamName);
    Param wind{{1, 1, 1, 1}, "WindDirection"}, camo{{2, 2, 2, 2}, "CamoBrightness"}, flir{{1, 1, 1, 1}, "FLIRData"}, flirOff{{1, 1, 1, 0}, "FLIRData"}, bad{{1, 1, 1, 1}, reinterpret_cast<const char*>(uintptr_t{0x40})};
    Entry plain, hot, off, odd, many;
    plain.Give({&wind, &camo}), hot.Give({&wind, &flir}), off.Give({&flirOff}), odd.Give({&bad}), many.Give(std::vector<Param*>(17, &flir));
    Entry* list[] = {&plain, &hot, &off, &odd, &many, nullptr};
    uint8_t self[0x40] = {};
    const auto give = [&](size_t n) { Put(self, kListFrom, &list[0]), Put(self, kListTo, &list[0] + n); };
    const auto skips = [&] {
        std::string s;
        for (const Entry* e : {&plain, &hot, &off, &odd, &many})
            s += static_cast<char>('0' + e->b[kEntrySkip]);
        return s;
    };
    const std::vector<uint8_t> was(hot.b, hot.b + sizeof(hot.b));
    Held h;
    give(6);
    Hold(self, &Bytes, &Reads, h);
    const std::string during = skips();
    const int held = h.count;
    Release(h);
    const std::string after = skips();
    const bool same = !std::memcmp(was.data(), hot.b, sizeof(hot.b));
    hot.b[kEntrySkip] = 1;  // the game's own skip: left to it
    Hold(self, &Bytes, &Reads, h);
    const int own = h.count;
    Release(h);
    const bool kept = hot.b[kEntrySkip] == 1;
    hot.b[kEntrySkip] = 0;
    give(0);
    Hold(self, &Bytes, &Reads, h);
    int none = h.count;
    Put(self, kListTo, &list[0] + 65);  // (longer than any level's)
    Hold(self, &Bytes, &Reads, h);
    none += h.count;
    Put(self, kListFrom, uintptr_t{0});
    Hold(self, &Bytes, &Reads, h);
    none += h.count;
    std::string live;
    const bool here = SlurpSource("src\\thermalview.cpp", live);
    const std::string hook = Body(live, "void __fastcall BlendHook(uint8_t* self, void*, void* a) {"), set = Body(live, "void HookBlend() {");
    const bool wired = here && Has(hook, "!g_eyes.load(std::memory_order_relaxed) || g_look.load(std::memory_order_relaxed) <= 0 ||\n        !thermallook::KeepOut(") &&
                       Count(hook, "g_blend(self, nullptr, a);") == 2 && hook.find("thermallook::Hold(") < hook.find("thermallook::Release(") && Has(hook, "if (held.count)\n        g_heldAt.store(") &&
                       set.find("!g_sightSeen.load(") < set.find("MH_CreateHook(") && set.find("!g_eyes.load(") < set.find("MH_CreateHook(") && Has(set, "gamebuild::Same(");
    Report("t12", "of six environments only the one with the heat key on is passed over, for the one call; one the game passes over itself, an empty list, one too long and none at all left alone; hooked only at a look through a night sight",
           held == 1 && during == "01000" && after == "00000" && same && own == 0 && kept && none == 0 && wired, "held %d (%s, then %s); the game's own %d; %d otherwise; wired %s", held, during.c_str(), after.c_str(), own, none,
           wired ? "yes" : "NO");
    // A zoom held: the glass last looked through at `glass`, the game's environment in the list from `from` to `to` (0: never), a blend every 14 ms and one frame of 900.
    // How long any of it came through to the eyes, and when the last list was gone through.
    const auto zoom = [](uint32_t glass, uint32_t from, uint32_t to, uint32_t& through, uint32_t& last) {
        uint32_t found = 0;
        through = last = 0;
        for (uint32_t now = 1000; now < 60000; now += now > 20000 && now < 20014 ? 900 : 14) {
            const bool there = from && now >= from && now < to, looked = KeepOut(now, now < glass ? now : glass, found);
            if (looked)
                last = now;
            if (looked && there)
                found = now;
            through += there && !looked ? 14 : 0;
        }
    };
    uint32_t through[3] = {}, last[3] = {};
    zoom(5000, 5300, 40000, through[0], last[0]);  // (35 s of zoom with the gun and its glass gone)
    zoom(5000, 0, 0, through[1], last[1]);         // (lowered, no zoom)
    zoom(5000, 5300, 5900, through[2], last[2]);   // (a short one)
    Report("t12", "a zoom held 35 seconds, its glass gone with the gun at its start, never shows its environment to the eyes; the list left alone again 1.5 s after a glass is lowered with no zoom, 2 s after a zoom's end",
           through[0] == 0 && through[2] == 0 && last[0] >= 40000 && last[0] <= 42000 && last[1] <= 6500 && last[2] <= 7900 && !KeepOut(5, 0, 0) && KeepOut(5, 0xFFFFFFF0u, 0),
           "%u, %u and %u ms of it shown; gone through till %u, %u, %u ms", through[0], through[1], through[2], last[0], last[1], last[2]);
}

// ---- t9: which look a glass has, a frame every 14 ms ----
void Waiting() {
    using namespace thermallook;
    // From a raise at 0: due from `due`, lit from `lit` (0: never); how many frames had look 1, and the first.
    const auto raise = [](Wait& w, uint32_t start, uint32_t due, uint32_t lit, uint32_t dark, uint32_t end, int& ones, uint32_t& first) {
        ones = 0, first = 0;
        for (uint32_t t = 0; t < end; t += 14) {
            const bool isLit = lit && t >= lit && !(dark && t >= dark && t < dark + 200);  // (dark: its picture left out for 200 ms)
            if (LookNow(w, isLit, false, t >= due, start + t) == 1) {
                if (!ones++)
                    first = t;
            }
        }
    };
    int ones[5] = {};
    uint32_t first[5] = {};
    Wait w, never;
    raise(w, 1000, 200, 250, 0, 3000, ones[0], first[0]);        // a plain raise
    raise(w, 9000, 200, 250, 1500, 3000, ones[1], first[1]);     // ... and frames without its picture between
    raise(never, 1000, 200, 0, 0, 3000, ones[2], first[2]);      // no picture ever comes (scopeview 0)
    raise(never, 9000, 5000, 0, 0, 3000, ones[3], first[3]);     // raised anew, never straight before the eye
    raise(w, 20000, 200, 1500, 0, 3000, ones[4], first[4]);      // it comes late
    Wait r;
    const bool refused = LookNow(r, false, true, true, 5000) == 1 && LookNow(r, true, true, true, 5014) == 2;
    const bool due = Due(true, 80.0f, 0.0f, 1500.0f) && !Due(true, 79.0f, 0.0f, 1500.0f) && !Due(false, 200.0f, 0.0f, 1500.0f) && !Due(true, 200.0f, 5000.0f, 1500.0f);
    Report("t9", "the look asked for from the first frame of a raise on, none of look 1's between; look 1 only half a second after a picture was due and never came, till it does; at once when refused",
           ones[0] == 0 && ones[1] == 0 && ones[2] > 100 && first[2] > 700 && first[2] < 730 && ones[3] == 0 && first[4] > 700 && first[4] < 730 && ones[4] * 14 < 800 && ones[4] > 0 && refused && due,
           "look 1 in %d, %d, %d (from %u ms), %d and %d (from %u ms) frames; refused %s; due %s", ones[0], ones[1], ones[2], first[2], ones[3], ones[4], first[4], refused ? "look 1" : "NOT", due ? "as the view turns on" : "NOT SO");
}

// ---- t11: the wiring, read from src ----
void Wiring() {
    std::string zoom, view, post, live, skin;
    if (!SlurpSource("src\\scopezoom.cpp", zoom) || !SlurpSource("src\\scopeview.cpp", view) || !SlurpSource("src\\postpin.cpp", post) || !SlurpSource("src\\thermalview.cpp", live) || !SlurpSource("src\\skin.cpp", skin)) {
        Skip("t11", "the wiring: the sources aren't here");
        return;
    }
    const std::string begin = Body(zoom, "bool Begin(ID3D11DeviceContext* c, const Lens& lens, bool* marked) {");
    const size_t fill = begin.find("thermalview::Fill(lens, ownPicture != nullptr, k.sharpen, k.marksAt)"), upload = begin.find("c->UpdateSubresource(g.constants, 0, nullptr, &k, 0, 0);"),
                 marks = begin.find("k.marksAt[0] ="), set = begin.find("c->PSSetShader(thermalPs ? thermalPs : ownPicture ? g.ownPs : g.ps, nullptr, 0);");
    Report("t11", "scopezoom.cpp: the look's numbers go in after the marks' and before the constants are sent, its shader only when it's ready", marks < fill && fill < upload && upload < set && set != std::string::npos,
           "marks %zd, look %zd, sent %zd, shader %zd", static_cast<ptrdiff_t>(marks), static_cast<ptrdiff_t>(fill), static_cast<ptrdiff_t>(upload), static_cast<ptrdiff_t>(set));
    const std::string setup = Body(view, "void __fastcall ViewSetupHook(uint8_t* self, void*, void* a, uint8_t* view) {");
    const size_t write = setup.find("thermalview::BeforeSetup(view + thermallook::kStateAt, self == g_second);"), own = setup.find("g_viewSetup(self, nullptr, a, view);");
    const size_t note = begin.find("thermalview::Note(lens, looked ? scopeease::Big(widePixels) : widePixels, "), noted = begin.find("scopeview::NoteLens(");
    Report("t11", "scopeview.cpp: the environment written before the view's own setup reads it, for the scope's own picture alone; the lens noted beside the second renderer's note of it",
           write < own && own != std::string::npos && Count(view, "thermalview::") == 1 && noted < note && note != std::string::npos && note < fill, "written %zd, set up %zd; noted %zd", static_cast<ptrdiff_t>(write),
           static_cast<ptrdiff_t>(own), static_cast<ptrdiff_t>(note));
    const std::string before = Body(live, "void BeforeSetup(uint8_t* state, bool second) {");
    const size_t off = before.find("if (g_look.load(std::memory_order_relaxed) <= 0)\n        return;"), eyes = before.find("if (!second) {"), apply = before.find("thermallook::Apply(");
    Report("t11", "thermalview.cpp: BeforeSetup does nothing with the word off, only reads the eyes' environment, writes the scope's own only while a thermal glass is looked through; no lock, no Direct3D and no log there",
           off < eyes && eyes < before.find("if (!Active()) {") && before.find("if (!Active()) {") < apply && apply != std::string::npos && !Has(before, "lock") && !Has(before, "Log(") && !Has(before, "ID3D11"),
           "%zu bytes of it", before.size());
    const size_t sightMarks = skin.find("zoomLens.marks = SightMarks(sight, kind.bodyIndices);"), mark = skin.find("thermalview::Mark(zoomLens, sight.body.indexCount, sight.body.startIndex);");
    const std::string frame = Body(zoom, "void OnFrame() {");
    const size_t maps = frame.find("    ThermalMaps();"), wanted = frame.find("now = clumarks::WantedNow(g_maps);");
    Report("t11", "skin.cpp marks a held sight's lens once its marks are chosen; scopezoom.cpp makes the night sight's marks before the maps waiting are looked through for the game's sheet",
           sightMarks < mark && mark != std::string::npos && mark - sightMarks < 200 && Count(skin, "thermalview::Mark(") == 1 && maps < wanted && wanted != std::string::npos, "marks %zd, marked %zd; made %zd, wanted %zd",
           static_cast<ptrdiff_t>(sightMarks), static_cast<ptrdiff_t>(mark), static_cast<ptrdiff_t>(maps), static_cast<ptrdiff_t>(wanted));
    const std::string marksOf = Body(skin, "const scopemarks::Marks* SightMarks(const HeldSight& s, unsigned gunBody) {"), refused = Body(skin, "const char* SightRefused(const HeldSight& s, unsigned gunBody) {"),
                      cross = Body(live, "const scopemarks::Marks* Cross(unsigned bodyCount, unsigned bodyStart, unsigned gunBody) {");
    const size_t ask = marksOf.find("thermalview::Cross(s.body.indexCount, s.body.startIndex, gunBody)"), first = marksOf.find("MeasuredLine("), let = refused.find("thermalview::Cross(s.body.indexCount, s.body.startIndex, gunBody)"),
                 why = refused.find("s.unmeasuredOn");
    Report("t11", "skin.cpp: the thermal scope's cross and its lens asked for before its row's own word on them, only while the word is on", ask < first && first != std::string::npos && let < why && why != std::string::npos && Has(cross, "g_look.load(std::memory_order_relaxed) > 0 ? irnvsight::CrossOn("),
           "asked %zd, the row's %zd; let %zd, refused %zd", static_cast<ptrdiff_t>(ask), static_cast<ptrdiff_t>(first), static_cast<ptrdiff_t>(let), static_cast<ptrdiff_t>(why));
    const bool never = !Has(Body(live, "bool Fill("), "D3DCompile") && !Has(Body(live, "ID3D11PixelShader* Shader("), "shadercache::Get") && Count(live, "shadercache::Get(") == 1 && !Has(live, "->Map(");
    Report("t11", "thermalview.cpp: nothing compiled but on its own thread, no mapped memory read; the eye's exposure from the pin's own copy", never && Has(Body(post, "bool EyeExposure("), "g_toneMutex"), "%s", never ? "so" : "NOT SO");
    // The pin's copy at any picture width while such a sight is about: asked for once a frame, and by nothing but this; nothing of it scaled there.
    const std::string take = Body(post, "void TakeTone(bool on) {"), tick = Body(live, "void Frame() {"), words = Body(live, "void ReadWords(const char* text) {");
    const bool asks = Has(tick, "postpin::TakeTone(g_look.load(std::memory_order_relaxed) > 0 && Within(now, g_thermalAt.load(") && Has(words, "if (w.look <= 0)\n        postpin::TakeTone(false);") && Count(live, "TakeTone(") == 2;
    const bool gives = take.find("HookLate();") < take.find("Refresh();") && Has(Body(post, "void Refresh() {"), "g_toneTaken.load(") && Has(Body(post, "void Pin::Begin("), "if (!scaled && (sight || g_toneTaken.load(");
    Report("t11", "the eyes' exposure from their tone map at any picture width while a night sight is about: asked for by the frame, the buffers' writes followed first, nothing scaled", asks && gives, "asked %s, given %s", asks ? "yes" : "NO",
           gives ? "yes" : "NO");
    std::string dropped;
    const bool row = SlurpSource("src\\kaffarovwords.h", dropped) && Has(dropped, "sight(moresights::g_irnv, w.sights.irnv || look,") && Has(words, "thermallook::g_on.store(w.look > 0,");
    Report("t11", "the night sight on dropped guns has its row with the thermal word alone (kaffarovwords.h)", row && thermallook::g_on.load(), "%s; without a word %s", row ? "so" : "NOT SO", thermallook::g_on.load() ? "on" : "OFF");
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 1 && !std::strcmp(argv[1], "cost"))
        return Cost();
    Words();
    Chain();
    Environment();
    Curve();
    LookAgainstTable();
    SameBytes();
    Sight();
    Blend();
    Waiting();
    Card card;
    if (card.Open()) {
        ShaderAgainstTwin(card);
        Pictures(card);
    } else if (card.error == "no software graphics card") {
        Skip("t5", "the shader against its twin: no software graphics card (WARP) here");
        Skip("t7", "the pictures: no software graphics card (WARP) here");
    } else {
        Report("t6", "the lens shaders compile", false, "%s", card.error.c_str());
    }
    Wiring();
    std::printf("%d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed;
}
