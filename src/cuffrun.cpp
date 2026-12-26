// The open handcuff in the game: the piece read, its movement stepped, its draws, its clinks, its log (cuffrun.h).
#include "cuffrun.h"

#include <windows.h>
#include <d3d11.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <exception>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "barehold.h"
#include "barestate.h"
#include "cuffcut.h"
#include "cuffdir.h"
#include "cuffdraw.h"
#include "cuffgun.h"
#include "cuffpart.h"
#include "cuffseen.h"
#include "cuffswing.h"
#include "cuffwords.h"
#include "gearsounds.h"
#include "gunshape.h"
#include "log.h"
#include "skin.h"
#include "sounds.h"

namespace cuffrun {
namespace {

std::atomic<int> g_word{cuffpart::kDefault};
std::atomic<int> g_loud{cuffwords::kLoud};
std::atomic<bool> g_log{false}, g_scenes{true};
std::atomic<ULONGLONG> g_seenAt{0};  // the bare arms last drawn by the mod

// ---- The piece ----
// Once a start, on a thread of its own, when the bare arms are first drawn: read from its file, else cut from the player's own copy of the game (cuffcut.h) and kept for
// the next start; its steel's shader compiled on that thread too. Then, at the next draw that wants it, given to the graphics card, once, under g_makeMutex: the game
// records its draws on several threads. No room for any of it (32 bits), or no thread: no cuff and one line, never the game gone.
enum State : int { kNotRead, kReading, kMissing, kRead, kReady, kRefused };
std::atomic<int> g_state{kNotRead};
cuffpart::Piece g_piece;     // written by the reading thread before kRead, let go of by the drawing one
ID3DBlob* g_steel = nullptr;  // alike
std::string g_said;          // its file (kRead on)
std::mutex g_makeMutex;      // the piece handed to the graphics card (Ready)
cuffdraw::Made g_made;       // whole before kReady, never written after

std::wstring SoundsFolder() {
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&SoundsFolder), &self);
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(self, path, MAX_PATH);
    std::wstring w = path;
    w.resize(w.find_last_of(L'\\') + 1);
    return w + L"sounds";
}
struct Cutting {
    std::wstring game;
    cuffpart::Piece piece;
    std::string no;
};
void CutPiece(void* it) {
    Cutting& c = *static_cast<Cutting*>(it);
    c.no = cuffcut::Cut(c.game, c.piece);
}
// work(it), a fault inside it ending it and nothing else (soundmake.cpp's way with the game's files).
bool Guarded(void (*work)(void*), void* it, DWORD& code) {
    __try {
        work(it);
        return true;
    } __except (code = GetExceptionCode(), EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
void MakePiece() {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    const std::wstring sounds = SoundsFolder();
    cuffpart::Piece piece;
    std::string said;
    char made[320] = {};
    bool there = cuffdir::Load(sounds, piece, said);
    if (!there) {
        const ULONGLONG began = GetTickCount64();
        wchar_t exe[MAX_PATH] = {};
        GetModuleFileNameW(nullptr, exe, MAX_PATH);
        Cutting c;
        c.game = exe;
        c.game.resize(c.game.find_last_of(L'\\') == std::wstring::npos ? 0 : c.game.find_last_of(L'\\'));
        DWORD code = 0;
        if (!Guarded(&CutPiece, &c, code))
            c.no = "reading the game's files failed (0x" + [&] { char h[12]; std::snprintf(h, sizeof(h), "%08lX", code); return std::string(h); }() + ")";
        there = c.no.empty();
        if (there) {
            piece = std::move(c.piece);
            const DWORD e = cuffdir::Keep(sounds, piece);
            std::snprintf(made, sizeof(made), "Cuff: the open handcuff's piece made here from your game's own files in %llu ms%s%s", GetTickCount64() - began,
                          e ? ", not kept for the next start: " : "", e ? soundsdir::ErrorWords(e).c_str() : "");
            said = "made in this start";
        } else {
            said += "; from the game's files: " + c.no;
        }
    }
    std::string why;
    const bool steel = !there || SUCCEEDED(cuffdraw::Compile(&g_steel, why));
    if (there)
        g_piece = std::move(piece), g_said = said;
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL);  // (the log's lock is never held by a thread kept waiting)
    if (made[0])
        Log("%s", made);
    if (!steel)
        Log("Cuff: its steel's shader couldn't be compiled: %s", why.c_str());
    if (!there)
        Log("Cuff: no open handcuff on his wrist, all else as before, tried again at the next start: %s", said.c_str());
    g_state.store(there ? kRead : kMissing, std::memory_order_release);
}
void NoRoom(const char* what, const char* why) {
    g_state.store(kMissing, std::memory_order_release);
    Log("Cuff: no open handcuff on his wrist, all else as before, tried again at the next start: %s: %s", what, why);
}
void ReadPiece() {
    try {
        MakePiece();
    } catch (const std::exception& e) {
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL);
        NoRoom("no room for its piece", e.what());
    }
}
void WantPiece() {
    int state = kNotRead;
    if (!g_state.compare_exchange_strong(state, kReading))
        return;
    try {
        std::thread(ReadPiece).detach();
    } catch (const std::exception& e) {
        NoRoom("no thread to read its piece on", e.what());
    }
}
// Any of the threads the game records its draws on: the first there makes it, the others wait those few milliseconds, once.
bool Ready(ID3D11DeviceContext* ctx) {
    const int state = g_state.load(std::memory_order_acquire);
    if (state == kReady)
        return true;
    if (state != kRead) {
        WantPiece();
        return false;
    }
    std::lock_guard lock(g_makeMutex);
    if (const int now = g_state.load(std::memory_order_acquire); now != kRead)
        return now == kReady;
    ID3D11Device* device = nullptr;
    ctx->GetDevice(&device);
    std::string why;
    HRESULT hr = E_OUTOFMEMORY;
    try {
        hr = cuffdraw::Make(device, g_piece, g_steel, g_made, why);
    } catch (const std::exception& e) {
        why = e.what();
    }
    if (device)
        device->Release();
    if (g_steel)
        g_steel->Release(), g_steel = nullptr;
    g_piece = {};
    if (FAILED(hr))
        Log("Cuff: no open handcuff on his wrist: %s (0x%08lX)", why.c_str(), static_cast<unsigned long>(hr));
    else if (hr != S_OK)
        Log("Cuff: %s: the open handcuff hangs only while the game draws its own closed ring", why.c_str());
    g_state.store(FAILED(hr) ? kRefused : kReady, std::memory_order_release);
    return SUCCEEDED(hr);
}

