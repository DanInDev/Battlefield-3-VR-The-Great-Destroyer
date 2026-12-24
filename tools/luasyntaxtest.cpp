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
    Check(files >= 10, std::to_string(files) + " files found");
    printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
