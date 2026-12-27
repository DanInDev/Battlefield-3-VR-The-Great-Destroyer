// The tank's cabin in the running game: its file and its drawing made ready, the rules stepped, the cameras told, the picture drawn, the log (cabinrun.h).
#include "cabinrun.h"

#include <windows.h>
#include <d3d11.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <exception>
#include <filesystem>
#include <iterator>
#include <string>
#include <thread>
#include <vector>

#include "cabindraw.h"
#include "cabinfile.h"
#include "cabinhands.h"
#include "cabinmake.h"
#include "cabinmap.h"
#include "cabinown.h"
#include "cabinplaces.h"
#include "cabinrules.h"
#include "cabinspace.h"
#include "cabinways.h"
#include "camera.h"
#include "crewrun.h"
#include "gamebuild.h"
#include "god.h"
#include "hands.h"
#include "input.h"
#include "launchreport.h"
#include "levelfix.h"
#include "gamebuild1210_levelfix.h"
#include "log.h"
#include "menustate.h"
#include "skin.h"
#include "tankcontrols.h"
#include "tankrun.h"

namespace {

using namespace cabinways;

double Seconds() {
    static const double s_per = [] {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        return 1.0 / static_cast<double>(f.QuadPart);
    }();
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return static_cast<double>(t.QuadPart) * s_per;
}
constexpr float kToDegrees = 180.0f / tankseat::kPi;

// ---- The words, whole under a lock (read once a frame) ----
SRWLOCK g_wordsLock = SRWLOCK_INIT;
Words g_words, g_reading;
constexpr double kDrivesFor = 0.2;   // seconds
bool g_saidWords = false;
Words WordsNow() {
    AcquireSRWLockShared(&g_wordsLock);
    const Words w = g_words;
    ReleaseSRWLockShared(&g_wordsLock);
    return w;
}

// ---- The cabin itself: its file, the steel's tree, the arms' bones, the drawing. All of it on a thread of its own, but for the drawing where the game's device
// lets one thread alone make things: that thread does it then, in one go (kMade). ----
enum State : int { kNone, kMaking, kMade, kReady, kFailed };
std::atomic<int> g_state{kNone};
std::atomic<bool> g_stop{false};     // the thread is to give up: the level left, or the word at 0
std::vector<uint8_t> g_bytes;        // the file, kMade alone
cabinspace::Space g_steel;           // whole before kMade and kReady, let go of by the drawing thread
cabinhands::Rig g_rig;
ID3D11Device* g_device = nullptr;    // what it is made on, held as long as it is
double g_tryAt = 0.0;                // not before this
int g_fails = 0;

void Line(const char* text) { Log("%s", text); }
unsigned FreeMb() {  // of the 4 GB a 32-bit program can hold anything in
    MEMORYSTATUSEX m{sizeof(m)};
    return GlobalMemoryStatusEx(&m) ? static_cast<unsigned>(m.ullAvailVirtual >> 20) : 0;
}
constexpr unsigned kLeastMb = 300;   // with less than this free it isn't begun: the game comes first

std::wstring FolderOf(HMODULE module) {
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(module, path, MAX_PATH);
    std::wstring w = path;
    const size_t end = w.find_last_of(L'\\');
    w.resize(end == std::wstring::npos ? 0 : end);
    return w;
}
HMODULE Self() {
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&FreeMb), &self);
    return self;
}
bool Stopped() { return g_stop.load(std::memory_order_relaxed); }