// ---- The movement ----
// hands::Update's thread alone:
cuffswing::Swing g_swing;
float g_forearm[12] = {};   // the last arm it hung from, in the room (the game's own: in the world's directions, cuffseen.h)
bool g_haveForearm = false, g_onGames = false;  // ... and whether that was the game's own
cuffseen::Steady g_steady;
uint32_t g_steppedFrame = 0;  // the picture the game's own arm was last read from
LARGE_INTEGER g_steppedAt{};
cuffwords::Clinks g_clinks;
struct Told {
    int steps = 0, held = 0, asleep = 0, clinks = 0, carried = 0, afresh = 0;
    float stretch = 0.0f, deep = 0.0f, hand = 0.0f;
    std::vector<float> us;
} g_told;
ULONGLONG g_toldAt = 0;

std::mutex g_mutex;  // of these:
struct Pose {
    cuffswing::Drawn drawn;
    bool games = false;  // on the game's own arm (never drawn on the mod's, nor the other way round: another arm's hangs another way)
} g_now, g_picture;                 // the latest pose, and the one this picture is drawn with
uint32_t g_pictureFrame = 0;
cuffseen::Whose g_whose;
struct Seen {                       // the arms as last drawn, by their own bones
    float hand[12] = {}, other[12] = {};  // the right palm's from its wrist's, the left palm's from the right wrist's
    bool haveHand = false, haveOther = false;
    bool games = false;             // the right arm as the game sends it: its wrist then, in the first of that picture's draws
    uint32_t frame = 0;
    float wrist[12] = {};
} g_seen;

double Seconds(LONGLONG ticks) {
    static LARGE_INTEGER s_frequency{};
    if (!s_frequency.QuadPart)
        QueryPerformanceFrequency(&s_frequency);
    return static_cast<double>(ticks) / static_cast<double>(s_frequency.QuadPart);
}

