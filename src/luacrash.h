#pragma once
// Where VU's client Lua was when it crashed (2026-12-24, twice the same place: C0000005 at veniceext.dll+C0CF34, the stack naming only C code). VU's
// lua.dll is Lua 5.4.2 with its functions exported (C++ names): the crash's stack holds the lua_State it was called with, and lua_getstack and
// lua_getinfo tell the script's own calls by file and line, without allocating or running anything. Only at a crash, in the crash log
// (dllmain.cpp's OnCrash); every read guarded. No lua.dll in the process (the campaign): nothing.
#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace luacrash {

// lua_Debug of Lua 5.4 on x86 (lua.h), with room after it.
struct Debug {
    int event;
    const char* name;
    const char* nameWhat;
    const char* what;
    const char* source;
    size_t sourceLength;
    int currentLine;
    int lineDefined;
    int lastLineDefined;
    unsigned char upvalues, params;
    char isVararg, isTailCall;
    unsigned short firstTransfer, transferred;
    char shortSource[60];
    void* callInfo;
    char room[64];
};
#if defined(_M_IX86)
static_assert(offsetof(Debug, currentLine) == 24 && offsetof(Debug, shortSource) == 44 && offsetof(Debug, callInfo) == 104);
#endif

using GetStack = int(__cdecl*)(void* state, int level, Debug* ar);
using GetInfo = int(__cdecl*)(void* state, const char* what, Debug* ar);

struct Api {
    GetStack getStack = nullptr;
    GetInfo getInfo = nullptr;
    bool Has() const { return getStack && getInfo; }
};

inline Api Find(HMODULE lua) {
    Api api;
    if (lua) {
        api.getStack = reinterpret_cast<GetStack>(GetProcAddress(lua, "?lua_getstack@@YAHPAUlua_State@@HPAUlua_Debug@@@Z"));
        api.getInfo = reinterpret_cast<GetInfo>(GetProcAddress(lua, "?lua_getinfo@@YAHPAUlua_State@@PBDPAUlua_Debug@@@Z"));
    }
    return api;
}

// The word most often among the stack's first ones that could be a lua_State: every one of Lua's functions is called with it (seen 6 times in the first
// 32 words of both crashes). skip: how many better ones to pass over.
inline uintptr_t StateIn(const uintptr_t* words, int count, int skip) {
    struct Seen {
        uintptr_t word;
        int times, first;
    } best[64] = {};
    int n = 0;
    for (int i = 0; i < count; ++i) {
        const uintptr_t w = words[i];
        if (w < 0x10000 || (w & 3))
            continue;
        int k = 0;
        while (k < n && best[k].word != w)
            ++k;
        if (k == n) {
            if (n == 64)
                continue;
            best[n++] = {w, 0, i};
        }
        ++best[k].times;
    }
    for (int rank = 0;; ++rank) {
        int top = -1;
        for (int k = 0; k < n; ++k)
            if (best[k].times >= 2 && (top < 0 || best[k].times > best[top].times))
                top = k;
        if (top < 0)
            return 0;
        if (rank == skip)
            return best[top].word;
        best[top].times = 0;
    }
}

