// The launcher's Together page without a window (src/launcher/serverlist.h, src/launcher/invites.h; docs/LAUNCHER.md).
//   l1 the directory's answer as server/vr-directory.ps1's DirList writes it: every field read, newest first, the join kind
//   l2 any key order, unknown keys and nested values skipped, a server with a bad GUID left out, broken answers refused with why
//   l3 join links: VU's form with and without a password, dashes and capitals, a trailing slash; a web link, a GUID alone, a short GUID refused
//   l4 shown: never the password; full: the link VU is started with
//   l5 BF3's levels and modes by their names; a level not known as given; the list's line
//   l6 invites kept with DPAPI: saved and read back; the file holds no password, GUID or name in plain text; a GUID put again replaces
//   l7 a broken or foreign file refused, nothing half-read
//   l8 the browser's table: the directory's servers marked when invited, then the invites it doesn't list; each cell
//   l9 sorted by a column: numbers as numbers, either way, the not-seen invites last
//   l10 the search (every word, any case) and the VR players filter
//   l11 the host's own directory (bfvr-directory.txt's url=), the fallback when bf3vr.ini names none
//   l12 an invite's last-known state: remembered from the directory, saved encrypted (version 2), read back, kept through Put; a version 1 file read
//   l13 an unlisted invite in the table: last map, mode and version, never its old counts; "5 min ago"
// The exit code is the failures.

#include <windows.h>
#include <dpapi.h>

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "../src/launcher/invites.h"
#include "../src/launcher/serverlist.h"

namespace {

int g_failures = 0;
void Check(bool ok, const char* id, const std::string& what) {
    std::printf("%-3s %s  %s\n", id, ok ? "PASS" : "FAIL", what.c_str());
    if (!ok)
        ++g_failures;
}

std::string FileBytes(const std::wstring& path) {
    std::ifstream f(path, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}

}  // namespace

int main() {
    using namespace serverlist;

    // DirList's own format (server/vr-directory.ps1): one line, fixed key order.
    const std::string answer =
        R"({"servers":[{"guid":"0123456789abcdef0123456789abcdef","name":"BF3 VR Squad","map":"MP_Subway","mode":"TeamDeathMatch0","players":3,"max":12,)"
        R"("vr":2,"bots":8,"version":"0.2.1","join":"invite","age":4},{"guid":"fedcba9876543210fedcba9876543210","name":"Open \"VR\" night","map":"XP1_004",)"
        R"("mode":"ConquestLarge0","players":1,"max":64,"vr":1,"bots":0,"version":"0.2.1","join":"open","age":20}]})";
    std::vector<Server> list;
    std::string why;
    const bool read = ReadDirectory(answer, list, &why);
    Check(read && list.size() == 2 && list[0].name == "BF3 VR Squad" && list[0].players == 3 && list[0].max == 12 && list[0].vr == 2 && list[0].bots == 8 &&
              list[0].version == "0.2.1" && list[0].join == "invite" && list[0].age == 4 && list[1].name == "Open \"VR\" night" && list[1].join == "open",
          "l1", read ? std::to_string(list.size()) + " servers read, the first " + (list.empty() ? "-" : Line(list[0])) : "refused: " + why);

