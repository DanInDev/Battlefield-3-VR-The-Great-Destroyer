#include "solidjudgerun.h"

#include <windows.h>

#include <algorithm>
#include <array>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "armik.h"
#include "ground.h"
#include "gunbodies.h"
#include "gunbody.h"
#include "gunprofile.h"
#include "gunshape.h"
#include "handpose.h"
#include "log.h"
#include "palmskinrun.h"
#include "skin.h"
#include "solid.h"
#include "solidjudge.h"

namespace solidjudgerun {
namespace {

using namespace solidjudge;

double Seconds() {
#ifdef SOLIDJUDGE_TEST
    if (g_testClock > 0.0)
        return g_testClock;
#endif
    static const double s_each = [] {
        LARGE_INTEGER f{};
        QueryPerformanceFrequency(&f);
        return f.QuadPart ? 1.0 / static_cast<double>(f.QuadPart) : 0.0;
    }();
    LARGE_INTEGER n{};
    QueryPerformanceCounter(&n);
    return static_cast<double>(n.QuadPart) * s_each;
}
// The time of day, the log's clock, to a thousandth.
double DayTime() {
    static double s_off = 0.0;
    static double s_setAt = -1e9;
    const double now = Seconds();
    if (now - s_setAt > 60.0) {
        SYSTEMTIME t{};
        GetLocalTime(&t);
        s_off = t.wHour * 3600.0 + t.wMinute * 60.0 + t.wSecond + t.wMilliseconds * 0.001 - now, s_setAt = now;
    }
    return now + s_off;
}

// ---- The gun's shape, made on a thread of its own (some 0.2 million looks at its field) ----
struct Made {
    std::string name;
    const loose::Spec* body = nullptr;
    bool bare = false;  // the M416 without the launcher its field has
    const void* field = nullptr;  // (gunshape.h's of that gun, as it was asked for: another's may be the one in the hands by the time it's made)
    GunFrom from;
    std::vector<std::array<float, 3>> hull;
    Shape shape;
    std::atomic<int> state{0};  // 0 free, 1 asked for, 2 there, 3 none
};
Made g_made[4];
int g_madeNow = -1;

// ---- Between the drawing thread and the game's ----
struct Names {
    char cut[kThings][96] = {}, pressed[kThings][96] = {};
};
std::mutex g_deskMutex;
Job g_job;                // the newest, not looked at yet (serial 0: none)
Found g_backs[8];
Names g_backNames[8];
int g_backCount = 0;
std::atomic<bool> g_waiting{false};
uint32_t g_lost = 0;      // pictures nobody looked at in time (the one before still being looked at)
std::atomic<float> g_micros{0.0f};

// ---- The writer ----
constexpr int kRing = 4096;
std::unique_ptr<Record[]> g_ring;            // one writer (the drawing thread), one reader (the file's)
std::atomic<uint32_t> g_put{0}, g_taken{0};
std::mutex g_nameMutex;
std::vector<std::string> g_newNames;         // to be written before the records that have their numbers
std::atomic<bool> g_run{false}, g_close{false};
std::atomic<uint64_t> g_written{0};
char g_file[MAX_PATH] = {};                  // (under g_nameMutex)

std::wstring Folder() {
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&Folder), &self);
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(self, path, MAX_PATH);
    std::wstring w = path;
    w.resize(w.find_last_of(L'\\') + 1);
    return w + L"solidjudge";
}

void MakeOne(Made& m) {
    for (size_t i = 0; i < m.hull.size(); ++i)
        for (int k = 0; k < 3; ++k)
            m.from.lo[k] = std::fmin(m.from.lo[k], m.hull[i][k] - 0.03f), m.from.hi[k] = std::fmax(m.from.hi[k], m.hull[i][k] + 0.03f);
    m.from.hull = reinterpret_cast<const float (*)[3]>(m.hull.data()), m.from.hullPoints = static_cast<int>(m.hull.size());
    const GunFrom& g = m.from;
    const bool good = MakeGun(g, [&](const float* p, float& d) {
        if (m.bare && p[1] < g.bore - 0.055f && p[2] > g.grip[2] + 0.10f)
            return false;
        return gunshape::DistanceIn(m.field, p, d);
    }, m.shape);
    m.state.store(good ? 2 : 3, std::memory_order_release);
}

