// The HUD's pieces placed one by one (src/hudplace.h, header only, as src/hudplacerun.cpp and src/hudgame.cpp run it), without the game: on the game's own
// draws as weapon.txt "tail" logged them (tools\testdata\hud_draws_1221.txt: three frames of play, the pause menu, its question box).
//   p1  what each recorded draw is: the ammo's, the compass's (its flat mask too), a marker's three, the whole-layout quads and the text after one as before
//   p2  the pause menu and its box: nothing placed; when anything may be: the soldier there or a corner panel in the last frame, no scene, no jet
//   p3  the ammo's and the compass's viewports to the pixel, the angles their boxes come to, a square kept square, an off-centre picture the same angles
//   p4  the depth's shares, held against a hair's change, the left eye's to the right
//   p5  numbers that are none, a viewport past Direct3D's bounds: as before
//   p6  the words: off with no line, each number, one out of reach, one word never taken for another; the wiring in src\skin.cpp
//   p7  the ammo count's rule; its way from the drawing thread to the game's; the wiring in src\xr_runtime.cpp and src\ammo.cpp
//   p8  the places src/hudgame.cpp hooks, in both builds (build\bf3_mem.exe, build\bf3_mem_20261210_update.exe; SKIP without them)
//   p9  a tag's point in each eye against a projection of the test's own, its distance by the two eyes, held at the view's edge, which draws are whose
//   p10 the flat pieces' panels
//   p11 a tag read from the game's numbers
//   p12 a corner panel that stands elsewhere in the layout (a window of another size)
//   p13 the view kept empty, no line at all: the corner panels' draws alone left out, a name put out of the picture, a walking man's marker about his newest place
//   p14 which of the game's tags are the squad's names, by their component's data type, in both images
//   p15 the game's words in the layout's corners (the name card, the tips, the objectives), told from the corner panels by how their movies turn them: placed, never left
//       out; the tips' mask with them; a quick-time event's prompt in a scene and in a seat
//   p16 where tools\selftest.ps1 looks for the corner panels
// Usage, from the project's folder: hudplacetest [folder of the images, default build]   (the exit code is the number of failed checks)

#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "../src/hudplace.h"

namespace {

namespace hp = hudplace;

int g_failed = 0, g_counted = 0, g_skipped = 0;

void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-4s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted;
    g_failed += !pass;
}

struct Draw {
    int index = 0;
    hp::Seen seen;
    float head[hp::kHeadFloats] = {};
    bool read = false;
};
std::map<std::string, std::vector<Draw>> g_frames;

bool ReadFrames() {
    std::ifstream in("tools\\testdata\\hud_draws_1221.txt");
    std::string line, name;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#')
            continue;
        std::istringstream s(line);
        if (line.rfind("frame ", 0) == 0) {
            std::string word;
            s >> word >> name;
            continue;
        }
        Draw d;
        std::string ps;
        s >> d.index >> d.seen.count >> ps >> d.seen.width >> d.seen.height >> d.seen.format;
        d.seen.ps = std::strtoull(ps.c_str(), nullptr, 16);
        int n = 0;
        std::string v;
        while (n < hp::kHeadFloats && s >> v)
            d.head[n++] = std::strtof(v.c_str(), nullptr);
        d.read = n == hp::kHeadFloats && hp::ReadClip(d.head, d.seen.clip);
        g_frames[name].push_back(d);
    }
    return !g_frames.empty();
}
const hp::Seen& Recorded(const char* frame, int index) {
    static const hp::Seen s_none;
    for (const Draw& d : g_frames[frame])
        if (d.index == index)
            return d.seen;
    return s_none;
}

constexpr float kFov = 105.88f * hp::kDegree;
hp::Env Plain() {
    hp::Env e;
    e.words.place = 1, e.words.game = 1;  // (the corner panels and the names shown: "gamehud 1"; the empty view: Empty)
    e.eyes = {2400.0f, kFov, 0.064f, {}, {}};
    e.onFoot = true;
    return e;
}
hp::Seen Flat(float x, float y, uint64_t ps = hp::kTextPs, uint32_t count = 72, int w = 1024, int h = 1024, int format = 61) {
    hp::Seen s;
    s.clip.m[0] = 2e-5f, s.clip.m[5] = -4e-5f, s.clip.m[10] = s.clip.m[15] = 1.0f;
    s.clip.m[3] = s.clip.x = x, s.clip.m[7] = s.clip.y = y;
    s.ps = ps, s.count = count, s.width = w, s.height = h, s.format = format;
    return s;
}

// How many of a frame's draws are each thing.
struct Tally {
    int ammo = 0, compass = 0, marker = 0, tag = 0, flat = 0, before = 0, moved = 0, unread = 0;
};
Tally Walk(const std::vector<Draw>& draws, const hp::Env& env, std::string* list = nullptr) {
    Tally t;
    hp::Run run;
    run.Start();
    for (const Draw& d : draws) {
        if (!d.read) {
            ++t.unread;
            continue;
        }
        const hp::Decision r = hp::Decide(d.seen, env, run);
        t.ammo += r.what == hp::What::kPanel && r.panel == hp::kAmmo;
        t.compass += r.what == hp::What::kPanel && r.panel == hp::kCompass;
        t.marker += r.what == hp::What::kMarker;
        t.tag += r.what == hp::What::kTag;
        t.flat += r.what == hp::What::kFlat;
        t.before += r.what == hp::What::kAsBefore;
        t.moved += hp::Moves(r);
        if (list && (r.what == hp::What::kAsBefore || r.what == hp::What::kFlat))
            *list += (list->empty() ? "" : " ") + std::to_string(d.index);
    }
    return t;
}

void Classes() {
    const hp::Env env = Plain();
    const struct {
        const char* name;
        int ammo, compass, marker, before;
    } want[] = {{"play", 19, 48, 3, 0}, {"comrades", 19, 40, 3, 0}, {"final", 16, 33, 0, 6}};
    for (const auto& w : want) {
        std::string list;
        const Tally t = Walk(g_frames[w.name], env, &list);
        char what[128];
        std::snprintf(what, sizeof(what), "the frame \"%s\": every draw told by its own numbers", w.name);
        Report("p1", what, t.ammo == w.ammo && t.compass == w.compass && t.marker == w.marker && t.before + t.flat == w.before && !t.unread,
               "ammo %d of %d, compass with its mask %d of %d, a marker's %d of %d, as before %d of %d (%s)", t.ammo, w.ammo, t.compass, w.compass, t.marker, w.marker,
               t.before + t.flat, w.before, list.c_str());
    }
    // The marker's three at one origin, each kept there.
    int off = 0, seen = 0;
    for (const char* name : {"play", "comrades"}) {
        hp::Run run;
        for (const Draw& d : g_frames[name]) {
            const hp::Decision r = hp::Decide(d.seen, env, run);
            if (r.what != hp::What::kMarker)
                continue;
            ++seen;
            eyefx::Viewport v[2];
            const bool ok = hp::Viewports(env.eyes, r.at, 1, v);
            const float x = v[0].x + 0.5f * v[0].w * (1.0f + d.seen.clip.x) - 1.0f, y = v[0].y + 0.5f * v[0].h * (1.0f - d.seen.clip.y);
            off += !ok || std::fabs(x - 1200.0f * (1.0f + d.seen.clip.x)) > 0.6f || std::fabs(y - 1200.0f * (1.0f - d.seen.clip.y)) > 0.6f ||
                   std::fabs(v[0].w - 2.0f * v[0].h) > 0.01f;
        }
    }
    Report("p1b", "a marker no tag was read for stays where the layout has it in each eye's square, its pixels square", seen == 6 && !off, "%d draws, %d elsewhere", seen, off);
    // A tilted thing elsewhere, or leaning another way: as before.
    hp::Run run;
    hp::Seen s = Recorded("play", 12);
    const hp::Decision was = hp::Decide(s, env, run);
    s.clip.y = 0.9f;
    const hp::Decision top = hp::Decide(s, env, run);
    s.clip.y = -0.97f, s.clip.m[2] = 0.05f;
    const hp::Decision other = hp::Decide(s, env, run);
    s.clip.m[2] = 0.564f, s.clip.m[15] = 1.0f;
    const hp::Decision close = hp::Decide(s, env, run);
    Report("p1c", "a tilted draw at the layout's top, one leaning no known way, one with no depth: as before",
           was.panel == hp::kAmmo && !hp::Moves(top) && !hp::Moves(other) && !hp::Moves(close), "the ammo's %s, %s %s %s", was.panel == hp::kAmmo ? "taken" : "NOT taken",
           hp::Moves(top) ? "MOVED" : "left", hp::Moves(other) ? "MOVED" : "left", hp::Moves(close) ? "MOVED" : "left");
    // Each part alone.
    hp::Env part = env;
    part.words.panels = 0;
    const Tally noPanels = Walk(g_frames["play"], part);
    part.words.panels = 1, part.words.markers = 0;
    const Tally noMarkers = Walk(g_frames["play"], part);
    Report("p1d", "\"hudpanels 0\" and \"hudmarkers 0\" leave theirs alone", noPanels.moved == 3 && noMarkers.moved == 67, "%d and %d of 70 moved", noPanels.moved, noMarkers.moved);
}

void When() {
    int moved = 0;
    for (const char* name : {"pause", "dialog"})
        for (int way = 0; way < 3; ++way) {  // (flat draws placed with the tags read never comes with the menu: its blur and the soldier, below)
            hp::Env env = Plain();
            env.flat = way == 1;
            env.tagsRead = way == 2;
            moved += Walk(g_frames[name], env).moved;
        }
    Report("p2", "the pause menu and its question box: nothing of them moved", moved == 0, "%d of %zu and %zu draws", moved, g_frames["pause"].size(), g_frames["dialog"].size());
    using hp::Gate;
    hp::Play play, jet, scene;
    jet.jet = true, scene.scene = true;
    const Gate calm = hp::MayPlace(play, 0, true, false), pause = hp::MayPlace(play, 2, true, false), one = hp::MayPlace(play, 1, true, false), fire = hp::MayPlace(play, 2, true, true);
    const Gate death = hp::MayPlace(play, 0, false, true), deathBlur = hp::MayPlace(play, 2, false, true), menu = hp::MayPlace(play, 2, false, false);
    hp::Play seat;
    seat.seatPlay = true;
    Report("p2s", "in a vehicle's seat under a fight's blur, no menu up: everything; blurred after a death there: as before", hp::MayPlace(seat, 2, true, false) == Gate::kAll && hp::MayPlace(seat, 2, false, false) == Gate::kNo,
           "%d %d", int(hp::MayPlace(seat, 2, true, false)), int(hp::MayPlace(seat, 2, false, false)));
    const Gate inJet = hp::MayPlace(jet, 0, true, true), inScene = hp::MayPlace(scene, 0, true, true);
    Report("p2b", "when: play all of it, blurred after a frame with a corner panel too (a heavy suppression), after one with none the turned alone (the menu), after a death on, no soldier and no panel none, a scene the subtitles alone (none under the menu's blur), the jet none",
           calm == Gate::kAll && pause == Gate::kTilted && one == Gate::kAll && fire == Gate::kAll && death == Gate::kAll && deathBlur == Gate::kAll && menu == Gate::kNo && inJet == Gate::kNo &&
               inScene == Gate::kSubtitles && hp::MayPlace(scene, 0, false, false) == Gate::kSubtitles && hp::MayPlace(scene, 2, true, true) == Gate::kNo,
           "%d %d %d %d; %d %d; %d; %d %d", int(calm), int(pause), int(one), int(fire), int(death), int(deathBlur), int(menu), int(inJet), int(inScene));
    // A death with the HUD still drawn, then the main menu: placed to the HUD's last frame, let go within one.
    bool last = false;
    std::string line;
    const struct {
        const char* frame;
        bool soldier;
        int blur, frames;
    } story[] = {{"play", true, 0, 3}, {"play", false, 0, 5}, {"pause", false, 2, 3}, {"play", false, 0, 2}, {"play", true, 0, 1}};
    for (const auto& s : story)
        for (int i = 0; i < s.frames; ++i) {
            const Gate g = hp::MayPlace(play, s.blur, s.soldier, last);
            int placed = 0;
            bool corner = false;
            if (g != Gate::kNo) {
                hp::Env env = Plain();
                env.flat = g == Gate::kAll;
                placed = Walk(g_frames[s.frame], env).moved;
                for (const Draw& d : g_frames[s.frame])
                    corner |= d.seen.clip.tilted;
            }
            last = corner;
            line += placed ? 'P' : '-';
        }
    // Alive: calm, five frames both pictures blurred by a suppression, calm, the pause menu, calm. The corner panels come but are left out (no line at all).
    const struct {
        const char* frame;
        int blur, frames;
    } fight[] = {{"play", 0, 2}, {"play", 2, 5}, {"play", 0, 1}, {"pause", 2, 4}, {"play", 0, 2}};
    std::string shown;
    bool had = false;
    for (const auto& f : fight)
        for (int i = 0; i < f.frames; ++i) {
            hp::Env env = Plain();
            env.words = hp::Words{};
            env.tagsRead = true;
            env.flat = hp::MayPlace(play, f.blur, true, had) == Gate::kAll;
            const Tally t = Walk(g_frames[f.frame], env);
            had = false;
            for (const Draw& d : g_frames[f.frame])
                had |= d.seen.clip.tilted && hp::CornerOf(d.seen) >= 0;
            hp::Run run;
            const bool line = hp::Moves(hp::Decide(Flat(-0.094f, -0.904f), env, run));  // (a subtitle in the same frame)
            shown += f.frame == std::string("pause") ? (t.moved ? 'M' : '-') : t.marker == 3 && line ? 'P' : 'n';
        }
    Report("p2d", "alive, a suppression's blur over five frames, the pause menu: the marker and a subtitle stay on their places under fire, nothing of the menu moves, its first frame neither", shown == "PPPPPPPP----PP",
           "%s", shown.c_str());
    Report("p2c", "three frames alive, five after a death, the menu, the HUD with no soldier again, alive: placed while the HUD goes on, never in the menu", line == "PPPPPPPP-----P", "%s",
           line.c_str());
}

