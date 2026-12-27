// The launcher's Settings page without a window (src/launcher/settingsfile.h; docs/LAUNCHER.md "Settings").
//   s1 a value read as Windows' GetPrivateProfileString reads it: names without case, spaces trimmed, ';' lines skipped, the right section only
//   s2 a value changed on its own line: every other byte of the file as it was (comments, blank lines, CRLF, the key's own spelling)
//   s3 a missing key added after its section's last setting, with the file's own line break; a missing section added at the end
//   s4 what the player types checked: switches, choices, numbers in range (0 where it means the game's own), the directory's address
//   s5 a step up or down: on the step's grid, held in range, 0 below the lowest where it means the game's own; switches and choices go round
//   s6 the value as the list shows it (0 as what it stands for in each setting)
//   s7 the catalog: no key twice, each default one its own check accepts, each key read by src/config.cpp (directory and [host]: by the launcher)
//   s8 the shipped release/settings/bf3vr.ini: every catalog key it holds passes the page's check, and saving it unchanged changes no byte
//   s9 one standard (the owner, 2026-12-27: "I am defining the current standard"): the page's defaults are the shipped file's values, and those of the file the
//      mod writes when it has none (src/config.cpp's kDefaultIni)
// Run from the repository's root (the gate does): s7 and s8 SKIP without the files. The exit code is the failures.

#include <cstdio>
#include <fstream>
#include <iterator>
#include <set>
#include <string>

#include "../src/launcher/settingsfile.h"

using namespace settingsfile;

namespace {

int g_failures = 0;
void Check(bool ok, const char* id, const std::string& what) {
    std::printf("%-3s %s  %s\n", id, ok ? "PASS" : "FAIL", what.c_str());
    if (!ok)
        ++g_failures;
}

bool ReadFile(const char* path, std::string& text) {
    std::ifstream file(path, std::ios::binary);
    if (!file)
        return false;
    text.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    return true;
}

const Entry* Find(const char* section, const char* key) {
    for (const Entry& e : Catalog())
        if (std::string(e.section) == section && std::string(e.key) == key)
            return &e;
    return nullptr;
}

const char kSample[] =
    "; bf3vr settings.\r\n"
    "\r\n"
    "[general]\r\n"
    "; theater or stereo\r\n"
    "Mode = stereo \r\n"
    "\r\n"
    "[theater]\r\n"
    "screen_distance=2.5\r\n"
    ";screen_width=9\r\n"
    "screen_width=3.2\r\n"
    "\r\n"
    "; the next one\r\n"
    "[together]\r\n"
    "holsters=0\r\n";

}  // namespace

