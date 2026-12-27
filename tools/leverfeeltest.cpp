// A gun's handle felt in the hands, its chambered round thrown out and kept (src/leverfeel.h, src/leverfeelrun.cpp), without the game; the hands, the
// controllers and the log are this file's stand-ins.
//   o1  which guns fire from an open bolt: every row of the guns' table with a magazine, by name, as its own MagazineCapacity says; exactly five
//   l1  a handle drawn to its end, held there with a hand's shake, let go of, at 72, 90 and 120 frames a second, by every travel there is: its end once and
//       in the frame it gets there, the let-go in its frame, home in the frame it's drawn home
//   l2  its end told again only once it has left it by a good part of its way; never for a pull that stops short; a slow pull and a jerk alike
//   l3  eased home by the hand: no slam; let go of a hair from home: none; the bolt caught back: the handle alone
//   l4  a notch: into it isn't let go of, knocked out of it it slams; held open with no hand on it and taken there: no end told; sent home by itself: it slams
//   l5  another gun, or none, in the middle of a pull: nothing told of the new one; broken numbers: nothing, and no trouble after
//   l6  eased home: from under half its way (a chamber looked into) nothing goes in, from half on the next does, as at a let-go; how far back is each pull's own
//   p1  the pulses: 15 to 50 ms, never over 1, stronger with the gun's weight, the hand at the handle first at its end and the gun's as it slams, next to
//       nothing eased home; the trigger's tap over a bump's and under every gun's stop, slam and shot
//   p2  every hand-held gun's own weight found
//   q1  one pulse a hand a frame, the strongest; none over recoil's own, none to a controller not seen, none in a scene, a fight, a seat or a pause; the
//       pretend headset's go
//   r1  leverfeelrun.cpp whole: a pull's two and a let-go's, their hands and numbers, in the right frames; the same by the other hand; one line each: a
//       rifle's handle and the slide of the train's M9 as a held gun (src/trainpistol.h, "trainpistol 1")
//   m1  that M9's slide: taken where its stop holds it run dry nothing hits its stop; let go of there, or drawn on to its end, it slams home once
//   r2  the words: on with no line, a strength, off (nothing sent, whoever asks told so), the reader's lines and none of the others'
//   c1  every closed bolt: its magazine out, the one in the chamber fires, then clicks; the fresh one needs the handle; a full one on a loaded chamber
//       fires one more; every round of the box fires, none twice
//   c2  every closed bolt: the handle to its end throws the one chambered: one less, the spare ones as they were; once a pull; part way none; the last one
//       too, then it clicks; with the magazine out; a reload that needs the pull throws none
//   c3  every open bolt: nothing thrown, nothing kept
//   c4  200000 random steps on each: loaded, spare, fired and thrown always add up; never under what the gun keeps
//   c5  "racklive 0": every count as before it, step by step
//   c6  checkpoints, and a gun put down and taken up, ten of each: the count never grows past a full magazine, the chamber's and the hidden round, nor its
//       magazine's size at all; a met count of the game's own never taken for that; a magazine the table doesn't know still learned
//   c7  a thrown round is no shot to the flash (once, and not a later shot's)
//   c8  a gun met with the game's own full count: its floor from the spare ones, so 31 fire; not on an empty chamber, none spare, an open bolt, a part-used one
//   k1  a tube shotgun's click at every pull with nothing in its chamber, shells up its tube or none; none while its action's off home or a hull waits
//   h1  a handle's clip in two at its hit: where the hit is, found at two rates, one and two channels; the two parts are the whole; at the let-go the hit
//       comes as the handle is home, a clip shorter than that begun later; no click where it was cut
//   h2  "leverbuzz 0": every clip whole, nothing at the stop
//   h3  the game's own clips, where they're made (build\sounds): each lever's and bolt's hit inside it (SKIP elsewhere)
//   g1  the thrown round: out of the port's side, its mesh's cartridge on its body; it falls, lies on the ground and never in it, and is heard landing
//   s1  the wiring as the sources have it (from the project's folder)
// Usage: leverfeeltest   (the exit code is the number of failed checks)

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <limits>
#include <random>
#include <set>
#include <string>
#include <vector>

#include <openxr/openxr.h>

#include "../src/gunbodies.h"
#include "../src/handlesound.h"
#include "../src/leverfeel.h"
#include "../src/leverfeelrun.h"
#include "../src/loose.h"
#include "../src/pickrules.h"
#include "../src/trainpistol.h"
#include "../src/workhand.h"

// ---- The game and the hands as leverfeelrun.cpp asks for them ----
namespace {
std::vector<std::string> g_lines;
struct Sent {
    int side;
    float amplitude, seconds;
};
std::vector<Sent> g_sent;
bool g_tracked[2] = {true, true};
bool g_standIn = false;
int g_fireHand = 1;
const char* g_notInPlay = "";
}  // namespace
namespace logx {
void Write(const char* fmt, ...) {
    char text[1024];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    g_lines.push_back(text);
}
}  // namespace logx
namespace input {
bool HandPose(int side, XrPosef&) {
    return g_tracked[side == 1 ? 1 : 0];
}
bool StandingIn() {
    return g_standIn;
}
void Buzz(int side, float amplitude, float seconds, float) {
    g_sent.push_back({side, amplitude, seconds});
}
}  // namespace input
namespace hands {
int FireHand() {
    return g_fireHand;
}
}  // namespace hands
namespace gearsounds {
const char* NotInPlay() {
    return g_notInPlay;
}
}  // namespace gearsounds

