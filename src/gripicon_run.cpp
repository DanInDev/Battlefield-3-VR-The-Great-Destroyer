#include "gripicon_run.h"

#include <windows.h>
#include <d3d11.h>

#include <cmath>
#include <cstring>
#include <iterator>
#include <mutex>

#include "camera.h"
#include "gamebuild.h"
#include "god.h"
#include "gripicon.h"
#include "gripicondraw.h"
#include "gripprompts.h"
#include "hangarmsrun.h"
#include "input.h"
#include "log.h"
#include "overlay.h"
#include "palmgaprun.h"
#include "qte.h"
#include "qtewatch.h"
#include "skin.h"
#include "tutorial_run.h"
#include "cardrun.h"
#include "views.h"
#include "viewturn.h"

namespace gripicon {
std::atomic<bool> g_watching{false};
}

namespace {

using namespace gripicon;

std::atomic<int> g_mode{kOnByDefault};
std::atomic<float> g_size{1.0f};
std::atomic<bool> g_log{false};
std::atomic<bool> g_guns{false};  // "gunsign" (what's been taught to the player is to answer this: SignOverGun)
// The last picture was both eyes' own, no menu over it, and the icon's textures are made: what is up can be drawn. Else a prompt stays the game's.
std::atomic<bool> g_live{false};
std::atomic<bool> g_jump{false};
std::atomic<double> g_eyesAt{-100.0};  // both eyes were last drawn
std::atomic<int> g_why{0};             // why g_live isn't: kNoIcon .. (kWhy)
enum : int { kNoIcon, kNotTwo, kBlurred, kPaused };
constexpr const char* kWhy[] = {"the icon's own picture isn't made", "the last picture wasn't both eyes' own (a film, a load, one flat view)",
                                "the picture is blurred (the pause menu, a death)", "the game is paused"};

double Now() {
    static const double s_per = [] {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        return 1.0 / static_cast<double>(f.QuadPart);
    }();
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return static_cast<double>(t.QuadPart) * s_per;
}

std::mutex g_mutex;  // what is shown, from here
Prompts g_prompts;
Event g_event;
Single g_single;
bool g_clip = false;     // the event up is the game's own clip's, taken by the mod
LevelGone g_level;
double g_tagAt = -1.0;   // a prompt of the world was last asked for (a gun's, not shown, is none)
double g_hintAt = -1.0;  // a tip's row last asked for a quick-time action's key
double g_stepAt = -1.0;  // the grips' step last ran
uint32_t g_picture = 0;  // Presents so far

// ---- The game's words (its own table, as its interface's translator asks it): 0175FCD0(out, the id, a flag), cdecl; a text that is no id comes back as it is ----
using LookUpFn = bool(__cdecl*)(char* out, const char* id, bool flag);
LookUpFn g_lookUp = nullptr;
const uint8_t* g_lookUpFlag = nullptr;

void FindWords() {
    static bool s_tried = false;
    if (s_tried)
        return;
    s_tried = true;
    const uint32_t at = gripprompts::At(gamebuild::Current(), kWordsAsked.old, kWordsAsked.now);
    uint8_t code[15];
    uint32_t to = 0, flag = 0;
    if (at && camera::SafeRead(at, code, sizeof(code)) && WordsAskedAsRead(code, at, to, flag)) {
        g_lookUp = reinterpret_cast<LookUpFn>(static_cast<uintptr_t>(to));
        g_lookUpFlag = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(flag));
    } else {
        Log("Grip icon: the game's own table of words isn't as read (%08X): the icon stands without the words beside a prompt", at);
    }
}

bool LookUp(uint32_t id, char (&out)[0x400]) {
    __try {
        out[0] = 0;
        const char* const text = reinterpret_cast<const char*>(static_cast<uintptr_t>(id));
        if (!text || !*text)
            return true;
        if (!g_lookUp(out, text, *g_lookUpFlag != 0) && std::strncmp(text, "ID_", 3) != 0)
            strncpy_s(out, text, _TRUNCATE);
        out[sizeof(out) - 1] = 0;
        if (IsPath(out))
            out[0] = 0;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        out[0] = 0;
        return false;
    }
}

