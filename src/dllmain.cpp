#include <windows.h>

#include <cstdio>
#include <cstring>
#include <cwchar>

#include "gamebase.h"
#include "buildinfo.h"  // (build\generated: written at every build, tools/buildinfo.cmake)
#include "camera.h"
#include "campaign.h"
#include "crash.h"
#include "config.h"
#include "d3d11_hook.h"
#include "exitguard.h"
#include "firstchance.h"
#include "framemem.h"
#include "gamebuild.h"
#include "grenades.h"
#include "guardread.h"
#include "input.h"
#include "keybindfile.h"
#include "launchreport.h"
#include "log.h"
#include "luacrash.h"
#include "m67kit.h"
#include "sounds.h"
#include "posebridge.h"
#include "together.h"
#include "togetherpolicy.h"

namespace {

HMODULE g_module = nullptr;

// Where an address is: "module+offset", or the bare address outside any module.
void Where(uintptr_t address, char* out, size_t size) {
    HMODULE owner = nullptr;
    wchar_t path[MAX_PATH] = {};
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(address), &owner) &&
        GetModuleFileNameW(owner, path, MAX_PATH)) {
        const wchar_t* name = wcsrchr(path, L'\\');
        sprintf_s(out, size, "%ls+%X", name ? name + 1 : path, static_cast<unsigned>(address - reinterpret_cast<uintptr_t>(owner)));
    } else {
        sprintf_s(out, size, "%08X", static_cast<unsigned>(address));
    }
}

// The game crashed four times jumping from the bridge onto the train in The Great Destroyer
// (2026-10-31), each time at a different place in bf3.exe and with nothing in the log. A crash the
// game doesn't recover from is logged: where, what it touched, the registers, and the mod's and the
// game's return addresses on the stack, so the next one says whether a hook of the mod's was on the
// way. Only unhandled ones: watching every access violation (a vectored handler) caught the mod's
// own guarded reads by the dozen at each launch and filled its places before the train.
LPTOP_LEVEL_EXCEPTION_FILTER g_previousFilter = nullptr;
// The thread Present runs on (the render thread's): a crash's log says whether it was that one.
volatile DWORD g_presentThread = 0;

// bf3.exe+134E5B0 (and its twin at +134E670) is a step the renderer takes for each view: it walks a list
// of pointers (a mesh's parts, it seems) and, if one's +98h is zero, adds its owner to a set for that view
// under a lock. Its caller skips it for the right eye of BF3's own stereo 3D, not for the split-screen's
// second view. The game died
// at the walk's first load four times on 2026-10-31, each at a scripted moment (the train jump, a checkpoint
// load, twice after the interrogation): the list was torn, its begin null and its end not, as if freed
// under it. The walk is skipped then the way it ends when no part matches: its own way out. The code from
// the walk's first load to that way out, as the running game has it (build\bf3_mem.exe):
//   mov edx,[eax] / cmp dword ptr [edx+98h],0 / je +0Fh / add eax,4 / cmp eax,ecx / jne -12h /
//   pop esi / pop edi / add esp,8 / ret 8
constexpr unsigned char kPartsWalk[] = {0x8B, 0x10, 0x83, 0xBA, 0x98, 0x00, 0x00, 0x00, 0x00, 0x74, 0x0F, 0x83, 0xC0,
                                        0x04, 0x3B, 0xC1, 0x75, 0xEE, 0x5E, 0x5F, 0x83, 0xC4, 0x08, 0xC2, 0x08, 0x00};
constexpr gamebuild::Rva kPartsWalks[] = {0x134E5F0, 0x134E6A0};  // (as the original build has them: gamebuild.h gives the running one's)
constexpr uintptr_t kPartsWalkOut = 0x12;

