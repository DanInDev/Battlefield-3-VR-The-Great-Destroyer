// The cards of the player's own controller (src/cardshow.h), checked:
//   a1  every act on every controller: a button that is there (a Quest: no D-pad, no View), named with its hand; what has no button is refused, exactly those
//   a2  the controllers' names as the headsets' runtimes give them
//   a3  every picture: the controller and the lit control are there and in the ring, it moves, never more pieces than the card takes; the tank's cabin's two:
//       both controllers with the screen between them go from his face or to it, in the ring all the way, their grips lit at the screen's ends
//   a4  the words fit, for every act of every controller with the longest words of the lessons; what takes two lines more is broken well, both of one size
//   a5  in a quarter of a second, out in 0.4, one over the other
//   a6  where it stands: under the sight and the cross, as wide as wanted, still while he looks about a little, after him on foot, with the seat in a seat
//   a7  the mod's own code from Show to the window on Windows' software device: both eyes, the animation moving, the state put back, nothing with "cards 0", nothing
//       for a button that isn't there, out of the way of a tip and a quick-time event, and what it costs
//   a8  the lines that hook it in
// Usage: cardshowtest       (the exit code is the number of failed checks)
//        cardshowtest cost  what one takes on this PC's own graphics card, in eyes 2700 pixels wide (by hand, not in the suite)
#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <string>
#include <vector>

#include "../src/cabinrun.h"
#include "../src/cardart.h"
#include "../src/carddraw.h"
#include "../src/cardfade.h"
#include "../src/cardplace.h"
#include "../src/cardrun.h"
#include "../src/cardshow.h"
#include "../src/cardtext.h"
#include "../src/input.h"
#include "../src/log.h"
#include "../src/mountseat.h"
#include "../src/overlay.h"
#include "../src/skin.h"
#include "../src/tankrun.h"
#include "../src/tutorial_run.h"