// "TO PICK UP" and "M416", as the game's tag sets them one after the other.
int WordsOf(uint32_t words, uint32_t name, char (&said)[96]) {
    said[0] = 0;
    FindWords();
    if (!g_lookUp)
        return -1;
    char one[0x400], two[0x400];
    if (!LookUp(words, one) || !LookUp(name, two))
        return -1;
    char both[0x802];
    std::snprintf(both, sizeof(both), "%s%s%s", one, *one && *two ? " " : "", two);
    wchar_t wide[160] = L"";
    if (!*both || !MultiByteToWideChar(CP_UTF8, 0, both, -1, wide, 159))
        return -1;
    strncpy_s(said, both, _TRUNCATE);
    return gripicondraw::Sentence(wide);
}

// A launcher the level laid out for him (gripicon::Laid), by its prompt's name.
bool LaidOut(uint32_t name) {
    char id[64] = {};
    __try {
        const char* const text = reinterpret_cast<const char*>(static_cast<uintptr_t>(name));
        for (int i = 0; text && i < 63 && text[i]; ++i)
            id[i] = text[i];
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
    return Laid(id) || tutorialrun::KeepsSign(id);  // (the shotgun at Semper Fidelis' jammed door, which the mission can't go on without)
}

// Where the game stands a prompt: the use point's own place, the offset in its axes and its height over it (0093AF20's own sums). ahead: one with no place (the
// game puts it at a fixed place of the picture).
bool PlaceOf(const void* self, uint32_t entity, uint32_t offset, uint32_t icon, float (&at)[3], bool& ahead) {
    __try {
        const auto word = [](uint32_t a) { return *reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(a)); };
        const auto number = [](uint32_t a) { return *reinterpret_cast<const float*>(static_cast<uintptr_t>(a)); };
        const auto byte = [](uint32_t a) { return *reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(a)); };
        if (!entity || !self)
            return false;
        const uint32_t layer = static_cast<const uint32_t*>(self)[1], data = word(entity + gripprompts::kDataAt), carried = word(entity + 0x1C);
        if (!carried)
            return false;
        const uint32_t m = (word(entity + 8) >> 18) & 1 ? carried + byte(carried + 6) * 0x50u + 0x10u : carried;
        float up = 0.0f;
        if (icon == gripprompts::kIconUse && data) {
            up = number(data + 0xAC);
            ahead = byte(data + 0xB4) != 0;
        } else {
            ahead = icon == gripprompts::kIconGun && layer && byte(layer + 0xA5) != 0;
        }
        float o[3] = {0.0f, up, 0.0f};
        if (offset)
            for (int i = 0; i < 3; ++i)
                o[i] += number(offset + i * 4);
        for (int i = 0; i < 3; ++i) {
            at[i] = number(m + 48 + i * 4) + o[0] * number(m + i * 4) + o[1] * number(m + 16 + i * 4) + o[2] * number(m + 32 + i * 4);
            if (!std::isfinite(at[i]) || std::fabs(at[i]) > 1e5f)
                return false;
        }
        return ahead || at[0] != 0.0f || at[1] != 0.0f || at[2] != 0.0f;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// ---- The pictures' cameras ----
struct Build {
    Camera camera;  // as its pictures are shown, for the mod's signs ...
    Camera drawn;   // ... and as they were drawn: another only while they are enlarged (gripicon::TimesOf)
    float times = 1.0f;
    float nearPlane = 0.0f, farPlane = 0.0f;
    uint32_t build = 0;
};
constexpr int kBuilds = 4;
std::mutex g_viewMutex;  // the cameras and the eye's depth
Build g_builds[kBuilds];
int g_newest = -1;
int g_matched = -1;                       // the build the views uploaded since the last eye's picture carried
ID3D11Texture2D* g_eyeDepth = nullptr;    // the eyes' depth, as last cleared (held)

// Under g_viewMutex: the last build's cameras kept, if it is a new one.
void Sample() {
    views::BuiltCameras c;
    if (!views::LastCameras(c) || !(c.eyeFov > 0.0f) || (g_newest >= 0 && g_builds[g_newest].build == c.build))
        return;
    g_newest = (g_newest + 1) % kBuilds;
    if (g_matched == g_newest)
        g_matched = -1;
    Build& b = g_builds[g_newest];
    b.build = c.build, b.nearPlane = c.nearPlane, b.farPlane = c.farPlane;
    std::memcpy(b.camera.rows, c.headRows, sizeof(b.camera.rows));
    std::memcpy(b.camera.eye, c.headEye, sizeof(b.camera.eye));
    b.times = TimesOf(c.eyeFov, c.shownFov);
    b.camera.fov = b.times > 1.0f ? c.shownFov : c.eyeFov, b.camera.aspect = c.eyeAspect > 0.0f ? c.eyeAspect : 1.0f;
    for (int e = 0; e < 2; ++e) {
        b.camera.along[e] = views::EyeOffset(e);
        b.camera.off[e][0] = b.camera.off[e][1] = 0.0f;
        views::OffCentre(e, b.camera.off[e][0], b.camera.off[e][1]);
    }
    b.drawn = b.camera;
    b.drawn.fov = c.eyeFov;
    for (float& along : b.drawn.along)
        along *= c.eyeShare;
}

// ---- What this picture shows ----
struct Shown {
    gripicondraw::Item item;
    bool tag = false, ahead = false;  // a prompt of the world; with no place of its own
    float at[3] = {};
    float metres = kAhead;            // an event's: how far off
};
Before g_before;  // an event's sign before his own hands
Shown g_shown[gripicondraw::kMost];
int g_count = 0;
bool g_looked = false;      // this picture's icons are chosen (once a picture: both eyes show the same moment)
bool g_placed[2] = {};      // ... and stand where this eye's own camera has them
float g_drawnDistance = 0.0f, g_drawnDegrees = 0.0f;

void Choose(const Camera& c) {
    if (g_looked)
        return;
    g_looked = true;
    g_count = 0;
    const double now = Now();
    std::lock_guard lock(g_mutex);
    g_prompts.Settle(c, now, g_event.Shown(now));
    for (const Prompt& p : g_prompts.at) {
        if (!p.used || p.show <= 0.0f)
            continue;
        Shown& s = g_shown[g_count++];
        s = Shown{};
        s.item.look = LookOf(p, now, g_picture);
        s.item.button = p.button, s.item.kind = p.kind, s.item.sentence = p.sentence;
        s.tag = true, s.ahead = p.ahead;
        std::memcpy(s.at, p.at, sizeof(s.at));
    }
    if (g_event.Shown(now)) {
        Shown& s = g_shown[g_count++];
        s = Shown{};
        s.item.look = g_event.LookNow(now);
        s.item.kind = g_event.kind;
        float box[4];
        EventBox(g_size.load(std::memory_order_relaxed), box);
        s.metres = g_before.Step(hangarmsrun::Under(box), now);
    }
}

void PlaceEye(int eye, const Build& b) {
    const Camera& c = b.camera;
    const float size = g_size.load(std::memory_order_relaxed);
    for (int i = 0; i < g_count; ++i) {
        Shown& s = g_shown[i];
        float at[3];
        OnEnlarged(c, b.times, s.at, at);
        const Placed p = !s.tag ? PlaceAhead(c, s.metres, 0.0f, size, kAheadAs) : s.ahead ? PlaceAhead(c, 1.5f, 14.0f, size) : PlaceAt(c, at, size);
        s.item.in[eye] = p.ok && Corners(c, eye, p, gripicondraw::kBox, s.item.corners[eye]);
        s.item.sentenceShare = s.item.sentence < 0 ? 0.0f : s.ahead ? 1.0f : SentenceShare(p.aside);
        g_drawnDistance = p.distance;
        g_drawnDegrees = 2.0f * std::atan(p.unit * kRingUnits / (std::max)(p.distance, 0.01f)) / kDegree;
    }
    g_placed[eye] = true;
}

bool g_known = false;  // ... which of the two it was, the last time
// Under g_viewMutex. The camera this eye's picture was drawn with, as its own views tell; else the newest.
bool CameraNow(Build& out) {
    Sample();
    g_known = g_matched >= 0;
    const int i = g_matched >= 0 ? g_matched : g_newest;
    if (i < 0)
        return false;
    out = g_builds[i];
    return true;
}

void SayEvent(const char* what, double now) {
    const Event& e = g_event;
    char hands[64] = "";
    if (g_before.last >= e.since && g_before.least < kAhead)
        snprintf(hands, sizeof(hands), "; before his own hands, %.2f m off at the nearest", g_before.least);
    Log("Grip icon: a quick-time event%s: [%s]%s (its prompt %u, %u presses counted, %.2f s%s)", g_clip ? "" : " with no clip of the game's", LabelText(LabelOf(Button::kGrip, e.kind)), what,
        e.prompts, e.presses, now - e.since, hands);
}

}  // namespace