void Put(HANDLE file, const void* data, DWORD size) {
    DWORD done = 0;
    if (file != INVALID_HANDLE_VALUE && WriteFile(file, data, size, &done, nullptr))
        g_written.fetch_add(done, std::memory_order_relaxed);
}
DWORD WINAPI Work(void*) {
    HANDLE file = INVALID_HANDLE_VALUE;
    std::vector<char> out;
    uint16_t named = 0;
    for (;;) {
        for (Made& m : g_made)
            if (m.state.load(std::memory_order_acquire) == 1)
                MakeOne(m);
        const bool closing = g_close.load(std::memory_order_acquire);
        const uint32_t put = g_put.load(std::memory_order_acquire);
        uint32_t taken = g_taken.load(std::memory_order_relaxed);
        std::vector<std::string> names;
        {
            const std::lock_guard lock(g_nameMutex);
            names.swap(g_newNames);
        }
        if (put != taken && file == INVALID_HANDLE_VALUE && !g_written.load(std::memory_order_relaxed)) {
            const std::wstring folder = Folder();
            CreateDirectoryW(folder.c_str(), nullptr);
            SYSTEMTIME t{};
            GetLocalTime(&t);
            wchar_t name[64];
            swprintf_s(name, L"\\%04d-%02d-%02d_%02d-%02d-%02d.bin", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
            file = CreateFileW((folder + name).c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
            FileHead head;
            head.record = sizeof(Record), head.level = g_level.load(std::memory_order_relaxed);
            std::snprintf(head.build, sizeof(head.build), "%s", __DATE__ " " __TIME__);
            Put(file, &head, sizeof(head));
            const std::lock_guard lock(g_nameMutex);
            std::snprintf(g_file, sizeof(g_file), "build\\solidjudge%ls", name);
        }
        out.clear();
        const auto chunk = [&](uint16_t tag, uint16_t name, const void* data, uint32_t size) {
            Chunk c;
            c.tag = tag, c.name = name, c.size = size;
            out.insert(out.end(), reinterpret_cast<const char*>(&c), reinterpret_cast<const char*>(&c) + sizeof(c));
            out.insert(out.end(), static_cast<const char*>(data), static_cast<const char*>(data) + size);
        };
        for (const std::string& n : names)
            chunk('N', ++named, n.data(), static_cast<uint32_t>(n.size()));
        for (; taken != put; ++taken)
            chunk('P', 0, &g_ring[taken % kRing], sizeof(Record));
        g_taken.store(taken, std::memory_order_release);
        if (!out.empty() && g_written.load(std::memory_order_relaxed) + out.size() < kFileMost)
            Put(file, out.data(), static_cast<DWORD>(out.size()));
        if (closing) {
            if (file != INVALID_HANDLE_VALUE)
                CloseHandle(file);
            g_run.store(false, std::memory_order_release);
            return 0;
        }
        Sleep(200);
    }
}

// ---- The drawing thread's own ----
struct Rec {
    uint32_t serial = 0;
    bool scene = false, have[kThings] = {}, wantedGood[kThings] = {}, onGun[kThings] = {};
    float view[kThings][12] = {}, wanted[kThings][12] = {};
    float ref[kThings][2][3] = {};  // two places of each, its own space: its hand's, its far end's
    float eye[3] = {};
    uint32_t skip = 0;
    int made = -1;
    uint32_t self = 0;
    Shape shape[2];                 // the gloves', posed
};
struct Pending {
    Record rec;
    bool wants = false;             // its cuts were asked for
    double nearAt[kThings] = {};    // when each was last within kLagOff of the hands
};
constexpr int kPendings = 48;
struct Mine {
    Rec recs[5];
    int now = 0;
    solid::Room room;
    float wanted[kThings][12] = {};
    uint32_t wantedAt[kThings] = {};
    uint32_t serial = 0, picture = 0;
    Track track[kThings];
    double nearAt[kThings] = {}, freeSince[kThings] = {}, onGunAt[kThings] = {-1e9, -1e9, -1e9};
    bool hadWanted[kThings] = {};
    uint32_t turns = 0;             // "solidjudge 2": whose turn it is
    Pending pending[kPendings];
    int pendings = 0;
    Talk talk;
    Sum sum;
    double lastSeen = 0.0, saidWhy = 0.0;
    std::unordered_map<std::string, uint16_t> names;
    std::vector<std::string> nameOf{""};
    float micros = 0.0f, most = 0.0f;
    int looks = 0, cutShort = 0, steps = 0;
};
std::unique_ptr<Mine> g_mine;
std::atomic<double> g_wordsAt{-1e9};  // weapon.txt read again

uint16_t NameIndex(const char* name) {
    if (!name[0])
        return 0;
    Mine& m = *g_mine;
    const auto it = m.names.find(name);
    if (it != m.names.end())
        return it->second;
    if (m.nameOf.size() >= 60000)
        return 0;
    const uint16_t index = static_cast<uint16_t>(m.nameOf.size());
    m.nameOf.emplace_back(name), m.names.emplace(name, index);
    const std::lock_guard lock(g_nameMutex);  // (the writer holds it only to take the list)
    g_newNames.emplace_back(name);
    return index;
}
const char* NameText(uint16_t i) {
    return i && i < g_mine->nameOf.size() ? g_mine->nameOf[i].c_str() : "a thing with no name";
}

void Summary(const char* why) {
    Mine& m = *g_mine;
    if (m.sum.pictures < 30) {
        m.sum = Sum{};
        return;
    }
    m.sum.Sort();
    char file[MAX_PATH];
    {
        const std::lock_guard lock(g_nameMutex);
        std::memcpy(file, g_file, sizeof(file));
    }
    char shares[700];
    m.sum.Shares(shares, sizeof(shares));
    Log("Judge: %s: %.0f s, %d pictures: %s", why, m.sum.seconds, m.sum.pictures, shares);
    Log("Judge:   with something in %d, with a gap %d, leaps %d (%d of them over 4 cm), hanging back %d, trembling %d, a hand's leaps on or off the gun %d; its rays %.0f us a picture it looked at, %.0f at the most in a "
        "step, %.1f steps each, %d pictures cut short, %u not looked at; %s, %.1f MB",
        m.sum.kinds[kSank], m.sum.kinds[kGapped], m.sum.kinds[kLeapt], m.sum.big, m.sum.kinds[kLagged], m.sum.kinds[kShook], m.sum.kinds[kOnOff],
        static_cast<double>(m.looks ? m.micros / static_cast<float>(m.looks) : 0.0f), static_cast<double>(m.most), static_cast<double>(m.steps) / std::max(m.looks, 1), m.cutShort, g_lost, file[0] ? file : "no file",
        static_cast<double>(g_written.load(std::memory_order_relaxed)) / 1048576.0);
    for (int k = 0; k < m.sum.places && k < 10; ++k) {
        const PlaceOf& p = m.sum.place[k];
        char first[16], worst[16];
        Clock(p.first, first), Clock(p.when, worst);
        Log("Judge:   %d. %s: %s, %s%.1f%s, %d pictures from %s, the worst at %s, at %.2f %.2f %.2f%s%s%s", k + 1, KindText(p.kind), ThingText(p.thing), p.kind == kSank ? "in by " : "",
            static_cast<double>(p.kind == kShook ? p.worst : p.worst * 1000.0f), p.kind == kShook ? " turns" : " mm", p.pictures, first, worst, static_cast<double>(p.at[0]),
            static_cast<double>(p.at[1]), static_cast<double>(p.at[2]), p.name ? ", " : "", p.name ? NameText(p.name) : "", p.kind == kSank ? (std::string(", its ") + PartText(p.part)).c_str() : "");
    }
    m.sum = Sum{}, m.micros = m.most = 0.0f, m.looks = m.cutShort = m.steps = 0, g_lost = 0;
}

// ---- The game's thread ----
class GameWorld : public Caster {
public:
    GameWorld(ground::JudgeRays& rays, uint32_t self) : rays_(rays), self_(self) {}
    bool faulted = false;
    bool Cast(const float* from, const float* to, Hit& out) override { return Ask(from, to, out, false); }
    bool Other(const float* from, const float* to, Hit& out) override { return Ask(from, to, out, true); }

private:
    bool Ask(const float* from, const float* to, Hit& out, bool other) {
        out = Hit{};
        if (rays_.micros > (g_level.load(std::memory_order_relaxed) == 2 ? kMicrosPlay : kMicrosMost))
            return false;
        ground::SweepHit h;
        int prop = -1;
        if (!(other ? rays_.Other(from, to, self_, h) : rays_.Cast(from, to, h, prop))) {
            faulted = true;
            return false;
        }
        if (!h.hit)
            return true;
        out.hit = true, out.along = h.along, out.entity = h.entity, out.material = h.material, out.prop = prop, out.what = static_cast<uint8_t>(h.what);
        std::memcpy(out.point, h.point, sizeof(out.point)), std::memcpy(out.normal, h.normal, sizeof(out.normal));
        return true;
    }
    ground::JudgeRays& rays_;
    uint32_t self_;
};
void NameFace(ground::JudgeRays& rays, const Hit& f, char (&name)[96]) {
    struct Known {
        uint32_t entity = 0;
        int prop = -1, cell[3] = {};
        unsigned long long at = 0;
        char name[96] = {};
    };
    static Known s_known[32];
    static int s_next = 0;
    int cell[3];
    for (int i = 0; i < 3; ++i)
        cell[i] = static_cast<int>(std::floor((f.point[i] - f.normal[i] * 0.01f) * 4.0f));
    const unsigned long long now = GetTickCount64();
    for (const Known& k : s_known)
        if (k.at && k.entity == f.entity && k.prop == f.prop && std::equal(cell, cell + 3, k.cell) && now - k.at < 10000) {
            std::memcpy(name, k.name, sizeof(name));
            return;
        }
    ground::SweepHit h;
    h.hit = true, h.what = static_cast<ground::What>(f.what), h.entity = f.entity, h.material = f.material;
    std::memcpy(h.point, f.point, sizeof(h.point)), std::memcpy(h.normal, f.normal, sizeof(h.normal));
    char full[96] = {};
    rays.Name(h, f.prop, full);
    const char* last = full;
    for (const char* p = full; *p; ++p)
        if (*p == '/' && p[1])
            last = p + 1;
    if (*last)
        std::snprintf(name, sizeof(name), "%s", last);
    else
        std::snprintf(name, sizeof(name), "material %d%s", f.material, f.what == ground::kTerrain ? ", the ground" : f.what == ground::kMoving ? ", a thing that moves" : "");
    Known& k = s_known[s_next];
    s_next = (s_next + 1) % static_cast<int>(std::size(s_known));
    k.entity = f.entity, k.prop = f.prop, k.at = now, std::copy(cell, cell + 3, k.cell), std::memcpy(k.name, name, sizeof(k.name));
}
// (What one step has no time for goes on in the next, solidjudge.h's Again: a picture is looked at to its end, however little time a step has.)
void OnGameThread(ground::JudgeRays& rays) {
    static Job s_job;
    static std::vector<Hit> s_had;
    static bool s_going = false;
    static int s_steps = 0, s_rays = 0;
    static float s_micros = 0.0f, s_most = 0.0f;
    static unsigned long long s_began = 0;
    static int s_held[kThings] = {-1, -1, -1};  // (what the last look at each met across it)
    static uint32_t s_turn[kThings] = {};
    const unsigned long long now = GetTickCount64();
    s_going = s_going && now - s_began < 1000;  // (left from before a load)
    if (!s_going) {
        std::unique_lock lock(g_deskMutex, std::try_to_lock);
        if (!lock || !g_job.serial)
            return;
        s_job = g_job, g_job.serial = 0;
        s_going = true, s_began = now, s_steps = s_rays = 0, s_micros = s_most = 0.0f;
        s_had.clear(), s_had.reserve(1024);
        for (int t = 0; t < kThings; ++t)
            s_job.held[t] = s_held[t], s_job.turn[t] = s_turn[t] += s_job.of[t].have;
        g_waiting.store(false, std::memory_order_relaxed);
    }
    float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
    const auto take = [&](const float* p) {
        for (int i = 0; i < 3; ++i)
            lo[i] = std::fmin(lo[i], p[i] - 0.15f), hi[i] = std::fmax(hi[i], p[i] + 0.15f);
    };
    take(s_job.eye);
    for (const Job::One& q : s_job.of)
        for (int k = 0; k < q.shape.spots && q.have; ++k)
            for (const float* pose : {q.drawn, q.wanted}) {
                float p[3];
                solidjudge::Place(pose, q.shape.spot[k].at, p), take(p);
            }
    rays.Round(lo, hi);
    GameWorld world(rays, s_job.self);
    Again again(world, s_had);
    Found f;
    Look(s_job, again, f);
    s_rays += rays.rays, s_micros += rays.micros, s_most = std::fmax(s_most, rays.micros);
    if (!f.done && !world.faulted && ++s_steps < kStepsMost)
        return;
    s_going = false;
    for (int t = 0; t < kThings; ++t)
        if (s_job.of[t].have)
            s_held[t] = f.held[t];
    f.rays = s_rays, f.micros = s_micros, f.most = s_most, f.steps = s_steps + (f.done ? 1 : 0);
    Names names;
    for (int t = 0; t < kThings; ++t) {
        if (f.of[t].cut.Counts())
            NameFace(rays, f.of[t].cut.face, names.cut[t]);
        if (f.of[t].deep.depth > kHeldOut)
            NameFace(rays, f.of[t].gap >= 0.0f ? f.of[t].gapFace : f.of[t].deep.face, names.pressed[t]);
    }
    std::unique_lock lock(g_deskMutex, std::try_to_lock);
    if (lock && g_backCount < 8)
        g_backs[g_backCount] = f, g_backNames[g_backCount++] = names;
}

// ---- The gloves ----
void BonePlace(const float (*bones)[12], int bone, const float* p, float* out) { solidjudge::Place(bones[bone], p, out); }

// A glove as posed (the left's layout, the right's mirrored into it), from the wrist joint and where the elbow is.
void MakeHand(const float (*bones)[12], const palmflat::Skin& skin, const float* elbow, Shape& out) {
    static float s_skin[palmflat::kPointsMost][3];
    static int8_t s_finger[palmflat::kPointsMost];
    static int s_bone[5][4];  // each finger's bones by how many joints lie between them and the palm
    static const bool s_known = [] {
        for (auto& f : s_bone)
            std::fill(std::begin(f), std::end(f), 1);
        for (int b = 0; b < handpose::kBones; ++b)
            if (const int f = handpose::FingerOf(b), d = handpose::DepthOf(b); f >= 0 && f < 5 && d >= 1 && d <= 3)
                s_bone[f][d] = b;
        return true;
    }();
    (void)s_known;
    GloveFrom g;
    const float wrist[3] = {armik::kWrist[0], armik::kWrist[1], armik::kWrist[2]};
    std::memcpy(g.wrist, wrist, sizeof(wrist));
    if (bones) {
        BonePlace(bones, 0, wrist, g.wrist);
        float joints[5][4][3];
        handpose::Joints(joints);
        g.haveFingers = true;
        for (int f = 0; f < 5; ++f)
            for (int j = 0; j < 4; ++j)
                BonePlace(bones, s_bone[f][std::max(j, 1)], joints[f][j], g.joint[f][j]);
        for (int k = 0; k < skin.count && g.skins < palmflat::kPointsMost; k += 2, ++g.skins)
            palmflat::Skinned(skin.points[k], bones, s_skin[g.skins]), s_finger[g.skins] = skin.points[k].finger;
        g.skin = s_skin, g.finger = s_finger;
        BonePlace(bones, 1, skin.centre, g.palm);
        for (int i = 0; i < 3; ++i)
            g.down[i] = bones[1][i * 4] * skin.down[0] + bones[1][i * 4 + 1] * skin.down[1] + bones[1][i * 4 + 2] * skin.down[2];
    }
    if (elbow) {
        const float n = solidjudge::Apart(elbow, g.wrist);
        for (int i = 0; i < 3 && n > 0.05f; ++i)
            g.elbowWay[i] = (elbow[i] - g.wrist[i]) / n;
    }
    MakeGlove(g, out);
}
// A hand shut round the gun's grip, whose glove the game's own hold places: a round of three centimetres there, and its forearm.
void MakeFist(const float* palm, const float* wrist, const float* elbow, Shape& out) {
    GloveFrom g;
    std::memcpy(g.wrist, wrist, sizeof(g.wrist));
    if (elbow) {
        const float n = solidjudge::Apart(elbow, wrist);
        for (int i = 0; i < 3 && n > 0.05f; ++i)
            g.elbowWay[i] = (elbow[i] - wrist[i]) / n;
    }
    MakeGlove(g, out);
    std::memcpy(out.middle, palm, sizeof(out.middle));
    out.Add(palm, wrist, kFist, true);
    for (int k = 0; k < 6; ++k) {
        float at[3] = {palm[0], palm[1], palm[2]};
        at[k / 2] += k & 1 ? -0.03f : 0.03f;
        out.Add(palm, at, kFist, true), out.Add(at, kFist, true);
    }
}

int GunShape(const In& in) {
    if (!in.gun || !in.shape || !in.profile || !in.profile->body)
        return -1;
    const loose::Spec* body = in.profile->body;
    const void* field = gunshape::Shape();  // (on the hands' thread, that asked for this gun's)
    if (g_madeNow >= 0 && g_made[g_madeNow].body == body && g_made[g_madeNow].name == in.shape)
        return g_made[g_madeNow].state.load(std::memory_order_acquire) == 2 ? g_madeNow : -1;
    for (int k = 0; k < static_cast<int>(std::size(g_made)); ++k)
        if (g_made[k].state.load(std::memory_order_acquire) == 2 && g_made[k].body == body && g_made[k].name == in.shape) {
            g_madeNow = k;
            return k;
        }
    // (Another gun: the oldest of the four made anew, once the thread's done with it.)
    const int k = (g_madeNow + 1) % static_cast<int>(std::size(g_made));
    Made& m = g_made[k];
    if (m.state.load(std::memory_order_acquire) == 1 || !field)
        return -1;
    m.field = field, m.name = in.shape, m.body = body, m.bare = body == &gunbodies::kM416Bare;
    m.hull.clear();
    m.from = GunFrom{};
    float front = -1.0f, bore = 0.0f;
    for (int i = 0; i < body->hullPoints && body->hull; ++i) {
        m.hull.push_back({body->hull[i][0], body->hull[i][1], body->hull[i][2]});
        front = std::fmax(front, body->hull[i][2]);
    }
    int n = 0;
    for (const auto& p : m.hull)
        if (p[2] > front - 0.02f)
            bore += p[1], ++n;
    for (int i = 0; i < 3; ++i)
        m.from.lo[i] = in.profile->boxMin[i] - 0.03f, m.from.hi[i] = in.profile->boxMax[i] + 0.03f, m.from.grip[i] = in.profile->anchor[1][i];
    m.from.tip = n ? front : in.profile->boxMax[2], m.from.bore = n ? bore / static_cast<float>(n) : 0.045f;
    g_madeNow = k;
    m.state.store(1, std::memory_order_release);
    return -1;
}

// What came back, with the picture it's of: said, counted, written.
void Close(Pending& p, const Found* f, const Names* names) {
    Mine& m = *g_mine;
    Record& r = p.rec;
    if (f) {
        r.micros = f->micros, r.rays = f->rays;
        m.micros += f->micros, m.most = std::fmax(m.most, f->most), ++m.looks, m.cutShort += !f->done, m.steps += f->steps;
        for (int t = 0; t < kThings; ++t) {
            const Found::One& o = f->of[t];
            RecordOf& q = r.of[t];
            q.judged = static_cast<uint8_t>((o.judged ? kCuts : 0) | (o.asked ? kAsked : 0) | (o.other ? kByOther : 0));
            q.part = o.cut.part, q.through = o.cut.through, q.rough = o.cut.rough, q.pressedPart = o.deep.part, q.free = o.free;
            q.depth = o.cut.depth, q.past = o.cut.past, q.deep = o.deep.depth, q.gap = o.gap;
            const bool cut = o.cut.Counts();
            std::memcpy(q.at, cut ? o.cut.at : o.gapFace.point, sizeof(q.at)), std::memcpy(q.normal, cut ? o.cut.face.normal : o.gapFace.normal, sizeof(q.normal));
            q.name = NameIndex(names->cut[t]), q.pressed = NameIndex(names->pressed[t]);
            // (Hanging back since the first of the looks in a row that had the way free, and never near between.)
            if (o.free)
                m.freeSince[t] = m.freeSince[t] > 0.0 ? m.freeSince[t] : r.when, q.freeFor = static_cast<float>(std::fmax(r.when - std::fmax(m.freeSince[t], p.nearAt[t]), 0.0));
            else if (o.asked || !(q.have & 1))
                m.freeSince[t] = 0.0;
        }
    }
    Fault faults[kThings * kKinds];
    const int n = FaultsOf(r, faults);
    for (int i = 0; i < n; ++i)
        m.talk.Take(faults[i]), r.faults |= 1u << (faults[i].thing * 8 + faults[i].kind);
#ifdef SOLIDJUDGE_TEST
    if (g_testRecord)
        g_testRecord(&r);
#endif
    bool any = false;
    for (const RecordOf& q : r.of)
        any = any || q.have;
    if (any) {
        Seen seen[kThings];
        SeenOf(r, seen);
        m.sum.Picture(faults, n, static_cast<double>(r.dt), seen);
    }
    const uint32_t put = g_put.load(std::memory_order_relaxed);
    if (any && (p.wants || n) && g_ring && put - g_taken.load(std::memory_order_acquire) < static_cast<uint32_t>(kRing)) {
        g_ring[put % kRing] = r;
        g_put.store(put + 1, std::memory_order_release);
    }
}

void Reset() {
    Mine& m = *g_mine;
    for (Track& t : m.track)
        t = Track{};
    std::fill(std::begin(m.nearAt), std::end(m.nearAt), 0.0), std::fill(std::begin(m.freeSince), std::end(m.freeSince), 0.0);
    for (Rec& r : m.recs)
        r.serial = 0;
    m.pendings = 0, m.picture = 0;
}

void Stop() {
    if (g_mine)
        Summary("switched off");
    ground::Judge(nullptr);
    g_close.store(true, std::memory_order_release);
    if (g_mine)
        Reset();
}
bool Start() {
    if (g_run.load(std::memory_order_acquire))
        return false;  // (the last one's file still being closed: next time)
    g_mine = std::make_unique<Mine>();
    if (!g_ring)
        g_ring = std::make_unique<Record[]>(kRing);
    g_put.store(0), g_taken.store(0), g_written.store(0), g_close.store(false);
    {
        const std::lock_guard lock(g_nameMutex);
        g_newNames.clear(), g_file[0] = 0;
    }
    {
        const std::lock_guard lock(g_deskMutex);
        g_job.serial = 0, g_backCount = 0, g_lost = 0;
        g_waiting.store(false, std::memory_order_relaxed);
    }
    g_run.store(true, std::memory_order_release);
    if (HANDLE h = CreateThread(nullptr, 0, Work, nullptr, 0, nullptr)) {
        SetThreadPriority(h, THREAD_PRIORITY_BELOW_NORMAL);
        CloseHandle(h);
    } else {
        g_run.store(false, std::memory_order_release);
        return false;
    }
    ground::Judge(OnGameThread);
    return true;
}
bool g_started = false;

}  // namespace

void ReadWord(char* text) {
    g_wordsAt.store(Seconds(), std::memory_order_relaxed);
    const int was = g_level.load(std::memory_order_relaxed), now = Take(text).level;
    if (now == was)
        return;
    g_level.store(now, std::memory_order_relaxed);
    if (!now) {
        if (g_started)
            Stop();
        g_started = false;
        Log("Judge: off (weapon.txt solidjudge)");
        return;
    }
    Log("Judge: on, %s (weapon.txt solidjudge %d): the gun and the gloves as drawn, by rays of its own; each picture to build\\solidjudge; it changes nothing",
        now == 2 ? "one of the three in every third picture" : "every picture", now);
}

void Wanted(int thing, uint32_t serial, const float* pose) {
    if (!On() || !g_mine || !pose)
        return;
    std::memcpy(g_mine->wanted[thing], pose, sizeof(g_mine->wanted[thing]));
    g_mine->wantedAt[thing] = serial;
}

bool Held(int thing, float (&out)[3]) {
    if (!On() || !g_mine)
        return false;
    const Rec& r = g_mine->recs[g_mine->now];
    if (!r.serial || r.scene || !r.have[thing] || !r.wantedGood[thing])
        return false;
    float drawn[3], wanted[3];
    solidjudge::Place(r.view[thing], r.ref[thing][0], drawn), solidjudge::Place(r.wanted[thing], r.ref[thing][0], wanted);
    for (int i = 0; i < 3; ++i)
        out[i] = wanted[i] - drawn[i];
    return Fine(out, 3);
}

void Step(const In& in) {
    if (!On())
        return;
    if (!g_started && !(g_started = Start()))
        return;
    Mine& m = *g_mine;
    const double now = Seconds();
    if (m.lastSeen > 0.0 && now - m.lastSeen > 3.0) {
        Summary("so far, before a pause");
        Reset();
    }
    if (in.serial != m.serial + 1)
        Reset();
    m.serial = in.serial, m.lastSeen = now;
    // The picture before's own place in the world (the hands know this one's only once it's drawn: solid.h's StepRoom).
    float seen[12], origin[3];
    const bool haveSeen = skin::LatestSeenFrom(seen, origin);
    solid::StepRoom(m.room, haveSeen ? seen : nullptr, haveSeen ? origin : nullptr, in.fromHead, in.headPose, in.seconds);
    // This picture kept till then.
    m.now = (m.now + 1) % static_cast<int>(std::size(m.recs));
    Rec& r = m.recs[m.now];
    r.serial = in.serial, r.scene = in.scene || !in.hands, r.self = in.self;
    // (The level gone: what there is to say of it.)
    if (!in.hands && m.sum.pictures && ground::LevelThere() == 0)
        Summary("the level's over");
    const bool words = now - g_wordsAt.load(std::memory_order_relaxed) < static_cast<double>(kWordsRest);  // (another word: whatever goes elsewhere by it is no leap)
    if (words)
        for (Track& t : m.track)
            t = Track{};
    std::fill(std::begin(r.have), std::end(r.have), false);
    r.skip = in.busy ? 1u << kMagazine : 0u;
    r.eye[0] = r.eye[1] = 0.0f, r.eye[2] = 0.0f;
    r.made = GunShape(in);
    const auto wanted = [&](int t, const float* drawn) {
        std::memcpy(r.view[t], drawn, sizeof(r.view[t]));
        r.wantedGood[t] = m.wantedAt[t] == in.serial;
        std::memcpy(r.wanted[t], r.wantedGood[t] ? m.wanted[t] : drawn, sizeof(r.wanted[t]));
    };
    if (in.hands && !in.scene) {
        const skin::HandTargets& t = *in.hands;
        if (in.gun && r.made >= 0) {
            r.have[kGun] = true;
            wanted(kGun, in.gun);
            const GunFrom& g = g_made[r.made].from;
            std::memcpy(r.ref[kGun][0], g.grip, sizeof(g.grip));
            const float far_[3] = {0.0f, g.bore, g.tip};
            std::memcpy(r.ref[kGun][1], far_, sizeof(far_));
        }
        const int model = skin::BareArmsLately() ? 4 : skin::DimaArmsLately() ? 2 : 0;
        for (int s = 0; s < 2 && !t.stowed; ++s) {
            const bool own = s == 0 ? t.left : t.rightGlove == skin::kRightOwn, fist = s == 1 && t.rightGlove == skin::kRightOnGrip && t.arm[1] && in.gun;
            const palmflat::Skin* const skin = own ? palmskinrun::Of(model + s) : nullptr;  // (null: its points aren't read yet)
            if (own ? !skin : !fist)
                continue;
            float glove[12], right[handpose::kBones][12], back[12], elbow[3];
            bool haveElbow = false;
            if (own) {
                std::memcpy(glove, s == 0 ? t.leftPose : t.rightGlovePose, sizeof(glove));
                if (s == 1) {
                    glove[0] = -glove[0], glove[4] = -glove[4], glove[8] = -glove[8];
                    handpose::RightToLeft(t.rightFingers, right);
                }
            } else {
                std::memcpy(glove, in.gun, sizeof(glove));
            }
            for (int i = 0; i < 3; ++i) {
                const float d[3] = {glove[3], glove[7], glove[11]};
                for (int j = 0; j < 3; ++j)
                    back[i * 4 + j] = glove[j * 4 + i];
                back[i * 4 + 3] = -(glove[i] * d[0] + glove[4 + i] * d[1] + glove[8 + i] * d[2]);
            }
            if (t.arm[s]) {
                const float e[3] = {s ? -armik::kElbow[0] : armik::kElbow[0], armik::kElbow[1], armik::kElbow[2]};
                float view[3];
                solidjudge::Place(t.forearm[s][0], e, view), solidjudge::Place(back, view, elbow);
                haveElbow = Fine(elbow, 3);
            }
            if (own) {
                MakeHand(s == 0 ? t.leftFingers : right, *skin, haveElbow ? elbow : nullptr, r.shape[s]);
            } else {
                const float w[3] = {-armik::kWrist[0], armik::kWrist[1], armik::kWrist[2]};
                float wrist[3];
                solidjudge::Place(t.forearm[s][2], w, wrist), solidjudge::Place(back, wrist, wrist);  // (the glove's own place isn't known: the game's hold has it)
                MakeFist(in.profile->anchor[1], wrist, haveElbow ? elbow : nullptr, r.shape[s]);
            }
            const int k = kLeft + s;
            if (fist || in.onGun[s])
                m.onGunAt[k] = now;
            r.onGun[k] = now - m.onGunAt[k] < static_cast<double>(kJustOff);
            r.have[k] = Fine(glove, 12) && r.shape[s].lines > 0;
            if (own) {
                wanted(k, glove);
                if (r.wantedGood[k] && s == 1)
                    r.wanted[k][0] = -r.wanted[k][0], r.wanted[k][4] = -r.wanted[k][4], r.wanted[k][8] = -r.wanted[k][8];
            } else {  // (it goes with the gun)
                wanted(k, glove);
                std::memcpy(r.wanted[k], r.have[kGun] ? r.wanted[kGun] : glove, sizeof(glove));
            }
            std::memcpy(r.ref[k][0], r.shape[s].middle, sizeof(r.ref[k][0]));
            std::memcpy(r.ref[k][1], r.shape[s].spots ? r.shape[s].spot[0].at : r.shape[s].middle, sizeof(r.ref[k][1]));
        }
    }
    // The newest picture whose place is known.
    static Found s_backs[8];
    static Names s_names[8];
    int backs = 0;
    if (m.room.have && m.room.which >= 1 && m.room.which < 4) {
        const Rec& p = m.recs[(m.now - m.room.which + static_cast<int>(std::size(m.recs))) % static_cast<int>(std::size(m.recs))];
        const bool fresh = p.serial && p.serial > m.picture;
        if (fresh && m.picture && p.serial != m.picture + 1)
            for (Track& t : m.track)
                t = Track{};
        if (fresh && p.scene)
            for (Track& t : m.track)
                t = Track{};
        if (fresh && !p.scene && m.pendings < static_cast<int>(std::size(m.pending))) {
            Pending& w = m.pending[m.pendings++];
            w = Pending{};
            w.rec.serial = p.serial, w.rec.dt = in.seconds, w.rec.when = DayTime() - static_cast<double>(in.seconds);
            w.wants = g_level.load(std::memory_order_relaxed) != 2 || (p.serial % kThird == 0 && !g_waiting.load(std::memory_order_relaxed));
            float world[12];
            std::memcpy(world, seen, sizeof(world)), std::memcpy(w.rec.world, seen, sizeof(world)), std::memcpy(w.rec.origin, origin, sizeof(origin));
            std::memcpy(w.rec.room, in.headPose, sizeof(w.rec.room));
            for (int i = 0; i < 3; ++i)
                world[i * 4 + 3] += origin[i];
            static Job s_job;
            s_job.serial = p.serial, s_job.self = p.self, s_job.begins = static_cast<int>(p.serial % kThings);
            solidjudge::Place(world, p.eye, s_job.eye);
            // ("solidjudge 2": one of them at a time, the gun every other time.)
            int only = -1;
            if (w.wants && g_level.load(std::memory_order_relaxed) == 2)
                for (int k = 0; k < 4 && only < 0; ++k) {
                    static constexpr int kTurns[4] = {kGun, kLeft, kGun, kRight};
                    only = kTurns[m.turns++ % 4];
                    only = p.have[only] ? only : -1;
                }
            for (int t = 0; t < kThings; ++t) {
                Job::One& q = s_job.of[t];
                RecordOf& o = w.rec.of[t];
                q.have = p.have[t] && (only < 0 || only == t), o.have = static_cast<uint8_t>((p.have[t] ? 1 : 0) | (p.have[t] && p.onGun[t] ? 2 : 0));
                if (!p.have[t]) {
                    m.track[t] = Track{}, m.nearAt[t] = w.nearAt[t] = w.rec.when;
                    continue;
                }
                solidjudge::Then(world, p.view[t], q.drawn), solidjudge::Then(world, p.wanted[t], q.wanted);
                std::memcpy(o.drawn, p.view[t], sizeof(o.drawn)), std::memcpy(o.wanted, p.wanted[t], sizeof(o.wanted));
                q.skip = t == kGun ? p.skip : 0u;
                float a[2][3], b[2][3];
                for (int k = 0; k < 2; ++k)
                    solidjudge::Place(q.drawn, p.ref[t][k], a[k]), solidjudge::Place(q.wanted, p.ref[t][k], b[k]);
                if (m.hadWanted[t] != p.wantedGood[t])  // (where the hands have it told again, or no more: no leap of its own)
                    m.track[t] = Track{};
                m.hadWanted[t] = p.wantedGood[t];
                const Moved moved = Follow(m.track[t], a, b, 2, now);
                q.off = moved.off;
                o.step = moved.step, o.leap = p.wantedGood[t] ? moved.leap : 0.0f, o.off = moved.off, o.turns = static_cast<uint8_t>(std::min(moved.turns, 255));
                if (!(moved.off > kLagOff))
                    m.nearAt[t] = w.rec.when;
                w.nearAt[t] = m.nearAt[t];
                if (w.wants && q.have)
                    q.shape = t == kGun ? g_made[p.made].shape : p.shape[t - kLeft];
            }
            std::unique_lock lock(g_deskMutex, std::try_to_lock);
            if (lock && w.wants) {
                g_lost += g_job.serial != 0;
                g_job = s_job;
                g_waiting.store(true, std::memory_order_relaxed);
            }
        }
        if (fresh)
            m.picture = p.serial;
    } else if (!m.room.have) {
        for (Track& t : m.track)
            t = Track{};
    }
    {
        std::unique_lock lock(g_deskMutex, std::try_to_lock);
        if (lock) {
            for (; backs < g_backCount; ++backs)
                s_backs[backs] = g_backs[backs], s_names[backs] = g_backNames[backs];
            g_backCount = 0;
        }
    }
    for (int i = 0; i < backs; ++i) {
        // (Those before it whose answer never came: without their cuts.)
        int k = 0;
        while (k < m.pendings && m.pending[k].rec.serial < s_backs[i].serial)
            Close(m.pending[k++], nullptr, nullptr);
        if (k < m.pendings && m.pending[k].rec.serial == s_backs[i].serial)
            Close(m.pending[k++], &s_backs[i], &s_names[i]);
        std::copy(m.pending + k, m.pending + m.pendings, m.pending);
        m.pendings -= k;
    }
    if (m.pendings > kPendings - 4) {
        Close(m.pending[0], nullptr, nullptr);
        std::copy(m.pending + 1, m.pending + m.pendings, m.pending);
        --m.pendings;
    }
    static char s_line[2400];
    if (m.talk.Say(now, [](uint16_t i) { return NameText(i); }, s_line, sizeof(s_line)))
        Log("%s", s_line);
    if (now - m.saidWhy > 60.0) {
        if (m.saidWhy > 0.0 && ground::JudgeFaults() >= 2)
            Log("Judge: two of its rays faulted: it looks at nothing more this session");
        else if (m.saidWhy > 0.0 && in.gun && r.made < 0)
            Log("Judge: this gun has no shape to go by: only the gloves are judged");
        m.saidWhy = now;
    }
}

}  // namespace solidjudgerun