struct Work {
    ID3D11Device* device = nullptr;
    bool drawing = false;            // the drawing too, here
    std::vector<uint8_t> bytes;
    std::string no;                  // why there is none
    double file = 0.0, steel = 0.0, draw = 0.0;  // ms
};
void DoWork(void* it) {
    Work& w = *static_cast<Work*>(it);
    try {
        double from = Seconds();
        const auto took = [&from] {
            const double now = Seconds(), ms = (now - from) * 1000.0;
            from = now;
            return ms;
        };
        cabinmake::Setup setup;
        setup.game = FolderOf(nullptr), setup.keep = FolderOf(Self());
        setup.log = &Line, setup.stop = &Stopped;
        w.bytes = cabinmake::Get(setup);
        w.file = took();
        if (Stopped())
            return;
        if (w.bytes.empty() || !cabinfile::Good(w.bytes.data(), static_cast<uint32_t>(w.bytes.size()))) {
            w.no = "its file couldn't be made from your game's own files (the lines before this one say why)";
            return;
        }
        const cabinfile::View view{reinterpret_cast<const char*>(w.bytes.data())};
        if (!g_steel.Make(view)) {
            w.no = "its file has no tank in it";
            return;
        }
        if (!cabinhands::Make(view, g_rig, &Line)) {
            w.no = "its file's arms can't be used";
            return;
        }
        w.steel = took();
        if (w.drawing && !Stopped() && !cabindraw::Make(w.device, view, &Line))
            w.no = "the graphics card can't take it (the lines before this one say why)";
        w.draw = took();
    } catch (const std::exception& e) {
        w.no = std::string("no room for it: ") + e.what();
    }
}
// work(it), a fault inside it (a page of the game's files that can't be read) ending it and nothing else.
bool Guarded(void (*work)(void*), void* it, DWORD& code) {
    __try {
        work(it);
        return true;
    } __except (code = GetExceptionCode(), EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
void Refuse(const std::string& why) {
    Log("Cabin: no cabin in this level, the tank's sight as before: %s", why.c_str());
    launchreport::Line("the tank's inside isn't there to sit back in, its sight is as before: %s", why.c_str());
}
void Thread(ID3D11Device* device, bool drawing) {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    const unsigned before = FreeMb();
    Work w;
    w.device = device, w.drawing = drawing;
    DWORD code = 0;
    if (!Guarded(&DoWork, &w, code)) {
        char text[64];
        std::snprintf(text, sizeof(text), "a fault as it was made (0x%08lX)", code);
        w.no = text;
    }
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL);  // (the log's lock is never held by a thread kept waiting)
    if (Stopped() || !w.no.empty()) {
        if (drawing)
            cabindraw::Drop();
        g_steel = {}, g_rig = {};
        if (!Stopped())
            Refuse(w.no);
        g_state.store(Stopped() ? kNone : kFailed, std::memory_order_release);
        return;
    }
    const double mb = static_cast<double>(w.bytes.size()) / 1048576.0;
    if (drawing)
        std::vector<uint8_t>().swap(w.bytes);
    else
        g_bytes = std::move(w.bytes);
    char draw[80] = "its drawing still to be made, by the game's own drawing thread";
    if (drawing)
        std::snprintf(draw, sizeof(draw), "its drawing in %.1f s", w.draw / 1000.0);
    Log("Cabin: %s: its file in %.1f s (%.1f MB), its steel and its arms in %.0f ms, %s; %u MB of the game's memory free (%u before)", drawing ? "ready" : "nearly ready",
        w.file / 1000.0, mb, w.steel, draw, FreeMb(), before);
    g_state.store(drawing ? kReady : kMade, std::memory_order_release);
}
void Start(ID3D11Device* device, double now) {
    if (!device || now < g_tryAt)
        return;
    if (const unsigned mb = FreeMb(); mb < kLeastMb) {
        static bool s_said = false;
        if (!s_said)
            Log("Cabin: not begun yet: only %u MB of the game's memory are free (%u wanted); looked at again", mb, kLeastMb);
        s_said = true, g_tryAt = now + 10.0;
        return;
    }
    if (g_device)
        g_device->Release();
    g_device = device;
    g_device->AddRef();
    const bool drawing = !(device->GetCreationFlags() & D3D11_CREATE_DEVICE_SINGLETHREADED);
    g_stop.store(false, std::memory_order_relaxed);
    g_state.store(kMaking, std::memory_order_relaxed);
    try {
        std::thread(Thread, device, drawing).detach();
    } catch (const std::exception& e) {
        Refuse(std::string("no thread to make it on: ") + e.what());
        g_state.store(kFailed, std::memory_order_relaxed);
    }
}

// ---- The game's picture as it is before the cabin goes over it, one for both eyes ----
struct Outside {
    ID3D11Texture2D* texture = nullptr;
    ID3D11ShaderResourceView* view = nullptr;
    D3D11_TEXTURE2D_DESC of{};       // the picture it is a copy of
    void Drop() {
        if (view)
            view->Release();
        if (texture)
            texture->Release();
        view = nullptr, texture = nullptr;
    }
} g_outside;
bool Srgb(DXGI_FORMAT f) { return f == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB || f == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB || f == DXGI_FORMAT_B8G8R8X8_UNORM_SRGB; }
DXGI_FORMAT Loose(DXGI_FORMAT f) {
    return f == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB   ? DXGI_FORMAT_R8G8B8A8_TYPELESS
           : f == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB ? DXGI_FORMAT_B8G8R8A8_TYPELESS
                                                  : DXGI_FORMAT_B8G8R8X8_TYPELESS;
}
DXGI_FORMAT Plain(DXGI_FORMAT f) {
    return f == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB   ? DXGI_FORMAT_R8G8B8A8_UNORM
           : f == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB ? DXGI_FORMAT_B8G8R8A8_UNORM
                                                  : DXGI_FORMAT_B8G8R8X8_UNORM;
}
HRESULT MakeOutside(ID3D11Device* device, const D3D11_TEXTURE2D_DESC& of) {
    if (g_outside.view && g_outside.of.Width == of.Width && g_outside.of.Height == of.Height && g_outside.of.Format == of.Format)
        return S_OK;
    g_outside.Drop();
    g_outside.of = of;
    D3D11_TEXTURE2D_DESC d{};
    d.Width = of.Width, d.Height = of.Height;
    d.MipLevels = d.ArraySize = 1;
    d.SampleDesc.Count = 1;
    d.Format = Srgb(of.Format) ? Loose(of.Format) : of.Format;
    d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    HRESULT hr = device->CreateTexture2D(&d, nullptr, &g_outside.texture);
    if (SUCCEEDED(hr)) {
        const CD3D11_SHADER_RESOURCE_VIEW_DESC as(D3D11_SRV_DIMENSION_TEXTURE2D, Plain(of.Format));  // (display values, as the game wrote them)
        hr = device->CreateShaderResourceView(g_outside.texture, Srgb(of.Format) ? &as : nullptr, &g_outside.view);
    }
    if (FAILED(hr))
        g_outside.Drop();
    return hr;
}

// ---- What it costs, on the card (its own clock, a picture in eight) and on the processor ----
struct Clock {
    ID3D11Query *whole = nullptr, *from = nullptr, *to = nullptr;
    bool waits = false;
} g_clocks[4];
bool g_clocksMade = false;
struct Cost {
    double sum = 0.0, most = 0.0;
    int count = 0;
    void Add(double ms) { sum += ms, most = std::max(most, ms), ++count; }
    double Mean() const { return count ? sum / count : 0.0; }
};
Cost g_card, g_processor, g_marks;
double g_costsFrom = 0.0;
void DropClocks() {
    for (Clock& c : g_clocks) {
        for (ID3D11Query* q : {c.whole, c.from, c.to})
            if (q)
                q->Release();
        c = {};
    }
    g_clocksMade = false;
}
void ReadClocks(ID3D11DeviceContext* ctx) {
    const auto read = [ctx](ID3D11Query* q, void* out, UINT size) { return ctx->GetData(q, out, size, D3D11_ASYNC_GETDATA_DONOTFLUSH) == S_OK; };
    for (Clock& c : g_clocks) {
        D3D11_QUERY_DATA_TIMESTAMP_DISJOINT d{};
        UINT64 from = 0, to = 0;
        if (!c.waits || !read(c.whole, &d, sizeof(d)) || !read(c.from, &from, sizeof(from)) || !read(c.to, &to, sizeof(to)))
            continue;
        c.waits = false;
        if (!d.Disjoint && d.Frequency && to >= from)
            g_card.Add(1000.0 * static_cast<double>(to - from) / static_cast<double>(d.Frequency));
    }
}
Clock* FreeClock(ID3D11Device* device) {
    if (!g_clocksMade) {
        g_clocksMade = true;
        const D3D11_QUERY_DESC whole{D3D11_QUERY_TIMESTAMP_DISJOINT, 0}, stamp{D3D11_QUERY_TIMESTAMP, 0};
        bool all = true;
        for (Clock& c : g_clocks)
            all = SUCCEEDED(device->CreateQuery(&whole, &c.whole)) && SUCCEEDED(device->CreateQuery(&stamp, &c.from)) && SUCCEEDED(device->CreateQuery(&stamp, &c.to)) && all;
        if (!all)
            Log("Cabin: its time on the card can't be measured");
    }
    for (Clock& c : g_clocks)
        if (!c.waits && c.whole && c.from && c.to)
            return &c;
    return nullptr;
}

// ---- The level ----
struct Level {
    unsigned soldier = 0;
    char name[48] = "";
    double lookAt = 0.0;
    int looks = 0;
    bool tank = false;               // Thunder Run or Fear No Evil
} g_level;
double g_soldierAt = -1000.0;        // his soldier was last there
// By its sub-levels' names ("Levels/SP_Tank/..."), looked for once a life: a guarded read of the game's own list of them.
void LookForLevel(double now) {
    if (const unsigned soldier = god::SoldierSerial(); soldier != g_level.soldier) {
        const bool tank = g_level.tank;  // (a checkpoint's load most of the time: the same level till its name says another)
        g_level = {};
        g_level.soldier = soldier, g_level.tank = tank;
    }
    if (g_level.name[0] || now < g_level.lookAt || !gamebuild::Known())
        return;
    g_level.lookAt = now + (g_level.looks < 15 ? 2.0 : 15.0);
    ++g_level.looks;
    static levelfix::Walk s_walk;
    const levelfix::Addr addresses = gamebuild::Current() == gamebuild::kUpdate1210 ? levelfix::u1210::GameAddr() : levelfix::Addr{};
    const auto read = [](uint32_t a, void* out, size_t size) {
        return a >= 0x10000 && a <= 0xFFFFFFFFu - static_cast<uint32_t>(size) && camera::SafeRead(a, out, size);
    };
    levelfix::WalkSubLevelsInto(read, addresses, s_walk);
    for (int i = 0; i < s_walk.count && !LevelOf(s_walk.at[i].name, g_level.name); ++i)
        ;
    if (g_level.name[0])
        g_level.tank = TankLevel(g_level.name);
}

// ---- The frame's own (the drawing thread's) ----
cabinrules::State g_rules;
cabinrules::In g_in;
cabinrules::Out g_now;
bool g_fresh = true;                 // the rules begin afresh
bool g_wanted = false, g_stepped = false;
double g_secondsWas = 0.0;
std::atomic<bool> g_recentred{false};
float g_rawFire = 0.0f, g_rawZoom = 0.0f;
double g_outAt = 0.0;                // he left the full view
int g_drawnOut = 0;                  // pictures drawn since
double g_lineAt = 0.0;
int g_idle = 0;                      // frames since the last picture was asked for with a share of the head
Picture g_shown;                     // how the picture shown last was drawn
std::atomic<double> g_shotAt{-1000.0};
cabinways::Sway g_sway;              // the drawing thread's
uint32_t g_swayId = 0;
double g_swayAt = -1000.0;
float g_swayMost = 0.0f;             // metres, since the last line of the log
float g_life = -1.0f;                // what is left of the tank, 0 to 1; -1 not known
cabinways::Alarm g_alarm;            // it is hit, or nearly lost
double g_marksAt = 0.0;
int g_marksCount = 0;
cabin::Blip g_marksWere[cabin::kMostBlips];
cabinhands::Eased g_fingers;         // a finger on a button goes, it doesn't jump
double g_fingersAt = 0.0;

// The pictures asked for and built (Follow's thread, and the builder's).
SRWLOCK g_picturesLock = SRWLOCK_INIT;
Pictures g_pictures;

const char* ShowName(cabinrules::Show s) {
    return s == cabinrules::Show::kSeat ? "in the seat" : s == cabinrules::Show::kSliding ? "on the way" : "in the full view";
}
void Publish(double now) {
    const bool out = g_now.show != cabinrules::Show::kFull, was = cabinrun::Out();
    cabinrun::g_out.store(out, std::memory_order_relaxed);
    if (out && !was) {
        g_outAt = now, g_drawnOut = 0;
        g_card = g_processor = g_marks = {}, g_costsFrom = now;
        g_marksAt = 0.0, g_lineAt = 0.0;
        g_fingers = {}, g_fingersAt = now;
    } else if (was && !out) {
        Log("Cabin: back in the full view after %.1f s out of it (%d pictures of it drawn)", now - g_outAt, g_drawnOut);
    }
}
// Everything as without the cabin, and the rules from their beginning. why: for the log, where he was out.
void Afresh(const char* why, double now) {
    if (g_fresh)
        return;
    g_fresh = true;
    if (cabinrun::Out())
        Log("Cabin: the full view at once: %s", why);
    cabinrules::Fresh(g_rules);
    g_now = {};
    g_alarm.top = -1.0f, g_alarm.hitAt = -1000.0, g_alarm.calm = 0.0f;
    cabinrun::g_feeds.store(false, std::memory_order_relaxed);
    Publish(now);
}
void LetGo(const char* why) {
    cabindraw::Drop();
    g_outside.Drop();
    DropClocks();
    g_steel = {}, g_rig = {};
    std::vector<uint8_t>().swap(g_bytes);
    if (g_device)
        g_device->Release(), g_device = nullptr;
    g_state.store(kNone, std::memory_order_relaxed);
    Log("Cabin: let go of: %s (%u MB of the game's memory free)", why, FreeMb());
}
// It couldn't be drawn: made again in a while, three times at the most.
void Broken(const char* why, double now) {
    ++g_fails;
    Log("Cabin: it can't be drawn: %s (%s)", why, g_fails < 3 ? "made again in 5 s" : "the third time: none till the next start");
    LetGo("it couldn't be drawn");
    if (g_fails >= 3)
        launchreport::Line("the tank's inside can't be drawn, its sight is as before: %s", why);
    g_tryAt = now + 5.0;
}
// The file and the drawing: begun as a tank mission's level is on, let go of as it is left.
void Keep(const Words& w, ID3D11Device* device, double now) {
    if (god::PlayerClientSoldier())
        g_soldierAt = now, LookForLevel(now);
    if (tankrun::g_driving.load(std::memory_order_relaxed) && crewrun::SeatNow() == crewseats::Seat::kDriver)
        g_level.tank = true;  // (its name not read: he sits in the tank)
    const bool want = w.on && g_level.tank && now - g_soldierAt < 60.0 && g_fails < 3;  // (a load is over within a minute, or he is in the menus)
    switch (g_state.load(std::memory_order_acquire)) {
    case kNone:
        if (want)
            Start(device, now);
        break;
    case kMaking:
        if (!want && !g_stop.exchange(true, std::memory_order_relaxed))  // (for good, though he comes back meanwhile: half a cabin is none. Begun anew after it)
            cabindraw::GiveUp();
        break;
    case kMade:
        if (!want) {
            LetGo(w.on ? "the level left" : "weapon.txt tankcabin 0");
        } else {
            const double from = Seconds();
            const bool made = cabindraw::Make(g_device, cabinfile::View{reinterpret_cast<const char*>(g_bytes.data())}, &Line);
            std::vector<uint8_t>().swap(g_bytes);
            if (!made) {
                Broken("the graphics card can't take it", now);
                break;
            }
            Log("Cabin: the card's copy made in %.0f ms on the drawing thread (the game's device takes one thread alone)", (Seconds() - from) * 1000.0);
            g_state.store(kReady, std::memory_order_relaxed);
        }
        break;
    case kReady:
        if (!want)
            LetGo(w.on ? "the level left" : "weapon.txt tankcabin 0");
        else if (device && device != g_device)
            LetGo("the game draws on another device now: made again on it");
        break;
    case kFailed:
        if (!g_level.tank)
            g_state.store(kNone, std::memory_order_relaxed);  // (another level: tried again at the next tank one)
        break;
    }
}

void StepNow() {
    if (!g_wanted || g_stepped)
        return;
    const double now = Seconds();
    g_stepped = true, g_fresh = false;
    cabinrules::Step(g_rules, g_in, g_now);
    g_in.recentred = false;
    if (g_now.say)
        Log("%s", g_now.say);
    for (int i = 0; i < 2; ++i)
        if (const cabinrules::Buzz& b = g_now.buzz[i]; b.strength > 0.0f && b.seconds > 0.0f)
            input::Buzz(i, b.strength, b.seconds);
    const bool out = g_now.show != cabinrules::Show::kFull;
    cabinrun::g_feeds.store(out || g_now.ownsGrips || g_now.fire != g_rawFire || g_now.zoom != g_rawZoom, std::memory_order_relaxed);
    if (g_now.ownsGrips)
        cabinrun::g_grips.store(3, std::memory_order_relaxed);
    Publish(now);
}

Picture PictureOf(uint32_t pose) {
    AcquireSRWLockShared(&g_picturesLock);
    const Picture* const p = g_pictures.Drawn(pose);
    const Picture found = p ? *p : Picture{};
    ReleaseSRWLockShared(&g_picturesLock);
    return found;
}

void Second(double now, const cabinrun::Shown& s, const Words& w) {
    if (!w.log || now - g_lineAt < 1.0)
        return;
    g_lineAt = now;
    const cabin::Frame& f = g_now.frame;
    static constexpr const char* kHolds[] = {"free", "on its stick", "on the monitor", "round the toy"};
    const auto hand = [&](int i) { return f.hand[i].shown ? kHolds[static_cast<int>(f.hand[i].hold) & 3] : "not shown"; };
    char life[24] = "not known";
    if (g_life >= 0.0f)
        std::snprintf(life, sizeof(life), "%.0f %%", g_life * 100.0f);
    Log("Cabin: %s; the picture flat %.2f, the full view over it %.2f, dark %.2f; the cameras follow %.2f of the head, this picture %.2f (pose %u%s), its gun %+.1f "
        "degrees, turned up after it %+.1f, the hull %+.0f; the head %.2f %.2f %.2f in the cabin; hands %s, %s; sticks %+.0f %+.0f, %+.0f %+.0f degrees; the tank "
        "gets %.2f %.2f, %.2f %.2f, fire %.2f, zoom %.2f; %d marks; the tank's life %s; it leans %+.1f back and %+.1f to the right, rocked up to %.1f cm",
        ShowName(g_now.show), f.flat, f.over, f.dim, g_now.follow, g_shown.share, s.pose, g_shown.built ? "" : ", its cameras not noted", g_shown.gun * kToDegrees,
        g_shown.rise * kToDegrees, g_shown.hull * kToDegrees, f.head.p.x, f.head.p.y, f.head.p.z, hand(0), hand(1), f.stick[0][0] * kToDegrees,
        f.stick[0][1] * kToDegrees, f.stick[1][0] * kToDegrees, f.stick[1][1] * kToDegrees, g_now.drive[0], g_now.drive[1], g_now.turn[0], g_now.turn[1],
        g_now.fire, g_now.zoom, f.blips, life, std::asin(std::clamp(g_sway.up[2], -1.0f, 1.0f)) * kToDegrees, std::asin(std::clamp(g_sway.up[0], -1.0f, 1.0f)) * kToDegrees,
        g_swayMost * 100.0f);
    g_swayMost = 0.0f;
}
// "tankcabinlog 2": the tank's movement, picture by picture, to be looked at afterwards. A quarter of an hour of it at the most.
void Record(double now, const V3& sway) {
    static FILE* s_file = nullptr;
    static int s_lines = 0;
    if (s_lines >= 65000 || !g_shown.built || !g_shown.rock.known)
        return;
    if (!s_file) {
        s_file = _wfopen((std::filesystem::path(FolderOf(Self())) / "cabin" / "motion.csv").c_str(), L"w");
        if (!s_file) {
            s_lines = 65000;
            return;
        }
        std::fputs("now,pose,eye,,,hull,,,up,,,right,,,back,,,game,,,,,,,,,weapon,,,gun,life,shot,sway,,,lean,\n", s_file);
    }
    const cabinways::Rock& r = g_shown.rock;
    std::fprintf(s_file, "%.5f,%u", now, g_shown.id);
    for (const float* v : {r.eye, r.hull, r.up, r.level[0], r.level[2], r.game, r.game + 3, r.game + 6, r.weapon})
        std::fprintf(s_file, ",%.5f,%.5f,%.5f", v[0], v[1], v[2]);
    std::fprintf(s_file, ",%.5f,%.3f,%.3f,%.4f,%.4f,%.4f,%.5f,%.5f\n", g_shown.gun, g_life, std::min(now - g_shotAt.load(std::memory_order_relaxed), 99.0), sway.x, sway.y, sway.z,
                 g_sway.up[2], g_sway.up[0]);
    if (++s_lines % 72 == 0)
        std::fflush(s_file);
}
void Costs(double now) {
    if (now - g_costsFrom < 10.0)
        return;
    if (g_processor.count)
        Log("Cabin: %d pictures drawn in %.0f s: %.2f ms of the card's time each (%.2f at the most), %.2f ms of the processor's (%.2f), %.3f of them for the map's marks",
            g_processor.count, now - g_costsFrom, g_card.Mean(), g_card.most, g_processor.Mean(), g_processor.most, g_marks.sum / g_processor.count);
    g_card = g_processor = g_marks = {};
    g_costsFrom = now;
}

}  // namespace