namespace gripicon {

namespace {
constexpr int kAlso = 2;
std::atomic<EyeStep> g_alsoEyes[kAlso] = {};
std::atomic<bool (*)()> g_alsoWants[kAlso] = {};
bool AlsoWanted() {
    for (const auto& one : g_alsoWants)
        if (const auto wants = one.load(std::memory_order_acquire); wants && wants())
            return true;
    return false;
}
}  // namespace
void AlsoEyes(EyeStep step, bool (*wants)(), int which) { g_alsoEyes[which].store(step, std::memory_order_release), g_alsoWants[which].store(wants, std::memory_order_release); }

bool On() { return g_mode.load(std::memory_order_relaxed) != 0; }
bool Words() { return On() && views::RightEyeAtLeft(); }

void ReadText(char* text) {
    const Settings s = TakeLines(text);
    static Settings s_said{-1};
    g_size.store(s.size, std::memory_order_relaxed);
    g_log.store(s.log, std::memory_order_relaxed);
    g_guns.store(s.guns, std::memory_order_relaxed);
    g_mode.store(s.mode, std::memory_order_relaxed);
    if (s.mode != s_said.mode || s.size != s_said.size || s.guns != s_said.guns) {
        if (s.mode)
            Log("Grip icon: on (weapon.txt gripicon %d, %.2f times its size): the prompts the grips answer are the mod's own, a controller with its grip lit, one at a time, from %.0f m on; over a gun on the ground %s", s.mode, s.size,
                kNearBy, s.guns ? "too (gunsign 1)" : "none (gunsign 0)");
        else if (s_said.mode != -1)
            Log("Grip icon: off (weapon.txt gripicon 0): the game's own prompts from the next one");
    }
    s_said = s;
    if (s.mode)
        gripicondraw::Start();
}

// Whether the sign over a gun on the ground shows now. One place, for whoever keeps what the player has been taught.
// (Till he has taken up his first: tutorial_run.h; "gunsign 1" always.)
bool SignOverGun() { return g_guns.load(std::memory_order_relaxed) || tutorialrun::SignOverGun(); }

bool TakeTag(const gripprompts::Tag& t, uint32_t answers, const void* self, uint32_t entity, uint32_t id, uint32_t words, uint32_t name, uint32_t progress,
             uint32_t offset, bool hold) {
    if (!On())
        return false;
    // Over a gun on the ground first, whatever answers it now: with the knife in the hand no grip does, and the game's own HOLD [E] TO PICKUP stood beside
    // every dead man's gun and over the subtitles (seen on 2026-12-22).
    if (OverGun(t.icon) && !SignOverGun() && !LaidOut(name) && Now() - g_eyesAt.load(std::memory_order_relaxed) < 2.0) {  // (in the headset alone: flat, the game's own stays)
        static std::atomic<bool> s_quiet{false};
        if (!s_quiet.exchange(true))
            Log("Grip icon: a gun on the ground: no sign over it, the game's neither (weapon.txt gunsign 0, the default; a launcher the level lays out has its own): a grip takes it as ever (said once)");
        return true;
    }
    const Asked asked = OnTag(t, gripprompts::Unpack(answers), hold, g_jump.load(std::memory_order_relaxed));
    if (!asked.take)
        return false;
    const bool live = g_live.load(std::memory_order_acquire);
    float at[3] = {}, done = 0.0f;
    bool ahead = false;
    const bool placed = live && PlaceOf(self, entity, offset, t.icon, at, ahead);
    if (!placed) {
        static std::atomic<unsigned> s_left{0};  // (each reason said once)
        const int why = live ? static_cast<int>(std::size(kWhy)) : g_why.load(std::memory_order_relaxed);
        if (!(s_left.fetch_or(1u << why, std::memory_order_relaxed) & 1u << why))
            Log("Grip icon: a prompt (kind 0x%02X, action %d) stays the game's own: %s (said once)", t.icon, t.action, live ? "its place can't be read" : kWhy[why]);
        return false;
    }
    std::memcpy(&done, &progress, sizeof(done));
    if (!std::isfinite(done))
        done = 0.0f;
    const double now = Now();
    const uint32_t key[3] = {entity, id, t.icon};
    bool fresh = false;
    {
        std::lock_guard lock(g_mutex);
        g_tagAt = now;
        Prompt* const p = g_prompts.Ask(key, now, g_picture, &fresh);
        if (!p)
            return false;
        p->button = asked.button, p->kind = asked.kind, p->progress = done, p->ahead = ahead, p->ranged = t.icon == gripprompts::kIconUse;
        std::memcpy(p->at, at, sizeof(at));
        g_watching.store(true, std::memory_order_relaxed);
    }
    if (!fresh)
        return true;
    char said[96];  // (the words, once as it comes up: the game's own table, asked on the game's own thread)
    const int sentence = WordsOf(words, name, said);
    {
        std::lock_guard lock(g_mutex);
        if (Prompt* const p = g_prompts.Ask(key, now, g_picture))
            p->sentence = sentence;
    }
    static double s_saidAt = -100.0;
    static uint32_t s_said[3] = {};
    if (g_log.load(std::memory_order_relaxed) || std::memcmp(s_said, key, sizeof(key)) != 0 || now - s_saidAt > 10.0)
        Log("Grip icon: a prompt (kind 0x%02X, action %d) \"%s\": [%s] at (%.1f %.1f %.1f)%s", t.icon, t.action, said, LabelText(LabelOf(asked.button, asked.kind)), at[0],
            at[1], at[2], ahead ? ", before the eyes (no place of its own)" : t.icon == gripprompts::kIconUse ? ", shown from 2 m on as it's looked at" : ", shown as it's looked at");
    std::memcpy(s_said, key, sizeof(key));
    s_saidAt = now;
    return true;
}

bool TakeEvent(const char* text, uint32_t answers) {
    if (!On())
        return false;
    const QteState state = StateOf(text);
    const double now = Now();
    std::lock_guard lock(g_mutex);
    if (state == QteState::kNone) {  // ("Reset")
        if (g_clip)
            g_event.Leave(now);
        g_clip = false;
        return false;
    }
    if (!gripprompts::OnQte(text, gripprompts::Unpack(answers)).grip)
        return false;
    const bool ends = state == QteState::kSuccess || state == QteState::kFail;
    if (!ends && !GripsOwn(text, input::QteAnyLive() || input::InCutscene())) {
        if (g_clip)
            g_event.Leave(now);
        g_clip = false;
        Log("Grip icon: the game's clip shows %s with nothing the grips answer awaited (play's own Jump, the right stick's click): left as the game has it", text);
        return false;
    }
    if (ends) {
        if (!g_clip)
            return false;  // (its prompt was the game's: its end too)
        state == QteState::kSuccess ? g_event.Done(now) : g_event.Missed(now);
        SayEvent(state == QteState::kSuccess ? " done" : " missed", now);
        return true;
    }
    if (!g_live.load(std::memory_order_acquire)) {
        if (g_clip)
            g_event.Leave(now);
        g_clip = false;
        return false;
    }
    uint32_t what = 5381;
    for (const char* p = text; *p && *p != ';'; ++p)
        what = what * 33 + static_cast<uint8_t>(*p);
    what &= 0x00FFFFFFu;
    g_watching.store(true, std::memory_order_relaxed);
    if (g_clip && g_event.at == Event::At::kUp && g_event.what == what && g_event.kind == Kind::kTap && KindOf(state) == Kind::kOnce)
        return true;  // (the same said again, known for a mash by its gates since: NoteStep)
    if (!g_clip)
        g_level = LevelGone{};
    g_clip = true;
    if (g_event.Ask(KindOf(state), what, now))
        SayEvent(g_event.again ? " wanted anew, the icon up already" : " up", now);
    return true;
}

void NoteHint(int action) {
    if (action < gripprompts::kActionQuickTime || action > gripprompts::kActionQuickTimeLast || !On())
        return;
    std::lock_guard lock(g_mutex);
    g_hintAt = Now();
}

static std::atomic<bool> g_tapWanted{false};
bool TapWanted() { return g_tapWanted.load(std::memory_order_relaxed); }

void NoteStep(const qtewatch::Frame& awaited, const qte::In& in, const qte::Out& out, bool jump) {
    if (!On()) {
        g_tapWanted.store(false, std::memory_order_relaxed);
        return;
    }
    g_jump.store(jump, std::memory_order_relaxed);
    const double now = Now();
    std::lock_guard lock(g_mutex);
    g_stepAt = now;
    const bool counted = out.tapDone && (out.tapSeen != 0 || !in.seenRead);
    if (counted)
        g_event.Counted(now);
    // (A fight's prompt read as a mash whose clip came as a press: it is a mash.)
    if (g_clip && awaited.prompt && awaited.mash && g_event.at == Event::At::kUp && g_event.kind == Kind::kOnce)
        g_event.Ask(Kind::kTap, g_event.what, now);
    SingleIn s;
    s.awaited = awaited.prompt || awaited.unknown ? 0 : awaited.quick & ~awaited.barred;
    s.hold = awaited.hold;
    s.fits = g_live.load(std::memory_order_relaxed) && !g_clip && now - g_tagAt > 0.15 && (in.cutscene || (in.turn && !in.turnArmed) || in.heldYoung);
    s.repeat = g_hintAt >= 0.0 && now - g_hintAt < 1.0;
    s.counted = counted;
    const bool was = g_single.up;
    const Kind kind = g_event.kind;
    g_single.Step(s, now, g_event);
    if (g_single.up)
        g_watching.store(true, std::memory_order_relaxed);
    if (g_single.up != was)
        SayEvent(g_single.up ? " up" : " over", now);
    else if (was && g_event.kind != kind)
        SayEvent(" now: a press didn't end it", now);
    g_tapWanted.store(g_event.at == Event::At::kUp && g_event.kind == Kind::kTap, std::memory_order_relaxed);
}

void NoteView(const float* rows, const double* eye) {
    std::lock_guard lock(g_viewMutex);
    Sample();
    if (g_newest < 0)
        return;
    for (int n = 0; n < kBuilds; ++n) {
        const int i = (g_newest + kBuilds - n) % kBuilds;
        const Build& b = g_builds[i];
        if (!b.build || !viewturn::RowsAlike(rows, b.drawn.rows))
            continue;
        for (int e = 0; e < 2; ++e) {
            double off = 0.0;
            for (int k = 0; k < 3; ++k) {
                const double d = eye[k] - (b.drawn.eye[k] + b.drawn.rows[k] * b.drawn.along[e]);
                off += d * d;
            }
            if (off < 0.01 * 0.01) {
                g_matched = i;
                return;
            }
        }
    }
}

void NoteClear(ID3D11DepthStencilView* view, unsigned flags) {
    int w = 0, h = 0;
    if (!view || !(flags & D3D11_CLEAR_DEPTH) || !views::EyeSize(w, h))
        return;
    ID3D11Resource* resource = nullptr;
    view->GetResource(&resource);
    ID3D11Texture2D* texture = nullptr;
    if (resource)
        resource->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&texture));
    if (resource)
        resource->Release();
    if (!texture)
        return;
    D3D11_TEXTURE2D_DESC d;
    texture->GetDesc(&d);
    if (d.Width == static_cast<UINT>(w) && d.Height == static_cast<UINT>(h) && (d.BindFlags & D3D11_BIND_SHADER_RESOURCE)) {
        std::lock_guard lock(g_viewMutex);
        std::swap(g_eyeDepth, texture);
    }
    if (texture)
        texture->Release();
}

