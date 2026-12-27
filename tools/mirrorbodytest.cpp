// The mirror's body (bfvr-sync's ext/Server/mirrorbody.lua) run in VU's own Lua (client\vubin\lua.dll): a made-up soldier driven by the stick it asks for
// follows a made-up player, face to face and side by side. SKIPs without VU on this PC. What the game makes of the stick is for the bench.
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

struct Case {
    const char* what;
    const char* lua;  // returns true, or anything else (told)
};

// walk: the player goes by `f` and `r` m/s in their own frame, turning `w` rad/s, for `t` s at 30 steps a second; the copy moves at `speed` m/s for a full
// stick (not what the module takes it for), or not at all (wall).
const char* const kWorld = R"lua(
function start(turn)
    me, it = { x = 10, z = -5, yaw = 0.7 }, { x = 12, z = -1 }
    s = M.New(turn); speed = 5; wall = false; most = 0
end
function walk(f, r, w, t)
    for _ = 1, math.floor(t * 30 + 0.5) do
        me.yaw = M.Wrap(me.yaw + w / 30)
        me.x = me.x + (-math.sin(me.yaw) * f - math.cos(me.yaw) * r) / 30
        me.z = me.z + (math.cos(me.yaw) * f - math.sin(me.yaw) * r) / 30
        yaw, throttle, strafe = M.Step(s, 1 / 30, me, it)
        if not wall then
            it.x = it.x + (-math.sin(yaw) * throttle - math.cos(yaw) * strafe) * speed / 30
            it.z = it.z + (math.cos(yaw) * throttle - math.sin(yaw) * strafe) * speed / 30
        end
        most = math.max(most, s.off)
    end
end
function near(a, b, by) return math.abs(a - b) <= by end
)lua";

const Case kCases[] = {
    {"1 a still player's copy stands still", "start(math.pi); walk(0, 0, 0, 2); return throttle == 0 and strafe == 0 and it.x == 12 and it.z == -1"},
    {"2 its yaw is the player's, turned round face to face, always 0 to 2 pi",
     "start(math.pi); walk(0, 0, 0, 0.1); local a = near(M.Off(me.yaw, yaw), -math.pi, 1e-6) or near(M.Off(me.yaw, yaw), math.pi, 1e-6); "
     "me.yaw = 6.2; walk(0, 0, 0, 0.1); return a and yaw >= 0 and yaw < 2 * math.pi or yaw"},
    {"3 face to face, the player walks ahead: the copy comes the other way, forward for it too",
     "start(math.pi); walk(3, 0, 0, 2); return throttle > 0.3 and near(strafe, 0, 0.05) and near(it.x - 12, -(me.x - 10), 0.4) and near(it.z + 1, -(me.z + 5), 0.4) or it.x"},
    {"4 a step to the player's right is one to the copy's own right", "start(math.pi); walk(0, 2, 0, 1); return strafe > 0.2 and near(throttle, 0, 0.05) or strafe"},
    {"5 side by side: the same path, the same way", "start(0); walk(3, 1, 0, 2); return near(it.x - 12, me.x - 10, 0.4) and near(it.z + 1, me.z + 5, 0.4) or it.x"},
    {"6 back and left", "start(0); walk(-2, -1, 0, 1); return throttle < -0.2 and strafe < -0.1 or throttle"},
    {"7 through turns it holds the path, and ends within 10 cm of it (nearer, the stick asked for is too small to send)",
     "start(math.pi); walk(4, 0, 1.5, 6); walk(2, -2, -1, 3); local m = most; walk(0, 0, 0, 2); return m < 0.6 and s.off <= 0.1 and throttle == 0 and s.restarts == 0 or m .. ' ' .. s.off"},
    {"8 a wrong guess of the speed is made up for, slower or faster",
     "start(0); speed = 3.2; walk(3, 0, 0, 5); local slow = most; start(0); speed = 7; walk(3, 0, 0, 5); return slow < 0.8 and most < 0.8 and s.restarts == 0 or slow .. ' ' .. most"},
    {"9 against a wall it gives up and starts from there",
     "start(0); wall = true; walk(3, 0, 0, 2); wall = false; walk(0, 0, 0, 2); return s.restarts == 1 and near(it.x, 12, 1.5) and throttle == 0 or s.restarts"},
    {"10 the player moved far in one step (a respawn): no run after them", "start(0); walk(0, 0, 0, 0.5); me.x = me.x + 80; walk(0, 0, 0, 1); return s.restarts == 1 and near(it.x, 12, 0.01) or it.x"},
    {"11 no time passed: no stick, no fault", "start(0); local y, t, r = M.Step(s, 0, me, it); return y == 0.7 and t == 0 and r == 0"},
};

}  // namespace

int main() {
    std::ifstream file("server\\mods\\bfvr-sync\\ext\\Server\\mirrorbody.lua", std::ios::binary);
    std::stringstream source;
    source << file.rdbuf();
    Check(!source.str().empty(), "0 mirrorbody.lua read");

    char* local = nullptr;
    size_t length = 0;
    _dupenv_s(&local, &length, "LOCALAPPDATA");
    const std::string folder = std::string(local ? local : "") + "\\VeniceUnleashed\\client\\vubin";
    free(local);
    SetDllDirectoryA(folder.c_str());
    HMODULE lua = LoadLibraryA((folder + "\\lua.dll").c_str());
    if (!lua) {
        printf("SKIP  1-11 VU's lua.dll isn't on this PC\n%d checks, %d failed\n", g_checks, g_failed);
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
        const std::string chunk = "M = (function()\n" + source.str() + "\nend)()\n" + kWorld + "return tostring((function()\n" + c.lua + "\nend)())";
        const bool ran = load(state, chunk.data(), chunk.size(), "=mirrorbody", nullptr) == 0 && call(state, 0, 1, 0, 0, nullptr) == 0;
        const char* said = text(state, -1, nullptr);
        Check(ran && said && std::string(said) == "true", c.what);
        if (!ran || !said || std::string(said) != "true")
            printf("      %s\n", said ? said : "nothing");
    }
    printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