// ---- The game's side ----
namespace test {
std::vector<std::string> g_log;
bool g_qte = false, g_scene = false, g_fight = false, g_tank = false, g_blurred = false, g_paused = false;
int g_eyes = 2;
}  // namespace test
void Log(const char* format, ...) {
    char line[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    test::g_log.push_back(line);
}
namespace input {
bool QteAnyLive() { return test::g_qte; }
bool KnifePromptLive() { return false; }
bool QteFightLive() { return test::g_fight; }
bool InCutscene() { return test::g_scene; }
int OnFoot() { return test::g_tank ? 0 : 1; }
}  // namespace input
namespace mountseat {
jetseat::Kind Jet() { return jetseat::Kind::kNone; }
bool Seated() { return false; }
bool InVehicle() { return false; }
}  // namespace mountseat
namespace tankrun {
std::atomic<bool> g_driving{false};
}
namespace skin {
bool GamePaused() { return test::g_paused; }
}
namespace crewrun {
std::atomic<int> g_seat{0};
}
namespace overlay {
int EyePicturesSoFar() { return test::g_eyes; }
bool PictureBlurred() { return test::g_blurred; }
int LastFramePictures() { return test::g_eyes; }
bool LastFrameBlurred() { return test::g_blurred; }
}  // namespace overlay
namespace tutorialrun {
std::atomic<bool> g_up{false};
}

namespace {

using namespace cardart;
using cardkeys::kActs;
using cardkeys::kFamilies;
using cardshow::Act;
using gripicon::Camera;
using gripicon::kDegree;

int g_counted = 0, g_failed = 0, g_skipped = 0;
void Report(const char* id, const char* what, bool ok, const char* format, ...) {
    char said[700];
    va_list args;
    va_start(args, format);
    std::vsnprintf(said, sizeof(said), format, args);
    va_end(args);
    ++g_counted, g_failed += !ok;
    std::printf("%s  %s  %s: %s\n", id, ok ? "ok  " : "FAIL", what, said);
}
double Seconds() {
    LARGE_INTEGER f, t;
    QueryPerformanceFrequency(&f), QueryPerformanceCounter(&t);
    return static_cast<double>(t.QuadPart) / static_cast<double>(f.QuadPart);
}

// ---- a1 ----
void Keys() {
    // What each controller has, a hand at a time (left, right): beside a trigger and a grip.
    struct Has {
        Family f;
        const char* left;
        const char* right;
    };
    static constexpr Has kHas[] = {{Family::kFrame, "s", "sABXY"}, {Family::kQuest, "sXY", "sAB"}, {Family::kIndex, "sAB", "sAB"}, {Family::kPico, "sXY", "sAB"},
                                   {Family::kVive, "pm", "pm"},    {Family::kMixed, "spm", "sp"},  {Family::kPlain, "sXY", "sAB"}};
    int shown = 0, wrong = 0;
    std::string none, bad;
    for (const Has& h : kHas)
        for (int a = 1; a < kActs; ++a) {
            const Key k = cardkeys::KeyOf(h.f, static_cast<Act>(a));
            if (k.part == Part::kNone) {
                none += std::string(none.empty() ? "" : ", ") + cardkeys::FamilyName(h.f) + " " + cardkeys::ActName(static_cast<Act>(a));
                continue;
            }
            ++shown;
            const char* const on = k.left ? h.left : h.right;
            bool ok = *k.name != 0;
            switch (k.part) {
            case Part::kStick: ok &= std::strchr(on, 's') != nullptr; break;
            case Part::kPad: ok &= std::strchr(on, 'p') != nullptr; break;
            case Part::kMenu: ok &= std::strchr(on, 'm') != nullptr; break;
            case Part::kFaceA: case Part::kFaceB: case Part::kFaceX: case Part::kFaceY: ok &= k.letter && std::strchr(on, k.letter) != nullptr; break;
            default: break;
            }
            const std::string name = k.name;
            for (const char* no : {"D-PAD", "DPAD", "VIEW", "SELECT", "STEAM", "SYSTEM"})  // (the cabin's two name what is done, no button: "THE FULL VIEW")
                ok &= name.find(no) == std::string::npos || k.how == How::kPush || k.how == How::kPull;
            ok &= h.f != Family::kQuest || (name.find("PAD") == std::string::npos && name.find("MENU") == std::string::npos);
            // (Named by the hand it is in, where the name has a hand at all; the letter on its cap as the name says.)
            const bool left = name.find("LEFT ") != std::string::npos, right = name.find("RIGHT ") != std::string::npos;
            if (!k.both && k.part != Part::kThumb && k.part != Part::kHead)
                ok &= k.letter && !left && !right ? true : left ? k.left : right && !k.left;
            if (k.letter)
                ok &= name.back() == k.letter;
            if (!ok)
                ++wrong, bad += " " + std::string(cardkeys::FamilyName(h.f)) + ":" + name;
        }
    Report("a1", "a button that is there, by its name and hand", !wrong, "%d cards on %d controllers%s%s", shown, kFamilies, wrong ? "; wrong:" : "", bad.c_str());
    const std::string wanted = "the Vive wands A, the Vive wands B, the Vive wands A held, the Vive wands B held, Windows Mixed Reality's B, Windows Mixed Reality's B held";
    Report("a1", "refused, for want of a button", none == wanted, "%s", none.c_str());
}

// ---- a2 ----
void Names() {
    struct Named {
        const char* path;
        Family f;
    };
    static constexpr Named kNamed[] = {{"valve/frame_controller_valve", Family::kFrame}, {"valve/frame_controller", Family::kFrame}, {"oculus/touch_controller", Family::kQuest},
        {"meta/touch_controller_plus", Family::kQuest}, {"meta/touch_plus_controller", Family::kQuest}, {"facebook/touch_controller_pro", Family::kQuest},
        {"meta/touch_pro_controller", Family::kQuest}, {"meta/touch_controller_quest_2", Family::kQuest}, {"valve/index_controller", Family::kIndex},
        {"bytedance/pico4_controller", Family::kPico}, {"bytedance/pico_neo3_controller", Family::kPico}, {"bytedance/pico4s_controller", Family::kPico},
        {"htc/vive_controller", Family::kVive}, {"htc/vive_cosmos_controller", Family::kPlain}, {"htc/vive_focus3_controller", Family::kPlain},
        {"hp/mixed_reality_controller", Family::kPlain}, {"microsoft/motion_controller", Family::kMixed}, {"khr/simple_controller", Family::kPlain}, {"made/up", Family::kPlain}};
    std::string bad;
    for (const Named& n : kNamed) {
        Family f = Family::kCount;
        if (!cardkeys::FamilyOf((std::string("/interaction_profiles/") + n.path).c_str(), f) || f != n.f)
            bad += std::string(" ") + n.path;
    }
    Family keep = Family::kIndex;
    const bool stays = !cardkeys::FamilyOf("(none)", keep) && !cardkeys::FamilyOf(nullptr, keep) && keep == Family::kIndex;
    Report("a2", "the controllers by their profiles", bad.empty() && stays, "%d of them%s%s; one asleep: the last known %s", static_cast<int>(std::size(kNamed)), bad.empty() ? "" : ", wrong:", bad.c_str(),
           stays ? "stays" : "IS LOST");
}

// ---- a3 ----
double Light(const ga::Picture& p, float reach) {  // the summed cover within so far of the ring's middle
    double sum = 0.0;
    for (int y = 0; y < p.f.h; ++y)
        for (int x = 0; x < p.f.w; ++x) {
            const float ux = p.f.x0 + (x + 0.5f) / p.f.perUnit, uy = p.f.y0 + (y + 0.5f) / p.f.perUnit;
            if (ux * ux + uy * uy < reach * reach)
                sum += p.at[(static_cast<size_t>(y) * p.f.w + x) * 4 + 3];
        }
    return sum / (p.f.perUnit * p.f.perUnit);
}
void Pictures() {
    constexpr float per = 0.42f;
    const Alike alike(per);
    int drawn = 0, pieces = 0;
    double least = 1e9, most = 0.0, moves = 1e9;
    std::string bad;
    for (int f = 0; f < kFamilies; ++f)
        for (int a = 1; a < kActs; ++a) {
            const Family family = static_cast<Family>(f);
            const Key k = cardkeys::KeyOf(family, static_cast<Act>(a));
            if (k.part == Part::kNone)
                continue;
            ++drawn;
            const Art art = Paint(family, k, 0, Text{}, per, alike);
            bool ok = art.layer.size() == kLayers;
            const double body = Light(art.layer[kBase], 118.0f), lit = Light(art.layer[kLit], 1000.0f), inside = Light(art.layer[kLit], 138.0f);
            least = (std::min)(least, lit), most = (std::max)(most, lit);
            ok &= body > 4000.0 && lit > 250.0 && inside > 0.93 * lit;
            // Every moment of it: never too many pieces, all of them numbers, and it isn't a still.
            ga::Picture was(Canvas(per));
            double moved = 0.0;
            const float period = Period(k);
            for (int n = 0; n <= 60; ++n) {
                const Sprites s = At(k, art.spot, 0, period * n / 60.0f);
                pieces = (std::max)(pieces, s.count);
                for (int i = 0; i < s.count; ++i)
                    ok &= std::isfinite(s.s[i].at[0] + s.s[i].at[1] + s.s[i].alpha + s.s[i].m[0]) && s.s[i].alpha >= -0.001f && s.s[i].alpha <= 1.001f && s.s[i].layer >= 0 && s.s[i].layer < kLayers;
                if (n % 20)
                    continue;
                ga::Picture now(Canvas(per));
                Compose(art, s, 1.0f, now);
                double off = 0.0;
                for (size_t i = 0; i < now.at.size(); ++i)
                    off += std::fabs(now.at[i] - was.at[i]);
                if (n)
                    moved = (std::max)(moved, off / (per * per));
                was = std::move(now);
            }
            moves = (std::min)(moves, moved);
            ok &= moved > 250.0;
            if (!ok) {
                char one[160];
                std::snprintf(one, sizeof(one), " [%s %s: body %.0f, lit %.0f, in the ring %.0f, moves %.0f]", cardkeys::FamilyName(family), cardkeys::ActName(static_cast<Act>(a)), body, lit, inside, moved);
                bad += one;
            }
        }
    Report("a3", "the pictures", bad.empty() && drawn == 183 && pieces < kMostSprites, "%d of them; the lit control %.0f to %.0f units large, moving by %.0f at least, %d pieces at the most%s", drawn, least, most,
           moves, pieces, bad.c_str());
}

// The tank's cabin's two cards, every controller's: what he carries (the pair with the screen) and the lit grips.
void Carried() {
    constexpr float per = 0.9f;
    const Alike alike(per);
    std::string bad;
    float widest = 0.0f, least = 1e9f, tall = 1e9f;
    for (int f = 0; f < kFamilies; ++f)
        for (const Act act : {Act::kSitBack, Act::kSitIn}) {
            const Family family = static_cast<Family>(f);
            const Key k = cardkeys::KeyOf(family, act);
            const Art art = Paint(family, k, 0, Text{}, per, alike);
            // Where they stand at rest, and at the end of the way (a push: from his face up the picture; a pull: down to it).
            const auto pair = [&](float t) {
                const Sprites s = At(k, art.spot, 0, t);
                for (int i = 0; i < s.count; ++i)
                    if (s.s[i].layer == kRipple)
                        return s.s[i];
                return Sprite{};
            };
            const Sprite a = pair(0.35f), b = pair(2.7f);
            const bool push = act == Act::kSitBack;
            bool ok = a.layer == kRipple && b.layer == kRipple && a.alpha > 0.99f && b.alpha > 0.99f && (push ? a.at[1] == 0.0f && b.at[1] < -35.0f : a.at[1] < -35.0f && b.at[1] == 0.0f);
            // (All of it that is solid, the glow left out, stays inside the ring's line.)
            const ga::Picture& p = art.layer[kRipple];
            float reach = 0.0f;
            for (int y = 0; y < p.f.h; ++y)
                for (int x = 0; x < p.f.w; ++x)
                    if (p.at[(static_cast<size_t>(y) * p.f.w + x) * 4 + 3] > 0.97f) {
                        const float ux = p.f.x0 + (x + 0.5f) / p.f.perUnit, uy = p.f.y0 + (y + 0.5f) / p.f.perUnit;
                        for (const Sprite& at : {a, b})
                            reach = (std::max)(reach, std::hypot(ux, uy + at.at[1]));
                    }
            ok &= reach < ga::kRing - 5.0f;
            // The lit grips go with it, one at each end of the screen (a wand's two at each), white while they are held, and gone with it before it begins anew.
            const auto grips = [&](float t, float (&x)[2], float& y, float& white, float& alpha) {
                const Sprites s = At(k, art.spot, 0, t);
                int n = 0;
                x[0] = 1e9f, x[1] = -1e9f;
                for (int i = 0; i < s.count; ++i)
                    if (s.s[i].layer == kLit)
                        ++n, x[0] = (std::min)(x[0], s.s[i].at[0]), x[1] = (std::max)(x[1], s.s[i].at[0]), y = s.s[i].at[1], white = s.s[i].white, alpha = s.s[i].alpha;
                return n;
            };
            float x[2], y0 = 0.0f, y1 = 0.0f, white0 = 0.0f, white1 = 0.0f, alpha = 0.0f;
            const int n = grips(0.35f, x, y0, white0, alpha);
            ok &= n == (family == Family::kVive ? 4 : 2) && std::fabs(x[0] + x[1]) < 0.01f && x[1] > 40.0f;
            grips(2.7f, x, y1, white1, alpha);
            ok &= white0 == 0.0f && white1 > 0.99f && std::fabs((y1 - y0) - (b.at[1] - a.at[1])) < 0.01f;
            grips(Period(k) - 0.01f, x, y1, white1, alpha);
            ok &= alpha < 0.01f;
            // Large enough to be seen: the lit grip's own size, a unit 2 minutes of arc.
            const ga::Picture& l = art.layer[kLit];
            float box[4] = {1e9f, 1e9f, -1e9f, -1e9f};
            for (int y = 0; y < l.f.h; ++y)
                for (int xx = 0; xx < l.f.w; ++xx)
                    if (l.at[(static_cast<size_t>(y) * l.f.w + xx) * 4 + 3] > 0.97f) {
                        const float ux = l.f.x0 + (xx + 0.5f) / l.f.perUnit, uy = l.f.y0 + (y + 0.5f) / l.f.perUnit;
                        box[0] = (std::min)(box[0], ux), box[1] = (std::min)(box[1], uy), box[2] = (std::max)(box[2], ux), box[3] = (std::max)(box[3], uy);
                    }
            least = (std::min)(least, box[2] - box[0]), tall = (std::min)(tall, box[3] - box[1]), widest = (std::max)(widest, reach);
            ok &= box[2] - box[0] > 9.0f && box[3] - box[1] > 23.0f;
            if (!ok) {
                char one[200];
                std::snprintf(one, sizeof(one), " [%s %s: reaches %.0f, from %.0f to %.0f, %d grips, %.0f x %.0f]", cardkeys::FamilyName(family), cardkeys::ActName(act), reach, a.at[1], b.at[1], n,
                              box[2] - box[0], box[3] - box[1]);
                bad += one;
            }
        }
    Report("a3", "the tank's cabin's two", bad.empty(), "from his face and to it on %d controllers, no further out than %.0f of the ring's %.0f units; the grips lit at the screen's ends, %.0f by %.0f units at the least%s", kFamilies, widest,
           ga::kRing, least, tall, bad.c_str());
}

// ---- a4 ----
void Words() {
    static constexpr const char* kLongest[] = {"DRIVE", "CROUCH", "LIE DOWN", "TURN THE TURRET", "SELECT MISSILE", "HOLD THE ROOF GUN", "LOOK LEFT, LOOK RIGHT", "LOOK FAR RIGHT", "CLOSE THE CANOPY", "THERMAL VIEW", ""};
    int fit = 0, all = 0;
    std::string bad;
    std::set<std::string> seen;
    for (int f = 0; f < kFamilies; ++f)
        for (int a = 1; a < kActs; ++a) {
            const Key k = cardkeys::KeyOf(static_cast<Family>(f), static_cast<Act>(a));
            for (const char* words : kLongest) {
                if (k.part == Part::kNone || !seen.insert(std::string(k.name) + "/" + words).second)
                    continue;
                ++all;
                Text t;
                bool ok = cardtext::Make(k.name, words, kPerUnit, t) && t.lines >= 1;
                for (int i = 0; ok && i < t.lines; ++i)
                    ok = t.line[i].w > 20 && t.line[i].w <= kWordsWide * kPerUnit && t.line[i].h > 10;
                fit += ok;
                if (!ok)
                    bad += std::string(" [") + k.name + ": " + words + "]";
            }
        }
    Report("a4", "the words fit", fit == all, "%d of %d%s", fit, all, bad.c_str());
    // The cabin's two have a line for the deed and two for how: nothing lost, both of one size, neither much longer than the other; all else as ever, two at the most.
    bool two = true;
    for (int a = 1; a < kActs; ++a) {
        const Act act = static_cast<Act>(a);
        const Key k = cardkeys::KeyOf(Family::kQuest, act);
        if (k.part == Part::kNone)
            continue;
        Text t;
        const bool made = cardtext::Make(k.name, cardkeys::Sample(act), kPerUnit, t), cabin = act == Act::kSitBack || act == Act::kSitIn;
        two &= made && (cabin ? t.lines == 3 && t.line[1].h == t.line[2].h && t.line[1].w <= kWordsWide * kPerUnit && t.line[2].w <= kWordsWide * kPerUnit && (std::min)(t.line[1].w, t.line[2].w) > 0.6f * (std::max)(t.line[1].w, t.line[2].w)
                              : t.lines <= 2);
    }
    Text none;
    const bool word = !cardtext::Make("HOLD A", "SUPERCALIFRAGILISTICEXPIALIDOCIOUSLYLONG", kPerUnit, none) && none.lines == 1;  // (nowhere to break: the control alone)
    Report("a4", "three lines", two && word, "the cabin's two alone have three, broken into halves of one size: %s; one word too long for a line leaves the control's name: %s", two ? "yes" : "NO", word ? "yes" : "NO");
}

// ---- a5 ----
void Fades() {
    cardfade::Fade f;
    double t = 0.0, full = -1.0, gone = -1.0;
    const double dt = 1.0 / 144.0;
    for (; t < 1.0; t += dt) {
        f.Step(3, t, dt);
        if (full < 0.0 && f.now.Alpha() >= 1.0f)
            full = t;
    }
    const double from = t;
    for (; t < from + 1.0; t += dt)
        if (!f.Step(-1, t, dt) && gone < 0.0)
            gone = t - from;
    Report("a5", "in and out", std::fabs(full - 0.25) < 0.02 && std::fabs(gone - 0.40) < 0.02 && f.now.picture < 0, "there after %.2f s, gone after %.2f s", full, gone);
    for (int i = 0; i < 100; ++i)
        f.Step(1, t += dt, dt);
    f.Step(2, t += dt, dt);
    const bool both = f.now.picture == 2 && f.old.picture == 1 && f.old.up > 0.9f && f.now.up < 0.1f;
    for (int i = 0; i < 6; ++i)
        f.Step(2, t += dt, dt);
    const float left = f.old.up;
    f.Step(1, t += dt, dt);  // (asked for again while it goes)
    const bool back = f.now.picture == 1 && f.now.up >= left && f.old.picture == 2;
    for (int i = 0; i < 100; ++i)
        f.Step(1, t += dt, dt);
    Report("a5", "one over the other", both && back && f.old.picture < 0 && f.now.up == 1.0f, "the old one goes as the new one comes: %s; asked for again on its way out it comes back: %s", both ? "yes" : "NO", back ? "yes" : "NO");
}

// ---- a6 ----
Camera Look(float yaw, float pitch, float roll = 0.0f) {  // degrees: to the right, up, clockwise
    const float a = yaw * kDegree, b = pitch * kDegree, r = roll * kDegree;
    const float forward[3] = {std::sin(a) * std::cos(b), std::sin(b), -std::cos(a) * std::cos(b)};
    const float level[3] = {std::cos(a), 0.0f, std::sin(a)};
    float over[3];
    gripicon::Cross(level, forward, over);
    Camera c;
    for (int i = 0; i < 3; ++i) {
        c.rows[i] = level[i] * std::cos(r) - over[i] * std::sin(r);
        c.rows[3 + i] = over[i] * std::cos(r) + level[i] * std::sin(r);
        c.rows[6 + i] = -forward[i];
    }
    c.eye[0] = 10.0f, c.eye[1] = 2.0f, c.eye[2] = -30.0f;
    c.fov = 100.0f * kDegree, c.aspect = 1.0f;
    c.along[0] = -0.032f, c.along[1] = 0.032f;
    return c;
}
void Quaternion(const float* rows, float (&q)[4]) {  // rows: right, up, back
    const float t = rows[0] + rows[4] + rows[8];
    const float m[3][3] = {{rows[0], rows[3], rows[6]}, {rows[1], rows[4], rows[7]}, {rows[2], rows[5], rows[8]}};
    const float w = 0.5f * std::sqrt((std::max)(1e-9f, 1.0f + t));
    q[3] = w, q[0] = (m[2][1] - m[1][2]) / (4 * w), q[1] = (m[0][2] - m[2][0]) / (4 * w), q[2] = (m[1][0] - m[0][1]) / (4 * w);
}
struct Where {
    float aside = 0.0f, under = 0.0f, metres = 0.0f, wide = 0.0f, tilt = 0.0f, facing = 0.0f, top = 0.0f;
};
Where Seen(const Camera& c, const gripicon::Placed& p) {
    const float to[3] = {p.at[0] - c.eye[0], p.at[1] - c.eye[1], p.at[2] - c.eye[2]};
    const float x = gripicon::Dot(to, c.rows), y = gripicon::Dot(to, c.rows + 3), z = -gripicon::Dot(to, c.rows + 6);
    Where w;
    w.metres = std::sqrt(gripicon::Dot(to, to));
    w.aside = std::atan2(x, z) / kDegree, w.under = -std::atan2(y, std::sqrt(x * x + z * z)) / kDegree;
    w.wide = 2.0f * std::atan(0.5f * kWordsWide * p.unit / w.metres) / kDegree;
    w.tilt = std::atan2(gripicon::Dot(p.right, c.rows + 3), gripicon::Dot(p.right, c.rows)) / kDegree;
    float face[3];
    gripicon::Cross(p.right, p.up, face);
    w.facing = -gripicon::Dot(face, to) / w.metres;  // 1: its picture's side straight at him
    w.top = w.under - std::atan(160.0f * p.unit / w.metres) / kDegree;
    return w;
}
void Places() {
    constexpr double dt = 1.0 / 72.0;
    gripicon::Placed p;
    cardplace::Stand s;
    s.Step(Look(30, -4), nullptr, nullptr, dt, true, p);
    const Where up = Seen(Look(30, -4), p);
    Report("a6", "as it comes up", p.ok && std::fabs(up.aside) < 0.1f && up.top > 8.5f && up.under < 20.0f && up.metres > 1.19f && up.metres < 1.51f && std::fabs(up.wide - 14.0f) < 0.3f && std::fabs(up.tilt) < 0.1f && up.facing > 0.999f,
           "%.1f degrees aside, its middle %.1f under the look and its glow's top %.1f, %.2f m away, %.1f degrees wide, tilted %.1f, facing him %.3f", up.aside, up.under, up.top, up.metres, up.wide, up.tilt, up.facing);
    // On foot: a small look about leaves it, a turn takes it along, softly, and it ends under the look.
    const gripicon::Placed was = p;
    for (int i = 0; i < 72; ++i)
        s.Step(Look(33, -3), nullptr, nullptr, dt, false, p);
    const bool still = !std::memcmp(was.at, p.at, sizeof(p.at));
    float step = 0.0f, last = 0.0f;
    for (int i = 0; i < 216; ++i) {
        s.Step(Look(93, -3), nullptr, nullptr, dt, false, p);
        step = (std::max)(step, std::fabs(s.yaw - (i ? last : 30.0f))), last = s.yaw;
    }
    const Where after = Seen(Look(93, -3), p);
    Report("a6", "on foot", still && std::fabs(after.aside) < 1.0f && std::fabs(after.under - 15.5f) < 1.0f && step < 6.0f, "still while he looks 3 degrees off: %s; 60 degrees round it comes after him, %.1f degrees a frame at the most, to %.1f aside and %.1f under", still ? "yes" : "NO",
           step, after.aside, after.under);
    // On foot with his head tilted it stays upright; looking up and down it never comes over the sight.
    float nearest = 99.0f;
    for (int pitch = -85; pitch <= 80; pitch += 5) {
        cardplace::Stand one;
        gripicon::Placed q;
        one.Step(Look(10, 0), nullptr, nullptr, dt, true, q);
        for (int i = 0; i < 216; ++i)
            one.Step(Look(10, static_cast<float>(pitch)), nullptr, nullptr, dt, false, q);
        const Where w = Seen(Look(10, static_cast<float>(pitch)), q);
        nearest = (std::min)(nearest, w.facing > 0.99f ? w.top : -99.0f);
    }
    Report("a6", "never over the sight", nearest > 4.5f, "its glow's top %.1f degrees or more under the look on foot (5 degrees of it leave it where it is), wherever he looks from 85 degrees down to 80 up", nearest);
    // In a seat: his head turns, it stays with the seat; the seat turns and rolls, it goes along as if bolted on.
    const auto seated = [&](cardplace::Stand& st, const Camera& seat, float yaw, float pitch, const float* moved, bool fresh, gripicon::Placed& q, Camera& eyes) {
        const Camera head = Look(yaw, pitch);
        eyes = seat;
        for (int j = 0; j < 3; ++j)  // (the head's rows, given in the seat's axes, put into the world)
            for (int i = 0; i < 3; ++i)
                eyes.rows[3 * j + i] = head.rows[3 * j] * seat.rows[i] + head.rows[3 * j + 1] * seat.rows[3 + i] + head.rows[3 * j + 2] * seat.rows[6 + i];
        float turn[4], rows[9];
        Quaternion(head.rows, turn);
        cardplace::SeatOf(eyes.rows, turn, rows);
        float off = 0.0f;
        for (int i = 0; i < 9; ++i)
            off = (std::max)(off, std::fabs(rows[i] - seat.rows[i]));
        st.Step(eyes, rows, moved, dt, fresh, q);
        return off;
    };
    cardplace::Stand st;
    Camera eyes;
    float apart = seated(st, Look(0, 0), 5, -5, nullptr, true, p, eyes);
    const Where came = Seen(eyes, p);
    float drift = 0.0f;
    for (int i = 0; i < 100; ++i) {  // the jet turns, climbs and rolls; he looks about by 12 degrees
        const Camera seat = Look(i * 3.0f, i * 0.4f, i * 3.6f);
        apart = (std::max)(apart, seated(st, seat, 5.0f + 12.0f * std::sin(i * 0.3f), -5, nullptr, false, p, eyes));
        const Where w = Seen(seat, p);
        const Where at = [&] {
            cardplace::Stand one;
            gripicon::Placed q;
            Camera e;
            seated(one, Look(0, 0), 5, -5, nullptr, true, q, e);
            return Seen(Look(0, 0), q);
        }();
        drift = (std::max)(drift, (std::max)(std::fabs(w.aside - at.aside), std::fabs(w.under - at.under)));
    }
    Report("a6", "in a seat", apart < 0.001f && drift < 0.05f && std::fabs(came.aside) < 0.1f, "the seat found again under his head's turn within %.5f; it turns and rolls with it within %.2f degrees", apart, drift);
    // He looks down onto it (men beside the road, over the gun's sight): it makes way, and is back in its place once he looks level again. A
    // glance down leaves it.
    float low = 99.0f, back = 0.0f;
    for (int pitch = -8; pitch >= -70; pitch -= 2) {
        cardplace::Stand one;
        gripicon::Placed q;
        Camera e;
        seated(one, Look(70, 0), 5, 0, nullptr, true, q, e);
        for (int i = 0; i < 180; ++i)  // (from 43 degrees down it is lost to him first: 1.2 s, then it goes by the look on its way)
            seated(one, Look(70, 0), 5, static_cast<float>(pitch), nullptr, false, q, e);
        const Where w = Seen(e, q);
        low = (std::min)(low, w.under < 0.0f ? -w.under - 10.0f : w.top);  // (its words end 10 degrees under its middle)
        for (int i = 0; i < 250; ++i)
            seated(one, Look(70, 0), 5, 0, nullptr, false, q, e);
        back = (std::max)(back, std::fabs(Seen(e, q).under - 15.5f));
    }
    cardplace::Stand glance;
    gripicon::Placed g0, g1;
    seated(glance, Look(0, 0), 0, 0, nullptr, true, g0, eyes);
    for (int i = 0; i < 14; ++i)
        seated(glance, Look(0, 0), 0, -12, nullptr, false, g1, eyes);
    const bool stays = std::fabs(g0.at[0] - g1.at[0]) + std::fabs(g0.at[1] - g1.at[1]) + std::fabs(g0.at[2] - g1.at[2]) < 0.001f;
    Report("a6", "never over the sight in a seat", low > 2.9f && back < 10.0f && stays, "looking 8 to 70 degrees down for 2.5 s it is %.1f degrees or more clear of the look; level again it is within %.1f degrees of its place; a glance of 0.2 s leaves it: %s",
           low, back, stays ? "yes" : "NO");
    // In the tank's driver's seat it stands to the left, clear of the tank's own line under the look (7 degrees left to 13 right, 19 to 23 under), as it comes up, as the turret turns with
    // him, after a look away and after a look down.
    {
        cardplace::Stand tank;
        gripicon::Placed q;
        const auto drive = [&](const Camera& hull, float yaw, float pitch, bool fresh) {
            const Camera head = Look(yaw, pitch);
            eyes = hull;
            for (int j = 0; j < 3; ++j)
                for (int i = 0; i < 3; ++i)
                    eyes.rows[3 * j + i] = head.rows[3 * j] * hull.rows[i] + head.rows[3 * j + 1] * hull.rows[3 + i] + head.rows[3 * j + 2] * hull.rows[6 + i];
            float turn[4], rows[9];
            Quaternion(head.rows, turn);
            cardplace::SeatOf(eyes.rows, turn, rows);
            tank.Step(eyes, rows, nullptr, dt, fresh, q, cardplace::kAsideDriving);
            return Seen(eyes, q);
        };
        const Where up2 = drive(Look(0, 0), 0, 0, true);
        float nearest2 = 99.0f;
        for (int i = 0; i < 1300; ++i) {  // (looked at where it has come to rest: on its way round after a look aside it passes under the look)
            const float yaw = i < 200 ? 0.0f : i < 600 ? 50.0f : 0.0f, pitch = i > 1000 ? -14.0f : 0.0f;
            const Where w = drive(Look(i * 0.5f, 0), yaw, pitch, false);
            if (i == 199 || i == 599 || i == 999 || i == 1299)
                nearest2 = (std::min)(nearest2, std::fabs(w.aside) - 0.5f * w.wide);
        }
        Report("a6", "in the tank's driver's seat", up2.aside < -15.0f && up2.aside + 0.5f * up2.wide < -8.0f && std::fabs(up2.under - 15.5f) < 1.0f && std::fabs(up2.facing) > 0.99f && nearest2 > 7.5f,
               "%.1f degrees to the left and %.1f under, its right edge %.1f from the middle; turning, looking away and down never nearer than %.1f", -up2.aside, up2.under, -(up2.aside + 0.5f * up2.wide), nearest2);
    }
    // In the tank's cabin the same card stands before the screens: nearer, as large to the eye and in the same place; one that is up as he sits back glides there.
    {
        cardplace::Stand tank;
        gripicon::Placed q;
        const Camera at = Look(20, 0);
        float turn[4] = {0, 0, 0, 1}, rows[9];
        cardplace::SeatOf(at.rows, turn, rows);
        tank.Step(at, rows, nullptr, dt, true, q, cardplace::kAsideDriving, cardplace::kAway);
        const Where out = Seen(at, q);
        float step2 = 0.0f, was2 = out.metres, off = 0.0f;
        for (int i = 0; i < 144; ++i) {
            tank.Step(at, rows, nullptr, dt, false, q, cardplace::kAsideDriving, cardplace::kAwayCabin);
            const Where w = Seen(at, q);
            step2 = (std::max)(step2, was2 - w.metres), was2 = w.metres;
            off = (std::max)(off, (std::max)(std::fabs(w.aside - out.aside), (std::max)(std::fabs(w.under - out.under), std::fabs(w.wide - out.wide))));
        }
        cardplace::Stand anew;
        gripicon::Placed r;
        anew.Step(at, rows, nullptr, dt, true, r, cardplace::kAsideDriving, cardplace::kAwayCabin);
        const Where in = Seen(at, r);
        Report("a6", "in the tank's cabin", in.metres > 0.40f && in.metres < 0.47f && std::fabs(was2 - in.metres) < 0.01f && step2 < 0.08f && off < 0.05f && std::fabs(in.wide - out.wide) < 0.05f && std::fabs(in.aside - out.aside) < 0.05f,
               "%.2f m away (the screens %.2f), %.1f degrees wide and %.1f to the left as in the full view; one that is up glides there, %.0f mm a frame at the most", in.metres, 0.50f, in.wide, -in.aside, step2 * 1000.0f);
    }
    // He looks away: it waits, then comes before him; he leans: it stays where it is.
    int frames = 0;
    for (; frames < 600; ++frames) {
        seated(st, Look(0, 0), 60, 0, nullptr, false, p, eyes);
        if (std::fabs(Seen(eyes, p).aside) < 2.0f)
            break;
    }
    const float moved0[3] = {0, 0, 0}, moved1[3] = {0.10f, 0.02f, -0.05f};
    cardplace::Stand lean;
    gripicon::Placed a, b;
    seated(lean, Look(40, 10, 20), 0, 0, moved0, true, a, eyes);
    const Camera seat = Look(40, 10, 20);
    seated(lean, seat, 0, 0, moved1, false, b, eyes);
    float by = 0.0f;  // (the eye given is the same: the card is to stand so much the other way)
    for (int i = 0; i < 3; ++i) {
        const float want = -(seat.rows[i] * moved1[0] + seat.rows[3 + i] * moved1[1] + seat.rows[6 + i] * moved1[2]);
        by = (std::max)(by, std::fabs(b.at[i] - a.at[i] - want));
    }
    Report("a6", "looked away, leant", frames > 80 && frames < 400 && by < 0.0005f, "60 degrees aside it comes round after %.1f s; as he leans 11 cm it stays within %.1f mm", frames * dt, by * 1000.0f);
}

// ---- a7 ----
template <typename T>
void Let(T*& p) {
    if (p)
        p->Release();
    p = nullptr;
}
struct Chain final : IDXGISwapChain {  // the window's, of which the Present asks its device and its picture
    ID3D11Device* device = nullptr;
    ID3D11Texture2D* window = nullptr;
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void**) override { return E_NOINTERFACE; }
    ULONG STDMETHODCALLTYPE AddRef() override { return 1; }
    ULONG STDMETHODCALLTYPE Release() override { return 1; }
    HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID, UINT, const void*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(REFGUID, const IUnknown*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID, UINT*, void*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetParent(REFIID, void**) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetDevice(REFIID id, void** out) override { return device->QueryInterface(id, out); }
    HRESULT STDMETHODCALLTYPE Present(UINT, UINT) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE GetBuffer(UINT, REFIID id, void** out) override { return window->QueryInterface(id, out); }
    HRESULT STDMETHODCALLTYPE SetFullscreenState(BOOL, IDXGIOutput*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetFullscreenState(BOOL*, IDXGIOutput**) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetDesc(DXGI_SWAP_CHAIN_DESC*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE ResizeBuffers(UINT, UINT, UINT, DXGI_FORMAT, UINT) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE ResizeTarget(const DXGI_MODE_DESC*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetContainingOutput(IDXGIOutput**) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetFrameStatistics(DXGI_FRAME_STATISTICS*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetLastPresentCount(UINT*) override { return E_NOTIMPL; }
};
struct Screen {
    int side = 1000;
    ID3D11DeviceContext* ctx = nullptr;
    ID3D11Texture2D* staging = nullptr;
    ID3D11RenderTargetView* target = nullptr;
    Chain chain;
    bool Start(D3D_DRIVER_TYPE driver = D3D_DRIVER_TYPE_WARP) {
        const D3D_FEATURE_LEVEL level = D3D_FEATURE_LEVEL_11_0;
        if (FAILED(D3D11CreateDevice(nullptr, driver, nullptr, 0, &level, 1, D3D11_SDK_VERSION, &chain.device, nullptr, &ctx)))
            return false;
        D3D11_TEXTURE2D_DESC d{};
        d.Width = 2 * side, d.Height = side, d.MipLevels = d.ArraySize = 1, d.Format = DXGI_FORMAT_R8G8B8A8_UNORM, d.SampleDesc.Count = 1, d.BindFlags = D3D11_BIND_RENDER_TARGET;
        if (FAILED(chain.device->CreateTexture2D(&d, nullptr, &chain.window)) || FAILED(chain.device->CreateRenderTargetView(chain.window, nullptr, &target)))
            return false;
        d.BindFlags = 0, d.Usage = D3D11_USAGE_STAGING, d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        return SUCCEEDED(chain.device->CreateTexture2D(&d, nullptr, &staging));
    }
    void Stop() { Let(target), Let(staging), Let(chain.window), Let(ctx), Let(chain.device); }
    std::vector<uint8_t> Back() {
        std::vector<uint8_t> all(static_cast<size_t>(side) * side * 8);
        ctx->CopyResource(staging, chain.window);
        D3D11_MAPPED_SUBRESOURCE m{};
        if (SUCCEEDED(ctx->Map(staging, 0, D3D11_MAP_READ, 0, &m))) {
            for (int y = 0; y < side; ++y)
                std::memcpy(&all[static_cast<size_t>(y) * side * 8], static_cast<const uint8_t*>(m.pData) + static_cast<size_t>(y) * m.RowPitch, static_cast<size_t>(side) * 8);
            ctx->Unmap(staging, 0);
        }
        return all;
    }
};
int Said(const char* what) {
    int n = 0;
    for (const std::string& l : test::g_log)
        n += l.find(what) != std::string::npos;
    return n;
}
void Weapon(const char* text, std::string* left = nullptr) {
    char copy[200];
    strcpy_s(copy, text);
    cardrun::ReadWords(copy);
    if (left)
        *left = copy;
}
constexpr float kGround[4] = {0.043f, 0.063f, 0.078f, 1.0f};
// The card's own drawing of one that is ready, a pixel of it for a pixel of the window, against the same layers laid together here.
void AsOnSheets(Screen& s, Family family, Act act, const char* words, float t, const char* what) {
    cardkeys::Key key;
    Spot spot;
    int side = 0, picture = -1;
    for (const double end = Seconds() + 60.0; Seconds() < end && ((picture = carddraw::Ask(family, act, words)) < 0 || !carddraw::Prepare(s.ctx, picture));)
        Sleep(4);
    carddraw::Item item;
    if (!carddraw::About(picture, key, spot, side)) {
        Report("a7", what, false, "its picture was never ready");
        return;
    }
    item.picture = picture, item.alpha = 1.0f, item.sprites = At(key, spot, side, t);
    float box[4];
    Box(box);
    const int w = static_cast<int>(std::lround((box[2] - box[0]) * kPerUnit)), h = static_cast<int>(std::lround((box[3] - box[1]) * kPerUnit));
    for (int i = 0; i < 4; ++i)  // (a pixel of it for a pixel of the window)
        item.corners[0][i][0] = -1.0f + 2.0f * (i & 1 ? w : 0) / s.side, item.corners[0][i][1] = 1.0f - 2.0f * (i & 2 ? h : 0) / s.side, item.corners[0][i][2] = 0.5f, item.corners[0][i][3] = 1.0f;
    item.in[0] = true;
    s.ctx->ClearRenderTargetView(s.target, kGround);
    carddraw::Draw(s.ctx, s.chain.window, &item, 1);
    const std::vector<uint8_t> gpu = s.Back();
    Text text;
    cardtext::Make(key.name, words, kPerUnit, text);
    const Art art = Paint(family, key, side, text, kPerUnit, Alike(kPerUnit));
    ga::Picture cpu(Canvas(kPerUnit));
    Compose(art, item.sprites, 1.0f, cpu);
    double off = 0.0;
    int many = 0;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
            for (int k = 0; k < 3; ++k) {
                const float* c = &cpu.at[(static_cast<size_t>(y) * w + x) * 4];
                const float d = std::fabs(c[k] + kGround[k] * (1.0f - c[3]) - gpu[(static_cast<size_t>(y) * 2 * s.side + x) * 4 + k] / 255.0f);
                off += d, many += d > 0.12f;
            }
    off /= 3.0 * w * h;
    Report("a7", what, off < 0.004 && many < w * h * 3 / 200, "off by %.4f on average, %d of %d numbers by more than 0.12", off, many, w * h * 3);
}
// A frame as the mod makes it: the hands' step, each eye's picture, the Present.
void Frame(Screen& s, bool step = true) {
    s.ctx->ClearRenderTargetView(s.target, kGround);
    XrPosef head{};
    head.orientation.w = 1.0f;
    if (step)
        cardrun::Step(head);
    const Camera c = Look(0, 0);
    if (cardrun::Up())
        for (int eye = 0; eye < 2; ++eye)
            cardrun::EyePicture(eye, c);
    cardrun::Present(&s.chain);
}
template <typename Done>
double Frames(Screen& s, double seconds, Done done) {
    const double from = Seconds();
    while (Seconds() - from < seconds) {
        Frame(s);
        if (done())
            return Seconds() - from;
        Sleep(4);
    }
    return -1.0;
}
int Changed(const Screen& s, const std::vector<uint8_t>& p, const std::vector<uint8_t>& than, int eye, float* middle = nullptr) {
    int n = 0;
    double sum = 0.0;
    for (int y = 0; y < s.side; ++y)
        for (int x = 0; x < s.side; ++x) {
            const size_t at = (static_cast<size_t>(y) * 2 * s.side + eye * s.side + x) * 4;
            if (std::abs(p[at] - than[at]) + std::abs(p[at + 1] - than[at + 1]) + std::abs(p[at + 2] - than[at + 2]) > 12)
                ++n, sum += x;
        }
    if (middle)
        *middle = n ? static_cast<float>(sum / n) : 0.0f;
    return n;
}
void Whole(Screen& s) {
    s.ctx->ClearRenderTargetView(s.target, kGround);
    const std::vector<uint8_t> plain = s.Back();
    std::string left;
    Weapon("vibration 1\ncards 1\nhold 2\n", &left);
    Report("a7", "its own lines taken out", left == "vibration 1\n       \nhold 2\n" && Said("Cards: the pictures of the player's own controller are on") == 1, "the rest of weapon.txt left as it was");
    // Nothing asked: not a pixel, no thread, one flag.
    const double from = Seconds();
    for (int i = 0; i < 20000; ++i)
        cardrun::Step(XrPosef{{0, 0, 0, 1}, {}});
    const double idle = (Seconds() - from) / 20000.0 * 1e6;
    Frame(s);
    Report("a7", "none asked for", s.Back() == plain && !cardrun::Up() && !cardshow::Up() && idle < 1.0, "not a pixel changed; %.3f us a frame", idle);

    cardrun::NoteProfile("/interaction_profiles/valve/frame_controller_valve");
    cardshow::Show({Act::kLeftStickMove, "DRIVE"});
    const double seen = Frames(s, 60.0, [] { return cardshow::Up(); });
    Frames(s, 0.5, [] { return false; });
    const std::vector<uint8_t> first = s.Back();
    Frames(s, 0.9, [] { return false; });
    const std::vector<uint8_t> later = s.Back();
    float at[2];
    const int n[2] = {Changed(s, first, plain, 0, &at[0]), Changed(s, first, plain, 1, &at[1])};
    const float apart = at[0] - at[1], want = s.side / (2.0f * std::tan(50.0f * kDegree)) * 0.064f / (1.3f * std::cos(15.5f * kDegree));
    const int moved = Changed(s, later, first, 0);
    Report("a7", "one asked for", seen >= 0.0 && n[0] > 8000 && std::abs(n[0] - n[1]) < n[0] / 40 && std::fabs(apart - want) < 0.8f && moved > 80 && Said("Cards: \"LEFT STICK: DRIVE\" comes up (the Steam Frame's, on foot") == 1,
           "there %.2f s after; %d pixels in the left eye, %d in the right, %.1f apart (%.1f wanted for 1.3 m); %d of them moved within a second", seen, n[0], n[1], apart, want, moved);
    // The same picture as the sheets have it: the card's own layers laid together here.
    AsOnSheets(s, Family::kFrame, Act::kLeftStickMove, "DRIVE", 0.45f, "as on the sheets");
    // The game's own state as it was.
    {
        ID3D11BlendState *blend = nullptr, *blend2 = nullptr;
        D3D11_BLEND_DESC bd{};
        bd.RenderTarget[0].RenderTargetWriteMask = 5;
        s.chain.device->CreateBlendState(&bd, &blend);
        D3D11_BUFFER_DESC cb{};
        cb.ByteWidth = 64, cb.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        ID3D11Buffer *buffer = nullptr, *vs = nullptr, *ps = nullptr;
        s.chain.device->CreateBuffer(&cb, nullptr, &buffer);
        const float factor[4] = {0.1f, 0.2f, 0.3f, 0.4f};
        Frame(s);
        s.ctx->OMSetBlendState(blend, factor, 0x1234), s.ctx->OMSetRenderTargets(1, &s.target, nullptr), s.ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);
        s.ctx->VSSetConstantBuffers(0, 1, &buffer), s.ctx->PSSetConstantBuffers(0, 1, &buffer);
        const D3D11_VIEWPORT port{3, 4, 50, 60, 0.1f, 0.9f};
        s.ctx->RSSetViewports(1, &port);
        cardrun::Step(XrPosef{{0, 0, 0, 1}, {}});
        cardrun::EyePicture(0, Look(0, 0));
        cardrun::Present(&s.chain);
        float factor2[4];
        UINT mask = 0, ports = 1;
        ID3D11RenderTargetView* rt = nullptr;
        D3D11_PRIMITIVE_TOPOLOGY topology;
        D3D11_VIEWPORT port2{};
        s.ctx->OMGetBlendState(&blend2, factor2, &mask), s.ctx->OMGetRenderTargets(1, &rt, nullptr), s.ctx->IAGetPrimitiveTopology(&topology), s.ctx->RSGetViewports(&ports, &port2);
        s.ctx->VSGetConstantBuffers(0, 1, &vs), s.ctx->PSGetConstantBuffers(0, 1, &ps);
        const bool same = blend2 == blend && !std::memcmp(factor, factor2, sizeof(factor)) && mask == 0x1234 && rt == s.target && topology == D3D11_PRIMITIVE_TOPOLOGY_LINELIST && !std::memcmp(&port, &port2, sizeof(port)) && vs == buffer && ps == buffer;
        ID3D11Buffer* none = nullptr;
        s.ctx->VSSetConstantBuffers(0, 1, &none), s.ctx->PSSetConstantBuffers(0, 1, &none);
        s.ctx->OMSetBlendState(nullptr, nullptr, 0xFFFFFFFF);
        Let(blend), Let(blend2), Let(rt), Let(vs), Let(ps), Let(buffer);
        Report("a7", "the game's state", same, "%s", same ? "as it was, its shaders' constants too" : "CHANGED");
    }
    // Out of the way of a tip and a quick-time event, and back; one blurred picture, one flat view: nothing drawn.
    tutorialrun::g_up = true;
    const double tip = Frames(s, 3.0, [] { return !cardshow::Up(); });
    tutorialrun::g_up = false;
    const bool back = Frames(s, 10.0, [] { return cardshow::Up(); }) >= 0.0;
    Frames(s, 0.4, [] { return false; });
    test::g_qte = true;  // (a trigger live in play: the jet's checklist, the tank's drive. It is what the cards are for)
    const bool plainStep = Frames(s, 0.6, [] { return !cardshow::Up(); }) < 0.0;
    test::g_scene = true;
    const double qte = Frames(s, 3.0, [] { return !cardshow::Up(); });
    Frames(s, 0.7, [] { return false; });
    const bool why = Said("Cards: \"LEFT STICK: DRIVE\" makes way: a quick-time event") == 1;
    test::g_scene = test::g_qte = false;
    const bool again = Frames(s, 10.0, [] { return cardshow::Up(); }) >= 0.0;
    Frames(s, 0.3, [] { return false; });
    test::g_blurred = true;
    Frame(s);
    const bool blurred = s.Back() == plain;
    test::g_blurred = false, test::g_eyes = 1;
    Frame(s);
    const bool one = s.Back() == plain;
    test::g_eyes = 2, test::g_paused = true;
    Frame(s);
    const bool paused = s.Back() == plain;
    test::g_paused = false;
    test::g_blurred = true;
    const bool unseen = Frames(s, 2.0, [] { return !cardshow::Up(); }) >= 0.0;
    Frames(s, 0.6, [] { return false; });
    const bool whyBlurred = Said("Cards: \"LEFT STICK: DRIVE\" makes way: the game's picture is blurred") == 1;
    test::g_blurred = false;
    const bool seenAgain = Frames(s, 2.0, [] { return cardshow::Up(); }) >= 0.0;
    Report("a7", "seen is what was drawn", plainStep && why && unseen && whyBlurred && seenAgain, "a live trigger in play leaves it: %s; what a quick-time event of a scene holds back is said: %s; not \"up\" behind the game's blur: %s, said: %s, up again after: %s",
           plainStep ? "yes" : "NO", why ? "yes" : "NO", unseen ? "yes" : "NO", whyBlurred ? "yes" : "NO", seenAgain ? "yes" : "NO");
    Report("a7", "out of the way", tip > 0.25 && tip < 1.5 && qte > 0.25 && qte < 1.5 && back && again && blurred && one && paused, "a tip: gone in %.2f s and back; a quick-time event: %.2f s and back; the pause menu, its blur and one flat view: nothing drawn (%s)", tip, qte,
           blurred && one && paused ? "yes" : "NO");
    // Another one over it; hidden; a button that isn't there; the switch.
    cardshow::Show({Act::kRightTrigger, "FIRE"});
    const bool other = Frames(s, 60.0, [] { return Said("Cards: \"RIGHT TRIGGER: FIRE\" comes up") == 1; }) >= 0.0;
    Frames(s, 0.5, [] { return false; });
    cardshow::Hide();
    const double hidden = Frames(s, 3.0, [] { return !cardshow::Up(); });
    Frame(s);
    Report("a7", "another one, and hidden", other && hidden > 0.25 && hidden < 1.5 && s.Back() == plain && !cardrun::Up() && Said("Cards: \"RIGHT TRIGGER: FIRE\" goes after") == 1, "gone %.2f s after Hide, the picture as before it", hidden);
    cardrun::NoteProfile("/interaction_profiles/htc/vive_controller");
    cardshow::Show({Act::kButtonA, "CHANGE GUN"});
    Frames(s, 0.4, [] { return false; });
    const bool refused = !cardshow::Up() && Said("isn't shown: a Vive wand has no button for it") == 1 && !cardrun::Can(Act::kButtonA) && cardrun::Can(Act::kRightTrigger) && !cardrun::Can(Act::kNone);
    cardshow::Show({Act::kRightTrigger, "FIRE"});
    Weapon("cards 0\n");
    Frames(s, 0.4, [] { return false; });
    const bool off = !cardshow::Up() && !cardrun::Can(Act::kRightTrigger) && s.Back() == plain && Said("off (weapon.txt cards 0)") == 1;
    cardrun::ReadWords(nullptr);
    const bool on = Frames(s, 60.0, [] { return cardshow::Up(); }) >= 0.0;
    cardshow::Hide();
    Report("a7", "a button that isn't there; the switch", refused && off && on, "refused and said once: %s; \"cards 0\" nothing: %s; no line again: %s", refused ? "yes" : "NO", off ? "yes" : "NO", on ? "there" : "NOT THERE");
    // The tank's cabin: its two cards by the test's word, the second while he sits back; as on the sheets, their two controllers moved and mirrored.
    tankrun::g_driving = test::g_tank = true;
    Weapon("cardtest 26 1\n");
    const bool back26 = Frames(s, 60.0, [] { return Said("Cards: \"SIT BACK IN THE TANK: HOLD BOTH GRIPS BESIDE YOUR FACE, PUSH AWAY\" comes up (the Quest's, fixed to the seat") == 1; }) >= 0.0;
    cabinrun::g_out = true;
    Weapon("cardtest 27 1\n");
    const bool in27 = Frames(s, 60.0, [] { return Said("Cards: \"BACK TO THE FULL VIEW: GRIP THE SCREEN'S SIDES, PULL IT TO YOUR FACE\" comes up (the Quest's, fixed to the seat") == 1; }) >= 0.0;
    Frames(s, 1.0, [] { return false; });
    // (Seen from both eyes 0.44 m away: 64 mm between them are 8 degrees there, 3 at the other cards' 1.3 m.)
    const std::vector<uint8_t> cabin = s.Back();
    float side2[2];
    const int m[2] = {Changed(s, cabin, plain, 0, &side2[0]), Changed(s, cabin, plain, 1, &side2[1])};
    const float apart2 = side2[0] - side2[1], perMetre = s.side / (2.0f * std::tan(50.0f * kDegree)) * 0.064f / (std::cos(15.5f * kDegree) * std::cos(16.0f * kDegree));
    Report("a7", "the tank's cabin's two", back26 && in27 && m[0] > 8000 && std::abs(m[0] - m[1]) < m[0] / 10 && std::fabs(apart2 - perMetre / cardplace::kAwayCabin) < 0.06f * perMetre / cardplace::kAwayCabin,
           "both came up: %s; the second %.0f pixels apart in the two eyes (%.0f wanted for %.2f m)", back26 && in27 ? "yes" : "NO", apart2, perMetre / cardplace::kAwayCabin, cardplace::kAwayCabin);
    Weapon(""), cabinrun::g_out = tankrun::g_driving = test::g_tank = false;
    Frames(s, 2.0, [] { return !cardshow::Up(); });
    test::g_log.clear();
    AsOnSheets(s, Family::kVive, Act::kSitBack, cardkeys::Sample(Act::kSitBack), 1.5f, "the first as on the sheets");
    // The test's word; the seat; the headset off.
    tankrun::g_driving = test::g_tank = true;
    test::g_fight = true;  // (the test's word is seen through that too)
    Weapon("cardtest 20 0\n");
    const bool shown = Frames(s, 60.0, [] { return Said("Cards: \"HOLD X: RELOAD\" comes up (the Steam Frame's, fixed to the seat") == 1; }) >= 0.0;
    Weapon("");
    const bool over = Frames(s, 5.0, [] { return !cardshow::Up(); }) >= 0.0 && Said("cardtest over") == 1;
    tankrun::g_driving = test::g_tank = test::g_fight = false;
    cardshow::Show({Act::kRightTrigger, "FIRE"});
    Frames(s, 60.0, [] { return cardshow::Up(); });
    Sleep(350);
    for (int i = 0; i < 120 && cardshow::Up(); ++i)
        Frame(s, false), Sleep(5);
    const bool asleep = !cardshow::Up();
    cardshow::Hide();
    Report("a7", "the test's word, the headset off", shown && over && asleep, "\"cardtest 20 0\" in a tank: %s, gone with its line: %s; the hands' step not run: %s", shown ? "shown, fixed to the seat" : "NOT SHOWN", over ? "yes" : "NO", asleep ? "gone" : "STILL THERE");
    float took = 0.0f;
    for (int i = 0; i < 4; ++i)
        took = (std::max)(took, carddraw::PaintedIn(i));
    {
        const Alike alike(kPerUnit);
        const double begun = Seconds();
        const Key k = cardkeys::KeyOf(Family::kQuest, Act::kLeftStickFlickLeft);
        Text t;
        cardtext::Make(k.name, "SELECT GUN", kPerUnit, t);
        Paint(Family::kQuest, k, 0, t, kPerUnit, alike);
        std::printf("     painting one took the mod's own thread %.2f s at the most here; one by itself %.2f s\n", took, Seconds() - begun);
    }
}

// ---- a8 ----
void Wiring() {
    struct Line {
        const char* path;
        const char* what;
    };
    static constexpr Line kLines[] = {{"src/xr_runtime.cpp", "cardrun::Step(head);"}, {"src/xr_runtime.cpp", "cardrun::Present(swap);"}, {"src/gripicon_run.cpp", "cardrun::EyePicture(picture, b.camera);"},
        {"src/gripicon_run.cpp", "if (cardrun::Up())"}, {"src/gripicon_run.cpp", "g_event.Shown(now)) || cardrun::Up()"}, {"src/tutorial_run.cpp", "f.card = cardrun::Up()"}, {"src/input.cpp", "cardrun::NoteProfile(name);"},
        {"src/skin.cpp", "cardrun::ReadWords(nullptr);"}, {"src/skin.cpp", "cardrun::ReadWords(text);"}};
    std::string bad;
    for (const Line& l : kLines) {
        FILE* f = nullptr;
        std::string all;
        if (fopen_s(&f, l.path, "rb") == 0 && f) {
            char part[65536];
            for (size_t n; (n = std::fread(part, 1, sizeof(part), f)) > 0;)
                all.append(part, n);
            std::fclose(f);
        }
        if (all.find(l.what) == std::string::npos)
            bad += std::string(" [") + l.path + ": " + l.what + "]";
    }
    Report("a8", "hooked in", bad.empty(), "%d lines%s%s", static_cast<int>(std::size(kLines)), bad.empty() ? "" : ", not there:", bad.c_str());
}


void Cost() {
    Screen s;
    s.side = 2700;
    if (!s.Start(D3D_DRIVER_TYPE_HARDWARE)) {
        std::printf("no graphics card here\n");
        return;
    }
    carddraw::Start();
    int picture = -1;
    for (const double end = Seconds() + 60.0; Seconds() < end && (!carddraw::Ready(s.chain.device, nullptr) || (picture = carddraw::Ask(Family::kFrame, Act::kLeftStickFlickLeft, "SELECT GUN")) < 0);)
        Sleep(5);
    double put = 0.0;
    for (bool there = false; picture >= 0 && !there;) {
        const double from = Seconds();
        there = carddraw::Prepare(s.ctx, picture);
        put = (std::max)(put, Seconds() - from);
        s.ctx->Flush();
    }
    cardkeys::Key key;
    Spot spot;
    int side = 0;
    if (!carddraw::About(picture, key, spot, side))
        return;
    D3D11_QUERY_DESC q{D3D11_QUERY_TIMESTAMP_DISJOINT, 0};
    ID3D11Query *disjoint = nullptr, *begin = nullptr, *end = nullptr;
    s.chain.device->CreateQuery(&q, &disjoint);
    q.Query = D3D11_QUERY_TIMESTAMP;
    s.chain.device->CreateQuery(&q, &begin), s.chain.device->CreateQuery(&q, &end);
    double gpu = 0.0, cpu = 0.0, most = 0.0;
    int frames = 0;
    for (int n = 0; n < 400; ++n) {
        carddraw::Item item;
        item.picture = picture, item.alpha = 1.0f, item.sprites = At(key, spot, side, n * 0.0139f);
        const Camera c = Look(0, 0);
        gripicon::Placed p;
        cardplace::Stand stand;
        stand.Step(c, nullptr, nullptr, 0.0139, true, p);
        float box[4];
        Box(box);
        for (int eye = 0; eye < 2; ++eye)
            item.in[eye] = gripicon::Corners(c, eye, p, box, item.corners[eye]);
        s.ctx->ClearRenderTargetView(s.target, kGround);
        s.ctx->Begin(disjoint), s.ctx->End(begin);
        const double from = Seconds();
        carddraw::Draw(s.ctx, s.chain.window, &item, 1);
        const double took = Seconds() - from;
        s.ctx->End(end), s.ctx->End(disjoint);
        D3D11_QUERY_DATA_TIMESTAMP_DISJOINT d{};
        UINT64 a = 0, b = 0;
        while (s.ctx->GetData(disjoint, &d, sizeof(d), 0) == S_FALSE)
            Sleep(0);
        if (d.Disjoint || !d.Frequency || s.ctx->GetData(begin, &a, sizeof(a), 0) != S_OK || s.ctx->GetData(end, &b, sizeof(b), 0) != S_OK || n < 20)
            continue;
        ++frames, gpu += static_cast<double>(b - a) / d.Frequency, cpu += took, most = (std::max)(most, took);
    }
    std::printf("one card in both eyes, %d frames: the graphics card %.3f ms, the processor %.3f ms (%.3f at the most); a layer put onto the card %.2f ms at the most\n", frames, gpu / (std::max)(1, frames) * 1e3,
                cpu / (std::max)(1, frames) * 1e3, most * 1e3, put * 1e3);
    Let(disjoint), Let(begin), Let(end);
    carddraw::Release();
    s.Stop();
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 1 && std::strcmp(argv[1], "cost") == 0) {
        Cost();
        return 0;
    }
    Keys();
    Names();
    Pictures();
    Carried();
    Words();
    Fades();
    Places();
    Screen s;
    if (s.Start()) {
        Whole(s);
        carddraw::Release();
    } else {
        std::printf("a7  SKIP  no software graphics card (WARP) here\n");
        ++g_skipped;
    }
    s.Stop();
    Wiring();
    std::printf("cardshowtest: %d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed;
}
