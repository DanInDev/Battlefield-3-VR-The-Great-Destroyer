#include "gamebase.h"
#include "pad.h"

#include <windows.h>
#include <unknwn.h>
#include <MinHook.h>
#include <xinput.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <utility>

#include "camera.h"
#include "config.h"
#include "gamebuild.h"
#include "globalpad.h"
#include "keybind.h"
#include "latepad.h"
#include "log.h"
#include "padmath.h"
#include "togetherpolicy.h"

namespace {

using GetStateFn = DWORD(WINAPI*)(DWORD, XINPUT_STATE*);
using GetCapabilitiesFn = DWORD(WINAPI*)(DWORD, DWORD, XINPUT_CAPABILITIES*);
GetStateFn g_getState = nullptr;
GetCapabilitiesFn g_getCapabilities = nullptr;
using SetStateFn = DWORD(WINAPI*)(DWORD, XINPUT_VIBRATION*);
SetStateFn g_setState = nullptr;
bool g_tried = false, g_hooked = false;

// The game's rumble for controller 0 (the mod's pad), as it hands it to XInput: its two motors 0..65535, and when (GetTickCount64). BF4-VR
// learned that the game rumbles only while its window has the keyboard focus (bf-vr re/notes/haptics.md); together mode keeps it in front.
std::atomic<uint32_t> g_rumble{0};  // low << 16 | high
std::atomic<ULONGLONG> g_rumbleAt{0};
std::atomic<unsigned> g_rumbleCalls{0}, g_rumbleOn{0};  // (the log's: calls, and calls with a motor turning)

std::atomic<SHORT> g_x{0}, g_y{0};
std::atomic<WORD> g_triggers{0};  // a vehicle's: the left trigger in the low byte, the right in the high; let go with the stick
std::atomic<ULONGLONG> g_setAt{0};  // when the mod last set the stick (it lets go if that stops)
std::atomic<SHORT> g_seatX{0}, g_seatY{0};
std::atomic<ULONGLONG> g_seatAt{0};  // (the right stick's the same)
// The right stick (SetLook: Going Hunting's jet seats), and when it was last set (put in only within 250 ms of it).
std::atomic<SHORT> g_rx{0}, g_ry{0};
std::atomic<ULONGLONG> g_lookAt{0};
// Thunder Run's tank (SetTank): the left trigger, the right, the left stick's X, the right stick, and when they were last set.
std::atomic<int> g_tank[5];
std::atomic<ULONGLONG> g_tankAt{0};
// Buttons held on controller 0 for a while (PressButtons): the game's own actions that only a pad has (its keyboard has
// no key for the grenade launcher under the rifle: the user's profile binds ConceptSwitchToGrenadeLauncher on the pad only).
std::atomic<WORD> g_buttons{0};
std::atomic<ULONGLONG> g_buttonsUntil{0};

WORD ButtonsNow() {
    return GetTickCount64() < g_buttonsUntil.load(std::memory_order_relaxed) ? g_buttons.load(std::memory_order_relaxed) : WORD{0};
}
std::atomic<DWORD> g_packet{1};
std::atomic<bool> g_polled{false};
// When the game last asked for controller 0 with the mod's stick on: it does every frame while it reads it. Not asked
// for this long, the stick goes nowhere and walking goes on W/A/S/D (input.cpp) until it asks again.
std::atomic<ULONGLONG> g_readAt{0};
constexpr ULONGLONG kReadWithin = 500;
std::atomic<int> g_asked{0};  // the game's XInputGetState calls, any controller, the stick on or not (the log's)
// What each controller XInput itself answers for had down, the last time it had anything (buttons | left trigger << 16 | right << 24), and when
// (pad::RealPressed: the fights' lines). Only a controller there (XInput's own ERROR_SUCCESS), before the mod's buttons go in.
constexpr DWORD kRealControllers = 4;
std::atomic<uint32_t> g_realState[kRealControllers];
std::atomic<ULONGLONG> g_realAt[kRealControllers];
std::atomic<bool> g_realKnown{false};  // XInput hooked
constexpr ULONGLONG kRealWithin = 200;

void NoteReal(DWORD index, const XINPUT_GAMEPAD& g) {
    if (index >= kRealControllers ||
        (!g.wButtons && g.bLeftTrigger <= XINPUT_GAMEPAD_TRIGGER_THRESHOLD && g.bRightTrigger <= XINPUT_GAMEPAD_TRIGGER_THRESHOLD))
        return;
    g_realState[index].store(static_cast<uint32_t>(g.wButtons) | static_cast<uint32_t>(g.bLeftTrigger) << 16 | static_cast<uint32_t>(g.bRightTrigger) << 24,
                             std::memory_order_relaxed);
    g_realAt[index].store(GetTickCount64(), std::memory_order_relaxed);
}
// Not asked for this long, the game is told the devices changed (WM_DEVICECHANGE, as Windows tells it when a
// controller is plugged in), at most kKicks times a stall: its controllers looked for again.
constexpr ULONGLONG kKickAfter = 2000;
constexpr int kKicks = 3;
constexpr ULONGLONG kLateAfter = 700;  // never asked for since the stick was wanted: one is made then (latepad.h)

bool Active() {
    return GetTickCount64() - g_setAt.load(std::memory_order_relaxed) < 250;
}
bool SeatLookActive() {
    const ULONGLONG at = g_seatAt.load(std::memory_order_relaxed);
    return at && GetTickCount64() - at < 250;
}

bool TankActive() {
    return GetTickCount64() - g_tankAt.load(std::memory_order_relaxed) < 250;
}

bool LookActive() {
    return GetTickCount64() - g_lookAt.load(std::memory_order_relaxed) < 250;
}

// How the game comes to read a controller at all (bf3.exe 1.6, read 2026-11-02): as it starts, IDirectInput8::EnumDevices
// lists the game controllers attached (DI8DEVCLASS_GAMECTRL), and for each that's an XInput device (kIsXInput, by its
// product id through WMI) kPadCallback makes a pad object with the next controller index, which asks XInput from then
// on. With nothing attached there's no pad object, and XInput is never called again: the left stick walks nothing. That
// was every run started with the controllers asleep ("i cannot move ... after fighting in the interrogation room", the
// user, 2026-11-01; the runs at 20:37 and 23:56 before it, relaunched with nobody in the headset), and neither a hook on
// XInput nor telling the game the devices changed brings it back. So when its list comes back with no controller, the
// callback is called once more for one that isn't there, the check told it's an XInput device: the game makes its own
// pad object for controller 0, on its own thread, in the middle of its own start-up.
// (Both, and their bytes, as the build the mod was made for has them: gamebuild.h gives the running build's own.)
constexpr gamebuild::Va kPadCallback = 0x00FD93F0, kIsXInput = 0x00FC3010;
constexpr size_t kManagerPads = 0x24;  // the manager's count of XInput pads (the callback's reference, +0x24)
constexpr uint8_t kPadCallbackStart[] = {0x51, 0xA1, 0xC4, 0x39, 0x2E, 0x02, 0x53, 0x32, 0xDB};
constexpr uint8_t kIsXInputStart[] = {0x81, 0xEC, 0x88, 0x00, 0x00, 0x00, 0x53, 0x56, 0x33, 0xDB};
constexpr DWORD kGameControllers = 4;  // DI8DEVCLASS_GAMECTRL
using EnumDevicesFn = HRESULT(STDMETHODCALLTYPE*)(void*, DWORD, void*, void*, DWORD);
EnumDevicesFn g_enumDevices[2] = {};
using IsXInputFn = bool(__cdecl*)(const void*);
IsXInputFn g_isXInput = nullptr;
const void* g_noController = nullptr;

bool __cdecl IsXInputOrOurs(const void* product) {
    return product == g_noController || g_isXInput(product);
}

void AddController(void* callback, void* manager) {
    // (The game's own code calling: the build is judged now if it's still being judged, gamebuild.h; none known, nothing added.)
    if (!gamebuild::Settle() || reinterpret_cast<uintptr_t>(callback) != kPadCallback || !manager)
        return;
    const int found = *reinterpret_cast<const int*>(static_cast<const char*>(manager) + kManagerPads);
    if (found > 0) {
        Log("Pad: the game found %d XInput controller%s as it started", found, found == 1 ? "" : "s");
        return;
    }
    if (!gamebuild::Same(gamebuild::Key(kPadCallback), kPadCallbackStart, static_cast<const uint8_t*>(callback), sizeof(kPadCallbackStart)) ||
        !gamebuild::Same(gamebuild::Key(kIsXInput), kIsXInputStart, static_cast<const uint8_t*>(gamebuild::Ptr(kIsXInput)), sizeof(kIsXInputStart))) {
        Log("Pad: the game found no controller, and its code isn't as expected: none added (walking on W/A/S/D)");
        return;
    }
    void* check = gamebuild::Ptr(kIsXInput);
    if (MH_CreateHook(check, reinterpret_cast<void*>(&IsXInputOrOurs), reinterpret_cast<void**>(&g_isXInput)) != MH_OK ||
        MH_EnableHook(check) != MH_OK) {
        Log("Pad: the game found no controller, and one couldn't be added (walking on W/A/S/D)");
        return;
    }
    // A DIDEVICEINSTANCE: only its product id's place is looked at on this path (the check gets a pointer to it).
    alignas(8) static unsigned char instance[0x400] = {};
    g_noController = instance + 0x14;
    reinterpret_cast<BOOL(CALLBACK*)(const void*, void*)>(callback)(instance, manager);
    g_noController = nullptr;
    MH_DisableHook(check);
    MH_RemoveHook(check);
    Log("Pad: the game found no controller as it started: controller 0 added (%d now), so it reads the walking stick",
        *reinterpret_cast<const int*>(static_cast<const char*>(manager) + kManagerPads));
}

HRESULT STDMETHODCALLTYPE EnumDevices0(void* self, DWORD type, void* callback, void* ref, DWORD flags) {
    const HRESULT hr = g_enumDevices[0](self, type, callback, ref, flags);
    if (type == kGameControllers)
        AddController(callback, ref);
    return hr;
}
HRESULT STDMETHODCALLTYPE EnumDevices1(void* self, DWORD type, void* callback, void* ref, DWORD flags) {
    const HRESULT hr = g_enumDevices[1](self, type, callback, ref, flags);
    if (type == kGameControllers)
        AddController(callback, ref);
    return hr;
}

// The list's function, found on a throwaway DirectInput object of each kind (their tables' fifth entry).
void HookEnumDevices() {
    HMODULE dinput = LoadLibraryW(L"dinput8.dll");
    auto create = dinput ? reinterpret_cast<HRESULT(WINAPI*)(HINSTANCE, DWORD, REFIID, void**, void*)>(
                               GetProcAddress(dinput, "DirectInput8Create"))
                         : nullptr;
    if (!create) {
        Log("Pad: DirectInput isn't there to hook");
        return;
    }
    static const GUID kIds[2] = {{0xBF798030, 0x483A, 0x4DA2, {0xAA, 0x99, 0x5D, 0x64, 0xED, 0x36, 0x97, 0x00}},   // A
                                 {0xBF798031, 0x483A, 0x4DA2, {0xAA, 0x99, 0x5D, 0x64, 0xED, 0x36, 0x97, 0x00}}};  // W
    void* hooks[2] = {reinterpret_cast<void*>(&EnumDevices0), reinterpret_cast<void*>(&EnumDevices1)};
    for (int i = 0; i < 2; ++i) {
        IUnknown* object = nullptr;
        if (FAILED(create(GetModuleHandleW(nullptr), 0x0800, kIds[i], reinterpret_cast<void**>(&object), nullptr)) || !object)
            continue;
        void* target = (*reinterpret_cast<void***>(object))[4];
        object->Release();
        if (MH_CreateHook(target, hooks[i], reinterpret_cast<void**>(&g_enumDevices[i])) == MH_OK)
            MH_EnableHook(target);
    }
    Log("Pad: DirectInput's list of controllers hooked");
}

// Every read of the game's memory here (latepad.h, globalpad.h): guarded, never the first 64 KB.
struct GuardedReader {
    bool operator()(uint32_t address, void* out, size_t size) const {
        return address >= 0x10000 && address <= 0xFFFFFFFFu - static_cast<uint32_t>(size) &&
               camera::SafeRead(static_cast<uintptr_t>(address), out, size);
    }
};

// The controller made after the game's start (latepad.h): on the input's own thread, before one update of the game's pad.
using PadUpdateFn = void(__fastcall*)(void*, void*, float, bool);
PadUpdateFn g_padUpdate = nullptr;
std::atomic<bool> g_lateDone{false}, g_late{false};
void __fastcall PadUpdate(void* self, void* edx, float dt, bool more) {
    if (!g_lateDone.exchange(true)) {
        latepad::Manager m{};
        const latepad::Look look = latepad::At(GuardedReader{}, m, false);
        if (look == latepad::Look::kAdd) {
            AddController(gamebuild::Ptr(kPadCallback), gamebuild::Ptr(latepad::kManager));
            reinterpret_cast<bool(__cdecl*)()>(gamebuild::Ptr(latepad::kPick))();  // (it says yes with no controller there too: looked at instead)
            const bool picked = latepad::Picked(GuardedReader{});
            g_late.store(picked);
            Log("Pad: the game's pad %s", picked ? "reads it from now on" : "didn't take it (walking on W/A/S/D)");
        } else {
            Log("Pad: none added after all: %s", latepad::Say(look));
        }
    }
    g_padUpdate(self, edx, dt, more);
}

// Once: with the stick wanted and the game never having asked for controller 0.
void AddLate() {
    latepad::Manager m{};
    const latepad::Look look = latepad::At(GuardedReader{}, m);
    void* update = gamebuild::Ptr(latepad::kUpdate);
    const bool hooked = look == latepad::Look::kAdd &&
                        MH_CreateHook(update, reinterpret_cast<void*>(&PadUpdate), reinterpret_cast<void**>(&g_padUpdate)) == MH_OK &&
                        MH_EnableHook(update) == MH_OK;
    Log("Pad: the game's controllers: %s%s", latepad::Say(look),
        look != latepad::Look::kAdd ? "" : hooked ? "; one is made before its pad's next update" : "; its pad's update couldn't be hooked");
}
// Done: the update as it was (switched off, never taken away: a thread may be in it).
void EndLate() {
    static bool s_ended = false;
    if (g_padUpdate && !s_ended && g_lateDone.load()) {
        s_ended = true;
        MH_DisableHook(gamebuild::Ptr(latepad::kUpdate));
    }
}

// ---- The mod in late ----
// The game makes that list once, as it starts, and on many a PC the mod gets in after it (three players' reports, 2026-12-26): no pad then, walking on
// W/A/S/D, never quite straight, and "only zoom works" in Going Hunting's camera, whose aim goes through the pad alone (Thunder Run's turret too).
// A pad put in later does as well. Once a frame, on the thread that reads its input, the game asks whether it has a pad (kInputFrame: a pointer in its
// pad's object, 0x120 on) and reads it. That pointer it looks up once, as it starts (kFindPad): the first of its list (kDevices gives it) that's neither
// its keyboard nor its mouse. So before the first frame the mod sees: a list with no XInput pad gets controller 0, controller 0 goes before another kind
// of controller (a joystick, a wheel, a PlayStation pad: read by DirectInput, the mod's sticks not in them), and the game looks it up again.
// The two builds' addresses are named here, not in gamebuild1210.h (that table is generated); the code is the same in both.
struct InputAt {
    uintptr_t frame, find, devices;
};
constexpr InputAt kInputOriginal{0x00FCE490, 0x00FDB620, 0x00FDA710}, kInput1210{0x00CED420, 0x00CFA6A0, 0x00CF9790};
constexpr uint8_t kFrameStart[] = {0x83, 0xEC, 0x0C, 0x53, 0x55, 0x56, 0x8B, 0xF1, 0x8D, 0x6E, 0x04, 0x57, 0x8B, 0xBE, 0x9C, 0x01};
constexpr size_t kFrameAsks = 0x6E;                                              // cmp [the pad's pointer], 0
constexpr uint8_t kDevicesStart[] = {0xB8, 0x01, 0x00, 0x00, 0x00, 0x84, 0x05};  // mov eax, 1; test [made], al
constexpr uint32_t kPadPointer = 0x120;                                          // in the pad's object
constexpr size_t kListBegin = 0x04, kListEnd = 0x08, kKeyboard = 0x18, kMouse = 0x1C;  // in what kDevices gives (the callback's reference)
constexpr size_t kPadTableNamed = 0x72;                                          // in the callback: mov [eax], the pad object's table
using DevicesFn = void*(__cdecl*)();
using FindPadFn = bool(__cdecl*)();
using InputFrameFn = void(__fastcall*)(void* self, void* edx, float seconds, int again);
DevicesFn g_devices = nullptr;
FindPadFn g_findPad = nullptr;
InputFrameFn g_inputFrame = nullptr;
void* const* g_gamePad = nullptr;      // the game's pointer to its pad
const uint8_t* g_devicesMade = nullptr;  // its list is made (bit 0)
std::atomic<int> g_inputHook{0};       // 0 not looked at yet, 1 on, -1 not to be had
bool g_padSeen = false;                // (the thread that reads the game's input)

// Controller 0's pad object, first in the list but for the keyboard and the mouse (put before another kind of controller); null: none there.
void* PadFirst(uint8_t* manager, const uint8_t* callback) {
    if (callback[kPadTableNamed] != 0xC7 || callback[kPadTableNamed + 1] != 0x00)
        return nullptr;
    const uint32_t table = *reinterpret_cast<const uint32_t*>(callback + kPadTableNamed + 2);
    void** const begin = *reinterpret_cast<void***>(manager + kListBegin);
    void** const end = *reinterpret_cast<void***>(manager + kListEnd);
    const void* const keyboard = *reinterpret_cast<void* const*>(manager + kKeyboard);
    const void* const mouse = *reinterpret_cast<void* const*>(manager + kMouse);
    if (!begin || end < begin || end - begin > 64)
        return nullptr;
    void** first = nullptr;
    void** ours = nullptr;
    for (void** d = begin; d != end; ++d) {
        if (!*d || *d == keyboard || *d == mouse)
            continue;
        first = first ? first : d;
        const uint32_t* const object = static_cast<const uint32_t*>(*d);
        if (!ours && object[0] == table && object[1] == 0)
            ours = d;
    }
    if (!ours)
        return nullptr;
    if (ours != first) {
        std::swap(*first, *ours);
        Log("Pad: another kind of controller stood first in the game's list (a joystick, a wheel, a PlayStation pad): controller 0 goes before it, the "
            "mod's sticks are read");
    }
    return *first;
}

void PadIn() {
    if (!(*g_devicesMade & 1))
        return;  // (its list not made yet: asked again next frame)
    g_padSeen = true;
    auto* const manager = static_cast<uint8_t*>(g_devices());
    auto* const callback = static_cast<uint8_t*>(gamebuild::Ptr(kPadCallback));
    if (!manager)
        return;
    if (*reinterpret_cast<const int*>(manager + kManagerPads) <= 0) {
        Log("Pad: the game had looked for its controllers before the mod was in: controller 0 goes into its list now");
        AddController(callback, manager);
    }
    const void* const ours = PadFirst(manager, callback);
    if (!ours || *g_gamePad == ours)
        return;
    g_findPad();
    Log("Pad: the game looked for its pad again: %s", *g_gamePad == ours ? "it's controller 0, so the sticks are read" : "it still has another");
}

void __fastcall InputFrame(void* self, void* edx, float seconds, int again) {
    if (!g_padSeen)
        PadIn();
    g_inputFrame(self, edx, seconds, again);
}

// From the picture's thread, till the game's build is known.
void HookInput() {
    if (!gamebuild::Known())
        return;
    const InputAt at = gamebuild::Current() == gamebuild::kOriginal ? kInputOriginal : gamebuild::Current() == gamebuild::kUpdate1210 ? kInput1210 : InputAt{};
    uint8_t frame[kFrameAsks + 7], find[6], devices[sizeof(kDevicesStart) + 4];
    bool there = at.frame && camera::SafeRead(at.frame, frame, sizeof(frame)) && camera::SafeRead(at.find, find, sizeof(find)) &&
                 camera::SafeRead(at.devices, devices, sizeof(devices)) && !std::memcmp(frame, kFrameStart, sizeof(kFrameStart)) &&
                 frame[kFrameAsks] == 0x83 && frame[kFrameAsks + 1] == 0x3D && frame[kFrameAsks + 6] == 0x00 && find[0] == 0xB9 && find[5] == 0xE9 &&
                 !std::memcmp(devices, kDevicesStart, sizeof(kDevicesStart));
    uint32_t pointer = 0, object = 0, made = 0;
    if (there) {
        std::memcpy(&pointer, frame + kFrameAsks + 2, 4);
        std::memcpy(&object, find + 1, 4);
        std::memcpy(&made, devices + sizeof(kDevicesStart), 4);
        there = object + kPadPointer == pointer;  // (the pad the frame asks for is the one the look-up finds)
    }
    if (there) {
        g_devices = reinterpret_cast<DevicesFn>(at.devices);
        g_findPad = reinterpret_cast<FindPadFn>(at.find);
        g_gamePad = reinterpret_cast<void* const*>(static_cast<uintptr_t>(pointer));
        g_devicesMade = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(made));
        void* const target = reinterpret_cast<void*>(at.frame);
        there = MH_CreateHook(target, reinterpret_cast<void*>(&InputFrame), reinterpret_cast<void**>(&g_inputFrame)) == MH_OK && MH_EnableHook(target) == MH_OK;
    }
    g_inputHook = there ? 1 : -1;
    Log("Pad: the game's look at its pad %s", there ? "hooked: controller 0 is its pad, however late the mod came in"
                                                    : "isn't where it was: controller 0 is its pad only if the mod came in early");
}

