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

// gunmods.lua (#78), as G: the M4A1's own modifiers as the bench read them, 2026-12-25.
const Case kModCases[] = {
    {"8 a bare gun: the game's own recoil", "local a, b, n = G.Factors(M4, {}); return a == 1 and b == 1 and #n == 0"},
    {"9 the heavy barrel and the foregrip together: 1.15 the size, 0.75 of it sideways",
     "local a, b, n = G.Factors(M4, { U_M4A1_HeavyBarrel = true, U_M4A1_Foregrip = true, U_M4A1_ACOG = true }); return a == 1.15 and b == 0.75 and #n == 2"},
    {"10 the bipod's (only rested) and the laser's (only switched on) are left out",
     "local a, b, n = G.Factors(M4, { U_M4A1_Bipod = true, U_M4A1_Targetpointer = true }); return a == 1 and b == 1 and #n == 0"},
    {"11 a gun without modifiers", "local a, b = G.Factors({}, { U_X = true }); return a == 1 and b == 1"},
};
const char* const kM4 =
    "local M4 = { { name = 'U_M4A1_Bipod', supported = true, light = false, mag = 0.25, side = 0.67 }, { name = 'U_M4A1_Foregrip', supported = false, light = false, mag = 1, side = 0.75 }, "
    "{ name = 'U_M4A1_HeavyBarrel', supported = false, light = false, mag = 1.15, side = 1 }, { name = 'U_M4A1_Targetpointer', supported = false, light = true, mag = 0.5, side = 1 } }\n";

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
        printf("SKIP  1-11 VU's lua.dll isn't on this PC\n");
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
    const std::string mods = ReadText("server\\mods\\bfvr-sync\\ext\\Shared\\gunmods.lua");
    Check(!mods.empty() && has("GunMods.Factors(modifiersOf(weapon), fittedOn(player, weapon))"), "8 the server asks gunmods.lua");
    const auto run = [&](const Case& c, const std::string& before) {
        void* state = newState();
        libs(state);
        // (tostring: lua_tolstring gives nothing for a boolean)
        const std::string chunk = before + "return tostring((function()\n" + c.lua + "\nend)())";
        const bool ran = load(state, chunk.data(), chunk.size(), "=magazinerounds", nullptr) == 0 && call(state, 0, 1, 0, 0, nullptr) == 0;
        const char* said = text(state, -1, nullptr);
        const bool ok = ran && said && std::string(said) == "true";
        Check(ok, c.what);
        if (!ok)
            printf("      %s\n", said ? said : "nothing");
    };
    for (const Case& c : kCases)
        run(c, "local M = (function()\n" + module + "\nend)()\n");
    for (const Case& c : kModCases)
        run(c, "local G = (function()\n" + mods + "\nend)()\n" + kM4);
    printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
