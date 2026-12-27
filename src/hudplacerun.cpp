#include "hudplacerun.h"

#include <windows.h>

#include <cmath>
#include <cstring>
#include <mutex>

#include "fullcamshare.h"
#include "log.h"
#include "nametags.h"
#include "overlay.h"
#include "views.h"

namespace hudplace {

namespace {
int WantsOf(const Words& w) { return (Draws(w) ? kWantsDraws : 0) | (Counts(w) ? kWantsCount : 0) | (Tags(w) ? kWantsTags : 0); }
}  // namespace
namespace detail {
std::atomic<int> g_wants{WantsOf(Words{})};
}

namespace {

std::mutex g_mutex;  // the words, the frame and what's kept from one to the next (the drawing thread's, but for a Present elsewhere)
Words g_words;
Play g_play;
std::atomic<uint32_t> g_frame{1};

// The HUD's own constants as they were last filled, by buffer: the first floats of each. The thread that fills them draws with them.
struct Upload {
    const void* resource;
    uint32_t frame;
    float head[kHeadFloats];
};
constexpr int kUploads = 8;
thread_local Upload t_uploads[kUploads] = {};
thread_local int t_nextUpload = 0;

// The tags as the game placed them: a ring, written by the game's thread.
constexpr int kTags = 256;
SRWLOCK g_tagLock = SRWLOCK_INIT;
Tag g_tags[kTags];
uint32_t g_tagCount = 0;
float g_tagWide = 0.0f, g_tagHigh = 0.0f;

// This frame.
Run g_run;
Env g_env;
Tag g_frameTags[kTags];
bool g_ready = false;       // g_env is this frame's
bool g_corner = false;      // a corner panel's draw came (left out or not)
bool g_lastCorner = false;  // ... in the last frame
struct { int panel; float x, y; } g_wordsMask{-1, 0.0f, 0.0f};  // the words' own mask, this frame's (Env::maskPanel the last one's)
struct { bool is; float y; } g_middleBox{false, 0.0f};         // the middle's words' own box, this frame's (Env::box the last one's)
float g_eyePixels = 0.0f;   // an eye's, at the last draw asked about
eyefx::Rect g_boxes[4];
bool g_haveBox[2] = {};
uint32_t g_placed = 0, g_out = 0;
nametags::Tag g_name;       // the last tag of a man's or a vehicle's drawn
int g_nameDraws = 0;        // draws since, itself among them (0 none yet)

// From frame to frame.
Corner g_corners[2], g_cornersNext[2];
int g_kept[kPanels + 2];  // each panel's share of its depth in pixels, a marker's, a held tag's
bool g_keptSet = false;
float g_aim[3] = {};
ULONGLONG g_aimAt = 0;

// For the log.
uint32_t g_names[4] = {};  // the men's and the vehicles' tags: their triangles placed, their texts, out of the eyes' pictures, too old
uint32_t g_draws[8] = {}, g_heldDraws = 0, g_unread = 0, g_refused = 0;
ULONGLONG g_loggedAt = 0;
uint32_t g_tagsAtLog = 0;
double g_apartSum = 0.0, g_apartMost = 0.0;
uint32_t g_apart = 0;
int g_sayTag = 0, g_sayFlat = 0;

const char* const kWhatName[] = {"as before", "corner panel", "hit indicator", "marker", "tag", "flat", "left out", "the game's words"};

void SayPanels() {
    char line[512] = "";
    size_t used = 0;
    for (int i = 0; i < kPanels && used + 1 < sizeof(line); ++i) {
        const Spot s = SpotOf(g_words, i);
        const int n = std::snprintf(line + used, sizeof(line) - used, "%s%s %.1f %.1f %.2f %.1f", used ? "; " : "", kPanelName[i], s.across, s.up, s.size, s.depth);
        if (n < 0)
            break;
        used = std::min(sizeof(line) - 1, used + static_cast<size_t>(n));
    }
    Log("HUD place: the panels (degrees across and up, size, metres): %s", line);
}

// The frame's own: the eyes, the head, the gun's aim, the tags of the last moments. Once, at its first draw that asks.
void Prepare(float eyePixels) {
    g_ready = true;
    g_env.words = g_words;
    g_env.eyes = {};
    g_env.eyes.pixels = eyePixels;
    g_env.eyes.fov = views::RenderedFov();
    const float ipd = views::EyeOffset(1) - views::EyeOffset(0);
    g_env.eyes.ipd = ipd > 0.0f && ipd < 0.2f ? ipd : 0.0f;
    for (int e = 0; e < 2; ++e)
        if (!views::OffCentre(e, g_env.eyes.right[e], g_env.eyes.up[e]))
            g_env.eyes.right[e] = g_env.eyes.up[e] = 0.0f;
    g_env.tagsRead = g_play.tagsRead && g_words.markers > 0;
    g_env.onFoot = g_play.onFoot;
    g_env.qte = g_play.qte;
    g_env.corner[0] = g_corners[0], g_env.corner[1] = g_corners[1];
    const ULONGLONG now = GetTickCount64();
    views::BuiltCameras c;
    g_env.head.ok = views::LastCameras(c);
    if (g_env.head.ok) {
        std::memcpy(g_env.head.rows, c.headRows, sizeof(c.headRows));
        std::memcpy(g_env.head.eye, c.headEye, sizeof(c.headEye));
        for (int k = 0; c.zoom > 1.0f && k < 6; ++k)
            g_env.head.rows[k] *= c.zoom;  // (the tank's own zoom: a thing in the world stands that much further off the middle, as far away as it is)
        if (!c.rowsStale) {
            for (int k = 0; k < 3; ++k)
                g_aim[k] = -c.gameRows[6 + k];
            g_aimAt = now;
        }
    }
    for (int k = 0; k < 6; ++k)
        g_env.head.rows[k] *= fullcamshare::Times();  // (the drone's view enlarged, fullcam.h: a thing of the world stands that much further off its middle)
    g_env.aimKnown = g_env.head.ok && g_aimAt && now - g_aimAt < 250;
    if (g_env.aimKnown) {
        const float p[3] = {c.headEye[0] + g_aim[0], c.headEye[1] + g_aim[1], c.headEye[2] + g_aim[2]};
        From(g_env.head, p, g_env.aim);
    }
    // The tags, the newest first.
    g_env.tags = g_frameTags;
    g_env.tagCount = 0;
    if (!g_play.tagsRead || g_words.markers <= 0)
        return;
    AcquireSRWLockShared(&g_tagLock);
    const uint32_t tick = GetTickCount();  // (under the lock: no tag of the list is newer)
    const uint32_t have = std::min<uint32_t>(g_tagCount, kTags);
    for (uint32_t i = 0; i < have; ++i) {
        const Tag& t = g_tags[(g_tagCount - 1 - i) % kTags];
        if (!Fresh(tick, t.at, kTagFreshMs))
            break;
        g_frameTags[g_env.tagCount++] = t;
    }
    ReleaseSRWLockShared(&g_tagLock);
}

// "hudlog 1": a flat draw nothing was found for, each once, with the nearest tag there was.
void SayFlat(const Seen& s, What what) {
    static uint32_t s_said[64] = {};
    static int s_count = 0;
    if (s_count >= 64)
        return;
    const auto grid = [](float v) { return static_cast<uint32_t>(static_cast<int>(std::lround(std::clamp(v, -4.0f, 4.0f) * 25.0f)) + 256); };
    uint32_t h = static_cast<uint32_t>(s.ps) ^ (static_cast<uint32_t>(s.width) << 16 | static_cast<uint32_t>(s.height));
    h = (h * 16777619u) ^ grid(s.clip.x), h = (h * 16777619u) ^ grid(s.clip.y);
    for (int i = 0; i < s_count; ++i)
        if (s_said[i] == h)
            return;
    s_said[s_count++] = h;
    int nearest = -1;
    float best = 1e9f;
    for (int i = 0; i < g_env.tagCount; ++i) {
        const float d = std::hypot(g_frameTags[i].n1[0] - s.clip.x, g_frameTags[i].n1[1] - s.clip.y);
        if (d < best)
            nearest = i, best = d;
    }
    char tag[128] = "no tag read";
    if (nearest >= 0)
        std::snprintf(tag, sizeof(tag), "the nearest of %d tags at (%.4f, %.4f), its point at (%.4f, %.4f)%s", g_env.tagCount, g_frameTags[nearest].n1[0], g_frameTags[nearest].n1[1],
                      g_frameTags[nearest].n0[0], g_frameTags[nearest].n0[1], g_frameTags[nearest].edge ? ", at the edge" : "");
    Log("HUD place: a %s draw of %u at (%.4f, %.4f), PS %016llx, texture %dx%d format %d; %s", kWhatName[static_cast<int>(what)], s.count, s.clip.x, s.clip.y,
        static_cast<unsigned long long>(s.ps), s.width, s.height, s.format, tag);
}

// "hudlog 1": where a tag's point is by the layout, by the game's own camera and by the head's: which of them the game placed it with.
void SayTag(const Tag& t) {
    views::BuiltCameras c;
    if (t.edge || g_sayTag <= 0 || !views::LastCameras(c))
        return;
    --g_sayTag;
    const auto in = [&](const float* rows, const float* eye, float tanAcross, float tanUp, float* out) {
        Head h;
        std::memcpy(h.rows, rows, sizeof(h.rows));
        std::memcpy(h.eye, eye, sizeof(h.eye));
        float v[3];
        From(h, t.p, v);
        out[0] = v[2] > 0.01f ? v[0] / v[2] / tanAcross : 9.0f, out[1] = v[2] > 0.01f ? v[1] / v[2] / tanUp : 9.0f;
        return std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    };
    const float up = std::tan(0.5f * c.gameFov), eyeUp = std::tan(0.5f * c.eyeFov);
    float game[2], head[2];
    in(c.gameRows, c.gameEye, up * c.gameAspect, up, game);
    const float away = in(c.headRows, c.headEye, eyeUp * c.eyeAspect, eyeUp, head);
    Log("HUD place: tag %08X %.1f m away: the layout has its point at (%.4f, %.4f) and its origin at (%.4f, %.4f); the game's camera%s would at (%.4f, %.4f), the "
        "head's at (%.4f, %.4f)",
        t.id, away, t.n0[0], t.n0[1], t.n1[0], t.n1[1], c.rowsStale ? " (its rows not read this build)" : "", game[0], game[1], head[0], head[1]);
}

// Each kind of the game's own words the first time it comes, and again once it hasn't for a minute.
void SayWords(int panel, const Seen& s) {
    static ULONGLONG s_at[kPanels] = {};
    const ULONGLONG now = GetTickCount64(), was = s_at[panel];
    s_at[panel] = now;
    if (was && now - was < 60000)
        return;
    const Spot spot = SpotOf(g_words, panel);
    Log("HUD place: the game's words (%s) from the layout's (%.3f, %.3f), turned %.2f %.2f: on their panel %.0f degrees across and %.0f up",
        panel == kCard ? "a name card or a message" : panel == kTips ? "a tip" : "an objective", s.clip.x, s.clip.y, s.clip.m[2], s.clip.m[6], spot.across, spot.up);
}

void SayNumbers(ULONGLONG now) {
    if (!g_loggedAt)
        g_loggedAt = now;
    if (now - g_loggedAt < 10000)
        return;
    g_loggedAt = now;
    AcquireSRWLockShared(&g_tagLock);
    const uint32_t tags = g_tagCount;
    const float wide = g_tagWide, high = g_tagHigh;
    ReleaseSRWLockShared(&g_tagLock);
    Log("HUD place: the last 10 s: %u draws of the corner panels, %u left out, %u of the game's words (card, tips, objectives), %u of tags (%u held at the view's edge), %u of markers with no tag, %u of the hit indicator, %u flat ones "
        "(%u left as before); %u constants not seen, %u viewports refused; %u tags placed by the game, its layout %.0f x %.0f; a tag's draw %.5f of the layout from "
        "where the tag was read, %.5f at most",
        g_draws[static_cast<int>(What::kPanel)], g_draws[static_cast<int>(What::kOut)], g_draws[static_cast<int>(What::kWords)], g_draws[static_cast<int>(What::kTag)], g_heldDraws, g_draws[static_cast<int>(What::kMarker)],
        g_draws[static_cast<int>(What::kHit)], g_draws[static_cast<int>(What::kFlat)], g_sayFlat, g_unread, g_refused, tags - g_tagsAtLog, wide, high,
        g_apart ? g_apartSum / g_apart : 0.0, g_apartMost);
    if (g_names[0] + g_names[1] + g_names[2] + g_names[3])
        Log("Names on the men: the last 10 s: %u triangles and %u names drawn, each at its own place in both eyes; %u out of the eyes' pictures, %u under a menu or too old", g_names[0], g_names[1],
            g_names[2], g_names[3]);
    std::memset(g_names, 0, sizeof(g_names));
    std::memset(g_draws, 0, sizeof(g_draws));
    g_heldDraws = g_unread = g_refused = g_apart = 0;
    g_sayFlat = 0;
    g_apartSum = g_apartMost = 0.0;
    g_tagsAtLog = tags;
    g_sayTag = 3;
}

// What the draws come to, said when it starts and when it stops for a while (a menu, a scene, a death): not each time in a row.
std::atomic<ULONGLONG> g_seenAt{0};  // the last frame with a piece of the HUD placed (0: none yet)

void SayState(ULONGLONG now, bool placed, float eyePixels) {
    static bool s_on = false;
    static ULONGLONG s_seenAt = 0, s_saidAt = 0;
    if (placed)
        s_seenAt = now, g_seenAt.store(now, std::memory_order_relaxed);
    const bool on = placed || (s_on && now - s_seenAt < 2000);
    if (on == s_on || (s_saidAt && now - s_saidAt < 5000))
        return;
    s_on = on, s_saidAt = now;
    if (on)
        Log("HUD place: the HUD's pieces placed one by one from here: %u draws this frame, %u of the corner panels left out%s, an eye %.0f px over %.1f degrees, eyes %.1f mm "
            "apart, tags %s",
            g_placed, g_out, Corners(g_words) ? "" : " (weapon.txt gamehud 1 shows them)", eyePixels, views::RenderedFov() / kDegree,
            (views::EyeOffset(1) - views::EyeOffset(0)) * 1000.0f, g_play.tagsRead ? "read" : "not read (markers far away where the layout has them)");
    else
        Log("HUD place: nothing placed for 2 s (%s): the HUD as before meanwhile", g_play.jet ? "the jet" : g_play.scene ? "a scripted scene" : "a menu, a loading screen or no HUD");
}

// A tag of the game's on its man or vehicle (nametags.h): placed at its own place in each eye whatever else goes on (a scene, a seat, a blur), or not drawn. False: no draw of one.
bool PlaceName(const Seen& s, float eyePixels, bool menu, Pair& out) {
    const int mark = nametags::MarkOf(s.clip.m);
    if (mark > 0) {
        if (!nametags::g_board.Take(mark, GetTickCount(), g_name))
            g_name.kind = nametags::Kind::kNone;  // (too old: neither it nor its text)
        g_nameDraws = 1;
    } else if (!g_nameDraws || ++g_nameDraws > nametags::kTextDraws + 1 || s.ps != kTextPs || s.clip.tilted || !nametags::GoesWith(g_name, s.clip.x, s.clip.y)) {
        if (s.ps != kTextPs)
            g_nameDraws = 0;  // (his name comes right after his triangle: a text after anything else, a marker's word, is that's)
        return false;
    }
    g_run.identity = g_run.marker = false;
    g_run.panel = g_run.wording = -1;
    if (!g_ready)
        Prepare(eyePixels);
    out.what = What::kOut;
    out.panel = kRest;
    if (g_name.kind == nametags::Kind::kNone || menu || !g_env.head.ok) {
        ++g_names[3];
        return true;
    }
    float v[3];
    From(g_env.head, g_name.p, v);
    Placed at;
    at.x0 = g_name.n0[0], at.y0 = g_name.n0[1];
    at.size = FlatSize(g_words.nameSize, g_env.eyes);
    at.aim = g_name.edge ? AimAt(g_env.head, g_env.eyes.ipd, g_name.p, EdgeOf(g_words.edgeDeg, g_env.eyes), g_words.edgeDepth)  // (one the game itself holds at its picture's edge: at the view's, as a marker)
                         : AimAt(g_env.head, g_env.eyes.ipd, g_name.p, 1000.0f, 0.0f);                      // (never held there: past it, it's out of the picture)
    at.whole = !at.aim.each;
    if ((!g_name.edge && nametags::Hidden(v, std::tan(0.5f * g_env.eyes.fov))) || !Viewports(g_env.eyes, at, at.aim.each ? 0 : eyefx::HudShiftKept(eyefx::HudDisparity(g_env.eyes.ipd, eyePixels, g_env.eyes.fov, at.aim.depth), -1), out.eye)) {
        ++g_names[2];
        return true;
    }
    out.what = What::kTag;
    ++g_names[mark > 0 ? 0 : 1];
    ++g_placed;
    return true;
}

const float* Uploaded(const void* resource) {
    const uint32_t frame = g_frame.load(std::memory_order_relaxed);
    for (const Upload& u : t_uploads)
        if (u.resource == resource && u.frame == frame)
            return u.head;
    return nullptr;
}

}  // namespace

Words CurrentWords() {
    std::lock_guard lock(g_mutex);
    return g_words;
}

bool HudGone(unsigned ms) {
    const ULONGLONG at = g_seenAt.load(std::memory_order_relaxed);
    return On() && at && GetTickCount64() - at > ms;
}

void SetWords(const Words& w) {
    std::lock_guard lock(g_mutex);
    const bool was = Draws(g_words) || Counts(g_words), on = Draws(w) || Counts(w);
    static char s_bad[sizeof(w.bad)] = "";
    if (std::strcmp(s_bad, w.bad) != 0) {
        std::memcpy(s_bad, w.bad, sizeof(s_bad));
        if (w.bad[0])
            Log("HUD place: %s: left as it was", w.bad);
    }
    const auto differs = [&] {
        if (w.panels != g_words.panels || w.markers != g_words.markers || w.count != g_words.count || w.markerSize != g_words.markerSize || w.edgeDeg != g_words.edgeDeg ||
            w.edgeDepth != g_words.edgeDepth || w.nameSize != g_words.nameSize || std::memcmp(w.fit, g_words.fit, sizeof(w.fit)) != 0 || Corners(w) != Corners(g_words) || Names(w) != Names(g_words))
            return true;
        for (int i = 0; i < kPanels; ++i) {
            const Spot a = SpotOf(w, i), b = SpotOf(g_words, i);
            if (std::memcmp(&a, &b, sizeof(a)) != 0)
                return true;
        }
        return false;
    };
    static bool s_said = false;  // (on from the start: said once all the same)
    const bool changed = on && (!was || !s_said || differs());
    s_said = true;
    g_words = w;
    if (!g_keptSet || changed) {
        for (int& k : g_kept)
            k = -1;
        g_keptSet = true;
    }
    detail::g_wants.store(WantsOf(w), std::memory_order_relaxed);
    if (on != was || changed)
        Log("HUD place: %s", on ? "on" : "off, the HUD as the game lays it out (weapon.txt hudplace 0)");
    if (changed) {
        Log("HUD place: panels %s, markers %s (size %.2f, held %.0f degrees across and %.0f up and down, %.1f m: 0 its own distance), the ammo count %s", w.panels == 2 ? "by the second table" : w.panels ? "on" : "as before",
            w.markers ? "each at its own place" : "as before", w.markerSize, w.edgeDeg, kEdgeUp * w.edgeDeg, w.edgeDepth, w.count ? "the rounds in the gun" : "the game's own");
        Log("HUD place: the game's own HUD: the corner panels %s, the squad's names %s, the objectives' words %s (weapon.txt gamehud 1 shows it all, hudcorners 1, hudnames 1 and "
            "hudgoals 1 one of them)", Corners(w) ? "shown" : "left out", Names(w) ? "shown" : "left out", Goals(w) ? "shown" : "left out");
        if (w.panels)
            SayPanels();
    }
}

void SetPlay(const Play& p) {
    std::lock_guard lock(g_mutex);
    g_play = p;
}

void AddTag(const Tag& t, float wide, float high) {
    AcquireSRWLockExclusive(&g_tagLock);
    g_tags[g_tagCount % kTags] = t;
    ++g_tagCount;
    g_tagWide = wide, g_tagHigh = high;
    ReleaseSRWLockExclusive(&g_tagLock);
}

void NoteUpload(const void* resource, const void* data, uint32_t size, bool fresh) {
    if (!On() || size != kBlockBytes || !fresh || !data || !resource || overlay::EyePicturesSoFar() != 2)
        return;
    Upload* u = nullptr;
    for (Upload& e : t_uploads)
        if (e.resource == resource)
            u = &e;
    if (!u) {
        u = &t_uploads[t_nextUpload];
        t_nextUpload = (t_nextUpload + 1) % kUploads;
    }
    u->resource = resource;
    u->frame = g_frame.load(std::memory_order_relaxed);
    std::memcpy(u->head, data, sizeof(u->head));
}

void NewFrame() {
    if (!On() && !g_ready && !g_lastCorner)
        return;
    std::lock_guard lock(g_mutex);
    const ULONGLONG now = GetTickCount64();
    if (On()) {
        SayState(now, g_placed + g_out > 0, g_eyePixels);
        if (g_words.log)
            SayNumbers(now);
    }
    g_frame.fetch_add(1, std::memory_order_relaxed);
    g_run.Start();
    g_nameDraws = 0;
    g_env.maskPanel = g_wordsMask.panel, g_env.maskX = g_wordsMask.x, g_env.maskY = g_wordsMask.y;
    g_wordsMask.panel = -1;
    g_env.box = g_middleBox.is, g_env.boxY = g_middleBox.y;
    g_middleBox.is = false;
    g_ready = false;
    g_lastCorner = g_corner && On();
    g_corner = false;
    g_haveBox[0] = g_haveBox[1] = false;
    g_placed = g_out = 0;
    for (int i = 0; i < 2; ++i)
        g_corners[i] = g_cornersNext[i];
}

bool Place(ID3D11DeviceContext* ctx, uint64_t ps, uint32_t count, float eyePixels, int blurred, bool soldier, TextureFn texture, Pair& out) {
    if (!On())
        return false;
    std::lock_guard lock(g_mutex);
    const Gate gate = MayPlace(g_play, blurred, soldier, g_lastCorner);
    const bool leaves = LeavesCorners(g_words, g_play);
    if (gate == Gate::kNo && !leaves && !g_play.jet && !nametags::g_shown.load(std::memory_order_relaxed))  // (a man's or a vehicle's tag is placed or left out whatever else is)
        return false;
    ID3D11Buffer* constants = nullptr;
    ctx->VSGetConstantBuffers(0, 1, &constants);
    const float* head = constants ? Uploaded(constants) : nullptr;
    if (constants)
        constants->Release();
    if (!head) {
        ++g_unread;
        return false;
    }
    Seen s;
    s.ps = ps;
    s.count = count;
    if (!ReadClip(head, s.clip))
        return false;
    g_eyePixels = eyePixels;
    if (PlaceName(s, eyePixels, blurred >= 2 && soldier && !g_lastCorner && !g_play.seatPlay, out))
        return true;
    const int corner = CornerOf(s);
    if (leaves && corner >= 0 && WordsMask(s, g_env, g_run) < 0) {
        g_corner = true;
        g_run.wording = -1;
        ++g_out;
        ++g_draws[static_cast<int>(What::kOut)];
        out.what = What::kOut;
        out.panel = corner;
        return true;
    }
    const bool inJet = gate == Gate::kNo && g_play.jet;
    if (gate == Gate::kNo && !inJet)
        return false;
    if (s.clip.tilted)
        g_corner = g_corner || (corner >= 0 && gate != Gate::kSubtitles);
    else if ((gate == Gate::kAll || (inJet && BoxLike(s))) && texture) {
        DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;
        const uint32_t size = texture(ctx, &format);
        s.width = static_cast<int>(size >> 16), s.height = static_cast<int>(size & 0xFFFF), s.format = static_cast<int>(format);
    }
    if (!g_ready)
        Prepare(eyePixels);
    g_env.flat = gate == Gate::kAll || gate == Gate::kSubtitles;
    g_env.subtitles = gate == Gate::kSubtitles;
    const Decision d = inJet ? DecideInJet(s, g_env, g_run) : Decide(s, g_env, g_run);
    if (static bool s_said = false; !s_said && AboveMiddle(s.clip) && BoxLike(s) && s.width && !BoxAt(s))
        s_said = true, Log("HUD place: a box above the cross, at (%.3f %.3f), whose texture is %d by %d, format %d: not the game's message as known (128 by 64, 28), left as it is", s.clip.x,
                           s.clip.y, s.width, s.height, s.format);
    if (inJet && d.what == What::kAsBefore)
        return false;
    if (d.backdrop && NoteBackdrop(g_cornersNext[d.panel], d.panel, s.clip.x, s.clip.y) &&
        std::fabs(g_cornersNext[d.panel].dx) + std::fabs(g_cornersNext[d.panel].dy) > kBackdropMoved)
        Log("HUD place: the %s panel stands %.3f across and %.3f up of where it was measured: its anchor goes with it", kPanelName[d.panel], g_cornersNext[d.panel].dx,
            g_cornersNext[d.panel].dy);
    ++g_draws[static_cast<int>(d.what)];
    if (d.mask)
        g_wordsMask = {d.panel >= 0 ? d.panel : -1, s.clip.x, s.clip.y};
    if (d.box)
        g_middleBox = {true, s.clip.y};
    if (d.what == What::kWords)
        SayWords(d.panel, s);
    if (d.what == What::kWords && d.panel == kHints && !Goals(g_words)) {  // (an objective's words: the view stays empty of them, the pause menu has them)
        ++g_out;
        ++g_draws[static_cast<int>(What::kOut)];
        out.what = What::kOut;
        out.panel = d.panel;
        return true;
    }
    if (g_words.log) {
        if (d.what == What::kTag && d.tag >= 0) {
            const double apart = std::hypot(g_frameTags[d.tag].n1[0] - s.clip.x, g_frameTags[d.tag].n1[1] - s.clip.y);
            if (apart < 3.0 * kTagNear)  // (not a marker's triangle, held by its corner)
                g_apartSum += apart, g_apartMost = std::max(g_apartMost, apart), ++g_apart;
            SayTag(g_frameTags[d.tag]);
        } else if (d.what == What::kMarker || d.what == What::kFlat) {
            SayFlat(s, d.what);
        }
        if (d.what == What::kFlat && !Moves(d))
            ++g_sayFlat;
        if (d.what == What::kTag && d.at.aim.held)
            ++g_heldDraws;
    }
    if (!Moves(d))
        return false;
    int shift = 0;
    if (!d.at.aim.each) {
        int& kept = g_kept[d.what == What::kMarker ? kPanels : d.what == What::kTag ? kPanels + 1 : d.panel];
        shift = kept = eyefx::HudShiftKept(eyefx::HudDisparity(g_env.eyes.ipd, eyePixels, g_env.eyes.fov, d.at.aim.depth), kept);
    }
    if (!Viewports(g_env.eyes, d.at, shift, out.eye)) {
        ++g_refused;
        return false;
    }
    out.what = d.what;
    out.panel = d.panel;
    ++g_placed;
    if (s.clip.tilted && d.what == What::kPanel && !g_haveBox[d.panel]) {
        // The panel's own box: from the layout's edge in, the rows of both corner panels.
        const float side = d.panel == kAmmo ? 1.0f : -1.0f, dx = g_env.corner[d.panel].dx, dy = g_env.corner[d.panel].dy;
        const float outer = side * 1.02f + dx, inner = side * 0.84f + dx, top = -0.88f + dy, bottom = -1.02f + dy;
        for (int e = 0; e < 2; ++e) {
            const eyefx::Viewport& v = out.eye[e];
            const auto X = [&](float x) { return v.x + 0.5f * v.w * (1.0f + x); };
            const auto Y = [&](float y) { return v.y + 0.5f * v.h * (1.0f - y); };
            const eyefx::Rect box{static_cast<long>(std::floor(X(std::min(inner, outer)))), static_cast<long>(std::floor(Y(top))),
                                  static_cast<long>(std::ceil(X(std::max(inner, outer)))), static_cast<long>(std::ceil(Y(bottom)))};
            const long E = static_cast<long>(eyePixels);
            g_boxes[2 * d.panel + e] = eyefx::Intersect(box, {e * E, 0, (e + 1) * E, E});
        }
        g_haveBox[d.panel] = true;
    }
    return true;
}

int CornerBoxes(eyefx::Rect out[4]) {
    if (!On())
        return 0;
    std::lock_guard lock(g_mutex);
    int n = 0;
    for (int p = 0; p < 2; ++p)
        for (int e = 0; g_haveBox[p] && e < 2; ++e) {
            const eyefx::Rect& r = g_boxes[2 * p + e];
            if (r.right > r.left && r.bottom > r.top)
                out[n++] = r;
        }
    return n;
}

}  // namespace hudplace
