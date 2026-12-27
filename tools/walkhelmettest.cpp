// Her helmet in her arm on the way to her jet (src/walkhelmet.h; weapon.txt "walkhelmet 1", the default), without the game: by the game's own clips of her hand
// (tools/walkhelmet_clips.inc). Each check prints PASS, FAIL or SKIP; the exit code is the number failed. The root of the sources as the first argument (default: .).
//   w  the word
//   c  when: carried all along her walk, begun in no other clip; over to where she puts it on without a jump, gone as the game's own comes; put away when she
//      doesn't get there, when it doesn't come, never twice
//      (the game's own helmet left out meanwhile: one in every picture, none leaping)
//      (at 30, 72 and 144 pictures a second, by the coarse clock and the fine one the mod has)
//   p  her arm's bones and the helmet's: from her chest wherever that is, nothing else of her moved, a draw without her chest the same
//   v  its vertices for either pilot's gear; her throat's points
//   l  the draws known by their counts and buffers
//   s  the wiring (SKIP without src beside)

#include <windows.h>

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "../src/walkhelmet.h"
#include "pilotlidsfile.h"
#include "walkhelmet_clips.inc"

using namespace walkhelmet;

namespace {

int g_checks = 0, g_failed = 0, g_skipped = 0;
void Report(const char* id, const char* what, bool ok, const char* f, ...) {
    char text[2048];
    va_list a;
    va_start(a, f);
    std::vsnprintf(text, sizeof(text), f, a);
    va_end(a);
    ++g_checks;
    g_failed += !ok;
    std::printf("%-4s %s  %s: %s\n", id, ok ? "PASS" : "FAIL", what, text);
}
const float* Joint() { return kArmJoint[kHand - kFirst]; }
// Her hand in a clip at a time (30 pictures a second), between the table's pictures.
void At(int clip, float seconds, float* m) {
    const float f = seconds * 30.0f;
    const Hand *a = nullptr, *b = nullptr;
    for (const Hand& h : kHands)
        if (h.clip == clip) {
            if (!a || h.frame <= f)
                a = &h;
            if (!b || b->frame < f)
                b = &h;
        }
    const float t = b->frame > a->frame ? std::fmin(1.0f, (f - a->frame) / (b->frame - a->frame)) : 0.0f;
    Between(a->m, b->m, Joint(), t, m);
}
float Length(int clip) {
    int n = 0;
    for (const Hand& h : kHands)
        n = h.clip == clip && h.frame > n ? h.frame : n;
    return n / 30.0f;
}
void SpotOf(const float* m, float* p) { ownmag::Apply(m, Joint(), p); }
// Her hand as drawn: what HoldArm makes of the game's, from her chest at rest.
void Drawn(const Walk& w, const float* game, float* out) {
    if (w.Shown())
        Between(kArmCarry[kHand - kFirst], game, Joint(), w.Over(), out);
    else
        std::memcpy(out, game, 48);
}
// The game's own helmet's bones from her chest: as the clips have it from her hand as she puts it on (within 3 mm in the first second and a half: docs/research/walk-helmet.md).
void Own(float put, float* games) {
    float hand[12];
    At(1, std::fmax(put, 0.0f), hand);
    for (int b = 0; b < kHelmet; ++b)
        ownmag::Compose(hand, kHelmetPut[b], games + b * 12);
}
// GetTickCount64's step.
uint64_t Ticks(double seconds) { return 1000 + static_cast<uint64_t>(std::floor(seconds * 64.0) * 15.625); }
void Shell(const float* bones, float* p) { ownmag::Apply(bones + kFirstOfHelmet * 12, kHelmetJoint[kFirstOfHelmet], p); }

struct Ride {
    float begun = -1, gives = -1, there = -1, games = -1, swap = 0, swapTurn = 0, armStep = 0, gameStep = 0, helmetStep = 0;
    int other = 0, none = 0, both = 0, pictures = 0, uneven = 0;
};
// The walk's last part from 'from' s, the change of clips over 'fade' s, putting it on; the game's own drawn from 'mark' s after the change on (< -9: never; till 'gone' s), in each picture
// before her own draws or after them.
Ride Go(float from, float fade, float mark, bool before = false, float fps = 72.0f, bool late = false, float gone = 99.0f) {
    Ride r;
    Walk w;
    float last[3] = {}, lastGame[3] = {}, lastShell[3] = {}, lastBones[kHelmet * 12] = {}, own[kHelmet * 12];
    bool have = false, mods = false;
    const float walks = 4.0f;
    float wayWas = 0.0f;
    for (int k = 0; k < static_cast<int>((walks + 1.5f) * fps); ++k) {
        const float t = k / fps, put = t - walks;
        const uint64_t now = Ticks(static_cast<double>(k) / fps);
        float game[12];
        Own(put, own);
        At(0, from + t, game);
        if (put >= 0.0f) {
            float to[12];
            At(1, put, to);
            const float x = fade > 0.0f ? std::fmin(1.0f, put / fade) : 1.0f;
            Between(game, to, Joint(), x, game);
        }
        const bool drawn = mark > -9.0f && put >= mark && put < gone;
        bool left = false;
        const auto its = [&](bool fresh) {
            if (drawn)
                w.GamesDrawn(now), left = w.Hides(fresh);
        };
        if (before)
            its(true);
        const Event e = w.Step(now, game, !late || t > 1.5f, static_cast<double>(k) / fps);
        if (w.Shown() && w.way > 0.0f && w.way < 1.0f)  // (as far in every picture of the change, but its last)
            r.uneven += std::fabs(w.way - wayWas - 1.0f / (fps * kOverSeconds)) > 1e-4f;
        wayWas = w.way;
        if (!before)
            its(false);
        float hand[12], p[3], g[3], shell[3], bones[kHelmet * 12];
        Drawn(w, game, hand), SpotOf(hand, p), SpotOf(game, g);
        if (w.Shown())
            HelmetBones(hand, w.Over(), bones);
        else
            std::memcpy(bones, own, sizeof(bones));
        Shell(bones, shell);
        const bool theirs = drawn && !left;
        r.none += r.begun >= 0 && r.other == 0 && !w.Shown() && !theirs && put < gone, r.both += w.Shown() && theirs, ++r.pictures;
        if (have && e != Event::kBegins && (w.Shown() || theirs)) {
            r.armStep = std::fmax(r.armStep, Away(p, last)), r.gameStep = std::fmax(r.gameStep, Away(g, lastGame));
            if (mods && w.Shown())
                r.helmetStep = std::fmax(r.helmetStep, Away(shell, lastShell));
            if (mods && !w.Shown())
                r.swap = Away(shell, lastShell), r.swapTurn = Degrees(bones + 36, lastBones + 36);
        }
        std::memcpy(last, p, 12), std::memcpy(lastGame, g, 12), std::memcpy(lastShell, shell, 12), std::memcpy(lastBones, bones, sizeof(bones)), have = true, mods = w.Shown();
        if (e == Event::kBegins && r.begun < 0)
            r.begun = t;
        else if (e == Event::kGives)
            r.gives = put;
        else if (e == Event::kThere)
            r.there = put;
        else if (e == Event::kGames)
            r.games = put;
        else if (e != Event::kNone && e != Event::kBegins)
            ++r.other;
    }
    return r;
}

void Words() {
    char none[] = "handeyes 1\n", off[] = "a 1\nwalkhelmet 0\nb 2\n", on[] = "walkhelmet 0\r\nwalkhelmet 1", bare[] = "walkhelmet", other[] = "xwalkhelmet 0\nwalkhelmets 0\n";
    const bool n = TakeLines(nullptr) && TakeLines(none), o = !TakeLines(off), k = TakeLines(on) && TakeLines(bare), x = TakeLines(other);
    char both[] = "hercollar 0\nwalkhelmet 1\n";
    Report("w2", "\"hercollar 0/1\" beside it", TakeLines(both) && !TakeLines(both, "hercollar") && TakeLines(nullptr, "hercollar"), "ok");
    Report("w1", "\"walkhelmet 0/1\", on without a line, its own word alone, its line taken out", n && o && k && x && std::string(off) == "a 1\n            \nb 2\n" && !std::strcmp(none, "handeyes 1\n"),
           "%d %d %d %d", n, o, k, x);
}

void When() {
    // c1: every picture of the walk is within the bounds, with room; none of any other clip.
    int walk = 0, in = 0, others = 0, wrong = 0;
    float far0 = 0, turn0 = 0;
    for (const Hand& h : kHands) {
        Walk w;
        const bool begins = w.Step(1000, h.m, true, 1.0) == Event::kBegins;
        float p[3];
        SpotOf(h.m, p);
        if (h.clip == 0) {
            ++walk, in += begins;
            far0 = std::fmax(far0, Away(p, kWalkSpot)), turn0 = std::fmax(turn0, Degrees(kWalkHand, h.m));
        } else {
            ++others, wrong += begins;
        }
    }
    Report("c1", "begun in every picture of her walk and in none of another clip", in == walk && walk > 100 && !wrong && others > 60, "%d of %d (at most %.0f cm and %.0f degrees from its middle; %.0f and %.0f let), %d of %d others",
           in, walk, far0 * 100, turn0, kWalkWithin * 100, kWalkTurn, wrong, others);
    // c2: the whole way: the clips changed at once or over up to half a second, the game's own drawn from 0.6 s before that to 0.6 s after, before her draws in a picture or after them.
    int bad = 0, n = 0, none = 0, both = 0, uneven = 0;
    float arm = 0, game = 0, helmet = 0, swap = 0, turn = 0, longest = 0, seenArm = 0, seenHelmet = 0, hard = 0;
    for (float from : {5.0f, 30.0f, 61.0f, 80.0f})
        for (float fade : {0.0f, 0.1f, 0.2f, 0.5f})
            for (float mark : {-0.6f, -0.3f, -0.1f, 0.0f, 0.03f, 0.1f, 0.3f, 0.6f})
                for (bool before : {false, true}) {
                    const Ride r = Go(from, fade, mark, before);
                    ++n;
                    bad += !(r.begun == 0.0f && r.gives >= std::fmin(mark, 0.0f) - 0.02f && r.games >= r.there && r.games > mark && r.games < std::fmax(std::fmax(mark, r.gives + kOverSeconds), fade) + 0.05f && !r.other);
                    none += r.none, both += r.both, uneven += r.uneven, longest = std::fmax(longest, r.games - r.gives);
                    swap = std::fmax(swap, r.swap), turn = std::fmax(turn, r.swapTurn);
                    if (mark >= 0.0f && fade >= 0.1f)
                        arm = std::fmax(arm, r.armStep), game = std::fmax(game, r.gameStep), helmet = std::fmax(helmet, r.helmetStep);
                    if (mark >= 0.0f && fade == 0.0f)
                        hard = std::fmax(hard, std::fmax(r.armStep, r.helmetStep));
                    if (fade == 0.2f && mark == 0.0f)
                        seenArm = std::fmax(seenArm, r.armStep), seenHelmet = std::fmax(seenHelmet, r.helmetStep);
                }
    Report("c2", "carried from the first picture on, over to the game's hold from its own helmet's first draw or her hand's turn, then the game's alone", bad == 0 && longest < 1.2f, "%d of %d ways wrong; %.2f s the longest", bad, n, longest);
    Report("c3", "... a helmet in every picture and never two", none == 0 && both == 0, "%d without, %d with two", none, both);
    Report("c4", "... the mod's last where the game's own is in the next picture", swap < 0.003f && turn < 0.5f, "%.2f mm and %.2f degrees off at most", swap * 1000, turn);
    Report("c5", "... nothing that leaps, the clips changed in a tenth of a second or more", arm < 0.025f && helmet < 0.035f && arm < game, "her hand %.1f cm a picture at most, the helmet %.1f; the game's own hand %.1f (as it was filmed: %.1f and %.1f)",
           arm * 100, helmet * 100, game * 100, seenArm * 100, seenHelmet * 100);
    Report("c5b", "... nor changed at once", hard < 0.035f, "%.1f cm a picture at most", hard * 100);
    // At other rates of pictures: speeds the same, the change as far in every picture.
    int wrong2 = 0;
    float fastest[3] = {};
    const float rates[3] = {30.0f, 72.0f, 144.0f};
    for (int i = 0; i < 3; ++i)
        for (float from : {5.0f, 61.0f})
            for (float mark : {-0.3f, 0.0f, 0.3f})
                for (bool before : {false, true}) {
                    const Ride r = Go(from, 0.2f, mark, before, rates[i]);
                    wrong2 += r.none + r.both + r.other + (r.begun != 0.0f) + (r.games < 0.0f) + (r.swap > 0.003f || r.swapTurn > 0.5f), uneven += r.uneven;
                    fastest[i] = std::fmax(fastest[i], r.helmetStep * rates[i]);
                }
    Report("c5c", "at 30, 72 and 144 pictures a second: one helmet, no leap at the change", wrong2 == 0 && fastest[0] < fastest[1] * 1.1f && fastest[2] < fastest[1] * 1.1f, "%d wrong; the helmet %.2f, %.2f and %.2f m a second at most", wrong2, fastest[0],
           fastest[1], fastest[2]);
    Report("c5d", "the change goes as far in every picture, whatever GetTickCount64's step", uneven == 0, "%d pictures not", uneven);
    const Ride never = Go(30.0f, 0.2f, -10.0f);
    Report("c6", "the game's own not coming: over to its hold and put away as her hand moves on, once", never.there >= 0.0f && never.other <= 1 && never.games < 0.0f, "there at %.2f s, %d", never.there, never.other);
    const Ride flash = Go(30.0f, 0.2f, -3.0f, false, 72.0f, false, -2.8f);
    Report("c6b", "the game's own there for a moment on the walk: the mod's goes on", flash.none == 0 && flash.both == 0 && flash.games < 0.0f, "%d without, %d with two, games %.2f", flash.none, flash.both, flash.games);
    const Ride later = Go(30.0f, 0.2f, 0.1f, false, 72.0f, true);
    Report("c6c", "nothing before it can be drawn, then at once", later.begun > 1.5f && later.begun < 1.55f && later.games > 0.0f, "from %.2f s", later.begun);
    // c7: her hand somewhere else for good: put away after a second, the arm the game's again.
    Walk w;
    float m[12], away[12];
    At(0, 10.0f, m), At(4, 5.0f, away);
    w.Step(1000, m, true, 1000 * 0.001);
    int events = 0;
    uint64_t at = 0;
    for (uint64_t t = 1014; t < 4000; t += 14)
        if (const Event e = w.Step(t, away, true, t * 0.001); e != Event::kNone)
            ++events, at = t, events += e != Event::kLost ? 10 : 0;
    Report("c7", "her hand gone elsewhere: put away after a second", events == 1 && at > 2000 && at < 2100 && !w.Shown(), "%d at %.2f s", events, (at - 1000) / 1000.0);
    // c8: over, the walk's pose seen for a moment brings nothing; a checkpoint loaded again (a second of it) does.
    w = Walk{};
    w.Step(100, m, true, 100 * 0.001);
    bool over = false;
    for (uint64_t t = 114; t < 1000; t += 14)
        w.GamesDrawn(t), over |= w.Step(t, t < 300 ? m : kPutHand, true, t * 0.001) == Event::kGames;
    bool soon = false, again = false;
    for (uint64_t t = 1000; t < 1900; t += 14)
        soon |= w.Step(t, m, true, t * 0.001) != Event::kNone;
    for (uint64_t t = 1900; t < 1914; t += 14)
        w.Step(t, away, true, t * 0.001);
    for (uint64_t t = 1914; t < 2800; t += 14)
        soon |= w.Step(t, m, true, t * 0.001) != Event::kNone;
    bool waits = false;  // (nothing to draw it with till then: asked for anew, then at once)
    for (uint64_t t = 2800; t < 3200; t += 14)
        w.Step(t, m, false, t * 0.001), waits |= w.phase == Phase::kWaiting;
    again = waits && w.Step(3200, m, true, 3200 * 0.001) == Event::kBegins;
    Report("c8", "not twice, but for a walk begun anew", over && !soon && again, "%d %d %d", over, soon, again);
    // c9: over, then a load (nothing of hers drawn for a while): wanted in the walk's first picture, begun as soon as there's a look.
    w = Walk{};
    w.Step(100, m, true, 0.1);
    over = false;
    for (uint64_t t = 114; t < 1000; t += 14)
        w.GamesDrawn(t), over |= w.Step(t, t < 300 ? m : kPutHand, true, t * 0.001) == Event::kGames;
    const bool first = w.Step(3500, m, false, 3.5) == Event::kNone && w.phase == Phase::kWaiting, begins = w.Step(3514, m, true, 3.514) == Event::kBegins && w.way == 0.0f;
    Report("c9", "a mission begun again after it: from its walk's first picture", over && first && begins, "%d %d %d", over, first, begins);
}

void Rig(float x, float y, float z, float px, float py, float pz, float* m) {
    const float v[3] = {x, y, z};
    ownmag::Turn(v, m);
    m[3] = px, m[7] = py, m[11] = pz;
}
float Apart(const float* a, const float* b) {
    float d = 0;
    for (int i = 0; i < 12; ++i)
        d = std::fmax(d, std::fabs(a[i] - b[i]));
    return d;
}

void Bones() {
    // Her palettes in each of her draws: the chest somewhere aboard, her arm somewhere, the rest numbers told apart.
    float chest[12], hand[12], rel[12];
    Rig(0.3f, 1.1f, -0.2f, 1.7f, -0.6f, 2.4f, chest);
    At(0, 12.0f, rel);
    ownmag::Compose(chest, rel, hand);
    const auto fill = [&](const pilotarms::Draw& d, std::vector<float>& p) {
        p.assign(60 * 12, 0.0f);
        for (int i = 0; i < d.boneCount; ++i) {
            const int b = d.bones[i];
            Rig(0.01f * b, 0.02f * b, 0.0f, 0.1f * b, 1.0f, 0.0f, &p[i * 12]);
            if (b == kChest)
                std::memcpy(&p[i * 12], chest, 48);
            else if (b == kHand)
                std::memcpy(&p[i * 12], hand, 48);
            else if (b >= kFirst && b < kFirst + kArm)
                ownmag::Compose(hand, &std::vector<float>(p.begin() + i * 12, p.begin() + i * 12 + 12)[0], &p[i * 12]);
        }
    };
    int moved = 0, wrong = 0, kept = 0, draws = 0;
    float off = 0, apart = 0;
    float seen[2][12] = {};
    for (int s = 0; s < pilotarms::kDrawCount; ++s) {
        const pilotarms::Draw& d = pilotarms::kDraws[s];
        std::vector<float> p, was;
        fill(d, p), was = p;
        float drawn[12] = {}, from[12] = {};
        const bool has = HandOf(d, p.data(), from);
        const bool held = HoldArm(d, p.data(), rel, 0.0f, drawn);
        draws += held;
        for (int i = 0; i < d.boneCount; ++i) {
            const int k = d.bones[i] - kFirst;
            const bool changed = std::memcmp(&p[i * 12], &was[i * 12], 48) != 0;
            if (k >= 0 && k < kArm && held && !pilotarms::Empty(d, i)) {
                float want[12];
                ownmag::Compose(chest, kArmCarry[k], want);
                ++moved, off = std::fmax(off, Apart(want, &p[i * 12]));
            } else {
                wrong += changed, ++kept;
            }
        }
        for (int i = d.boneCount; i < 60; ++i)
            wrong += std::memcmp(&p[i * 12], &was[i * 12], 48) != 0;
        if (has)
            apart = std::fmax(apart, Apart(from, rel));
        if (held && EntryOf(d, kHand) >= 0)
            std::memcpy(seen[EntryOf(d, kChest) >= 0], drawn, 48);
        // Over whole: the game's own, to the bit.
        p = was;
        HoldArm(d, p.data(), rel, 1.0f);
        wrong += p != was;
    }
    Report("p1", "her right arm from her chest, nothing else of her", moved == 64 && !wrong && off < 1e-4f && apart < 1e-4f && draws >= 4, "%d bones in %d draws, %.6f off at most; %d of %d others changed", moved, draws, off, wrong, kept);
    Report("p2", "a draw without her chest: the hand where the others have it", Apart(seen[0], seen[1]) < 1e-4f, "%.6f apart", Apart(seen[0], seen[1]));
    std::vector<float> p;
    fill(pilotarms::kDraws[pilotarms::kGloves], p);
    const int at = EntryOf(pilotarms::kDraws[pilotarms::kGloves], kChest);
    for (int i = 0; i < 3; ++i)
        p[at * 12 + i] *= 1.5f;
    const std::vector<float> was = p;
    float none[12];
    Report("p3", "a chest that's no turn and place: her arm left alone", !HandOf(pilotarms::kDraws[pilotarms::kGloves], p.data(), none) && !HoldArm(pilotarms::kDraws[pilotarms::kGloves], p.data(), rel, 0.0f) && p == was, "ok");
    // The helmet: rigid at every step, at each end the table's.
    float worst = 0, step = 0, last[kHelmet * 12] = {};
    bool rigid = true;
    for (int k = 0; k <= 100; ++k) {
        float b[kHelmet * 12];
        HelmetBones(hand, k * 0.01f, b);
        for (int i : kShellBones) {  // (the first three carry none of it)
            rigid &= Rigid(b + i * 12);
            float now[3], then[3], want[12];
            ownmag::Apply(b + i * 12, kHelmetJoint[i], now), ownmag::Apply(last + i * 12, kHelmetJoint[i], then);
            if (k)
                step = std::fmax(step, Away(now, then));
            if (k == 0 || k == 100)
                ownmag::Compose(hand, k ? kHelmetPut[i] : kHelmetCarry[i], want), worst = std::fmax(worst, Apart(want, b + i * 12));
        }
        std::memcpy(last, b, sizeof(last));
    }
    Report("p4", "the helmet in her hand: whole at every step between its two holds, each end the hold itself", rigid && worst < 2e-3f && step < 0.02f, "%.5f off at the ends, %.1f mm a step of a hundredth", worst, step * 1000);
}

void Vertices() {
    const ownmag::Part& part = ownmag::kPilotHelmet;
    std::vector<uint8_t> game(part.vertexBytes);
    for (size_t i = 0; i < game.size(); ++i)
        game[i] = static_cast<uint8_t>(i * 7 + i / 48);
    for (int s = 0; s < ownmag::kSections; ++s)
        for (uint32_t v = 0; v < part.section[s].vertices; ++v)
            for (int i = 8; i < 12; ++i)
                game[part.section[s].vertexOffset + v * part.section[s].stride + i] = static_cast<uint8_t>((v + i) % part.bones[s]);
    const std::vector<uint8_t> plain = Laid(game, false), swapped = Laid(game, true);
    int wrong = 0;
    const ownmag::Section& shell = part.section[ownmag::kMagazine];
    for (uint32_t v = 0; v < shell.vertices; ++v) {
        const uint8_t *g = &game[shell.vertexOffset + v * 48], *p = &plain[shell.vertexOffset + v * 48], *s = &swapped[shell.vertexOffset + v * 48];
        for (int i = 8; i < 12; ++i)
            wrong += p[i] != kShellBones[g[i]] || s[i] != kShellBones[g[i]] || p[i] >= kHelmet;
        wrong += std::memcmp(g, p, 8) != 0 || std::memcmp(g + 12, p + 12, 36) != 0;
        wrong += std::memcmp(g, s, 8) != 0 || std::memcmp(g + 12, s + 12, 4) != 0 || std::memcmp(g + 16, s + 36, 4) != 0 || std::memcmp(g + 20, s + 16, 16) != 0 || std::memcmp(g + 36, s + 32, 4) != 0 ||
                 std::memcmp(g + 40, s + 40, 8) != 0;
    }
    // Its depth draw's own list, in a block of hers (the shadow maps').
    std::vector<float> block(sizeof(kShellBones) * 12 + 12, 7.0f), sixteen(kHelmet * 12);
    for (size_t i = 0; i < sixteen.size(); ++i)
        sixteen[i] = static_cast<float>(i);
    ShellPalette(sixteen.data(), block.data());
    for (size_t i = 0; i < sizeof(kShellBones); ++i)
        wrong += block[i * 12] != kShellBones[i] * 12.0f || block[i * 12 + 11] != kShellBones[i] * 12.0f + 11.0f;
    wrong += block[sizeof(kShellBones) * 12] != 7.0f;
    const ownmag::Section& depth = part.section[ownmag::kDepth];
    wrong += std::memcmp(&game[depth.vertexOffset], &swapped[depth.vertexOffset], depth.vertices * depth.stride) != 0;
    Report("v1", "its vertices on the skeleton's own bones, laid as the gear they borrow from", !wrong && plain.size() == game.size() && swapped.size() == game.size(), "%d wrong", wrong);
    struct Lid {
        const uint16_t* index;
        int count;
    };
    const auto throat = [](const Lid& lid) {  // (its triangles alone: no point of them in the rest)
        bool alone = lid.count > kThroat;
        for (int i = 0; i < kThroat; ++i)
            for (int j = kThroat; j < lid.count; ++j)
                alone &= lid.index[i] != lid.index[j];
        return alone;
    };
    const Lid suit{jetwhole::kLidSuit, static_cast<int>(std::size(jetwhole::kLidSuit))}, body{jetwhole::kLidDepth, static_cast<int>(std::size(jetwhole::kLidDepth))};
    const bool points = !pilotlidsfile::Missing("walkhelmettest v3");  // (her mesh's own: a local file; without it how high they are isn't looked at)
    g_skipped += !points;
    float top = points ? -9.0f : 1.5f, low = points ? 9.0f : 1.5f;
    for (int i = 0; points && i < kThroat; ++i) {
        const float y = ownmag::Half(reinterpret_cast<const uint8_t*>(pilotlidsfile::Get().point[suit.index[i]]) + 2);
        top = std::fmax(top, y), low = std::fmin(low, y);
    }
    bool same = true;  // (the same triangles in the same order in both)
    for (int i = 0; i < kThroat; ++i)
        for (int j = 0; j < kThroat; ++j)
            same &= (suit.index[i] == suit.index[j]) == (body.index[i] == body.index[j]);
    Report("v3", "her throat's own part of the lids, the same in colour and depth", throat(suit) && throat(body) && same && low > 1.45f && top < 1.6f, "%d %d %d, from %.3f to %.3f m high", throat(suit), throat(body), same, low, top);
    int off = 0;
    for (int i = 0; i < kThroatPoints; ++i) {
        const jetwhole::LidOver dark = jetwhole::OverOf(i, &kThroatDarkAt), seat = jetwhole::OverOf(i);
        const uint8_t* at = reinterpret_cast<const uint8_t*>(dark.cloth);
        off += std::fabs(ownmag::Half(at) - kThroatDark[0]) > 1e-4f || std::fabs(ownmag::Half(at + 2) - kThroatDark[1]) > 1e-4f || std::memcmp(dark.light, seat.light, sizeof(dark.light)) != 0;
    }
    int beyond = 0;
    for (int i = 0; i < kThroat; ++i)
        beyond += suit.index[i] >= kThroatPoints;
    Report("v4", "her throat's points on the black of her suit's picture, else the seat's lid's", !off && !beyond, "%d off, %d beyond them", off, beyond);
    Report("v2", "each draw's list of bones as long as the piece says", sizeof(kVisorBones) == part.bones[ownmag::kRounds] && sizeof(kShellBones) == part.bones[ownmag::kMagazine] && sizeof(kShellBones) == part.bones[ownmag::kDepth],
           "%zu %zu", sizeof(kVisorBones), sizeof(kShellBones));
}

void Draws() {
    const bool its = GamesOwn(612, 0) && GamesOwn(11622, 612) && GamesOwn(12234, 12234) && !GamesOwn(612, 612) && !GamesOwn(12234, 0) && GamesOwnSizes(48944, 165552) && !GamesOwnSizes(48944, 165553);
    int looks = 0, clash = 0;
    for (const Look& l : kLooks) {
        looks += LookOf(l.count, l.start) == &l && !GamesOwn(l.count, l.start);
        clash += pilotarms::DrawOf(l.count, l.start, 0) >= 0;
    }
    // (The gear's buffers in the running game, 2026-12-23: 87480 and 313280 bytes. Its file's index bytes end 8 later.)
    const Look* const gear = LookOf(21282, 0);
    const bool sizes = gear && Sizes(*gear, 87480, 313280) && Sizes(*gear, 87488, 313280) && !Sizes(*gear, 87478, 313280) && !Sizes(*gear, 87490, 313280) && !Sizes(*gear, 87480, 313281) &&
                       GamesOwnSizes(48936, 165552) && !GamesOwnSizes(48934, 165552);
    Report("l2", "their index buffers by the indices' own bytes, as the game makes them", sizes, "%d", sizes);
    Report("l1", "her own helmet's draws, the other pilots' gear's, none for another", its && looks == 4 && !clash && !LookOf(21870, 21870) && !LookOf(21246, 21246), "%d %d %d", its, looks, clash);
}

std::string Read(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
}
void Wiring(const std::string& root) {
    const std::string skin = Read(root + "/src/skin.cpp"), draw = Read(root + "/src/walkhelmetdraw.inl"), host = Read(root + "/src/gunhost.cpp");
    if (skin.empty() || draw.empty()) {
        ++g_skipped;
        std::printf("s1   SKIP  no src beside\n");
        return;
    }
    const auto has = [](const std::string& in, const char* what, int times = 1) {
        size_t at = 0;
        for (; times > 0 && (at = in.find(what, at)) != std::string::npos; ++at)
            --times;
        return times == 0;
    };
    const size_t toys = skin.find("#include \"toygrabdraw.inl\""), its = skin.find("#include \"walkhelmetdraw.inl\"");
    const size_t arms = skin.find("WalkPilot(which, ctx, count, start, base, pilot)"), seat = skin.find("JetHandsSeat() && DrawPilotArms(which, ctx, count, start, base, pilot)");
    Report("s1", "skin.cpp reads the word with and without a file, keeps the bones it needs, draws after her own arms and sees both ways of drawing",
           has(skin, "walkhelmetrun::ReadWord(nullptr)") && has(skin, "walkhelmetrun::ReadWord(text)") && has(skin, "walkhelmetrun::WantsWhole(MayBeOwn(data))") && toys != std::string::npos && its > toys && its != std::string::npos &&
               arms != std::string::npos && seat < arms && has(skin, "WalkHelmetSees(which, ctx, count, start, base, false)") && has(skin, "WalkHelmetSees(which, ctx, count, start, 0, true)"),
           "ok");
    Report("s2", "never in the jet's own seat, never into a shadow map, no eye left out", has(draw, "mountseat::Jet() != jetseat::Kind::kNone") && has(draw, "hostrules::DepthOfColour(g_walkColourPass, pass)") && has(draw, "&lightblock::Same") && has(host, "fns.light(d.state.ps, hostPs)", 2), "ok (its light by looseseentest s8)");
    Report("s3", "in the shadow maps by her body's own draw, the game's own left out of them with it; everyone's bones no longer whole once the change has begun; her throat by its own points",
           has(draw, "WalkHelmetShadow(which, ctx, bones, t_walk, pass);") && has(draw, "(g_walkShadow && !pass.colour)") && has(draw, "(walks && g_walk.way <= 0.0f && g_walk.phase != walkhelmet::Phase::kOver") &&
               has(draw, "&walkhelmet::kThroatDarkAt)"),
           "ok");
}

}  // namespace

int main(int argc, char** argv) {
    Words();
    When();
    Bones();
    Vertices();
    Draws();
    Wiring(argc > 1 ? argv[1] : ".");
    std::printf("walkhelmettest: %d checks, %d failed, %d skipped\n", g_checks, g_failed, g_skipped);
    return g_failed;
}
