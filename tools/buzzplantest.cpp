// A vibration every controller really plays (src/buzzplan.h), no game, no headset:
//   p1  the runtimes by their own names, the controllers by their interaction profiles
//   p2  every pulse the mod asks for today (kToday below: docs/research/vibration.md's list), on every runtime and controller: never shorter nor weaker than
//       asked, never under what that controller plays; the ones a Quest's controller would have dropped printed
//   p3  what works stays: on the Steam Frame and the Index every pulse goes out as asked, to the last bit, none waits; on the Touch whatever shot was long
//       and strong enough does
//   p4  automatic fire at 600 to 1200 rounds a minute: no shot waits, none runs into the next
//   p5  a refused grip's two ticks, 60 ms apart as asked: two on every controller, with its rest between them, at 72 pictures a second
//   p6  a stronger click over a light tick goes at once; a run of ticks comes out as separate ones, the last never lost, none long after it was asked for
//   p7  "buzzleast 0": every pulse as before, none waits; "buzzleast 80": 80 ms at least
//   p8  the hello pulse: both hands together, one alone after 3 s, each once
//   p9  the hint: an old binding told from a new one, said once in ten starts
//   p10 weapon.txt's words
//   p11 the wiring in src (run from the project folder or the worktree)
//   p12 a player's own word for the strength (recoil.txt's, holsters.txt's, grenades.txt's "buzz"): what he turned down stays down, in step
//   p13 a shot made longer isn't cut off by a handle's pulse; where it wasn't made longer nothing waits
//   p14 SteamVR's own files (src/buzzsaved.h): where they are, the binding a player chose for this game and a controller, whose vibration it has; anything
//       not as expected is "not read", never "no vibration"
// The exit code is the number of failed checks.

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

#include "../src/buzzplan.h"
#include "../src/buzzsaved.h"
#include "../src/xrprofiles.h"

using namespace buzzplan;

namespace {
int g_failed = 0, g_checks = 0;
void Report(const char* id, bool ok, const char* fmt, ...) {
    char text[2048];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    ++g_checks;
    g_failed += ok ? 0 : 1;
    std::printf("%s %-4s %s\n", ok ? "ok  " : "FAIL", id, text);
}

const char* const kProfiles[] = {"/interaction_profiles/oculus/touch_controller",     "/interaction_profiles/valve/index_controller",
                                 "/interaction_profiles/valve/frame_controller",      "/interaction_profiles/htc/vive_controller",
                                 "/interaction_profiles/microsoft/motion_controller", "/interaction_profiles/hp/mixed_reality_controller",
                                 "/interaction_profiles/htc/vive_cosmos_controller",  "/interaction_profiles/htc/vive_focus3_controller",
                                 "/interaction_profiles/bytedance/pico4_controller",  "/interaction_profiles/khr/simple_controller"};
constexpr Pad kPads[] = {kTouch, kIndex, kFrame, kWand, kMotion, kReverb, kCosmos, kFocus3, kPico, kSimple};

// What the mod asks for today (src/hands.cpp, holster.h, usepoint.h, grenades.cpp, charges.cpp, ladder.cpp, finalerun.cpp, recoil.h), 2026-12-21.
struct Asked {
    const char* what;
    float amplitude, seconds;
    Kind kind;
};
const Asked kToday[] = {
    {"the empty gun's dry click", 0.15f, 0.015f, kTick},
    {"a hand met by a part of the gun", 0.15f, 0.020f, kTick},
    {"a charge's soft touch", 0.20f, 0.020f, kTick},
    {"the gun hand's share of a magazine home", 0.20f, 0.020f, kTick},
    {"a holster reached", 0.25f, 0.020f, kTick},
    {"a grenade's soft tick", 0.25f, 0.020f, kTick},
    {"a pump's way begun", 0.25f, 0.030f, kTick},
    {"a magazine's light tick", 0.30f, 0.025f, kTick},
    {"a pump at its end, a charge's light tick", 0.30f, 0.030f, kTick},
    {"a magazine's longer light tick", 0.30f, 0.040f, kTick},
    {"a grip refused (twice, 60 ms apart)", 0.50f, 0.015f, kTick},
    {"a holster's click", 0.50f, 0.020f, kTick},
    {"a magazine home, a ladder's rung", 0.50f, 0.030f, kTick},
    {"a handle back", 0.40f, 0.050f, kTick},
    {"a grenade or a charge taken", 0.50f, 0.040f, kTick},
    {"a handle home", 0.80f, 0.050f, kTick},
    {"a charge set", 0.70f, 0.060f, kTick},
    {"a grenade's strongest", 1.00f, 0.080f, kTick},
    {"a light gun's shot, the other hand", 0.27f, 0.015f, kShot},
    {"a rifle's shot, the other hand", 0.55f, 0.029f, kShot},
    {"a rifle's shot", 0.78f, 0.029f, kShot},
    {"a heavy gun's shot", 1.00f, 0.055f, kShot},
};

Pulse Of(const Asked& a) { return {a.amplitude, a.seconds, 0.0f}; }

std::string Text(const char* name) {
    std::ifstream f(std::string("src/") + name, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(f), {});
}
}  // namespace