float Across(const hp::Eyes& e, float px, int eye) {
    return std::atan(((px - eye * e.pixels + e.right[eye] * e.pixels) / (0.5f * e.pixels) - 1.0f) * std::tan(0.5f * e.fov)) / hp::kDegree;
}
float Up(const hp::Eyes& e, float px, int eye) {
    return -std::atan(((px - e.up[eye] * e.pixels) / (0.5f * e.pixels) - 1.0f) * std::tan(0.5f * e.fov)) / hp::kDegree;
}
float X(const eyefx::Viewport& v, float x) { return v.x + 0.5f * v.w * (1.0f + x); }
float Y(const eyefx::Viewport& v, float y) { return v.y + 0.5f * v.h * (1.0f - y); }

void Places() {
    const hp::Env env = Plain();
    eyefx::Viewport ammo[2], compass[2];
    const hp::Spot a = hp::SpotOf(env.words, hp::kAmmo), c = hp::SpotOf(env.words, hp::kCompass);
    const bool ok = hp::Viewports(env.eyes, hp::OnPanel(a, a.size), 0, ammo) && hp::Viewports(env.eyes, hp::OnPanel(c, c.size), 0, compass);
    Report("p3", "the ammo's viewport and the compass's to the pixel (an eye 2400 px over 105.88 degrees)",
           ok && ammo[0].x == -2223 && ammo[0].y == -413 && ammo[0].w == 3840 && ammo[0].h == 1920 && compass[0].x == 781 && compass[0].y == -414 && ammo[1].x == 177 &&
               compass[1].x == 3181,
           "%.0f %.0f %.0fx%.0f, the right eye's at %.0f; %.0f %.0f, %.0f", ammo[0].x, ammo[0].y, ammo[0].w, ammo[0].h, ammo[1].x, compass[0].x, compass[0].y, compass[1].x);
    const float l = Across(env.eyes, X(ammo[0], 0.919f), 0), r = Across(env.eyes, X(ammo[0], 0.998f), 0), t = Up(env.eyes, Y(ammo[0], -0.939f), 0),
                b = Up(env.eyes, Y(ammo[0], -1.0f), 0);
    Report("p3b", "the ammo's own box inside the middle 60 degrees", std::fabs(l - 16.1f) < 0.2f && std::fabs(r - 24.5f) < 0.2f && std::fabs(t + 15.3f) < 0.2f && std::fabs(b + 18.7f) < 0.2f,
           "%.1f to %.1f across, %.1f to %.1f up", l, r, t, b);
    Report("p3c", "a square of the window's stays one", ammo[0].w == 2 * ammo[0].h && compass[0].w == 2 * compass[0].h, "%.0f to %.0f", ammo[0].w, ammo[0].h);
    hp::Eyes off = env.eyes;
    off.right[0] = -0.05f, off.right[1] = 0.05f, off.up[0] = off.up[1] = -0.04f;
    eyefx::Viewport moved[2];
    hp::Viewports(off, hp::OnPanel(a, a.size), 0, moved);
    float worst = 0.0f;
    for (int e = 0; e < 2; ++e)
        worst = std::max({worst, std::fabs(Across(off, X(moved[e], a.x0), e) - a.across), std::fabs(Up(off, Y(moved[e], a.y0), e) - a.up)});
    Report("p3d", "an eye's picture off its middle: the same angles", worst < 0.05f && moved[0].x != ammo[0].x, "%.3f degrees off at most", worst);
    float farAcross = 0.0f, farUp = 0.0f;
    for (int table = 0; table < 2; ++table)
        for (int p = 0; p < hp::kPanels; ++p)
            farAcross = std::max(farAcross, std::fabs(hp::kTable[table][p].across)), farUp = std::max(farUp, std::fabs(hp::kTable[table][p].up));
    Report("p3e", "both tables' panels within 25 degrees of the middle across and 22 up and down", farAcross < 25.0f && farUp < 22.0f, "%.1f and %.1f at most", farAcross, farUp);
    // A flat piece keeps its angle whatever the eye's pixels (the game draws it by the pixel).
    const auto angle = [](float eye) { return std::atan(hp::FlatSize(1.0f, eye) * 20.0f / (0.5f * eye) * std::tan(0.5f * kFov)) / hp::kDegree; };
    Report("p3f", "a flat piece of 20 pixels the same angle on eyes of 1800, 2400 and 3600 px", std::fabs(angle(1800) - angle(2400)) < 1e-3f && std::fabs(angle(3600) - angle(2400)) < 1e-3f,
           "%.3f %.3f %.3f degrees", angle(1800), angle(2400), angle(3600));
    // Made wider for its lens (lensfitrun.h: 2752 px over 113.3 degrees), the same size as in the 2400 over 105.9; a zoomed view's as it was.
    const auto inEye = [](float pixels, float degrees) {
        hp::Eyes e;
        e.pixels = pixels, e.fov = degrees * hp::kDegree;
        return e;
    };
    const float before = hp::FlatSize(1.0f, inEye(2400.0f, 105.88573f)), wider = hp::FlatSize(1.0f, inEye(2752.0f, 113.2733f)), panel = 2752.0f * hp::LayoutSize(1.0f, inEye(2752.0f, 113.2733f));
    Report("p3h", "in a picture made wider for its lens a flat piece and a corner panel as many pixels as before; zoomed as it was",
           std::fabs(before - 1.0f) < 1e-4f && std::fabs(wider - 1.0f) < 2e-3f && std::fabs(panel - 2400.0f) < 5.0f && hp::FlatSize(1.0f, inEye(2400.0f, 12.0f)) == 1.0f, "%.4f %.4f, %.1f px", before, wider, panel);
    // A scissor rectangle of the game's follows, outward to whole pixels.
    const eyefx::Viewport window{0, 0, 4800, 2400}, eye{0, 0, 2400, 2400};
    const eyefx::Rect r1 = hp::PlaceRect({4560, 2340, 4700, 2380}, window, ammo[0]), r2 = hp::PlaceRect({2280, 2340, 2350, 2380}, eye, ammo[0]);
    Report("p3g", "the game's scissor rectangle placed with its draw, set over the window or over an eye",
           r1.left == 1425 && r1.right == 1537 && r1.top == 1459 && r1.bottom == 1491 && std::memcmp(&r1, &r2, sizeof(r1)) == 0, "%ld-%ld x %ld-%ld and %ld-%ld x %ld-%ld", r1.left,
           r1.right, r1.top, r1.bottom, r2.left, r2.right, r2.top, r2.bottom);
}

void Depths() {
    const hp::Eyes e = Plain().eyes;
    const float at[4] = {2.0f, 2.5f, 3.0f, 30.0f}, want[4] = {14.5f, 11.6f, 9.7f, 1.0f};
    float got[4];
    bool right = true;
    for (int i = 0; i < 4; ++i)
        got[i] = 0.5f * eyefx::HudDisparity(e.ipd, e.pixels, e.fov, at[i]), right &= std::fabs(got[i] - want[i]) < 0.06f;
    Report("p4", "each eye's share at 2, 2.5, 3 and 30 m", right, "%.2f %.2f %.2f %.2f px", got[0], got[1], got[2], got[3]);
    int kept = -1, changes = 0;
    for (int i = 0; i < 200; ++i) {
        const int now = eyefx::HudShiftKept(eyefx::HudDisparity(e.ipd + (i % 2 ? 1e-5f : -1e-5f), e.pixels, e.fov, 2.0f), kept);
        changes += kept >= 0 && now != kept;
        kept = now;
    }
    eyefx::Viewport v[2], none[2];
    const hp::Spot a = hp::kTable[0][hp::kAmmo];
    hp::Viewports(e, hp::OnPanel(a, a.size), kept, v), hp::Viewports(e, hp::OnPanel(a, a.size), 0, none);
    Report("p4b", "held against an eye distance read a hair either way; the left eye's to the right, the right eye's to the left",
           changes == 0 && kept > 0 && v[0].x - none[0].x == kept && v[1].x - none[1].x == -kept, "%d changes, %d px: %+.0f and %+.0f", changes, kept, v[0].x - none[0].x,
           v[1].x - none[1].x);
}

void Broken() {
    float cb[hp::kHeadFloats] = {};
    hp::Clip c;
    const bool zero = hp::ReadClip(cb, c);
    std::memcpy(cb, g_frames["play"][0].head, sizeof(cb));
    const bool good = hp::ReadClip(cb, c);
    cb[7] = std::nanf("");
    const bool nan = hp::ReadClip(cb, c);
    cb[7] = INFINITY;
    const bool inf = hp::ReadClip(cb, c);
    std::memcpy(cb, g_frames["play"][0].head, sizeof(cb));
    cb[0] = std::nanf("");
    const bool front = hp::ReadClip(cb, c);
    Report("p5", "a matrix of zeros, one with a number that is none: not read; the floats before it never looked at", !zero && good && !nan && !inf && front, "%d %d %d %d %d", zero, good,
           nan, inf, front);
    eyefx::Viewport v[2];
    hp::Placed p;
    p.size = 2.0f;
    hp::Eyes e = Plain().eyes;
    const bool fine = hp::Viewports(e, p, 0, v);
    p.x0 = 40.0f;
    const bool past = hp::Viewports(e, p, 0, v);
    p.x0 = 0.0f, p.aim.across[1] = std::nanf("");
    const bool lost = hp::Viewports(e, p, 0, v);
    p.aim.across[1] = 0.0f, e.fov = 0.0f;
    const bool blind = hp::Viewports(e, p, 0, v);
    e = Plain().eyes, e.pixels = 0.0f;
    const bool small = hp::Viewports(e, p, 0, v);
    Report("p5b", "a viewport past Direct3D's bounds, an angle or a picture that is none: refused", fine && !past && !lost && !blind && !small, "%d; %d %d %d %d", fine, past, lost, blind,
           small);
}

hp::Words ReadLines(std::initializer_list<const char*> lines) {
    hp::Words w;
    for (const char* l : lines)
        hp::ReadLine(l, w);
    return w;
}