int main() {
    // s1
    {
        std::string v;
        bool ok = Get(kSample, "GENERAL", "mode", v) && v == "stereo";
        ok = ok && Get(kSample, "theater", "screen_width", v) && v == "3.2";  // (not the commented 9)
        ok = ok && !Get(kSample, "general", "screen_width", v);              // (another section's key)
        ok = ok && !Get(kSample, "together", "height", v);
        Check(ok, "s1", "Mode = stereo read as stereo, the commented screen_width skipped, keys only in their own section");
    }
    // s2
    {
        const std::string out = Set(kSample, "general", "mode", "theater");
        std::string expected = kSample;
        expected.replace(expected.find("Mode = stereo "), 14, "Mode=theater");
        Check(out == expected, "s2", "Mode = stereo becomes Mode=theater on its own line, every other byte kept");
        const std::string same = Set(kSample, "theater", "screen_width", "3.2");
        Check(same == kSample, "s2", "a value set to what it is changes nothing");
    }
    // s3
    {
        std::string out = Set(kSample, "theater", "frame", "1");
        std::string expected = kSample;
        expected.insert(expected.find("screen_width=3.2\r\n") + 18, "frame=1\r\n");
        Check(out == expected, "s3", "a missing key goes after its section's last setting, before the blank line and the next comment, with CRLF");
        out = Set(kSample, "together", "height", "1.8");
        Check(out == std::string(kSample) + "height=1.8\r\n", "s3", "the last section's new key at the file's end");
        out = Set(kSample, "world", "pickups", "2");
        Check(out == std::string(kSample) + "\r\n[world]\r\npickups=2\r\n", "s3", "a missing section added at the end with its key");
        out = Set("[a]\nx=1", "b", "y", "2");
        Check(out == "[a]\nx=1\n\n[b]\ny=2\n", "s3", "an LF file with no last line break stays LF");
        out = Set("", "a", "x", "1");
        Check(out == "[a]\nx=1\n", "s3", "an empty file gets the section");
    }
    // s4
    {
        const Entry* mode = Find("general", "mode");
        const Entry* distance = Find("theater", "screen_distance");
        const Entry* shadow = Find("world", "shadowmap_resolution");
        const Entry* dir = Find("together", "directory");
        const Entry* holsters = Find("together", "holsters");
        std::string out, why;
        bool ok = mode && distance && shadow && dir && holsters;
        ok = ok && Normalize(*mode, "Stereo", out, why) && out == "stereo";
        ok = ok && !Normalize(*mode, "both", out, why);
        ok = ok && Normalize(*holsters, " on ", out, why) && out == "1" && Normalize(*holsters, "0", out, why) && out == "0";
        ok = ok && Normalize(*distance, "2.50", out, why) && out == "2.5";
        ok = ok && !Normalize(*distance, "0", out, why) && !Normalize(*distance, "25", out, why) && !Normalize(*distance, "2,5", out, why);
        ok = ok && Normalize(*shadow, "0", out, why) && out == "0" && !Normalize(*shadow, "256", out, why) && Normalize(*shadow, "4096", out, why);
        ok = ok && Normalize(*dir, "http://10.0.0.2:47300", out, why) && Normalize(*dir, "", out, why) && out.empty();
        ok = ok && !Normalize(*dir, "10.0.0.2:47300", out, why) && why.find("http://") != std::string::npos;
        Check(ok, "s4", "choices by value or label, switches as on/off, 2.50 m kept as 2.5, 0 / 25 / 2,5 m refused, the shadow map 0 or 512+, "
                        "the directory an http address or empty (\"" + why + "\")");
    }
    // s5
    {
        const Entry* distance = Find("theater", "screen_distance");
        const Entry* corpse = Find("world", "corpse_seconds");
        const Entry* pickups = Find("world", "pickups");
        const Entry* aim = Find("controllers", "aim");
        bool ok = distance && corpse && pickups && aim;
        ok = ok && Step(*distance, "2.5", 1) == "2.6" && Step(*distance, "2.47", 1) == "2.5" && Step(*distance, "2.47", -1) == "2.4";
        ok = ok && Step(*distance, "20", 1) == "20" && Step(*distance, "0.5", -1) == "0.5";
        ok = ok && Step(*corpse, "0", 1) == "1" && Step(*corpse, "1", -1) == "0" && Step(*corpse, "0", -1) == "0" && Step(*corpse, "601", 1) == "631";
        ok = ok && Step(*pickups, "2", 1) == "0" && Step(*pickups, "0", -1) == "2" && Step(*aim, "1", 1) == "0" && Step(*aim, "0", -1) == "1";
        ok = ok && Step(*distance, "abc", 1) == "2.6";  // (not a number: from the default)
        Check(ok, "s5", "2.47 m up to 2.5 and down to 2.4, held at 0.5 and 20, the bodies' seconds 0 <-> 1, pickups and switches go round");
    }
    // s6
    {
        const Entry* distance = Find("theater", "screen_distance");
        const Entry* fov = Find("stereo", "game_vertical_fov");
        const Entry* shadow = Find("world", "shadowmap_resolution");
        const Entry* pickups = Find("world", "pickups");
        const Entry* aim = Find("controllers", "aim");
        bool ok = distance && fov && shadow && pickups && aim;
        ok = ok && Shown(*distance, "2.5") == "2.5 m" && Shown(*fov, "75") == "75\xc2\xb0" && Shown(*shadow, "0") == "0 (the game's own)";
        const Entry* height = Find("together", "height");
        ok = ok && height && Shown(*height, "0") == "0 (a 1.78 m body)" && Shown(*height, "1.85") == "1.85 m";
        ok = ok && Shown(*pickups, "2") == "Take by hand" && Shown(*aim, "1") == "On" && Shown(*aim, "0.5") == "On" && Shown(*aim, "x") == "Off";
        Check(ok, "s6", "2.5 m, 75 degrees, 0 (the game's own), height 0 as a 1.78 m body, Take by hand, On/Off as the mod's ReadBool reads them");
    }
    // s7
    {
        std::set<std::string> seen;
        bool unique = true, defaults = true;
        for (const Entry& e : Catalog()) {
            unique = seen.insert(std::string(e.section) + "/" + e.key).second && unique;
            std::string out, why;
            if (!Normalize(e, e.fallback, out, why) || out != e.fallback) {
                defaults = false;
                std::printf("    default of %s/%s: \"%s\" (%s)\n", e.section, e.key, e.fallback, why.c_str());
            }
        }
        Check(unique && defaults, "s7", std::to_string(Catalog().size()) + " settings, none twice, every default accepted as written");
        std::string config;
        if (!ReadFile("src\\config.cpp", config)) {
            std::printf("s7  SKIP  src\\config.cpp not found (run from the repository's root)\n");
        } else {
            int missing = 0;
            for (const Entry& e : Catalog()) {
                if (std::string(e.key) == "directory" || std::string(e.section) == "host")
                    continue;  // (the launcher's own: [host] is the Host page's, applied to the server over RCON)
                const std::string read = std::string("L\"") + e.section + "\", L\"" + e.key + "\"";
                if (config.find(read) == std::string::npos)
                    ++missing, std::printf("    not read by config.cpp: [%s] %s\n", e.section, e.key);
            }
            Check(missing == 0, "s7", "every key (directory and [host] aside) is one src/config.cpp reads");
        }
    }
    // s8
    {
        std::string shipped;
        if (!ReadFile("release\\settings\\bf3vr.ini", shipped)) {
            std::printf("s8  SKIP  release\\settings\\bf3vr.ini not found\n");
        } else {
            int held = 0, bad = 0;
            std::string saved = shipped;
            for (const Entry& e : Catalog()) {
                std::string value, out, why;
                if (!Get(shipped, e.section, e.key, value))
                    continue;
                ++held;
                if (!Normalize(e, value, out, why))
                    ++bad, std::printf("    [%s] %s=%s refused: %s\n", e.section, e.key, value.c_str(), why.c_str());
                else
                    saved = Set(saved, e.section, e.key, out);
            }
            Check(held >= 10 && bad == 0, "s8", std::to_string(held) + " of the catalog's keys in the shipped file, each accepted by the page");
            Check(saved == shipped, "s8", "each set to its own value: the file byte for byte as shipped");
        }
    }
    // s9
    {
        std::string shipped, config;
        if (!ReadFile("release\\settings\\bf3vr.ini", shipped) || !ReadFile("src\\config.cpp", config)) {
            std::printf("s9  SKIP  release\\settings\\bf3vr.ini or src\\config.cpp not found\n");
        } else {
            // (kDefaultIni's text: the string literals from its name to its last line)
            std::string own;
            const size_t from = config.find("kDefaultIni[] ="), to = config.find("std::wstring g_path;");
            bool in = false;
            for (size_t i = from; from != std::string::npos && i < to && to != std::string::npos; ++i) {
                if (config[i] == '"')
                    in = !in;
                else if (in && config[i] == '\\' && i + 1 < to)
                    own += config[++i] == 'n' ? '\n' : config[i];
                else if (in)
                    own += config[i];
            }
            int same = 0, bad = 0;
            const auto compare = [&](const std::string& text, const char* which) {
                for (const Entry& e : Catalog()) {
                    std::string value, a, b, why;
                    if (std::string(e.key) == "directory" || !Get(text, e.section, e.key, value))
                        continue;
                    if (Normalize(e, value, a, why) && Normalize(e, e.fallback, b, why) && a == b)
                        ++same;
                    else
                        ++bad, std::printf("    [%s] %s: the page's default %s, %s has %s\n", e.section, e.key, e.fallback, which, value.c_str());
                }
            };
            compare(shipped, "the shipped file");
            const int inShipped = same;
            compare(own, "the mod's own file");
            Check(bad == 0 && inShipped >= 25 && same - inShipped >= 20, "s9",
                  "one standard: " + std::to_string(inShipped) + " defaults as shipped, " + std::to_string(same - inShipped) + " as the mod writes them");
        }
    }
    std::printf("%s (%d failed)\n", g_failures ? "FAILED" : "ALL PASS", g_failures);
    return g_failures;
}