void EyePicture(ID3D11DeviceContext* ctx, int picture) {
    if (picture < 0 || picture > 1)
        return;
    Build b;
    bool own = false;
    ID3D11Texture2D* depth = nullptr;
    {
        std::lock_guard lock(g_viewMutex);
        const bool have = CameraNow(b);
        own = g_matched >= 0;
        g_matched = -1;  // (the next views are the other eye's)
        if (!have)
            return;
        depth = g_eyeDepth;
        if (depth)
            depth->AddRef();
    }
    if (g_known)
        palmgaprun::EyePicture(ctx, picture, b.camera, depth, b.nearPlane, b.farPlane);  // (what is drawn round a hand at a wall: palmgap.h)
    Choose(b.camera);
    PlaceEye(picture, b);
    if (depth && g_count && b.farPlane > b.nearPlane && b.nearPlane > 0.0f) {
        gripicondraw::Item items[gripicondraw::kMost];
        for (int i = 0; i < g_count; ++i)
            items[i] = g_shown[i].item;
        const float k = b.farPlane / (b.farPlane - b.nearPlane);
        gripicondraw::Mask(ctx, picture, items, g_count, depth, b.nearPlane * k, k, kHands);
    }
    tutorialrun::EyePicture(ctx, picture, b.camera, depth, b.nearPlane, b.farPlane);  // (the VR tips, by the same cameras)
    for (const auto& one : g_alsoEyes)
        if (const EyeStep also = one.load(std::memory_order_acquire))
            also(ctx, picture, b.drawn, depth, b.nearPlane, b.farPlane, own);  // (what it asks is what the picture holds)
    cardrun::EyePicture(picture, b.camera);  // (the card of his controller too)
    if (depth)
        depth->Release();
}

