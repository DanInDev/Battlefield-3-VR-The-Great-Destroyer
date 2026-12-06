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
// The exit code is the failures.

#include <windows.h>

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

    Check(Shown(a).find("s3cret") == std::string::npos && Shown(a) == "vu://join/01234567... (password kept)" && Shown(b) == "vu://join/01234567... (open)" &&
              Full(a) == "vu://join/0123456789abcdef0123456789abcdef/s3cretPass99" && Full(b) == "vu://join/0123456789abcdef0123456789abcdef",
          "l4", Shown(a) + "; " + Shown(b));

    Check(MapName("MP_Subway") == "Operation Metro" && MapName("XP1_004") == "Wake Island" && MapName("XP5_004") == "Sabalan Pipeline" &&
              MapName("MyMod_Level") == "MyMod_Level" && ModeName("ConquestLarge0") == "Conquest Large" && ModeName("NewMode9") == "NewMode9" &&
              Line(list.empty() ? Server{} : list[0]) == "BF3 VR Squad - Operation Metro, Team Deathmatch - 3 players of 12 (2 in VR), 8 bots - invite",
          "l5", list.empty() ? "-" : Line(list[1]));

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

    DeleteFileW(path.c_str());
    RemoveDirectoryW(path.substr(0, path.find_last_of(L'\\')).c_str());
    std::printf("%s: %d failed\n", g_failures ? "FAIL" : "PASS", g_failures);
    return g_failures;
}
