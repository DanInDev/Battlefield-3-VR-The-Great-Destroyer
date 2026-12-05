#pragma once
// The launcher's Together page without a window (docs/LAUNCHER.md): the VR directory's list read (server/vr-directory.ps1's GET /servers),
// invite links read and checked, and BF3's level and mode names said as players know them. Engine-free and windowless: tools/launcherlisttest.cpp
// runs it on the directory's own output.
//
// The directory's JSON is ours (vr-directory.ps1 DirList: {"servers":[{"guid":"..","name":"..",..,"age":N},..]}, words cleaned to
// [A-Za-z0-9 _.()-], strings escaped only for \ and "): read here by a small reader that takes any key order and skips what it doesn't know,
// never by a general JSON library.
//
// A join link is vu://join/<guid>[/<password>] (VU's own form; server/vu-server.ps1 invite). Its password is the host's secret (SAFETY.md 3): kept
// apart in Link::password, never in Shown, never logged.

#include <cctype>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

namespace serverlist {

struct Server {
    std::string guid, name, map, mode, version, join;  // join: "open" or "invite"
    int players = 0, max = 0, vr = 0, bots = 0, age = 0;
};

namespace detail {

inline void SkipSpace(std::string_view s, size_t& i) {
    while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i])))
        ++i;
}

// A JSON string at s[i] (the opening quote): its text, \" \\ \/ \n \t \uXXXX (ASCII only; others as '?') read; false if it doesn't end.
inline bool String(std::string_view s, size_t& i, std::string& out) {
    out.clear();
    if (i >= s.size() || s[i] != '"')
        return false;
    for (++i; i < s.size(); ++i) {
        const char c = s[i];
        if (c == '"') {
            ++i;
            return true;
        }
        if (c != '\\') {
            out += c;
            continue;
        }
        if (++i >= s.size())
            return false;
        switch (s[i]) {
        case 'n': out += '\n'; break;
        case 't': out += '\t'; break;
        case 'u': {
            if (i + 4 >= s.size())
                return false;
            const unsigned long code = std::strtoul(std::string(s.substr(i + 1, 4)).c_str(), nullptr, 16);
            out += code < 0x80 ? static_cast<char>(code) : '?';
            i += 4;
            break;
        }
        default: out += s[i]; break;  // \" \\ \/
        }
    }
    return false;
}

// Any JSON value at s[i] skipped (strings, numbers, true/false/null, nested objects and arrays); false if it doesn't end.
inline bool Skip(std::string_view s, size_t& i) {
    SkipSpace(s, i);
    if (i >= s.size())
        return false;
    if (s[i] == '"') {
        std::string ignored;
        return String(s, i, ignored);
    }
    if (s[i] == '{' || s[i] == '[') {
        int depth = 0;
        for (; i < s.size(); ++i) {
            if (s[i] == '"') {
                std::string ignored;
                if (!String(s, i, ignored))
                    return false;
                --i;
            } else if (s[i] == '{' || s[i] == '[') {
                ++depth;
            } else if ((s[i] == '}' || s[i] == ']') && --depth == 0) {
                ++i;
                return true;
            }
        }
        return false;
    }
    while (i < s.size() && s[i] != ',' && s[i] != '}' && s[i] != ']')
        ++i;
    return true;
}

inline int Count(const std::string& text) {
    const long v = std::strtol(text.c_str(), nullptr, 10);
    return v < 0 ? 0 : v > 128 ? 128 : static_cast<int>(v);
}

}  // namespace detail

