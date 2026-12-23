// gunstatustest (#107): the players' weapons table (src/gunstatus.h) is whole, and docs/WEAPONS.md holds it as written from it.
// "gunstatustest --write" writes the table into docs/WEAPONS.md between its markers (run from the project's folder, as the gate does).
#include <cstdio>
#include <cstring>
#include <fstream>
#include <set>
#include <sstream>
#include <string>

#include "../src/gunstatus.h"
#include "../src/recoilguns.h"

static int g_counted = 0, g_failed = 0;

void Check(const char* name, bool ok) {
    ++g_counted;
    if (!ok)
        ++g_failed;
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", name);
}

static const char* kOpen = "<!-- gunstatus table: written by gunstatustest --write from src/gunstatus.h -->\n";
static const char* kClose = "<!-- /gunstatus table -->\n";

int main(int argc, char** argv) {
    const bool write = argc > 1 && std::strcmp(argv[1], "--write") == 0;

    // 1. Every multiplayer gun of docs/research/hands-map.md's run, once.
    std::set<std::string> names;
    int byHand = 0, game = 0;
    for (const gunstatus::Gun& g : gunstatus::kGuns) {
        names.insert(g.name);
        if (g.reload == gunstatus::Reload::kByHand || g.reload == gunstatus::Reload::kBelt)
            ++byHand;
        if (g.reload == gunstatus::Reload::kGame)
            ++game;
    }
    const size_t count = sizeof(gunstatus::kGuns) / sizeof(gunstatus::kGuns[0]);
    Check("1: 66 guns, each named once (21 of them by the shipped rows, gunshipped.h)", count == 66 && names.size() == count);
    // 2. The 2026-12-20 server run: 18 magazines and 3 belts by hand (hands-map.md), the M1911 before it; the .44 Magnum's cylinder the same day; the
    //    M1014's shells (#38), the MP7 (#117), and the ACR, M27 IAR, L85A2, A-91, SVD and M39 EMR on their own rows, 2026-12-22; the M60E4's belt
    //    the same day (#75); the M40A5's and the SV-98's magazines the same day (#76), the M98B's 2026-12-23, the Type 88's belt (#75),
    //    and the USAS-12's, the PDW-R's and the PP-2000's magazines (#77).
    Check("2: 65 reloaded by hand on a server (52 magazines, 6 belts, the M1911, the .44's and the MP412's cylinders, the M1014's, the 870's, the DAO-12's and the SPAS-12's shells)", byHand == 65);
    // 3. A learned row never claims a reload by hand: none has one yet.
    bool learnedGame = true;
    for (const gunstatus::Gun& g : gunstatus::kGuns)
        if (g.held == gunstatus::Held::kLearned && g.reload != gunstatus::Reload::kGame)
            learnedGame = false;
    Check("3: every learned gun is the game's reload only", learnedGame);

    // 4. docs/WEAPONS.md holds the table as written.
    std::ifstream in("docs/WEAPONS.md", std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    std::string doc = ss.str();
    const bool crlf = doc.find("\r\n") != std::string::npos;  // (--write keeps the file's own line ends)
    for (size_t at; (at = doc.find('\r')) != std::string::npos;)
        doc.erase(at, 1);
    const size_t open = doc.find(kOpen), close = doc.find(kClose);
    const bool marked = in.good() || !doc.empty();
    if (!marked || open == std::string::npos || close == std::string::npos || close < open) {
        Check("4: docs/WEAPONS.md has the table's markers", false);
    } else {
        const size_t from = open + std::strlen(kOpen);
        const std::string table = gunstatus::Table();
        if (write) {
            doc = doc.substr(0, from) + table + doc.substr(close);
            std::string back;
            for (char c : doc)
                back += c == '\n' && crlf ? std::string("\r\n") : std::string(1, c);
            std::ofstream out("docs/WEAPONS.md", std::ios::binary);
            out << back;
            std::printf("docs/WEAPONS.md written (%zu guns)\n", count);
        }
        Check("4: docs/WEAPONS.md's table is src/gunstatus.h's (else: gunstatustest --write)", write || doc.substr(from, close - from) == table);
    }

    // 5. In game (#107): every gun of the guns' table that is a gun (no launcher, gadget, grenade, knife or dummy) finds its row by the table's name, and
    // the words beside the barrel say what isn't done yet, nothing for a gun that's done.
    int found = 0, missing = 0;
    std::string missed;
    for (const recoilguns::Row& r : recoilguns::kRows) {
        const char* b = r.blueprint;
        if (std::strstr(b, "gadgets/") || std::strstr(b, "smaw") || std::strstr(b, "fim92") || std::strstr(b, "fgm148") || std::strstr(b, "m136") ||
            std::strstr(b, "rpg7") || std::strstr(b, "m67") || std::strstr(b, "knife") || std::strstr(b, "machete") || std::strstr(b, "handcuff") ||
            std::strstr(b, "dummy") || std::strstr(b, "m82a3"))
            continue;
        if (gunstatus::Find(r.name))
            ++found;
        else
            ++missing, missed += std::string(" ") + r.name;
    }
    if (missing)
        std::printf("  not found:%s\n", missed.c_str());
    Check("5a: each gun of the guns' table finds its row (ACW-R's by its bracket too)", missing == 0 && found == 66);
    const gunstatus::Gun *dao = gunstatus::Find("DAO-12"), *mcs = gunstatus::Find("870 MCS"), *g36 = gunstatus::Find("G36C"), *m249 = gunstatus::Find("M249");
    // (No gun of the table is the game's reload only any more: a made-up one.)
    const gunstatus::Gun learned{"A gun", "Shotgun", gunstatus::Held::kLearned, gunstatus::Reload::kGame, ""};
    Check("5b: a learned gun says GAME RELOAD ONLY, the DAO-12 and the 870 MCS (their shells by hand since 2026-12-23), the G36C and the M249 nothing",
          dao && mcs && g36 && m249 && std::strcmp(gunstatus::Limit(learned), "GAME RELOAD ONLY") == 0 && !*gunstatus::Limit(*dao) && !*gunstatus::Limit(*mcs) &&
              !*gunstatus::Limit(*g36) && !*gunstatus::Limit(*m249));
    Check("5c: no row for a name not there, or a part of one", !gunstatus::Find("Knife") && !gunstatus::Find("ACW") && !gunstatus::Find("") && !gunstatus::Find(nullptr));

    std::printf("gunstatustest: %d of %d checks passed\n", g_counted - g_failed, g_counted);
    return g_failed;
}
