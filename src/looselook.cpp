// Things lying in the world as they're drawn (looselook.h; the rules: looserules.h; what was found and how: docs/research/loose-look.md).
#include "looselook.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <mutex>
#include <tuple>
#include <vector>

#include "ground.h"
#include "log.h"
#include "skin.h"

namespace looselook {
namespace {

namespace rules = looserules;
static_assert(rules::kBit == hostrules::kLooseBit);

// ---------------------------------------------------------------- the words
std::atomic<bool> g_own{rules::Words{}.own}, g_depth{rules::Words{}.depth}, g_walls{rules::Words{}.walls};
std::atomic<unsigned> g_ref{rules::Words{}.ref};
std::mutex g_wordsMutex;
rules::Words g_words;
bool g_testDue = false;  // (under g_wordsMutex)

// ---------------------------------------------------------------- the things lying now
struct Lying {
    int id = 0;
    uint32_t key = 0;
    float bone[12] = {};
};
std::mutex g_mutex;  // the list and whose each is; never held while gunhost's or skin.cpp's lock is waited for
rules::Owners g_owners;
Lying g_lying[loose::kMost];
int g_lyingCount = 0;
int g_origin[3] = {};
std::atomic<bool> g_any{false};
thread_local bool t_inWorld = false;

const char* NameOf(uint32_t key, char* text, size_t size) {
    const char* what = "a magazine";
    switch (rules::FamilyOf(key)) {
    case rules::kM320Case: what = "the grenade launcher's case"; break;
    case rules::kSmawCase: what = "the SMAW's case"; break;
    case rules::kShell: what = "a shotgun's shell"; break;
    default: break;
    }
    if (const uint32_t gun = rules::GunOf(key))
        std::snprintf(text, size, "%s of gun %u%s", what, gun, rules::ExtendedOf(key) ? " (its extended one)" : "");
    else
        std::snprintf(text, size, "%s%s", what, rules::FamilyOf(key) == rules::kRifleMag ? " of the M416" : "");
    return text;
}

void Forget(const uint32_t* keys, int n) {
    for (int i = 0; i < n; ++i)
        gunhost::Forget(keys[i]);
}

rules::Stencil StencilOf(ID3D11DepthStencilState* state) {
    rules::Stencil s;
    if (!state)
        return s;  // (the default state: no stencil)
    D3D11_DEPTH_STENCIL_DESC d{};
    state->GetDesc(&d);
    s.on = d.StencilEnable != FALSE;
    s.readMask = d.StencilReadMask, s.writeMask = d.StencilWriteMask;
    s.func = static_cast<int>(d.FrontFace.StencilFunc), s.pass = static_cast<int>(d.FrontFace.StencilPassOp);
    s.depthFail = static_cast<int>(d.FrontFace.StencilDepthFailOp);
    return s;
}

// ---------------------------------------------------------------- the survey
std::atomic<bool> g_surveying{false};
std::mutex g_surveyMutex;
int g_surveyFrames = 0, g_surveyAsked = 0;
// targets, samples, depth's width; stencil on, its number, func, pass; depth on, func, write; instanced
using SurveyKey = std::tuple<int, int, int, bool, unsigned, int, int, bool, int, bool, bool>;
std::map<SurveyKey, uint32_t> g_survey;

// ---------------------------------------------------------------- the walls and the test
rules::Walls g_wallsKnown;  // (the render thread's)
struct WallAsk {
    int id = 0;
    uint32_t serial = 0;
};
WallAsk g_wallAsks[rules::Walls::kMost];
constexpr uint32_t kRayFlags = 0xB5;  // the detail meshes; not water, bodies, characters nor triggers (ground.cpp)
struct Test {
    int id = 0;
    ULONGLONG saidAt = 0;
    uint32_t serial = 0;
    float ahead = 0.0f;  // along the look: the picture's own distance
};
Test g_test;

// What the picture itself has of the test's magazine: once a second the samples each of its draws of one frame put there, counted by the card (occlusion
// queries, nothing read back but the counts). Its first draws in each eye go into an empty depth buffer; the game's last pass of the first person's goes
// against the whole world's depth (another buffer, after the lighting: docs/research/loose-look.md), so what's left there is what's seen of it.
struct Count {
    static constexpr int kMost = 24;
    ID3D11Query* query[kMost] = {};
    const void* depth[kMost] = {};  // the depth buffer's view it went into (told apart, never read)
    int ref[kMost] = {};            // the number it went with in the stencil
    int n = 0;
    uint32_t frame = 0;             // the one counted (have)
    bool want = false, have = false;
};
std::mutex g_countMutex;
Count g_count;
std::atomic<int> g_countId{0};  // the loose thing counted (0: none, nothing asked of the draws)

void ForgetCount(bool want) {
    std::lock_guard lock(g_countMutex);
    for (ID3D11Query*& q : g_count.query)
        if (q)
            q->Release(), q = nullptr;
    g_count = Count{};
    g_count.want = want;
}
// Round one draw of it: the place of its count, or -1 (not the frame counted, no room).
int CountFrom(ID3D11DeviceContext* ctx, uint32_t frame) {
    std::lock_guard lock(g_countMutex);
    if (g_count.want)
        g_count.want = false, g_count.have = true, g_count.frame = frame;
    if (!g_count.have || g_count.frame != frame || g_count.n >= Count::kMost)
        return -1;
    ID3D11Device* device = nullptr;
    ctx->GetDevice(&device);
    const D3D11_QUERY_DESC d{D3D11_QUERY_OCCLUSION, 0};
    ID3D11Query* q = nullptr;
    const bool made = device && SUCCEEDED(device->CreateQuery(&d, &q)) && q;
    if (device)
        device->Release();
    if (!made)
        return -1;
    ID3D11DepthStencilView* view = nullptr;
    ctx->OMGetRenderTargets(0, nullptr, &view);
    ID3D11DepthStencilState* state = nullptr;
    UINT ref = 0;
    ctx->OMGetDepthStencilState(&state, &ref);
    const int at = g_count.n++;
    g_count.query[at] = q, g_count.depth[at] = view, g_count.ref[at] = static_cast<int>(ref);
    if (view)
        view->Release();
    if (state)
        state->Release();
    ctx->Begin(q);
    return at;
}
void CountTo(ID3D11DeviceContext* ctx, int at, int ref = -1) {
    std::lock_guard lock(g_countMutex);
    if (at < 0 || at >= g_count.n || !g_count.query[at])
        return;
    ctx->End(g_count.query[at]);
    if (ref >= 0)
        g_count.ref[at] = ref;
}
// The counts, once the card has them all (the render thread's own context): false: not yet. drawn: the most any draw put there; left: the most of the last
// pass's, -1 with none such; ref: the first one's number.
bool Counted(int& draws, unsigned long long& drawn, long long& left, int& ref) {
    std::lock_guard lock(g_countMutex);
    draws = g_count.n, drawn = 0, left = -1, ref = g_count.ref[0];
    if (!g_count.have || !g_count.n)
        return !g_count.want;
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    g_count.query[0]->GetDevice(&device);
    if (device)
        device->GetImmediateContext(&ctx), device->Release();
    bool all = ctx != nullptr;
    for (int i = 0; all && i < g_count.n; ++i) {
        UINT64 samples = 0;
        all = ctx->GetData(g_count.query[i], &samples, sizeof(samples), D3D11_ASYNC_GETDATA_DONOTFLUSH) == S_OK;
        drawn = std::max<unsigned long long>(drawn, samples);
        if (g_count.depth[i] != g_count.depth[0])
            left = std::max<long long>(left, static_cast<long long>(samples));
    }
    if (ctx)
        ctx->Release();
    return all;
}

void TellTest(const loose::Result& r, const loose::Frame& f) {
    if (!g_test.id)
        return;
    const ULONGLONG now = GetTickCount64();
    if (g_test.serial) {
        ground::SweepHit hit;
        const int back = ground::SweepBack(g_test.serial, hit);
        int draws = 0, ref = -1;
        unsigned long long drawn = 0;
        long long left = -1;
        const bool counted = Counted(draws, drawn, left, ref);
        if ((back == 0 || !counted) && now - g_test.saidAt < 400)
            return;
        const double ahead = g_test.ahead, before = back > 0 && hit.hit && hit.along < 0.97f ? hit.along * ahead : 0.0;
        // What's said of it is what the card counted; without that (no last pass of the first person's), what the number it went with does.
        const bool there = counted && draws > 0, known = there && left >= 0;
        const bool hidden = known ? left == 0 : ref != static_cast<int>(rules::kFirstPerson);
        char wall[200], picture[240];
        if (back <= 0)
            std::snprintf(wall, sizeof(wall), "what stands before it isn't known (no answer from the game's ray)");
        else if (before > 0.0)
            std::snprintf(wall, sizeof(wall), "the first thing of the world's on the way to it stands %.2f m ahead, its depth %.6f: %s", before, rules::DepthOf(before),
                          !there ? "not drawn" : hidden ? "hidden behind it" : "seen through it, or past it");
        else
            std::snprintf(wall, sizeof(wall), "nothing of the world's stands before its middle: %s", !there ? "not drawn" : known && !left ? "not seen all the same" : "seen");
        if (!there)
            std::snprintf(picture, sizeof(picture), "no draw of it in the frame looked at (%s)", draws ? "no count back from the card" : "its gun put away and its draws not kept, or nothing of the first person's drawn");
        else if (known)
            std::snprintf(picture, sizeof(picture), "drawn %d times in the frame, number %d in the stencil: at most %llu samples put there (up to 4 to a pixel), %lld pixels left of it against the world's depth", draws, ref, drawn, left);
        else
            std::snprintf(picture, sizeof(picture), "drawn %d times in the frame, number %d in the stencil: at most %llu samples put there (up to 4 to a pixel); no last pass to tell what's left of it by", draws, ref, drawn);
        Log("Loose test: loose #%d lies %.2f m ahead of the eye, its depth in the picture %.6f (%.2f mm told apart there); %s; %s", g_test.id, ahead, rules::DepthOf(ahead),
            rules::Resolves(ahead) * 1000.0, wall, picture);
        g_test.serial = 0;
        ForgetCount(false);
    }
    if (now - g_test.saidAt < 1000)
        return;
    if (!loose::Has(g_test.id)) {
        Log("Loose test: loose #%d is gone", g_test.id);
        g_test = Test{};
        g_countId = 0;
        ForgetCount(false);
        return;
    }
    (void)r;
    float middle[3], velocity[3], reach = 0.0f;
    if (!loose::Middle(g_test.id, f, middle, velocity, reach))
        return;
    g_test.saidAt = now;
    float from[3], to[3], d = 0.0f, l = 0.0f;
    for (int i = 0; i < 3; ++i) {
        from[i] = f.eye[i] + static_cast<float>(f.origin[i]), to[i] = middle[i] + static_cast<float>(f.origin[i]);
        d += (middle[i] - f.eye[i]) * f.look[i], l += f.look[i] * f.look[i];
    }
    g_test.ahead = l > 1e-6f ? d / std::sqrt(l) : 0.0f;
    if (g_test.ahead > 0.1f && (g_test.serial = ground::Sweep(from, to, kRayFlags)) != 0)
        ForgetCount(true);  // (the next frame drawn)
}

// Why what lies couldn't be kept as it was drawn (gunhost), said when its reason is new, else once in 30 s.
void TellRefused() {
    static ULONGLONG s_asked = 0, s_said = 0;
    static const char* s_why = "";
    const ULONGLONG now = GetTickCount64();
    if (now - s_asked < 1000)
        return;
    s_asked = now;
    const gunhost::Stats s = gunhost::TakeLooseStats();
    if (!s.refused || (std::strcmp(s.refusal, s_why) == 0 && now - s_said < 30000))
        return;
    s_why = s.refusal, s_said = now;
    Log("Loose: %u draws of things on the ground couldn't be kept in the second (the last: %s): with another gun out those aren't drawn", s.refused, s.refusal);
}

}  // namespace

// ---------------------------------------------------------------- the words
void ReadWords(const char* text) {
    const rules::Words w = rules::ReadWords(text);
    rules::Words was;
    {
        std::lock_guard lock(g_wordsMutex);
        was = g_words;
        if (w == was)
            return;
        g_words = w;
        if (w.test && !(was.test && std::equal(w.at, w.at + 3, was.at)))
            g_testDue = true;
    }
    g_own = w.own, g_depth = w.depth, g_walls = w.walls, g_ref = w.ref;
    if (w.own != was.own)
        Log("Loose: things on the ground %s", w.own ? "keep the look of the gun they came from (looseown 1)" : "drawn by whichever gun is in the hand, as before (looseown 0)");
    if (w.depth != was.depth || w.ref != was.ref) {
        if (w.depth)
            Log("Loose: things on the ground hidden by what stands before them (loosedepth 1: marked %u in the stencil, the world's own number %u)", w.ref, rules::kWorld);
        else
            Log("Loose: things on the ground drawn over what stands before them, as before (loosedepth 0: marked %u, the hands' number)", rules::kFirstPerson);
    }
    if (w.walls != was.walls)
        Log("Loose: things thrown %s", w.walls ? "run into walls (loosewalls 1)" : "know the ground alone, as before (loosewalls 0)");
    if (!w.own && was.own)
        LetGo();
    if (w.survey != was.survey) {
        std::lock_guard lock(g_surveyMutex);
        g_survey.clear();
        g_surveyFrames = g_surveyAsked = w.survey;
        g_surveying = w.survey > 0;
        if (w.survey > 0)
            Log("Loose survey: every draw's depth and stencil state counted for %d pictures", w.survey);
    }
}
bool Taken(const char* line) { return rules::Taken(line); }
bool Own() { return g_own.load(std::memory_order_relaxed); }
bool Depth() { return g_depth.load(std::memory_order_relaxed); }
bool Walls() { return g_walls.load(std::memory_order_relaxed); }
int StencilFor(bool world) {
    return static_cast<int>(world && Depth() ? g_ref.load(std::memory_order_relaxed) : rules::kFirstPerson);
}

// ---------------------------------------------------------------- the stencil
InWorld::InWorld(ID3D11DeviceContext* ctx, bool world) : was_(t_inWorld) {
    if (!ctx || world == t_inWorld || !Depth())
        return;
    ctx->OMGetDepthStencilState(&state_, &ref_);
    const unsigned want = rules::RefFor(world, ref_, g_ref.load(std::memory_order_relaxed));
    if (want == ref_ || !rules::OnlyMarks(StencilOf(state_))) {
        if (want != ref_) {
            static std::atomic<bool> s_said{false};
            if (!s_said.exchange(true))
                Log("Loose: a draw of a thing on the ground tests the stencil itself: left as the game has it");
        }
        if (state_)
            state_->Release();
        state_ = nullptr;
        return;
    }
    ctx->OMSetDepthStencilState(state_, want);
    ctx_ = ctx;
    t_inWorld = world;
    if (static std::atomic<bool> s_said{false}; world && !s_said.exchange(true))
        Log("Loose: the first thing on the ground drawn with the world's number in the stencil (%u, not the hands' %u): hidden by what stands before it (loosedepth 1)", want, ref_);
}
InWorld::~InWorld() {
    if (!ctx_)
        return;
    ctx_->OMSetDepthStencilState(state_, ref_);
    if (state_)
        state_->Release();
    t_inWorld = was_;
}

// ---------------------------------------------------------------- drawn by their own gun
bool Live::Take(int id) {
    if (noting_)
        gunhost::Cancel();  // (the last one's draw wasn't made)
    CountTo(ctx_, counting_);
    key_ = 0;
    noting_ = false;
    counting_ = -1;
    if (Own()) {
        std::lock_guard lock(g_mutex);
        const uint32_t key = g_owners.KeyOf(id);
        if (!key || !rules::SameGun(key, family_, gun_, extended_))
            return false;
        key_ = key;
        rules::Owners::Kept* kept = g_owners.Of(key);
        if (!kept)
            return false;
        // The first of its number in this draw is kept: each draw in its first frames, then every eighth frame (gunhost keeps the state again every 2 s).
        if (!kept->live || frame_ - kept->live > 1)
            kept->since = frame_;
        kept->live = frame_;
        if (frame_ - kept->since <= 2 || frame_ % 8 == 0)
            for (uint32_t& seen : seen_) {
                if (seen == key)
                    break;
                if (!seen) {
                    seen = key;
                    noting_ = !gunhost::Noting();
                    break;
                }
            }
    }
    if (!world_)
        world_.emplace(ctx_, true);
    if (noting_)
        gunhost::Begin();
    if (id && id == g_countId.load(std::memory_order_relaxed))
        counting_ = CountFrom(ctx_, frame_);
    return true;
}
void Live::Drawn(const float* frameInDraw) {
    CountTo(ctx_, counting_);
    counting_ = -1;
    if (noting_)
        gunhost::End(ctx_, fns_, key_, count_, start_, base_, frameInDraw, palette_, GetTickCount64());
    noting_ = false;
}
Live::~Live() {
    if (noting_)
        gunhost::Cancel();
    CountTo(ctx_, counting_);
}

// ---------------------------------------------------------------- whose each is
void Started(int id, int family, uint32_t gun, bool extended, const bool* parts) {
    unsigned bits = 0;
    for (int i = 0; parts && i < 4; ++i)
        bits |= parts[i] ? 1u << i : 0u;
    std::lock_guard lock(g_mutex);
    g_owners.Start(id, rules::OwnKey(family, gun, extended, bits), GetTickCount64());
}

void Step(const loose::Result& r, const int* origin, uint32_t heldGun) {
    const ULONGLONG now = GetTickCount64();
    uint32_t gone[rules::Owners::kMost];
    int goneCount = 0;
    {
        std::lock_guard lock(g_mutex);
        int ids[loose::kMost] = {};
        int n = 0;
        for (int i = 0; i < r.poses && n < loose::kMost; ++i) {
            const loose::Pose& p = r.pose[i];
            if (!rules::Drawable(p.kind))
                continue;  // (a casing: casings.cpp's; a gun: drawn whole by its own way)
            if (!g_owners.KeyOf(p.id))
                g_owners.Start(p.id, rules::OwnKey(p.kind, p.kind == rules::kHeldMag || p.kind == rules::kShell ? heldGun : 0, false, 0xFu), now);
            Lying& l = g_lying[n];
            l.id = p.id, l.key = g_owners.KeyOf(p.id);
            std::memcpy(l.bone, p.bone, sizeof(l.bone));
            ids[n++] = p.id;
        }
        g_lyingCount = n;
        std::copy(origin, origin + 3, g_origin);
        goneCount = g_owners.Prune(ids, n, now, gone);
        g_any = n > 0;
    }
    Forget(gone, goneCount);
}

void LetGo() {
    uint32_t gone[rules::Owners::kMost];
    int n = 0;
    {
        std::lock_guard lock(g_mutex);
        n = g_owners.ClearAll(gone);
        g_lyingCount = 0;
        g_any = false;
    }
    Forget(gone, n);
    if (n > 0)
        Log("Loose: what was kept of %d guns' things on the ground let go of", n);
}

// ---------------------------------------------------------------- drawn by the mod
bool Wanted(uint32_t frame, bool colourPass) {
    if (!g_any.load(std::memory_order_relaxed) || !Own())
        return false;
    std::lock_guard lock(g_mutex);
    for (int i = 0; i < g_lyingCount; ++i)
        if (const rules::Owners::Kept* k = g_owners.Of(g_lying[i].key); k && rules::HostedNow(k->live, frame, colourPass))
            return true;
    return false;
}

void Host(ID3D11DeviceContext* ctx, const gunhost::Fns& fns, const float* drawnFromWorld, const float* seenOrigin, int eye, uint32_t frame) {
    hostrules::Pass pass;
    if (!gunhost::PassNow(ctx, &pass))
        return;
    struct Group {
        uint32_t key = 0;
        bool counted = false;  // the test's magazine among them
        int n = 0;
        float at[loose::kMost][12];
    };
    thread_local std::vector<Group> t_groups;
    t_groups.clear();
    {
        std::lock_guard lock(g_mutex);
        for (int i = 0; i < g_lyingCount; ++i) {
            const Lying& l = g_lying[i];
            const rules::Owners::Kept* k = g_owners.Of(l.key);
            if (!k || !rules::HostedNow(k->live, frame, pass.colour))
                continue;
            Group* group = nullptr;
            for (Group& g : t_groups)
                if (g.key == l.key)
                    group = &g;
            if (!group) {
                t_groups.emplace_back();
                group = &t_groups.back();
                group->key = l.key;
            }
            group->counted |= l.id == g_countId.load(std::memory_order_relaxed);
            hostrules::FrameInDraw(drawnFromWorld, l.bone, g_origin, seenOrigin, group->at[group->n++]);
        }
    }
    gunhost::Fns mine = fns;
    mine.stencilRef = StencilFor(true);
    for (const Group& g : t_groups) {
        const int counting = g.counted ? CountFrom(ctx, frame) : -1;
        const gunhost::HostOut out = gunhost::Host(ctx, mine, g.key, g.at[0], GetTickCount64(), eye, frame, g.n);
        CountTo(ctx, counting, out.stencil);
        if (!pass.colour)
            continue;
        // Said once for each kind of thing: drawn by the mod from here on, or not at all.
        bool say = false;
        {
            std::lock_guard lock(g_mutex);
            if (rules::Owners::Kept* k = g_owners.Of(g.key); k && k->said < (out.draws > 0 ? 2 : 1))
                say = true, k->said = out.draws > 0 ? 2 : 1;
        }
        if (!say)
            continue;
        char name[96];
        if (out.draws > 0) {
            gunhost::KindInfo info;
            gunhost::Info(g.key, info);
            Log("Loose: %s on the ground: its gun isn't the one drawn now: drawn by the mod from that gun's own draws as kept (%s; %d mesh buffers copied, %d held)%s",
                NameOf(g.key, name, sizeof(name)), info.draws, info.meshCopied, info.meshHeld, out.ownLight ? ", lit as this pass's own draw" : ", its light as it was kept");
        } else {
            Log("Loose: %s on the ground: its gun isn't the one drawn now, and it can't be drawn as it was (%s): not drawn, never as another gun's",
                NameOf(g.key, name, sizeof(name)), out.why);
        }
    }
}

// ---------------------------------------------------------------- hands.cpp's
void BeforeStep(const loose::Frame& f) {
    float at[3];
    {
        std::lock_guard lock(g_wordsMutex);
        if (!g_testDue)
            return;
        g_testDue = false;
        std::copy(g_words.at, g_words.at + 3, at);
    }
    float bone[12];
    const int id = rules::TestPlace(f.eye, f.look, at, bone) ? skin::LayTestMagazine(bone) : 0;
    g_test = Test{};
    g_test.id = id;
    g_countId = id;
    ForgetCount(false);
    if (id)
        Log("Loose test: a magazine of the gun in the hand put down %.2f m ahead, %.2f m to the right, %.2f m under the eye (loose #%d): it falls to the ground there", at[0], at[1], at[2], id);
    else
        Log("Loose test: no magazine put down (no gun with a magazine drawn in the hand now, no room, or looking straight up or down)");
}

void AfterStep(const loose::Result& r, const loose::Frame& f) {
    TellTest(r, f);
    if (g_any.load(std::memory_order_relaxed))
        TellRefused();
    if (Surveying()) {
        std::vector<std::pair<uint32_t, SurveyKey>> rows;
        int frames = 0;
        {
            std::lock_guard lock(g_surveyMutex);
            if (g_surveying.load(std::memory_order_relaxed) && --g_surveyFrames <= 0) {
                g_surveying = false;
                frames = g_surveyAsked;
                for (const auto& [key, n] : g_survey)
                    rows.emplace_back(n, key);
                g_survey.clear();
            }
        }
        if (frames) {
            std::sort(rows.begin(), rows.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
            Log("Loose survey: %d pictures, %d kinds of state (the world's own surfaces: the many draws into 3 or 4 targets; things on the ground go under them where "
                "their number isn't over the surface's)", frames, static_cast<int>(rows.size()));
            for (size_t i = 0; i < rows.size() && i < 40; ++i) {
                const auto& [targets, samples, width, stencil, ref, func, pass, depth, depthFunc, writes, instanced] = rows[i].second;
                Log("Loose survey: %6.1f a picture%s: %d targets, %d samples, %d wide; stencil %s %u func %d pass %d; depth %s func %d%s",
                    static_cast<double>(rows[i].first) / frames, instanced ? " (instanced)" : "", targets, samples, width, stencil ? "on" : "off", ref, func, pass,
                    depth ? "on" : "off", depthFunc, writes ? ", written" : "");
            }
        }
    }
    if (!g_walls.load(std::memory_order_relaxed) || f.about)
        return;
    // (Not a gun let go of: long as it is, its barrel can be through a wall as the hand opens, and it would be thrown back by as much at once.)
    struct Flying {
        float at[3], velocity[3], reach;  // the world
        bool have;
    } fly[loose::kMost] = {};
    int ids[loose::kMost] = {}, n = 0;
    for (int i = 0; i < r.poses && n < loose::kMost; ++i)
        if (rules::Drawable(r.pose[i].kind)) {
            Flying& m = fly[n];
            ids[n++] = r.pose[i].id;
            m.have = loose::Middle(r.pose[i].id, f, m.at, m.velocity, m.reach);
            for (int k = 0; k < 3; ++k)
                m.at[k] += static_cast<float>(f.origin[k]);
        }
    g_wallsKnown.Pass(f.dt, ids, n);
    for (WallAsk& a : g_wallAsks) {
        if (!a.id)
            continue;
        const rules::Walls::Track* t = g_wallsKnown.Find(a.id);
        if (!t || t->serial != a.serial) {  // (gone, or given up)
            a = WallAsk{};
            continue;
        }
        ground::SweepHit hit;
        const int back = ground::SweepBack(a.serial, hit);
        if (back == 0)
            continue;
        const Flying& m = fly[std::find(ids, ids + n, a.id) - ids];  // (its track is there: it's among them)
        g_wallsKnown.Back(a.id, back > 0 && hit.hit && m.have, hit.point, hit.normal, m.at);
        a = WallAsk{};
    }
    for (int i = 0; i < n; ++i)
        if (fly[i].have)
            g_wallsKnown.Now(ids[i], fly[i].at);
    // The one asked for longest ago first; few a frame (the rays of the ground under them are the same thread's).
    for (int asks = 0; asks < rules::Walls::kAsksAFrame; ++asks) {
        int best = 0;
        float bestFrom[3], bestTo[3], longest = -1.0f;
        for (int i = 0; i < n; ++i) {
            float to[3];
            if (fly[i].have && g_wallsKnown.Ask(ids[i], fly[i].at, fly[i].velocity, fly[i].reach, to) && g_wallsKnown.Since(ids[i]) > longest) {
                longest = g_wallsKnown.Since(ids[i]);
                best = ids[i];
                std::copy(fly[i].at, fly[i].at + 3, bestFrom);
                std::copy(to, to + 3, bestTo);
            }
        }
        WallAsk* slot = nullptr;
        for (WallAsk& a : g_wallAsks)
            if (!a.id)
                slot = &a;
        if (!best || !slot)
            break;
        const uint32_t serial = ground::Sweep(bestFrom, bestTo, kRayFlags);
        if (!serial)
            break;
        g_wallsKnown.Asked(best, serial);
        *slot = WallAsk{best, serial};
    }
}

int WithWalls(const float* at, const float* origin, loose::Plane* planes, int n, int most) {
    if (n < 1 || !g_walls.load(std::memory_order_relaxed))
        return n;
    const float world[3] = {at[0] + origin[0], at[1] + origin[1], at[2] + origin[2]};
    const rules::Wall* about[loose::kPlanes] = {};
    const int walls = g_wallsKnown.Near(world, about, std::min(most - n, loose::kPlanes));
    for (int i = 0; i < walls; ++i) {
        loose::Plane& p = planes[n++];
        p = loose::Plane{};
        for (int k = 0; k < 3; ++k)
            p.point[k] = about[i]->point[k] - origin[k], p.normal[k] = about[i]->normal[k];
        p.surface = loose::kDirt;
        p.firm = false;  // (never moves one lying)
    }
    return n;
}

// ---------------------------------------------------------------- the survey
bool Surveying() { return g_surveying.load(std::memory_order_relaxed); }
void Survey(ID3D11DeviceContext* ctx, bool instanced) {
    ID3D11RenderTargetView* targets[8] = {};
    ID3D11DepthStencilView* depth = nullptr;
    ctx->OMGetRenderTargets(8, targets, &depth);
    int count = 0;
    for (ID3D11RenderTargetView* t : targets)
        if (t)
            ++count, t->Release();
    int samples = 0, width = 0;
    if (depth) {
        ID3D11Resource* resource = nullptr;
        depth->GetResource(&resource);
        depth->Release();
        ID3D11Texture2D* texture = nullptr;
        if (resource && SUCCEEDED(resource->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&texture))) && texture) {
            D3D11_TEXTURE2D_DESC d{};
            texture->GetDesc(&d);
            samples = static_cast<int>(d.SampleDesc.Count), width = static_cast<int>(d.Width);
            texture->Release();
        }
        if (resource)
            resource->Release();
    }
    ID3D11DepthStencilState* state = nullptr;
    UINT ref = 0;
    ctx->OMGetDepthStencilState(&state, &ref);
    D3D11_DEPTH_STENCIL_DESC d{};
    d.DepthEnable = TRUE, d.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL, d.DepthFunc = D3D11_COMPARISON_LESS;
    if (state) {
        state->GetDesc(&d);
        state->Release();
    }
    std::lock_guard lock(g_surveyMutex);
    ++g_survey[SurveyKey{count, samples, width, d.StencilEnable != FALSE, ref, static_cast<int>(d.FrontFace.StencilFunc), static_cast<int>(d.FrontFace.StencilPassOp),
                         d.DepthEnable != FALSE, static_cast<int>(d.DepthFunc), d.DepthWriteMask == D3D11_DEPTH_WRITE_MASK_ALL, instanced}];
}

}  // namespace looselook