namespace cabinrun {

void ReadBegin() { g_reading = Words{}; }
bool ReadWord(const char* line) { return cabinways::ReadWord(line, g_reading); }
void ReadEnd() {
    const Words was = WordsNow(), w = g_reading;
    AcquireSRWLockExclusive(&g_wordsLock);
    g_words = w;
    ReleaseSRWLockExclusive(&g_wordsLock);
    if (g_saidWords && Same(was, w))
        return;
    g_saidWords = true;
    if (!w.on)
        Log("Cabin: the tank without its inside to sit back in, its sight as before (weapon.txt tankcabin 0)");
    else
        Log("Cabin: in the two tank missions he can pull himself back from the sight into the tank (weapon.txt tankcabin 1, the default); lit %.2f (tankcabinlight); the "
            "sticks %s%s%s",
            w.light,
            w.motion < 0 ? "as VR SETTINGS has them" : w.motion ? "by the hands' motion too (tankmotion 1)" : "by the thumbsticks alone (tankmotion 0)",
            w.test == 1   ? "; to the seat by itself (tankcabintest 1)"
            : w.test == 2 ? "; back to the full view by itself (tankcabintest 2)"
                          : "",
            w.log ? "; a line a second (tankcabinlog 1)" : "");
}

bool Wants() {
    return g_state.load(std::memory_order_acquire) == kReady && tankrun::g_driving.load(std::memory_order_relaxed) && crewrun::SeatNow() == crewseats::Seat::kDriver &&
           WordsNow().on;
}

void Begin(const Told& told, ID3D11Device* device) {
    const double now = Seconds();
    const Words w = WordsNow();
    g_wanted = g_stepped = false;
    g_reads.store(false, std::memory_order_relaxed);
    g_drawn.store(false, std::memory_order_relaxed);
    Keep(w, device, now);
    const bool ready = w.on && g_state.load(std::memory_order_acquire) == kReady;
    g_usable.store(ready, std::memory_order_relaxed);
    if (Builds() && !Out() && ++g_idle > Pictures::kMost)
        g_builds.store(false, std::memory_order_relaxed);  // (no picture asked for with a share of the head comes any more)
    const bool sight = tankrun::g_driving.load(std::memory_order_relaxed) && crewrun::SeatNow() == crewseats::Seat::kDriver;
    const char* const why = !ready                                                 ? "the cabin isn't there"
                            : !sight                                               ? "he left the tank's sight"
                            : told.no                                              ? told.no
                            : !god::PlayerClientSoldier() || god::PlayerDead()     ? "no soldier, or a dead one"
                                                                                   : nullptr;
    if (why) {
        Afresh(why, now);
        return;
    }
    if (g_fresh) {  // (a player's own build\grip.txt has another hold than the built-in one)
        float left[12];
        hands::LeftLineUp(left);
        cabinhands::SetLineUp(left);
    }
    if (told.head)
        g_in.head = told.at;
    const double seconds = told.seconds;
    float step = static_cast<float>(seconds - g_secondsWas);
    if (g_fresh || !(step >= 0.0f && step < 0.5f))
        step = 0.0f;
    g_secondsWas = seconds;
    g_in.seconds = seconds, g_in.step = step;
    // (As a menu goes or comes these change for a single picture: he is back in the seat only once he has driven for a moment.)
    static double s_drivesFrom = 0.0;
    const bool drives = told.play && crewrun::Drives() && !menustate::Up() && !skin::GamePaused();
    if (!drives)
        s_drivesFrom = seconds + kDrivesFor;
    g_in.driving = drives && seconds >= s_drivesFrom;
    g_in.ready = true;
    g_in.recentred |= g_recentred.exchange(false, std::memory_order_relaxed);
    g_in.motion = w.motion < 0 ? tankcontrols::Motion() : w.motion != 0;
    g_in.glide = w.test;
    g_in.space = &g_steel;
    g_wanted = told.head || !g_fresh;
    g_reads.store(g_wanted, std::memory_order_relaxed);
}

void Hands(const Pad (&pads)[2]) {
    int grips = g_grips.load(std::memory_order_relaxed);
    if (grips) {  // (a grip the cabin had is the others' again once it has been let go)
        for (int i = 0; i < 2; ++i)
            if (!(pads[i].squeeze >= 0.25f))
                grips &= ~(1 << i);
        g_grips.store(grips, std::memory_order_relaxed);
    }
    if (!g_wanted)
        return;
    for (int i = 0; i < 2; ++i) {
        cabinrules::Controller& c = g_in.hand[i];
        c.tracked = pads[i].tracked, c.grip = pads[i].grip;
        c.squeeze = pads[i].squeeze, c.trigger = pads[i].trigger;
        c.stickX = pads[i].x, c.stickY = pads[i].y;
        c.thumb = pads[i].thumb;
    }
    g_rawFire = pads[1].trigger, g_rawZoom = pads[0].trigger;
    StepNow();
}

void Settle() {
    if (!g_wanted || g_stepped)
        return;
    for (cabinrules::Controller& c : g_in.hand)
        c = {};
    g_rawFire = g_rawZoom = 0.0f;
    StepNow();
}

void NoteRecentered() { g_recentred.store(true, std::memory_order_relaxed); }

void Sticks(float& leftX, float& leftY, float& rightX, float& rightY) {
    leftX = g_now.drive[0], leftY = g_now.drive[1];
    rightX = g_now.turn[0], rightY = g_now.turn[1];
}
void Triggers(float& right, float& left) { right = g_now.fire, left = g_now.zoom; }

void Follow(uint32_t pose, float* turn4, float* place3, cabin::Pose (&eye)[2]) {
    const float share = std::isfinite(g_now.follow) ? std::clamp(g_now.follow, 0.0f, 1.0f) : 1.0f;
    AcquireSRWLockExclusive(&g_picturesLock);
    g_pictures.Ask(pose, share);
    ReleaseSRWLockExclusive(&g_picturesLock);
    g_idle = 0;
    g_builds.store(true, std::memory_order_relaxed);
    Q4 turn{turn4[0], turn4[1], turn4[2], turn4[3]};
    V3 place{place3[0], place3[1], place3[2]};
    cabinways::Follow(share, turn, place, eye);
    turn4[0] = turn.x, turn4[1] = turn.y, turn4[2] = turn.z, turn4[3] = turn.w;
    place3[0] = place.x, place3[1] = place.y, place3[2] = place.z;
}

float Build(uint32_t pose, float gun, float hull, const float* place3, const float* ahead3, const cabinways::Rock* rock) {
    float rise = 0.0f;
    AcquireSRWLockExclusive(&g_picturesLock);
    if (Picture* const p = g_pictures.Find(pose)) {
        p->built = true;
        p->gun = gun, p->hull = hull, p->rock = rock ? *rock : cabinways::Rock{};
        p->rise = rise = RiseOf(gun, p->share);
        std::copy_n(place3, 3, p->place);
        std::copy_n(ahead3, 3, p->ahead);
    }
    ReleaseSRWLockExclusive(&g_picturesLock);
    return rise;
}

void Raised(uint32_t pose, float* turn4) {
    const Picture p = PictureOf(pose);
    if (p.rise == 0.0f)
        return;
    const Q4 q = Mul(Rise(p.rise), {turn4[0], turn4[1], turn4[2], turn4[3]});
    turn4[0] = q.x, turn4[1] = q.y, turn4[2] = q.z, turn4[3] = q.w;
}

void Shot() { g_shotAt.store(Seconds(), std::memory_order_relaxed); }

bool AsDrawn(uint32_t pose) { return g_now.frame.over > 0.0f && PictureOf(pose).share >= 1.0f; }

bool Draw(ID3D11Device* device, const Shown& s) {
    if (!Out() || !g_stepped || g_state.load(std::memory_order_acquire) != kReady || !s.back || device != g_device)
        return false;
    if (g_now.frame.over >= 1.0f)
        return false;  // (nothing but the full view yet: it goes out as it is, with its own eyes)
    const double now = Seconds();
    const Words w = WordsNow();
    D3D11_TEXTURE2D_DESC of{};
    s.back->GetDesc(&of);
    if (of.SampleDesc.Count != 1 || of.Width < 16 || of.Height < 16) {
        Broken("the game's picture isn't one that can be copied (several samples a pixel)", now);
        return false;
    }
    if (const HRESULT hr = MakeOutside(device, of); FAILED(hr)) {
        char why[96];
        std::snprintf(why, sizeof(why), "no room for a copy of the game's picture (%ux%u, 0x%08lX)", of.Width, of.Height, static_cast<unsigned long>(hr));
        Broken(why, now);
        return false;
    }

    // How the picture was drawn. (None noted: as in the full view, on the first pictures of the way out.)
    const Picture picture = PictureOf(s.pose);
    if (picture.built)
        g_shown = picture;
    else
        g_shown.id = picture.id, g_shown.share = picture.share, g_shown.rise = 0.0f, g_shown.built = false;

    cabin::Frame& f = g_now.frame;
    const cabinways::Words words = WordsNow();
    // The tank is hit: a blow from the side, and the light goes red.
    if (!cabinmap::OwnLife(g_life))
        g_life = -1.0f;
    if (g_alarm.Step(g_life, now))
        Log("Cabin: the tank is hit (%d): %.0f %% of its life gone, %.0f %% left; the light beats red", g_alarm.hits, g_alarm.hard * 100.0f, g_life * 100.0f);
    const cabinways::Blow blow = cabinways::BlowAt(now - g_alarm.hitAt, g_alarm.hard, g_alarm.hits);
    // The tank's rock as the cannon fires: the cabin comes back and its front goes up, about his head; what is outside stays where it is.
    const Kick kick = KickAt(now - g_shotAt.load(std::memory_order_relaxed));
    // The tank's own movement: the cabin leans as the tank stands, and jolts, bumps and the brake move it about him. (Not in the full view, whose picture is level.)
    const float eased = std::clamp(f.flat, 0.0f, 1.0f), share = eased * eased * (3.0f - 2.0f * eased);
    if (g_shown.built && g_shown.rock.known && g_shown.id != g_swayId) {
        g_sway.Step(g_shown.rock, static_cast<float>(now - g_swayAt));
        g_swayId = g_shown.id, g_swayAt = now;
    }
    const Q4 lean = g_sway.known ? cabinways::Share(cabinways::LeanOf(g_sway.up), share) : Q4{};
    const Q4 still = Mul(Mul(cabinways::Roll(-blow.roll * words.shake), Rise(-kick.nose * words.shake)), cabinways::Back(lean));
    Pose eye[2];
    for (int e = 0; e < 2; ++e)
        eye[e] = At(g_now.cabinFromRoom, s.eye[e]);
    const V3 head{0.5f * (eye[0].p.x + eye[1].p.x), 0.5f * (eye[0].p.y + eye[1].p.y), 0.5f * (eye[0].p.z + eye[1].p.z)};
    const V3 rocked = g_sway.known ? g_sway.Now(g_shown.rock) : V3{0.0f, 0.0f, 0.0f};
    V3 sway{(rocked.x * share + blow.off.x) * words.shake, (rocked.y * share + blow.off.y) * words.shake, (rocked.z * share + blow.off.z + kick.back) * words.shake};
    {   // (No eye is rocked through the steel: a ball round his head, 10 cm or as much as he leaves there himself, goes along what it meets.)
        cabinspace::Hit hit;
        const float round = g_steel.Near(head, 0.10f, hit) ? hit.away - 0.002f : 0.10f;
        const V3 to = round > 0.01f ? g_steel.Slide(head, {head.x - sway.x, head.y - sway.y, head.z - sway.z}, round) : head;
        sway = {head.x - to.x, head.y - to.y, head.z - to.z};
        g_swayMost = std::max(g_swayMost, std::sqrt(sway.x * sway.x + sway.y * sway.y + sway.z * sway.z));
    }
    if (words.record)
        Record(now, sway);
    for (int e = 0; e < 2; ++e) {
        const V3 off = Turn(still, {eye[e].p.x - head.x - sway.x, eye[e].p.y - head.y - sway.y, eye[e].p.z - head.z - sway.z});
        f.eye[e].pose = {Mul(still, eye[e].q), {head.x + off.x, head.y + off.y, head.z + off.z}};
        f.eye[e].left = s.field[e][0], f.eye[e].right = s.field[e][1], f.eye[e].up = s.field[e][2], f.eye[e].down = s.field[e][3];
        cabin::Outside& o = f.outside[e];
        o.view = g_outside.view;
        o.u0 = e == 0 ? 0.0f : 0.5f, o.u1 = e == 0 ? 0.5f : 1.0f, o.v0 = 0.0f, o.v1 = 1.0f;
        o.turn = Mul(still, s.turn);
        o.left = s.field[e][0], o.right = s.field[e][1], o.up = s.field[e][2], o.down = s.field[e][3];
    }
    // (The monitor is bolted to the leaning cabin: its middle stays on the gun, and the horizon in it leans.)
    const V3 aim = Turn(still, {0.0f, std::sin(g_shown.gun), -std::cos(g_shown.gun)});
    f.lookUp = std::asin(std::clamp(aim.y, -1.0f, 1.0f)), f.lookRight = std::atan2(aim.x, -aim.z);
    f.flash = kick.light;
    f.hull = g_shown.hull;
    f.seconds = now - g_outAt;
    // The map's marks: every picture while they are cheap, else fifteen times a second.
    if (now >= g_marksAt) {
        const double from = Seconds();
        g_marksCount = std::clamp(cabinmap::Blips(g_shown.place, g_shown.ahead, g_marksWere, cabin::kMostBlips), 0, cabin::kMostBlips);
        const double took = Seconds() - from;
        g_marks.Add(took * 1000.0);
        g_marksAt = took > 0.0004 ? now + 1.0 / 15.0 : 0.0;
    }
    std::copy_n(g_marksWere, g_marksCount, f.blip);
    f.blips = g_marksCount;
    f.light = words.light, f.alarm = g_alarm.level, f.beat = g_alarm.beat;
    static cabinhands::Bones s_bones;
    cabinhands::Posed(g_rig, f.hand, f.head, s_bones, &g_fingers, static_cast<float>(now - g_fingersAt));
    g_fingersAt = now;

    ID3D11DeviceContext* ctx = nullptr;
    device->GetImmediateContext(&ctx);
    cabindraw::Target target;
    HRESULT made = device->CreateRenderTargetView(s.back, nullptr, &target.view);  // (held for this picture alone: a resize must find nothing on it)
    bool drawn = false;
    if (SUCCEEDED(made)) {
        const Drawing own;  // (none of the mod's hooks takes these calls for the game's)
        const int width = static_cast<int>(of.Width / 2), height = static_cast<int>(of.Height);
        target.eye[0] = {0, 0, width, height}, target.eye[1] = {width, 0, width, height};
        target.toLinear = Srgb(of.Format);
        ReadClocks(ctx);
        Clock* const clock = g_drawnOut % 8 == 0 ? FreeClock(device) : nullptr;
        if (clock)
            ctx->Begin(clock->whole), ctx->End(clock->from);
        ctx->CopyResource(g_outside.texture, s.back);
        drawn = cabindraw::Draw(ctx, f, s_bones, target);
        if (clock)
            ctx->End(clock->to), ctx->End(clock->whole), clock->waits = true;
        target.view->Release();
    }
    ctx->Release();
    if (!drawn) {
        char why[80];
        std::snprintf(why, sizeof(why), "its drawing refused the picture (0x%08lX)", static_cast<unsigned long>(FAILED(made) ? made : device->GetDeviceRemovedReason()));
        Broken(why, now);
        return false;
    }
    if (!g_drawnOut++)
        Log("Cabin: %s: the monitor shows the game's picture, %ux%u for each eye (format %u%s), %.0f by %.0f degrees of it", ShowName(g_now.show), of.Width / 2,
            of.Height, of.Format, Srgb(of.Format) ? ", sRGB" : "", 2.0f * kToDegrees * std::atan(f.shownRight), 2.0f * kToDegrees * std::atan(f.shownUp));
    g_drawn.store(true, std::memory_order_relaxed);
    g_processor.Add((Seconds() - now) * 1000.0);
    Second(now, s, w);
    Costs(now);
    return true;
}

}  // namespace cabinrun