// The gun close to the cuff, as flat pieces (cuffgun.h).
int GunNear(const float* gun, bool pistol, cuffswing::Plane* planes) {
    if (pistol)
        return cuffgun::Planes(
            g_swing, g_forearm, gun, [](const float* p, float& d) { return cuffgun::Pistol(p, d); }, [](const float* p, float& d, float* n) { return cuffgun::Pistol(p, d, n); }, planes);
    return cuffgun::Planes(
        g_swing, g_forearm, gun, [](const float* p, float& d) { return gunshape::Distance(p, d); }, [](const float* p, float& d, float* n) { return gunshape::Distance(p, d, n); }, planes);
}

void Tell(ULONGLONG now) {
    if (now - g_toldAt < 5000)
        return;
    if (g_toldAt && !g_told.us.empty()) {
        std::sort(g_told.us.begin(), g_told.us.end());
        const size_t n = g_told.us.size();
        Log("Cuff: %zu pictures: %.0f us each as a rule, 95 in 100 under %.0f; its chain off its length by %.2f%% at most before it's drawn (drawn never), deepest %.1f mm, "
            "held near the last clear pose %d, asleep %d, carried whole %d, hung afresh %d, clinks %d",
            n, g_told.us[n / 2], g_told.us[n * 95 / 100], g_told.stretch * 100.0f, g_told.deep * 1000.0f, g_told.held, g_told.asleep, g_told.carried, g_told.afresh, g_told.clinks);
    }
    g_told = Told{};
    g_toldAt = now;
}

// ---- The draws ----
struct Noted {
    uint32_t count = 0, frame = 0;
    bool ring = false, wrist = false, games = false;
    float at[12] = {}, eye[3] = {};
};
thread_local Noted t_noted;
std::atomic<ULONGLONG> g_drawnAt{0};
std::atomic<int> g_saidHost{-1};
std::atomic<bool> g_saidLayout{false};

// The arms' own bones as they're drawn (under g_mutex): how the hand is bent on its wrist, where the other one is by it, whose arm it is.
void SeeArms(const float* bones, bool games, uint32_t frame) {
    const float *wrist = bones + 20 * 12, *palm = bones + barehold::kBarePalm[1] * 12, *other = bones + barehold::kBarePalm[0] * 12;
    float back[12];
    cuffpart::Inverse(wrist, back);
    if (cuffpart::Rigid(palm)) {
        cuffpart::Compose(back, palm, g_seen.hand);
        g_seen.haveHand = true;
    }
    g_seen.haveOther = cuffpart::Rigid(other);
    if (g_seen.haveOther)
        cuffpart::Compose(back, other, g_seen.other);
    if (games && (!g_seen.games || g_seen.frame != frame))
        std::memcpy(g_seen.wrist, wrist, sizeof(g_seen.wrist));
    g_seen.games = games, g_seen.frame = frame;
}
// Nothing of it hangs any more: what comes next is hung afresh, never a pose from before it (a scene's end, a load, the word off and on).
void LetGo() {
    if (!g_haveForearm)
        return;
    g_haveForearm = false;
    std::memset(g_forearm, 0, sizeof(g_forearm));
    g_swing.Forget();
    std::lock_guard lock(g_mutex);
    g_now.drawn.shown = false;
}

}  // namespace

void ReadWords(char* text) {
    const cuffwords::Words w = cuffwords::TakeLines(text);
    const int was = g_word.exchange(w.cuff, std::memory_order_relaxed);
    g_loud.store(w.loud, std::memory_order_relaxed);
    g_log.store(w.log, std::memory_order_relaxed);
    if (g_scenes.exchange(w.scenes, std::memory_order_relaxed) != w.scenes)
        Log("Cuff: %s (weapon.txt cuffscene %d)", w.scenes ? "in the game's own scenes too, on his arm as the game has it" : "not in the game's own scenes", w.scenes ? 1 : 0);
    if (was != w.cuff)
        Log("Cuff: %s (weapon.txt cuff %d)", w.cuff == 0 ? "off, his wrist as the game has it" : w.cuff == 1 ? "on, the open handcuff on its chain from his right wrist in the levels with bare arms"
                                                                                                             : "on only while the game draws the closed ring itself", w.cuff);
}