// The script's calls, innermost first, into text ("[C] add < ext/Client/x.lua:12 step < ..."); the number of calls told, 0 when it isn't a state.
inline int Calls(const Api& api, uintptr_t state, char* text, size_t size) {
    text[0] = 0;
    if (!api.Has() || !state)
        return 0;
    int told = 0;
    __try {
        size_t used = 0;
        for (int level = 0; level < 12; ++level) {
            Debug ar;
            memset(&ar, 0, sizeof(ar));
            if (!api.getStack(reinterpret_cast<void*>(state), level, &ar))
                break;
            if (!ar.callInfo || !api.getInfo(reinterpret_cast<void*>(state), "nSl", &ar))
                break;
            ar.shortSource[sizeof(ar.shortSource) - 1] = 0;
            char one[160];
            const char* name = ar.name ? ar.name : "?";
            const int length = ar.currentLine > 0 ? _snprintf_s(one, _TRUNCATE, "%s:%d %.40s", ar.shortSource, ar.currentLine, name)
                                                  : _snprintf_s(one, _TRUNCATE, "%s %.40s", ar.shortSource, name);
            const size_t more = length < 0 ? strlen(one) : static_cast<size_t>(length);
            if (used + more + 4 > size)
                break;
            used += static_cast<size_t>(sprintf_s(text + used, size - used, "%s%s", told ? " < " : "", one));
            ++told;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        // (not a lua_State, or one half torn down: what was told before stands)
    }
    return told;
}

// Both together for the crash's stack; 0 when no Lua is on it.
inline int Tell(const Api& api, const uintptr_t* words, int count, char* text, size_t size, uintptr_t* found = nullptr) {
    for (int skip = 0; skip < 6; ++skip) {
        const uintptr_t state = StateIn(words, count, skip);
        if (!state)
            break;
        if (const int told = Calls(api, state, text, size)) {
            if (found)
                *found = state;
            return told;
        }
    }
    text[0] = 0;
    return 0;
}

// Whether any of the stack's words points into this module (a return address, if it was running). Without one in lua.dll, a lua_State among the words is
// left over from an earlier call and what it tells isn't where the crash was (2026-12-24: "[C] __gc" on a crash in the game's own code, vu.exe+9EB9F7).
inline bool Through(HMODULE module, const uintptr_t* words, int count) {
    if (!module)
        return false;
    const auto base = reinterpret_cast<uintptr_t>(module);
    const auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    const auto nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    for (int i = 0; i < count; ++i)
        if (words[i] - base < nt->OptionalHeader.SizeOfImage)
            return true;
    return false;
}

// Which other threads are at work in the same Lua (#138: in both crashes VU had just seen its object on Lua's stack, and a few instructions later Lua
// answered there was nothing there; nothing between the two takes it off, so another thread may have). Each other thread stopped for the moment its
// registers and stack are read, nothing allocated or written while it is, then let run on; told with where it was and, for a leftover, how deep on its
// stack the state lay. The number told of.
inline int Others(HMODULE lua, uintptr_t state, char* text, size_t size) {
    text[0] = 0;
    using NextThread = LONG(NTAPI*)(HANDLE, HANDLE, ACCESS_MASK, ULONG, ULONG, PHANDLE);
    const HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    const auto next = ntdll ? reinterpret_cast<NextThread>(GetProcAddress(ntdll, "NtGetNextThread")) : nullptr;
    if (!next || !lua || !state)
        return 0;
    static uintptr_t words[4096];
    const DWORD self = GetCurrentThreadId();
    HANDLE thread = nullptr, following = nullptr;
    int told = 0;
    size_t used = 0;
    while (next(GetCurrentProcess(), thread, THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_LIMITED_INFORMATION, 0, 0, &following) >= 0) {
        if (thread)
            CloseHandle(thread);
        thread = following;
        const DWORD id = GetThreadId(thread);
        if (id == self || SuspendThread(thread) == static_cast<DWORD>(-1))
            continue;
        CONTEXT context = {};
        context.ContextFlags = CONTEXT_CONTROL;
        SIZE_T read = 0;
        uintptr_t at = 0;
        if (GetThreadContext(thread, &context)) {
#if defined(_M_IX86)
            at = context.Eip;
            const uintptr_t stack = context.Esp;
#else
            at = context.Rip;
            const uintptr_t stack = context.Rsp;
#endif
            // (A page at a time, to the stack's end: Lua's own interpreter has over 2 KB of its own on it.)
            while (read < sizeof(words)) {
                const uintptr_t from = stack + read;
                const SIZE_T page = 0x1000 - (from & 0xFFF), rest = sizeof(words) - read;
                SIZE_T got = 0;
                if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(from), reinterpret_cast<char*>(words) + read, page < rest ? page : rest, &got))
                    break;
                read += got;
            }
        }
        ResumeThread(thread);
        const int count = static_cast<int>(read / sizeof(uintptr_t));
        int deep = 0;
        while (deep < count && words[deep] != state)
            ++deep;
        if (deep == count || !(Through(lua, &at, 1) || Through(lua, words, count)))
            continue;
        const int length = _snprintf_s(text + used, size - used, _TRUNCATE, "%sthread %lu at %p%s, the state %d words up its stack", told ? "; " : "", id,
                                       reinterpret_cast<void*>(at), Through(lua, &at, 1) ? " (in lua.dll)" : "", deep);
        ++told;
        if (length < 0)
            break;
        used += static_cast<size_t>(length);
    }
    if (thread)
        CloseHandle(thread);
    return told;
}

}  // namespace luacrash
