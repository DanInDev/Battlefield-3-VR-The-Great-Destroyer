// Every Lua file of bfvr-sync compiled (not run) by VU's own Lua (client\vubin\lua.dll). A stray "end" in the client part went through the whole gate on
// 2026-12-24: a script that doesn't compile takes the entire client or server part with it, and VU says so only in its console. Without VU on this PC: SKIP.
#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

namespace {

int g_checks = 0, g_failed = 0;

void Check(bool ok, const std::string& what) {
    ++g_checks;
    g_failed += !ok;
    printf("%s  %s\n", ok ? "PASS" : "FAIL", what.c_str());
}

}  // namespace

int main(int argc, char** argv) {
    const std::filesystem::path root = argc > 1 ? argv[1] : "server\\mods\\bfvr-sync";
    char* local = nullptr;
    size_t length = 0;
    _dupenv_s(&local, &length, "LOCALAPPDATA");
    const std::string folder = std::string(local ? local : "") + "\\VeniceUnleashed\\client\\vubin";
    free(local);
    SetDllDirectoryA(folder.c_str());
    HMODULE lua = LoadLibraryA((folder + "\\lua.dll").c_str());
    if (!lua) {
        printf("SKIP  VU's lua.dll isn't on this PC\n");
        return 0;
    }
    auto newState = reinterpret_cast<void*(__cdecl*)()>(GetProcAddress(lua, "?luaL_newstate@@YAPAUlua_State@@XZ"));
    auto load = reinterpret_cast<int(__cdecl*)(void*, const char*, size_t, const char*, const char*)>(GetProcAddress(lua, "?luaL_loadbufferx@@YAHPAUlua_State@@PBDI11@Z"));
    auto text = reinterpret_cast<const char*(__cdecl*)(void*, int, size_t*)>(GetProcAddress(lua, "?lua_tolstring@@YAPBDPAUlua_State@@HPAI@Z"));
    if (!newState || !load || !text) {
        Check(false, "VU's lua.dll has the functions this test calls");
        return 1;
    }
    const auto compiles = [&](const std::string& code, std::string& why) {
        void* state = newState();
        const bool ok = load(state, code.data(), code.size(), "=script", "t") == 0;
        const char* said = ok ? "" : text(state, -1, nullptr);
        why = said ? said : "?";
        return ok;
    };
    std::string why;
    Check(compiles("local a = 1", why) && !compiles("local a = 1\nend", why), "0 a stray end is refused: " + why);
    int files = 0;
    std::error_code none;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(root, none)) {
        if (entry.path().extension() != ".lua")
            continue;
        ++files;
        std::ifstream in(entry.path(), std::ios::binary);
        const std::string code{std::istreambuf_iterator<char>(in), {}};
        const bool ok = !code.empty() && compiles(code, why);
        Check(ok, std::filesystem::relative(entry.path(), root, none).string() + (ok ? "" : ": " + why));
    }
    // The seated head's angles (#24): qmath.lua run, a look in the world told in a seat's axes and put back from there.
    auto libs = reinterpret_cast<void(__cdecl*)(void*)>(GetProcAddress(lua, "?luaL_openlibs@@YAXPAUlua_State@@@Z"));
    auto call = reinterpret_cast<int(__cdecl*)(void*, int, int, int, intptr_t, void*)>(GetProcAddress(lua, "?lua_pcallk@@YAHPAUlua_State@@HHHHP6AH0HH@Z@Z"));
    std::ifstream math(root / "ext/Client/qmath.lua", std::ios::binary);
    const std::string qmath{std::istreambuf_iterator<char>(math), {}};
    const std::string seat = "local Q = (function()\n" + qmath + R"(
end)()
local d = math.rad
local level = { up = Q.v(0, 1, 0), forward = Q.v(0, 0, 1), left = Q.v(1, 0, 0) }
local function frame(yaw, pitch, roll)
    local t = Q.lookIn(level, d(yaw), d(pitch), d(roll))
    return { up = Q.rotate(t, level.up), forward = Q.rotate(t, level.forward), left = Q.rotate(t, level.left) }
end
local function near(what, a, b, c, x, y, z)
    assert(math.abs(a - d(x)) < 1e-3 and math.abs(b - d(y)) < 1e-3 and math.abs(c - d(z)) < 1e-3,
        string.format('%s: %.2f %.2f %.2f', what, math.deg(a), math.deg(b), math.deg(c)))
end
local function look(f, yaw, pitch, roll) return Q.lookFromSeat(f, d(yaw), d(pitch), d(roll)) end
local a, b, c = look(frame(157, 0, 0), -173, 20, 5)
near('level seat, 30 left', a, b, c, 30, 20, 5)
a, b, c = look(frame(60, 46, 0), 60, 46, 0)
near('along a raised gun: ahead', a, b, c, 0, 0, 0)
a, b, c = look(frame(60, 46, 0), 60, 0, 0)
near('level over a raised gun: down', a, b, c, 0, -46, 0)
a, b, c = look(frame(60, 0, 10), 60, 0, 0)
near('a tilted seat: the roll the other way', a, b, c, 0, 0, -10)
local f = frame(100, 12, -8)
a, b, c = look(f, 140, -25, 7)
local rest = Q.fromBasis(f.up, f.forward, f.left)
local head = Q.mul(Q.lookIn(f, a, b, c), rest)
local seen, want = Q.rotate(head, Q.v(0, 1, 0)), frame(140, -25, 7)
assert(Q.dot(seen, want.forward) > 0.99999, 'the drawn head looks where the player does')
assert(Q.dot(Q.rotate(head, Q.v(1, 0, 0)), want.up) > 0.99999, 'and is rolled as theirs')
)";
    if (!libs || !call) {
        Check(false, "VU's lua.dll has luaL_openlibs and lua_pcallk");
    } else {
        void* state = newState();
        libs(state);
        const bool ran = load(state, seat.data(), seat.size(), "=seat", "t") == 0 && call(state, 0, 0, 0, 0, nullptr) == 0;
        const char* said = ran ? nullptr : text(state, -1, nullptr);
        Check(ran, std::string("the seated head's angles (#24)") + (said ? std::string(": ") + said : ""));
    }
    Check(files >= 10, std::to_string(files) + " files found");
    printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