BOOL CALLBACK FindGameWindow(HWND hwnd, LPARAM out) {
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid == GetCurrentProcessId() && IsWindowVisible(hwnd) && !GetWindow(hwnd, GW_OWNER)) {
        *reinterpret_cast<HWND*>(out) = hwnd;
        return FALSE;
    }
    return TRUE;
}

// Controller 0 is there whenever the game's pad object asks (AddController makes one if none was attached), the mod's
// stick at rest until it's set.
DWORD WINAPI GetState(DWORD index, XINPUT_STATE* state) {
    const DWORD result = g_getState(index, state);
    g_asked.fetch_add(1, std::memory_order_relaxed);
    if (state && result == ERROR_SUCCESS)
        NoteReal(index, state->Gamepad);  // (a real controller's own state, before the mod's buttons: the fights' lines)
    if (index != 0 || !state)
        return result;
    g_readAt.store(GetTickCount64(), std::memory_order_relaxed);
    if (!g_polled.exchange(true))
        Log("Pad: the game reads controller 0; walking goes through its left stick");
    const bool active = Active();
    const bool look = LookActive();
    const WORD buttons = ButtonsNow();
    static WORD s_buttonsWere = 0;
    if (buttons != s_buttonsWere) {
        s_buttonsWere = buttons;
        ++g_packet;
    }
    const bool looking = SeatLookActive();
    static bool s_lookWas = false;
    if (look != s_lookWas) {
        s_lookWas = look;
        ++g_packet;  // (the right stick put in, or given back: a new state for the game to read)
    }
    const bool tank = TankActive();
    static bool s_tankWas = false;
    if (tank != s_tankWas) {
        s_tankWas = tank;
        ++g_packet;
    }
    if (!active && !look && !tank && !looking && !buttons && result == ERROR_SUCCESS)
        return result;  // a real controller, the mod's sticks not in use
    if (result != ERROR_SUCCESS)
        std::memset(state, 0, sizeof(*state));  // no controller there: only the mod's sticks
    state->dwPacketNumber = g_packet.load(std::memory_order_relaxed);
    state->Gamepad.sThumbLX = active ? g_x.load(std::memory_order_relaxed) : SHORT{0};
    state->Gamepad.sThumbLY = active ? g_y.load(std::memory_order_relaxed) : SHORT{0};
    if (looking) {
        state->Gamepad.sThumbRX = g_seatX.load(std::memory_order_relaxed);
        state->Gamepad.sThumbRY = g_seatY.load(std::memory_order_relaxed);
    }
    const WORD triggers = active ? g_triggers.load(std::memory_order_relaxed) : WORD{0};
    state->Gamepad.bLeftTrigger = std::max(state->Gamepad.bLeftTrigger, static_cast<BYTE>(triggers & 0xFF));
    state->Gamepad.bRightTrigger = std::max(state->Gamepad.bRightTrigger, static_cast<BYTE>(triggers >> 8));
    if (look) {
        state->Gamepad.sThumbRX = g_rx.load(std::memory_order_relaxed);
        state->Gamepad.sThumbRY = g_ry.load(std::memory_order_relaxed);
    }
    if (tank) {
        state->Gamepad.bLeftTrigger = std::max(state->Gamepad.bLeftTrigger, static_cast<BYTE>(g_tank[0].load(std::memory_order_relaxed)));
        state->Gamepad.bRightTrigger = std::max(state->Gamepad.bRightTrigger, static_cast<BYTE>(g_tank[1].load(std::memory_order_relaxed)));
        state->Gamepad.sThumbLX = static_cast<SHORT>(g_tank[2].load(std::memory_order_relaxed));
        state->Gamepad.sThumbLY = 0;
        state->Gamepad.sThumbRX = static_cast<SHORT>(g_tank[3].load(std::memory_order_relaxed));
        state->Gamepad.sThumbRY = static_cast<SHORT>(g_tank[4].load(std::memory_order_relaxed));
    }
    state->Gamepad.wButtons |= buttons;
    return ERROR_SUCCESS;
}