bool SkipTornWalk(EXCEPTION_POINTERS* info) {
    const EXCEPTION_RECORD* e = info->ExceptionRecord;
    if (e->ExceptionCode != EXCEPTION_ACCESS_VIOLATION || e->NumberParameters < 2 || e->ExceptionInformation[0] != 0 || !gamebuild::Known())
        return false;
    const auto game = gamebase::Base();
    const auto at = reinterpret_cast<uintptr_t>(e->ExceptionAddress);
    for (const gamebuild::Rva& walk : kPartsWalks) {
        const uintptr_t start = game + walk;
        if (at != start && at != start + 2)  // the list's element, or the part's field
            continue;
        if (!gamebuild::Same(gamebuild::Key(walk), kPartsWalk, reinterpret_cast<const uint8_t*>(start), sizeof(kPartsWalk)))
            return false;
        CONTEXT* c = info->ContextRecord;
        static LONG s_skips = 0;
        const LONG skips = InterlockedIncrement(&s_skips);
        if (skips <= 5 || (skips & (skips - 1)) == 0) {
            // The list as it is now: still torn (freed under the walk), or whole again (caught mid-change).
            DWORD now[2] = {};
            __try {
                now[0] = reinterpret_cast<const DWORD*>(c->Esi)[0];
                now[1] = reinterpret_cast<const DWORD*>(c->Esi)[1];
            } __except (EXCEPTION_EXECUTE_HANDLER) {
            }
            Log("Crash guard: bf3.exe+%X read %08X walking a mesh's parts (the list at %08X, at %08X of its end %08X; "
                "now %08X %08X) on thread %u%s: skipped as if no part matched (%ld so far)",
                static_cast<unsigned>(at - game), static_cast<unsigned>(e->ExceptionInformation[1]), c->Esi, c->Eax,
                c->Ecx, now[0], now[1], GetCurrentThreadId(),
                GetCurrentThreadId() == g_presentThread ? ", the render thread" : "", skips);
        }
        c->Eip = static_cast<DWORD>(start + kPartsWalkOut);
        return true;
    }
    return false;
}

// bf3.exe+ADEFA0 (thiscall, ret 0Ch) steps something through a chain of refcounted nodes ([this+1D0h], the
// count at +8), asking the node through its vtable (+4) for values by name hash. 2026-10-31 19:48:57, at the
// same moment after the interrogation as the walk's crashes and on a thread other than the render thread's,
// the node had been freed under it: its vtable's +4 was zero and the game called address 0. The step is
// taken then the way the function takes it with no node: its own path at +ADEFC4, with the stack as the
// function's body has it (the call's return address and its one argument, the name hash, taken off). The
// code of both calls (+ADF011 to +ADF037) and of that path (+ADEFC4 to +ADEFF4), as the running game has it:
constexpr unsigned char kNodeCalls[] = {0x8B, 0x8E, 0xD0, 0x01, 0x00, 0x00, 0x8B, 0x11, 0x8B, 0x42, 0x04, 0x68, 0x10,
                                        0x12, 0x1A, 0x30, 0xFF, 0xD0, 0x8B, 0x8E, 0xD0, 0x01, 0x00, 0x00, 0x8B, 0x11,
                                        0x8B, 0xF8, 0x8B, 0x42, 0x04, 0x68, 0xF6, 0xDE, 0x8B, 0x23, 0xFF, 0xD0};
constexpr unsigned char kNoNodePath[] = {0x8B, 0x54, 0x24, 0x28, 0x8B, 0x02, 0x6A, 0x00, 0x83, 0xC6, 0x2C, 0x56,
                                         0x50, 0x8D, 0x44, 0x24, 0x34, 0x50, 0xE8, 0xF5, 0xF5, 0xFB, 0xFF, 0x8B,
                                         0x08, 0x8B, 0x44, 0x24, 0x30, 0x83, 0xC4, 0x10, 0x89, 0x4C, 0x24, 0x10,
                                         0x89, 0x08, 0x5F, 0x5E, 0x5D, 0x5B, 0x83, 0xC4, 0x0C, 0xC2, 0x0C, 0x00};
