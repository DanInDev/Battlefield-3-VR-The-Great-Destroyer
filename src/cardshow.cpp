#include "cardshow.h"

#include <windows.h>
#include <d3d11.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>

#include "cabinrun.h"
#include "carddraw.h"
#include "cardfade.h"
#include "cardkeys.h"
#include "cardplace.h"
#include "cardrun.h"
#include "input.h"
#include "log.h"
#include "mountseat.h"
#include "overlay.h"
#include "skin.h"
#include "tankrun.h"
#include "tutorial_run.h"
#include "weaponwords.h"
#if __has_include("cardplay_run.h")
#include "cardplay_run.h"
#endif

namespace cardrun {
std::atomic<bool> g_up{false};
}

namespace {

using cardkeys::Family;
using cardshow::Act;
using cardshow::Card;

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

std::atomic<bool> g_on{true};
std::atomic<int> g_family{static_cast<int>(Family::kPlain)};

// ---- What is asked for (any thread) ----
struct Asked {
    Act act = Act::kNone;
    char words[64] = "";
    bool operator==(const Asked& o) const { return act == o.act && std::strcmp(words, o.words) == 0; }
};
std::mutex g_mutex;
Asked g_asked;                      // (g_mutex's)
std::atomic<bool> g_wanted{false};  // one is
std::atomic<bool> g_seen{false};    // one is seen

// ---- weapon.txt's test ----
constexpr int kInTurn = 100;
constexpr double kEach = 5.0;  // s
std::atomic<int> g_test{0}, g_testFamily{-1};

// ---- The frame's (the render thread's) ----
cardfade::Fade g_fade;
cardplace::Stand g_stand;
Asked g_was;                 // what was last asked, for the log
bool g_said = false, g_seat = false, g_started = false, g_came = false, g_refused = false;
int g_want = -1;
const char* g_notDrawn = "";  // why the last Present drew none of it ("": it did, or none was to be)
const char* g_heldBy = "";    // what keeps the one asked for away ...
double g_heldAt = 0.0;        // ... since when
bool g_heldSaid = false;
double g_upFor = 0.0, g_drawnAt = -1.0;  // s it has been seen; the last frame that had one
Family g_drawnAs = Family::kPlain;
double g_at = -1.0, g_placedAt = -1.0;
float g_turn[4] = {0, 0, 0, 1}, g_headAt[3] = {};
gripicon::Placed g_place;
bool g_placed = false, g_eye[2] = {}, g_haveCamera = false;
gripicon::Camera g_camera;
carddraw::Item g_items[carddraw::kMost];
int g_count = 0;

std::string NameOf(const Asked& a, Family f) {
    const cardkeys::Key k = cardkeys::KeyOf(f, a.act);
    std::string s = *k.name ? k.name : cardkeys::ActName(a.act);
    if (*a.words)
        s += std::string(": ") + a.words;
    return s;
}
const char* Of(Family f) { return cardkeys::FamilyName(f); }

bool Seated() {
    return mountseat::Jet() != jetseat::Kind::kNone || tankrun::Driving() || mountseat::Seated() || mountseat::InVehicle() || input::OnFoot() == 0;
}

// A quick-time event has the view to itself: a fist fight, the knife's stab, any trigger live in a scripted moment. Not every live trigger: the levels ask their
// ordinary steps by the same ones, the jet's whole checklist and minutes of the tank's drive, and those are what the cards are for.
bool QuickTime() {
#if __has_include("cardplay_run.h")
    if (cardplay::PlainSteps())
        return false;
#endif
    return input::QteFightLive() || input::KnifePromptLive() || (input::InCutscene() && input::QteAnyLive());
}

Asked TestCard(double now) {
    static int s_test = 0, s_step = 0;
    static double s_from = 0.0;
    Asked a;
    const int test = g_test.load(std::memory_order_relaxed);
    if (test != s_test)
        s_test = test, s_step = 0, s_from = now;
    if (test <= 0)
        return a;
    if (test == kInTurn && now - s_from >= kEach)
        s_step = (s_step + 1) % (cardkeys::kActs - 1), s_from = now;
    a.act = static_cast<Act>(test == kInTurn ? 1 + s_step : test);
    strncpy_s(a.words, cardkeys::Sample(a.act), _TRUNCATE);
    return a;
}

void Items() {
    g_count = 0;
    if (!g_place.ok)
        return;
    const double now = Now();
    for (const cardfade::Seen* s : {&g_fade.old, &g_fade.now}) {
        cardkeys::Key key;
        cardart::Spot spot;
        int side = 0;
        if (s->picture < 0 || s->up <= 0.0f || !carddraw::About(s->picture, key, spot, side))
            continue;
        carddraw::Item& i = g_items[g_count++];
        i = {};
        i.picture = s->picture, i.alpha = s->Alpha();
        i.sprites = cardart::At(key, spot, side, static_cast<float>(now - s->since));
    }
}

void PlaceEye(int eye, const gripicon::Camera& c) {
    if (!g_placed) {
        g_placed = true;
        const double now = Now(), dt = std::clamp(now - g_placedAt, 0.0, 0.1);
        const bool fresh = now - g_placedAt > 0.3;  // (none was up)
        g_placedAt = now;
        float seat[9];
        if (g_seat)
            cardplace::SeatOf(c.rows, g_turn, seat);
        g_place = {};
        g_stand.Step(c, g_seat ? seat : nullptr, g_headAt, dt, fresh, g_place, g_seat && tankrun::g_driving.load(std::memory_order_relaxed) ? cardplace::kAsideDriving : 0.0f,
                     cabinrun::Out() ? cardplace::kAwayCabin : cardplace::kAway);
        Items();
    }
    float box[4];
    cardart::Box(box);
    for (int i = 0; i < g_count; ++i)
        g_items[i].in[eye] = gripicon::Corners(c, eye, g_place, box, g_items[i].corners[eye]);
    g_eye[eye] = true;
}

// Each change said once: what comes up, what is refused and why, what goes.
void Say(const Asked& asked, Family f, const char* refused, double now) {
    if (g_said && asked == g_was)
        return;
    if (g_came && asked.act == Act::kNone)
        Log("Cards: \"%s\" goes after %.1f s", NameOf(g_was, f).c_str(), g_upFor);
    else if (!g_came && !g_refused && g_was.act != Act::kNone)
        Log("Cards: \"%s\" let go of before it was seen: %s", NameOf(g_was, f).c_str(), *g_heldBy ? g_heldBy : "its picture wasn't ready yet");
    g_was = asked, g_said = true, g_came = false, g_upFor = 0.0;
    g_refused = *refused != 0, g_heldBy = "", g_heldAt = now, g_heldSaid = false;
    if (asked.act != Act::kNone && *refused)
        Log("Cards: \"%s\" isn't shown: %s", NameOf(asked, f).c_str(), refused);
}

// What keeps the one asked for away ("": nothing), said once for each card and reason that stands for half a second.
void Held(const char* by, Family f, double now) {
    if (std::strcmp(by, g_heldBy) != 0)
        g_heldBy = by, g_heldAt = now, g_heldSaid = false;
    if (*by && !g_heldSaid && now - g_heldAt > 0.5)
        g_heldSaid = true, Log("Cards: \"%s\" %s: %s", NameOf(g_was, f).c_str(), g_came ? "makes way" : "held back", by);
}

}  // namespace