void Present(IDXGISwapChain* swap) {
    if (AlsoWanted())
        g_watching.store(true, std::memory_order_relaxed);
    if (tutorialrun::Up())
        g_watching.store(true, std::memory_order_relaxed);  // (a VR tip stands by the cameras kept here)
    if (cardrun::Up())
        g_watching.store(true, std::memory_order_relaxed);  // (a card of his controller too)
    if (!On() && !Watching()) {
        g_live.store(false, std::memory_order_relaxed);
        return;
    }
    ID3D11Device* device = nullptr;
    const char* why = nullptr;
    const bool ready = swap && SUCCEEDED(swap->GetDevice(__uuidof(ID3D11Device), reinterpret_cast<void**>(&device))) && gripicondraw::Ready(device, &why);
    static bool s_said = false;
    if ((ready || why) && !s_said) {
        s_said = true;
        if (ready)
            Log("Grip icon: its picture and shaders are made (by code: no file)");
        else
            Log("Grip icon: not drawn, the prompts stay the game's, reading GRIP: %s", why);
    }
    palmgaprun::Present(swap);
    const bool eyes = overlay::EyePicturesSoFar() == 2;
    if (eyes)
        g_eyesAt.store(Now(), std::memory_order_relaxed);
    const int whyNot = !ready ? kNoIcon : !eyes ? kNotTwo : overlay::PictureBlurred() ? kBlurred : skin::GamePaused() ? kPaused : -1;
    const bool live = On() && whyNot < 0;
    if (whyNot >= 0)
        g_why.store(whyNot, std::memory_order_relaxed);
    const bool was = g_live.exchange(live, std::memory_order_acq_rel);
    if (Watching() && live) {
        const double from = Now();
        for (int eye = 0; eye < 2; ++eye)
            if (!g_placed[eye]) {
                Build b;
                {
                    std::lock_guard lock(g_viewMutex);
                    if (!CameraNow(b))
                        break;
                }
                Choose(b.camera);
                PlaceEye(eye, b);
            }
        const int masks = gripicondraw::Masks();
        ID3D11DeviceContext* ctx = nullptr;
        ID3D11Texture2D* window = nullptr;
        device->GetImmediateContext(&ctx);
        if (g_count && ctx && SUCCEEDED(swap->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&window))) && window) {
            gripicondraw::Item items[gripicondraw::kMost];
            for (int i = 0; i < g_count; ++i)
                items[i] = g_shown[i].item;
            gripicondraw::Draw(ctx, window, items, g_count);
            static int s_masks = -1;
            if (s_masks != masks) {
                s_masks = masks;
                Log("Grip icon: drawn in both eyes, %.2f m away, its ring %.1f degrees across; %s", g_drawnDistance, g_drawnDegrees,
                    masks == 2 ? "the player's hands and gun kept over it (each eye's depth read as its picture went out)"
                               : "over the player's hands too: an eye's depth wasn't found or couldn't be read");
            }
            static double s_sum = 0.0, s_most = 0.0;
            static int s_frames = 0;
            const double took = (Now() - from) * 1e6;
            s_sum += took, s_most = (std::max)(s_most, took);
            if (++s_frames >= 500) {
                if (g_log.load(std::memory_order_relaxed))
                    Log("Grip icon: its draws at the Present take the processor %.0f us on average, %.0f at the most (%d pictures)", s_sum / s_frames, s_most, s_frames);
                s_sum = s_most = 0.0, s_frames = 0;
            }
        }
        if (window)
            window->Release();
        if (ctx)
            ctx->Release();
    }
    if (device)
        device->Release();
    if (Watching() || was != live) {
        const double now = Now();
        std::lock_guard lock(g_mutex);
        if (!On())
            g_prompts = Prompts{}, g_event = Event{}, g_single = Single{}, g_clip = false;
        if (g_level.Step(eyes, god::PlayerClientSoldier() != 0, now) && g_clip) {
            if (g_event.at == Event::At::kUp)
                SayEvent(" let go: the level went from under it (a load, a death, a film)", now);
            g_event = Event{}, g_clip = false;
        }
        for (const Prompt& p : g_prompts.at)
            if (p.used)
                gripicondraw::Keep(p.sentence, GetTickCount64());  // (its words are its own as long as it's there, drawn or not)
        if (g_single.key && now - g_stepAt > 0.3)
            g_single.Step(SingleIn{}, now, g_event);  // (the grips' step isn't run: the headset off, the game not in front)
        if (g_clip && now - g_event.wanted > gripprompts::kQteMostMs / 1000.0)
            g_event.Leave(now), g_clip = false;  // (its "Reset" never came)
        const bool up = tutorialrun::Also(g_prompts.Step(now, g_picture) > 0 || g_event.Shown(now)) || cardrun::Up() || AlsoWanted();
        g_watching.store(up, std::memory_order_relaxed);
        if (!up) {
            std::lock_guard views(g_viewMutex);
            if (g_eyeDepth)
                g_eyeDepth->Release();
            g_eyeDepth = nullptr;
            g_matched = -1;
            g_level = LevelGone{};
        }
    }
    ++g_picture;
    g_looked = false, g_count = 0;
    g_placed[0] = g_placed[1] = false;
}

}  // namespace gripicon
