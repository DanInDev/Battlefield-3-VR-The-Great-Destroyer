// The launcher's Host page without a window or a game (src/launcher/hosting.h, hosting.cpp; docs/LAUNCHER.md "Hosted here").
//   h1 Startup.txt values as vu-server.ps1's Get-StartupValue reads them: quoted or not, spaces and CR, a name that only starts the same not taken
//   h2 RCON packets: encoded and read back, split across reads, broken ones refused
//   h3 the login hash: MD5 of the salt's bytes and the password, upper-case hex (RFC 1321's "abc"); a salt that isn't hex refused
//   h4 serverInfo's words: name, counts, mode, map, the password flag and uptime after the team scores, a short answer not ok
//   h5 bfvr-sync's status line; an older server's InvalidArguments not known; the page's game line either way
//   h5b the heartbeat's status line made short for the page
//   h6 the live password against Startup.txt's (never shown): as Startup, another, none
//   h7 the invite link with vu-server.ps1 invite's checks: dashes and capitals in the GUID, a short or odd password refused
//   h8 a whole session against a fake RCON server on loopback: the login checked by its hash, an event acknowledged on the way, two answers in order
//   h9 a wrong password refused by that server; nothing listening said plainly
//   h10 the game's rules ([host] soldier_health, recoil): vars.soldierHealth's answer and the status line's recoil read; only what differs is sent,
//       only what the server said; out-of-range rules clamped; the page's line
//   h11 what is played (hostgame.h): the instance's two files read, odd values kept out; the maps and modes fun-bots has paths for, an expansion
//       only when installed; a script's line with names
// The exit code is the failures.

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#include <cstdio>
#include <string>
#include <thread>
#include <vector>

#include "../src/launcher/hostgame.h"
#include "../src/launcher/hosting.h"

#pragma comment(lib, "ws2_32.lib")

using namespace hosting;

namespace {

int g_failures = 0;
void Check(bool ok, const char* id, const std::string& what) {
    std::printf("%-3s %s  %s\n", id, ok ? "PASS" : "FAIL", what.c_str());
    if (!ok)
        ++g_failures;
}

// A fake VU server's RCON on 127.0.0.1: one connection, the hashed login against `password`, then an event and the answers for serverInfo and
// bfvr.sync status. `acked` says whether the client acknowledged the event.
struct FakeServer {
    SOCKET listener = INVALID_SOCKET;
    unsigned short port = 0;
    std::string password;
    bool acked = false;
    std::thread worker;

    bool Open() {
        listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        sockaddr_in at{};
        at.sin_family = AF_INET, at.sin_addr.s_addr = htonl(INADDR_LOOPBACK), at.sin_port = 0;
        if (bind(listener, reinterpret_cast<sockaddr*>(&at), sizeof(at)) != 0 || listen(listener, 1) != 0)
            return false;
        int size = sizeof(at);
        getsockname(listener, reinterpret_cast<sockaddr*>(&at), &size);
        port = ntohs(at.sin_port);
        worker = std::thread([this] { Serve(); });
        return true;
    }
    void Serve() {
        const SOCKET c = accept(listener, nullptr, nullptr);
        std::string pending;
        const std::string salt = "0a1b2c3d";
        const auto next = [&](uint32_t& header, std::vector<std::string>& words) {
            for (;;) {
                size_t used = 0;
                if (DecodePacket(pending, header, words, used) == Decoded::kPacket) {
                    pending.erase(0, used);
                    return true;
                }
                char chunk[1024];
                const int got = recv(c, chunk, sizeof(chunk), 0);
                if (got <= 0)
                    return false;
                pending.append(chunk, static_cast<size_t>(got));
            }
        };
        const auto reply = [&](uint32_t header, const std::vector<std::string>& words) {
            const std::string p = EncodePacket((header & kSequence) | kFromServer | kResponse, words);
            send(c, p.data(), static_cast<int>(p.size()), 0);
        };
        uint32_t h = 0;
        std::vector<std::string> w;
        bool in = false;
        while (next(h, w)) {
            if ((h & kResponse) && w.size() == 1 && w[0] == "OK") {  // (the client's acknowledgement of our event)
                acked = true;
                continue;
            }
            if (w.size() == 1 && w[0] == "login.hashed") {
                reply(h, {"OK", salt});
            } else if (w.size() == 2 && w[0] == "login.hashed") {
                in = w[1] == LoginHash(salt, password);
                reply(h, {in ? "OK" : "InvalidPasswordHash"});
            } else if (!in) {
                reply(h, {"LogInRequired"});
            } else if (w.size() == 1 && w[0] == "serverInfo") {
                // An event first, as a server sends when a player joins: the client must acknowledge it and keep waiting for its answer.
                const std::string event = EncodePacket(77 | kFromServer, {"player.onJoin", "Someone", "guid"});
                send(c, event.data(), static_cast<int>(event.size()), 0);
                reply(h, {"OK", "BF3 VR", "3", "12", "TeamDeathMatch0", "MP_Subway", "0", "1", "2", "10", "20", "100", "", "false", "false",
                          "true", "5400", "120"});
            } else if (w.size() == 2 && w[0] == "bfvr.sync" && w[1] == "status") {
                reply(h, {"OK", "humans=2 bots=8 vr=1 version=0.2.2 directory=on"});
            } else {
                reply(h, {"UnknownCommand"});
            }
        }
        closesocket(c);
    }
    ~FakeServer() {
        if (listener != INVALID_SOCKET)
            closesocket(listener);
        if (worker.joinable())
            worker.join();
    }
};

}  // namespace

