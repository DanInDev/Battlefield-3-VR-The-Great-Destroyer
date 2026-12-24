// bfvr-sync's magazinerounds.lua (#72) run in VU's own Lua (client\vubin\lua.dll): each magazine keeps its own rounds. The checks are the Lua below;
// one that fails says so by its name. Without VU on this PC it SKIPs; the server script's calls are checked by their text either way.
#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>

namespace {

int g_checks = 0, g_failed = 0;

void Check(bool ok, const char* what) {
    ++g_checks;
    g_failed += !ok;
    printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
}

std::string ReadText(const char* path) {
    std::ifstream file(path, std::ios::binary);
    std::stringstream text;
    text << file.rdbuf();
    return text.str();
}

struct Case {
    const char* what;
    const char* lua;  // returns true, or anything else (told)
};

const Case kCases[] = {
    {"1 a pouch of 217 for magazines of 30: seven full and one of 7", "return M.Text(M.Fit(nil, 217, 30)) == '30+30+30+30+30+30+30+7' or M.Text(M.Fit(nil, 217, 30))"},
    {"2 a half magazine put back comes out half, after the full ones",
     "local m = M.Fit(nil, 60, 30); M.Back(m, 14); local a, b, c, d = M.Take(m), M.Take(m), M.Take(m), M.Take(m); return a == 30 and b == 30 and c == 14 and d == 0"},
    {"3 an empty one isn't kept", "local m = M.Fit(nil, 30, 30); M.Back(m, 0); return #m == 1"},
    {"4 an ammo box tops the part-used ones up, then adds new ones", "return M.Text(M.Fit({30, 14, 3}, 47 + 50, 30)) == '30+30+30+7' or M.Text(M.Fit({30, 14, 3}, 97, 30))"},
    {"5 rounds gone from the pouch leave the emptiest first", "return M.Text(M.Fit({30, 14, 3}, 40, 30)) == '30+10' and #M.Fit({30, 14}, 0, 30) == 0"},
    {"6 a smaller magazine (another capacity learned): none over its size, none lost", "return M.Text(M.Fit({40, 40}, 80, 30)) == '30+30+20' or M.Text(M.Fit({40, 40}, 80, 30))"},
    {"7 a pouch shot out with a change every 11 rounds: no round made or lost, and it ends",
     "local pouch, gun, fired, m, n = 90, 30, 0, nil, 0\n"
     "while gun > 0 and n < 1000 do n = n + 1\n"
     "  local shot = math.min(11, gun); gun = gun - shot; fired = fired + shot\n"
     "  m = M.Fit(m, pouch, 30); M.Back(m, gun); pouch = pouch + gun; gun = M.Take(m); pouch = pouch - gun\n"
     "  if fired + gun + pouch ~= 120 then return 'at ' .. n .. ': ' .. fired + gun + pouch end end\n"
     "return fired == 120 and pouch == 0 or fired .. ' fired, ' .. pouch .. ' left'"},
};

}  // namespace

int main() {
    const std::string module = ReadText("server\\mods\\bfvr-sync\\ext\\Shared\\magazinerounds.lua"), server = ReadText("server\\mods\\bfvr-sync\\ext\\Server\\__init__.lua");
    const auto has = [&](const char* text) { return server.find(text) != std::string::npos; };
    Check(!module.empty() && has("require('__shared/magazinerounds')") && has("MagazineRounds.Fit(own.mags, spare, size)") &&
              has("MagazineRounds.Back(mags, loaded - kept)") && has("take = kept + MagazineRounds.Take(mags) - loaded"),
          "0 the server's 'out' puts the magazine back with its rounds, its 'in' takes the fullest");

    char* local = nullptr;
    size_t length = 0;
    _dupenv_s(&local, &length, "LOCALAPPDATA");
    const std::string folder = std::string(local ? local : "") + "\\VeniceUnleashed\\client\\vubin";
    free(local);
    SetDllDirectoryA(folder.c_str());
    HMODULE lua = LoadLibraryA((folder + "\\lua.dll").c_str());
    if (!lua) {
        printf("SKIP  1-7 VU's lua.dll isn't on this PC\n");
        printf("%d checks, %d failed\n", g_checks, g_failed);
        return g_failed != 0;
    }
    auto newState = reinterpret_cast<void*(__cdecl*)()>(GetProcAddress(lua, "?luaL_newstate@@YAPAUlua_State@@XZ"));
    auto libs = reinterpret_cast<void(__cdecl*)(void*)>(GetProcAddress(lua, "?luaL_openlibs@@YAXPAUlua_State@@@Z"));
    auto load = reinterpret_cast<int(__cdecl*)(void*, const char*, size_t, const char*, const char*)>(GetProcAddress(lua, "?luaL_loadbufferx@@YAHPAUlua_State@@PBDI11@Z"));
    auto call = reinterpret_cast<int(__cdecl*)(void*, int, int, int, intptr_t, void*)>(GetProcAddress(lua, "?lua_pcallk@@YAHPAUlua_State@@HHHHP6AH0HH@Z@Z"));
    auto text = reinterpret_cast<const char*(__cdecl*)(void*, int, size_t*)>(GetProcAddress(lua, "?lua_tolstring@@YAPBDPAUlua_State@@HPAI@Z"));
    if (!newState || !libs || !load || !call || !text) {
        Check(false, "VU's lua.dll has the functions this test calls");
        return 1;
    }
    for (const Case& c : kCases) {
        void* state = newState();
        libs(state);
        // (tostring: lua_tolstring gives nothing for a boolean)
        const std::string chunk = "local M = (function()\n" + module + "\nend)()\nreturn tostring((function()\n" + c.lua + "\nend)())";
        const bool ran = load(state, chunk.data(), chunk.size(), "=magazinerounds", nullptr) == 0 && call(state, 0, 1, 0, 0, nullptr) == 0;
        const char* said = text(state, -1, nullptr);
        const bool ok = ran && said && std::string(said) == "true";
        Check(ok, c.what);
        if (!ok)
            printf("      %s\n", said ? said : "nothing");
    }
    printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
