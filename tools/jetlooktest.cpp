// Going Hunting's two looks before the takeoff (src/jetlook.h, weapon.txt "jetlook"), without the game: the prompts' text ids, how long a look counts as asked
// for, where the game's camera is sent; then the whole way through the back seat's own steering (src/jetcalm.h, src/jetsteer.h, as src/mountseat.cpp's
// JetObserve runs them) on a gimbal as measured, on the deck: a head turned so far to the side and held, and whether the camera comes into the level's trigger.
//   l1  which prompts ask for a look, and to which side
//   l2  a look is asked for as long as its prompt is made anew, 250 ms longer, and never with the word off
//   l3  where the camera goes: the head's own direction with nothing asked, with the head under 35 degrees or on the other side; all the way from 60 on, or
//       with the right stick pushed to that side; never back while the head goes on turning
//   l4  as it was ("jetlook 0"): neither look with the head under 110 degrees, held they took 118 and 114 (a quick swing goes a little past where it stops), the
//       left one none at all with the head 10 degrees up: the reason for all this
//   l5  with the help: both looks within a second and a half from 60 degrees on, the head up to 20 degrees up or 30 down, 72 and 120 builds a second, the
//       player's mouse a third as fast to three times as fast as the one measured
//   l6  ... by the right stick alone, the head straight on; the stick the other way does nothing
//   l7  left, then right, one after the other as the level asks; between them and after them the camera is back on the head
//   l8  the hooks in src (SKIP elsewhere): the prompt noted before the hook's way out with every sign of the mod's own off; the lead after the aim's calming and
//       before its steering; the stick's line; the word read with the file and without one
// The exit code is the number of failed checks.

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <string>

#include "../src/jetcalm.h"
#include "../src/jetlook.h"
#include "../src/jetsteer.h"