void Step(const skin::HandTargets* t, const float* headPose, float gap, const float* gun, bool pistol) {
    if (GetTickCount64() - g_seenAt.load(std::memory_order_relaxed) > 250 || g_word.load(std::memory_order_relaxed) <= 0) {
        LetGo();  // (every other level: this alone, nothing to let go of)
        return;
    }
    if (g_state.load(std::memory_order_relaxed) != kReady)
        return;
    LARGE_INTEGER begin;
    QueryPerformanceCounter(&begin);
    Seen seen;
    {
        std::lock_guard lock(g_mutex);
        seen = g_seen;
    }
    if (seen.games != g_onGames) {  // (from the player's hand to a scene's arm, or back: another arm, another space)
        LetGo();
        g_steady.Forget();
        g_onGames = seen.games;
    }
    float at[12];
    if (seen.games) {
        if (g_haveForearm && seen.frame == g_steppedFrame)
            return;  // (no picture of it since)
        std::memcpy(at, seen.wrist, sizeof(at));
        g_steady.Take(at);
        g_steppedFrame = seen.frame;
    } else if (!t || !headPose) {
        return;
    } else if (t->bareArm[1]) {
        cuffpart::Compose(headPose, t->bareForearm[1][2], at);
    } else if (t->right && seen.haveHand) {  // (its arm not solved: whole with its hand, as it's drawn then)
        float back[12], arm[12];
        cuffpart::Inverse(seen.hand, back);
        cuffpart::Compose(t->rightPose, back, arm);
        cuffpart::Compose(headPose, arm, at);
    } else {
        std::memcpy(at, g_forearm, sizeof(at));
    }
    if (cuffpart::Rigid(at)) {
        std::memcpy(g_forearm, at, sizeof(g_forearm));
        g_haveForearm = true;
    }
    if (!g_haveForearm)
        return;
    // (Not stepped for a while: that long, whatever the last frame took.)
    const double since = g_steppedAt.QuadPart ? Seconds(begin.QuadPart - g_steppedAt.QuadPart) : 0.0;
    const float dt = since > 0.1 || seen.games ? static_cast<float>(since) : gap;
    g_steppedAt = begin;
    g_swing.SetHand(seen.haveHand ? seen.hand : nullptr);
    g_swing.SetOther(seen.haveOther ? seen.other : nullptr);
    cuffswing::Plane planes[cuffswing::kPlanes];
    float gunRoom[12];
    if (gun && headPose && !seen.games)
        cuffpart::Compose(headPose, gun, gunRoom);
    else
        gun = nullptr;
    const int near_ = GunNear(gun ? gunRoom : nullptr, pistol, planes);
    cuffswing::Drawn drawn;
    g_swing.Run(g_forearm, dt, planes, near_, drawn);
    {
        std::lock_guard lock(g_mutex);
        g_now.drawn = drawn, g_now.games = seen.games;
    }
    const cuffswing::Told& told = g_swing.told;
    const ULONGLONG now = GetTickCount64();
    if (told.afresh)
        Log("Cuff: its movement came to no number: hung straight down again");
    if (const int loud = g_loud.load(std::memory_order_relaxed); g_clinks.Hears(told.clink, told.carried, now) && cuffwords::MayClink(gearsounds::NotInPlay(), loud)) {
        float gain = 0.0f, pitch = 1.0f;
        const char* clip = g_clinks.Take(told.clink, now, gain, pitch);
        sounds::PlayAt(clip, 0.0f, gain * static_cast<float>(loud) * 0.01f, pitch, true);  // (soft: no sound of the hands' own, the gear's rustles go on)
        ++g_told.clinks;
    }
    if (g_log.load(std::memory_order_relaxed)) {
        LARGE_INTEGER end;
        QueryPerformanceCounter(&end);
        g_told.us.push_back(static_cast<float>(Seconds(end.QuadPart - begin.QuadPart) * 1e6));
        g_told.stretch = std::max(g_told.stretch, told.stretch), g_told.deep = std::max(g_told.deep, told.deep);
        g_told.held += told.held, g_told.asleep += told.asleep, g_told.carried += told.carried, g_told.afresh += told.afresh;
        Tell(now);
    }
}