// The game's rumble: kept for controller 0 (input.cpp hands it to the VR controllers), then passed on as it came (a real controller 0
// still rumbles; with none there XInput says so, and the game doesn't mind).
DWORD WINAPI SetState(DWORD index, XINPUT_VIBRATION* vibration) {
    if (index == 0 && vibration) {
        g_rumble.store(static_cast<uint32_t>(vibration->wLeftMotorSpeed) << 16 | vibration->wRightMotorSpeed, std::memory_order_relaxed);
        g_rumbleAt.store(GetTickCount64(), std::memory_order_relaxed);
        g_rumbleCalls.fetch_add(1, std::memory_order_relaxed);
        if (vibration->wLeftMotorSpeed || vibration->wRightMotorSpeed)
            g_rumbleOn.fetch_add(1, std::memory_order_relaxed);
    }
    return g_setState(index, vibration);
}

DWORD WINAPI GetCapabilities(DWORD index, DWORD flags, XINPUT_CAPABILITIES* caps) {
    const DWORD result = g_getCapabilities(index, flags, caps);
    if (index != 0 || !caps || result == ERROR_SUCCESS)
        return result;
    std::memset(caps, 0, sizeof(*caps));
    caps->Type = XINPUT_DEVTYPE_GAMEPAD;
    caps->SubType = XINPUT_DEVSUBTYPE_GAMEPAD;
    caps->Gamepad.sThumbLX = caps->Gamepad.sThumbLY = static_cast<SHORT>(0xFFC0);  // full range
    return ERROR_SUCCESS;
}