void WordsRead() {
    const hp::Words none, on = ReadLines({"hudplace 1"}), alone = ReadLines({"  hudplace\r"}), off = ReadLines({"hudplace 1", "hudplace 0"});
    Report("p6", "on with no line, everything but the log and the game's own corners; \"hudplace 0\" off",
           hp::Draws(none) && hp::Tags(none) && !hp::Counts(none) && hp::kOnByDefault && !hp::Corners(none) && hp::Names(none) && !hp::Arcs(none) && hp::Draws(on) && on.panels == 1 &&
               on.markers == 1 && on.log == 0 && hp::Draws(alone) && !hp::Draws(off) && !hp::Counts(off) && !hp::Tags(off) && hp::Corners(off) && hp::Names(off) && !on.bad[0],
           "%d %d %d %d", hp::Draws(none), hp::Draws(on), hp::Draws(alone), hp::Draws(off));
    // "gamehud" and its four parts, each by itself, whatever the lines' order.
    const struct {
        std::initializer_list<const char*> lines;
        bool corners, names, arcs, counts;
    } shown[] = {{{"gamehud 1"}, true, true, true, true},          {{"gamehud"}, true, true, true, true},     {{"gamehud 0"}, false, true, false, false},
                 {{"hudcorners 1"}, true, true, false, true},     {{"hudnames 1"}, false, true, false, false}, {{"huddamage 1"}, false, true, true, false},
                 {{"hudnames 0", "gamehud 1"}, true, false, true, true}, {{"gamehud 1", "hudcorners 0"}, false, true, true, false}, {{"gamehud 1", "gamehud 7"}, true, true, true, true},
                 {{"gamehud 1", "hudcount 0"}, true, true, true, false}, {{"hudnames 0"}, false, false, false, false}, {{"hudnames 1 1.2"}, false, true, false, false}};
    int wrongShown = 0;
    for (const auto& r : shown) {
        const hp::Words w = ReadLines(r.lines);
        wrongShown += hp::Corners(w) != r.corners || hp::Names(w) != r.names || hp::Arcs(w) != r.arcs || hp::Counts(w) != r.counts || !hp::Draws(w) || !hp::Tags(w);
    }
    // The objectives' own words: out of the view as those four are, by "hudgoals" or with the rest (the owner's word of 2026-12-22: no goal text in the view).
    const bool goals = !hp::Goals(ReadLines({})) && !hp::Goals(ReadLines({"gamehud 0"})) && hp::Goals(ReadLines({"hudgoals 1"})) && hp::Goals(ReadLines({"gamehud 1"})) &&
                       !hp::Goals(ReadLines({"gamehud 1", "hudgoals 0"})) && hp::Goals(ReadLines({"hudplace 0"})) && !hp::Corners(ReadLines({"hudgoals 1"}));
    Report("p6h", "the objectives' words left out with no line, shown by \"hudgoals 1\" alone, by \"gamehud 1\" and with \"hudplace 0\"", goals, "%s", goals ? "as said" : "NOT");
    Report("p6f", "\"gamehud 1\" the corner panels, the names and the red arcs all shown, \"hudcorners\", \"hudnames\", \"huddamage\" each its own; the names alone with no line; the count only with the corners",
           wrongShown == 0, "%d of %zu wrong", wrongShown, std::size(shown));
    const hp::Words names = ReadLines({"hudnames 1 1.2"}), namesBad = ReadLines({"hudnames 1 9"}), namesOld = ReadLines({"hudnames 1"});
    Report("p6i", "\"hudnames\" own size: taken within its reach, else 1", names.nameSize == 1.2f && !names.bad[0] && namesBad.nameSize == 1.0f && namesBad.bad[0] && namesBad.names == 1 && namesOld.nameSize == 1.0f,
           "%.2f %.2f %.2f", names.nameSize, namesBad.nameSize, namesOld.nameSize);
    const hp::Words parts = ReadLines({"gamehud 1", "hudpanels 0", "hudmarkers 0"}), count = ReadLines({"gamehud 1", "hudcount 0"}),
                    loose = ReadLines({"hudplace 0", "gamehud 1", "hudpanels 1", "hudmarkers 1", "hudcount 1"});
    Report("p6b", "a part switched off alone; with \"hudplace 0\" none is on",
           !hp::Draws(parts) && hp::Counts(parts) && hp::Draws(count) && !hp::Counts(count) && !hp::Draws(loose) && !hp::Counts(loose), "%d %d, %d %d, %d %d", hp::Draws(parts),
           hp::Counts(parts), hp::Draws(count), hp::Counts(count), hp::Draws(loose), hp::Counts(loose));
    const hp::Words own = ReadLines({"hudpanel ammo 18 -14.5 1.1 3", "hudpanel subtitles 0 -18", "hudpanels 2", "hudmarkers 1 0.8 25 4", "hudtagfit 1.1 0.9 0.01 -0.02"});
    const hp::Words edge = ReadLines({"hudmarkers 1 0.8 25 4", "hudmarkers 1 0.7 30 0"}), edgeBad = ReadLines({"hudmarkers 1 0.7 30 0.2"});
    Report("p6g", "\"hudmarkers\" metres 0: at its thing's own distance; one too near refused", edge.edgeDepth == 0.0f && edge.edgeDeg == 30.0f && !edge.bad[0] && edgeBad.edgeDepth == 0.0f && edgeBad.bad[0],
           "%.1f %.1f", edge.edgeDepth, edgeBad.edgeDepth);
    const hp::Spot a = hp::SpotOf(own, hp::kAmmo), s = hp::SpotOf(own, hp::kSubtitles), c = hp::SpotOf(own, hp::kCompass);
    Report("p6c", "each panel's own numbers, the ones left out as the table has them, whatever the lines' order; the second table for the rest",
           a.across == 18 && a.up == -14.5f && a.size == 1.1f && a.depth == 3 && a.x0 == 0.9595f && s.up == -18 && s.size == 0.55f && s.depth == 2 && c.across == 0 && c.up == 17 &&
               own.markerSize == 0.8f && own.edgeDeg == 25 && own.edgeDepth == 4 && own.fit[0] == 1.1f && own.fit[3] == -0.02f && !own.bad[0],
           "ammo %.1f %.1f %.2f %.1f; subtitles %.1f %.2f; compass %.1f %.1f; markers %.2f %.0f %.0f", a.across, a.up, a.size, a.depth, s.up, s.size, c.across, c.up, own.markerSize,
           own.edgeDeg, own.edgeDepth);
    int wrong = 0, said = 0, tried = 0;
    for (const char* line : {"hudpanel ammo 80 -17 0.8 2", "hudpanel ammo 20 -60 0.8 2", "hudpanel ammo 20.5 -17 9 2", "hudpanel ammo 20.5 -17 0.8 0", "hudpanel ammo nan -17",
                             "hudpanel ammo", "hudpanel health 10 10", "hudnames 2", "gamehud -1", "hudpanels 7", "hudplace x", "hudmarkers 1 9", "hudtagfit 1 1", "hudcount -1", "hudpanel ammo 20.5 inf"}) {
        const hp::Words w = ReadLines({"hudplace 1", line});
        const hp::Spot k = hp::SpotOf(w, hp::kAmmo), d = hp::kTable[0][hp::kAmmo];
        ++tried;
        said += w.bad[0] != 0;
        wrong += w.place != 1 || w.panels != 1 || w.count != 1 || w.markerSize != 0.6f || w.fit[0] != 1.0f || k.size != d.size || k.depth != d.depth || std::fabs(k.across - 20.0f) > 0.51f ||
                 k.up != d.up;
    }
    Report("p6d", "a number out of reach, none, an unknown panel: what was there kept, and said", !wrong && said == tried, "%d of %d wrong, %d said", wrong, tried, said);
    // Other words' lines left to their readers, and these never taken for one another.
    int taken = 0;
    for (const char* line : {"huddepth 2", "hudscale 0.8", "hudeye 1", "hudheading 1", "hudfix 1", "hudskip 3", "hudskiptex 64x32", "jethud 1", "jethudlog 1", "jethudboxes 1",
                             "jethuddepth 2", "sound hudplace_x", "worldicons 1", "orangemarkers 1", "hitmarkers 1", "", "hudplaces 1", "gamehuds 1", "mygamehud 1", "hudname 1"}) {
        hp::Words w;
        taken += hp::ReadLine(line, w);
    }
    const hp::Words one = ReadLines({"hudpanels 2"}), two = ReadLines({"hudpanel compass 1 2"});
    Report("p6e", "the other HUD words' lines left alone; \"hudpanels\" is not \"hudpanel\"", taken == 0 && one.panels == 2 && one.own == 0 && two.panels == 1 && two.own == 1u << hp::kCompass,
           "%d taken; %d %u, %d %u", taken, one.panels, one.own, two.panels, two.own);
    std::ifstream in("src\\skin.cpp", std::ios::binary);
    const std::string code((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (code.empty()) {
        std::printf("p6w  SKIP  no src\\skin.cpp here\n");
        ++g_skipped;
        return;
    }
    const size_t no = std::string::npos, fn = code.find("void ReadWeaponSelection() {"), empty = code.find("hudplace::SetWords(hudplace::Words{});", fn),
                 loop = code.find("for (char* line = text; line && *line;)", fn), line = code.find("if (hudplace::ReadLine(line, hudWords)) {", loop),
                 next = code.find("weaponwords::WordAt(line,", loop), eye = code.find("hudEye = 1;", fn), arcs = code.find("overlay::SetKeepDamageArcs(hudplace::Arcs(hudWords));", loop),
                 hits = code.find("overlay::SetKeepHitMarkers((keepHitMarkers < 0 ? hudWords.game : keepHitMarkers) != 0);", loop),
                 handed = code.find("overlay::SetHudEye(hudEye);", fn), set = code.find("hudplace::SetWords(hudWords);", handed);
    const size_t unmap = code.find("postpin::NoteUpload(ctx, resource, p.data"), note = code.find("hudplace::NoteUpload(resource, p.data, p.size, p.fresh);");
    const bool a1 = empty != no && empty < loop && code.find("overlay::SetHudEye(1), overlay::SetKeepHitMarkers(false), overlay::SetKeepDamageArcs(false);", empty) < loop, a2 = line != no && line < next, a3 = eye != no && eye < loop && handed != no, a4 = set != no && arcs != no && hits != no, a5 = note != no && unmap != no && note > unmap && note - unmap < 300;
    Report("p6w", "the wiring in src\\skin.cpp: its defaults with no file, its lines read before any other word's, \"hudeye\" on with no line of its own, all handed over; the constants noted as they're filled",
           fn != no && loop != no && a1 && a2 && a3 && a4 && a5, "%s %s %s %s %s", a1 ? "yes" : "NO", a2 ? "yes" : "NO", a3 ? "yes" : "NO", a4 ? "yes" : "NO", a5 ? "yes" : "NO");
}

void Count() {
    const struct {
        bool answered, foot, on;
        int game;
        bool known;
        int mods, want;
    } rows[] = {{true, true, true, 31, true, 30, 30},     // the round kept hidden from the player
                {true, true, true, 31, false, 30, 31},    // not known this moment
                {true, true, false, 31, true, 30, 31},    // the word off
                {true, false, true, 100, true, 30, 100},  // a vehicle's gun
                {false, true, true, -1, true, 30, -1},    // no gun there
                {true, true, true, -1, true, 30, -1},     // none shown (a thing with no magazine)
                {true, true, true, 0, true, 0, 0},
                {true, true, true, 1, true, 0, 0},
                {true, true, true, 5, true, -1, 5}};
    int wrong = 0;
    for (const auto& r : rows)
        wrong += hp::CountShown(r.answered, r.foot, r.on, r.game, r.known, r.mods) != r.want;
    Report("p7", "the count shown: the mod's for the soldier's own guns when it knows it, the game's everywhere else", wrong == 0, "%d of %zu wrong", wrong, std::size(rows));
}

void Images(const std::string& folder) {
    const struct {
        gamebuild::Build build;
        const char* file;
    } builds[] = {{gamebuild::kOriginal, "bf3_mem.exe"}, {gamebuild::kUpdate1210, "bf3_mem_20261210_update.exe"}};
    // A return of each function (from its start): the bytes it takes off the stack.
    const struct {
        int place;
        uint32_t end;
        int bytes;
    } ends[] = {{hp::kLoadedAt, 0x1B, 0x0C}, {hp::kSpareAt, 0x0F, 0x0C}, {hp::kTagPlaceAt, 0x1A1, 0x10}, {hp::kTagFlyAt, 0x1F3, 0x0C}};
    for (const auto& b : builds) {
        std::ifstream in(folder + "\\" + b.file, std::ios::binary);
        std::vector<uint8_t> image((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        if (image.empty()) {
            std::printf("p8   SKIP  no %s\\%s\n", folder.c_str(), b.file);
            ++g_skipped;
            continue;
        }
        const auto read = [&](uint32_t va, uint8_t* out, size_t n) {
            const size_t at = va - gamebuild::kImageBase;
            if (va < gamebuild::kImageBase || at + n > image.size())
                return false;
            std::memcpy(out, image.data() + at, n);
            return true;
        };
        const unsigned all = hp::kCountPlaces | hp::kTagPlaces;
        uint32_t at = 0;
        const char* const what = hp::NotAsRead(b.build, all, read, &at);
        int returns = 0;
        for (const auto& e : ends) {
            uint8_t now[3] = {};
            read(hp::At(b.build, e.place) + e.end, now, 3);
            returns += !(now[0] == 0xC2 && now[1] == e.bytes && now[2] == 0);
        }
        // Each pattern once in the image, and no caller but those listed.
        std::string counts;
        int wrong = 0;
        for (int i = 0; i < hp::kPlaceCount; ++i) {
            uint8_t want[gamebuild::kMostBytes], mask[gamebuild::kMostBytes];
            const size_t n = gamebuild::ParseHex(hp::kPlaces[i].code, want, mask, sizeof(want));
            int hits = 0, calls = 0, listed = 0;
            const uint32_t to = hp::At(b.build, i);
            for (size_t k = 0; n && k + n < image.size(); ++k) {
                if (image[k] == want[0]) {
                    size_t m = 0;
                    while (m < n && (image[k + m] & mask[m]) == want[m])
                        ++m;
                    hits += m == n;
                }
                if (image[k] == 0xE8) {
                    int32_t d;
                    std::memcpy(&d, &image[k + 1], 4);
                    calls += gamebuild::kImageBase + static_cast<uint32_t>(k) + 5 + static_cast<uint32_t>(d) == to;
                }
            }
            for (const hp::Call& c : hp::kCalls)
                listed += c.to == i;
            wrong += hits != 1 || (i < hp::kHookCount ? calls != listed : calls < listed);  // (the ones only read may have others)
            char t[48];
            std::snprintf(t, sizeof(t), "%s%d/%d", i ? ", " : "", hits, calls);
            counts += t;
        }
        int passed = 0;
        for (const hp::Place& p : hp::kPlaces) {
            const size_t i = hp::At(b.build, p.old, p.now) - gamebuild::kImageBase;
            image[i] ^= 1;
            passed += hp::NotAsRead(b.build, all, read) == nullptr;
            image[i] ^= 1;
        }
        for (const hp::Call& c : hp::kCalls) {
            const size_t i = hp::At(b.build, c.old, c.now) - gamebuild::kImageBase + 1;
            image[i] ^= 1;
            passed += hp::NotAsRead(b.build, all, read) == nullptr;
            image[i] ^= 1;
        }
        uint32_t global = 0;
        read(hp::At(b.build, hp::kRectAt) + hp::kRectGlobal, reinterpret_cast<uint8_t*>(&global), 4);
        const bool data = global > gamebuild::kImageBase && global < gamebuild::kImageBase + image.size() && global % 4 == 0;
        const bool other = hp::NotAsRead(b.build == gamebuild::kOriginal ? gamebuild::kUpdate1210 : gamebuild::kOriginal, all, read) && hp::NotAsRead(gamebuild::kUnknown, all, read);
        Report("p8", b.file, !what && !returns && !wrong && !passed && other && data, "%s%s%08X; each found/called: %s; %d returns wrong, %d changed bytes let through, another build %s; the rectangle's global %08X",
               what ? "not as read: " : "all as read", what ? what : ", last ", at, counts.c_str(), returns, passed, other ? "refused" : "TAKEN", global);
    }
}

// A head somewhere, turned some way: rows right, up, back.
struct Pose {
    double rows[9], eye[3];
    hp::Head Get() const {
        hp::Head h;
        for (int i = 0; i < 9; ++i)
            h.rows[i] = static_cast<float>(rows[i]);
        for (int i = 0; i < 3; ++i)
            h.eye[i] = static_cast<float>(eye[i]);
        h.ok = true;
        return h;
    }
};
Pose Turned(double yaw, double pitch, double roll, double x, double y, double z) {
    const double cy = std::cos(yaw), sy = std::sin(yaw), cp = std::cos(pitch), sp = std::sin(pitch), cr = std::cos(roll), sr = std::sin(roll);
    const double right[3] = {cy, 0, -sy}, back[3] = {sy * cp, -sp, cy * cp}, up[3] = {sy * sp, cp, cy * sp};
    Pose p;
    for (int k = 0; k < 3; ++k) {
        p.rows[k] = cr * right[k] + sr * up[k];
        p.rows[3 + k] = -sr * right[k] + cr * up[k];
        p.rows[6 + k] = back[k];
    }
    p.eye[0] = x, p.eye[1] = y, p.eye[2] = z;
    return p;
}

constexpr double kRad = 0.017453292519943295;

void TagPoints() {
    std::mt19937 rng(1221);
    const auto between = [&](double a, double b) { return std::uniform_real_distribution<double>(a, b)(rng); };
    double worst = 0.0, worstNear = 0.0, worstDepth = 0.0;
    int refused = 0, held = 0;
    for (int i = 0; i < 10000; ++i) {
        const Pose pose = Turned(between(-3.14, 3.14), between(-1.2, 1.2), between(-0.5, 0.5), between(-100, 100), between(-20, 80), between(-100, 100));
        const double ipd = between(0.055, 0.075), fov = between(90, 110) * kRad, distance = std::exp(between(std::log(0.5), std::log(500.0)));
        const double v[3] = {std::tan(between(-18, 18) * kRad), std::tan(between(-13, 13) * kRad), 1.0};
        const double n = std::sqrt(v[0] * v[0] + v[1] * v[1] + 1.0);
        float p[3];
        for (int k = 0; k < 3; ++k)
            p[k] = static_cast<float>(pose.eye[k] + 1.001 * distance / n * (v[0] * pose.rows[k] + v[1] * pose.rows[3 + k] - pose.rows[6 + k]));
        hp::Env env = Plain();
        env.eyes.ipd = static_cast<float>(ipd), env.eyes.fov = static_cast<float>(fov);
        env.head = pose.Get();
        hp::Tag tag;
        std::memcpy(tag.p, p, sizeof(p));
        tag.n1[0] = static_cast<float>(between(-0.9, 0.9)), tag.n1[1] = static_cast<float>(between(-0.9, 0.9));
        tag.n0[0] = tag.n1[0] - 0.01f, tag.n0[1] = tag.n1[1] + 0.02f;
        tag.id = 7;
        env.tags = &tag, env.tagCount = 1;
        hp::Run run;
        const hp::Decision d = hp::Decide(Flat(tag.n1[0], tag.n1[1], hp::kIconPs, 6, 64, 64, hp::kBc3), env, run);
        eyefx::Viewport at[2];
        if (d.what != hp::What::kTag || !hp::Viewports(env.eyes, d.at, 99, at)) {
            ++refused;
            continue;
        }
        held += d.at.aim.held;
        double px[2];
        for (int e = 0; e < 2; ++e) {
            // The test's own: the eye half the distance to its side, the point along the head's axes.
            double c[3] = {};
            for (int r = 0; r < 3; ++r)
                for (int k = 0; k < 3; ++k)
                    c[r] += pose.rows[3 * r + k] * (p[k] - (pose.eye[k] + (e ? 0.5 : -0.5) * ipd * pose.rows[k]));
            const double T = std::tan(0.5 * fov), x = 1200.0 * (1.0 + c[0] / -c[2] / T) + e * 2400.0, y = 1200.0 * (1.0 - c[1] / -c[2] / T);
            const double gx = at[e].x + 0.5 * at[e].w * (1.0 + tag.n0[0]), gy = at[e].y + 0.5 * at[e].h * (1.0 - tag.n0[1]);
            px[e] = gx - e * 2400.0;
            double& most = distance < 2.0 ? worstNear : worst;
            most = std::max({most, std::fabs(gx - x), std::fabs(gy - y)});
        }
        if (distance <= 20.0) {
            double along = 0.0;
            for (int k = 0; k < 3; ++k)
                along -= pose.rows[6 + k] * (p[k] - pose.eye[k]);
            worstDepth = std::max(worstDepth, std::fabs(ipd * 1200.0 / std::tan(0.5 * fov) / (px[0] - px[1]) / along - 1.0));
        }
    }
    Report("p9", "10,000 points from 0.5 to 500 m, any head, eyes 55 to 75 mm apart, 90 to 110 degrees: each eye's copy on the point as that eye sees it",
           !refused && !held && worst < 0.02 && worstNear < 0.08, "%.4f px off at most (%.4f nearer than 2 m: the world's own numbers are no finer), %d refused, %d held", worst, worstNear,
           refused, held);
    Report("p9b", "its distance by the two eyes, to 20 m", worstDepth < 0.01, "%.2f %% off at most", worstDepth * 100.0);
}

void TagsHeld() {
    const hp::Head head = Turned(0, 0, 0, 0, 0, 0).Get();
    const auto reachAt = [](double a) { return 1.0 / std::sqrt(std::pow(std::cos(a) / 27.0, 2) + std::pow(std::sin(a) / 21.0, 2)); };
    const auto point = [](double a, double t, float* p) {
        p[0] = static_cast<float>(50 * std::sin(t) * std::cos(a)), p[1] = static_cast<float>(50 * std::sin(t) * std::sin(a)), p[2] = static_cast<float>(-50 * std::cos(t));
    };
    int wrong = 0;
    double jump = 0.0;
    for (int deg = 0; deg < 360; deg += 5)
        for (double away : {5.0, 15.0, 30.0, 60.0, 90.0, 135.0, 179.0}) {
            const double a = deg * kRad, reach = reachAt(a);
            float p[3];
            point(a, away * kRad, p);
            const hp::Aim m = hp::AimAt(head, 0.064f, p, 27.0f, 3.0f);
            const double at = std::atan(std::hypot(0.5 * (m.across[0] + m.across[1]), double(m.up[0]))) / kRad;
            if (away > reach)
                wrong += !m.held || std::fabs(at - reach) > 0.01 || std::fabs(std::remainder(std::atan2(m.up[0], m.across[0]) - a, 6.283185307179586)) > 1e-3 || m.depth != 3.0f;
            else
                wrong += m.held || std::fabs(at - away) > 0.01;
        }
    for (int deg = 0; deg < 360; ++deg) {  // no jump as a thing leaves the view
        const double a = deg * kRad;
        hp::Aim m[2];
        for (int k = 0; k < 2; ++k) {
            float p[3];
            point(a, (reachAt(a) + (k ? 0.01 : -0.01)) * kRad, p);
            m[k] = hp::AimAt(head, 0.0f, p, 27.0f, 3.0f);
        }
        jump = std::max(jump, std::hypot(double(m[0].across[0]) - m[1].across[0], double(m[0].up[0]) - m[1].up[0]) * 906.0);
    }
    const float behind[3] = {0, 0, 50}, here[3] = {0, 0, 0}, close[3] = {0, 0, -0.1f};
    const hp::Aim b = hp::AimAt(head, 0.064f, behind, 27.0f, 3.0f), h = hp::AimAt(head, 0.064f, here, 27.0f, 3.0f), c = hp::AimAt(head, 0.064f, close, 27.0f, 3.0f);
    Report("p9c", "off the view or behind: held on the ellipse 27 by 21 degrees on its own side, 3 m away, with no jump as it leaves; straight behind: below; at the eye itself: half a metre ahead",
           !wrong && jump < 0.5 && b.held && b.up[0] < 0 && std::isfinite(b.across[0]) && h.each && c.each && std::fabs(c.across[0] - 0.064f) < 1e-4f && std::fabs(h.across[0] - 0.064f) < 1e-4f,
           "%d wrong, %.2f px at the edge", wrong, jump);
    // As it is with no line: 50 degrees across, 39 up and down, at its thing's own distance, so nothing jumps in either eye as it gets there, the depth neither.
    const hp::Words noLine;
    hp::Eyes frame, narrow, unknown;
    frame.pixels = narrow.pixels = 1200.0f, frame.fov = static_cast<float>(110.0 * kRad), narrow.fov = static_cast<float>(96.0 * kRad);
    Report("p9g", "... in a headset with a narrower picture as much less as it takes to be seen whole", hp::EdgeOf(noLine.edgeDeg, frame) == 50.0f && std::fabs(hp::EdgeOf(noLine.edgeDeg, narrow) - 44.0f) < 0.01f &&
           hp::EdgeOf(noLine.edgeDeg, unknown) == 50.0f && hp::EdgeOf(25.0f, narrow) == 25.0f, "%.1f of 110, %.1f of 96", hp::EdgeOf(noLine.edgeDeg, frame), hp::EdgeOf(noLine.edgeDeg, narrow));
    double most = 0.0, apart = 0.0;
    int held = 0;
    for (int deg = 0; deg < 360; deg += 3)
        for (float far : {0.8f, 3.0f, 12.0f, 60.0f, 400.0f}) {
            const double a = deg * kRad, edge = 1.0 / std::sqrt(std::pow(std::cos(a) / 50.0, 2) + std::pow(std::sin(a) / (50.0 * 7 / 9), 2));
            hp::Aim m[3];
            for (int k = 0; k < 3; ++k) {
                float p[3];
                point(a, (k == 2 ? 120.0 : edge + (k ? 0.005 : -0.005)) * kRad, p);
                for (float& c : p)
                    c *= far / 50.0f;
                m[k] = hp::AimAt(head, 0.064f, p, noLine.edgeDeg, noLine.edgeDepth);
                held += m[k].held == (k > 0) && m[k].each;
            }
            for (int e = 0; e < 2; ++e) {
                most = std::max(most, std::hypot(double(m[0].across[e]) - m[1].across[e], double(m[0].up[e]) - m[1].up[e]) * 906.0);
                apart = std::max(apart, std::fabs(double(m[1].across[0] - m[1].across[1]) - (m[2].across[0] - m[2].across[1])) * 906.0);
            }
        }
    Report("p9f", "with no line: on its own thing to 50 degrees across and 39 up and down, held there past it at the thing's own distance, neither eye's copy jumping as it gets there",
           noLine.edgeDeg == 50.0f && noLine.edgeDepth == 0.0f && held == 120 * 5 * 3 && most < 0.5 && apart < 0.01, "%d of 1800 as they should be, %.2f px at the edge, %.4f px of depth", held, most, apart);
    // Whose draw it is.
    hp::Tag tags[4];
    tags[0].n1[0] = 0.3150f, tags[0].n1[1] = 0.3880f, tags[0].id = 1;
    tags[1].n1[0] = 0.3155f, tags[1].n1[1] = 0.3882f, tags[1].id = 2;
    tags[2].n1[0] = 0.3150f, tags[2].n1[1] = 0.3880f, tags[2].id = 1, tags[2].at = 5;  // the same, older
    tags[3].n1[0] = -0.4f, tags[3].n1[1] = 0.1f, tags[3].id = 3;
    const int nearest = hp::MatchTag(tags, 4, 0.3151f, 0.3880f, 0), second = hp::MatchTag(tags, 4, 0.3154f, 0.3882f, 0), same = hp::MatchTag(tags, 4, 0.3154f, 0.3882f, 1),
              none = hp::MatchTag(tags, 4, 0.3180f, 0.3880f, 0), empty = hp::MatchTag(nullptr, 0, 0, 0, 0), after = hp::MatchTag(tags, 4, -0.4f, 0.1f, 1);
    Report("p9d", "a draw is the nearest tag's within 0.0015 of the layout, the newer of two alike, the draw before's own while it is near; none else",
           nearest == 0 && second == 1 && same == 0 && none == -1 && empty == -1 && after == 3, "%d %d %d %d %d %d", nearest, second, same, none, empty, after);
    // The recorded marker with its tag; a name's text beside it; the text after the whole-layout quads once its tag is read.
    hp::Env env = Plain();
    env.head = head;
    env.tags = tags, env.tagCount = 4;
    tags[0].p[2] = tags[1].p[2] = tags[3].p[2] = -30.0f;
    const Tally t = Walk(g_frames["comrades"], env);
    hp::Run run;
    hp::Decide(Flat(-0.4f, 0.1f, hp::kIconPs, 6, 64, 64, hp::kBc3), env, run);
    const hp::Decision text = hp::Decide(Flat(-0.35f, 0.2f), env, run), wide = hp::Decide(Flat(-0.1f, 0.2f), env, run);
    hp::Decision late;
    for (int i = 0; i < 12; ++i)
        late = hp::Decide(Flat(-0.35f, 0.2f), env, run);
    hp::Run run2;
    hp::Seen quad = Flat(0, 0, 0xcbbb9cbf99fe54eaull, 6, 256, 1024, 28);
    quad.clip.m[0] = quad.clip.m[5] = 1.0f;
    hp::Decide(quad, env, run2);
    const hp::Decision name = hp::Decide(Flat(-0.4f, 0.1f), env, run2);
    Report("p9e", "the recorded marker's three with its tag read; a text beside a tag goes with it for 12 draws, one further off not; the text after a whole-layout quad too once it's a tag's",
           t.tag == 3 && t.marker == 0 && text.what == hp::What::kTag && wide.what != hp::What::kTag && late.what != hp::What::kTag && name.what == hp::What::kTag, "%d tagged, %d %d %d %d",
           t.tag, int(text.what), int(wide.what), int(late.what), int(name.what));
}

// The rounds from the drawing thread to the game's, in one word.
void Rounds() {
    int wrong = 0, loaded = 0, spare = 0;
    const int rows[][2] = {{0, 0}, {31, 120}, {30, 0}, {200, 99999}, {9999, 99999}, {1, 131071}};
    for (const auto& r : rows)
        for (uint32_t at : {1u, 5000u, 0xFFFFFF00u}) {
            const uint64_t v = hp::PackRounds(r[0], r[1], at);
            loaded = spare = -1;
            wrong += !(hp::UnpackRounds(v, at + 400, loaded, spare) && loaded == r[0] && spare == r[1]);
            wrong += hp::UnpackRounds(v, at + 600, loaded, spare);
        }
    // (Written a moment after the reader read its clock: known, not 49 days old.)
    for (uint32_t at : {20u, 0u, 5u})
        wrong += !hp::UnpackRounds(hp::PackRounds(30, 90, at), at - 16, loaded, spare) || !hp::Fresh(at - 16, at, hp::kTagFreshMs) || !hp::Fresh(at + 90, at, hp::kTagFreshMs) ||
                 hp::Fresh(at + 101, at, hp::kTagFreshMs);
    wrong += hp::UnpackRounds(0, 0, loaded, spare) || hp::PackRounds(-1, 0, 5) || hp::PackRounds(0, -1, 5) || hp::PackRounds(16384, 0, 5) || hp::PackRounds(0, 131072, 5);
    Report("p7b", "a slot's rounds handed over whole in one word, not known after half a second (the clock going round too), one stamped after the reader's clock known like a tag so stamped, none for a number that can't be", !wrong, "%d wrong", wrong);
    const auto file = [](const char* path) {
        std::ifstream in(path, std::ios::binary);
        return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    };
    const std::string run = file("src\\xr_runtime.cpp"), ammo = file("src\\ammo.cpp"), game = file("src\\hudgame.cpp");
    if (run.empty() || ammo.empty() || game.empty()) {
        std::printf("p7w  SKIP  no src here\n");
        ++g_skipped;
        return;
    }
    const size_t no = std::string::npos, update = run.find("\n    ammo::Update();"), ours = run.find("\n    hudgame::OnPresent();"), next = run.find("\n    input::UpdateM320();");
    const size_t publish = ammo.find("void PublishHud() {"), end = ammo.find("\n}", publish);
    const std::string body = publish == no ? "" : ammo.substr(publish, end - publish);
    const bool a1 = update != no && ours != no && next != no && update < ours && ours < next,
               a2 = body.find("Read(firing, loaded, spare)") != no && body.find("ReadRaw") == no && body.find("pickups::TakeOpen()") != no && body.find("Write") == no,
               a3 = game.find("ammo::Get(") == no && game.find("WriteInt") == no;
    Report("p7w", "the wiring: once a Present right after ammo::Update; the count as the mod reads it (the hidden round off), nothing written into the game", a1 && a2 && a3, "%s %s %s",
           a1 ? "yes" : "NO", a2 ? "yes" : "NO", a3 ? "yes" : "NO");
}

void FlatPanels() {
    hp::Env env = Plain();
    env.tagsRead = true;
    const struct {
        float x, y;
        int want;
        float across, up;
    } rows[] = {{-0.12f, -0.9f, hp::kSubtitles, 0, -21}, {0.1f, -0.88f, hp::kSubtitles, 0, -21}, {0.0f, -0.7f, hp::kPrompt, 0, -12}, {0.2f, 0.1f, -1, 0, 0},
                {-0.96f, 0.94f, hp::kHints, -20, 16},    {0.96f, 0.94f, hp::kRest, 20, 16},      {-0.96f, 0.0f, hp::kRest, -20, 0},  {0.96f, 0.0f, hp::kRest, 20, 0},
                {0.0f, 0.94f, hp::kRest, 0, 16},         {0.9f, -0.9f, hp::kAmmo, 20.5f, -17},   {-0.9f, -0.95f, hp::kCompass, -20.5f, -17},
                // Between the middle and an edge: on its own side, as far out as it stands.
                {0.40f, 0.0f, hp::kRest, 8.33f, 0},      {-0.40f, 0.0f, hp::kRest, -8.33f, 0},   {0.48f, 0.35f, hp::kRest, 10, 5.96f}, {-0.60f, 0.47f, hp::kHints, -12.5f, 8},
                {0.72f, -0.6f, hp::kRest, 15, -10.21f},  {-0.72f, -0.6f, hp::kRest, -15, -10.21f}, {0.0f, 0.55f, hp::kRest, 0, 9.36f},  {0.2f, 0.7f, hp::kRest, 0, 11.91f},
                {0.36f, -0.95f, hp::kRest, 7.5f, -16},   {0.80f, -0.95f, hp::kRest, 16.67f, -16}};
    int wrong = 0, across0 = 0;
    float furthest = 0.0f;
    for (const auto& r : rows) {
        hp::Run run;
        const hp::Decision d = hp::Decide(Flat(r.x, r.y), env, run);
        const float across = std::atan(d.at.aim.across[0]) / hp::kDegree, up = std::atan(d.at.aim.up[0]) / hp::kDegree;
        const bool ok = d.panel == r.want && hp::Moves(d) == (r.want >= 0) && (r.want < 0 || (std::fabs(across - r.across) < 0.01f && std::fabs(up - r.up) < 0.01f));
        if (!ok)
            std::printf("     (%.2f, %.2f): panel %d at %.1f %.1f, wanted %d at %.1f %.1f\n", r.x, r.y, d.panel, across, up, r.want, r.across, r.up);
        wrong += !ok;
        eyefx::Viewport v[2];
        if (r.want >= 0 && hp::Viewports(env.eyes, d.at, 0, v)) {
            const float px = Across(env.eyes, X(v[0], r.x), 0), py = Up(env.eyes, Y(v[0], r.y), 0);
            furthest = std::max({furthest, std::fabs(px), std::fabs(py)});
            across0 += (std::fabs(r.x) >= 0.35f && px * r.x <= 0.0f) || (std::fabs(r.y) > 0.3f && py * r.y <= 0.0f);
        }
    }
    Report("p10", "a flat piece with no tag: the subtitles', the prompt's, the hints', an edge's own panel; between the middle and an edge on its own side; the middle as before",
           wrong == 0 && across0 == 0 && furthest < 30.0f, "%d of %zu wrong, %d on the wrong side; none further than %.1f degrees from the middle", wrong, std::size(rows), across0, furthest);
    // A run of pieces keeps its panel and its anchor, so it keeps its shape.
    hp::Run run;
    const hp::Decision a = hp::Decide(Flat(-0.2f, -0.86f), env, run), b = hp::Decide(Flat(0.1f, -0.82f), env, run), c = hp::Decide(Flat(0.12f, -0.84f), env, run),
                       d = hp::Decide(Flat(0.0f, -0.6f), env, run), away = hp::Decide(Flat(0.0f, -0.4f), env, run);
    Report("p10b", "the pieces after it within 0.35 go with it",
           a.panel == hp::kSubtitles && b.panel == hp::kSubtitles && c.panel == hp::kSubtitles && d.panel == hp::kSubtitles && away.panel < 0 && a.at.y0 == b.at.y0 &&
               a.at.aim.up[0] == c.at.aim.up[0],
           "%d %d %d %d, then %d", a.panel, b.panel, c.panel, d.panel, away.panel);
    hp::Run r1, r2, r3;
    hp::Env no = env;
    no.tagsRead = false;
    const hp::Decision blind = hp::Decide(Flat(0, -0.7f), no, r1);
    no.tagsRead = true, no.onFoot = false;
    const hp::Decision seat = hp::Decide(Flat(0, -0.7f), no, r2);
    no.onFoot = true, no.flat = false;
    const hp::Decision blur = hp::Decide(Flat(0, -0.9f), no, r3);
    Report("p10c", "a flat piece that is no subtitle, with the tags not read (a name?), in a seat (the vehicle's own display?) or under the menu's blur: as before", !hp::Moves(blind) && !hp::Moves(seat) && !hp::Moves(blur), "%d %d %d", hp::Moves(blind),
           hp::Moves(seat), hp::Moves(blur));
    // The game's words in the middle, as the tank's seat and the gunship's camera had them on 2026-12-23: in their own shape, where they were, on every eye; on foot only within their box.
    {
        const struct { float x, y; uint64_t ps; uint32_t count; int w, h, format; } words[] = {
            {-0.0878f, -0.1182f, hp::kBackdropPs, 6, 128, 64, 28}, {-0.0878f, -0.1182f, hp::kBoxGlowPs, 6, 128, 64, 28}, {-0.1573f, -0.1250f, hp::kTextPs, 240, 1024, 1024, 61},
            {-0.1018f, -0.2670f, hp::kBackdropPs, 6, 128, 64, 28}, {-0.1018f, -0.2670f, hp::kBoxGlowPs, 6, 128, 64, 28}, {-0.0377f, -0.2850f, hp::kTextPs, 126, 1024, 1024, 61},
            {-0.0719f, -0.2850f, hp::kTextPs, 30, 1024, 1024, 61}, {-0.0560f, -0.2908f, hp::kIconPs, 6, 2048, 64, 28}};
        int inSeat = 0, shape = 0, withBox = 0, alone = 0, lastBox = 0, strange = 0, count = 0;
        float lifted = 0.0f;
        for (const float pixels : {1440.0f, 2400.0f, 3600.0f}) {
            hp::Env seat2 = env;
            seat2.words = hp::Words{}, seat2.onFoot = false, seat2.eyes.pixels = pixels;
            hp::Env foot = seat2, after = seat2;
            foot.onFoot = after.onFoot = true;
            hp::Run rs, rf;
            for (const auto& p : words) {
                const hp::Seen s = Flat(p.x, p.y, p.ps, p.count, p.w, p.h, p.format);
                ++count;
                const hp::Decision d = hp::Decide(s, seat2, rs);
                eyefx::Viewport v[2];
                if (d.panel == hp::kPrompt && hp::Moves(d) && hp::Viewports(seat2.eyes, d.at, 0, v)) {
                    ++inSeat;
                    shape += std::fabs(v[0].w - 2.0f * v[0].h) <= 1.0f && std::fabs(v[0].h / pixels - 0.8f * pixels / 2400.0f) < 1e-3f && v[1].x == v[0].x + pixels && v[1].y == v[0].y;
                    if (pixels == 2400.0f)
                        lifted = std::max(lifted, std::fabs(Up(seat2.eyes, Y(v[0], p.y), 0) - std::atan(p.y * std::tan(0.5f * kFov)) / hp::kDegree));
                }
                withBox += hp::Moves(hp::Decide(s, foot, rf));
                hp::Run one, two;
                alone += hp::Moves(hp::Decide(s, foot, one)) && p.ps != hp::kBackdropPs && p.ps != hp::kBoxGlowPs;
                after.box = true, after.boxY = p.y < -0.2f ? -0.267f : -0.1182f;
                lastBox += hp::Moves(hp::Decide(s, after, two));
            }
            // Nothing else of the middle: over the cross, its middle, a mark of the world's, a shape of no words; a tag's own text goes with its tag.
            const hp::Seen others2[] = {Flat(0.0f, 0.1f), Flat(0.0f, 0.0f), Flat(0.02f, -0.2f, hp::kIconPs, 6, 4096, 128, hp::kBc3), Flat(0.0f, -0.2f, hp::kIconPs, 6, 64, 8, hp::kBc3),
                                        Flat(0.0f, -0.2f, 0xcbbb9cbf99fe54eaull, 6, 256, 1024, 28), Flat(0.4f, -0.2f), Flat(0.0f, -0.6f)};
            for (const hp::Seen& s : others2) {
                hp::Run one;
                strange += hp::Moves(hp::Decide(s, seat2, one));
            }
        }
        hp::Env off = env;
        off.words.panels = 0, off.onFoot = false;
        hp::Run none;
        const bool as = !hp::Moves(hp::Decide(Flat(-0.1573f, -0.1250f), off, none));
        Report("p10h", "the game's words in the middle, box, text and key: in a seat in their own shape, twice as wide as laid over an eye's square, where they were, alike on every eye; on foot with their box, this frame's or the last one's; nothing else of the middle",
               inSeat == count && shape == count && withBox == count && alone == 0 && lastBox == count && strange == 0 && lifted < 1.5f && as,
               "%d of %d in a seat, %d in shape, %.2f degrees from where they stood; on foot %d with the box, %d without, %d after it; %d others", inSeat, count, shape, lifted, withBox, alone, lastBox, strange);
    }
    // "MISSION FAILED" over the cross, as the jet's camera had it on 2026-12-23: with its box in its own shape where it stood, on foot, in a seat and in the jet. Without the box what
    // stands there is a display's: as it is. In the jet the objective's words are left out as everywhere else, all other words of hers as they are.
    {
        const struct { float x, y; uint64_t ps; uint32_t count; int w, h, format; } words[] = {
            {0.0f, 0.124f, hp::kBackdropPs, 6, 128, 64, 28}, {0.0f, 0.124f, hp::kBoxGlowPs, 6, 128, 64, 28}, {-0.055f, 0.130f, hp::kTextPs, 84, 1024, 1024, 61}, {-0.060f, 0.100f, hp::kTextPs, 90, 1024, 1024, 61}};
        int right = 0, bare = 0, count = 0;
        float lifted = 0.0f;
        for (const float pixels : {1440.0f, 2400.0f, 3600.0f})
            for (int where = 0; where < 3; ++where) {
                hp::Env e = env;
                e.words = hp::Words{}, e.onFoot = where == 0, e.eyes.pixels = pixels;
                hp::Run with;
                for (const auto& p : words) {
                    const hp::Seen s = Flat(p.x, p.y, p.ps, p.count, p.w, p.h, p.format);
                    ++count;
                    const hp::Decision d = where == 2 ? hp::DecideInJet(s, e, with) : hp::Decide(s, e, with);
                    eyefx::Viewport v[2];
                    if (d.panel == hp::kPrompt && hp::Moves(d) && hp::Viewports(e.eyes, d.at, 0, v)) {
                        right += std::fabs(v[0].w - 2.0f * v[0].h) <= 1.0f && v[1].x == v[0].x + pixels;
                        if (pixels == 2400.0f)
                            lifted = std::max(lifted, std::fabs(Up(e.eyes, Y(v[0], p.y), 0) - std::atan(p.y * std::tan(0.5f * kFov)) / hp::kDegree));
                    }
                    hp::Run none;
                    bare += p.ps == hp::kTextPs && hp::Moves(where == 2 ? hp::DecideInJet(s, e, none) : hp::Decide(s, e, none));
                }
            }
        hp::Env jet = env;
        jet.words = hp::Words{}, jet.onFoot = false;
        hp::Seen goal = Flat(-0.8f, 0.8f);
        goal.clip.tilted = true, goal.clip.m[2] = -1.17f, goal.clip.m[6] = 0.39f, goal.clip.m[15] = 1500.0f;
        hp::Seen log = goal;
        log.clip.m[6] = -0.39f, log.clip.m[7] = log.clip.y = -0.7f;
        hp::Run r;
        const hp::Decision out = hp::DecideInJet(goal, jet, r), kept = hp::DecideInJet(log, jet, r), under = hp::DecideInJet(Flat(0.0f, -0.2f), jet, r);
        jet.words.goals = 1;
        const hp::Decision shown = hp::DecideInJet(goal, jet, r);
        jet.words.goals = -1, jet.words.panels = 0;
        const bool off = !hp::Moves(hp::DecideInJet(goal, jet, r));
        const bool her = out.what == hp::What::kWords && out.panel == hp::kHints && kept.what == hp::What::kAsBefore && under.what == hp::What::kAsBefore && shown.what == hp::What::kAsBefore && off;
        Report("p10i", "\"MISSION FAILED\" over the cross in its own shape by its box, on foot, in a seat and in the jet; in the jet the objective's words left out, her display's as they are",
               right == count && bare == 0 && lifted < 1.5f && her, "%d of %d in shape, %.2f degrees from where they stood; %d moved without the box; the objective's %d", right, count, lifted, bare, her);
    }
    // The subtitle filmed on 2026-12-22 (its line from -0.094 to 0.094 at -0.904): on its panel on foot, in a seat, with no tags read, in a scripted scene, after a
    // whole-layout quad; four lines stay one block; nothing else of a scene moves, nor anything under the menu's blur.
    int placed = 0, four = 0, others = 0, tried = 0;
    double low = 0.0;
    for (int way = 0; way < 5; ++way) {
        hp::Env e = env;
        e.words = hp::Words{};
        e.tagsRead = way != 1, e.onFoot = way != 2, e.subtitles = way == 3;
        hp::Run one, many;
        if (way == 4) {
            hp::Seen quad = Flat(0, 0, 0xcbbb9cbf99fe54eaull, 6, 256, 1024, 28);
            quad.clip.m[0] = quad.clip.m[5] = 1.0f;
            hp::Decide(quad, e, one);
        }
        const hp::Decision f = hp::Decide(Flat(-0.094f, -0.904f), e, one);
        eyefx::Viewport v[2];
        placed += f.panel == hp::kSubtitles && hp::Moves(f) && hp::Viewports(e.eyes, f.at, 0, v);
        low = Up(e.eyes, Y(v[0], -0.904f), 0);
        float y0 = 0.0f, up = 0.0f;
        for (int line = 0; line < 4; ++line) {
            const hp::Decision l = hp::Decide(Flat(-0.15f + 0.03f * line, -0.804f - 0.033f * line), e, many);
            four += l.panel == hp::kSubtitles && (!line || (l.at.y0 == y0 && l.at.aim.up[0] == up));
            y0 = l.at.y0, up = l.at.aim.up[0];
        }
        if (way == 3)
            for (const char* name : {"play", "comrades", "final", "pause", "dialog"}) {
                hp::Env shown = e;
                shown.words.game = 1;
                others += Walk(g_frames[name], shown).moved, ++tried;
            }
    }
    // (The one recorded: "final"'s second draw, twelve letters in the middle at -0.829, smaller than the menus' text.)
    hp::Env scene = env;
    scene.subtitles = true;
    hp::Run alone;
    const hp::Decision recorded = hp::Decide(Recorded("final", 2), scene, alone);
    Report("p10e", "a subtitle on its panel on foot, in a seat, in a scripted scene and with no tags read, four lines of it one block; of the recorded frames in a scene \"final\"'s own subtitle alone",
           placed == 5 && four == 20 && others == 1 && recorded.panel == hp::kSubtitles && hp::Moves(recorded) && low < -15.0 && low > -25.0, "%d of 5, %.1f degrees up; %d of 20 lines; %d of the draws in %d frames moved", placed, low, four, others, tried);
    // With no line: the size and place tried in the headset (2026-12-22, "hudpanel subtitles 0 -21 0.55 2"), in both eyes, on a small eye and a big one; the old
    // size by its line.
    int same = 0, smaller = 0, eyes = 0;
    for (const float pixels : {1440.0f, 2400.0f, 3600.0f}) {
        const auto box = [&](std::initializer_list<const char*> lines, eyefx::Viewport out[2]) {
            hp::Env e = env;
            e.words = ReadLines(lines), e.eyes.pixels = pixels;
            hp::Run one;
            const hp::Decision d = hp::Decide(Flat(-0.094f, -0.904f), e, one);
            return d.panel == hp::kSubtitles && hp::Moves(d) && hp::Viewports(e.eyes, d.at, 0, out);
        };
        eyefx::Viewport none[2] = {}, his[2] = {}, old[2] = {};
        if (!box({}, none) || !box({"hudpanel subtitles 0 -21 0.55 2"}, his) || !box({"hudpanel subtitles 0 -21 1.2 2"}, old))
            continue;
        for (int i = 0; i < 2; ++i) {
            ++eyes;
            same += none[i].x == his[i].x && none[i].y == his[i].y && none[i].w == his[i].w && none[i].h == his[i].h;
            smaller += std::fabs(none[i].w / old[i].w - 0.55f / 1.2f) < 0.002f && std::fabs(none[i].h / old[i].h - 0.55f / 1.2f) < 0.002f;
        }
    }
    Report("p10g", "the subtitles with no line: 0.55 at (0, -21), 2 m away, in both eyes on a 1440, a 2400 and a 3600 px eye, 0.46 of the old size; in the second table 0.55 too",
           eyes == 6 && same == 6 && smaller == 6 && hp::kTable[1][hp::kSubtitles].size == 0.55f && hp::kTable[0][hp::kSubtitles].up == -21.0f, "%d eyes, %d the same as by the line, %d smaller", eyes, same, smaller);
    // Text after a whole-layout quad, as the recorded subtitle comes: with the tags read it is no name, so a hint or an objective's line has its panel too; else as before.
    const auto after = [&](bool tags, float x, float y) {
        hp::Env e = env;
        e.words = hp::Words{}, e.tagsRead = tags;
        hp::Run run4;
        hp::Seen quad = Flat(0, 0, 0xcbbb9cbf99fe54eaull, 6, 256, 1024, 28);
        quad.clip.m[0] = quad.clip.m[5] = 1.0f;
        hp::Decide(quad, e, run4);
        return hp::Decide(Flat(x, y), e, run4).panel;
    };
    Report("p10f", "text after a whole-layout quad: a hint and an objective's line on their panels with the tags read, as before without", after(true, -0.9f, 0.9f) == hp::kHints && after(true, 0.0f, 0.8f) == hp::kRest &&
           after(false, -0.9f, 0.9f) < 0 && after(true, 0.1f, 0.1f) < 0, "%d %d %d %d", after(true, -0.9f, 0.9f), after(true, 0.0f, 0.8f), after(false, -0.9f, 0.9f), after(true, 0.1f, 0.1f));
    // The hit indicator's middle on the gun's aim.
    hp::Env hit = env;
    hit.aimKnown = true, hit.aim[0] = 0.2f, hit.aim[1] = -0.1f, hit.aim[2] = 0.97f;
    hp::Run r4, r5;
    const hp::Decision x = hp::Decide(Flat(0.01f, 0.01f, hp::kIconPs, 24, 16, 16, hp::kBc3), hit, r4);
    hit.aimKnown = false;
    const hp::Decision mid = hp::Decide(Flat(0.01f, 0.01f, hp::kIconPs, 24, 16, 16, hp::kBc3), hit, r5);
    Report("p10d", "the hit indicator, when it is kept, about the gun's aim 10 m out; the picture's middle when the aim isn't known",
           x.what == hp::What::kHit && std::fabs(x.at.aim.across[0] - 0.2f / 0.97f) < 1e-5f && std::fabs(x.at.aim.up[0] + 0.1f / 0.97f) < 1e-5f && x.at.aim.depth == 10.0f && x.at.x0 == 0 &&
               mid.at.aim.across[0] == 0,
           "%.3f %.3f, %.0f m; %.3f", x.at.aim.across[0], x.at.aim.up[0], x.at.aim.depth, mid.at.aim.across[0]);
}

void TagNumbers() {
    // The game's own sums (00950FC0): the point's place in pixels, then the data's offsets.
    const double W = 4800, H = 2400, nx = 0.25, ny = -0.4;
    hp::TagRead r;
    r.wide = 4800, r.high = 2400;
    r.across = 12.0f, r.down = -30.0f, r.half = 16.0f, r.point = 0.1f, r.up = 1.9f;
    for (int i = 0; i < 4; ++i)
        r.matrix[5 * i] = 1.0f;
    r.matrix[12] = 40.0f, r.matrix[13] = 5.0f, r.matrix[14] = -60.0f;
    const float px[2] = {static_cast<float>((nx + 1) / 2 * W + 12.0), static_cast<float>((1 - ny) / 2 * H - 30.0 + 8.0)};
    const float fit[4] = {1, 1, 0, 0}, other[4] = {0.5f, 2.0f, 0.1f, -0.1f};
    hp::Tag t, e, f, x;
    const bool ok = hp::MakeTag(r, px, fit, t);
    hp::TagRead edge = r;
    edge.edge = true;
    const bool okEdge = hp::MakeTag(edge, px, fit, e), okFit = hp::MakeTag(r, px, other, f);
    Report("p11", "a tag's point 1.9 m above the thing and its place in the layout, the data's offsets taken off; one held at the edge as it stands; \"hudtagfit\" applied",
           ok && okEdge && okFit && std::fabs(t.p[0] - 40.1f) < 1e-4f && std::fabs(t.p[1] - 6.9f) < 1e-4f && t.p[2] == -60.0f && std::fabs(t.n0[0] - nx) < 1e-4 &&
               std::fabs(t.n0[1] - ny) < 1e-4 && std::fabs(t.n1[0] - (nx + 12.0 / 2400)) < 1e-4 && std::fabs(t.n1[1] - (ny + 22.0 / 1200)) < 1e-4 && e.n0[0] == e.n1[0] &&
               e.n0[1] == e.n1[1] && e.edge && std::fabs(f.n0[0] - (0.5 * nx + 0.1)) < 1e-4,
           "point (%.2f, %.2f, %.2f), layout (%.4f, %.4f), origin (%.4f, %.4f)", t.p[0], t.p[1], t.p[2], t.n0[0], t.n0[1], t.n1[0], t.n1[1]);
    // The interface's own rectangle, when it isn't the picture's: its left off the place, its size the layout's.
    hp::TagRead rect = r;
    rect.wide = 1920, rect.high = 1080, rect.left = 100, rect.rectWide = 4800, rect.rectHigh = 2400;
    const float moved[2] = {px[0] + 100.0f, px[1]};
    hp::Tag g;
    const bool okRect = hp::MakeTag(rect, moved, fit, g);
    Report("p11a", "a tag's place in the interface's own rectangle when it isn't the picture's", okRect && std::fabs(g.n0[0] - nx) < 1e-4 && std::fabs(g.n0[1] - ny) < 1e-4, "(%.4f, %.4f)", g.n0[0],
           g.n0[1]);
    int let = 0;
    hp::TagRead bad = r;
    bad.wide = 0;
    let += hp::MakeTag(bad, px, fit, x);
    bad = r, bad.matrix[13] = std::nanf("");
    let += hp::MakeTag(bad, px, fit, x);
    bad = r, bad.matrix[12] = 1e9f;
    let += hp::MakeTag(bad, px, fit, x);
    const float lost[2] = {1e9f, 0}, none[2] = {std::nanf(""), 0};
    let += hp::MakeTag(r, lost, fit, x) + hp::MakeTag(r, none, fit, x);
    Report("p11b", "numbers that are none: no tag", let == 0, "%d let through", let);
}

void Corners() {
    // 2026-11-05's window (4320 x 2160) had both corner panels 0.076 further in: their backdrops' places as logged then.
    hp::Corner ammo, compass;
    const bool a = hp::NoteBackdrop(ammo, hp::kAmmo, 0.835f, -0.841f), c = hp::NoteBackdrop(compass, hp::kCompass, -0.924f, -0.849f);
    const auto angles = [](const hp::Env& env, float x, float y, float* out) {
        hp::Run run;
        hp::Seen s = Recorded("play", 9);  // (the ammo's ticks)
        s.clip.x = x, s.clip.y = y;
        const hp::Decision d = hp::Decide(s, env, run);
        eyefx::Viewport v[2];
        if (!hp::Viewports(env.eyes, d.at, 0, v))
            return false;
        out[0] = Across(env.eyes, X(v[0], x), 0), out[1] = Up(env.eyes, Y(v[0], y), 0);
        return true;
    };
    hp::Env then = Plain();
    then.eyes.pixels = 2160.0f;
    then.corner[0] = ammo, then.corner[1] = compass;
    float was[2] = {}, is[2] = {};
    const bool ok = angles(then, 0.876f, -0.893f, was) && angles(Plain(), 0.954f, -0.971f, is);
    Report("p12", "at 4320 x 2160, where both corner panels stand further in, the ammo's ticks at the same angle as at 4800 x 2400",
           a && c && ok && std::fabs(was[0] - is[0]) < 0.3f && std::fabs(was[1] - is[1]) < 0.3f, "%.2f %.2f and %.2f %.2f degrees", was[0], was[1], is[0], is[1]);
    // Its swaying isn't followed, a lasting move is.
    int changes = 0, blink = 0, later = 0;
    for (int i = 0; i < 300; ++i)
        changes += hp::NoteBackdrop(ammo, hp::kAmmo, 0.835f + 0.01f * std::sin(i * 0.3f), -0.841f);
    for (int i = 0; i < 10; ++i)
        blink += hp::NoteBackdrop(ammo, hp::kAmmo, 0.911f, -0.917f);
    blink += hp::NoteBackdrop(ammo, hp::kAmmo, 0.835f, -0.841f);
    for (int i = 0; i < 30; ++i)
        later += hp::NoteBackdrop(ammo, hp::kAmmo, 0.911f, -0.917f);
    Report("p12b", "a small sway and a blink elsewhere change nothing; a place kept for 20 frames is taken, once", changes == 0 && blink == 0 && later == 1 && std::fabs(ammo.dx) < 0.001f,
           "%d %d %d, %.3f", changes, blink, later, ammo.dx);
}

// ---- The view kept empty (no line at all): the corner panels left out, everything else as with "gamehud 1" ----
void Empty() {
    hp::Env none = Plain(), all = Plain();
    none.words = hp::Words{};
    const struct {
        const char* name;
        int out;
    } want[] = {{"play", 67}, {"comrades", 59}, {"final", 49}, {"pause", -1}, {"dialog", -1}};
    std::string said;
    int wrong = 0;
    for (const auto& w : want) {
        hp::Run a, b;
        int out = 0, other = 0, panels = 0;
        for (const Draw& d : g_frames[w.name]) {
            if (!d.read)
                continue;
            const hp::Decision x = hp::Decide(d.seen, none, a), y = hp::Decide(d.seen, all, b);
            const bool corner = y.what == hp::What::kPanel && (y.panel == hp::kAmmo || y.panel == hp::kCompass);
            out += x.what == hp::What::kOut;
            panels += corner;
            other += corner ? x.what != hp::What::kOut || x.panel != y.panel || hp::Moves(x) : x.what != y.what || x.panel != y.panel || x.at.x0 != y.at.x0 || x.at.aim.across[0] != y.at.aim.across[0];
        }
        wrong += out != panels || other || (w.out >= 0 && out != w.out);
        said += std::string(said.empty() ? "" : ", ") + w.name + " " + std::to_string(out) + " of " + std::to_string(g_frames[w.name].size()) + (other ? " (" + std::to_string(other) + " OTHERS CHANGED)" : "");
    }
    Report("p13", "no line at all: every draw of the two corner panels left out, every other as with \"gamehud 1\"", !wrong, "%s", said.c_str());
    hp::Play play, scene, jet;
    scene.scene = true, jet.jet = true;
    const hp::Words w, shown = ReadLines({"hudcorners 1"}), before = ReadLines({"hudplace 0"});
    Report("p13b", "left out in play, in a scripted scene and in the jet, not with \"hudcorners 1\" or \"hudplace 0\"",
           hp::LeavesCorners(w, play) && hp::LeavesCorners(w, scene) && hp::LeavesCorners(w, jet) && !hp::LeavesCorners(shown, play) && !hp::LeavesCorners(before, play), "%d %d %d %d %d",
           hp::LeavesCorners(w, play), hp::LeavesCorners(w, scene), hp::LeavesCorners(w, jet), hp::LeavesCorners(shown, play), hp::LeavesCorners(before, play));
    // A name put out of the picture: the game's own numbers for it so far off that neither eye's square has any, by its own viewport or a placed one; no panel fetches it in.
    int seen = 0;
    for (float wide : {1920.0f, 4320.0f, 4800.0f, 5120.0f, 0.0f, std::nanf("")}) {
        const float width = wide >= 320.0f ? wide : 4800.0f, x = 2.0f * (hp::OutAcross(wide) + 600.0f) / width - 1.0f;  // (600 px of name)
        hp::Env env = none;
        env.tagsRead = true;
        hp::Run run;
        const hp::Decision d = hp::Decide(Flat(x, -0.9f), env, run);
        seen += x > -hp::kFarOut || hp::Moves(d) || !std::isfinite(x);
    }
    hp::Env env = none;
    env.tagsRead = true;
    hp::Run run;
    const hp::Decision subtitles = hp::Decide(Flat(0.0f, -0.9f), env, run);
    Report("p13c", "a name left out stands far off the picture and stays there, whatever the window; the subtitles in the same frame still have their panel", !seen && subtitles.panel == hp::kSubtitles,
           "%d of 6 still to be seen; panel %d", seen, subtitles.panel);
    // A man walking at 6 m/s 3 m away, his marker's draws a game update behind the newest place of it (2 updates in the list, the newest first).
    hp::Tag tags[2];
    tags[0].id = tags[1].id = 77;
    tags[0].n0[0] = tags[0].n1[0] = 0.20f, tags[1].n0[0] = tags[1].n1[0] = 0.15f;
    tags[0].p[0] = 0.1f, tags[1].p[0] = 0.0f, tags[0].p[2] = tags[1].p[2] = -3.0f;
    hp::Head head;
    hp::Env walk = none;
    walk.head = Turned(0, 0, 0, 0, 0, 0).Get();
    walk.tags = tags, walk.tagCount = 2, walk.tagsRead = true;
    hp::Run r1, r2;
    const hp::Decision late = hp::Decide(Flat(0.15f, 0.0f, hp::kIconPs, 6, 64, 64, hp::kBc3), walk, r1), now = hp::Decide(Flat(0.20f, 0.0f, hp::kIconPs, 6, 64, 64, hp::kBc3), walk, r2);
    Report("p13d", "a walking man's marker drawn from the game's update before: about the newest place of him all the same", late.what == hp::What::kTag && now.what == hp::What::kTag &&
           late.at.x0 == 0.15f && late.at.aim.across[0] == now.at.aim.across[0] && now.at.aim.across[0] != 0.0f, "%.4f and %.4f across", late.at.aim.across[0], now.at.aim.across[0]);
}

// A draw of a HUD movie turned x and y degrees about the layout's level and its upright, as the game's interface draws one: its 25 degree lens (DEFAULT_HUD_PERSPECTIVE) over
// a layout twice as wide as high, k the piece's own scale.
hp::Seen TurnedDraw(double x, double y, float at, float up, double k, uint64_t ps, uint32_t count) {
    const double sx = std::sin(x * kRad), cx = std::cos(x * kRad), sy = std::sin(y * kRad), cy = std::cos(y * kRad), high = 1.0 / std::tan(12.5 * kRad), wide = 0.5 * high, away = 1e5;
    const double m[16] = {k * wide * cy, k * wide * sx * sy, wide * sy * cx, at * away, 0, -k * high * cx, high * sx, up * away,
                          -k * sy,       k * sx * cy,        cx * cy,        away,      -k * sy, k * sx * cy, cx * cy, away};
    float cb[hp::kHeadFloats] = {};
    for (int i = 0; i < 16; ++i)
        cb[4 + i] = static_cast<float>(m[i]);
    hp::Seen s;
    hp::ReadClip(cb, s.clip);
    s.ps = ps, s.count = count;
    return s;
}

void GameWords() {
    // The movies' own numbers against the recorded panels: the ammo's backdrop (-15, 15) and the compass's (-15, -15), every one of the matrix.
    double off = 0.0;
    for (int index : {4, 18}) {
        const hp::Seen& r = Recorded("play", index);
        const double k = r.clip.m[0] / (0.5 / std::tan(12.5 * kRad) * std::cos(15 * kRad));
        const hp::Seen t = TurnedDraw(-15, r.clip.m[2] > 0 ? 15 : -15, r.clip.x, r.clip.y, k, r.ps, r.count);
        for (int i : {0, 1, 2, 4, 6, 8, 10, 12, 14})
            off = std::max(off, std::fabs(double(t.clip.m[i]) - r.clip.m[i]));
        off = std::max(off, std::fabs(t.clip.m[5] / t.clip.m[9] - r.clip.m[5] / double(r.clip.m[9])) * 0.01);
    }
    Report("p15", "the interface's movies' own turns and lens give the recorded panels' matrices", off < 0.01, "%.4f off at most", off);
    // The words' three movies, where the game's screens have them (the name card's place as filmed on 2026-12-22), whatever the scale of the piece: placed on their own panels in play, in a
    // seat, in a scripted scene, with no tag read, under the menu's blur; whole inside the middle of the view; never left out; with "hudpanels 0" as before.
    const struct {
        double x, y;
        float at[2], up[2];
        int want;
    } movies[] = {{-5, -15, {-1.0f, -0.75f}, {-0.92f, -0.80f}, hp::kCard}, {-5, 15, {0.45f, 0.97f}, {-0.95f, -0.62f}, hp::kTips}, {5, -15, {-1.0f, -0.7f}, {0.62f, 0.95f}, hp::kHints}};
    int wrong = 0, out = 0, tried = 0, moved = 0;
    float across = 0.0f, up = 0.0f;
    std::string places;
    for (const auto& m : movies)
        for (int way = 0; way < 7; ++way) {
            hp::Env env = Plain();
            env.words = hp::Words{};
            env.tagsRead = way != 1, env.onFoot = way != 2, env.subtitles = way == 3, env.flat = way != 4;
            if (way == 5)
                env.words.game = 1;
            if (way == 6)
                env.words.panels = 0;
            for (double k : {0.05, 0.2, 1.0, 3.0})
                for (int corner = 0; corner < 4; ++corner) {
                    hp::Run run;
                    const float x = m.at[corner & 1], y = m.up[corner >> 1];
                    const hp::Seen s = TurnedDraw(m.x, m.y, x, y, k, k == 1.0 ? hp::kTextPs : hp::kBackdropPs, 6 * (corner + 1));
                    const hp::Decision d = hp::Decide(s, env, run);
                    ++tried;
                    out += d.what == hp::What::kOut || hp::CornerOf(s) >= 0;
                    if (way == 6) {
                        moved += hp::Moves(d);
                        continue;
                    }
                    eyefx::Viewport v[2];
                    wrong += d.what != hp::What::kWords || d.panel != m.want || !hp::Viewports(env.eyes, d.at, 0, v);
                    const float px = Across(env.eyes, X(v[0], x), 0), py = Up(env.eyes, Y(v[0], y), 0);
                    across = std::max(across, std::fabs(px)), up = std::max(up, std::fabs(py));
                    if (!way && k == 1.0 && !corner) {
                        char t[64];
                        std::snprintf(t, sizeof(t), "%s%s %.1f %.1f", places.empty() ? "" : ", ", hp::kPanelName[m.want], px, py);
                        places += t;
                    }
                }
        }
    Report("p15b", "the name card, the tips and the objectives on their own panels wherever the soldier is, a scene and the blur too, inside 27 by 20 degrees; none ever left out; \"hudpanels 0\" leaves them",
           !wrong && !out && !moved && across < 27.0f && up < 20.0f, "%d of %d wrong, %d out, %d moved; %.1f by %.1f degrees at most (%s)", wrong, tried, out, moved, across, up, places.c_str());
    // Every turned draw recorded is a corner panel's as before, none of them the words'.
    int words = 0, corners = 0;
    for (const auto& f : g_frames)
        for (const Draw& d : f.second)
            words += d.read && hp::WordingOf(d.seen.clip) >= 0, corners += d.read && d.seen.clip.tilted && hp::CornerOf(d.seen) >= 0;
    Report("p15c", "no recorded draw of the corner panels is taken for words", !words && corners == 172, "%d; %d corner pieces", words, corners);
    // The tips' mask, flat: with them after their first piece, and by its last place when it comes first; the compass's stays the compass's beside a name card; a quick-time event's is nobody's.
    hp::Env env = Plain();
    env.words = hp::Words{};
    env.tagsRead = true;
    const hp::Seen box = TurnedDraw(-5, 15, 0.62f, -0.88f, 0.1, hp::kBackdropPs, 6), text = TurnedDraw(-5, 15, 0.66f, -0.86f, 1.0, hp::kTextPs, 240), mask = Flat(0.95f, -0.84f, hp::kMaskPs, 6);
    hp::Run run, first, lost, card, prompts;
    const hp::Decision a = hp::Decide(box, env, run), b = hp::Decide(mask, env, run), c = hp::Decide(text, env, run);
    const auto same = [&](const hp::Decision& p, const hp::Decision& q) {
        eyefx::Viewport v[2], w[2];
        return hp::Viewports(env.eyes, p.at, 5, v) && hp::Viewports(env.eyes, q.at, 5, w) && std::memcmp(v, w, sizeof(v)) == 0;
    };
    hp::Env next = env;
    next.maskPanel = hp::kTips, next.maskX = 0.95f, next.maskY = -0.84f;
    const hp::Decision again = hp::Decide(mask, next, first), none = hp::Decide(mask, env, lost);
    const hp::Seen compass = Recorded("play", 28);
    hp::Decide(TurnedDraw(-5, -15, -1.0f, -0.88f, 1.0, hp::kTextPs, 240), env, card);
    const hp::Decision left = hp::Decide(compass, env, card);
    hp::Decide(text, env, prompts);
    hp::Decide(Flat(0.0f, -0.7f, hp::kIconPs, 6, 64, 64, hp::kBc3), env, prompts);
    const hp::Decision qteMask = hp::Decide(Flat(0.0f, -0.7f, hp::kMaskPs, 6), env, prompts);
    Report("p15d", "the tips' mask drawn where their text is, also when it comes before it; the compass's after a name card still the compass's; another piece's never the tips'",
           a.what == hp::What::kWords && b.what == hp::What::kWords && b.mask && !a.mask && same(a, b) && same(b, c) && again.what == hp::What::kWords && same(again, c) &&
               none.what != hp::What::kWords && left.what == hp::What::kOut && left.panel == hp::kCompass && qteMask.what != hp::What::kWords,
           "%d %d %d, %d, %d; %d; %d", int(a.what), int(b.what), int(c.what), int(again.what), int(none.what), int(left.what), int(qteMask.what));
    // A quick-time event's prompt (a button's shapes, its mask, its letter, HOLD) in a scripted scene and in a seat, only while one waits; the subtitle keeps its own panel; a bar across the picture stays.
    int placed = 0, idle = 0, wide = 0, lines = 0;
    for (int seat = 0; seat < 2; ++seat)
        for (float y : {-0.62f, -0.75f, -0.86f})
            for (int waits = 0; waits < 2; ++waits) {
                hp::Env e = env;
                e.subtitles = !seat, e.onFoot = false, e.qte = waits != 0;
                hp::Run r;
                lines += hp::Decide(Flat(-0.09f, -0.95f), e, r).panel == hp::kSubtitles;
                const hp::Seen pieces[] = {Flat(0.0f, y, hp::kIconPs, 6, 64, 64, hp::kBc3), Flat(0.01f, y - 0.01f, hp::kMaskPs, 54), Flat(-0.004f, y - 0.01f, hp::kTextPs, 6),
                                           Flat(-0.03f, y + 0.09f, hp::kTextPs, 24)};
                hp::Seen bar = Flat(0.0f, y, hp::kMaskPs, 6);
                bar.clip.m[0] = 3.0e-5f;
                for (const hp::Seen& p : pieces) {
                    hp::Seen small = p;
                    small.clip.m[0] = p.ps == hp::kTextPs ? 2e-5f : 3e-6f;
                    const hp::Decision d = hp::Decide(small, e, r);
                    (waits ? placed : idle) += hp::Moves(d) && d.panel == hp::kPrompt;
                }
                hp::Run alone;
                wide += waits && hp::Moves(hp::Decide(bar, e, alone));
            }
    hp::Env scene = env;
    scene.subtitles = scene.qte = true;
    int others = 0;
    for (const char* name : {"play", "comrades", "pause", "dialog"})
        others += Walk(g_frames[name], scene).moved;
    Report("p15e", "a quick-time event's prompt on the prompt's panel in a scene and in a seat while it waits, not else; the subtitle beside it on its own; a bar as wide as the picture and everything else of a scene left",
           placed == 24 && idle == 0 && wide == 0 && lines == 12 && others == 0, "%d of 24, %d with none waiting; %d bars; %d of 12 subtitles; %d others", placed, idle, wide, lines, others);
    std::ifstream in("src\\hudplacerun.cpp", std::ios::binary), g("src\\hudgame.cpp", std::ios::binary);
    std::string code((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>()), game((std::istreambuf_iterator<char>(g)), std::istreambuf_iterator<char>());
    if (code.empty() || game.empty())
        return;
    code.erase(std::remove(code.begin(), code.end(), '\r'), code.end());  // (whichever ends the checkout's lines have)
    const size_t no = std::string::npos, lock = code.find("AcquireSRWLockShared(&g_tagLock);\n    const uint32_t tick = GetTickCount();");
    const bool w1 = code.find("if (leaves && corner >= 0 && WordsMask(s, g_env, g_run) < 0) {") != no, w2 = lock != no && code.find("if (!Fresh(tick, t.at, kTagFreshMs))", lock) != no,
               w3 = game.find("play.qte = input::QteAnyLive();") != no && code.find("g_env.qte = g_play.qte;") != no,
               w4 = code.find("g_corner = g_corner || (corner >= 0 && gate != Gate::kSubtitles);") != no;
    Report("p15w", "the wiring: the words' mask kept from the corner panels' way out, the tags' clock read under their lock, the quick-time event handed over, only the corner panels' own draws remembered",
           w1 && w2 && w3 && w4, "%s %s %s %s", w1 ? "yes" : "NO", w2 ? "yes" : "NO", w3 ? "yes" : "NO", w4 ? "yes" : "NO");
}

// tools\selftest.ps1's boxes about the two corner panels ("gamehud 1"), in shares of an eye's square: the panels as they're placed inside them, in both eyes.
void SelfTestBoxes() {
    std::ifstream in("tools\\selftest.ps1", std::ios::binary);
    const std::string code((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (code.empty()) {
        std::printf("p16  SKIP  no tools\\selftest.ps1 here\n");
        ++g_skipped;
        return;
    }
    const auto after = [&](const char* text) {
        const size_t at = code.find(text);
        return at == std::string::npos ? -1.0f : std::strtof(code.c_str() + at + std::strlen(text), nullptr);
    };
    const float width = after("$boxW = [int]("), top = after("$boxTop = [int]("), height = after("$boxH = [int]("), left = after("'HUD bottom left', [int]("), right = after("'HUD bottom right', [int](");
    const hp::Env env = Plain();
    float room = 1.0f;
    for (float E : {2160.0f, 2400.0f})
        for (int p : {hp::kAmmo, hp::kCompass}) {
            hp::Eyes eyes = env.eyes;
            eyes.pixels = E;
            const hp::Spot s = hp::SpotOf(env.words, p);
            eyefx::Viewport v[2];
            hp::Viewports(eyes, hp::OnPanel(s, s.size), int(0.5f * eyefx::HudDisparity(eyes.ipd, E, eyes.fov, s.depth)), v);
            const float side = p == hp::kAmmo ? 1.0f : -1.0f, x0 = p == hp::kAmmo ? right : left;
            for (int e = 0; e < 2; ++e) {
                const float a = (X(v[e], side * 0.919f) - e * E) / E, b = (X(v[e], side * 0.998f) - e * E) / E, t = Y(v[e], -0.939f) / E, u = Y(v[e], -1.0f) / E;
                room = std::min({room, std::min(a, b) - x0, x0 + width - std::max(a, b), t - top, top + height - u});
            }
        }
    const bool asks = code.find("WriteFile $weapon \"standin 1`r`ngamehud 1\"") != std::string::npos && code.find("$hud = Since $hudFrom | Select-String $hudCount") != std::string::npos;
    Report("p16", "tools\\selftest.ps1 asks for the game's HUD, counts from there on, and looks for both corner panels where they are placed", width > 0 && left > 0 && right > 0 && room > 0.0f && asks,
           "%.3f of an eye's side to spare at least; %s", room, asks ? "asked for" : "NOT asked for");
}

// Which of the game's tags are the squad's names, by the type of their component's data: in both images, by each type's own first function and table.
void Types(const std::string& folder) {
    struct Kind {
        const char* name;
        bool names;
    };
    constexpr Kind kinds[] = {{"UINametagSPCompData", true}, {"UINametagCoopCompData", true}, {"UINametagCompData", true}, {"UIMapmarkertagCompData", false},
                              {"UIInteractionCompData", false}, {"UITrackingtagCompData", false}, {"UIAlerttagCompData", false}};
    for (const char* file : {"bf3_mem.exe", "bf3_mem_20261210_update.exe"}) {
        std::ifstream in(folder + "\\" + file, std::ios::binary);
        const std::vector<uint8_t> image((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        if (image.empty()) {
            std::printf("p14  SKIP  no %s\\%s\n", folder.c_str(), file);
            ++g_skipped;
            continue;
        }
        constexpr uint32_t kObject = 0x1000;  // (an object of the test's own: its first word the table under test)
        uint32_t table = 0;
        const auto read = [&](uint32_t va, uint8_t* out, size_t n) {
            if (va == kObject && n == 4)
                return std::memcpy(out, &table, 4), true;
            const size_t at = va - gamebuild::kImageBase;
            if (va < gamebuild::kImageBase || at + n > image.size())
                return false;
            std::memcpy(out, image.data() + at, n);
            return true;
        };
        std::string said;
        int right = 0, refused = 0;
        std::vector<uint32_t> gets[std::size(kinds)];
        for (size_t i = 0; i + 6 <= image.size(); ++i) {
            if (image[i] != 0xB8 || image[i + 5] != 0xC3)
                continue;
            uint32_t type, data, text;
            std::memcpy(&type, &image[i + 1], 4);
            char name[48] = "";
            if (!read(type, reinterpret_cast<uint8_t*>(&data), 4) || !read(data, reinterpret_cast<uint8_t*>(&text), 4) || !read(text, reinterpret_cast<uint8_t*>(name), 47))
                continue;
            for (size_t k = 0; k < std::size(kinds); ++k)
                if (std::strcmp(name, kinds[k].name) == 0)
                    gets[k].push_back(gamebuild::kImageBase + static_cast<uint32_t>(i));
        }
        // (A table is a class's own when the class's making writes it into the object: mov [esi], table.)
        const auto written = [&](uint32_t t) {
            uint8_t code[6] = {0xC7, 0x06};
            std::memcpy(code + 2, &t, 4);
            return std::search(image.begin(), image.end(), std::begin(code), std::end(code)) != image.end();
        };
        for (size_t k = 0; k < std::size(kinds); ++k) {
            bool found = false;
            for (size_t i = 0; i + 4 <= image.size() && !found; i += 4) {
                uint32_t v;
                std::memcpy(&v, &image[i], 4);
                if (std::find(gets[k].begin(), gets[k].end(), v) == gets[k].end())
                    continue;
                table = gamebuild::kImageBase + static_cast<uint32_t>(i);
                char name[48] = "";
                found = written(table) && hp::TypeName(read, kObject, name, sizeof(name)) && std::strcmp(name, kinds[k].name) == 0 && hp::IsNames(name) == kinds[k].names;
            }
            right += found;
            if (!found)
                said += std::string(" ") + kinds[k].name + " NOT found (" + std::to_string(gets[k].size()) + ")";
        }
        char name[48] = "";
        for (uint32_t t : {0u, 4u, gamebuild::kImageBase, gamebuild::kImageBase + 0x1000u, 0xFFFFFFF0u}) {
            table = t;
            refused += !hp::TypeName(read, kObject, name, sizeof(name));
        }
        refused += !hp::TypeName(read, 0u, name, sizeof(name));
        Report("p14", file, right == int(std::size(kinds)) && refused == 6, "%d of %zu component data types told by their own tables, the three names' alone the squad's names%s; %d of 6 wrong objects refused",
               right, std::size(kinds), said.c_str(), refused);
    }
    std::ifstream in("src\\hudgame.cpp", std::ios::binary);
    const std::string code((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (code.empty())
        return;
    const size_t no = std::string::npos, out = code.find("xy[0] = OutAcross("), gate = code.find("if (p.name && g_namesOut.load(std::memory_order_relaxed)) {"), add = code.find("AddTag(", gate);
    Report("p14w", "the wiring: a name's place changed only in the updater's own copy, after the game's own sum, and not kept as a tag of the world", gate != no && out != no && gate < out && add != no && out < add &&
           code.find("g_namesOut.store(tags && !Names(w) && !jet") != no, "%s", gate != no && out != no ? "yes" : "NO");
}

}  // namespace

int main(int argc, char** argv) {
    if (!ReadFrames()) {
        Report("p0", "the recorded draws read (run from the project's folder)", false, "no tools\\testdata\\hud_draws_1221.txt here");
        return g_failed;
    }
    Classes();
    When();
    Places();
    Depths();
    Broken();
    WordsRead();
    Count();
    Rounds();
    Images(argc > 1 ? argv[1] : "build");
    TagPoints();
    TagsHeld();
    FlatPanels();
    TagNumbers();
    Corners();
    Empty();
    Types(argc > 1 ? argv[1] : "build");
    GameWords();
    SelfTestBoxes();
    std::printf("hudplacetest: %d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed;
}
