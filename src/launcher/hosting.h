#pragma once
// The launcher's Host page without a window (docs/LAUNCHER.md "Hosted here", #69): the server on this PC as server/vu-server.ps1 sets it up and
// starts it, read over RCON instead of a PowerShell per look.
//   Startup.txt values (vu-server.ps1's Get-StartupValue); the Frostbite RCON packet (its ConvertTo-RconPacket / Read-RconPacket) and the hashed
//   login (Invoke-Rcon); serverInfo's words; bfvr-sync's "bfvr.sync status" line (server/mods/bfvr-sync, 0.2.2); the invite link with
//   vu-server.ps1 invite's own checks.
// Nothing here prints, keeps or returns a password except the invite link itself, which the page puts on the clipboard and never shows.

#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

#include "launcher/serverlist.h"

namespace hosting {

// The quoted value of a Startup.txt line such as: admin.password "...". Empty when the line isn't there.
inline std::string StartupValue(std::string_view text, std::string_view name) {
    size_t at = 0;
    while (at <= text.size()) {
        const size_t end = text.find('\n', at);
        std::string_view line = text.substr(at, end == std::string_view::npos ? std::string_view::npos : end - at);
        at = end == std::string_view::npos ? text.size() + 1 : end + 1;
        const auto trim = [](std::string_view s) {
            const size_t first = s.find_first_not_of(" \t\r");
            if (first == std::string_view::npos)
                return std::string_view();
            return s.substr(first, s.find_last_not_of(" \t\r") - first + 1);
        };
        line = trim(line);
        const size_t gap = line.find_first_of(" \t");
        if (gap == std::string_view::npos || line.substr(0, gap) != name)
            continue;
        std::string_view value = trim(line.substr(gap));
        while (!value.empty() && value.front() == '"')
            value.remove_prefix(1);
        while (!value.empty() && value.back() == '"')
            value.remove_suffix(1);
        return std::string(value);
    }
    return {};
}

// ---- RCON (Frostbite remote administration, as Procon speaks it) ----
// uint32 header (bit 31 sent by the server, bit 30 a response, bits 0-29 the sequence), uint32 packet size, uint32 word count, then each word as
// uint32 length, its bytes and a zero byte. Little endian.
constexpr uint32_t kFromServer = 0x80000000u, kResponse = 0x40000000u, kSequence = 0x3FFFFFFFu;
constexpr uint32_t kMaxPacket = 1u << 20;  // (vu-server.ps1 allows 16 MB; serverInfo and status are a few hundred bytes)

inline void PutU32(std::string& out, uint32_t v) {
    for (int i = 0; i < 4; ++i)
        out.push_back(static_cast<char>((v >> (8 * i)) & 0xFF));
}
inline uint32_t GetU32(std::string_view in, size_t at) {
    uint32_t v = 0;
    for (int i = 0; i < 4; ++i)
        v |= static_cast<uint32_t>(static_cast<unsigned char>(in[at + i])) << (8 * i);
    return v;
}

inline std::string EncodePacket(uint32_t header, const std::vector<std::string>& words) {
    std::string body;
    for (const std::string& w : words) {
        PutU32(body, static_cast<uint32_t>(w.size()));
        body += w;
        body.push_back('\0');
    }
    std::string out;
    PutU32(out, header);
    PutU32(out, static_cast<uint32_t>(12 + body.size()));
    PutU32(out, static_cast<uint32_t>(words.size()));
    return out + body;
}

enum class Decoded { kPacket, kNeedMore, kBroken };

// One packet from the front of a buffer: its header and words, and how many bytes it took.
inline Decoded DecodePacket(std::string_view in, uint32_t& header, std::vector<std::string>& words, size_t& used) {
    words.clear();
    if (in.size() < 12)
        return Decoded::kNeedMore;
    const uint32_t size = GetU32(in, 4), count = GetU32(in, 8);
    if (size < 12 || size > kMaxPacket || count > size)
        return Decoded::kBroken;
    if (in.size() < size)
        return Decoded::kNeedMore;
    header = GetU32(in, 0);
    size_t at = 12;
    for (uint32_t i = 0; i < count; ++i) {
        if (at + 4 > size)
            return Decoded::kBroken;
        const uint32_t length = GetU32(in, at);
        if (at + 4 + length + 1 > size || in[at + 4 + length] != '\0')
            return Decoded::kBroken;
        words.emplace_back(in.substr(at + 4, length));
        at += 4 + length + 1;
    }
    used = size;
    return Decoded::kPacket;
}

// login.hashed's answer: MD5 of the salt's bytes (given as hex) then the password, as upper-case hex (hosting.cpp, Windows CNG). Empty when the
// salt isn't hex.
std::string LoginHash(const std::string& saltHex, const std::string& password);

// A new game password as vu-server.ps1 setup makes one: 14 letters and digits, no look-alikes, from Windows' random numbers.
std::string RandomPassword();

// One RCON session on 127.0.0.1: the hashed login, then each command in turn. Events the server sends meanwhile are acknowledged and skipped.
struct Answers {
    bool ok = false;
    bool listening = false;  // something took the connection (a server, perhaps still loading)
    std::string why;         // when not ok: no server, the login refused, no answer in time
    std::vector<std::vector<std::string>> words;  // one per command, in order
};
Answers Query(unsigned short port, const std::string& password, const std::vector<std::vector<std::string>>& commands, unsigned timeoutMs = 2500);

// ---- What the page shows ----

// serverInfo: OK, name, players, max, mode, map, rounds played, rounds total, team count N, N scores, target score, online state, ranked,
// PunkBuster, has a game password, uptime (s), round time (s), ... (BF3's R-38 order; VU's server answers the same words).
struct Info {
    bool ok = false;
    std::string name, mode, map;
    int players = 0, max = 0;
    bool passworded = false, passwordKnown = false;
    long uptime = -1;
};

inline int Number(const std::string& s, int fallback = 0) {
    if (s.empty())
        return fallback;
    char* end = nullptr;
    const long v = std::strtol(s.c_str(), &end, 10);
    return end && *end == '\0' ? static_cast<int>(v) : fallback;
}

inline Info ParseServerInfo(const std::vector<std::string>& w) {
    Info info;
    if (w.size() < 6 || w[0] != "OK")
        return info;
    info.ok = true;
    info.name = w[1], info.players = Number(w[2]), info.max = Number(w[3]), info.mode = w[4], info.map = w[5];
    if (w.size() > 8) {
        const int teams = Number(w[8], -1);
        const size_t after = 9 + static_cast<size_t>(teams < 0 ? 0 : teams);
        if (teams >= 0 && teams <= 16 && w.size() > after + 5) {
            info.passwordKnown = w[after + 4] == "true" || w[after + 4] == "false";
            info.passworded = w[after + 4] == "true";
            info.uptime = Number(w[after + 5], -1);
        }
    }
    return info;
}

// "bfvr.sync status": OK, "humans=<n> bots=<n> vr=<n> version=<v> directory=on|off". An older bfvr-sync answers InvalidArguments: not known.
struct Sync {
    bool known = false;
    int humans = 0, bots = 0, vr = 0;
    std::string version;
    bool directory = false;
    double recoil = -1;  // the server's recoil multiplier (bfvr-sync 0.2.11); -1 not said (older)
    int botHealth = -1;  // the bots' health in percent (bfvr-sync 0.2.25, #125); -1 not said (older)
    double suppression = -1;  // suppression's effect on a VR player's gun, x0-1 (bfvr-sync 0.2.29, #126); -1 not said (older)
    double gameKick = -1;     // what is left of the game's own recoil on a VR player's gun, x0-1 (bfvr-sync 0.2.42, #167); -1 not said (older)
    double spread = -1;       // and of its hip spread
    double aimShare = -1;     // how much of the drawn kick moves the shots, x0-1 (bfvr-sync 0.2.43); -1 not said (older)
    double blur = -1;         // how much of the suppression's blur is drawn, x0-1 (the same)
};

inline Sync ParseSyncStatus(const std::vector<std::string>& w) {
    Sync s;
    if (w.size() < 2 || w[0] != "OK")
        return s;
    int found = 0;
    std::string_view line = w[1];
    while (!line.empty()) {
        const size_t gap = line.find(' ');
        const std::string_view pair = line.substr(0, gap);
        line = gap == std::string_view::npos ? std::string_view() : line.substr(gap + 1);
        const size_t eq = pair.find('=');
        if (eq == std::string_view::npos)
            continue;
        const std::string key(pair.substr(0, eq)), value(pair.substr(eq + 1));
        if (key == "humans")
            s.humans = Number(value), ++found;
        else if (key == "bots")
            s.bots = Number(value), ++found;
        else if (key == "vr")
            s.vr = Number(value), ++found;
        else if (key == "version")
            s.version = value;
        else if (key == "directory")
            s.directory = value == "on";
        else if (key == "recoil") {
            char* end = nullptr;
            const double v = std::strtod(value.c_str(), &end);
            if (end && *end == '\0' && v >= 0 && v <= 10)
                s.recoil = v;
        } else if (key == "bothealth") {
            const int v = Number(value, -1);
            s.botHealth = v >= 0 && v <= 1000 ? v : -1;
        } else if (key == "suppression") {
            char* end = nullptr;
            const double v = std::strtod(value.c_str(), &end);
            if (end && *end == '\0' && v >= 0 && v <= 1)
                s.suppression = v;
        } else if (key == "recoilaim" || key == "suppressblur") {
            char* end = nullptr;
            const double v = std::strtod(value.c_str(), &end);
            if (end && *end == '\0' && v >= 0 && v <= 1)
                (key == "recoilaim" ? s.aimShare : s.blur) = v;
        } else if (key == "gamekick" || key == "spread") {
            char* end = nullptr;
            const double v = std::strtod(value.c_str(), &end);
            if (end && *end == '\0' && v >= 0 && v <= 1)
                (key == "spread" ? s.spread : s.gameKick) = v;
        }
    }
    s.known = found == 3;
    return s;
}

// ---- The game's rules this PC's server is held to: [host] in bf3vr.ini (the Settings page's HOSTING) ----
// Soldier health: VU's own vars.soldierHealth (BF3's, percent of the normal 100 points; read back 100 on our server, 2026-12-14). Recoil: no server
// var has one (VU's docs list none), so bfvr-sync carries a multiplier to every VR player's mod (bfvr.sync recoil <x>; the mod's kick scaled).
// Bot health (#125): bfvr-sync divides a bot's damage by it (bfvr.sync bothealth <percent>), on top of the soldier health everyone has.
constexpr int kHealthLow = 20, kHealthHigh = 300;
constexpr double kRecoilHigh = 3.0;
struct Rules {
    int health = 100;     // percent
    double recoil = 1.0;  // x
    int botHealth = 100;  // percent
    double suppression = 0.2;  // x, 0-1: the scatter suppression gives a VR player's gun, every gun alike (#126; 1: a degree, fully suppressed)
    double gameKick = 0.0;     // x, 0-1: the game's own recoil left under the mod's drawn kick (#167)
    double spread = 0.0;       // x, 0-1: the hip's spread, from the sights' (0) to the game's hip fire (1) (#167)
    double aimShare = 1.0;     // x, 0-1: how much of the kick drawn on the gun moves the shots (1: they go where the kicked barrel points)
    double blur = 0.0;         // x, 0-1: how much of the suppression's blur is drawn
};

inline Rules ClampRules(Rules r) {
    r.health = r.health < kHealthLow ? kHealthLow : r.health > kHealthHigh ? kHealthHigh : r.health;
    r.recoil = !(r.recoil >= 0) ? 1.0 : r.recoil > kRecoilHigh ? kRecoilHigh : r.recoil;
    r.botHealth = r.botHealth < kHealthLow ? kHealthLow : r.botHealth > kHealthHigh ? kHealthHigh : r.botHealth;
    for (double* x : {&r.suppression, &r.gameKick, &r.spread, &r.aimShare, &r.blur})
        *x = !(*x >= 0) ? 0.0 : *x > 1.0 ? 1.0 : *x;
    return r;
}

// vars.soldierHealth's answer: OK <percent>; -1 not known.
inline int ParseHealth(const std::vector<std::string>& w) {
    if (w.size() < 2 || w[0] != "OK")
        return -1;
    const int v = Number(w[1], -1);
    return v >= 0 && v <= 1000 ? v : -1;
}

// A multiplier as the commands and the page write it: up to two decimals, no trailing zeros ("1", "0.5", "1.25").
inline std::string Multiplier(double v) {
    char text[32];
    std::snprintf(text, sizeof(text), "%.2f", v);
    std::string s = text;
    while (s.size() > 1 && s.back() == '0')
        s.pop_back();
    if (!s.empty() && s.back() == '.')
        s.pop_back();
    return s;
}

// The commands that bring the live server to the rules: only what differs, and only what the server said (a health it didn't answer, or a
// bfvr-sync too old to say its recoil, is left alone).
inline std::vector<std::vector<std::string>> RuleCommands(const Rules& want, int liveHealth, double liveRecoil, int liveBotHealth = -1,
                                                          double liveSuppression = -1, double liveGameKick = -1, double liveSpread = -1,
                                                          double liveAimShare = -1, double liveBlur = -1) {
    std::vector<std::vector<std::string>> out;
    const Rules w = ClampRules(want);
    if (liveHealth >= 0 && liveHealth != w.health)
        out.push_back({"vars.soldierHealth", std::to_string(w.health)});
    if (liveRecoil >= 0 && (liveRecoil - w.recoil > 0.005 || w.recoil - liveRecoil > 0.005))
        out.push_back({"bfvr.sync", "recoil", Multiplier(w.recoil)});
    if (liveBotHealth >= 0 && liveBotHealth != w.botHealth)
        out.push_back({"bfvr.sync", "bothealth", std::to_string(w.botHealth)});
    // (Compared as sent, two decimals: a hand-written 0.125 goes as 0.13 and reads back 0.13, never sent again each look: the review of 579ad73.)
    const auto share = [&out](const char* name, double wanted, double live) {
        const double sent = std::strtod(Multiplier(wanted).c_str(), nullptr);
        if (live >= 0 && (live - sent > 0.001 || sent - live > 0.001))
            out.push_back({"bfvr.sync", name, Multiplier(wanted)});
    };
    share("suppression", w.suppression, liveSuppression);
    share("gamekick", w.gameKick, liveGameKick);
    share("spread", w.spread, liveSpread);
    share("recoilaim", w.aimShare, liveAimShare);
    share("suppressblur", w.blur, liveBlur);
    return out;
}

// The page's rules: "soldier health 150%  ·  recoil x0.5  ·  bot health 200%", what the server says (-1: not known, left out).
inline std::string RulesLine(int health, double recoil, int botHealth = -1, double suppression = -1, double gameKick = -1, double spread = -1,
                             double aimShare = -1, double blur = -1) {
    std::string line;
    if (health >= 0)
        line = "soldier health " + std::to_string(health) + "%";
    if (recoil >= 0)
        line += (line.empty() ? "" : "  \xc2\xb7  ") + std::string("recoil x") + Multiplier(recoil);
    if (botHealth >= 0)
        line += (line.empty() ? "" : "  \xc2\xb7  ") + std::string("bot health ") + std::to_string(botHealth) + "%";
    if (suppression >= 0)
        line += (line.empty() ? "" : "  \xc2\xb7  ") + std::string("suppression x") + Multiplier(suppression);
    if (gameKick >= 0)
        line += (line.empty() ? "" : "  \xc2\xb7  ") + std::string("game's recoil x") + Multiplier(gameKick);
    if (spread >= 0)
        line += (line.empty() ? "" : "  \xc2\xb7  ") + std::string("spread x") + Multiplier(spread);
    if (aimShare >= 0)
        line += (line.empty() ? "" : "  \xc2\xb7  ") + std::string("recoil on shots x") + Multiplier(aimShare);
    if (blur >= 0)
        line += (line.empty() ? "" : "  \xc2\xb7  ") + std::string("suppression blur x") + Multiplier(blur);
    return line;
}

// The live server's game password against Startup.txt's (vu-server.ps1 status): never shown, only whether they agree.
enum class Password { kUnknown, kAsStartup, kOther, kNone };
inline Password ComparePassword(const std::vector<std::string>& answer, const std::string& startup) {
    if (answer.empty() || answer[0] != "OK")
        return Password::kUnknown;
    if (answer.size() < 2 || answer[1].empty())
        return Password::kNone;
    return answer[1] == startup ? Password::kAsStartup : Password::kOther;
}

// vu://join/<guid>/<password> from server-guid.txt's text and Startup.txt's vars.gamePassword, refused as vu-server.ps1 invite refuses.
inline bool InviteLink(std::string_view guidText, const std::string& password, std::string& link, std::string& why) {
    link.clear();
    std::string guid;
    for (char c : guidText)
        if (c != '-' && c != ' ' && c != '\t' && c != '\r' && c != '\n')
            guid.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
    if (guid.size() != 32 || guid.find_first_not_of("0123456789abcdef") != std::string::npos) {
        why = "server-guid.txt doesn't hold the server's 32-digit GUID (start the server once and copy it from its window)";
        return false;
    }
    bool plain = password.size() >= 12 || password.empty();  // (empty: a server without one, its link the GUID alone)
    for (char c : password)
        plain = plain && std::isalnum(static_cast<unsigned char>(c));
    if (!plain) {
        why = "vars.gamePassword in Startup.txt is shorter than 12, or has characters a link can't carry";
        return false;
    }
    link = "vu://join/" + guid + (password.empty() ? "" : "/" + password);
    return true;
}

// bfvr.sync directory's status, "directory <url> (<join>), <name>, heartbeats sent <n>, ok <n>, last answer: <text>", made short for one line:
// "<url> (<join>) · 42 heartbeats, 42 ok · last: ok" (the name is the STATE line's already). Off: "heartbeat off". Not that form: as it came.
inline std::string DirectoryLine(const std::string& said) {
    if (said.rfind("directory off", 0) == 0)
        return "heartbeat off";
    const size_t open = said.find(" ("), close = said.find("), "), sent = said.find(", heartbeats sent "), ok = said.find(", ok "),
                 last = said.find(", last answer: ");
    if (said.rfind("directory ", 0) != 0 || open == std::string::npos || close == std::string::npos || sent == std::string::npos ||
        ok == std::string::npos || last == std::string::npos || !(open < close && close < sent && sent < ok && ok < last))
        return said;
    const std::string url = said.substr(10, open - 10), join = said.substr(open + 2, close - open - 2);
    const std::string beats = said.substr(sent + 18, ok - sent - 18), oks = said.substr(ok + 5, last - ok - 5), answer = said.substr(last + 15);
    return url + " (" + join + ")  \xc2\xb7  " + beats + " heartbeats, " + oks + " ok  \xc2\xb7  last: " + answer;
}

// The page's game line: "Operation Metro, Team Deathmatch: 3 of 12 players (2 in VR), 8 bots".
inline std::string GameLine(const Info& info, const Sync& sync) {
    if (!info.ok)
        return "";
    std::string line = serverlist::MapName(info.map) + ", " + serverlist::ModeName(info.mode) + ": ";
    if (sync.known) {
        line += std::to_string(sync.humans) + (sync.humans == 1 ? " player" : " players") + " (" + std::to_string(sync.vr) + " in VR), " +
                std::to_string(sync.bots) + (sync.bots == 1 ? " bot" : " bots") + " of " + std::to_string(info.max);
    } else {
        line += std::to_string(info.players) + " of " + std::to_string(info.max) + " (bots counted in; bfvr-sync older than 0.2.2 says no more)";
    }
    return line;
}

}  // namespace hosting
