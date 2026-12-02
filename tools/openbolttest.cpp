// The open-bolt guns kept alike on both sides (issue #37): the server mod's list (server/mods/bfvr-sync/ext/Server/__init__.lua,
// "local openBolts = { ... }", by blueprint name) and the VR mod's (src/pickrules.h kOpenBolts, by the guns' table's shape).
//   o1 the Lua file read (run from the project's folder, as the gate does) and its list found
//   o2 every name in it has a row in the guns' table (recoilguns::ByName) whose shape is an open bolt
//   o3 every open bolt of the VR mod has its row's blueprint in the Lua's list
//   o4 the M240B (closed in the campaign, the owner's call) in neither
// The exit code is the failures.

#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "../src/pickrules.h"
#include "../src/recoilguns.h"

namespace {

int g_failures = 0;
void Check(bool ok, const char* id, const std::string& what) {
    std::printf("%-3s %s  %s\n", id, ok ? "PASS" : "FAIL", what.c_str());
    if (!ok)
        ++g_failures;
}

}  // namespace

int main() {
    const char* path = "server\\mods\\bfvr-sync\\ext\\Server\\__init__.lua";
    std::ifstream file(path, std::ios::binary);
    std::stringstream text;
    text << file.rdbuf();
    const std::string lua = text.str();
    const size_t at = lua.find("local openBolts = {");
    const size_t end = at == std::string::npos ? std::string::npos : lua.find('}', at);
    std::vector<std::string> names;
    for (size_t q = at == std::string::npos ? std::string::npos : lua.find('\'', at); q != std::string::npos && q < end;) {
        const size_t close = lua.find('\'', q + 1);
        if (close == std::string::npos || close > end)
            break;
        names.push_back(lua.substr(q + 1, close - q - 1));
        q = lua.find('\'', close + 1);
    }
    Check(!lua.empty() && at != std::string::npos && !names.empty(), "o1",
          std::string(path) + (lua.empty() ? " not read" : at == std::string::npos ? ": no \"local openBolts = {\"" : ": " + std::to_string(names.size()) + " names"));

    std::string said;
    bool allOpen = true;
    for (const std::string& name : names) {
        const recoilguns::Row* row = recoilguns::ByName(name.c_str());
        const bool open = row && pickrules::OpenBoltOf(row->shape) != nullptr;
        allOpen &= open;
        said += name + (row ? std::string(" -> ") + row->shape + (open ? " open" : " CLOSED") : " -> NO ROW") + "; ";
    }
    Check(!names.empty() && allOpen, "o2", "the Lua's names: " + said);

    std::string missing;
    for (const pickrules::OpenBolt& bolt : pickrules::kOpenBolts) {
        const recoilguns::Row* row = recoilguns::ByName(bolt.shape);
        bool found = false;
        for (const std::string& name : names)
            found |= row && recoilguns::SameName(row->blueprint, name.c_str());
        if (!found)
            missing += std::string(bolt.shape) + " ";
    }
    Check(missing.empty(), "o3", missing.empty() ? std::string("every kOpenBolts gun in the Lua's list (") + std::to_string(std::size(pickrules::kOpenBolts)) + ")"
                                                 : "missing from the Lua's list: " + missing);

    bool m240 = pickrules::OpenBoltOf("m240") != nullptr;
    for (const std::string& name : names)
        m240 |= recoilguns::SameName(name.c_str(), "Weapons/M240/M240");
    Check(!m240, "o4", "the M240B closed on both sides");
    std::printf("%d failed\n", g_failures);
    return g_failures;
}