void Note(uint32_t count, bool ring, const float* bones, const float* sent, const float* gameWrist, uint32_t frame, bool games) {
    if (g_word.load(std::memory_order_relaxed) <= 0 || (games && !g_scenes.load(std::memory_order_relaxed)))
        return;
    Noted& n = t_noted;
    n = {};
    std::lock_guard lock(g_mutex);
    if (!g_whose.Takes(games, frame))
        return;
    const ULONGLONG now = GetTickCount64();
    if (now - g_seenAt.exchange(now, std::memory_order_relaxed) > 250)
        g_now.drawn.shown = false;  // (after a scene, a load: never the pose from before it, not in the first picture either)
    n.count = count, n.frame = frame, n.ring = ring, n.games = games;
    if (ring) {
        if (games) {  // (its first bone is the arms' wrist's own)
            n.wrist = cuffpart::Rigid(bones);
            std::memcpy(n.at, bones, sizeof(n.at));
        } else {
            n.wrist = gameWrist && cuffpart::RingWrist(bones, sent, gameWrist, n.at);
        }
        cuffpart::RingEye(bones, n.eye);
        return;
    }
    const float* wrist = bones + 20 * 12;
    n.wrist = cuffpart::Rigid(wrist);
    if (!n.wrist)
        return;
    std::memcpy(n.at, wrist, sizeof(n.at));
    SeeArms(bones, games, frame);
}

bool NoteGames(uint32_t count, uint32_t start, const float* bones, uint32_t frame) {
    if (barestate::PartOf(count, start, 0) == barestate::kPartOther && count == cuffpart::kIndices) {  // (the game's own chain and cuffs)
        std::lock_guard lock(g_mutex);
        g_whose.chain = frame;
        return false;
    }
    const barestate::Kind kind = barestate::KindOf(count, start, 0);
    if (kind != barestate::kArms && kind != barestate::kCuff)
        return false;
    Note(count, kind == barestate::kCuff, bones, bones, nullptr, frame, true);
    return t_noted.count != 0;
}

void Draw(ID3D11DeviceContext* ctx, uint32_t count, bool gameHasRing, const uint8_t* block, size_t bytes, size_t paletteBones, uint32_t frame, const DrawFn& draw) {
    const Noted n = t_noted;
    t_noted.count = 0;
    if (!n.count || n.count != count || n.frame != frame)
        return;
    cuffpart::Asked asked;
    asked.word = g_word.load(std::memory_order_relaxed);
    asked.host = n.ring ? cuffpart::Host::kRing : gameHasRing ? cuffpart::Host::kArms : cuffpart::Host::kArmsOnly;
    asked.own = asked.moved = asked.loaded = true;  // (the player's own by skin.cpp's test, the arm the mod's or a scene's, or there's no note)
    asked.wrist = n.wrist;
    const uint32_t shown = cuffpart::Shows(asked);
    if (!shown || !Ready(ctx))
        return;
    float bones[cuffpart::kBones][12];
    {
        std::lock_guard lock(g_mutex);
        if (g_pictureFrame != frame || !g_picture.drawn.shown) {  // (one pose for a whole picture: both eyes, every pass)
            g_pictureFrame = frame;
            g_picture = g_now;
        }
        if (!g_picture.drawn.shown || g_picture.games != n.games)
            return;
        cuffpart::Palette(n.at, g_picture.drawn.piece, n.ring ? n.eye : nullptr, bones[0]);
    }
    if (!cuffdraw::Draw(ctx, g_made, shown, bones, block, bytes, paletteBones, draw)) {
        if (!g_saidLayout.exchange(true))
            Log("Cuff: not drawn after %u indices of the bare arms' in a pass: %s", count,
                shown > cuffpart::kIndices && !g_made.Steel() ? "its own steel couldn't be made, and the game draws no ring there" : "their vertices aren't laid out as it knows them there, or the draw was refused");
        return;
    }
    const ULONGLONG now = GetTickCount64(), last = g_drawnAt.exchange(now, std::memory_order_relaxed);
    const int host = static_cast<int>(asked.host) + (n.games ? 8 : 0);
    if (g_saidHost.exchange(host, std::memory_order_relaxed) != host || now - last > 5000)
        Log("Cuff: the open handcuff hangs from his right wrist now, on %s (%s): %s", n.ring ? "the game's own closed ring" : "a closed ring of the mod's (the game draws none here)", g_said.c_str(),
            n.games ? "his arm as the game has it, a scene's (weapon.txt cuffscene 0: none there)" : "from the first picture of play with bare arms, till they end");
}

}  // namespace cuffrun