// The directory's answer read into out (newest first, as it sends them). false, with why, when it isn't the directory's shape at all; a server
// with no 32-hex GUID is left out (counted in skipped).
inline bool ReadDirectory(std::string_view json, std::vector<Server>& out, std::string* why = nullptr, int* skipped = nullptr) {
    using namespace detail;
    out.clear();
    if (skipped)
        *skipped = 0;
    const size_t key = json.find("\"servers\"");
    size_t i = key == std::string_view::npos ? key : json.find('[', key);
    if (i == std::string_view::npos) {
        if (why)
            *why = "no \"servers\" list";
        return false;
    }
    ++i;
    for (;;) {
        SkipSpace(json, i);
        if (i >= json.size()) {
            if (why)
                *why = "the list doesn't end";
            return false;
        }
        if (json[i] == ']')
            return true;
        if (json[i] == ',') {
            ++i;
            continue;
        }
        if (json[i] != '{') {
            if (why)
                *why = "a list entry that isn't an object";
            return false;
        }
        ++i;
        Server sv;
        for (;;) {
            SkipSpace(json, i);
            if (i < json.size() && json[i] == ',') {
                ++i;
                continue;
            }
            if (i < json.size() && json[i] == '}') {
                ++i;
                break;
            }
            std::string name, value;
            if (!String(json, i, name)) {
                if (why)
                    *why = "a broken entry";
                return false;
            }
            SkipSpace(json, i);
            if (i >= json.size() || json[i] != ':') {
                if (why)
                    *why = "a broken entry";
                return false;
            }
            ++i;
            SkipSpace(json, i);
            if (i < json.size() && json[i] == '"') {
                if (!String(json, i, value)) {
                    if (why)
                        *why = "a string that doesn't end";
                    return false;
                }
            } else {
                const size_t start = i;
                if (!Skip(json, i)) {
                    if (why)
                        *why = "a value that doesn't end";
                    return false;
                }
                value = std::string(json.substr(start, i - start));
            }
            if (name == "guid") sv.guid = value;
            else if (name == "name") sv.name = value;
            else if (name == "map") sv.map = value;
            else if (name == "mode") sv.mode = value;
            else if (name == "version") sv.version = value;
            else if (name == "join") sv.join = value == "open" ? "open" : "invite";
            else if (name == "players") sv.players = Count(value);
            else if (name == "max") sv.max = Count(value);
            else if (name == "vr") sv.vr = Count(value);
            else if (name == "bots") sv.bots = Count(value);
            else if (name == "age") sv.age = Count(value);
        }
        bool hex = sv.guid.size() == 32;
        for (const char c : sv.guid)
            hex = hex && std::isxdigit(static_cast<unsigned char>(c));
        if (!hex) {
            if (skipped)
                ++*skipped;
            continue;
        }
        if (sv.join.empty())
            sv.join = "invite";
        out.push_back(sv);
    }
}

struct Link {
    std::string guid;      // 32 hex digits, lower case, no dashes
    std::string password;  // the host's secret; empty for an open server
};

// A join link pasted or clicked: vu://join/<guid>[/<password>] (spaces and a trailing slash round it forgiven, the GUID with or without its dashes,
// in any case). false for anything else (a public VU server's address, a web link, a GUID alone).
inline bool ReadLink(std::string_view text, Link& out) {
    out = Link{};
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front())))
        text.remove_prefix(1);
    while (!text.empty() && (std::isspace(static_cast<unsigned char>(text.back())) || text.back() == '/'))
        text.remove_suffix(1);
    constexpr std::string_view kHead = "vu://join/";
    if (text.size() <= kHead.size())
        return false;
    for (size_t k = 0; k < kHead.size(); ++k)
        if (std::tolower(static_cast<unsigned char>(text[k])) != kHead[k])
            return false;
    text.remove_prefix(kHead.size());
    const size_t slash = text.find('/');
    const std::string_view id = text.substr(0, slash);
    std::string guid;
    for (const char c : id) {
        if (c == '-')
            continue;
        if (!std::isxdigit(static_cast<unsigned char>(c)))
            return false;
        guid += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    if (guid.size() != 32)
        return false;
    out.guid = guid;
    if (slash != std::string_view::npos)
        out.password = std::string(text.substr(slash + 1));
    if (out.password.find('/') != std::string::npos) {
        out = Link{};  // (nothing of a refused link kept)
        return false;
    }
    return true;
}

// The link as the launcher may show it: the GUID's first 8 digits, never the password.
inline std::string Shown(const Link& link) {
    return "vu://join/" + link.guid.substr(0, 8) + "..." + (link.password.empty() ? " (open)" : " (password kept)");
}

