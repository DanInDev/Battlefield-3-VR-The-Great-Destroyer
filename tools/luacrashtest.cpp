// luacrash.h against VU's own lua.dll (Lua 5.4.2): a script calls a C function that crashes as VU's did; the state found among its stack's words and the
// script's calls told by file and line. SKIPs its library part without VU installed.
#include <cstddef>

#include "../src/luacrash.h"

#include <cstdlib>
#include <string>

namespace {
int g_checks = 0, g_failed = 0;
void Check(bool ok, const char* what) {
    ++g_checks;
    g_failed += !ok;
    printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
}
luacrash::Api g_api;
char g_text[600];
int g_told = -1;

int Filter(EXCEPTION_POINTERS* info) {
    uintptr_t words[96] = {};
    const auto* stack = reinterpret_cast<const uintptr_t*>(info->ContextRecord->Esp);
    for (int i = 0; i < 96; ++i)
        words[i] = stack[i];
    g_told = luacrash::Tell(g_api, words, 96, g_text, sizeof(g_text));
    return EXCEPTION_EXECUTE_HANDLER;
}
__declspec(noinline) int Deep(void* state, int index, void* again) {
    volatile int* nothing = nullptr;
    return state && again && index ? *nothing : 0;
}
int __cdecl Crashing(void* state) {
    __try {
        return Deep(state, 1, state);
    } __except (Filter(GetExceptionInformation())) {
    }
    return 0;
}
}  // namespace

int main() {
    using namespace luacrash;
    const uintptr_t words[] = {0xE5C2065C, 1, 0x716F15C0, 0xFFFFFFFF, 0xE5C20708, 0x65240468, 0xE5C2065C, 1, 0x18ECF108, 0x18ECFEF4, 0xE5C2065C, 1, 0x18ECFEF4, 3, 3, 3};
    Check(StateIn(words, 16, 0) == 0xE5C2065C, "1 the crash's own stack: its lua_State the word seen most");
    Check(StateIn(words, 16, 1) == 0x18ECFEF4 && StateIn(words, 16, 2) == 0, "2 the next best after it, then none");
    Check(StateIn(words, 0, 0) == 0, "3 no words: none");
    char text[64] = "x";
    Check(Tell(Api{}, words, 16, text, sizeof(text)) == 0 && !text[0], "4 no lua.dll: nothing told");

    char* local = nullptr;
    size_t length = 0;
    _dupenv_s(&local, &length, "LOCALAPPDATA");
    const std::string folder = std::string(local ? local : "") + "\\VeniceUnleashed\\client\\vubin";
    free(local);
    SetDllDirectoryA(folder.c_str());
    HMODULE lua = LoadLibraryA((folder + "\\lua.dll").c_str());
    if (!lua) {
        printf("SKIP  5-8 VU's lua.dll isn't on this PC\n");
        printf("%d checks, %d failed\n", g_checks, g_failed);
        return g_failed != 0;
    }
    g_api = Find(lua);
    Check(g_api.Has(), "5 VU's lua.dll: lua_getstack and lua_getinfo found by name");
    const auto at = reinterpret_cast<uintptr_t>(lua);
    const uintptr_t inside[] = {0x00010004, at + 0x15C0}, outside[] = {0x00010004, at - 4, 0xFFFFFFFF};
    Check(Through(lua, inside, 2) && !Through(lua, outside, 3) && !Through(nullptr, inside, 2), "5a lua.dll on the crash's stack or not: told apart");
    static uintptr_t junk[64];
    for (int i = 0; i < 64; ++i)
        junk[i] = i % 2 ? 0x10 : reinterpret_cast<uintptr_t>(junk);
    char none[200] = "x";
    const uintptr_t bad[] = {0x00010004, 0x00010004, reinterpret_cast<uintptr_t>(junk), reinterpret_cast<uintptr_t>(junk)};
    Tell(g_api, bad, 4, none, sizeof(none));
    Check(Calls(g_api, 0x00010004, none, sizeof(none)) == 0 && !none[0], "5b words that are no state: nothing told, and no fault gets out");
    auto newState = reinterpret_cast<void*(__cdecl*)()>(GetProcAddress(lua, "?luaL_newstate@@YAPAUlua_State@@XZ"));
    auto load = reinterpret_cast<int(__cdecl*)(void*, const char*, size_t, const char*, const char*)>(GetProcAddress(lua, "?luaL_loadbufferx@@YAHPAUlua_State@@PBDI11@Z"));
    auto call = reinterpret_cast<int(__cdecl*)(void*, int, int, int, intptr_t, void*)>(GetProcAddress(lua, "?lua_pcallk@@YAHPAUlua_State@@HHHHP6AH0HH@Z@Z"));
    auto push = reinterpret_cast<void(__cdecl*)(void*, int(__cdecl*)(void*), int)>(GetProcAddress(lua, "?lua_pushcclosure@@YAXPAUlua_State@@P6AH0@ZH@Z"));
    auto global = reinterpret_cast<void(__cdecl*)(void*, const char*)>(GetProcAddress(lua, "?lua_setglobal@@YAXPAUlua_State@@PBD@Z"));
    void* state = newState && load && call && push && global ? newState() : nullptr;
    Check(state != nullptr, "6 a state of its own");
    if (state) {
        push(state, Crashing, 0);
        global(state, "crashing");
        const char script[] = "local function step()\n\tlocal x = 1\n\tcrashing(x)\n\treturn x\nend\nlocal y = step()\nreturn y\n";
        const int loaded = load(state, script, sizeof(script) - 1, "@ext/Client/lights.lua", nullptr);
        const int ran = loaded == 0 ? call(state, 0, 0, 0, 0, nullptr) : -1;
        printf("      told %d: %s\n", g_told, g_text);
        Check(ran == 0 && g_told == 3, "7 a crash in a C function the script called: three calls told, the script plays on");
        Check(strstr(g_text, "ext/Client/lights.lua:3 step") && strstr(g_text, "ext/Client/lights.lua:6"), "8 the lines that called: 3 in step, 6 in the file");
        // #138: another thread at work in a Lua of its own is found by its state, and not for this one's.
        static void* busy = newState();
        static decltype(call) run = call;
        const char forever[] = "while true do end";
        Check(load(busy, forever, sizeof(forever) - 1, "@forever", nullptr) == 0, "9 a script that never ends, for another thread");
        CloseHandle(CreateThread(nullptr, 0, [](void*) -> DWORD { run(busy, 0, 0, 0, 0, nullptr); return 0; }, nullptr, 0, nullptr));
        Sleep(50);
        char others[400];
        const int found = Others(lua, reinterpret_cast<uintptr_t>(busy), others, sizeof(others));
        printf("      %s\n", others);
        Check(found == 1 && strstr(others, "in lua.dll"), "10 the other thread running it: told, and where");
        Check(Others(lua, reinterpret_cast<uintptr_t>(state), others, sizeof(others)) == 0 && !others[0], "11 nobody else in this thread's Lua: none told");
        Sleep(20);
        Check(Others(lua, reinterpret_cast<uintptr_t>(busy), others, sizeof(others)) == 1, "12 it runs on after being looked at");
    }
    printf("%d checks, %d failed\n", g_checks, g_failed);
    fflush(stdout);
    TerminateProcess(GetCurrentProcess(), g_failed != 0);  // (the endless script with it)
}
