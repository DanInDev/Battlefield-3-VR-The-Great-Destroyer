#include "palmskinrun.h"

#include <windows.h>
#include <d3d11.h>

#include <cstdio>
#include <cstring>
#include <mutex>

#include "log.h"
#include "palmskin.h"

namespace {

using namespace palmskinread;

constexpr int kTries = 20;            // so many times at one buffer, then it's said and left
constexpr uint32_t kPause = 36;       // pictures between two of them
constexpr uint32_t kLongest = 720;    // ... a copy may take to come back
constexpr int kLines = 3;             // so often it's said of a hand that it was left (each time of another buffer)

struct One {  // one of palmskinread::kDraw's
    enum : uint8_t { kWaits, kNoted, kCopied, kBack, kDone, kLeft } state = kWaits;
    ID3D11Buffer* game = nullptr;     // the game's own, held from its draw till it's copied at that picture's end
    ID3D11Buffer* copy = nullptr;     // ... the mod's, for the processor to read
    ID3D11Buffer* from = nullptr;     // the one last tried, held till another is or it's done: so its address is never another's
    UINT stride = 0, offset = 0, bytes = 0;
    uint32_t first = 0, at = 0;       // the pictures of its first draw and of its last step
    bool drawn = false;
    int tries = 0;
};

std::mutex g_mutex;  // all below
One g_one[kDraws];
uint32_t g_picture = 0;
palmflat::Skin g_made[kSkins];
SkinPoint g_points[kSkins][palmflat::kPointsMost];
bool g_have[kSkins] = {}, g_looked[kSkins] = {};  // looked: at the copy that's there now, and it isn't what was measured
bool g_left[kSkins] = {}, g_late[kSkins] = {};    // said: left after so many tries; wanted for long and not there
int g_lines[kSkins] = {};
char g_why[kSkins][160] = {};                     // each hand's own

uint32_t NeedsOf(int draw) {
    uint32_t most = 0;
    for (const SkinTable& t : palmflat::kSkinTables)
        if (const uint32_t n = Needs(t, draw); n > most)
            most = n;
    return most;
}
bool Uses(int which, int draw) {  // (both hands are in each of its draws)
    return draw == kMarines ? which / 2 == 0 : draw == kBare ? which / 2 == 2 : which / 2 == 1;
}
template <class T>
void Let(T*& p) {
    if (p)
        p->Release();
    p = nullptr;
}

// The immediate context of the very device a buffer is of (not the window's: another program's may stand before that one).
struct Card {
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* now = nullptr;
    explicit Card(ID3D11Buffer* of) {
        of->GetDevice(&device);
        if (device)
            device->GetImmediateContext(&now);
    }
    ~Card() { Let(now), Let(device); }
    Card(const Card&) = delete;
    Card& operator=(const Card&) = delete;
};

// One try of a draw's came to nothing. why null: each of its hands has its own (g_why).
void Failed(int d, const char* why) {
    One& o = g_one[d];
    Let(o.game), Let(o.copy);
    o.at = g_picture;
    o.state = ++o.tries >= kTries ? One::kLeft : One::kWaits;
    for (int i = 0; i < kSkins; ++i) {
        if (!Uses(i, d) || g_have[i])
            continue;
        g_looked[i] = false;
        if (why)
            std::snprintf(g_why[i], sizeof(g_why[i]), "%s", why);
        if (o.state != One::kLeft || g_left[i])
            continue;
        g_left[i] = true;
        if (g_lines[i]++ < kLines)
            Log("Palm skin: %s: not read out of your own game, that hand is laid flat on nothing: %s (%d tries)", kName[i], g_why[i], o.tries);
    }
}

void StepNow() {
    ++g_picture;
    bool busy = false;
    for (int d = 0; d < kDraws; ++d) {
        One& o = g_one[d];
        if (o.state == One::kNoted) {
            // (Here, on the immediate context: whatever list the draw itself went into, the game's mesh is whole and stays so.)
            const Card card(o.game);
            const D3D11_BUFFER_DESC desc{o.bytes, D3D11_USAGE_STAGING, 0, D3D11_CPU_ACCESS_READ, 0, 0};
            const HRESULT hr = card.now ? card.device->CreateBuffer(&desc, nullptr, &o.copy) : E_FAIL;
            if (FAILED(hr) || !o.copy) {
                char why[96];
                std::snprintf(why, sizeof(why), "no buffer could be made for the copy (%08lX)", static_cast<unsigned long>(hr));
                Failed(d, why);
                continue;
            }
            const D3D11_BOX box{o.offset, 0, 0, o.offset + o.bytes, 1, 1};
            card.now->CopySubresourceRegion(o.copy, 0, 0, 0, 0, o.game, 0, &box);
            Let(o.game);
            o.state = One::kCopied, o.at = g_picture;
        } else if (o.state == One::kCopied && g_picture != o.at) {
            const Card card(o.copy);
            D3D11_MAPPED_SUBRESOURCE m{};
            const HRESULT hr = card.now ? card.now->Map(o.copy, 0, D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &m) : E_FAIL;
            if (SUCCEEDED(hr)) {
                card.now->Unmap(o.copy, 0);
                o.state = One::kBack;
            } else if (hr != DXGI_ERROR_WAS_STILL_DRAWING || g_picture - o.at > kLongest) {
                char why[96];
                std::snprintf(why, sizeof(why), hr == DXGI_ERROR_WAS_STILL_DRAWING ? "its copy never came back" : "its copy couldn't be read (%08lX)", static_cast<unsigned long>(hr));
                Failed(d, why);
                continue;
            }
        }
        busy = busy || o.state == One::kNoted || o.state == One::kCopied;
    }
    // One hand a picture.
    bool one = false;
    for (int i = 0; i < kSkins; ++i) {
        if (g_have[i] || g_looked[i])
            continue;
        bool back = true;
        for (int d = 0; d < kDraws; ++d)
            back = back && (!Uses(i, d) || g_one[d].state == One::kBack);
        if (!back)
            continue;
        busy = true;
        if (one)
            continue;
        one = true;
        LARGE_INTEGER from, to, every;
        QueryPerformanceCounter(&from);
        Bytes of[kDraws];
        HRESULT hr = S_OK;
        for (int d = 0; d < kDraws; ++d)
            if (Uses(i, d) && SUCCEEDED(hr)) {
                const Card card(g_one[d].copy);
                D3D11_MAPPED_SUBRESOURCE m{};
                hr = card.now ? card.now->Map(g_one[d].copy, 0, D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &m) : E_FAIL;
                if (SUCCEEDED(hr))
                    of[d] = {static_cast<const uint8_t*>(m.pData), g_one[d].bytes, g_one[d].stride};
            }
        const SkinTable& t = palmflat::kSkinTables[i];
        uint64_t sum = 0;
        const Got got = SUCCEEDED(hr) ? Make(t, i % 2 == 1, of, g_points[i], &sum) : Got::kNoBytes;
        for (int d = 0; d < kDraws; ++d)
            if (of[d].at) {
                const Card card(g_one[d].copy);
                card.now->Unmap(g_one[d].copy, 0);
            }
        QueryPerformanceCounter(&to), QueryPerformanceFrequency(&every);
        if (got != Got::kAsMeasured) {
            if (got == Got::kChanged)
                std::snprintf(g_why[i], sizeof(g_why[i]), "its mesh isn't the one the points were measured on (%016llx, not %016llx)", static_cast<unsigned long long>(sum), static_cast<unsigned long long>(t.sum));
            else
                std::snprintf(g_why[i], sizeof(g_why[i]), "its copy couldn't be read (%08lX)", static_cast<unsigned long>(hr));
            g_looked[i] = true;
            continue;
        }
        palmflat::Skin& s = g_made[i];
        s.points = g_points[i], s.count = t.count;
        std::memcpy(s.down, t.down, sizeof(s.down)), std::memcpy(s.centre, t.centre, sizeof(s.centre));
        g_have[i] = true;
        palmskinrun::g_skin[i].store(&s, std::memory_order_release);
        palmskinrun::g_last[i % 2].store(&s, std::memory_order_release);
        uint32_t first = g_picture;
        for (int d = 0; d < kDraws; ++d)
            first = Uses(i, d) && g_one[d].first < first ? g_one[d].first : first;
        char asked[96] = {};
        if (const uint32_t n = palmskinrun::g_asked[i].load(std::memory_order_relaxed))
            std::snprintf(asked, sizeof(asked), ", wanted %u times before that", n);
        Log("Palm skin: %s: %d points out of your own game, as measured (%u pictures after its first draw, %.0f us%s)", kName[i], t.count, g_picture - first,
            static_cast<double>(to.QuadPart - from.QuadPart) * 1e6 / static_cast<double>(every.QuadPart), asked);
    }
    // (A copy is let go of when both hands were looked for in it: one that isn't as measured keeps the other from nothing.)
    for (int i = 0; i < kSkins; i += 2)
        if ((g_looked[i] || g_looked[i + 1]) && (g_have[i] || g_looked[i]) && (g_have[i + 1] || g_looked[i + 1]))
            for (int d = 0; d < kDraws; ++d)
                if (Uses(i, d))
                    Failed(d, nullptr);
    for (int d = 0; d < kDraws; ++d) {  // (both its hands there: done with that draw for good)
        bool all = true;
        for (int i = 0; i < kSkins; ++i)
            all = all && (!Uses(i, d) || g_have[i]);
        if (all && g_one[d].state != One::kDone) {
            Let(g_one[d].game), Let(g_one[d].copy), Let(g_one[d].from);
            g_one[d].state = One::kDone;
            palmskinrun::g_wants.fetch_and(~(1u << d), std::memory_order_relaxed);
        }
    }
    for (int i = 0; i < kSkins; ++i) {  // (wanted for some seconds, and nothing else would say why it isn't there)
        const uint32_t n = palmskinrun::g_asked[i].load(std::memory_order_relaxed);
        if (g_have[i] || g_left[i] || g_late[i] || n < palmskinrun::kLong)
            continue;
        g_late[i] = true;
        bool drawn = true;
        for (int d = 0; d < kDraws; ++d)
            drawn = drawn && (!Uses(i, d) || g_one[d].drawn);
        Log("Palm skin: %s: wanted %u times and not there yet, that hand is laid flat on nothing till it is: %s", kName[i], n,
            !drawn ? "your game hasn't drawn it in this run (the pilot's own hands have none)" : g_why[i][0] ? g_why[i] : "its copy isn't back");
    }
    for (const One& o : g_one)  // (a try that failed: its pause is counted in pictures too)
        busy = busy || (o.state == One::kWaits && o.tries > 0) || o.state == One::kBack;
    palmskinrun::g_busy.store(busy, std::memory_order_release);
}

}  // namespace