namespace {

int g_failed = 0, g_counted = 0;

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

constexpr const char* kLeftId = "ID_H_OBJ_SP_JET_CHECK_LEFT_SIDE_FLAPS_AND_STABILAZORS";
constexpr const char* kRightId = "ID_H_OBJ_SP_JET_CHECK_RIGHT_SIDE_FLAPS_AND_STABILAZORS";

// The level's own triggers (the camera's direction off the nose, and how near it must come).
struct Trigger {
    double yaw, pitch, cone;
};
constexpr Trigger kTriggers[2] = {{-128.2, -2.2, 10.0}, {128.6, -2.3, 15.0}};
const Trigger& Of(int side) { return kTriggers[side > 0]; }

// The seat on the deck: the head's direction through jetcalm.h and the look's help to jetsteer.h's counts, a count's turn shown 28 to 78 ms after its build.
struct Seat {
    double hz = 72.0;
    double rate = 1.0;  // the player's own mouse against the one the start's degrees a count were measured with
    double angle[2] = {};
    struct Count {
        double at, n[2], done;
    };
    std::deque<Count> counts;
    jetsteer::Look look;
    jetcalm::Head calm;
    double t = 0.0, last[2] = {1e9, 1e9};
    void Step(double headYaw, double headPitch, int side, float stick) {
        t += 1.0 / hz;
        for (Count& c : counts) {
            const double share = std::clamp((t - c.at - jetsteer::kShowDelay) / jetsteer::kShowSpread, 0.0, 1.0), d = share - c.done;
            c.done = share;
            angle[0] = std::clamp(angle[0] + d * c.n[0] * jetsteer::kYawStart * rate, -160.0, 160.0);
            angle[1] = std::clamp(angle[1] + d * c.n[1] * jetsteer::kPitchStart * rate, jetsteer::PitchLowAt(angle[0]), 75.0);
        }
        while (!counts.empty() && counts.front().done >= 1.0)
            counts.pop_front();
        jetseat::LookIn in;
        in.fresh = in.frameRead = in.seated = in.steer = in.allowed = true;
        in.builtAt = in.now = t;
        in.cameraKind = 1;
        in.rows = std::fabs(angle[0] - last[0]) + std::fabs(angle[1] - last[1]) > 1e-4 ? jetseat::Rows::kFresh : jetseat::Rows::kHeld;
        in.cameraYaw = static_cast<float>(angle[0]), in.cameraPitch = static_cast<float>(angle[1]);
        last[0] = angle[0], last[1] = angle[1];
        double yaw = 0.0, pitch = 0.0;
        jetcalm::HeadStep(calm, headYaw, headPitch, t);
        jetcalm::Led(calm, yaw, pitch);
        float aimYaw = static_cast<float>(yaw), aimPitch = static_cast<float>(pitch);
        jetlook::Further(side, stick, aimYaw, aimPitch);
        const jetsteer::Out o = jetsteer::Step(look, in, aimYaw, aimPitch);
        if (o.counts[0] || o.counts[1])
            counts.push_back({t, {static_cast<double>(o.counts[0]), static_cast<double>(o.counts[1])}, 0.0});
    }
    double Off(double yaw, double pitch) const {
        double a[3], b[3];
        jetsteer::Direction(angle[0], angle[1], a);
        jetsteer::Direction(yaw, pitch, b);
        return jetsteer::Between(a, b);
    }
    bool In(int side) const { return Off(Of(side).yaw, Of(side).pitch) < Of(side).cone; }
};

// The head turned to the side at 100 degrees a second, to `far` and held (its height reached by 60 degrees or its own end), for five seconds: when the camera
// came into the trigger, seconds after the head stood; -1 never. help: the look asked for with the word on.
double Looks(int side, double to, double height, bool help, float stick = 0.0f, double hz = 72.0, double rate = 1.0) {
    Seat s;
    s.hz = hz, s.rate = rate;
    for (int i = 0; i < hz; ++i)
        s.Step(0.0, 0.0, 0, 0.0f);
    double head = 0.0;
    const double still = to / 100.0;
    for (int i = 1; i < 5.0 * hz; ++i) {
        head = std::min(to, head + 100.0 / hz);
        s.Step(side * head, to > 0.0 ? height * head / to : height, help ? side : 0, stick);
        if (s.In(side))
            return std::max(0.0, i / hz - still);
    }
    return -1.0;
}
// The least turn of the head that brings the camera there, by whole degrees; 999 none up to 150.
int Least(int side, double height, bool help) {
    for (int to = 20; to <= 150; ++to)
        if (Looks(side, to, height, help) >= 0.0)
            return to;
    return 999;
}

void Ids() {
    Report("l1", "the two prompts' text ids, and nothing else",
           jetlook::SideOf(kLeftId) == -1 && jetlook::SideOf(kRightId) == 1 && !jetlook::SideOf(nullptr) && !jetlook::SideOf("") &&
               !jetlook::SideOf("ID_H_MES_SP_JET_PRESS_E_TO_CLOSE_CANOPY") && !jetlook::SideOf("ID_H_OBJ_SP_JET_CHECK_LEFT_SIDE") && !jetlook::SideOf("LEFT"),
           "left %d, right %d", jetlook::SideOf(kLeftId), jetlook::SideOf(kRightId));
}
void Asked() {
    const bool before = jetlook::Side(5) == 0 && jetlook::Side(100000) == 0;  // (nothing asked since the start, the clock's first moments too)
    jetlook::Asked(-1, 100000);
    const bool stands = jetlook::Side(100000) == -1 && jetlook::Side(100000 + jetlook::kAskedMs) == -1 && jetlook::Side(99990) == -1;  // (read a moment before it was noted: another thread's)
    const bool gone = jetlook::Side(100001 + jetlook::kAskedMs) == 0;
    jetlook::Asked(1, 200000);
    const bool other = jetlook::Side(200010) == 1;
    jetlook::g_on.store(false);
    const bool off = jetlook::Side(200010) == 0;
    jetlook::g_on.store(jetlook::kOnByDefault);
    Report("l2", "a look is asked for while its prompt stands and 250 ms longer; never with the word off; on without a line", before && stands && gone && other && off && jetlook::kOnByDefault,
           "%d %d %d %d %d", before, stands, gone, other, off);
}
void Where() {
    int wrong = 0;
    double most = 0.0;
    for (const int side : {-1, 1}) {
        for (float yaw = -160.0f; yaw <= 160.0f; yaw += 1.0f) {
            for (const float pitch : {-30.0f, 0.0f, 20.0f}) {
                float y = yaw, p = pitch;
                jetlook::Further(0, 1.0f, y, p);
                wrong += y != yaw || p != pitch;  // nothing asked for: the head's own, the stick whatever it does
                y = yaw, p = pitch;
                jetlook::Further(side, 0.0f, y, p);
                if (side * yaw <= jetlook::kFrom)
                    wrong += y != yaw || p != pitch;  // not yet, or to the other side
                if (side * yaw >= jetlook::kWhole)
                    wrong += std::fabs(y - side * jetlook::kPlaceYaw) > 1e-3f || std::fabs(p - jetlook::kPlacePitch) > 1e-3f;
                y = yaw, p = pitch;
                jetlook::Further(side, side * 1.0f, y, p);
                wrong += std::fabs(y - side * jetlook::kPlaceYaw) > 1e-3f || std::fabs(p - jetlook::kPlacePitch) > 1e-3f;  // the stick alone
                y = yaw, p = pitch;
                jetlook::Further(side, side * -1.0f, y, p);
                float y0 = yaw, p0 = pitch;
                jetlook::Further(side, 0.0f, y0, p0);
                wrong += y != y0 || p != p0;  // the stick the other way: nothing of its own
            }
        }
        float before = 0.0f;
        for (float turn = 0.0f; turn <= jetlook::kPlaceYaw; turn += 0.5f) {
            float y = side * turn, p = 0.0f;
            jetlook::Further(side, 0.0f, y, p);
            wrong += side * y < before - 1e-3f;  // (never back while the head goes on)
            before = side * y;
        }
        double at[3], to[3];
        jetsteer::Direction(side * jetlook::kPlaceYaw, jetlook::kPlacePitch, at);
        jetsteer::Direction(Of(side).yaw, Of(side).pitch, to);
        most = std::max(most, jetsteer::Between(at, to));
    }
    Report("l3", "the camera's place: the head's own direction, or ahead of it as asked; within 3 degrees of both triggers' middles, short of the edge at 130", !wrong && most < 3.0 && jetlook::kPlaceYaw < jetsteer::kDownSector - 3.0,
           "%d wrong, %.1f degrees off a middle at most", wrong, most);
}
void Before() {
    int least[2][3];
    const double heights[3] = {0.0, -10.0, 10.0};
    bool ok = true;
    for (int s = 0; s < 2; ++s)
        for (int h = 0; h < 3; ++h) {
            least[s][h] = Least(s ? 1 : -1, heights[h], false);
            ok = ok && least[s][h] >= 110;
        }
    Report("l4", "as it was: neither look comes with the head under 110 degrees", ok, "the least turn, 999 for never: left %d (10 down %d, 10 up %d), right %d (%d, %d)", least[0][0], least[0][1], least[0][2], least[1][0], least[1][1], least[1][2]);
}
void Helped() {
    int never = 0, tries = 0;
    double worst = 0.0;
    for (const int side : {-1, 1})
        for (const double to : {60.0, 65.0, 75.0, 90.0, 110.0, 125.0, 140.0})
            for (const double height : {-30.0, -10.0, 0.0, 20.0})
                for (const double hz : {72.0, 120.0})
                    for (const double rate : {0.33, 0.6, 1.0, 1.7, 3.0}) {
                        const double at = Looks(side, to, height, true, 0.0f, hz, rate);
                        ++tries, never += at < 0.0, worst = std::max(worst, at);
                    }
    Report("l5", "with the help: both looks from 60 degrees of the head on, within a second and a half", !never && worst < 1.5, "%d of %d never, %.2f s at worst; the least turn: left %d, right %d degrees", never, tries, worst, Least(-1, 0.0, true),
           Least(1, 0.0, true));
}
void ByStick() {
    double at[2], wrong[2];
    for (int s = 0; s < 2; ++s) {
        const int side = s ? 1 : -1;
        at[s] = Looks(side, 0.0, -5.0, true, side * 0.9f), wrong[s] = Looks(side, 0.0, -5.0, true, side * -0.9f);
    }
    Report("l6", "the right stick pushed to that side, the head straight on: the same; the other way: nothing", at[0] >= 0.0 && at[0] < 1.5 && at[1] >= 0.0 && at[1] < 1.5 && wrong[0] < 0.0 && wrong[1] < 0.0, "left %.2f s, right %.2f s; the wrong way %.0f %.0f", at[0],
           at[1], wrong[0], wrong[1]);
}
void InTurn() {
    Seat s;
    double head = 0.0, passed[2] = {-1.0, -1.0}, back[2] = {};
    for (int i = 0; i < 72; ++i)
        s.Step(0.0, 0.0, 0, 0.0f);
    for (int step = 0; step < 2; ++step) {
        const int side = step ? 1 : -1;
        const double from = s.t;
        while (s.t < from + 6.0 && passed[step] < 0.0) {
            head = std::clamp(head + side * 80.0 / 72.0, -65.0, 65.0);
            s.Step(head, -4.0, side, 0.0f);
            if (s.In(side))
                passed[step] = s.t - from;
        }
        for (int i = 0; i < 72; ++i)  // (a second till the level asks the next: the head stays where it is)
            s.Step(head, -4.0, 0, 0.0f);
        back[step] = s.Off(head, -4.0);
    }
    Report("l7", "left, then right, the head 65 degrees each way: both, and the camera back on the head after each", passed[0] > 0.0 && passed[0] < 2.5 && passed[1] > 0.0 && passed[1] < 3.5 && back[0] < 1.5 && back[1] < 1.5,
           "after %.2f and %.2f s; off the head a second later %.2f and %.2f degrees", passed[0], passed[1], back[0], back[1]);
}

std::string ReadText(const char* path) {
    std::string text;
    FILE* f = nullptr;
    if (fopen_s(&f, path, "rb") != 0 || !f)
        return text;
    char piece[4096];
    for (size_t n; (n = fread(piece, 1, sizeof(piece), f)) > 0;)
        text.append(piece, n);
    fclose(f);
    text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
    return text;
}
void Sources() {
    const std::string prompts = ReadText("src\\gripprompts.cpp"), seat = ReadText("src\\mountseat.cpp"), input = ReadText("src\\input.cpp"), skin = ReadText("src\\skin.cpp"), run = ReadText("src\\jetlookrun.h");
    if (prompts.empty() || seat.empty() || input.empty() || skin.empty() || run.empty()) {
        std::printf("l8   SKIP  the hooks (run it from the project's folder)\n");
        return;
    }
    const size_t hook = prompts.find("uintptr_t __fastcall TagHook("), noted = prompts.find("jetlookrun::NotePrompt(w2, w6 == kIconUse ? w4 : w3);", hook), out = prompts.find("return g_tag(self, edx,", hook);
    const size_t observe = seat.find("static jetseat::LookOut JetObserve("), led = seat.find("jetcalm::Led(j.calm, yaw, pitch);", observe), lead = seat.find("jetlookrun::Lead(aimYaw, aimPitch, headYaw, in.cameraYaw);", observe),
                 step = seat.find("jetsteer::Step(j.observer, in, aimYaw, aimPitch);", observe);
    const size_t none = std::string::npos;
    const bool tag = hook != none && noted != none && out != none && noted < out, aim = observe != none && led != none && lead != none && step != none && led < lead && lead < step;
    const bool stick = input.find("jetlook::g_stick.store(rightStick.x, std::memory_order_relaxed);") != none;
    const bool word = skin.find("jetlookrun::ReadWord(text);") != none && skin.find("jetlookrun::ReadWord(nullptr);") != none && run.find("TakeWord(text, \"jetlook\", jetlook::kOnByDefault)") != none;
    Report("l8", "the hooks: the prompt noted whatever signs are on, the lead between the calming and the steering, the stick, the word", tag && aim && stick && word, "%d %d %d %d", tag, aim, stick, word);
}

}  // namespace

int main() {
    Ids();
    Asked();
    Where();
    Before();
    Helped();
    ByStick();
    InTurn();
    Sources();
    std::printf("jetlooktest: %d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