namespace {

using leverfeel::Feel;
int g_failed = 0, g_counted = 0;

void Check(const char* id, bool pass, const char* format, ...) {
    char text[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    std::printf("%-4s %s %s\n", id, pass ? "PASS" : "FAIL", text);
    ++g_counted;
    g_failed += !pass;
}

std::string Source(const char* path, bool asText = true) {
    std::string text;
    FILE* f = nullptr;
    if (fopen_s(&f, path, "rb") != 0 || !f)
        return text;
    for (int c; (c = std::fgetc(f)) != EOF;)
        if (!asText || c != '\r')
            text += static_cast<char>(c);
    std::fclose(f);
    return text;
}

// The guns whose magazine the hands work: skin.cpp's kinds with one, and the M416 (its table's row has no shape); the train's M9 as the held gun it is with
// "trainpistol 1" (its rig's own count, without it, is pistolammo.h's). The tube shotguns have a count of their own (shotgunammo.h) whose chamber is theirs already.
const char* const kHandReloaded[] = {"m416", "an94", "rpk", "aek971", "ak74", "g3a3", "kh2002", "m16a4", "m4a1", "m240", "aks74u", "ump45", "mk11", "m249",
                                     "saiga12k", "pkp", "scarh", "asval", "f2000", "sg553", "mp7", "g36c", "p90", "m98b", "m40a5", trainpistol::kShape,
                                     // Multiplayer's, this fork's:
                                     "m1911", "mp443", "pp2000", "pdwr", "a91", "type88", "m60", "m27", "usas12", "dao12", "m39", "svd", "sv98", "glock18", "taurus44", "l85a2", "acr", "famas", "g53", "l96", "mg36", "pp19", "qbb", "qbu", "qbz", "mk3a1", "m417", "jng", "l86", "lsat", "m5k", "mtar21", "spas", "aug", "scarl", "sks", "m93r", "mp412"};
const recoilguns::Row* RowOf(const char* shape) {
    return std::strcmp(shape, "m416") == 0 ? recoilguns::ByName("M416") : recoilguns::ByShape(shape);
}

// ---- o1 ----
void OpenBolts() {
    static const char* const kOpen[] = {"M249", "M240B", "PKP", "Type 88", "M60E4", "LSAT"};
    int open = 0, wrong = 0;
    for (const recoilguns::Row& row : recoilguns::kRows) {
        if (row.magazine < 5 || row.kind == recoil::Kind::kNone)
            continue;
        const bool want = std::any_of(std::begin(kOpen), std::end(kOpen), [&](const char* n) { return !std::strcmp(n, row.name); });
        // (By its number, as OpenBolt has it: a row with no shape yet is known the day it has one.)
        const bool got = row.kind == recoil::Kind::kMg && row.magazine % 100 == 0;
        const bool byShape = !row.shape || leverfeel::OpenBolt(row.shape) == want;
        std::printf("       %-14s %-9s %3d: %s\n", row.name, row.shape ? row.shape : "-", row.magazine,
                    got ? "open bolt, the box alone: nothing in its chamber" : "closed bolt, the magazine and the one in the chamber");
        open += got;
        wrong += got != want || !byShape;
    }
    Check("o1", open == 6 && wrong == 0, "six guns fire from an open bolt, by their own MagazineCapacity: %d, %d wrong", open, wrong);
    Check("o1", !leverfeel::OpenBolt("m416") && !leverfeel::OpenBolt(nullptr) && !leverfeel::OpenBolt("nosuch"), "a gun with no row: a closed bolt");
}

// ---- l1 to l5 ----
struct Told {
    int ends = 0, lets = 0, homes = 0, ridden = 0, stays = 0;
    int endAt = -1, letAt = -1, homeAt = -1;
    int hand = -2;
};
void Note(Told& t, const leverfeel::LeverOut& o, int frame) {
    if (o.end)
        ++t.ends, t.endAt = frame, t.hand = o.hand;
    if (o.letGo)
        ++t.lets, t.letAt = frame;
    if (o.home)
        ++t.homes, t.homeAt = frame, t.ridden += o.ridden, t.stays += o.stays;
}
constexpr float kTravels[] = {0.0457f, 0.035f, 0.050f, 0.0635f, 0.07f, 0.083f, 0.0935f, 0.11f};

void Pulls() {
    int wrong = 0, runs = 0;
    std::mt19937 rng(7);
    std::uniform_real_distribution<float> shake(-0.0008f, 0.0008f);
    for (const float travel : kTravels)
        for (const float hz : {72.0f, 90.0f, 120.0f})
            for (const float draw : {0.06f, 0.15f, 0.5f})
                for (int hand = 0; hand < 2; ++hand) {
                    leverfeel::Lever s;
                    Told t;
                    const float dt = 1.0f / hz;
                    int frame = 0, reached = -1, letFrame = -1, homeFrame = -1;
                    auto step = [&](float back, int by) {
                        leverfeel::LeverIn in;
                        in.back = std::clamp(back, 0.0f, travel), in.travel = travel, in.hand = by;
                        Note(t, leverfeel::Step(s, in), frame);
                        return in.back;
                    };
                    // Drawn 6 mm past its stop (a hand does), held a third of a second with its shake, let go of: home in 60 ms.
                    for (float at = 0.0f; at < draw; at += dt, ++frame)
                        if (step((travel + 0.006f) * at / draw, hand) >= leverfeel::EndAt(travel) && reached < 0)
                            reached = frame;
                    for (float at = 0.0f; at < 0.33f; at += dt, ++frame)
                        if (step(travel + shake(rng), hand) >= leverfeel::EndAt(travel) && reached < 0)
                            reached = frame;
                    letFrame = frame;
                    step(travel, -1), ++frame;
                    for (float at = dt; at < 0.2f; at += dt, ++frame)
                        if (step(travel * std::fmax(1.0f - at / 0.06f, 0.0f), -1) <= leverfeel::kHomeAt && homeFrame < 0)
                            homeFrame = frame;
                    ++runs;
                    wrong += t.ends != 1 || t.lets != 1 || t.homes != 1 || t.endAt != reached || t.letAt != letFrame || t.homeAt != homeFrame || t.hand != hand ||
                             t.ridden || t.stays;
                }
    Check("l1", wrong == 0, "%d pulls (8 travels, 3 rates, 3 speeds, either hand): each its end, its let-go and its slam once, in their own frames: %d wrong", runs,
          wrong);
}

// One gun's handle led through these places (m), a hand on it where by is 0 or 1; each held 3 frames, 8 frames on the way.
Told Led(float travel, std::initializer_list<std::pair<float, int>> places, bool stays = false, float rest = 0.0f) {
    leverfeel::Lever s;
    Told t;
    float at = 0.0f;
    int frame = 0;
    for (const auto& [to, by] : places) {
        const float from = at;
        for (int k = 1; k <= 11; ++k, ++frame) {
            const bool rests = by < 0 && rest > 0.0f && std::fabs(to - rest) < 1e-6f;  // (in its notch in the frame it's let go of: handmag.cpp)
            at = rests ? to : from + (to - from) * std::fmin(static_cast<float>(k) / 8.0f, 1.0f);
            leverfeel::LeverIn in;
            in.back = at, in.travel = travel, in.hand = by, in.stays = stays, in.rest = rests ? rest : 0.0f;
            Note(t, leverfeel::Step(s, in), frame);
        }
    }
    return t;
}

// l6: drawn so far, eased home with the hand on it: hands.cpp's HeldLever, by the rule its let-go goes by.
void EasedHome() {
    int wrong = 0, runs = 0;
    for (float travel : {0.036f, 0.07f, 0.08f, 0.0996f, 0.141f})
        for (float share : {0.27f, 0.3f, 0.45f, 0.49f, 0.51f, 0.8f, 1.0f, 0.3f}) {
            static leverfeel::Lever s;
            if (share == 0.27f)
                s = leverfeel::Lever{};  // (then one pull after another on the same handle: a long one's way isn't the next's)
            ++runs;
            int homes = 0, chambers = 0;
            for (int i = 0; i <= 80; ++i) {
                leverfeel::LeverIn in;
                in.travel = travel;
                in.back = travel * share * (i <= 40 ? i / 40.0f : (80 - i) / 40.0f);
                in.hand = 0;
                const leverfeel::LeverOut o = leverfeel::Step(s, in);
                homes += o.home && o.ridden;
                chambers += o.home && o.ridden && workhand::LeverChambers(o.most >= leverfeel::kToCharge * travel, true, false, true, true, 31);
            }
            wrong += chambers != (share > 0.5f) || homes > 1 || (share > 0.5f && homes != 1);
        }
    Check("l6", wrong == 0, "%d pulls eased home, 27 to 100 percent of the way: the next round goes in from half on, never under it: %d wrong", runs, wrong);
}

void Followed() {
    int wrong = 0;
    for (const float travel : kTravels) {
        const Told waver = Led(travel, {{travel, 0}, {0.8f * travel, 0}, {travel, 0}, {0.7f * travel, 0}, {travel, 0}});
        const Told again = Led(travel, {{travel, 0}, {0.5f * travel, 0}, {travel, 0}, {0.0f, 0}, {travel, 0}});
        const Told part = Led(travel, {{0.9f * travel, 1}, {0.2f * travel, 1}, {0.93f * travel, 1}, {0.0f, -1}});
        const Told half = Led(travel, {{0.5f * travel, 0}, {0.0f, -1}});
        wrong += waver.ends != 1 || again.ends != 3 || part.ends != 0 || part.lets != 1 || part.homes != 1 || half.ends != 0 || half.lets != 1 || half.homes != 1;
    }
    Check("l2", wrong == 0, "wavering at the end is one pull, back past half way another, short of the end none at every travel: %d wrong", wrong);

    wrong = 0;
    for (const float travel : kTravels) {
        const Told eased = Led(travel, {{travel, 0}, {0.0f, 0}, {0.0f, -1}});
        const Told short_ = Led(travel, {{travel, 0}, {0.1f * travel, 0}, {0.0f, -1}});
        const Told caught = Led(travel, {{travel, 0}, {0.0f, -1}}, true);
        const Told touched = Led(travel, {{0.1f * travel, 0}, {0.0f, -1}});
        wrong += eased.ends != 1 || eased.homes != 1 || eased.ridden != 1 || eased.lets != 0 || short_.ridden != 1 || short_.homes != 1 || caught.homes != 1 ||
                 caught.stays != 1 || caught.ridden != 0 || touched.homes != 0 || touched.lets != 0;
    }
    Check("l3", wrong == 0, "eased home: no slam, no let-go; its bolt caught back: the handle alone; a touch: nothing at every travel: %d wrong", wrong);

    const float travel = 0.083f, notch = 0.075f;
    const Told notched = Led(travel, {{travel, 0}, {notch, -1}, {notch, -1}}, false, notch);
    const Told knocked = Led(travel, {{travel, 0}, {notch, -1}, {notch, -1}, {0.0f, -1}}, false, notch);
    Check("l4", notched.lets == 0 && notched.homes == 0 && notched.ends == 1 && knocked.homes == 1 && knocked.ridden == 0, "up into its notch: %d let-go, knocked out: %d slam",
          notched.lets, knocked.homes);
    // The last shot holds it open (no hand), the hand takes it there: nothing hits its stop; tugged off it and let go: home. The release alone: it slams.
    const Told heldOpen = Led(travel, {{travel, -1}, {travel, 0}, {0.0f, -1}});
    const Told released = Led(travel, {{travel, -1}, {0.0f, -1}});
    Check("l4", heldOpen.ends == 0 && heldOpen.homes == 1 && heldOpen.ridden == 0 && heldOpen.lets == 1 && released.homes == 1 && released.lets == 0 && released.ridden == 0,
          "held open and taken there: %d ends, let go of %d slam; sent home by its release: %d slam", heldOpen.ends, heldOpen.homes, released.homes);

    leverfeel::Lever s;
    Told t;
    leverfeel::LeverIn in;
    in.travel = travel, in.hand = 0, in.back = travel;
    leverfeel::Step(s, in);
    in.travel = 0.0f;
    Note(t, leverfeel::Step(s, in), 0);
    in = leverfeel::LeverIn{};
    in.travel = 0.06f;
    for (int i = 0; i < 20; ++i)
        Note(t, leverfeel::Step(s, in), i);
    const bool changed = t.ends + t.lets + t.homes == 0;
    for (const float bad : {std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity(), -1.0f, 9.0f})
        for (int which = 0; which < 2; ++which) {
            leverfeel::LeverIn b;
            b.travel = which ? bad : travel, b.back = which ? 0.02f : bad, b.hand = 0;
            leverfeel::Step(s, b);
        }
    s = leverfeel::Lever{};
    Check("l5", changed, "the gun gone in the middle of a pull: nothing told of the next one (%d ends, %d let-gos, %d slams); broken numbers taken", t.ends, t.lets, t.homes);
}

// ---- m1: the train's M9 as a held gun ----
void Slide() {
    int wrong = 0;
    const float travel = trainpistol::kSlideTravel, stop = trainpistol::kSlideLock;
    for (int hand = 0; hand < 2; ++hand) {
        const Told there = Led(travel, {{stop, hand}, {0.0f, -1}}), on = Led(travel, {{stop, hand}, {travel, hand}, {0.0f, -1}}), looked = Led(travel, {{0.4f * travel, hand}, {0.0f, hand}});
        wrong += there.ends != 0 || there.lets != 1 || there.homes != 1 || there.ridden || on.ends != 1 || on.lets != 1 || on.homes != 1 || on.ridden || on.hand != hand || looked.ends != 0 ||
                 looked.lets != 0 || looked.homes != 1 || looked.ridden != 1;
        // (Taken there it stands so far back in the hand's first frame: handmag.cpp.)
        leverfeel::Lever s;
        leverfeel::LeverIn in;
        in.travel = travel;
        leverfeel::Step(s, in);
        in.back = stop, in.hand = hand;
        const leverfeel::LeverOut taken = leverfeel::Step(s, in);
        wrong += taken.end || taken.letGo || taken.home;
    }
    Check("m1", wrong == 0 && stop < leverfeel::EndAt(travel) && stop > leverfeel::kToCharge * travel,
          "the M9's slide on its stop (%.1f of its %.1f mm): taken there nothing's hit, let go of there or drawn on to its end it slams once, either hand: %d wrong", stop * 1000.0f,
          travel * 1000.0f, wrong);
}

// ---- p1, p2 ----
void Pulses() {
    int wrong = 0;
    float last = 0.0f;
    for (float kg = 0.5f; kg <= 14.0f; kg += 0.1f) {
        const float share = leverfeel::ShareOf(kg);
        wrong += share < last || share < 0.6f || share > 1.25f;
        last = share;
        const auto of = [&](Feel f) { return leverfeel::PulseOf(f, share, 1.0f); };
        for (int f = 0; f <= static_cast<int>(Feel::kTap); ++f) {
            const leverfeel::Pulse p = of(static_cast<Feel>(f));
            wrong += !(p.amplitude > 0.0f && p.amplitude <= 1.0f && p.seconds >= 0.0149f && p.seconds <= 0.0501f);
        }
        wrong += of(Feel::kEndPull).amplitude <= of(Feel::kEndGun).amplitude || of(Feel::kHomeGun).amplitude <= of(Feel::kLetGo).amplitude;
        wrong += of(Feel::kRidden).amplitude > 0.15f * of(Feel::kHomeGun).amplitude / 0.48f;
        // The tap: over what eased home is, under the stop and the slam, in strength and in length.
        const leverfeel::Pulse tap = of(Feel::kTap);
        wrong += tap.amplitude <= 1.5f * of(Feel::kRidden).amplitude || tap.amplitude >= 0.7f * of(Feel::kEndPull).amplitude || tap.seconds >= of(Feel::kEndPull).seconds ||
                 tap.amplitude >= 0.7f * of(Feel::kHomeGun).amplitude || tap.seconds >= of(Feel::kHomeGun).seconds;
    }
    // A shot's least: recoil.h's 0.45 + 0.55 x its data's rumble, at least 0.4 in every gun's row that fires.
    float least = 1.0f;
    for (const recoilguns::Row& row : recoilguns::kRows)
        if (row.magazine >= 1 && row.kind != recoil::Kind::kNone && !recoil::Launcher(row.kind))
            least = std::fmin(least, 0.45f + 0.55f * std::fmax(row.rumble[0], row.rumble[1]));
    const float tap = leverfeel::PulseOf(Feel::kTap, 1.0f, 1.0f).amplitude;
    wrong += tap >= 0.6f * least;
    Check("p1", wrong == 0, "the pulses over 0.5 to 14 kg: %d wrong; the tap %.2f for 18 ms, the weakest stop %.2f, slam %.2f, shot %.2f", wrong, tap,
          leverfeel::PulseOf(Feel::kEndPull, leverfeel::ShareOf(0.95f), 1.0f).amplitude, leverfeel::PulseOf(Feel::kHomeGun, leverfeel::ShareOf(0.95f), 1.0f).amplitude, least);
    Check("p1", leverfeel::PulseOf(Feel::kHomeGun, 1.25f, 2.0f).amplitude == 1.0f && leverfeel::PulseOf(Feel::kTap, 1.0f, 0.5f).amplitude == 0.14f &&
                    leverfeel::PulseOf(Feel::kTap, 1.0f, -3.0f).amplitude == 0.0f && leverfeel::ShareOf(0.0f) == 1.0f && leverfeel::ShareOf(NAN) == 1.0f,
          "a strength of 2 stops at 1, a half is half; no weight known is a rifle's");
    int none = 0;
    for (const char* shape : kHandReloaded) {
        const gunbodies::Body* body = std::strcmp(shape, "m416") ? gunbodies::For(shape) : nullptr;
        none += std::strcmp(shape, "m416") && !(body && body->spec->massEmpty > 0.5f);
        std::printf("       %-9s %5.2f kg: %.2f\n", shape, body ? body->spec->massEmpty : 3.1f, leverfeel::ShareOf(body ? body->spec->massEmpty : 3.1f));
    }
    Check("p2", none == 0, "every hand-reloaded gun has its weight: %d without", none);
}

// ---- q1 ----
void Gates() {
    leverfeel::Queue q;
    q.Add(0, {0.3f, 0.02f}), q.Add(0, {0.7f, 0.025f}), q.Add(0, {0.5f, 0.05f}), q.Add(1, {0.2f, 0.018f}), q.Add(-1, {0.9f, 0.01f}), q.Add(2, {0.9f, 0.01f});
    Check("q1", q.want[0].amplitude == 0.7f && q.want[0].seconds == 0.025f && q.want[1].amplitude == 0.2f, "the strongest of a frame, a hand each");
    leverfeel::Gate g;
    g.awake[0] = true, g.awake[1] = false;
    const bool asleep = !*leverfeel::LeftOut(g, 0) && *leverfeel::LeftOut(g, 1);
    g.awake[1] = true, g.recoil[1] = true;
    const bool recoil = !*leverfeel::LeftOut(g, 0) && *leverfeel::LeftOut(g, 1);
    g.recoil[1] = false, g.notInPlay = "a seat";
    Check("q1", asleep && recoil && !std::strcmp(leverfeel::LeftOut(g, 0), "a seat") && !std::strcmp(leverfeel::LeftOut(g, 1), "a seat"),
          "left out: a controller asleep, recoil's own in that hand, a seat");
    leverfeel::NoteRecoil(1, 0.05f, 1000);
    leverfeel::NoteRecoil(5, 0.05f, 1000), leverfeel::NoteRecoil(0, NAN, 1000);
    Check("q1", leverfeel::RecoilRuns(1, 1000) && leverfeel::RecoilRuns(1, 1050) && !leverfeel::RecoilRuns(1, 1052) && !leverfeel::RecoilRuns(0, 1000),
          "recoil's pulse of 50 ms keeps its hand for its 50 ms, the other hand never");
}

// ---- r1, r2 ----
int Said(const char* part) {
    return static_cast<int>(std::count_if(g_lines.begin(), g_lines.end(), [&](const std::string& l) { return l.find(part) != std::string::npos; }));
}
void Words(std::initializer_list<const char*> lines) {
    leverrun::BeginWords();
    for (const char* l : lines)
        leverrun::WeaponLine(l);
    leverrun::EndWords();
}
// A pull of a gun's handle by a hand, let go of: what was sent at its end's frame, at the let-go's and as it hit home.
struct Felt {
    std::vector<Sent> end, let, home, other;
};
Felt PullOnce(int hand, const char* shape, float travel) {
    Felt f;
    float back = 0.0f;
    const auto frame = [&](int by, std::vector<Sent>* want) {
        leverfeel::LeverIn in;
        in.back = back, in.travel = travel, in.hand = by;
        const leverfeel::LeverOut o = leverrun::Lever(leverrun::Part::kHeld, "gun", shape, in);
        g_sent.clear();
        leverrun::Frame();
        std::vector<Sent>& to = o.end ? f.end : o.letGo ? f.let : o.home ? f.home : f.other;
        to.insert(to.end(), g_sent.begin(), g_sent.end());
        (void)want;
    };
    for (int i = 0; i <= 12; ++i)
        back = travel * static_cast<float>(i) / 10.0f, back = std::fmin(back, travel), frame(hand, nullptr);
    for (int i = 0; i <= 5; ++i)
        frame(-1, nullptr), back = std::fmax(back - travel / 4.0f, 0.0f);
    return f;
}
void Whole() {
    Words({});
    const struct {
        const char* shape;
        float travel, kg;
    } pulled[] = {{"aks74u", 0.08f, 2.7f}, {trainpistol::kShape, trainpistol::kSlideTravel, 0.95f}};
    for (const auto& gun : pulled) {
        const float share = leverfeel::ShareOf(gun.kg);
        g_lines.clear();
        int wrong = 0;
        for (int hand = 0; hand < 2; ++hand) {
            const Felt f = PullOnce(hand, gun.shape, gun.travel);
            const auto is = [](const std::vector<Sent>& v, int side, float amplitude) {
                return std::any_of(v.begin(), v.end(), [&](const Sent& s) { return s.side == side && std::fabs(s.amplitude - amplitude) < 0.01f; });
            };
            wrong += f.end.size() != 2 || !is(f.end, hand, 0.70f * share) || !is(f.end, 1 - hand, 0.35f * share) || f.let.size() != 1 || !is(f.let, hand, 0.35f * share) ||
                     f.home.size() != 1 || !is(f.home, 1 - hand, 0.80f * share) || !f.other.empty();
        }
        Check("r1", wrong == 0 && Said("at its end") == 2 && Said("let go of") == 2 && Said("home from") == 2 && g_lines.size() == 6,
              "the %s's pulled by either hand: the stop in both hands, the let-go in the pulling one, the slam in the gun's: %d wrong, %d lines", gun.shape, wrong,
              static_cast<int>(g_lines.size()));
        if (g_lines.size() >= 3)
            std::printf("       %s\n       %s\n       %s\n", g_lines[0].c_str(), g_lines[1].c_str(), g_lines[2].c_str());
    }

    g_sent.clear(), g_lines.clear();
    const bool tapped = leverrun::Tap("the chamber is empty");
    leverrun::Frame();
    const bool one = g_sent.size() == 1 && g_sent[0].side == 1 && std::fabs(g_sent[0].amplitude - 0.28f) < 1e-4f;
    leverrun::Frame();
    Check("r1", tapped && one && g_sent.size() == 1 && g_lines.size() == 1, "the empty trigger's tap: the hand on the grip, once: %s",
          g_lines.empty() ? "" : g_lines[0].c_str());
    // Asleep, recoil's, a seat: left out and said; the pretend headset's hand goes.
    int kept = 0;
    g_sent.clear(), g_lines.clear();
    g_tracked[1] = false;
    leverrun::Tap("x"), leverrun::Frame(), kept += g_sent.empty() && Said("isn't seen") == 1;
    g_standIn = true;
    leverrun::Tap("x"), leverrun::Frame(), kept += g_sent.size() == 1;
    g_standIn = false, g_tracked[1] = true, g_sent.clear();
    g_notInPlay = "a seat";
    leverrun::Tap("x"), leverrun::Frame(), kept += g_sent.empty() && Said("left out: a seat") == 1;
    g_notInPlay = "";
    leverfeel::NoteRecoil(1, 0.2f, GetTickCount64());
    leverrun::Tap("x"), leverrun::Frame(), kept += g_sent.empty() && Said("recoil's own") == 1;
    leverfeel::g_recoilUntil[1] = 0;
    Check("r1", kept == 4, "asleep, in a seat, under recoil's own: left out and said; the pretend headset's sent: %d of 4", kept);

    g_sent.clear();
    const bool struck = leverrun::Struck(leverrun::Hit::kRelease, "m16a4", 0, 1);
    leverrun::Frame();
    const bool both = g_sent.size() == 2;
    g_sent.clear();
    leverrun::Struck(leverrun::Hit::kRelease, "mp7", -1, 1), leverrun::Frame();
    const bool gunOnly = g_sent.size() == 1 && g_sent[0].side == 1;
    g_sent.clear();
    leverrun::Struck(leverrun::Hit::kLatch, "m320alone", 0, 1), leverrun::Frame();
    Check("r1", struck && both && gunOnly && g_sent.size() == 1 && g_sent[0].side == 0, "a bolt sent home by its release: both hands; by the magazine: the gun's; a latch: the finger's");

    // The words.
    g_lines.clear();
    Words({"leverbuzz 1 1.5"});
    g_sent.clear(), leverrun::Tap("x"), leverrun::Frame();
    const bool louder = g_sent.size() == 1 && std::fabs(g_sent[0].amplitude - 0.42f) < 1e-4f && leverfeel::RackLive() && Said("at 1.50 of") == 1;
    Words({"leverbuzz 0"});
    g_sent.clear();
    const Felt off = PullOnce(0, "aks74u", 0.08f);
    const bool silent = !leverrun::On() && !leverrun::Tap("x") && !leverrun::Struck(leverrun::Hit::kPumpHome, "r870", 0, 1) && leverfeel::RackLive() && off.end.empty() &&
                        off.let.empty() && off.home.empty() && off.other.empty();
    leverrun::Frame();
    Words({"racklive 0"});
    const bool rackOff = !leverfeel::RackLive() && leverrun::On();
    Words({"leverbuzz 1 nan"});
    const bool broken = leverrun::On() && leverfeel::RackLive();
    g_sent.clear(), leverrun::Tap("x"), leverrun::Frame();
    leverrun::BeginWords();
    int taken = 0;
    for (const char* l : {"leversound 1", "clever leverbuzzer 1", "xracklive 0", "racklive_x 0", "drysound 0", "lever", "sound bolt"})
        taken += leverrun::WeaponLine(l);
    const bool own = leverrun::WeaponLine("  racklive 1") && leverrun::WeaponLine("leverbuzz");
    leverrun::EndWords();
    Check("r2", louder && silent && rackOff && broken && taken == 0 && own && leverrun::On() && leverfeel::RackLive() && std::isfinite(g_sent.empty() ? 0.0f : g_sent[0].amplitude),
          "on with no line; 1.5 is half as strong again; 0 sends nothing and says so to whoever asks; racklive by itself; other words left alone (%d taken)", taken);
}

// ---- The counts: a gun as ammo.cpp, input.cpp and hands.cpp (or reload.cpp) keep it, by leverfeel.h's rules ----
struct Gun {
    const char* shape = "";
    int box = 30;             // a magazine's rounds
    bool open = false, on = true;
    int loaded = 31, spare = 120;  // the mod's count: the one the gun keeps, the chamber's, the magazine's
    bool magIn = true, dry = false;
    bool drawn = false;       // the handle back at its end, a hand on it
    int fired = 0, lost = 0, clicks = 0;
    int kept = 0;             // rounds moved from the spare ones as the floor of a gun with none (StaysAtEject)

    bool Live() const { return leverfeel::ChamberLive(on, open, dry, loaded); }
    // input.cpp's FireBlocked, and the shot the game then fires.
    void Trigger() {
        const bool blocked = (!magIn && !Live()) || dry || loaded <= 1 || drawn;
        if (blocked) {
            clicks += !drawn;
            return;
        }
        --loaded, ++fired;
        // hands.cpp: run dry with its magazine in (pickrules::SeeDry); with it out, racklive's own.
        if (loaded <= 1 && (magIn || (on && !open)))
            dry = true;
    }
    void MagOut() {
        if (!magIn)
            return;
        const bool live = Live();
        const int keep = live ? leverfeel::KeptAtEject(live, loaded, spare) : pickrules::StaysAtEject(loaded, spare);
        spare += loaded - keep, loaded = keep;
        magIn = false;
        if (open)
            dry = true;  // (the belt out of the feed)
    }
    void MagIn() {
        if (magIn)
            return;
        const int take = std::min(box, spare);
        loaded += take, spare -= take;
        magIn = true;
    }
    // The handle to its end (ammo::ThrowChambered), and let go of (workhand::LeverChambers).
    bool Back() {
        drawn = true;
        if (!Live())
            return false;
        --loaded, ++lost, dry = true;
        return true;
    }
    void Forward() {
        drawn = false;
        if (workhand::LeverChambers(true, dry, !magIn, true, true, loaded))
            dry = false;
    }
    int Total() const { return loaded + spare + fired + lost; }
};
Gun Of(const char* shape) {
    const recoilguns::Row* row = RowOf(shape);
    Gun g;
    g.shape = shape;
    g.open = leverfeel::OpenBolt(shape);
    g.box = g.open ? row->magazine : row->magazine - 1;
    g.loaded = g.box + 1;  // (met with the game's own full count: the one the gun keeps out of it)
    g.spare = 4 * g.box;
    return g;
}
int FireAll(Gun& g, int most = 400) {
    const int before = g.fired, clicks = g.clicks;
    for (int i = 0; i < most && g.clicks == clicks; ++i)
        g.Trigger();
    return g.fired - before;
}

void Chambers() {
    int wrong = 0, closed = 0, throws = 0, opens = 0, openWrong = 0;
    for (const char* shape : kHandReloaded) {
        Gun g = Of(shape);
        const int total = g.Total();
        if (g.open) {
            ++opens;
            bool thrown = false;
            for (int i = 0; i < 3; ++i)
                thrown = g.Back() || thrown, g.Forward();
            openWrong += thrown || g.lost;
            g.MagOut();
            openWrong += FireAll(g) != 0;
            g.MagIn();
            g.Back(), g.Forward();
            openWrong += FireAll(g) != g.box || g.Total() != total;
            continue;
        }
        ++closed;
        // c1: a full gun's magazine out: one shot, then a click; a fresh one in: nothing till the handle; then its whole box.
        g.MagOut();
        const int lucky = FireAll(g);
        g.MagIn();
        const int before = FireAll(g);
        g.Back(), g.Forward();
        const int box = FireAll(g);
        // Run dry: the magazine out keeps nothing to fire; a fresh one and the handle: its whole box; full on a loaded chamber: one more than the box.
        g.MagOut();
        const int dry = FireAll(g);
        g.MagIn(), g.Back(), g.Forward();
        g.MagOut(), g.MagIn();
        const int plus = FireAll(g);
        const bool ok = lucky == 1 && before == 0 && box == g.box && dry == 0 && plus == g.box + 1 && g.lost == 0 && g.Total() == total;
        wrong += !ok;
        std::printf("       %-9s a box of %3d: %d with the magazine out, then a click; %d before the handle, %d after; %d on a loaded chamber\n", shape, g.box, lucky, before, box,
                    plus);
        // c2.
        Gun h = Of(shape);
        const int spare = h.spare, loaded = h.loaded;
        const bool first = h.Back(), again = h.Back();
        const int trigger = h.fired;
        h.Trigger();
        const bool held = h.fired == trigger;
        h.Forward();
        bool good = first && !again && held && h.loaded == loaded - 1 && h.spare == spare && h.lost == 1 && FireAll(h) == h.box - 1;
        // Dry: a reload that needs the pull throws none.
        h.MagOut(), h.MagIn();
        const int lost = h.lost;
        good = good && !h.Back() && (h.Forward(), h.lost == lost) && h.loaded == h.box + 1;
        // Every round out by the handle alone, to the last: one a pull, then nothing, never under what the gun keeps.
        int pulls = 0;
        for (int i = 0; i < 3 * h.box; ++i)
            pulls += h.Back(), h.Forward();
        good = good && pulls == h.box && h.loaded == 1 && FireAll(h) == 0 && h.Total() == total;
        // The magazine out: the chamber's own out by the handle, nothing after.
        h.MagOut(), h.MagIn(), h.Back(), h.Forward(), h.MagOut();
        const bool alone = h.Back();
        h.Forward();
        good = good && alone && !h.Back() && (h.Forward(), FireAll(h) == 0) && h.loaded == 1 && h.Total() == total;
        throws += !good;
    }
    Check("c1", closed == 58 && wrong == 0, "%d closed bolts: one fires with the magazine out, then the click; a full one on a loaded chamber fires one more: %d wrong", closed, wrong);
    Check("c2", throws == 0, "%d closed bolts: the handle throws one a pull, the count one less, the spare ones the same, the last one too: %d wrong", closed, throws);
    Check("c3", opens == 6 && openWrong == 0, "%d open bolts reloaded by hand (M240B, M249, PKP, Type 88, M60E4, LSAT): nothing thrown, nothing kept, the whole box fires: %d wrong", opens, openWrong);
}

void Random() {
    int wrong = 0, before = 0;
    for (const char* shape : kHandReloaded) {
        std::mt19937 rng(static_cast<unsigned>(std::strlen(shape)) * 7919u + shape[0]);
        Gun g = Of(shape), off = g;
        off.on = false;
        const int total = g.Total(), offTotal = off.Total();
        // c5's copy: the counts as they were before racklive, written out.
        int oldLoaded = off.loaded, oldSpare = off.spare;
        bool oldIn = true, oldDry = false;
        for (int i = 0; i < 200000 / static_cast<int>(std::size(kHandReloaded)) + 1; ++i) {
            const int what = static_cast<int>(rng() % 9);
            for (Gun* x : {&g, &off})
                switch (what) {
                case 0: x->MagOut(); break;
                case 1: x->MagIn(); break;
                case 2: x->Back(); break;
                case 3: x->Forward(); break;
                default: x->Trigger(); break;
                }
            static bool s_oldDrawn = false;
            if (i == 0)
                s_oldDrawn = false;
            if (what == 0 && oldIn) {
                const int keep = oldLoaded >= 1 || oldSpare >= 1 ? 1 : 0;
                oldSpare += oldLoaded - keep, oldLoaded = keep, oldIn = false;
                if (off.open)
                    oldDry = true;
            } else if (what == 1 && !oldIn) {
                const int take = std::min(off.box, oldSpare);
                oldLoaded += take, oldSpare -= take, oldIn = true;
            } else if (what == 2) {
                s_oldDrawn = true;
            } else if (what == 3) {
                s_oldDrawn = false;
                if (oldDry && oldIn && oldLoaded > 1)
                    oldDry = false;
            } else if (what > 3 && oldIn && !oldDry && oldLoaded > 1 && !s_oldDrawn) {
                --oldLoaded;
                if (oldLoaded <= 1)
                    oldDry = true;
            }
            before += off.loaded != oldLoaded || off.spare != oldSpare || off.dry != oldDry || off.lost != 0;
            wrong += g.Total() != total || off.Total() != offTotal || g.loaded < 0 || g.spare < 0 || g.loaded > g.box + 2 || (g.loaded < 1 && g.spare > 0);
            if (g.spare == 0 && g.loaded <= 1 && rng() % 50 == 0)  // (a crate: both alike)
                g = Of(shape), off = g, off.on = false, oldLoaded = off.loaded, oldSpare = off.spare, oldIn = true, oldDry = false, s_oldDrawn = false;
        }
    }
    Check("c4", wrong == 0, "random hands on every gun: loaded, spare, fired and thrown add up, never under the one the gun keeps, never over a full one on a loaded chamber: %d wrong",
          wrong);
    Check("c5", before == 0, "\"racklive 0\": the same counts as before it, step by step: %d apart", before);
}

void Checkpoints() {
    int wrong = 0, grew = 0, floors = 0;
    for (const char* shape : kHandReloaded) {
        const recoilguns::Row* row = RowOf(shape);
        const bool open = leverfeel::OpenBolt(shape);
        for (int raw = 0; raw <= row->magazine; ++raw)
            wrong += leverfeel::HiddenIn(true, open, row->magazine, raw);  // (the game's own counts)
        // Ten meetings of the gun kept full, a magazine changed on its loaded chamber each time; its record new each time (ammo.cpp's Gun: `fullest` the count
        // it's met with), its magazine as ammo.cpp's Capacity has it. A checkpoint's: the count as the mod wrote it, the hidden round in it. Put down and
        // taken up: what the hand hands over, without it (ammo::HandOverCount). And the two in turn.
        for (int way = 0; way < 3 && !open; ++way) {
            int raw = row->magazine;
            for (int life = 0; life < 10; ++life) {
                const int box = pickrules::MagazineHolds(row->magazine, leverfeel::GameMost(true, open, row->magazine, raw), 0, nullptr);
                const int old = pickrules::MagazineHolds(row->magazine, raw, 0, nullptr);  // (as it was: a round or two bigger each time)
                grew = std::max(grew, old - (row->magazine - 1));
                const bool in = leverfeel::HiddenIn(true, open, row->magazine, raw);
                const int loaded = in ? raw - 1 : raw + leverfeel::FloorFromSpare(true, true, row->magazine, raw, 90);
                wrong += box != row->magazine - 1 || loaded > row->magazine + 1;
                const int full = std::min(loaded, 2) + box;  // the magazine out and a full one in
                const bool checkpoint = way == 0 || (way == 2 && life % 2);
                raw = std::max(loaded, full) + (checkpoint ? 1 : 0);
                wrong += raw > row->magazine + 2;
            }
        }
        wrong += leverfeel::HiddenIn(false, open, row->magazine, row->magazine + 2);
        // "racklive 0", an open bolt, a bigger magazine than the table's: what was counted stands.
        wrong += leverfeel::GameMost(false, open, row->magazine, row->magazine + 2) != row->magazine + 2 ||
                 leverfeel::GameMost(true, open, row->magazine, row->magazine + 10) != row->magazine + 10 ||
                 leverfeel::GameMost(true, true, row->magazine, row->magazine + 2) != row->magazine + 2 ||
                 leverfeel::GameMost(true, open, row->magazine, row->magazine / 2) != row->magazine / 2;
        // c8.
        const bool plus = leverfeel::FloorFromSpare(true, true, row->magazine, row->magazine, 1) == 1;
        floors += !plus || leverfeel::FloorFromSpare(false, true, row->magazine, row->magazine, 60) || leverfeel::FloorFromSpare(true, false, row->magazine, row->magazine, 60) ||
                  leverfeel::FloorFromSpare(true, true, row->magazine, row->magazine, 0) || leverfeel::FloorFromSpare(true, true, row->magazine, row->magazine - 1, 60) ||
                  leverfeel::FloorFromSpare(true, true, row->magazine, row->magazine + 1, 60);
        if (!open) {
            Gun g = Of(shape);
            const int total = g.Total(), floor = leverfeel::FloorFromSpare(true, g.Live(), row->magazine, g.loaded, g.spare);
            g.loaded += floor, g.spare -= floor;
            floors += FireAll(g) != row->magazine || g.Total() != total;
        }
    }
    wrong += leverfeel::HiddenIn(true, false, 1, 3) || leverfeel::HiddenIn(true, false, 0, 2);
    Check("c6", wrong == 0 && grew >= 1,
          "ten checkpoints, ten times put down and taken up, on every gun: its magazine never bigger (it was, by %d), never over a full one, the chamber's and the hidden round; the "
          "game's own counts never taken for it: %d wrong",
          grew, wrong);
    Check("c8", floors == 0, "met with the game's own full count: all of it fires, 31 of a rifle's; the rounds still add up; nothing on an empty chamber, with none spare or a part-used one: %d wrong",
          floors);

    leverfeel::NoteThrown(5000);
    const bool once = leverfeel::TakeThrown(5010) && !leverfeel::TakeThrown(5011);
    leverfeel::NoteThrown(6000);
    Check("c7", once && !leverfeel::TakeThrown(6400) && !leverfeel::TakeThrown(6401), "a thrown round is taken for no shot once, and never a shot 0.4 s after");
}

// ---- k1 ----
void Clicks() {
    using leverfeel::TubeClicks;
    const bool m1014 = TubeClicks(false, true, 2, true, false);     // two shells up the tube, the bolt held open or home on nothing
    const bool empty = TubeClicks(false, true, 0, true, false) && TubeClicks(false, true, 0, false, false);
    const bool quiet = !TubeClicks(false, true, 2, true, true) && !TubeClicks(false, true, 0, true, true) &&  // (its action off home)
                       !TubeClicks(false, true, 3, false, false);                                             // (a hull with shells up the tube, or a live one)
    const bool own = TubeClicks(true, false, 2, true, false) && !TubeClicks(false, false, 0, true, false);    // ("leverbuzz 0": its cocked hammer's alone)
    Check("k1", m1014 && empty && quiet && own, "nothing chambered: a click every pull, shells up the tube or none (%d %d); none off home or on a hull (%d); the old way (%d)", m1014,
          empty, quiet, own);
}

// ---- h1 to h3 ----
void Clips() {
    using namespace handlesound;
    int wrong = 0;
    for (int rate : {22050, 48000})
        for (int channels : {1, 2})
            for (int hitMs : {12, 48, 104, 240}) {
                // A quiet scrape, then the hit and its ring, a second and smaller one after.
                const int frames = rate * 4 / 10, hit = rate * hitMs / 1000;
                std::vector<int16_t> pcm(static_cast<size_t>(frames) * channels);
                std::mt19937 rng(7);
                for (int i = 0; i < frames; ++i) {
                    const float since = static_cast<float>(i - hit) / rate;
                    const float loud = i < hit ? 600.0f : 600.0f + 20000.0f * std::exp(-since / 0.02f) + (since > 0.09f ? 6000.0f * std::exp(-(since - 0.09f) / 0.01f) : 0.0f);
                    const int v = static_cast<int>(loud * (static_cast<float>(rng() % 2001) / 1000.0f - 1.0f));
                    for (int c = 0; c < channels; ++c)
                        pcm[static_cast<size_t>(i) * channels + c] = static_cast<int16_t>(v);
                }
                const int at = HitAt(pcm.data(), frames, channels, rate);
                wrong += std::abs(at - hit) > rate / 250;  // (4 ms)
                const Cut before = CutOf(Part::kBeforeHit, at, frames, rate), from = CutOf(Part::kFromHit, at, frames, rate), home = CutOf(Part::kHitHome, at, frames, rate);
                wrong += before.from != 0 || before.count != at || from.from != at || before.count + from.count != frames || before.silence || from.silence;
                // Let go of: the hit sounds with the slam felt, whether it lies before or after that in its clip.
                wrong += std::abs(home.silence + at - home.from - static_cast<int>(kSpringHome * rate + 0.5f)) > 0 || home.from + home.count != frames || (home.silence && home.from);
                for (Part part : {Part::kBeforeHit, Part::kFromHit, Part::kHitHome}) {
                    const Cut cut = CutOf(part, at, frames, rate);
                    const std::vector<int16_t> s = Samples(pcm.data(), frames, channels, rate, part);
                    wrong += static_cast<int>(s.size()) != (cut.silence + cut.count) * channels;
                    if (s.empty())
                        continue;
                    wrong += cut.from + cut.count < frames && s.back() != 0;                       // ends at nothing where it was cut
                    wrong += cut.from > 0 && s[static_cast<size_t>(cut.silence) * channels] != 0;  // ... and begins there
                    // Its middle as the clip has it.
                    const size_t mid = static_cast<size_t>(cut.count / 2);
                    wrong += cut.count > rate / 50 && s[(cut.silence + mid) * channels] != pcm[(cut.from + mid) * channels];
                }
            }
    wrong += HitAt(nullptr, 100, 1, 48000) != 0 || !Samples(nullptr, 0, 1, 48000, Part::kFromHit).empty();
    const std::vector<int16_t> nothing(4800, 0);
    wrong += HitAt(nothing.data(), 4800, 1, 48000) != 0 || Samples(nothing.data(), 4800, 1, 48000, Part::kBeforeHit).size() != 0;
    Check("h1", wrong == 0, "a clip's hit found within 4 ms, its two parts the whole, the let-go's hit 60 ms after it, no click at a cut: %d wrong", wrong);

    Words({"leverbuzz 0"});
    const bool off = !g_on && PartOf(When::kDrawn, g_on) == Part::kWhole && PartOf(When::kAtEnd, g_on) == Part::kNone && PartOf(When::kLetGo, g_on) == Part::kWhole;
    Words({});
    const bool on = g_on && PartOf(When::kDrawn, g_on) == Part::kBeforeHit && PartOf(When::kAtEnd, g_on) == Part::kFromHit && PartOf(When::kLetGo, g_on) == Part::kHitHome;
    Check("h2", off && on, "\"leverbuzz 0\": every clip whole and none at the stop (%d); on with no line: in two (%d)", off, on);

    // The player's own, made by gamesounds.exe: read where they are, nothing asked of them but a hit inside.
    int clips = 0, bad = 0;
    float soonest[2] = {9.0f, 9.0f}, latest[2] = {};
    for (const char* folder : {"build\\sounds\\", "..\\..\\..\\build\\sounds\\"})
        for (int kind = 0; kind < 2 && (clips == 0 || kind); ++kind) {
            WIN32_FIND_DATAA found;
            const HANDLE h = FindFirstFileA((std::string(folder) + (kind ? "bolt*.wav" : "lever*.wav")).c_str(), &found);
            if (h == INVALID_HANDLE_VALUE)
                continue;
            do {
                const std::string wav = Source((std::string(folder) + found.cFileName).c_str(), false);
                size_t at = 12;
                uint16_t channels = 0, bits = 0;
                uint32_t rate = 0;
                while (at + 8 <= wav.size()) {
                    uint32_t size = 0;
                    std::memcpy(&size, wav.data() + at + 4, 4);
                    if (!std::memcmp(wav.data() + at, "fmt ", 4) && at + 24 <= wav.size())
                        std::memcpy(&channels, wav.data() + at + 10, 2), std::memcpy(&rate, wav.data() + at + 12, 4), std::memcpy(&bits, wav.data() + at + 22, 2);
                    if (!std::memcmp(wav.data() + at, "data", 4) && channels && rate && bits == 16) {
                        const int frames = static_cast<int>(std::min<size_t>(size, wav.size() - at - 8) / (2u * channels));
                        std::vector<int16_t> pcm(static_cast<size_t>(frames) * channels);
                        std::memcpy(pcm.data(), wav.data() + at + 8, pcm.size() * 2);
                        const int hit = HitAt(pcm.data(), frames, channels, static_cast<int>(rate));
                        const float s = static_cast<float>(hit) / static_cast<float>(rate);
                        ++clips, bad += hit < 0 || hit >= frames;
                        soonest[kind] = std::fmin(soonest[kind], s), latest[kind] = std::fmax(latest[kind], s);
                        break;
                    }
                    at += 8 + size + (size & 1);
                }
            } while (FindNextFileA(h, &found));
            FindClose(h);
        }
    if (!clips)
        std::printf("h3   SKIP the game's own clips aren't here (build\\sounds)\n");
    else
        Check("h3", bad == 0, "%d of the game's own clips: a lever's hit %.0f to %.0f ms in, a bolt's %.0f to %.0f: %d with none", clips, soonest[0] * 1000.0f, latest[0] * 1000.0f,
              soonest[1] * 1000.0f, latest[1] * 1000.0f, bad);
}

// ---- g1 ----
int Floor(void*, const float* at, loose::Plane* planes, int most) {
    if (most < 1)
        return 0;
    planes[0] = loose::Plane{{at[0], 0.0f, at[2]}, {0.0f, 1.0f, 0.0f}, loose::kTarmac, true};
    return 1;
}
void Thrown() {
    int wrong = 0, n = 0;
    float farthest = 0.0f, lowest = 1.0f, latest = 0.0f;
    std::set<const loose::Spec*> specs;
    for (const chamberround::Row& r : chamberround::kRows) {
        const int row = leverfeel::RowOf(r.shape);
        const loose::Spec* spec = leverfeel::SpecOf(row);
        wrong += row != n || !spec || !leverfeel::IsRound(leverfeel::kLooseRound + row) || leverfeel::OpenBolt(r.shape) || !RowOf(r.shape);
        ++n;
        if (!spec)
            continue;
        specs.insert(spec);
        // Its mesh's cartridge on its body: the middle's the middle, at the port.
        float inPort[12], toBone[12], out[3];
        leverfeel::InPort(r, 0.02f, inPort), leverfeel::ToBone(r, toBone), leverfeel::ThrownAt(r, out);
        const float half = 0.5f * leverfeel::CartridgeOf(r.shape).length;
        const float middle[3] = {toBone[3] + r.middle[0] + inPort[3], toBone[7] + r.middle[1] + inPort[7], toBone[11] + r.middle[2] + inPort[11]};
        for (int i = 0; i < 3; ++i)
            wrong += std::fabs(middle[i] - (r.port[i] + r.place[i] - (i == 2 ? 0.02f : 0.0f))) > 1e-5f;
        wrong += std::fabs(spec->boxMax[2] - 2.0f * half) > 1e-6f || spec->massEmpty < 0.008f || spec->massEmpty > 0.03f || !spec->casing;
        wrong += (r.port[0] < 0.0f) != (out[0] < 0.0f) || std::fabs(out[0]) < 1.0f || out[1] <= 0.0f;
        // Off a gun at 1.4 m: it falls, is heard, lies still on the ground and not in it.
        loose::Clear();
        loose::Frame f;
        f.dt = 1.0f / 72.0f;
        for (int i = 0; i < 3; ++i)
            f.roomToArms[i * 5] = 1.0f;
        f.floor = Floor;
        f.eye[1] = 1.6f, f.look[2] = -1.0f;
        loose::Step(f);
        float bone[12];
        std::memcpy(bone, inPort, sizeof(bone));
        bone[7] += 1.4f;
        const float across[3] = {1.0f, 0.0f, 0.0f};
        const int id = loose::Flick(*spec, leverfeel::kLooseRound + row, bone, 1, out, across, 1.4f, f);
        int hits = 0;
        float restAt = -1.0f;
        loose::Pose last;
        for (int i = 0; i < 72 * 6; ++i) {
            const loose::Result& now = loose::Step(f);
            for (int k = 0; k < now.hits; ++k)
                hits += now.hit[k].id == id && now.hit[k].gainDb > -18.0f;
            for (int k = 0; k < now.poses; ++k)
                if (now.pose[k].id == id) {
                    last = now.pose[k];
                    if (last.resting && restAt < 0.0f)
                        restAt = static_cast<float>(i) / 72.0f;
                }
        }
        const float radius = leverfeel::CartridgeOf(r.shape).radius;
        const float nose = last.bone[7] + last.bone[6] * 2.0f * half;  // its two ends' axis over the ground
        const float away = std::sqrt(last.bone[3] * last.bone[3] + last.bone[11] * last.bone[11]);
        wrong += !id || hits < 1 || restAt < 0.0f || last.bone[7] < radius - 0.003f || last.bone[7] > radius + 0.01f || nose < 0.0f || nose > radius + 0.01f ||
                 last.kind != leverfeel::kLooseRound + row || (last.bone[3] < 0.0f) != (out[0] < 0.0f);
        farthest = std::fmax(farthest, away), lowest = std::fmin(lowest, last.bone[7]), latest = std::fmax(latest, restAt);
    }
    loose::Clear();
    wrong += static_cast<int>(specs.size()) != n || leverfeel::SpecOf(-1) || leverfeel::SpecOf(n) || leverfeel::RowOf("p90") != -1 || leverfeel::IsRound(6);
    Check("g1", wrong == 0, "%d guns' rounds: out of the port on its side, %.1f m away at most, at rest by %.1f s, their base's middle %.1f mm over the ground at the least: %d wrong", n,
          farthest, latest, lowest * 1000.0f, wrong);
    for (const char* shape : kHandReloaded)
        if (leverfeel::RowOf(shape) < 0 && !leverfeel::OpenBolt(shape))
            std::printf("       %s: thrown out and counted, nothing drawn (no single cartridge in its mesh)\n", shape);
}

// ---- s1 ----
bool Has(const std::string& text, const char* part) {
    return text.find(part) != std::string::npos;
}
void Wiring() {
    const std::string skin = Source("src/skin.cpp"), hands = Source("src/hands.cpp"), ammo = Source("src/ammo.cpp"), input = Source("src/input.cpp"),
                      gear = Source("src/gearsounds.cpp"), run = Source("src/xr_runtime.cpp"), recoil = Source("src/recoilrun.cpp"), effects = Source("src/effects.cpp"),
                      reload = Source("src/reload.cpp");
    if (skin.empty() || hands.empty()) {
        std::printf("s1   SKIP the sources aren't here (run from the project's folder)\n");
        return;
    }
    Check("s1", leverfeel::kBuzzOnByDefault && leverfeel::kRackLiveByDefault, "both words on by default");
    const size_t begin = skin.find("leverrun::BeginWords();\n"), word = skin.find("if (leverrun::WeaponLine(line)) {"), end = skin.find("    leverrun::EndWords();\n");
    Check("s1", begin != std::string::npos && word != std::string::npos && end != std::string::npos && begin < word && word < end &&
                    Has(skin, "leverrun::BeginWords(), leverrun::EndWords();"),
          "skin.cpp: the words read, and as with no line without a file");
    Check("s1", Has(skin, "DrawThrownRounds(\"m416\", placing") && Has(skin, "DrawThrownRounds(roundShape, placing") && Has(skin, "DrawThrownRounds(HeldKindNow().shape, placing"),
          "skin.cpp: the thrown rounds drawn with the M416's draws and a held gun's, put away too");
    Check("s1", Has(ammo, "leverfeel::KeptAtEject(live, loaded, spare)") && Has(ammo, "Write(firing, loaded - 1, spare);\n    leverfeel::NoteThrown") &&
                    Has(ammo, "firing != g_firing") && Has(ammo, "leverfeel::HiddenIn(") && Has(ammo, "pickrules::MagazineHolds(table, leverfeel::GameMost(leverfeel::RackLive(),"),
          "ammo.cpp: the chamber's round kept, thrown at once, only the gun counted this frame");
    Check("s1", Has(input, "if (skin::MagazineOut() && !ammo::LiveInChamber())\n            return \"the magazine is out\";") &&
                    Has(input, "if (skin::MagazineOut() && !ammo::LiveInChamber())\n        return \"the magazine is out\";"),
          "input.cpp: with the magazine out the chamber's round fires, a held gun's and the M416's");
    // (The tap before anything can leave the dry click: other listeners may come before it.)
    const size_t dry = gear.find("void Dry(const char* why) {\n"), tap = gear.find("\n    leverrun::Tap(why);", dry), leave = gear.find("return;", dry);
    Check("s1", dry != std::string::npos && tap != std::string::npos && tap < leave && Has(recoil, "leverfeel::NoteRecoil(side, seconds") && Has(effects, "!leverfeel::TakeThrown("),
          "the tap with every dry click; recoil's pulse told; no flash for a thrown round");
    const size_t update = run.find("hands::Update(head);"), frame = run.find("leverrun::Frame();");
    Check("s1", update != std::string::npos && frame != std::string::npos && update < frame, "xr_runtime.cpp: sent once a frame, after the hands");
    const size_t held = hands.find("        HeldLever(magGun, heldMag, t.launcherPose, headPose);"), let = hands.find("        if (heldMag.leverLet) {");
    Check("s1", held != std::string::npos && let != std::string::npos && held < let && Has(hands, "ammo::PistolThrow()") && Has(hands, "ammo::TubeThrow()") &&
                    Has(hands, "reload::ChamberThrown();") && Has(reload, "leverfeel::NoteSlap(s);"),
          "hands.cpp: the round thrown before its let-go chambers the next; the pistol's, the shotgun's and the M416's too");
    const std::string handmag = Source("src/handmag.cpp");
    Check("s1", Has(hands, "enough = o.most >= leverfeel::kToCharge * magGun->leverTravel;") && Has(hands, "workhand::LeverChambers(enough, g_heldDry,") &&
                    Has(handmag, "kLeverToCharge = 0.5f;") && Has(hands, "!ammo::TubeChambered() && !ammo::TubeHullChambered(), offHome)"),
          "hands.cpp: eased home it chambers from as far back as a let-go does; the tube shotguns' click by the chamber");
    Check("s1", Has(hands, "    if (o.end && shape)\n        HandleClip(handlesound::When::kAtEnd);") && Has(hands, "            HandleClip(handlesound::When::kDrawn);\n        HeldLever(") &&
                    Has(hands, "    if (o.end)\n        sounds::PlayHandle(\"lever\", handlesound::When::kAtEnd);") && Has(reload, "sounds::PlayHandle(\"lever\", handlesound::When::kDrawn);") &&
                    Has(reload, "sounds::PlayHandle(\"bolt\", handlesound::When::kLetGo);") && Has(handmag, "kLeverSpring = 0.06f;") && Has(reload, "kSpringHome = 0.06;"),
          "a handle's hit heard at its stop and as it's home, a held gun's and the M416's, by the time both spring home in");
    // The train's M9: a held gun's magazine and slide, so all of the above is its too; its slide sounds with its own clips, and gone home on nothing it isn't on its stop.
    Check("s1", Has(skin, "constexpr HeldMagBones kTrainM9Bones{.gun = &trainpistol::kMag,") && Has(hands, "    if (const char* own = trainpistol::Clip(shape, home ? \"bolt\" : \"lever\")) {\n        if (*own)\n") &&
                    Has(hands, "hf.dry = g_heldDry && !g_heldHomeEmpty;") && Has(hands, "trainpistol::PullChambers(magGun, g_heldDry && !g_heldHomeEmpty,") &&
                    Has(hands, "trainpistol::SlideBack(magGun, g_heldDry && !g_heldHomeEmpty,") && Has(gear, "if (const char* own = trainpistol::Clip(shape, \"bolt\"))") &&
                    trainpistol::kMag.leverTravel == trainpistol::kSlideTravel && !leverfeel::OpenBolt(trainpistol::kShape),
          "the train's M9 as a held gun: its slide worked as a handle, by its own clips; home on an empty chamber it isn't held back");
    // Every gun of the guns' table the hands hold (a shape) with a magazine or a belt is in this file's list; the tube shotguns have their own count.
    int guns = 0, missing = 0;
    for (const recoilguns::Row& row : recoilguns::kRows) {
        if (!row.shape || row.magazine < 5 || !std::strcmp(row.shape, "m1014") || !std::strcmp(row.shape, "r870"))
            continue;
        ++guns;
        if (std::none_of(std::begin(kHandReloaded), std::end(kHandReloaded), [&](const char* s) { return !std::strcmp(row.shape, s); }))
            ++missing, std::printf("       %s isn't in this test's list\n", row.shape);
    }
    Check("s1", missing == 0 && guns + 1 == static_cast<int>(std::size(kHandReloaded)), "the guns' table's held guns with a magazine: %d and the M416, %d not in this list",
          guns, missing);
}

}  // namespace

int main() {
    OpenBolts();
    Pulls();
    EasedHome();
    Followed();
    Slide();
    Pulses();
    Gates();
    Whole();
    Chambers();
    Random();
    Checkpoints();
    Clicks();
    Clips();
    Thrown();
    Wiring();
    std::printf("\n%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