constexpr gamebuild::Rva kNodeCallsAt = 0xADF011, kNodeReturns[] = {0xADF023, 0xADF037}, kNoNodeAt = 0xADEFC4;

bool SkipFreedNode(EXCEPTION_POINTERS* info) {
    const EXCEPTION_RECORD* e = info->ExceptionRecord;
    CONTEXT* c = info->ContextRecord;
    if (e->ExceptionCode != EXCEPTION_ACCESS_VIOLATION || c->Eip != 0 || e->NumberParameters < 2 ||
        e->ExceptionInformation[0] != 8 || !gamebuild::Known())
        return false;  // only a call to address 0
    const auto game = gamebase::Base();
    DWORD returnTo = 0;
    __try {
        returnTo = *reinterpret_cast<const DWORD*>(c->Esp);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
    if (returnTo != game + kNodeReturns[0] && returnTo != game + kNodeReturns[1])
        return false;
    if (!gamebuild::Same(gamebuild::Key(kNodeCallsAt), kNodeCalls, reinterpret_cast<const uint8_t*>(game + kNodeCallsAt), sizeof(kNodeCalls)) ||
        !gamebuild::Same(gamebuild::Key(kNoNodeAt), kNoNodePath, reinterpret_cast<const uint8_t*>(game + kNoNodeAt), sizeof(kNoNodePath)))
        return false;
    static LONG s_skips = 0;
    const LONG skips = InterlockedIncrement(&s_skips);
    if (skips <= 5 || (skips & (skips - 1)) == 0)
        Log("Crash guard: bf3.exe+%X called address 0 through a freed node (this %08X, the node %08X) on thread %u%s: "
            "taken as if it had none (%ld so far)",
            static_cast<unsigned>(returnTo - game - 2), c->Esi, c->Ecx, GetCurrentThreadId(),
            GetCurrentThreadId() == g_presentThread ? ", the render thread" : "", skips);
    c->Esp += 8;
    c->Eip = static_cast<DWORD>(game + kNoNodeAt);
    return true;
}

// bf3.exe+14843BE, in the particle emitters' job, one for each view: an emitter's transform comes from a paged table ([023B3F94h], 1024 of 0x50 bytes to a page, 017442C0) that adds the index to the page's pointer without looking at it. 2026-11-05 11:52:54,
// on both views' threads at once, a page was null: 8580h was read as a matrix and the game died, the user walking and firing, nothing else in the log. It's taken then as the code takes an emitter with no transform: its own way, 19h on, the stack as it is. The code, as the running game has it:
//   test eax,eax / je +15h / movaps xmm0,[eax] / movaps [ebx+10h],xmm0 / movaps xmm0,[eax+10h] / movaps [ebx+20h],xmm0 / movaps xmm0,[eax+20h] / jmp +20h
constexpr unsigned char kEmitterTransform[] = {0x85, 0xC0, 0x74, 0x15, 0x0F, 0x28, 0x00, 0x0F, 0x29, 0x43, 0x10, 0x0F, 0x28, 0x40, 0x10, 0x0F, 0x29, 0x43, 0x20, 0x0F, 0x28, 0x40, 0x20, 0xEB, 0x20};
constexpr gamebuild::Rva kEmitterTransformAt = 0x14843BE;
constexpr uintptr_t kEmitterRead = 4, kEmitterNone = 0x19;

bool SkipEmitterTransform(EXCEPTION_POINTERS* info) {
    const EXCEPTION_RECORD* e = info->ExceptionRecord;
    CONTEXT* c = info->ContextRecord;
    if (e->ExceptionCode != EXCEPTION_ACCESS_VIOLATION || e->NumberParameters < 2 || e->ExceptionInformation[0] != 0 || !gamebuild::Known())
        return false;
    const auto game = gamebase::Base();
    const uintptr_t start = game + kEmitterTransformAt;
    if (reinterpret_cast<uintptr_t>(e->ExceptionAddress) != start + kEmitterRead || c->Eax >= 0x10000 ||
        !gamebuild::Same(gamebuild::Key(kEmitterTransformAt), kEmitterTransform, reinterpret_cast<const uint8_t*>(start), sizeof(kEmitterTransform)))
        return false;
    static LONG s_skips = 0;
    const LONG skips = InterlockedIncrement(&s_skips);
    if (skips <= 5 || (skips & (skips - 1)) == 0)
        Log("Crash guard: bf3.exe+%X an emitter's transform on a page that isn't there (it asked for %08X) on thread %u%s: taken as if it had none (%ld so far)", static_cast<unsigned>(start - game + kEmitterRead), c->Eax, GetCurrentThreadId(),
            GetCurrentThreadId() == g_presentThread ? ", the render thread" : "", skips);
    c->Eip = static_cast<DWORD>(start + kEmitterNone);
    return true;
}

// A crash handed on to the game's own crash filter (or none: Windows' report, the process's end). One the game's filter plays on from (it never has:
// every crash in the logs is its log's last lines) gives the mod its keys back (input::KeysBack: LetGoAtExit shuts them for the process's end).
LONG HandOn(EXCEPTION_POINTERS* info) {
    const LONG verdict = g_previousFilter ? g_previousFilter(info) : EXCEPTION_CONTINUE_SEARCH;
    if (verdict == EXCEPTION_CONTINUE_EXECUTION)
        input::KeysBack();
    return verdict;
}

LONG WINAPI OnCrash(EXCEPTION_POINTERS* info) {
    if (SkipTornWalk(info) || SkipFreedNode(info) || SkipEmitterTransform(info))
        return EXCEPTION_CONTINUE_EXECUTION;
    // A crash handed on (to the game's own filter, Windows' report, the process's end): every key and mouse button the mod holds down for the game
    // let go first (input::LetGoAtExit, plain SendInput). Windows keeps an injected key down after the process is gone, and a crash runs no
    // DLL_PROCESS_DETACH: the desktop was left with what the mod held (the stick's crouch-and-hold's Left Ctrl, every click a Ctrl click), under
    // Windows' report while it shows too. Before the log's lines, so nothing of theirs keeps it from going; the crash guards' skips above play on.
    input::LetGoAtExit();
    static LONG s_logged = 0;
    const EXCEPTION_RECORD* e = info->ExceptionRecord;
    const auto at = reinterpret_cast<uintptr_t>(e->ExceptionAddress);
    if (InterlockedIncrement(&s_logged) > 3)
        return HandOn(info);
    char where[160], what[160];
    Where(at, where, sizeof(where));
    const ULONG_PTR touched = e->NumberParameters >= 2 ? e->ExceptionInformation[1] : 0;
    Where(touched, what, sizeof(what));
    const CONTEXT* c = info->ContextRecord;
    Log("CRASH? %08X at %s, %s %s (thread %u%s); eax %08X ebx %08X ecx %08X edx %08X esi %08X edi %08X ebp %08X esp %08X",
        static_cast<unsigned>(e->ExceptionCode), where,
        e->NumberParameters >= 1 ? (e->ExceptionInformation[0] == 1 ? "writing" : e->ExceptionInformation[0] == 8 ? "running" : "reading") : "?",
        what, GetCurrentThreadId(), GetCurrentThreadId() == g_presentThread ? ", the render thread" : "", c->Eax, c->Ebx,
        c->Ecx, c->Edx, c->Esi, c->Edi, c->Ebp, c->Esp);
    // The crashed thread's own stack (this runs on it), and whether it can still grow: a guard page under its limit. None there, and an address just under
    // the limit: its guard pages were switched off by another thread's touch (guardread.h).
    {
        const auto* tib = reinterpret_cast<const NT_TIB*>(NtCurrentTeb());
        const auto top = reinterpret_cast<uintptr_t>(tib->StackBase), limit = reinterpret_cast<uintptr_t>(tib->StackLimit);
        MEMORY_BASIC_INFORMATION under{};
        const bool told = VirtualQuery(reinterpret_cast<LPCVOID>(limit - 1), &under, sizeof(under)) == sizeof(under);
        Log("CRASH? its stack: %08X to %08X (%u KB so far), %s under it; the address %s", static_cast<unsigned>(limit), static_cast<unsigned>(top),
            static_cast<unsigned>((top - limit) / 1024),
            !told ? "not told what's" : (under.Protect & PAGE_GUARD) ? "a guard page" : under.State == MEM_COMMIT ? "NO guard page (it can't grow)" : "nothing",
            touched < limit && limit - touched <= 0x10000 ? "just under it" : touched >= limit && touched < top ? "in it" : "elsewhere");
    }
    // The game's memory for one frame's draws as it stands (framemem.cpp, guarded reads): when it's full the game writes
    // through the null a request of it brought back, on a job thread, at an address under 1000h.
    framemem::LogForCrash();
    // Return addresses on the stack: values pointing into code (the game's or the mod's).
    char line[1024] = "CRASH? stack:";
    size_t used = strlen(line);
    const auto* stack = reinterpret_cast<const uintptr_t*>(c->Esp);
    int found = 0;
    for (int i = 0; i < 512 && found < 24; ++i) {
        uintptr_t v = 0;
        __try {
            v = stack[i];
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            break;
        }
        MEMORY_BASIC_INFORMATION mbi;
        if (v < 0x10000 || !VirtualQuery(reinterpret_cast<LPCVOID>(v), &mbi, sizeof(mbi)) ||
            !(mbi.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE)))
            continue;
        char one[160];
        Where(v, one, sizeof(one));
        used += sprintf_s(line + used, sizeof(line) - used, " %s", one);
        ++found;
        if (used > sizeof(line) - 170)
            break;
    }
    Log("%s", line);
    // The code round the crash as it runs (bf3.exe's is encrypted on disk: dumpbin of the file shows
    // noise), 64 bytes before and 48 after, and the first stack words: to disassemble afterwards and
    // tell what was null (bf3.exe+134E5F0, three times on 2026-10-31: the train jump, a checkpoint load,
    // the interrogation's QTE).
    auto bytes = [](const char* name, uintptr_t from, int count) {
        char text[1024];
        int used = sprintf_s(text, "CRASH? %s %08X:", name, static_cast<unsigned>(from));
        for (int i = 0; i < count && used < static_cast<int>(sizeof(text)) - 4; ++i) {
            unsigned char b = 0;
            __try {
                b = reinterpret_cast<const unsigned char*>(from)[i];
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                used += sprintf_s(text + used, sizeof(text) - used, " ??");
                break;
            }
            used += sprintf_s(text + used, sizeof(text) - used, " %02X", b);
        }
        Log("%s", text);
    };
    bytes("code", at - 64, 112);
    char words[1024] = "CRASH? stack words:";
    size_t wordsUsed = strlen(words);
    for (int i = 0; i < 32; ++i) {
        uintptr_t v = 0;
        __try {
            v = stack[i];
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            break;
        }
        wordsUsed += sprintf_s(words + wordsUsed, sizeof(words) - wordsUsed, " %08X", static_cast<unsigned>(v));
    }
    Log("%s", words);
    // VU's client scripts by file and line, when one of them was running (luacrash.h).
    if (const luacrash::Api lua = luacrash::Find(GetModuleHandleW(L"lua.dll")); lua.Has()) {
        static uintptr_t first[96];  // (static: a stack that overflowed has no room for them)
        int read = 0;
        __try {
            for (; read < 96; ++read)
                first[read] = stack[read];
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
        static char calls[900];
        uintptr_t state = 0;
        const int told = luacrash::Tell(lua, first, read, calls, sizeof(calls), &state);
        Log("CRASH? VU's Lua: %s%s", told ? calls : "no script on this stack",
            told && !luacrash::Through(GetModuleHandleW(L"lua.dll"), first, read) ? " (maybe left over: no lua.dll address in the stack's first 96 words)" : "");
        static volatile LONG s_asked = 0;  // (once: two crashing threads would stop each other for good)
        if (told && InterlockedExchange(&s_asked, 1) == 0) {
            const int others = luacrash::Others(GetModuleHandleW(L"lua.dll"), state, calls, sizeof(calls));
            Log("CRASH? other threads in the same Lua: %s", others ? calls : "none");
        }
    }
    return HandOn(info);
}

// Called first of all for every exception in the process (firstchance.h): the game's own access violations told once a place, nothing handled.
firstchance::Told g_firstChance;
uintptr_t g_gameSize = 0;

LONG CALLBACK OnFirstChance(EXCEPTION_POINTERS* info) {
    const EXCEPTION_RECORD* e = info->ExceptionRecord;
    const DWORD lastError = GetLastError();  // (the thread's own: put back, the log's file calls may change it)
    if (firstchance::Tell(g_firstChance, e->ExceptionCode, reinterpret_cast<uintptr_t>(e->ExceptionAddress), gamebase::Base(), g_gameSize)) {
        const CONTEXT* c = info->ContextRecord;
        Log("First chance: access violation at the game's +%X, %s %08X (thread %u%s); eax %08X ebx %08X ecx %08X edx %08X esi %08X edi %08X (told once a place; harmless if the log goes on)",
            static_cast<unsigned>(reinterpret_cast<uintptr_t>(e->ExceptionAddress) - gamebase::Base()),
            e->NumberParameters >= 1 && e->ExceptionInformation[0] == 1 ? "writing" : e->NumberParameters >= 1 && e->ExceptionInformation[0] == 8 ? "running" : "reading",
            static_cast<unsigned>(e->NumberParameters >= 2 ? e->ExceptionInformation[1] : 0), GetCurrentThreadId(),
            GetCurrentThreadId() == g_presentThread ? ", the render thread" : "", c->Eax, c->Ebx, c->Ecx, c->Edx, c->Esi, c->Edi);
        SetLastError(lastError);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

}  // namespace

namespace crash {

// The game may set a crash filter of its own after the mod loads: put back on top each time (from
// Present, every few seconds), handing on to whatever was there.
void KeepOnTop() {
    g_presentThread = GetCurrentThreadId();
    static ULONGLONG s_last = 0;
    const ULONGLONG now = GetTickCount64();
    if (now - s_last < 5000)
        return;
    s_last = now;
    if (!g_gameSize) {
        const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(gamebase::Base());
        g_gameSize = reinterpret_cast<const IMAGE_NT_HEADERS*>(gamebase::Base() + dos->e_lfanew)->OptionalHeader.SizeOfImage;
        AddVectoredExceptionHandler(1, OnFirstChance);  // (1: before the others there now, VU's own among them; it only looks)
    }
    LPTOP_LEVEL_EXCEPTION_FILTER previous = SetUnhandledExceptionFilter(OnCrash);
    if (previous != OnCrash) {
        g_previousFilter = previous;
        Log("Crash log: on (the game's own crash filter %s; its image %.1f MB)", previous ? "handed on to" : "none", g_gameSize / 1048576.0);
    }
    // The guard pages of the game's threads' stacks that the mod's own reads touched (guardread.h): at the first, then once a minute at most.
    static uint32_t s_told = 0;
    static ULONGLONG s_toldAt = 0;
    const uint32_t armed = guardread::g_armed.load(std::memory_order_relaxed), left = guardread::g_left.load(std::memory_order_relaxed);
    if (armed + left != s_told && (!s_toldAt || now - s_toldAt >= 60000)) {
        s_told = armed + left, s_toldAt = now;
        Log("Guard pages: the mod's reads touched %u since the start, %u armed again at once%s", s_told, armed, left ? ", the rest gone by then" : "");
    }
}

}  // namespace crash

namespace {

// The game's start as DllMain judged it (campaign.h): logged once the log's first line is written.
std::string g_start;

DWORD WINAPI Start(LPVOID) {
    // (Its own build: the commit it was built from, tools/buildinfo.cmake's, as its version resource has it for the launcher and the report; the short
    // commit here, which a player's report keeps: tools\report.ps1 takes 32 letters and digits running for a code.)
    Log("bf3vr loaded (%s build; %s%s%s%s%s)", sizeof(void*) == 8 ? "x64" : "x86", BF3VR_COMMIT_SHORT[0] ? "commit " : "its commit not known",
        BF3VR_COMMIT_SHORT, BF3VR_COMMIT_DATE[0] ? " of " : "", BF3VR_COMMIT_DATE, BF3VR_COMMIT_DIRTY ? ", with changes not committed" : "");
    Log("Start: %s (%s): the mod goes in", togetherpolicy::ModeWords(togetherpolicy::Current()), g_start.c_str());
    // Every address the mod uses is bf3.exe's at its fixed base (gamebase.h): anywhere else nothing may be hooked or read.
    if (!gamebase::Expected()) {
        Log("bf3vr stays out: Battlefield 3's code isn't at %08X but at %08X. Nothing hooked.", static_cast<unsigned>(gamebase::kImageBase),
            static_cast<unsigned>(gamebase::Base()));
        return 0;
    }
    launchreport::Begin();
    // Which bf3.exe this is, before anything reads the game (gamebuild.h): its PE stamp at once, borne out by its code at five places on a thread of
    // its own (the game decrypts its code as it starts; up to 60 s), while the start goes on as ever; every feature that reads the game waits for
    // it. A build the mod has no table for: every game read at a fixed place stays off, said in one line; VR starts all the same. In together mode
    // the program is VU's client, whose header becomes BF3's only as it loads the game: its stamp is waited for too, for up to 10 minutes.
    const bool vu = togetherpolicy::Current() == togetherpolicy::Mode::kTogether;
    gamebuild::Begin(vu ? 600000 : 60000, [](bool known, const char* line) {
        if (known)
            launchreport::Line("%s", line);
        else
            launchreport::Warn("%s", line);
    }, vu);
    config::Load(g_module);
    // Together mode: this player's head and hands for the others, on 127.0.0.1 ([together] pose_port, 47290 by default).
    if (togetherpolicy::Current() == togetherpolicy::Mode::kTogether) {
        wchar_t ini[MAX_PATH] = {};
        unsigned port = 47290;
        if (GetModuleFileNameW(g_module, ini, MAX_PATH)) {
            if (wchar_t* slash = wcsrchr(ini, L'\\'))
                wcscpy_s(slash + 1, MAX_PATH - (slash + 1 - ini), L"bf3vr.ini");
            port = GetPrivateProfileIntW(L"together", L"pose_port", 47290, ini);
        }
        posebridge::Start(static_cast<unsigned short>(port > 1024 && port < 65536 ? port : 47290));
    }
    // Other programs loading themselves from the game's folder, named in the launch report ([general] folder_report: conflicts.h).
    launchreport::GameFolder(config::Get().folderReport);
    // The player's own key bindings from the game's settings (read only, on a thread of their own: keybind.h): every key the mod sends follows them.
    keybind::Start();
    // The M67's kit (m67kit.h): the game's own draw of its grenade remembered on this PC, read on a thread of its own while the game starts, so that the
    // run's first grenade in the hand is drawn; with none (grenades.txt "first 1"), the game's shaders' code kept on them from the hooks' first on.
    m67kit::Begin(gamebuild::Stamp(), grenades::FirstAtStart());
    if (!hooks::Install()) {
        Log("Hook install failed; mod inactive");
        launchreport::Problem(launchreport::kModIn, "the mod couldn't hook the game's drawing, so VR can't start");
    } else {
        launchreport::Ok(launchreport::kModIn, togetherpolicy::Current() == togetherpolicy::Mode::kTogether
                                                   ? "the mod is in a VU client on your own server (together mode) and hooked into the game's drawing"
                                                   : "the mod is in the single-player campaign and hooked into the game's drawing");
        // The game's exit watched: on Virtual Desktop's runtime it ends the process before the libraries' own clean-up, where Virtual Desktop's
        // 32-bit library crashes (exitrules.h). After hooks::Install: MinHook is initialized there.
        exitguard::Install(config::Get().vdxrQuickExit);
    }
    // The mod's sounds (reloads by hand, magazines landing, holsters), made from the game's own files on the player's PC: how
    // many there are, any that aren't there made now (none at all, or a newer version's new ones beside the older set: the mod
    // updated in place) on a thread of their own, and (once the game's own sound is found) where they play.
    sounds::MakeMissing([](const char* line) { launchreport::Line("%s", line); },
                        [](const char* line) { launchreport::Warn("%s", line); });
    sounds::Begin([](const char* line) { launchreport::Line("%s", line); });
    camera::StartWatch();
    return 0;
}

}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        g_module = module;
        logx::Open(module);
        // The single-player campaign only, never a multiplayer or co-op game (campaign.h): the injector judges the game's
        // command line before it loads the mod, and the mod judges its own here. Anything else and nothing is started or
        // hooked: FALSE, and the system unloads the mod again at once.
        const campaign::Judgement start = campaign::Judge(GetCommandLineW());
        if (start.verdict != campaign::Verdict::kCampaign) {
            // A VU client joining the player's own server (together.h, [together] servers in bf3vr.ini) goes in in together mode
            // (togetherpolicy.h): god mode, faster bullets, the recoil rows and every reach into the campaign's own server off.
            // Anything else stays out. bf3-vr docs/VR-TOGETHER.md; VU's developers are fine with it (2026-12-01, gate G0).
            wchar_t servers[512] = {};
            wchar_t ini[MAX_PATH] = {};
            if (GetModuleFileNameW(module, ini, MAX_PATH)) {
                if (wchar_t* slash = wcsrchr(ini, L'\\'))
                    wcscpy_s(slash + 1, MAX_PATH - (slash + 1 - ini), L"bf3vr.ini");
                GetPrivateProfileStringW(L"together", L"servers", L"", servers, 512, ini);
            }
            const together::Judgement vu = together::Judge(GetCommandLineW(), servers);
            if (vu.verdict == together::Verdict::kOurServer) {
                togetherpolicy::SetMode(togetherpolicy::Mode::kTogether);
                g_start = std::string("together mode: ") + together::Words(vu.verdict);
                if (HANDLE t = CreateThread(nullptr, 0, Start, nullptr, 0, nullptr))
                    CloseHandle(t);
                return TRUE;
            }
            Log("Not a VU client on a server of ours either: %s.", together::Words(vu.verdict));
            Log("bf3vr stays out: this Battlefield 3 isn't the single-player campaign: %s (%s). Nothing hooked; the mod unloads. "
                "It loads only into the campaign (Battlelog's PLAY CAMPAIGN); never use it online.",
                campaign::Words(start.verdict), start.detail.c_str());
            return FALSE;
        }
        g_start = start.detail;
        // Never do real work under the loader lock.
        if (HANDLE t = CreateThread(nullptr, 0, Start, nullptr, 0, nullptr))
            CloseHandle(t);
    }
    // No teardown on detach: the game is exiting and the OpenXR runtime cleans up after a dead process. Only the keys and buttons the mod has down for
    // the game are let go: Windows keeps an injected key down after its process is gone (the right stick's crouch-and-hold may hold Left Ctrl for
    // minutes). A crash lets them go in OnCrash; a kill, the injector once bf3 is gone (its own ten keys, as it always has: heldkeys.h).
    if (reason == DLL_PROCESS_DETACH)
        input::LetGoAtExit();
    return TRUE;
}