    int skipped = 0;
    std::vector<Server> odd;
    const bool oddRead = ReadDirectory(
        R"( { "extra": {"a": [1, {"b": "]"}]}, "servers" : [ { "age": 7, "future": {"x": [1,2]}, "join": "maybe", "guid": "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA" },)"
        R"( {"guid": "nothex", "name": "x"}, {"guid":"0123456789abcdef0123456789abcdef","players":500,"vr":-3} ] } )",
        odd, &why, &skipped);
    std::string broken1, broken2, broken3;
    std::vector<Server> none;
    const bool r1 = ReadDirectory("<html>busy</html>", none, &broken1), r2 = ReadDirectory(R"({"servers":[{"guid":"0123)", none, &broken2),
               r3 = ReadDirectory(R"({"servers":[3]})", none, &broken3);
    Check(oddRead && odd.size() == 2 && skipped == 1 && odd[0].age == 7 && odd[0].join == "invite" && odd[1].players == 128 && odd[1].vr == 0 && !r1 && !r2 &&
              !r3 && !broken1.empty() && !broken2.empty() && !broken3.empty(),
          "l2", "keys in any order, unknown ones skipped, 1 bad GUID left out, counts clamped; refused: " + broken1 + " / " + broken2 + " / " + broken3);

    Link a, b, c, d;
    const bool la = ReadLink("  vu://join/0123456789ABCDEF0123456789abcdef/s3cretPass99/ ", a);
    const bool lb = ReadLink("VU://JOIN/01234567-89ab-cdef-0123-456789abcdef", b);
    const bool lc = ReadLink("https://example.com/vu://join/0123456789abcdef0123456789abcdef/x", c), ld = ReadLink("0123456789abcdef0123456789abcdef", d);
    Link e, f;
    const bool le = ReadLink("vu://join/0123456789abcdef/pw", e), lf = ReadLink("vu://join/0123456789abcdef0123456789abcdef/pw/extra", f);
    Check(la && a.guid == "0123456789abcdef0123456789abcdef" && a.password == "s3cretPass99" && lb && b.guid == a.guid && b.password.empty() && !lc && !ld &&
              !le && !lf && f.password.empty(),
          "l3", "the link with a password, the dashed GUID without; a web link, a GUID alone, a short GUID and an extra part refused (nothing kept)");

    // (the link goes on join.ps1's command line: a quote in it would begin arguments of its own)
    bool odd1 = false;
    for (const char* tail : {"x\" -IniOnly \"", "a b", "a-b", "a%20b", "a\tb", "p\xc3\xa9"}) {
        Link g;
        odd1 = odd1 || ReadLink(std::string("vu://join/0123456789abcdef0123456789abcdef/") + tail, g) || !g.guid.empty() || !g.password.empty();
    }
    Check(!odd1, "l3b", "a password with anything but letters and digits refused, as join.ps1 and the server have it (nothing kept)");

    Check(Shown(a).find("s3cret") == std::string::npos && Shown(a) == "vu://join/01234567... (password kept)" && Shown(b) == "vu://join/01234567... (open)" &&
              Full(a) == "vu://join/0123456789abcdef0123456789abcdef/s3cretPass99" && Full(b) == "vu://join/0123456789abcdef0123456789abcdef",
          "l4", Shown(a) + "; " + Shown(b));

    Check(MapName("MP_Subway") == "Operation Metro" && MapName("XP1_004") == "Wake Island" && MapName("XP5_004") == "Sabalan Pipeline" &&
              MapName("MyMod_Level") == "MyMod_Level" && ModeName("ConquestLarge0") == "Conquest Large" && ModeName("NewMode9") == "NewMode9" &&
              Line(list.empty() ? Server{} : list[0]) == "BF3 VR Squad - Operation Metro, Team Deathmatch - 3 players of 12 (2 in VR), 8 bots - invite",
          "l5", list.empty() ? "-" : Line(list[1]));

    {
        // An invite kept by an older launcher with such a password: left out, the others read.
        wchar_t folder[MAX_PATH];
        GetTempPathW(MAX_PATH, folder);
        const std::wstring file = std::wstring(folder) + L"bf3vr-launcherlisttest-odd-" + std::to_wstring(GetCurrentProcessId()) + L".dat";
        std::vector<invites::Invite> kept;
        const bool read = invites::Save(file, {{"Odd", Link{"bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb", "x\" -Browse"}}, {"Good", a}}) && invites::Load(file, kept);
        DeleteFileW(file.c_str());
        Check(read && kept.size() == 1 && kept[0].name == "Good" && kept[0].link.password == a.password, "l5b",
              "a kept invite whose password no link can carry is left out, the one after it read: " + std::to_string(kept.size()));
    }

    wchar_t temp[MAX_PATH];
    GetTempPathW(MAX_PATH, temp);
    const std::wstring path = std::wstring(temp) + L"bf3vr-launcherlisttest-" + std::to_wstring(GetCurrentProcessId()) + L"\\invites.dat";
    std::vector<invites::Invite> saved = {{"Dan's squad", a}, {"Open night", b}};
    invites::Invite changed{"Dan's squad, new password", a};
    changed.link.password = "n3wPass77";
    invites::Put(saved, changed);
    invites::Put(saved, {"Third", Link{"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", ""}});
    std::string sw, lw;
    std::vector<invites::Invite> back;
    const bool savedOk = invites::Save(path, saved, &sw), loaded = savedOk && invites::Load(path, back, &lw);
    const std::string bytes = FileBytes(path);
    const bool plain = bytes.find("n3wPass77") != std::string::npos || bytes.find("0123456789abcdef") != std::string::npos ||
                       bytes.find("squad") != std::string::npos;
    Check(savedOk && loaded && back.size() == 3 && back[0].name == "Dan's squad, new password" && back[0].link.password == "n3wPass77" &&
              back[1].link.password.empty() && back[2].name == "Third" && !bytes.empty() && !plain,
          "l6", savedOk ? (loaded ? std::to_string(back.size()) + " read back, " + std::to_string(bytes.size()) + " bytes, " + (plain ? "PLAIN TEXT IN IT" : "nothing in plain text")
                                  : "not read: " + lw)
                        : "not saved: " + sw);

    {
        std::ofstream broken(path, std::ios::binary | std::ios::trunc);
        broken << "not a DPAPI blob";
    }
    std::vector<invites::Invite> junk = {{"left over", a}};
    std::string jw;
    const bool junkRead = invites::Load(path, junk, &jw);
    std::vector<invites::Invite> missing = {{"left over", a}};
    const bool noFile = invites::Load(path + L".none", missing);
    Check(!junkRead && junk.empty() && !jw.empty() && noFile && missing.empty(), "l7", "a foreign file: " + jw + "; no file: an empty list");

    // The browser's table: the two servers above, one invited, plus an invite the directory doesn't list.
    const std::vector<Known> known = {{"0123456789abcdef0123456789abcdef", "Dan's squad"}, {"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", "Down tonight"}};
    std::vector<Entry> table = Merge(list, known);
    Check(table.size() == 3 && table[0].listed && table[0].invited && table[1].listed && !table[1].invited && !table[2].listed && table[2].invited &&
              Cell(table[0], Column::kPlayers) == "3/12" && Cell(table[0], Column::kAccess) == "Invite kept" && Cell(table[1], Column::kAccess) == "Open" &&
              Cell(table[2], Column::kAccess) == "Invited, not seen" && Cell(table[2], Column::kMap) == "-" && Cell(table[2], Column::kName) == "Down tonight",
          "l8", "merged: " + Cell(table[0], Column::kName) + " (" + Cell(table[0], Column::kAccess) + "), " + Cell(table[1], Column::kName) + " (" +
                    Cell(table[1], Column::kAccess) + "), " + Cell(table[2], Column::kName) + " (" + Cell(table[2], Column::kAccess) + ")");

    std::vector<Entry> byVr = table, byName = table, byPlayersDown = table;
    std::sort(byVr.begin(), byVr.end(), [](const Entry& x, const Entry& y) { return Less(x, y, Column::kVr); });
    std::sort(byName.begin(), byName.end(), [](const Entry& x, const Entry& y) { return Less(x, y, Column::kName); });
    std::sort(byPlayersDown.begin(), byPlayersDown.end(), [](const Entry& x, const Entry& y) { return Less(x, y, Column::kPlayers, true); });
    Check(byVr[0].server.vr == 1 && byVr[1].server.vr == 2 && !byVr[2].listed && byName[0].server.name == "BF3 VR Squad" && !byName[2].listed &&
              byPlayersDown[0].server.players == 3 && !byPlayersDown[2].listed,
          "l9", "sorted by VR up, by name, by players down: numbers as numbers, the not-seen invite last every time");

    Check(Matches(table[0], "metro", false) && Matches(table[0], "SQUAD team", false) && !Matches(table[0], "wake", false) &&
              Matches(table[1], "wake conquest", false) && Matches(table[1], "XP1_004", false) && Matches(table[0], "", true) &&
              !Matches(table[2], "", true) && Matches(table[2], "down", false),
          "l10", "search: every word in the name, map or mode, any case, the level's own name too; VR only: listed with VR players");

    // l11: the host's own directory from bfvr-directory.txt (as vu-server.ps1 directory writes it), the fallback for an empty [together] directory=.
    const std::string hostFile = "# made by vu-server.ps1 directory\r\nname=BF3 VR\r\n  URL= http://127.0.0.1:47300 \r\njoin=invite\r\ntoken=abc123\r\n";
    Check(HostDirectory(hostFile) == "http://127.0.0.1:47300" && HostDirectory("url=https://dir.example/x\n") == "https://dir.example/x" &&
              HostDirectory("url=ftp://x\n").empty() && HostDirectory("token=abc\nname=x").empty() && HostDirectory("").empty() &&
              HostDirectory("url=").empty(),
          "l11", "the host's directory: url= read in any case with spaces and CRLF, http(s) only, nothing from token=");

    // l12: last-known state (phase 6, option A): remembered from the directory, saved in version 2, read back; Put keeps it; seen moves only
    // when the line changed or kSeenStep passed.
    {
        Server live;
        live.guid = "0123456789abcdef0123456789abcdef", live.name = "BF3 VR Squad", live.map = "MP_Subway", live.mode = "TeamDeathMatch0";
        live.version = "0.2.3", live.join = "invite", live.players = 3, live.max = 12, live.vr = 2, live.bots = 8, live.age = 4;
        std::vector<invites::Invite> mine = {{"Dan's squad", a}, {"Down tonight", Link{"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", ""}}};
        const bool first = invites::Remember(mine, {live}, 1000000);
        const bool again = invites::Remember(mine, {live}, 1000000 + 30);                      // same line, 30 s on: nothing to save
        const long long seenAfterAgain = mine[0].seen;
        const bool late = invites::Remember(mine, {live}, 1000000 + invites::kSeenStep);       // the step passed
        Server moved = live;
        moved.map = "XP1_004";
        const bool changedLine = invites::Remember(mine, {moved}, 1000000 + invites::kSeenStep + 5);
        invites::Put(mine, {"Dan's squad (new link)", a});                                     // a new link for it: last-known kept
        const std::wstring path2 = path + L".v2";
        std::vector<invites::Invite> read2;
        const bool rt = invites::Save(path2, mine, nullptr) && invites::Load(path2, read2, nullptr);
        const std::string bytes2 = FileBytes(path2);
        Check(first && !again && seenAfterAgain == 1000000 && late && changedLine && mine[1].seen == 0 && rt && read2.size() == 2 &&
                  read2[0].name == "Dan's squad (new link)" && read2[0].seen == 1000000 + invites::kSeenStep + 5 && read2[0].last.map == "XP1_004" &&
                  read2[0].last.players == 3 && read2[0].last.vr == 2 && read2[0].last.bots == 8 && read2[0].last.max == 12 &&
                  read2[0].last.version == "0.2.3" && read2[0].link.password == a.password && read2[1].seen == 0 && read2[1].last.map.empty() &&
                  bytes2.find("XP1_004") == std::string::npos,
              "l12", "remembered when listed, saved and read back (version 2, nothing in plain text), kept through Put, seen moved only on a change or the step");

        // A version 1 file (as launchers before 2026-12-14 wrote it) still reads: names, links, nothing last-known.
        std::string v1 = "bf3vr-invites 1\n0123456789abcdef0123456789abcdef\ts3cretPass99\tOld squad\naaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\t\tOld open\n";
        static const wchar_t kEnt[] = L"bf3vr launcher invites";
        DATA_BLOB in{static_cast<DWORD>(v1.size()), reinterpret_cast<BYTE*>(v1.data())}, sealed{}, ent{sizeof(kEnt), reinterpret_cast<BYTE*>(const_cast<wchar_t*>(kEnt))};
        bool wrote = CryptProtectData(&in, L"test", &ent, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &sealed) != FALSE;
        if (wrote) {
            std::ofstream f(path2, std::ios::binary | std::ios::trunc);
            f.write(reinterpret_cast<const char*>(sealed.pbData), sealed.cbData);
            LocalFree(sealed.pbData);
        }
        std::vector<invites::Invite> old;
        const bool oldRead = wrote && invites::Load(path2, old, nullptr);
        Check(oldRead && old.size() == 2 && old[0].name == "Old squad" && old[0].link.password == "s3cretPass99" && old[0].seen == 0 &&
                  old[1].name == "Old open" && old[1].link.password.empty(),
              "l12b", "a version 1 invites file read: names and links, no last-known state");
        DeleteFileW(path2.c_str());

        // l13: the table shows an unlisted invite's last-known map, mode and version, never its old counts; the "ago" wording.
        std::vector<Known> k2 = {{read2[0].link.guid, read2[0].name, read2[0].last, read2[0].seen}, {"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", "Down tonight"}};
        std::vector<Entry> t2 = Merge({}, k2);
        Check(t2.size() == 2 && !t2[0].listed && t2[0].seen == read2[0].seen && Cell(t2[0], Column::kMap) == "Wake Island" &&
                  Cell(t2[0], Column::kMode) == ModeName("TeamDeathMatch0") && Cell(t2[0], Column::kVersion) == "0.2.3" &&
                  Cell(t2[0], Column::kPlayers) == "-" && Cell(t2[0], Column::kVr) == "-" && Cell(t2[0], Column::kName) == "Dan's squad (new link)" &&
                  Cell(t2[1], Column::kMap) == "-" && t2[1].seen == 0 &&
                  Ago(100, 130) == "just now" && Ago(100, 100 + 300) == "5 min ago" && Ago(100, 100 + 3 * 3600) == "3 h ago" &&
                  Ago(100, 100 + 3 * 86400) == "3 days ago" && Ago(0, 500).empty(),
              "l13", "an unlisted invite: last map " + Cell(t2[0], Column::kMap) + ", counts '-'; ago: " + Ago(100, 100 + 3 * 3600));
    }

    DeleteFileW(path.c_str());
    RemoveDirectoryW(path.substr(0, path.find_last_of(L'\\')).c_str());
    std::printf("%s: %d failed\n", g_failures ? "FAIL" : "PASS", g_failures);
    return g_failures;
}