int main() {
    // ---- p1 ----
    {
        const bool ways = WayOf("SteamVR/OpenXR") == kSteamVr && WayOf("VirtualDesktopXR") == kVdxr && WayOf("PimaxXR (Unofficial)") == kPimax && WayOf("Pimax OpenXR") == kPimax &&
                          WayOf("Oculus") == kMeta && WayOf("Windows Mixed Reality Runtime") == kWmr && WayOf("Varjo OpenXR Runtime") == kOtherWay && WayOf("") == kOtherWay &&
                          WayOf(nullptr) == kOtherWay;
        int pads = 0;
        for (size_t i = 0; i < std::size(kProfiles); ++i)
            pads += PadOf(kProfiles[i]) == kPads[i];
        bool own = true;  // every profile the mod has a mapping for is one with a rule of its own
        for (const xrprofiles::Profile& p : xrprofiles::kProfiles)
            own = own && PadOf(p.path) != kOtherPad;
        const bool newer = PadOf("/interaction_profiles/valve/frame_controller_valve") == kFrame && PadOf("/interaction_profiles/meta/touch_controller_plus") == kTouch &&
                           PadOf("/interaction_profiles/facebook/touch_controller_pro") == kTouch && PadOf("") == kOtherPad && PadOf(nullptr) == kOtherPad;
        Report("p1", ways && pads == 10 && own && newer, "the runtimes by name %d, %d of 10 controllers by profile, every profile of xrprofiles.h %d, the newer names %d", ways, pads, own, newer);
    }
    // ---- p2 ----
    {
        int bad = 0, tried = 0;
        for (int w = kOtherWay; w <= kWmr; ++w)
            for (int p = kOtherPad; p <= kSimple; ++p) {
                const Rule r = RuleOf(static_cast<Way>(w), static_cast<Pad>(p));
                for (const Asked& a : kToday) {
                    Hand h;
                    Pulse out = Of(a);
                    const bool now = Take(h, r, a.kind, 10.0, out);
                    ++tried;
                    bad += !now || out.seconds < a.seconds || out.seconds < r.least || out.amplitude < a.amplitude || out.amplitude < r.weakest || out.amplitude > 1.0f ||
                           out.seconds > std::max(a.seconds, r.least) + 1e-6f;
                }
                float before = -1.0f;
                for (float a = 0.05f; a <= 1.0f; a += 0.05f) {  // (a light one stays lighter than a stronger one)
                    const float s = Strength(r, a);
                    bad += s < before || s > 1.0f;
                    before = s;
                }
            }
        Report("p2", bad == 0 && tried > 1000, "%d pulses over 6 runtimes and 11 controllers: %d under what's asked or played", tried, bad);
        const Rule touch = RuleOf(kSteamVr, kTouch);
        int dropped = 0;
        std::printf("          a Quest's controller (%.0f ms, %.2f at least): as asked -> as sent\n", touch.least * 1000.0f, touch.weakest);
        for (const Asked& a : kToday) {
            Hand h;
            Pulse out = Of(a);
            Take(h, touch, a.kind, 10.0, out);
            const bool same = out.seconds == a.seconds && out.amplitude == a.amplitude;
            dropped += a.seconds < touch.least;
            std::printf("          %-42s %.2f %3.0f ms -> %.2f %3.0f ms%s\n", a.what, a.amplitude, a.seconds * 1000.0f, out.amplitude, out.seconds * 1000.0f, same ? "  (as it was)" : "");
        }
        std::printf("          %d of %d too short for it as asked\n", dropped, static_cast<int>(std::size(kToday)));
    }
    // ---- p3 ----
    {
        int bad = 0, tried = 0, kept = 0;
        for (const Pad p : {kFrame, kIndex, kTouch}) {
            const Rule r = RuleOf(kSteamVr, p);
            for (float amplitude = 0.4501f; amplitude <= 1.0f; amplitude += 0.05f)
                for (float seconds = 0.029f; seconds <= 0.120f; seconds += 0.002f) {
                    Hand h;
                    Pulse out{amplitude, seconds, 0.0f};
                    Take(h, r, kShot, 10.0, out);
                    ++tried;
                    bad += out.amplitude != amplitude || (seconds >= r.least && out.seconds != seconds) || (seconds < r.least && out.seconds != r.least);
                    kept += out.seconds == seconds;
                }
        }
        int changed = 0, waited = 0;
        for (const Pad p : {kFrame, kIndex})
            for (const Way w : {kSteamVr, kVdxr})
                for (const double apart : {0.012, 0.030, 0.060, 0.5}) {
                    Hand h;
                    double now = 10.0;
                    for (const Asked& a : kToday) {
                        Pulse out = Of(a);
                        waited += !Take(h, RuleOf(w, p), a.kind, now, out) || h.waits;
                        changed += out.amplitude != a.amplitude || out.seconds != a.seconds;
                        now += apart;
                    }
                }
        Report("p3", bad == 0 && changed == 0 && waited == 0,
               "the Steam Frame and the Index: %d of the mod's pulses changed, %d made to wait; shots stronger than 0.45 on those and the Touch: %d tried, %d not as they were where that was "
               "long enough (%d the same to the last bit)",
               changed, waited, tried, bad, kept);
    }
    // ---- p4 ----
    {
        int bad = 0;
        float shortest = 1.0f;
        for (int p = kOtherPad; p <= kSimple; ++p)
            for (const double rpm : {600.0, 750.0, 900.0, 1000.0, 1200.0}) {
                const Rule r = RuleOf(kSteamVr, static_cast<Pad>(p));
                Hand h;
                const double gap = 60.0 / rpm;
                const float asked = 0.029f;
                for (int i = 0; i < 20; ++i) {
                    Pulse out{0.8f, asked, 0.0f};
                    const bool now = Take(h, r, kShot, 10.0 + i * gap, out);
                    bad += !now || out.seconds < asked || (i > 0 && out.seconds > gap * 0.8 + 1e-5) || h.waits;
                    if (i && r.least >= 0.050f)
                        shortest = std::min(shortest, out.seconds);
                }
            }
        Report("p4", bad == 0 && shortest >= 0.0399f, "automatic fire at 600 to 1200 a minute: %d shots late or run into the next; the shortest on a slow motor %.0f ms", bad, shortest * 1000.0f);
    }
    // ---- p5 ----
    {
        int bad = 0;
        char worst[256] = "";
        double latest = 0.0;
        for (int w = kOtherWay; w <= kWmr; ++w)
            for (int p = kOtherPad; p <= kSimple; ++p) {
                const Rule r = RuleOf(static_cast<Way>(w), static_cast<Pad>(p));
                Hand h;
                std::vector<std::pair<double, Pulse>> out;
                bool second = false;
                for (int f = 0; f < 72; ++f) {
                    const double now = 5.0 + f / 72.0;
                    Pulse d;
                    if (Due(h, now, d))
                        out.push_back({now, d});
                    Pulse one{0.5f, 0.015f, 0.0f};
                    if (f == 0 || (!second && now - 5.0 >= 0.060)) {
                        second = second || f > 0;
                        if (Take(h, r, kTick, now, one))
                            out.push_back({now, one});
                    }
                }
                const double rest = out.size() == 2 ? out[1].first - out[0].first - out[0].second.seconds : -1.0;
                const bool ok = out.size() == 2 && rest >= r.apart - 1e-6 && out[1].second.seconds >= r.least;
                bad += !ok;
                latest = std::max(latest, out.size() == 2 ? out[1].first - 5.0 : 9.0);
                if (!ok)
                    snprintf(worst, sizeof(worst), "; %s by %s: %d pulses, %.0f ms between", PadWords(static_cast<Pad>(p)), WayWords(static_cast<Way>(w)), static_cast<int>(out.size()),
                             rest * 1000.0);
            }
        Report("p5", bad == 0 && latest < 0.130, "a refused grip's two ticks: %d of 66 not two with a rest between; the second at the latest %.0f ms after the first%s", bad, latest * 1000.0,
               worst);
    }
    // ---- p6 ----
    {
        const Rule r = RuleOf(kSteamVr, kTouch);
        Hand h;
        Pulse light{0.25f, 0.020f, 0.0f}, click{0.5f, 0.020f, 0.0f};
        const bool first = Take(h, r, kTick, 1.0, light), over = Take(h, r, kTick, 1.030, click);
        Hand run;
        int sent = 0, close = 0;
        double lastEnd = -1.0, lastSent = 0.0;
        for (int f = 0; f < 144; ++f) {
            const double now = 2.0 + f / 72.0;
            Pulse d;
            bool go = Due(run, now, d);
            if (!go && f < 72 && f % 3 == 0) {  // (a tick every 42 ms for a second)
                d = {0.3f, 0.020f, 0.0f};
                go = Take(run, r, kTick, now, d);
            }
            if (go) {
                ++sent;
                close += now - lastEnd < r.apart - 1e-6 && lastEnd > 0.0;
                lastEnd = now + d.seconds, lastSent = now;
            }
        }
        Hand late;
        Pulse a{0.5f, 0.015f, 0.0f}, b = a, c;
        Take(late, r, kTick, 1.0, a);
        const bool waited = !Take(late, r, kTick, 1.06, b);
        const bool stale = !Due(late, 2.0, c) && !late.waits;
        Hand shot;
        Pulse t{0.5f, 0.015f, 0.0f}, u = t, s{0.8f, 0.029f, 0.0f};
        Take(shot, r, kTick, 1.0, t);
        Take(shot, r, kTick, 1.06, u);
        const bool overAll = Take(shot, r, kShot, 1.07, s) && !shot.waits;
        Report("p6", first && over && sent >= 8 && close == 0 && lastSent > 2.95 && waited && stale && overAll,
               "a stronger click at once %d; 24 ticks in a second: %d felt, %d too close, the last %.2f s in; one not sent in time let go %d; a shot over all of it %d", over, sent, close,
               lastSent - 2.0, stale, overAll);
    }
    // ---- p7 ----
    {
        int bad = 0;
        const Rule off = WithWord(RuleOf(kSteamVr, kTouch), 0);
        Hand h;
        double now = 1.0;
        for (int round = 0; round < 3; ++round)
            for (const Asked& a : kToday) {
                Pulse out = Of(a);
                out.hertz = 170.0f;
                const bool go = Take(h, off, a.kind, now, out);
                bad += !go || out.amplitude != a.amplitude || out.seconds != a.seconds || out.hertz != 170.0f || h.waits;
                now += 0.012 * (1 + round);
            }
        const Rule eighty = WithWord(RuleOf(kSteamVr, kIndex), 80), much = WithWord(RuleOf(kSteamVr, kIndex), 9000), one = WithWord(RuleOf(kPimax, kTouch), 1);
        const bool hertz = RuleOf(kSteamVr, kTouch).hertz && RuleOf(kVdxr, kIndex).hertz && !RuleOf(kPimax, kIndex).hertz && !RuleOf(kMeta, kTouch).hertz && !RuleOf(kOtherWay, kTouch).hertz;
        Report("p7", bad == 0 && eighty.least == 0.080f && much.least == 0.200f && one.least == 0.050f && hertz,
               "\"buzzleast 0\": %d of %d pulses not as asked; 80: %.0f ms, 9000: %.0f ms; a frequency passed on by SteamVR and VDXR alone %d", bad, 3 * static_cast<int>(std::size(kToday)),
               eighty.least * 1000.0f, much.least * 1000.0f, hertz);
    }
    // ---- p8 ----
    {
        Hello both;
        const int none = HelloStep(both, {false, false}, 1.0), two = HelloStep(both, {true, true}, 2.0), again = HelloStep(both, {true, true}, 3.0);
        Hello one;
        int early = 0, at = 0;
        for (int f = 0; f <= 400 && !at; ++f)
            if (const int s = HelloStep(one, {false, true}, 1.0 + f * 0.01)) {
                at = s;
                early = f;
            }
        const int later = HelloStep(one, {true, true}, 60.0), done = HelloStep(one, {true, true}, 61.0);
        Report("p8", none == 0 && two == 3 && again == 0 && at == 2 && early >= 299 && early <= 301 && later == 1 && done == 0,
               "both hands together %d, then none %d; the right alone after %.2f s, the left when it's up %d, then none %d", two, again, early * 0.01, later, done);
    }
    // ---- p9 ----
    {
        int since = -1, said = 0;
        std::string when;
        for (int start = 1; start <= 21; ++start)
            if (HintNow(since)) {
                ++said;
                when += (when.empty() ? "" : ", ") + std::to_string(start);
            }
        // (By the binding's file where it was read; by its inputs only where it wasn't.)
        const bool due = HintDue(false, 0) && HintDue(true, 0) && HintDue(true, -1) && !HintDue(true, 1) && !HintDue(false, 1) && !HintDue(false, -1);
        Report("p9", said == 3 && when == "1, 11, 21" && due && OldBinding(1, 0) && !OldBinding(1, 1) && !OldBinding(0, 0) && !OldBinding(-1, 0) && !OldBinding(1, -1),
               "in 21 starts said %d times (starts %s); an old binding only with the trigger bound and an input as old as the vibration not", said, when.c_str());
    }
    // ---- p10 ----
    {
        const Words none = ReadAll(""), gone = ReadAll(nullptr), off = ReadAll("scarh 1\r\nbuzzhint 0\r\nbuzzhello 0\nbuzzleast 0\n"), least = ReadAll("buzzleast 70"),
                    bare = ReadAll("buzzhello"), other = ReadAll("nobuzzhint 0\nbuzzhints 0\nbuzzleast_x 0\n"), minus = ReadAll("buzzleast -5");
        Words w;
        const bool own = ReadWord("  buzzleast 20", w) && !ReadWord("buzz 1", w);
        Report("p10",
               none == Words{} && gone == Words{} && !off.hint && !off.hello && !off.least && least.least == 70 && least.hint == 1 && bare.hello == 1 && other == Words{} &&
                   minus.least == 0 && own,
               "weapon.txt's words: all on with no line, off by 0, a number kept, no other word taken for one");
    }
    // ---- p11 ----
    {
        const std::string input = Text("input.cpp"), skin = Text("skin.cpp"), xr = Text("xr_runtime.cpp"), recoil = Text("recoilrun.cpp"), config = Text("config.cpp"),
                          hands = Text("hands.cpp"), grenades = Text("grenades.cpp");
        if (input.empty() || skin.empty() || xr.empty()) {
            std::printf("skip p11  src not found (run from the project folder)\n");
        } else {
            struct {
                const std::string* in;
                const char* line;
            } const want[] = {{&input, "if (!buzzrun::Take(side, kind, amplitude, seconds, hertz, scale))"},
                              {&input, "    BuzzStep();"},
                              {&input, "buzzrun::NoteProfile(g_instance, side, profile);"},
                              {&input, "!buzzrun::NoSource(g_session, side,"},
                              {&input, "buzzrun::NoteAccepted(info.interactionProfile, info);"},
                              {&input, "took = SuggestRest() || took;"},
                              {&input, "touch = SuggestRest() || touch;"},
                              {&input, "buzzrun::Rescue(g_instance, haptics, &fingerfollow::Suggest, profile, hands)"},
                              {&input, "g_buzzBound[side] = BuzzTaken(profile, side);"},
                              {&input, "kind == buzzplan::kShot ? buzzplan::g_shotScale.load(std::memory_order_relaxed) : 1.0f"},
                              {&hands, "input::BuzzBy(g_holsterSet.buzz, s, hr.buzz[s].amplitude, hr.buzz[s].seconds)"},
                              {&grenades, "input::BuzzBy(g_set.buzz, side, amplitude * g_set.buzz, seconds)"},
                              {&recoil, "buzzplan::g_shotScale.store(tune.buzz, std::memory_order_relaxed)"},
                              {&input, "buzzrun::SetVibration(config::Get().vibration);"},
                              {&input, "    buzzrun::Drop();"},
                              {&skin, "buzzrun::Read(\"\");"},
                              {&skin, "buzzrun::Read(text);"},
                              {&skin, "if (buzzrun::Own(line)) {"},
                              {&xr, "buzzrun::SetRuntime(named ? props.runtimeName : \"\");"},
                              {&xr, "buzzpanel::Layer(g_session, g_viewSpace, g_device)"},
                              {&recoil, "input::BuzzAs(buzzplan::kShot, side,"},
                              {&config, "\"vibration=1\\n\""},
                              {&config, "ReadFloat(L\"controllers\", L\"vibration\", s.vibration)"}};
            int missing = 0;
            std::string first;
            for (const auto& w : want)
                if (w.in->find(w.line) == std::string::npos) {
                    ++missing;
                    if (first.empty())
                        first = w.line;
                }
            // The profiles the mod suggests, all of them, fit in the list of those whose haptics were taken (eight did not hold ten).
            const char* const kRoom = "constexpr int kBuzzProfilesMost = ";
            const size_t at = input.find(kRoom);
            const int room = at == std::string::npos ? 0 : std::atoi(input.c_str() + at + std::strlen(kRoom));
            const int suggested = 4 + xrprofiles::kProfileCount;
            Report("p11", missing == 0 && room >= suggested, "%d of %d lines of the wiring missing%s%s; room for %d profiles, %d suggested", missing, static_cast<int>(std::size(want)),
                   first.empty() ? "" : ": ", first.c_str(), room, suggested);
        }
    }
    // ---- p12 ----
    {
        int bad = 0;
        float worst = 0.0f;
        for (int p = kOtherPad; p <= kSimple; ++p) {
            const Rule r = RuleOf(kSteamVr, static_cast<Pad>(p));
            for (const Asked& a : kToday) {
                const float full = Strength(r, a.amplitude, 1.0f);
                float before = 0.0f;
                for (const float word : {0.1f, 0.2f, 0.3f, 0.5f, 0.8f, 1.0f}) {
                    const float asked = a.amplitude * word, out = Strength(r, asked, word);
                    bad += std::fabs(out - full * word) > 1e-4f || out < asked - 1e-6f || !(out > before);
                    worst = std::max(worst, std::fabs(out - full * word));
                    before = out;
                }
                for (const float word : {1.0f, 1.5f, 2.0f}) {
                    const float asked = std::min(a.amplitude * word, 1.0f);
                    bad += Strength(r, asked, word) != Strength(r, asked);  // (turned up: as any pulse so strong)
                }
            }
        }
        const Rule touch = RuleOf(kSteamVr, kTouch);
        Hand h;
        Pulse shot{0.156f, 0.029f, 0.0f};  // recoil.txt "buzz 0.2", a rifle
        Take(h, touch, kShot, 10.0, shot, 0.2f);
        Report("p12", bad == 0 && std::fabs(shot.amplitude - 0.156f) < 1e-4f && shot.seconds == 0.050f && Strength(touch, 0.0f, 0.5f) >= 0.0f,
               "a word of 0.1 to 1 for the strength: %d pulses not that share of the whole one's (%.4f off at most); a rifle's shot at 0.2 on a Quest %.3f for %.0f ms", bad, worst, shot.amplitude,
               shot.seconds * 1000.0f);
    }
    // ---- p13 ----
    {
        const auto tryIt = [](Pad pad, double after, double& came) {
            const Rule r = RuleOf(kSteamVr, pad);
            Hand h;
            Pulse shot{0.78f, 0.029f, 0.0f}, home{0.40f, 0.050f, 0.0f}, d;
            Take(h, r, kShot, 1.0, shot);
            if (Take(h, r, kTick, 1.0 + after, home)) {
                came = after;
                return shot.seconds;
            }
            came = -1.0;
            for (int f = 0; f < 72 && came < 0.0; ++f)
                if (Due(h, 1.0 + after + f / 72.0, d) && d.seconds == 0.050f)
                    came = after + f / 72.0;
            return shot.seconds;
        };
        double touch = 0.0, early = 0.0, late = 0.0, frame = 0.0;
        const float length = tryIt(kTouch, 0.035, touch);
        tryIt(kTouch, 0.015, early), tryIt(kTouch, 0.055, late), tryIt(kFrame, 0.035, frame);
        Report("p13", length == 0.050f && touch >= 0.050 && touch < 0.050 + 1.01 / 72.0 && early == 0.015 && late == 0.055 && frame == 0.035,
               "a handle's 50 ms pulse 35 ms after a rifle's shot on a Quest (the shot %.0f ms): sent %.0f ms after it; 15 ms after (over the shot as asked for, as ever) %.0f, 55 ms after "
               "%.0f; on the Steam Frame %.0f",
               length * 1000.0f, touch * 1000.0, early * 1000.0, late * 1000.0, frame * 1000.0);
    }
    // ---- p14 ----
    {
        using namespace buzzsaved;
        const std::string paths = "\xEF\xBB\xBF{\r\n\t\"config\" : [ \"C:\\\\Steam\\\\config\" ],\r\n\t\"external_drivers\" : null,\r\n\t\"runtime\" : [ \"D:\\\\SteamVR\", \"E:\\\\Old\" ],\r\n\t\"version\" : 1\r\n}";
        const auto config = Folders(paths, "config"), runtime = Folders(paths, "runtime");
        const bool found = config.size() == 1 && config[0] == "C:\\Steam\\config" && runtime.size() == 2 && runtime[1] == "E:\\Old" && Folders(paths, "log").empty() && Folders("", "config").empty();
        const std::string settings =
            "{ \"steam.app.611660\" : { \"knuckles_250820_CurrentURL_legacy\" : \"vr-input-workshop://111\" },\n"
            "  \"steam.app.1238820\" : { \"fovScale\" : 65, \"list\" : [ 1, { \"x\" : \"}\" } ], \"knuckles_250820_PreviousURL_openxr\" : \"vr-input-workshop://222\",\n"
            "    \"knuckles_250820_CurrentURL_openxr\" : \"vr-input-workshop://333\", \"oculus_touch_250820_CurrentURL_openxr\" : \"file:///C:/My%20Files/b.json\" },\n"
            "  \"steamvr\" : { \"mirrorView\" : true } }";
        bool read = false, readNone = true, readBad = true;
        const std::string index = Chosen(settings, kIndex, read), touch = Chosen(settings, kTouch, read), wand = Chosen(settings, kWand, read),
                          plain = Chosen("{ \"steam.app.1238820\" : { \"fovScale\" : 65 } }", kIndex, read);
        Chosen("", kIndex, readNone), Chosen(settings.substr(0, 200), kIndex, readBad);
        const bool chosen = index == "vr-input-workshop://333" && touch == "file:///C:/My%20Files/b.json" && wand.empty() && plain.empty() && read && !readNone && !readBad;
        const bool fits = Fits("oculus_touch_250820_CurrentURL_openxr", kTouch) && Fits("pico_controller_250820_CurrentURL_openxr", kTouch) && Fits("frame_controller_250820_CurrentURL_openxr", kFrame) &&
                          !Fits("gamepad_250820_CurrentURL_openxr", kTouch) && !Fits("frame_hmd_250820_CurrentURL_openxr", kTouch) && !Fits("vive_tracker_chest_250820_CurrentURL_openxr", kTouch) &&
                          !Fits("knuckles_250820_CurrentURL_openxr", kTouch) && !Fits("knuckles_ev1_250820_CurrentURL_openxr", kFrame);
        const bool places = PlaceOf(index).workshop == "333" && PlaceOf(touch).file == "C:\\My Files\\b.json" && PlaceOf("vr-input-workshop://..\\..\\x").workshop.empty() &&
                            PlaceOf("https://x").file.empty();
        const bool games = ThisGame("steam.app.1238820") && ThisGame("system.generated.openxr.bf3.exe") && !ThisGame("steam.app.12388200") && !ThisGame("bf3.exe");
        const auto file = [](const char* haptics) {
            return std::string("{ \"app_key\" : \"steam.app.1238820\", \"bindings\" : { \"/actions/gameplay\" : { ") + haptics +
                   "\"sources\" : [ { \"inputs\" : { \"click\" : { \"output\" : \"/actions/gameplay/in/fire\" } }, \"path\" : \"/user/hand/right/input/trigger\" } ] } } }";
        };
        const char *const l = "{ \"output\" : \"/actions/gameplay/out/haptic_left\", \"path\" : \"/user/hand/left/output/haptic\" }",
                   *const r = "{ \"output\" : \"/actions/gameplay/out/haptic_right\", \"path\" : \"/user/hand/right/output/haptic\" }";
        const int both = Hands(file((std::string("\"haptics\" : [ ") + l + ", " + r + " ], ").c_str())), right = Hands(file((std::string("\"haptics\" : [ ") + r + " ], ").c_str())),
                  none = Hands(file("")), empty = Hands(file("\"haptics\" : [], ")), cut = Hands(file("").substr(0, 90)), other = Hands("{ \"a\" : 1 }"), nothing = Hands(""),
                  another = Hands("{ \"bindings\" : { \"/actions/legacy\" : { \"sources\" : [ {} ] } } }");
        Report("p14", found && chosen && fits && places && games && both == 3 && right == 2 && none == 0 && empty == 0 && cut == -1 && other == -1 && nothing == -1 && another == -1,
               "SteamVR's files: the folders %d, the binding chosen for each controller %d (no gamepad's or headset's own taken for one %d), its place %d, this game's section %d; the hands with a vibration: both %d, the right alone %d, none %d "
               "and %d; cut short, another program's, no binding, no file: %d %d %d %d",
               found, chosen, fits, places, games, both, right, none, empty, cut, another, other, nothing);
    }
    std::printf("buzzplantest: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed;
}