// The full link for the VU client (join.ps1 -Link), password included: only ever passed to the client, never shown or written in plain text.
inline std::string Full(const Link& link) { return "vu://join/" + link.guid + (link.password.empty() ? "" : "/" + link.password); }

// BF3's levels and modes as players know them; the name as given when it isn't one of these (a mod's own level).
inline std::string MapName(const std::string& level) {
    struct Pair { const char* level; const char* name; };
    static const Pair kMaps[] = {
        {"MP_001", "Grand Bazaar"}, {"MP_003", "Teheran Highway"}, {"MP_007", "Caspian Border"}, {"MP_011", "Seine Crossing"},
        {"MP_012", "Operation Firestorm"}, {"MP_013", "Damavand Peak"}, {"MP_017", "Noshahr Canals"}, {"MP_018", "Kharg Island"},
        {"MP_Subway", "Operation Metro"}, {"XP1_001", "Strike at Karkand"}, {"XP1_002", "Gulf of Oman"}, {"XP1_003", "Sharqi Peninsula"},
        {"XP1_004", "Wake Island"}, {"XP2_Factory", "Scrapmetal"}, {"XP2_Office", "Operation 925"}, {"XP2_Palace", "Donya Fortress"},
        {"XP2_Skybar", "Ziba Tower"}, {"XP3_Desert", "Bandar Desert"}, {"XP3_Alborz", "Alborz Mountains"}, {"XP3_Shield", "Armored Shield"},
        {"XP3_Valley", "Death Valley"}, {"XP4_Parl", "Azadi Palace"}, {"XP4_Quake", "Epicenter"}, {"XP4_FD", "Markaz Monolith"},
        {"XP4_Rubble", "Talah Market"}, {"XP5_001", "Operation Riverside"}, {"XP5_002", "Nebandan Flats"}, {"XP5_003", "Kiasar Railroad"},
        {"XP5_004", "Sabalan Pipeline"},
    };
    for (const Pair& p : kMaps)
        if (level == p.level)
            return p.name;
    return level;
}

inline std::string ModeName(const std::string& mode) {
    struct Pair { const char* mode; const char* name; };
    static const Pair kModes[] = {
        {"ConquestLarge0", "Conquest Large"}, {"ConquestSmall0", "Conquest"}, {"ConquestAssaultLarge0", "Conquest Assault Large"},
        {"ConquestAssaultSmall0", "Conquest Assault"}, {"ConquestAssaultSmall1", "Conquest Assault"}, {"RushLarge0", "Rush"},
        {"SquadRush0", "Squad Rush"}, {"SquadDeathMatch0", "Squad Deathmatch"}, {"TeamDeathMatch0", "Team Deathmatch"},
        {"TeamDeathMatchC0", "TDM Close Quarters"}, {"Domination0", "Conquest Domination"}, {"GunMaster0", "Gun Master"},
        {"TankSuperiority0", "Tank Superiority"}, {"Scavenger0", "Scavenger"}, {"CaptureTheFlag0", "Capture the Flag"},
        {"AirSuperiority0", "Air Superiority"},
    };
    for (const Pair& p : kModes)
        if (mode == p.mode)
            return p.name;
    return mode;
}

// One line for the list: "BF3 VR Squad - Operation Metro, Team Deathmatch - 3 players (2 in VR), 8 bots - invite".
inline std::string Line(const Server& s) {
    std::string line = (s.name.empty() ? std::string("(no name)") : s.name) + " - " + (s.map.empty() ? std::string("?") : MapName(s.map));
    if (!s.mode.empty())
        line += ", " + ModeName(s.mode);
    line += " - " + std::to_string(s.players) + (s.players == 1 ? " player" : " players");
    if (s.max > 0)
        line += " of " + std::to_string(s.max);
    line += " (" + std::to_string(s.vr) + " in VR)";
    if (s.bots > 0)
        line += ", " + std::to_string(s.bots) + (s.bots == 1 ? " bot" : " bots");
    line += " - " + s.join;
    return line;
}

}  // namespace serverlist