// The game's pad read with its window in the background (globalpad.h): the setting found and its constants borne out once, then looked at once a
// second and written where it's 0. On: the last look found it 1 (written, or so already). input.cpp walks the soldier through the pad with another
// window in front only while it's on.
std::atomic<bool> g_globalOn{false};

// The setting's byte made 1, guarded: only in committed memory the game keeps for reading and writing, nothing mapped otherwise.
bool WriteOne(uint32_t address) {
    MEMORY_BASIC_INFORMATION mbi{};
    if (!VirtualQuery(reinterpret_cast<LPCVOID>(static_cast<uintptr_t>(address)), &mbi, sizeof(mbi)) || mbi.State != MEM_COMMIT ||
        (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS | PAGE_NOCACHE | PAGE_WRITECOMBINE)) || !(mbi.Protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE)))
        return false;
    __try {
        *reinterpret_cast<volatile uint8_t*>(static_cast<uintptr_t>(address)) = 1;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool Hook() {
    g_tried = true;
    HMODULE xinput = GetModuleHandleW(L"XINPUT9_1_0.dll");
    if (!xinput)
        xinput = GetModuleHandleW(L"XInput1_3.dll");
    if (!xinput)  // too early for the game to have it: the one it goes on to use (seen in its modules)
        xinput = LoadLibraryW(L"XINPUT9_1_0.dll");
    void* getState = xinput ? reinterpret_cast<void*>(GetProcAddress(xinput, "XInputGetState")) : nullptr;
    void* getCapabilities = xinput ? reinterpret_cast<void*>(GetProcAddress(xinput, "XInputGetCapabilities")) : nullptr;
    if (!getState || !getCapabilities ||
        MH_CreateHook(getState, reinterpret_cast<void*>(&GetState), reinterpret_cast<void**>(&g_getState)) != MH_OK ||
        MH_CreateHook(getCapabilities, reinterpret_cast<void*>(&GetCapabilities),
                      reinterpret_cast<void**>(&g_getCapabilities)) != MH_OK ||
        MH_EnableHook(getState) != MH_OK || MH_EnableHook(getCapabilities) != MH_OK) {
        Log("Pad: the game's XInput couldn't be hooked; walking stays on W/A/S/D");
        return false;
    }
    g_realKnown.store(true, std::memory_order_relaxed);
    Log("Pad: XInput hooked");
    // The game's rumble too (game_rumble: input.cpp), apart: walking never waits for it.
    void* setState = GetProcAddress(xinput, "XInputSetState");
    if (setState && MH_CreateHook(setState, reinterpret_cast<void*>(&SetState), reinterpret_cast<void**>(&g_setState)) == MH_OK &&
        MH_EnableHook(setState) == MH_OK)
        Log("Pad: the game's rumble read from XInputSetState (controller 0)");
    else
        Log("Pad: XInputSetState couldn't be hooked: no game rumble in the controllers");
    return true;
}

}