namespace palmskinrun {

void Note(ID3D11DeviceContext* ctx, int draw) {
    std::unique_lock lock(g_mutex, std::try_to_lock);
    if (!lock)
        return;  // (another draw of the same picture, or the next)
    One& o = g_one[draw];
    if (o.state != One::kWaits && o.state != One::kLeft)
        return;
    if (!o.drawn)
        o.drawn = true, o.first = g_picture;
    if (draw == kMarines)
        g_marines.store(true, std::memory_order_release);
    if (o.state == One::kWaits && o.tries > 0 && g_picture - o.at < kPause)
        return;
    ID3D11Buffer* game = nullptr;
    UINT stride = 0, offset = 0;
    ctx->IAGetVertexBuffers(0, 1, &game, &stride, &offset);
    if (o.state == One::kLeft) {
        if (!game || (game == o.from && stride == o.stride && offset == o.offset)) {
            Let(game);
            return;
        }
        o.tries = 0;  // (another level's: tried afresh, and said again if it comes to nothing)
        for (int i = 0; i < kSkins; ++i)
            g_left[i] = g_left[i] && !Uses(i, draw);
    }
    Let(o.from);
    o.from = game, o.stride = stride, o.offset = offset;
    if (game)
        game->AddRef();
    g_busy.store(true, std::memory_order_release);
    if (!game) {
        Failed(draw, "no vertices of its own were bound at its draw");
        return;
    }
    D3D11_BUFFER_DESC desc{};
    game->GetDesc(&desc);
    const UINT bytes = NeedsOf(draw) * kStride;
    char why[128];
    if (stride != kStride)
        std::snprintf(why, sizeof(why), "its vertices are %u bytes each, not %u", stride, kStride);
    else if (offset > desc.ByteWidth || desc.ByteWidth - offset < bytes)
        std::snprintf(why, sizeof(why), "its buffer is too short (%u bytes from %u, %u needed)", desc.ByteWidth, offset, bytes);
    else {
        o.game = game, o.bytes = bytes;
        o.state = One::kNoted, o.at = g_picture;
        return;
    }
    Let(game);
    Failed(draw, why);
}

void Step() {
    std::lock_guard lock(g_mutex);
    StepNow();
}

void Reset() {
    std::lock_guard lock(g_mutex);
    for (One& o : g_one) {
        Let(o.game), Let(o.copy), Let(o.from);
        o = One{};
    }
    for (int i = 0; i < kSkins; ++i)
        g_have[i] = g_looked[i] = g_left[i] = g_late[i] = false, g_lines[i] = 0, g_why[i][0] = 0, g_skin[i].store(nullptr), g_asked[i].store(0);
    for (auto& last : g_last)
        last.store(nullptr);
    g_marines.store(false);
    g_picture = 0;
    g_wants.store((1u << kDraws) - 1u), g_busy.store(false);
}

}  // namespace palmskinrun
