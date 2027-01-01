#pragma once
// What the server on this PC plays, as the launcher's Host page shows and offers it (docs/LAUNCHER.md "The game", #69): the level and the mode
// from MapList.txt's first line, the tickets and the bots from Admin\bfvr-game.txt. vu-server.ps1 game writes both files and sets a running
// server; here they're only read, and the menus' choices made from what fun-bots has paths for (its mapfiles\<level>_<mode>.map).

#include <algorithm>
#include <cstdlib>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "launcher/serverlist.h"

namespace hostgame {

constexpr int kTickets[] = {25, 50, 75, 100, 150, 200, 300, 400};  // percent of the mode's own
constexpr int kBots[] = {0, 4, 8, 12, 16, 20, 24, 32, 48, 64, 80, 100, 120};  // more than 24: over both teams (vu-server.ps1's Set-Squad)
constexpr int kSmoothBots = 64;  // measured 2027-01-01, the lowest updates a second of the 30 it runs at: 32 to 80 bots 29 to 36 by how much they fight, 100 and 120 about 17

struct Game {
    std::string map = "MP_Subway", mode = "TeamDeathMatch0";
    int tickets = 100, bots = 8;  // (vu-server.ps1's defaults)
    int gamePort = 25200, vuPort = 7948, adminPort = 47200;
};

inline bool IsName(const std::string& s) {
    return !s.empty() && s.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_") == std::string::npos;
}

// The two files' texts read as vu-server.ps1's Get-Game reads them; what isn't there or isn't right keeps the default.
inline Game Read(const std::string& mapList, const std::string& file) {
    Game g;
    std::istringstream maps(mapList), lines(file);
    for (std::string line; std::getline(maps, line);) {
        std::istringstream words(line);
        std::string map, mode, rounds, more;
        words >> map >> mode >> rounds >> more;
        if (IsName(map) && IsName(mode) && more.empty() && rounds.find_first_not_of("0123456789") == std::string::npos) {
            g.map = map, g.mode = mode;
            break;
        }
    }
    for (std::string line; std::getline(lines, line);) {
        const size_t eq = line.find('=');
        if (eq == std::string::npos)
            continue;
        const std::string value = line.substr(eq + 1, line.find_last_not_of(" \t\r") - eq);
        if (value.empty() || value.size() > 5 || value.find_first_not_of("0123456789") != std::string::npos)
            continue;
        if (line.compare(0, eq, "tickets") == 0)
            g.tickets = std::clamp(std::atoi(value.c_str()), 25, 400);
        else if (line.compare(0, eq, "bots") == 0)
            g.bots = std::min(std::atoi(value.c_str()), 120);
        else if (const int port = std::atoi(value.c_str()); port >= 1024 && port <= 65535) {
            if (line.compare(0, eq, "game_port") == 0)
                g.gamePort = port;
            else if (line.compare(0, eq, "vu_port") == 0)
                g.vuPort = port;
            else if (line.compare(0, eq, "admin_port") == 0)
                g.adminPort = port;
        }
    }
    return g;
}

// A game password the server takes and a join link can carry (vu-server.ps1's start and invite): 12 to 32 letters and digits.
inline bool GoodPassword(const std::string& p) {
    return p.size() >= 12 && p.size() <= 32 && IsName(p) && p.find('_') == std::string::npos;
}

// Startup.txt with a name's line set to "value", every other byte kept; added at the end when it has none.
inline std::string WithStartupValue(const std::string& text, const std::string& name, const std::string& value) {
    const std::string line = name + " \"" + value + "\"";
    for (size_t at = 0; at < text.size();) {
        size_t end = text.find('\n', at);
        end = end == std::string::npos ? text.size() : end;
        const size_t first = text.find_first_not_of(" \t", at);
        const size_t after = first + name.size();
        if (first < end && text.compare(first, name.size(), name) == 0 && after < end && (text[after] == ' ' || text[after] == '\t')) {
            const size_t stop = end > at && text[end - 1] == '\r' ? end - 1 : end;
            return text.substr(0, at) + line + text.substr(stop);
        }
        at = end + 1;
    }
    return text + (text.empty() || text.back() == '\n' ? "" : "\r\n") + line + "\r\n";
}

// A level and a mode the launcher has names for, from "<level>_<mode>" (a mapfile's stem, where the level has an underscore of its own).
inline bool Split(const std::string& stem, std::string& map, std::string& mode) {
    const size_t at = stem.rfind('_');
    if (at == std::string::npos)
        return false;
    map = stem.substr(0, at), mode = stem.substr(at + 1);
    return serverlist::MapName(map) != map && serverlist::ModeName(mode) != mode;
}

// The expansion a level needs (XP1_ to XP5_: the game's Update\Xpack<n>), 0 the game alone.
inline int Expansion(const std::string& map) {
    return map.size() > 3 && map.compare(0, 2, "XP") == 0 && map[2] >= '1' && map[2] <= '9' && map[3] == '_' ? map[2] - '0' : 0;
}

using Choices = std::vector<std::pair<std::string, std::string>>;  // (the game's word, its name), by name

inline void Add(Choices& out, const std::string& word, const std::string& name) {
    for (const auto& c : out)
        if (c.first == word)
            return;
    out.emplace_back(word, name);
}
inline Choices ByName(Choices c) {
    std::stable_sort(c.begin(), c.end(), [](const auto& a, const auto& b) { return a.second < b.second; });
    return c;
}

// The levels to offer: those with paths whose expansion is installed (owned[n]; the game's own levels always).
inline Choices Maps(const std::vector<std::string>& stems, const std::vector<bool>& owned) {
    Choices out;
    std::string map, mode;
    for (const std::string& stem : stems) {
        if (!Split(stem, map, mode))
            continue;
        const size_t pack = static_cast<size_t>(Expansion(map));
        if (pack == 0 || (pack < owned.size() && owned[pack]))
            Add(out, map, serverlist::MapName(map));
    }
    return ByName(out);
}

inline Choices Modes(const std::vector<std::string>& stems, const std::string& level) {
    Choices out;
    std::string map, mode;
    for (const std::string& stem : stems)
        if (Split(stem, map, mode) && map == level)
            Add(out, mode, serverlist::ModeName(mode));
    return ByName(out);
}

// A script's line with the game's words as names: "MP_Subway RushLarge0, tickets 50%" -> "Operation Metro, Rush, tickets 50%".
inline std::string Friendly(const std::string& line) {
    std::istringstream words(line);
    std::string out;
    for (std::string word; words >> word;) {
        const bool comma = word.back() == ',';
        const std::string bare = comma ? word.substr(0, word.size() - 1) : word;
        const std::string map = serverlist::MapName(bare), mode = serverlist::ModeName(bare);
        out += (out.empty() ? "" : " ") + (map != bare ? map + "," : mode != bare ? mode + (comma ? "," : "") : word);
    }
    return out;
}

}  // namespace hostgame