namespace pad {

Rumble GameRumble() {
    Rumble r;
    const ULONGLONG at = g_rumbleAt.load(std::memory_order_relaxed);
    if (!at)
        return r;
    const uint32_t v = g_rumble.load(std::memory_order_relaxed);
    r.low = static_cast<float>(v >> 16) / 65535.0f;
    r.high = static_cast<float>(v & 0xFFFF) / 65535.0f;
    r.agoMs = GetTickCount64() - at;
    return r;
}

void LogRumble() {
    static ULONGLONG s_last = 0;
    const ULONGLONG now = GetTickCount64();
    if (now - s_last < 1000)
        return;
    s_last = now;
    const unsigned calls = g_rumbleCalls.exchange(0, std::memory_order_relaxed), on = g_rumbleOn.exchange(0, std::memory_order_relaxed);
    static unsigned s_quiet = 0;  // (a line every 30 s while it's all zeros: that it's read at all)
    if (on || (calls && ++s_quiet % 30 == 1)) {
        const Rumble r = GameRumble();
        Log("Pad: the game's rumble: %u calls in the last second, %u with a motor turning (now heavy %.2f, light %.2f)", calls, on, r.low, r.high);
    }
}

Real RealPressed() {
    Real r;
    r.known = g_realKnown.load(std::memory_order_relaxed);
    const ULONGLONG now = GetTickCount64();
    for (DWORD i = 0; i < kRealControllers; ++i) {
        const ULONGLONG at = g_realAt[i].load(std::memory_order_relaxed);
        if (!at || now < at || now - at > kRealWithin)
            continue;
        const uint32_t v = g_realState[i].load(std::memory_order_relaxed);
        r.any = true;
        r.index = static_cast<int>(i);
        r.buttons = static_cast<unsigned short>(v & 0xFFFF);
        r.left = static_cast<unsigned char>(v >> 16 & 0xFF);
        r.right = static_cast<unsigned char>(v >> 24 & 0xFF);
        break;
    }
    return r;
}

void KeepGlobalInput() {
    // (Together mode: VU reads its own input there, and a late controller is AddLate's, below.)
    const bool together = togetherpolicy::Current() == togetherpolicy::Mode::kTogether;
    if (!together && g_inputHook.load(std::memory_order_relaxed) == 0)
        HookInput();
    static ULONGLONG s_next = 0;
    const ULONGLONG now = GetTickCount64();
    if (now < s_next)
        return;
    s_next = now + 1000;
    enum class Proved { kNotYet, kYes, kNo };
    static Proved s_proved = Proved::kNotYet;
    static int s_tries = 0, s_writes = 0;
    static bool s_offSaid = false, s_onSaid = false, s_writeFailSaid = false;
    static bool s_missSaid[4] = {};
    if (!config::Get().backgroundPad) {
        if (!s_offSaid)
            Log("Pad: the game reads its pad only with its window in front, as it always has ([controllers] background_pad=0 in bf3vr.ini)");
        s_offSaid = true;
        g_globalOn = false;
        return;
    }
    if (s_proved == Proved::kNo || !gamebuild::Known())
        return;
    const uint32_t base = static_cast<uint32_t>(gamebase::Base());
    const GuardedReader read;
    if (s_proved == Proved::kNotYet) {
        // Not before the game has kept its settings object (its first pad update does): its code is the game's own by then.
        bool got = false;
        const uint32_t settings = globalpad::Word(read, base + globalpad::kSettingsGlobal, &got);
        if (!got || !settings)
            return;
        const globalpad::Proofs p = globalpad::Prove(read, base);
        if (!p.ok) {
            if (++s_tries < 5)
                return;  // (looked at again a second later, five times in all)
            s_proved = Proved::kNo;
            Log("Pad: %s isn't as this bf3.exe has it (%s; looked for at %08X): the game's pad setting left alone, the stick walks only with the "
                "game's window in front",
                globalpad::ProofName(p.failed), gamebuild::Name(gamebuild::Current()), p.at);
            return;
        }
        s_proved = Proved::kYes;
        Log("Pad: the game's pad setting found (ClientSettings %08X +0x%X UseGlobalGamePadInput; %d constants borne out by its code, its field record "
            "and type names)",
            settings, globalpad::kField, globalpad::kProofs);
    }
    const globalpad::Look l = globalpad::Read(read, base);
    if (!l.ok) {
        const int m = static_cast<int>(l.miss);
        if (l.miss != globalpad::Miss::kNotYet && m >= 0 && m < 4 && !s_missSaid[m]) {
            s_missSaid[m] = true;
            Log("Pad: the game's pad setting not read: %s (%08X; said once a run): the stick walks only with the game's window in front meanwhile",
                globalpad::MissName(l.miss), l.settings);
        }
        g_globalOn = false;
        return;
    }
    if (!globalpad::Wants(l)) {
        if (!s_onSaid && !s_writes)
            Log("Pad: the game reads its pad with its window in the background (its UseGlobalGamePadInput on already)");
        s_onSaid = true;
        g_globalOn = true;
        return;
    }
    if (!WriteOne(l.at)) {
        if (!s_writeFailSaid)
            Log("Pad: the game's pad setting couldn't be written (%08X): the stick walks only with the game's window in front", l.at);
        s_writeFailSaid = true;
        g_globalOn = false;
        return;
    }
    ++s_writes;
    if (s_writes == 1)
        Log("Pad: the game reads its pad with its window in the background now (ClientSettings.UseGlobalGamePadInput 0 -> 1): the left stick walks "
            "whatever window is in front; the buttons go only with the game's window in front");
    else if (s_writes <= 5 || (s_writes & (s_writes - 1)) == 0)
        Log("Pad: the game had put its pad setting back to 0: 1 again (%d times so far)", s_writes);
    g_globalOn = true;
}

bool GlobalInputOn() {
    return g_globalOn.load(std::memory_order_relaxed);
}

void PressButtons(unsigned short mask, unsigned milliseconds) {
    if (!g_tried)
        g_hooked = Hook();
    g_buttons.store(mask, std::memory_order_relaxed);
    g_buttonsUntil.store(GetTickCount64() + milliseconds, std::memory_order_relaxed);
    Log("Pad: buttons %04X held on controller 0 for %u ms%s", mask, milliseconds, g_polled.load() ? "" : " (the game hasn't read it yet)");
}

void Install() {
    if (!g_tried)
        g_hooked = Hook();
    HookEnumDevices();
}

// The player's own dead zone (padmath.h), read from his profile once.
static float DeadZone() {
    static float s_dead = -1.0f;
    if (s_dead < 0.0f) {
        float is = 0.0f;
        const bool read = keybind::ProfileNumber("GstInput.Deadzone", is) && is >= 0.0f && is < 0.9f;
        s_dead = read ? is : padmath::kDeadZone;
        Log("Pad: the game's dead zone on its sticks: %.2f%s", s_dead, read ? " (the player's own setting)" : " (not in his profile: taken as XInput's)");
    }
    return s_dead;
}

bool SetSeatLook(float x, float y) {
    if (!g_tried)
        g_hooked = Hook();
    if (!g_hooked)
        return false;
    float px = 0.0f, py = 0.0f;
    padmath::Stick(x, y, DeadZone(), px, py);
    const SHORT sx = static_cast<SHORT>(px * 32767.0f), sy = static_cast<SHORT>(py * 32767.0f);
    if (g_seatX.exchange(sx) != sx || g_seatY.load() != sy)
        ++g_packet;
    g_seatY = sy;
    const ULONGLONG now = GetTickCount64(), readAt = g_readAt.load(std::memory_order_relaxed);
    g_seatAt = now;
    return readAt && now - readAt < kReadWithin;
}

bool SetLook(short x, short y) {
    if (!g_tried)
        g_hooked = Hook();
    if (!g_hooked)
        return false;
    const SHORT sx = x < -32767 ? SHORT{-32767} : x, sy = y < -32767 ? SHORT{-32767} : y;
    if (sx != g_rx.load() || sy != g_ry.load()) {
        g_rx = sx;
        g_ry = sy;
        ++g_packet;
    }
    if (GetTickCount64() - g_lookAt.load() >= 250)
        Log("Pad: the jet's seat: the right stick goes in as controller 0's right stick");
    g_lookAt = GetTickCount64();
    return true;
}

bool SetTank(unsigned char lt, unsigned char rt, short steer, short rx, short ry, bool on) {
    if (!on) {
        g_tankAt = 0;
        return g_hooked;
    }
    if (!g_tried)
        g_hooked = Hook();
    if (!g_hooked)
        return false;
    const int given[5] = {lt, rt, steer, rx, ry};
    bool changed = false;
    for (int i = 0; i < 5; ++i)
        changed |= g_tank[i].exchange(given[i], std::memory_order_relaxed) != given[i];
    if (changed)
        ++g_packet;
    if (!TankActive())
        Log("Pad: the tank's seat: the left stick goes in as controller 0's triggers and its left stick's X, the right one as its right stick");
    g_tankAt = GetTickCount64();
    return true;
}

bool SetMove(float x, float y, bool vehicle) {
    if (!g_tried)
        g_hooked = Hook();
    if (!g_hooked)
        return false;
    // Past the game's own dead zone (XInput's usual 24% of the range) as soon as the stick moves
    // at all, then on to full: a small push walks slowly rather than not at all.
    // (The player's own dead zone where the mod made the controller late: a server's client. The campaign's walk stays as it was tuned.)
    const float kGameDeadZone = g_late.load(std::memory_order_relaxed) ? DeadZone() : XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE / 32767.0f;
    const float length = std::sqrt(x * x + y * y);
    SHORT sx = 0, sy = 0;
    if (length > 0.001f) {
        const float scale = (kGameDeadZone + (1.0f - kGameDeadZone) * std::min(length, 1.0f)) / length * 32767.0f;
        sx = static_cast<SHORT>(std::clamp(x * scale, -32767.0f, 32767.0f));
        sy = static_cast<SHORT>(std::clamp(y * scale, -32767.0f, 32767.0f));
    }
    WORD triggers = 0;
    if (vehicle) {
        const padmath::Vehicle v = padmath::Drive(x, y, DeadZone());
        sx = static_cast<SHORT>(v.stickX * 32767.0f), sy = 0;
        triggers = static_cast<WORD>(v.brake | v.throttle << 8);
    }
    if (sx != g_x.load() || sy != g_y.load() || triggers != g_triggers.load()) {
        g_x = sx;
        g_y = sy;
        g_triggers = triggers;
        ++g_packet;
    }
    const ULONGLONG now = GetTickCount64();
    static ULONGLONG s_since = 0;  // since when the mod's stick has been on without a break
    if (now - g_setAt.load() >= 250)
        s_since = now;
    g_setAt = now;

    // Walking through the stick only while the game reads it (each frame when it does).
    const ULONGLONG readAt = g_readAt.load(std::memory_order_relaxed);
    const bool read = readAt && now - readAt < kReadWithin;
    static bool s_read = true;
    static int s_kicks = 0;
    static ULONGLONG s_kickedAt = 0;
    if (read != s_read && (read || now - s_since >= kReadWithin)) {
        s_read = read;
        if (read) {
            Log("Pad: the game reads controller 0 again%s; walking goes through its left stick",
                s_kicks ? " (after being told the devices changed)" : "");
            s_kicks = 0;
        } else {
            Log("Pad: the game isn't reading controller 0; walking on W/A/S/D until it does (it asked for any "
                "controller %d times since the hook)",
                g_asked.load());
        }
    }
    // Not read for a while (the stick on all along): the game told the devices changed, so it looks for its
    // controllers again; a few times a stall, not to keep it re-scanning.
    const ULONGLONG quiet = now - std::max(readAt, s_since);
    // (The mod come in after the game's look for controllers, as in a VU client: it has none to read, and telling it the devices changed adds none.)
    static bool s_lateTried = false;
    if (togetherpolicy::Current() == togetherpolicy::Mode::kTogether && !read && !readAt && quiet >= kLateAfter && !s_lateTried) {
        s_lateTried = true;
        AddLate();
    }
    EndLate();
    if (!read && quiet >= kKickAfter && s_kicks < kKicks && now - s_kickedAt >= kKickAfter) {
        HWND game = nullptr;
        EnumWindows(FindGameWindow, reinterpret_cast<LPARAM>(&game));
        if (game) {
            ++s_kicks;
            s_kickedAt = now;
            PostMessageW(game, WM_DEVICECHANGE, 0x0007 /* DBT_DEVNODES_CHANGED */, 0);
            Log("Pad: controller 0 not read for %.1f s; the game told the devices changed (%d of %d)", quiet / 1000.0,
                s_kicks, kKicks);
        }
    }
    return read;
}

}