int main() {
    const std::string startup =
        "admin.password \"Rcon1234567890ab\"\r\n  vars.gamePassword   \"Game12345678xyz\"  \r\nvars.serverName \"BF3 VR\"\r\nadmin.passwordOld x\r\n";
    Check(StartupValue(startup, "admin.password") == "Rcon1234567890ab" && StartupValue(startup, "vars.gamePassword") == "Game12345678xyz" &&
              StartupValue(startup, "vars.serverName") == "BF3 VR" && StartupValue(startup, "vars.missing").empty() &&
              StartupValue("admin.password unquoted", "admin.password") == "unquoted",
          "h1", "admin.password, vars.gamePassword (spaces, CR), serverName; a missing one empty; unquoted taken as written");

    const std::string packet = EncodePacket(5, {"serverInfo", "", "a b"});
    uint32_t header = 0;
    std::vector<std::string> words;
    size_t used = 0;
    const Decoded whole = DecodePacket(packet + "rest", header, words, used);
    const Decoded part = DecodePacket(std::string_view(packet).substr(0, packet.size() - 1), header, words, used);
    std::string broken = packet;
    broken[4] = 8;  // (a size under the header's own 12)
    const Decoded bad = DecodePacket(broken, header, words, used);
    DecodePacket(packet, header, words, used);
    Check(whole == Decoded::kPacket && used == packet.size() && part == Decoded::kNeedMore && bad == Decoded::kBroken && header == 5 &&
              words.size() == 3 && words[0] == "serverInfo" && words[1].empty() && words[2] == "a b",
          "h2", "packet of " + std::to_string(packet.size()) + " bytes read back with its empty word; cut short: more needed; bad size refused");

    Check(LoginHash("61", "bc") == "900150983CD24FB0D6963F7D28E17F72" && LoginHash("", "") == "D41D8CD98F00B204E9800998ECF8427E" &&
              LoginHash("zz", "x").empty() && LoginHash("abc", "x").empty(),
          "h3", "MD5(\"abc\") from salt 0x61 + \"bc\": " + LoginHash("61", "bc") + "; non-hex or odd salts refused");

    const Info info = ParseServerInfo({"OK", "BF3 VR", "3", "12", "TeamDeathMatch0", "MP_Subway", "0", "1", "2", "10", "20", "100", "", "false",
                                       "false", "true", "5400", "120"});
    const Info shortInfo = ParseServerInfo({"OK", "x", "1"});
    Check(info.ok && info.name == "BF3 VR" && info.players == 3 && info.max == 12 && info.map == "MP_Subway" && info.mode == "TeamDeathMatch0" &&
              info.passwordKnown && info.passworded && info.uptime == 5400 && !shortInfo.ok,
          "h4", "BF3 VR, 3/12, MP_Subway, password flag after 2 team scores, uptime 5400 s; a short answer not ok");

    const Sync sync = ParseSyncStatus({"OK", "humans=2 bots=8 vr=1 version=0.2.2 directory=on"});
    const Sync old = ParseSyncStatus({"InvalidArguments", "bfvr.sync report|stats"});
    Check(sync.known && sync.humans == 2 && sync.bots == 8 && sync.vr == 1 && sync.version == "0.2.2" && sync.directory && !old.known &&
              GameLine(info, sync) == "Operation Metro, Team Deathmatch: 2 players (1 in VR), 8 bots of 12" &&
              GameLine(info, old).find("3 of 12") != std::string::npos,
          "h5", GameLine(info, sync) + " | older mod: " + GameLine(info, old));

    const std::string shortDir =
        DirectoryLine("directory http://10.0.0.5:47300 (invite), BF3 VR, the (best), squad, heartbeats sent 42, ok 41, last answer: no answer");
    Check(shortDir == "http://10.0.0.5:47300 (invite)  \xc2\xb7  42 heartbeats, 41 ok  \xc2\xb7  last: no answer" &&
              DirectoryLine("directory off (invite), , heartbeats sent 0, ok 0, last answer: off") == "heartbeat off" &&
              DirectoryLine("something else") == "something else",
          "h5b", "the heartbeat's line made short (a name with commas and brackets dropped); off; any other answer as it came");

    {
        const Sync withRecoil = ParseSyncStatus({"OK", "humans=1 bots=30 vr=1 version=0.2.11 directory=off recoil=0.5"});
        const Sync badRecoil = ParseSyncStatus({"OK", "humans=1 bots=0 vr=0 version=0.2.11 directory=off recoil=x"});
        const bool read = withRecoil.known && withRecoil.recoil == 0.5 && sync.recoil < 0 && badRecoil.recoil < 0 && ParseHealth({"OK", "150"}) == 150 &&
                          ParseHealth({"UnknownCommand"}) == -1 && ParseHealth({"OK"}) == -1;
        Rules want;
        want.health = 150, want.recoil = 0.5;
        const auto both = RuleCommands(want, 100, 1.0);
        const auto none = RuleCommands(want, 150, 0.5);
        const auto healthOnly = RuleCommands(want, 100, -1);  // (an older bfvr-sync: its recoil not touched)
        const auto notSaid = RuleCommands(want, -1, -1);
        Rules wild;
        wild.health = 5000, wild.recoil = -2;
        const auto clamped = RuleCommands(wild, 100, 0.5);
        const bool sent = both.size() == 2 && both[0] == std::vector<std::string>{"vars.soldierHealth", "150"} &&
                          both[1] == std::vector<std::string>{"bfvr.sync", "recoil", "0.5"} && none.empty() && healthOnly.size() == 1 &&
                          healthOnly[0][0] == "vars.soldierHealth" && notSaid.empty() && clamped.size() == 2 && clamped[0][1] == "300" &&
                          clamped[1][2] == "1";
        const bool line = RulesLine(150, 0.5) == "soldier health 150%  \xc2\xb7  recoil x0.5" && RulesLine(100, -1) == "soldier health 100%" &&
                          RulesLine(-1, 1.25) == "recoil x1.25" && Multiplier(2.0) == "2" && Multiplier(0.333) == "0.33";
        const Sync withBots = ParseSyncStatus({"OK", "humans=1 bots=30 vr=1 version=0.2.25 directory=off recoil=1.00 bothealth=200"});
        Rules bots;
        bots.botHealth = 200;
        const auto botsSent = RuleCommands(bots, 100, 1.0, 100);
        const auto botsOld = RuleCommands(bots, 100, 1.0, -1);  // (bfvr-sync before 0.2.25: not touched)
        Rules botsWild;
        botsWild.botHealth = 5;
        const bool botRule = withBots.botHealth == 200 && withRecoil.botHealth < 0 && botsSent.size() == 1 &&
                             botsSent[0] == std::vector<std::string>{"bfvr.sync", "bothealth", "200"} && botsOld.empty() &&
                             RuleCommands(botsWild, 100, 1.0, 100)[0][2] == "20" && RuleCommands(bots, 100, 1.0, 200).empty() &&
                             RulesLine(100, 1.0, 200) == "soldier health 100%  \xc2\xb7  recoil x1  \xc2\xb7  bot health 200%";
        Check(botRule, "h10b", "bot health 200 read and sent (#125); an older mod's not touched; 5% clamped to 20; \"" + RulesLine(100, 1.0, 200) + "\"");
        // (#126) Suppression on VR guns: x0-1, said by bfvr-sync 0.2.29 (suppression=), sent only to a mod that says it, clamped to 0-1.
        const Sync withSupp =
            ParseSyncStatus({"OK", "humans=1 bots=30 vr=1 version=0.2.29 directory=off recoil=1.00 bothealth=100 suppression=0.50"});
        Rules supp;
        supp.suppression = 0;
        const auto suppSent = RuleCommands(supp, 100, 1.0, 100, 1.0);
        const auto suppOld = RuleCommands(supp, 100, 1.0, 100, -1);  // (bfvr-sync before 0.2.29: not touched)
        Rules suppWild;
        suppWild.suppression = 4;
        const bool suppRule = withSupp.suppression == 0.5 && withBots.suppression < 0 && suppSent.size() == 1 &&
                              suppSent[0] == std::vector<std::string>{"bfvr.sync", "suppression", "0"} && suppOld.empty() &&
                              RuleCommands(suppWild, 100, 1.0, 100, 0.5)[0][2] == "1" && RuleCommands(supp, 100, 1.0, 100, 0.0).empty() &&
                              RulesLine(100, 1.0, 100, 0.5) == "soldier health 100%  \xc2\xb7  recoil x1  \xc2\xb7  bot health 100%  \xc2\xb7  suppression x0.5";
        Check(suppRule, "h10c", "suppression x0.5 read, x0 sent (#126); an older mod's not touched; x4 clamped to x1; \"" + RulesLine(100, 1.0, 100, 0.5) + "\"");
        // (#167) The game's own recoil and hip spread on VR guns: said by bfvr-sync 0.2.42, off unless set, an older mod's not touched.
        const Sync withFeel = ParseSyncStatus(
            {"OK", "humans=1 bots=30 vr=1 version=0.2.42 directory=off recoil=1.00 bothealth=100 suppression=0.00 gamekick=0.25 spread=1.00"});
        const auto feelSent = RuleCommands(Rules{}, 100, 1.0, 100, 0.2, 0.25, 1.0);
        Rules feelWild;
        feelWild.gameKick = -3, feelWild.spread = 7;
        const auto feelClamped = RuleCommands(feelWild, 100, 1.0, 100, 0.2, 0.25, 0.5);
        Check(withFeel.gameKick == 0.25 && withFeel.spread == 1.0 && withSupp.gameKick < 0 && withSupp.spread < 0 && feelSent.size() == 2 &&
                  feelSent[0] == std::vector<std::string>{"bfvr.sync", "gamekick", "0"} && feelSent[1] == std::vector<std::string>{"bfvr.sync", "spread", "0"} &&
                  RuleCommands(Rules{}, 100, 1.0, 100, 0.2).empty() && RuleCommands(Rules{}, 100, 1.0, 100, 0.2, 0.0, 0.0).empty() && feelClamped.size() == 2 &&
                  feelClamped[0][2] == "0" && feelClamped[1][2] == "1" &&
                  RulesLine(-1, 1.0, -1, -1, 0.25, 0.0) == "recoil x1  \xc2\xb7  game's recoil x0.25  \xc2\xb7  spread x0",
              "h10d", "the game's own recoil and hip spread read, sent as 0 unless set, clamped; an older mod's not touched (#167)");
        // (The owner, 2026-12-27: suppression and recoil each set for the server, what they do and what is seen.)
        const Sync withShares = ParseSyncStatus({"OK", "humans=1 bots=30 vr=1 version=0.2.43 directory=off recoil=1.00 bothealth=100 suppression=0.20 "
                                                       "gamekick=0.00 spread=0.00 recoilaim=0.50 suppressblur=0.30"});
        const auto shares = RuleCommands(Rules{}, 100, 1.0, 100, 0.2, 0.0, 0.0, 0.5, 0.3);
        Check(withShares.aimShare == 0.5 && withShares.blur == 0.3 && withFeel.aimShare < 0 && withFeel.blur < 0 && shares.size() == 2 &&
                  shares[0] == std::vector<std::string>{"bfvr.sync", "recoilaim", "1"} && shares[1] == std::vector<std::string>{"bfvr.sync", "suppressblur", "0"} &&
                  RulesLine(-1, -1, -1, 0.2, -1, -1, 1.0, 0.0) == "suppression x0.2  \xc2\xb7  recoil on shots x1  \xc2\xb7  suppression blur x0",
              "h10e", "recoil on the shots and the suppression's blur read, sent as set; an older mod's not touched");
        Check(read && sent && line, "h10",
              "health 150 and recoil 0.5 read; 100/1.0 live: both sent, as wanted: none, an older mod: health alone, nothing said: none; 5000%/-2 "
              "clamped to 300%/x1; \"" + RulesLine(150, 0.5) + "\"");
    }

    Check(ComparePassword({"OK", "Game12345678xyz"}, "Game12345678xyz") == Password::kAsStartup &&
              ComparePassword({"OK", "other"}, "Game12345678xyz") == Password::kOther && ComparePassword({"OK", ""}, "x") == Password::kNone &&
              ComparePassword({"OK"}, "x") == Password::kNone && ComparePassword({"LogInRequired"}, "x") == Password::kUnknown,
          "h6", "as Startup.txt, another, none (empty or no word), unknown on an error");

    std::string link, why;
    const bool good = InviteLink("01234567-89AB-CDEF-0123-456789ABCDEF\r\n", "Game12345678xyz", link, why);
    std::string l2, w2, l3, w3;
    const bool shortPw = InviteLink("0123456789abcdef0123456789abcdef", "short", l2, w2);
    const bool oddPw = InviteLink("0123456789abcdef0123456789abcdef", "has spaces in it", l3, w3);
    std::string l4, w4;
    const bool badGuid = InviteLink("1234", "Game12345678xyz", l4, w4);
    Check(good && link == "vu://join/0123456789abcdef0123456789abcdef/Game12345678xyz", "h7",
          "the dashed, capital GUID made plain; a link of " + std::to_string(link.size()) + " characters (the test's own made-up password)");
    std::string l5, w5;
    Check(InviteLink("0123456789abcdef0123456789abcdef", "", l5, w5) && l5 == "vu://join/0123456789abcdef0123456789abcdef" &&
              StartupValue(hostgame::WithStartupValue("vars.gamePassword \"old\"\r\n", "vars.gamePassword", ""), "vars.gamePassword").empty(),
          "h7c", "no password: the link is the GUID alone, Startup.txt's line empty");
    Check(!shortPw && l2.empty() && !oddPw && l3.empty() && !badGuid && l4.empty() && !w2.empty() && !w4.empty(), "h7b",
          "refused: a short password, one with spaces, a short GUID; nothing kept");

    WSADATA wsa{};
    WSAStartup(MAKEWORD(2, 2), &wsa);
    {
        FakeServer server;
        server.password = "Rcon1234567890ab";
        const bool open = server.Open();
        const Answers a = Query(server.port, "Rcon1234567890ab", {{"serverInfo"}, {"bfvr.sync", "status"}});
        const bool order = a.words.size() == 2 && ParseServerInfo(a.words[0]).name == "BF3 VR" && ParseSyncStatus(a.words[1]).vr == 1;
        closesocket(server.listener), server.listener = INVALID_SOCKET;
        if (server.worker.joinable())
            server.worker.join();
        Check(open && a.ok && a.listening && order && server.acked, "h8",
              std::string("logged in by hash, event acknowledged: ") + (server.acked ? "yes" : "no") + ", answers: " + std::to_string(a.words.size()) +
                  (a.ok ? "" : " (" + a.why + ")"));
    }
    {
        FakeServer server;
        server.password = "Rcon1234567890ab";
        server.Open();
        const Answers wrong = Query(server.port, "not-the-password", {{"serverInfo"}});
        closesocket(server.listener), server.listener = INVALID_SOCKET;
        if (server.worker.joinable())
            server.worker.join();
        // A port nobody listens on: one just freed.
        SOCKET probe = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        sockaddr_in at{};
        at.sin_family = AF_INET, at.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        bind(probe, reinterpret_cast<sockaddr*>(&at), sizeof(at));
        int size = sizeof(at);
        getsockname(probe, reinterpret_cast<sockaddr*>(&at), &size);
        const unsigned short free = ntohs(at.sin_port);
        closesocket(probe);
        const Answers none = Query(free, "x", {{"serverInfo"}}, 1000);
        Check(!wrong.ok && wrong.listening && wrong.words.empty() && wrong.why.find("refused the login") != std::string::npos && !none.ok &&
                  !none.listening && none.why.find("no server") != std::string::npos,
              "h9", "wrong password: " + wrong.why + "; nothing listening: " + none.why);
    }
    {
        using namespace hostgame;
        const Game none = Read("", ""), set = Read("# a note here too\r\nMP_001 RushLarge0 2\r\nMP_003 TeamDeathMatch0 1\r\n", "tickets=50\r\nbots=0\r\n"),
                   odd = Read("one\n", "tickets=9\nbots=x\n");
        const Game ports = Read("", "tickets=100\r\ngame_port=25300\r\nvu_port=80\r\nadmin_port=47201\r\n");
        const std::string before = "vars.serverName \"x\"\r\n vars.gamePassword \"old\"\r\nadmin.password \"keep\"\r\n";
        const std::string after = WithStartupValue(before, "vars.gamePassword", "abcdefGH2345");
        const std::string one = RandomPassword(), two = RandomPassword();
        Check(ports.gamePort == 25300 && ports.vuPort == 7948 && ports.adminPort == 47201 && none.adminPort == 47200, "h11d", "the ports read; one out of range left as usual");
        Check(StartupValue(after, "vars.gamePassword") == "abcdefGH2345" && StartupValue(after, "admin.password") == "keep" &&
                  after.find("old") == std::string::npos && after.rfind("vars.serverName \"x\"\r\nvars.gamePassword", 0) == 0 &&
                  StartupValue(WithStartupValue("a 1", "vars.gamePassword", "x"), "vars.gamePassword") == "x" && GoodPassword(one) && GoodPassword(two) &&
                  one != two && !GoodPassword("short") && !GoodPassword("with space 1234") && !GoodPassword("under_score_12"),
              "h11e", "the game password's line alone changed; random ones good and different; short or odd ones refused");
        const std::vector<std::string> stems = {"MP_Subway_RushLarge0", "MP_001_TeamDeathMatch0", "MP_001_BFLAG", "COOP_002_TeamDeathMatch0", "MP_001_RushLarge0",
                                                "XP1_001_RushLarge0", "XP2_Skybar_TeamDeathMatch0"};
        const Choices maps = Maps(stems, {false, true, false}), modes = Modes(stems, "MP_001");
        Check(none.map == "MP_Subway" && none.mode == "TeamDeathMatch0" && none.tickets == 100 && none.bots == 8 && set.map == "MP_001" &&
                  set.mode == "RushLarge0" && set.tickets == 50 && set.bots == 0 && odd.map == "MP_Subway" && odd.tickets == 25 && odd.bots == 8,
              "h11", "MapList.txt and bfvr-game.txt read, defaults where they say nothing");
        Check(maps.size() == 3 && maps[0].first == "MP_001" && maps[1].first == "MP_Subway" && maps[2].first == "XP1_001" && modes.size() == 2 &&
                  modes[0].first == "RushLarge0" && modes[1].first == "TeamDeathMatch0",
              "h11b", "the maps by name, an expansion not installed left out; a map's modes");
        Check(Friendly("From the next round: MP_Subway RushLarge0, tickets 50%, 8 bots") == "From the next round: Operation Metro, Rush, tickets 50%, 8 bots",
              "h11c", "a script's line with names");
    }
    WSACleanup();

    std::printf("%s: %d failed\n", g_failures ? "FAIL" : "PASS", g_failures);
    return g_failures;
}
