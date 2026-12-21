// gunstatustest (#107): the players' weapons table (src/gunstatus.h) is whole, and docs/WEAPONS.md holds it as written from it.
// "gunstatustest --write" writes the table into docs/WEAPONS.md between its markers (run from the project's folder, as the gate does).
#include <cstdio>
#include <cstring>
#include <fstream>
#include <set>
#include <sstream>
#include <string>

#include "../src/gunstatus.h"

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
    Check("1: 45 guns, each named once", count == 45 && names.size() == count);
    // 2. The 2026-12-20 server run: 18 magazines and 3 belts by hand (hands-map.md), the M1911 before it.
    Check("2: 22 reloaded by hand on a server (18 magazines, 3 belts, the M1911)", byHand == 22);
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

    std::printf("gunstatustest: %d of %d checks passed\n", g_counted - g_failed, g_counted);
    return g_failed;
}