namespace cardshow {

void Show(const Card& card) {
    Asked a;
    if (card.act > Act::kNone && card.act < Act::kCount)
        a.act = card.act;
    if (a.act != Act::kNone && card.words)
        strncpy_s(a.words, card.words, _TRUNCATE);
    std::lock_guard lock(g_mutex);
    if (!(a == g_asked))
        g_asked = a;
    g_wanted.store(a.act != Act::kNone, std::memory_order_release);
}
void Hide() {
    if (g_wanted.load(std::memory_order_acquire))
        Show({});
}
bool Up() { return g_seen.load(std::memory_order_relaxed); }

}  // namespace cardshow

namespace cardrun {

void ReadWords(char* text) {
    bool on = true;
    int test = 0, family = -1;
    for (char* line = text; line && *line;) {
        char* const end = std::strchr(line, '\n');
        const size_t length = end ? static_cast<size_t>(end - line) : std::strlen(line);
        char one[96] = "";
        std::memcpy(one, line, (std::min)(length, sizeof(one) - 1));
        const char* at = one;
        while (*at == ' ' || *at == '\t')
            ++at;
        int v = 0, w = -1;
        bool mine = true;
        if (weaponwords::WordAt(at, "cards") == at)
            on = sscanf_s(at + 5, "%d", &v) != 1 || v != 0;
        else if (weaponwords::WordAt(at, "cardtest") == at)
            sscanf_s(at + 8, "%d %d", &v, &w) >= 1 ? test = v, family = w : 0;
        else
            mine = false;
        if (mine)
            std::memset(line, ' ', length && line[length - 1] == '\r' ? length - 1 : length);
        line = end ? end + 1 : nullptr;
    }
    static bool s_said = false;
    if (on != g_on.exchange(on, std::memory_order_relaxed) || !s_said)
        Log("Cards: the pictures of the player's own controller are %s", on ? "on (weapon.txt cards 1, the default): one at a time, when a lesson asks for it" : "off (weapon.txt cards 0)");
    s_said = true;
    if (test != kInTurn && (test < 0 || test >= cardkeys::kActs))
        test = 0;
    if (family < 0 || family >= cardkeys::kFamilies)
        family = -1;
    const int was = g_test.exchange(test, std::memory_order_relaxed), wasFamily = g_testFamily.exchange(family, std::memory_order_relaxed);
    if (test != was || family != wasFamily) {
        if (test == kInTurn)
            Log("Cards: weapon.txt cardtest %d: all of them in turn, %.0f s each%s%s", test, kEach, family < 0 ? "" : ", as on ", family < 0 ? "" : Of(static_cast<Family>(family)));
        else if (test)
            Log("Cards: weapon.txt cardtest %d: %s%s%s", test, cardkeys::ActName(static_cast<Act>(test)), family < 0 ? "" : ", as on ", family < 0 ? "" : Of(static_cast<Family>(family)));
        else
            Log("Cards: weapon.txt cardtest over");
    }
}

void NoteProfile(const char* path) {
    Family f;
    if (!cardkeys::FamilyOf(path, f) || g_family.exchange(static_cast<int>(f), std::memory_order_relaxed) == static_cast<int>(f))
        return;
    Log("Cards: the controller is drawn as %s", Of(f));
}

bool Can(Act act) {
    return g_on.load(std::memory_order_relaxed) && act > Act::kNone && act < Act::kCount && cardkeys::Has(static_cast<Family>(g_family.load(std::memory_order_relaxed)), act);
}

void Step(const XrPosef& head) {
    const bool wanted = g_on.load(std::memory_order_relaxed) && (g_wanted.load(std::memory_order_acquire) || g_test.load(std::memory_order_relaxed) > 0);
    if (!wanted && !Up() && g_was.act == Act::kNone)
        return;
    const double now = Now(), dt = g_at < 0.0 ? 0.0 : std::clamp(now - g_at, 0.0, 0.1);
    g_at = now;
    Family f = static_cast<Family>(g_family.load(std::memory_order_relaxed));
    Asked asked;
    bool test = false;
    if (wanted) {
        asked = TestCard(now), test = asked.act != Act::kNone;
        if (asked.act == Act::kNone) {
            std::lock_guard lock(g_mutex);
            asked = g_asked;
        } else if (const int as = g_testFamily.load(std::memory_order_relaxed); as >= 0) {
            f = static_cast<Family>(as);
        }
    }
    const bool has = asked.act == Act::kNone || cardkeys::Has(f, asked.act);
    char why[96] = "";
    if (!has)
        snprintf(why, sizeof(why), "%s has no button for it", f == Family::kVive ? "a Vive wand" : "this controller");
    g_drawnAs = f;
    Say(asked, f, why, now);
    // (One picture at a time: a tip or a plain word that is up is seen to its end. The test's word is seen through a quick-time event too.)
    const char* const yields = tutorialrun::Up() ? "a tip or a word of the mod's is up" : !test && QuickTime() ? "a quick-time event" : "";
    int want = -1;
    if (asked.act != Act::kNone && has) {
        if (!g_started)
            g_started = true, carddraw::Start();
        want = carddraw::Ask(f, asked.act, asked.words);
        Held(*yields ? yields : want == -2 ? "its picture couldn't be painted" : g_notDrawn, f, now);
    }
    g_want = *yields || want < 0 ? -1 : want;
    if (g_want < 0)
        g_notDrawn = "";
    const float* const q = &head.orientation.x;
    std::copy_n(q, 4, g_turn);
    g_headAt[0] = head.position.x, g_headAt[1] = head.position.y, g_headAt[2] = head.position.z;
    if (g_want >= 0 || g_fade.now.picture >= 0)
        g_seat = Seated();
    g_up.store(g_want >= 0 || g_fade.now.picture >= 0 || g_fade.old.picture >= 0, std::memory_order_relaxed);
}

void EyePicture(int picture, const gripicon::Camera& camera) {
    if (!Up() || picture < 0 || picture > 1 || cabinrun::Drawn())  // (with the tank's inside over it: Present's own, late)
        return;
    g_camera = camera, g_haveCamera = true;
    PlaceEye(picture, camera);
}

void Present(IDXGISwapChain* swap, const Late* late) {
    if (!Up())
        return;
    static double s_last = -1.0;
    const double from = Now(), dt = s_last < 0.0 ? 0.0 : std::clamp(from - s_last, 0.0, 0.05);
    s_last = from;
    if (from - g_at > 0.3)
        g_want = -1;  // (the hands' step isn't run: the headset off. Nothing is left standing in the window)
    ID3D11Device* device = nullptr;
    const char* why = nullptr;
    const bool ready = swap && SUCCEEDED(swap->GetDevice(__uuidof(ID3D11Device), reinterpret_cast<void**>(&device))) && carddraw::Ready(device, &why);
    static bool s_said = false;
    if (why && !s_said)
        s_said = true, Log("Cards: not drawn: %s", why);
    ID3D11DeviceContext* ctx = nullptr;
    if (device)
        device->GetImmediateContext(&ctx);
    // (Late, the next frame's count has begun already: the last one's then.)
    const bool blurred = late ? overlay::LastFrameBlurred() : overlay::PictureBlurred();
    const bool eyes = (late ? overlay::LastFramePictures() : overlay::EyePicturesSoFar()) == 2 && !blurred && !skin::GamePaused();
    // (Its layers go onto the card first, one a frame; then it comes up.)
    const int want = ready && ctx && g_want >= 0 && carddraw::Prepare(ctx, g_want) ? g_want : -1;
    g_fade.Step(want, from, dt);
    if (late) {
        g_camera = *late->camera, g_haveCamera = true;
        std::copy_n(late->turn, 4, g_turn), std::copy_n(late->head, 3, g_headAt);
        g_placed = false;
        PlaceEye(0, g_camera), PlaceEye(1, g_camera);
    }
    bool drawn = false;
    if (eyes && ready && ctx && g_haveCamera && g_count > 0) {
        for (int eye = 0; eye < 2; ++eye)
            if (!g_eye[eye])
                PlaceEye(eye, g_camera);
        ID3D11Texture2D* window = nullptr;
        if (SUCCEEDED(swap->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&window))) && window) {
            drawn = carddraw::Draw(ctx, window, g_items, g_count);
            window->Release();
            static double s_sum = 0.0, s_most = 0.0;
            static int s_frames = 0;
            const double took = (Now() - from) * 1e6;
            s_sum += took, s_most = (std::max)(s_most, took);
            if (++s_frames == 300)  // (once a run)
                Log("Cards: one up takes the processor %.0f us a frame on average, %.0f at the most (%d frames); drawn in both eyes %.2f m away, %.0f degrees across", s_sum / s_frames, s_most,
                    s_frames, g_place.distance, cardplace::kDegrees);
        }
    }
    // (Seen is what was drawn: not a card that stands behind the game's own blur, in a pause or with one flat view. A frame or two without it is nothing.)
    if (drawn && want >= 0 && g_fade.now.picture == want) {
        if (!g_came)
            Log("Cards: \"%s\" comes up (%s, %s; painted in %.2f s)", NameOf(g_was, g_drawnAs).c_str(), Of(g_drawnAs), g_seat ? "fixed to the seat" : "on foot", carddraw::PaintedIn(want));
        g_came = true, g_upFor += dt;
    }
    if (drawn)
        g_drawnAt = from;
    g_notDrawn = drawn || want < 0             ? ""
                 : skin::GamePaused()          ? "the game is paused"
                 : blurred                     ? "the game's picture is blurred"
                 : !eyes || !g_haveCamera      ? "a film, a flat view or no camera of the picture's"
                                               : "the window can't be drawn into as both eyes' pictures";
    const bool alive = g_fade.now.picture >= 0 || g_fade.old.picture >= 0;
    g_seen.store(alive && from - g_drawnAt < 0.3, std::memory_order_relaxed);
    if (ctx)
        ctx->Release();
    if (device)
        device->Release();
    g_placed = g_eye[0] = g_eye[1] = g_haveCamera = false;
    g_count = 0;
    if (g_want < 0 && !alive)
        g_up.store(false, std::memory_order_relaxed);
}

}  // namespace cardrun
