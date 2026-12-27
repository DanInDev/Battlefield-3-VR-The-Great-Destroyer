// A player's own settings in the vehicles' seats, without the game: the use button's E (src/seatuse.h, weapon.txt "seatuse") and a very slow mouse for vehicles
// (src/seatmouse.h, weapon.txt "seatmouse"), the latter through the jet's own steering (src/jetsteer.h, src/jetcalm.h) and the mounted guns' (tools/roofsim.h).
//   e1  E goes with the use button in a vehicle's seat where the key on foot is another one, down and up; never on foot, never with E itself, never with the word off
//   e2  ... and comes up with the button when he has left the seat meanwhile, or the word went off
//   m1  the setting read from the game's settings file: its own line only, never one cut off; the word and the file not read: nothing changed
//   m2  what the steering begins with: all of a count from a quarter of the measured setting on; under it never further than five times from the setting's own share, nor
//       from a count that turns as ever
//   m3  the jet's camera on a head that looks about, the setting a tenth to a fortieth of the measured one: on the head at each look's end; as it was: far off it
//   m4  a mounted gun in two hands, the same settings: within three degrees of the hands; as it was: hardly moved
//   m5  the same with a count that turns as ever though the setting is so low: still on the hands and the head
//   s1  the hooks in src (SKIP elsewhere)
// The exit code is the number of failed checks.

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <deque>
#include <string>
#include <vector>

#include "../src/gunhang.h"
#include "../src/jetcalm.h"
#include "../src/jetsteer.h"
#include "../src/mountgun.h"
#include "../src/seatbody.h"
#include "../src/seatmouse.h"
#include "../src/seatuse.h"
#include "../src/turrethands.h"
#include "../src/turretwords.h"
#include "roofsim.h"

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

void UseKey() {
    constexpr unsigned kF = 0x21;
    bool held = false;
    const bool goes = seatuse::WithE(held, true, kF, true) && held && seatuse::WithE(held, false, kF, true) && !held;
    const bool none = seatuse::WithE(held, true, 0, true) && seatuse::WithE(held, false, 0, true);  // (no key the mod can press on foot: the seat's E all the same)
    const bool foot = !seatuse::WithE(held, true, kF, false) && !seatuse::WithE(held, false, kF, false);
    const bool same = !seatuse::WithE(held, true, seatuse::kE, true) && !seatuse::WithE(held, false, seatuse::kE, true);
    seatuse::g_on.store(false);
    const bool off = !seatuse::WithE(held, true, kF, true) && !seatuse::WithE(held, false, kF, true);
    seatuse::g_on.store(seatuse::kOnByDefault);
    Report("e1", "E goes with the use button in a seat where the key on foot is another; else never; on without a line", goes && none && foot && same && off && seatuse::kOnByDefault, "%d %d %d %d %d", goes, none, foot, same, off);
    const bool left = seatuse::WithE(held, true, kF, true) && seatuse::WithE(held, false, kF, false) && !held;
    const bool again = seatuse::WithE(held, true, kF, true) && !seatuse::WithE(held, true, kF, false) && held && seatuse::WithE(held, false, kF, false);  // (pressed twice, a fight's guard's way: still let go of)
    seatuse::WithE(held, true, kF, true);
    seatuse::g_on.store(false);
    const bool word = seatuse::WithE(held, false, kF, true) && !held;
    seatuse::g_on.store(seatuse::kOnByDefault);
    Report("e2", "E never stays down: let go of out of the seat, after a second press, with the word gone off", left && again && word, "%d %d %d", left, again, word);
}

void VehicleKey() {
    constexpr unsigned kUp = 0xC8, kE = 0x12, kJ = 0x24;
    bool held = false;
    const auto tap = [&](unsigned use, unsigned vehicle, bool seat, bool alone) {
        const bool down = seatuse::WithVehicle(held, true, use, vehicle, seat, alone), was = held, up = seatuse::WithVehicle(held, false, use, vehicle, seat, alone);
        return down && was && up && !held ? 1 : !down && !was && !up && !held ? 0 : -1;
    };
    const int moved = tap(kUp, kE, false, false), other = tap(kE, kJ, false, false), none = tap(0, kE, false, false);
    Report("v1", "use on Up, the key for vehicles left on E: beside a pickup both go down and up; the other one moved, or use with no key: the same", moved == 1 && other == 1 && none == 1,
           "%d %d %d", moved, other, none);
    const int same = tap(kE, kE, false, false), without = tap(kUp, 0, false, false), seat = tap(kUp, kE, true, false), click = tap(kUp, kJ, false, true);
    seatuse::g_on.store(false);
    const int off = tap(kUp, kE, false, false);
    seatuse::g_on.store(seatuse::kOnByDefault);
    Report("v2", "nothing more on one key for both, with none for vehicles, in a seat (WithE's), for a click where reload has that key too, with seatuse 0",
           !same && !without && !seat && !click && !off, "%d %d %d %d %d", same, without, seat, click, off);
    seatuse::WithVehicle(held, true, kUp, kE, false, false);
    const bool inside = seatuse::WithVehicle(held, false, kUp, kE, true, false) && !held;
    seatuse::WithVehicle(held, true, kUp, kE, false, false);
    seatuse::g_on.store(false);
    const bool word = seatuse::WithVehicle(held, false, kE, kE, false, true) && !held;
    seatuse::g_on.store(seatuse::kOnByDefault);
    Report("v3", "it never stays down: let go of in the seat it opened, and with the word, the keys and the click changed meanwhile", inside && word, "%d %d", inside, word);
}

void File() {
    const auto read = [](const char* text) { return seatmouse::Setting(text, std::strlen(text)); };
    const float own = read("GstInput.MouseSensitivity 0.462209\r\nGstInput.MouseSensitivityVehicle 0.050000\r\nGstInput.Scheme0Sensitivity 1.0\r\n"), first = read("GstInput.MouseSensitivityVehicle 1.482558\n");
    const bool none = read("GstInput.MouseSensitivity 0.46\r\n") < 0.0f && read("GstInput.MouseSensitivityVehicle 0.0") < 0.0f && read("xGstInput.MouseSensitivityVehicle 0.1\r\n") < 0.0f && read("GstInput.MouseSensitivityVehicle x\r\n") < 0.0f &&
                      seatmouse::Setting(nullptr, 0) < 0.0f;
    const bool unknown = seatmouse::Start() == 1.0;
    seatmouse::g_setting.store(0.05f);
    const bool slow = seatmouse::Start() < 0.3;
    seatmouse::g_on.store(false);
    const bool off = seatmouse::Start() == 1.0;
    seatmouse::g_on.store(seatmouse::kOnByDefault), seatmouse::g_setting.store(-1.0f);
    Report("m1", "the setting from the game's file; not known, or the word off: nothing changed; on without a line", std::fabs(own - 0.05f) < 1e-6f && std::fabs(first - 1.482558f) < 1e-6f && none && unknown && slow && off && seatmouse::kOnByDefault, "%.4f, %.4f, %d %d %d %d",
           own, first, none, unknown, slow, off);
}
void Begins() {
    double below = 1.0, above = 1.0;
    bool same = true;
    for (double r = 0.25; r <= 20.0; r *= 1.02)
        same = same && seatmouse::Share(r * seatmouse::kMeasured) == 1.0;
    for (double r = 0.0425; r < 0.25; r *= 1.01) {
        const double begun = seatmouse::Share(r * seatmouse::kMeasured);
        below = std::min(below, r / begun), above = std::max(above, 1.0 / begun);
    }
    Report("m2", "what it begins with: all of a count from a quarter on; under it within five times of both guesses", same && below >= 0.2 && above <= 5.0 && seatmouse::Share(0.0) == seatmouse::kLeast, "%d; a count's own turn %.3f of it at least; a count as ever %.2f times it at most", same,
           below, above);
}

// The jet's camera on the deck, a count's turn `turns` of the measured one, the steering begun as the setting says: where it is off the head at the end of each of six looks, at worst.
double Jet(double turns, double setting) {
    seatmouse::g_setting.store(static_cast<float>(setting));
    struct Count {
        double at, n[2], done;
    };
    std::deque<Count> counts;
    jetsteer::Look look;
    jetsteer::Reset(look);
    jetcalm::Head calm;
    double angle[2] = {}, last[2] = {1e9, 1e9}, t = 0.0, head[2] = {}, worst = 0.0;
    const auto step = [&] {
        t += 1.0 / 72.0;
        for (Count& c : counts) {
            const double share = std::clamp((t - c.at - jetsteer::kShowDelay) / jetsteer::kShowSpread, 0.0, 1.0), d = share - c.done;
            c.done = share;
            angle[0] = std::clamp(angle[0] + d * c.n[0] * jetsteer::kYawStart * turns, -160.0, 160.0);
            angle[1] = std::clamp(angle[1] + d * c.n[1] * jetsteer::kPitchStart * turns, jetsteer::PitchLowAt(angle[0]), 75.0);
        }
        while (!counts.empty() && counts.front().done >= 1.0)
            counts.pop_front();
        jetseat::LookIn in;
        in.fresh = in.frameRead = in.seated = in.steer = in.allowed = true;
        in.builtAt = in.now = t, in.cameraKind = 1;
        in.rows = std::fabs(angle[0] - last[0]) + std::fabs(angle[1] - last[1]) > 1e-4 ? jetseat::Rows::kFresh : jetseat::Rows::kHeld;
        in.cameraYaw = static_cast<float>(angle[0]), in.cameraPitch = static_cast<float>(angle[1]);
        last[0] = angle[0], last[1] = angle[1];
        double yaw = 0.0, pitch = 0.0;
        jetcalm::HeadStep(calm, head[0], head[1], t);
        jetcalm::Led(calm, yaw, pitch);
        const jetsteer::Out o = jetsteer::Step(look, in, static_cast<float>(yaw), static_cast<float>(pitch));
        if (o.counts[0] || o.counts[1])
            counts.push_back({t, {static_cast<double>(o.counts[0]), static_cast<double>(o.counts[1])}, 0.0});
    };
    for (int i = 0; i < 72; ++i)
        step();
    constexpr double kLooks[][2] = {{-120, 0}, {120, 0}, {0, 40}, {0, -20}, {30, 10}, {0, 0}};
    for (const auto& to : kLooks) {
        for (int i = 0; i < 5 * 72; ++i) {
            const double dy = to[0] - head[0], dp = to[1] - head[1], d = std::hypot(dy, dp), most = 100.0 / 72.0;
            head[0] = d > most ? head[0] + dy * most / d : to[0], head[1] = d > most ? head[1] + dp * most / d : to[1];
            step();
        }
        double a[3], b[3];
        jetsteer::Direction(angle[0], angle[1], a), jetsteer::Direction(head[0], head[1], b);
        worst = std::max(worst, jetsteer::Between(a, b));
    }
    seatmouse::g_setting.store(-1.0f);
    return worst;
}

// A mounted gun in both hands swung 40 degrees each way and back: how far the gun is off the hands at the end of each swing, at worst.
float Gun(int mount, float turns, double setting) {
    seatmouse::g_setting.store(static_cast<float>(setting));
    constexpr float kD = 3.14159265f / 180.0f;
    roofsim::Play p;
    p.words.way = turrethold::Way{true, true, true};
    p.tank.share = roofgun::kMounts[mount].keeps ? 0.0f : 1.0f;
    p.AtGun(mount);
    p.tank.perCount[0] *= turns, p.tank.perCount[1] *= turns;
    p.TakeBoth();
    p.Frames(40);
    const float gun0 = p.GunYaw(), torso0 = p.torso;
    float worst = 0.0f;
    for (const float turn : {40.0f, 0.0f, -40.0f, 0.0f}) {
        const float from = p.torso;
        const int n = static_cast<int>(1.5f / p.dt), hold = static_cast<int>(3.0f / p.dt);
        for (int k = 0; k < n + hold; ++k) {
            const float u = std::clamp(static_cast<float>(k) / n, 0.0f, 1.0f);
            p.Swing(from + (torso0 + turn * kD - from) * u * u * (3.0f - 2.0f * u));
            p.Frame();
        }
        worst = std::fmax(worst, std::fabs(mountgun::WrapDegrees(p.GunYaw() - gun0) - turn));
    }
    seatmouse::g_setting.store(-1.0f);
    return worst;
}
constexpr double kShares[] = {0.1, 0.075, 0.05, 0.035, 0.025};
void Slow() {
    double was = 1e9, now[5] = {};
    bool on = true;
    for (int i = 0; i < 5; ++i) {
        was = std::min(was, Jet(kShares[i], -1.0)), now[i] = Jet(kShares[i], kShares[i] * seatmouse::kMeasured);
        on = on && now[i] < (kShares[i] > 0.03 ? 2.0 : 20.0);  // (a fortieth: 80 counts a picture turn it 60 degrees a second at most, and the long looks end before it is there)
    }
    Report("m3", "the jet's camera on the head, the setting a tenth to a fortieth", on && was > 60.0, "off the head at a look's end, at worst: %.2f, %.2f, %.2f, %.2f, %.2f degrees; as it was %.1f at best; the setting measured %.2f", now[0], now[1], now[2], now[3], now[4], was,
           Jet(1.0, seatmouse::kMeasured));
    float gunWas = 1e9f, gunNow = 0.0f;
    for (int mount = 0; mount < roofgun::kMountCount; ++mount)
        for (const double r : kShares)
            gunWas = std::fmin(gunWas, Gun(mount, static_cast<float>(r), -1.0)), gunNow = std::fmax(gunNow, Gun(mount, static_cast<float>(r), r * seatmouse::kMeasured));
    Report("m4", "a mounted gun in the hands, the same settings", gunNow < 3.0f && gunWas > 10.0f, "off the hands after a swing of 40 degrees: %.2f at worst; as it was %.1f at best", gunNow, gunWas);
    double jet = 0.0;
    float gun = 0.0f;
    for (const double r : kShares) {
        jet = std::max(jet, Jet(1.0, r * seatmouse::kMeasured));
        for (int mount = 0; mount < roofgun::kMountCount; ++mount)
            gun = std::fmax(gun, Gun(mount, 1.0f, r * seatmouse::kMeasured));
    }
    Report("m5", "... and should a count turn as ever at so low a setting: no harm", jet < 2.0 && gun < 3.0f, "the jet's camera %.2f off the head at worst, a gun %.2f off the hands", jet, gun);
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
    const std::string input = ReadText("src\\input.cpp"), keys = ReadText("src\\keybind.cpp"), skin = ReadText("src\\skin.cpp"), jet = ReadText("src\\jetsteer.h"), roof = ReadText("src\\roofgun.h");
    if (input.empty() || keys.empty() || skin.empty() || jet.empty() || roof.empty()) {
        std::printf("s1   SKIP  the hooks (run it from the project's folder)\n");
        return;
    }
    const auto has = [](const std::string& where, const char* what) { return where.find(what) != std::string::npos; };
    const size_t press = input.find("void Press(const Mapping& m, bool down) {"), e = input.find("seatuse::WithE(s_seatE, down, KeyNow(kScanE).dik, mountseat::InVehicle() || crewrun::Drone())", press), end = input.find("\n}\n", press);
    const bool use = press != std::string::npos && e != std::string::npos && e < end && has(input, "SendKey(kLogQteE, down)") && has(input.substr(press, end - press), "seatuse::WithVehicle(s_vehicle, down, use, vehicle, mountseat::InVehicle() || crewrun::Drone(), shared && !g_useByButton)") &&
                     has(input.substr(press, end - press), "SendKey(kLogVehicle, true);") && has(input, "    sent.down = false;\n    if (ModHoldsKey(sent.as.dik))\n        return;\n    sent.down = true;\n    SendKey(kLogVehicle, false);") && has(input, "case kLogVehicle: return keybind::kChangeVehicle;");
    const bool file = has(keys, "seatinputs::ReadProfile(text.data(), read ? text.size() : 0);"), word = has(skin, "seatinputs::ReadWords(text);") && has(skin, "seatinputs::ReadWords(nullptr);");
    const bool start = has(jet, "const double begun = seatmouse::Start(), start[2] = {kYawStart * begun, kPitchStart * begun};") && has(roof, "s.rows[i].perCount = kPerCount[i] * static_cast<float>(seatmouse::Start());") &&
                       has(roof, "s.rows[1].perCount = (word ? kPerCount[1] : kPitchBefore) * static_cast<float>(seatmouse::Start());");
    Report("s1", "the hooks: the use button's press, the settings file's read, the words, where the steering begins", use && file && word && start, "%d %d %d %d", use, file, word, start);
}

}  // namespace

int main() {
    UseKey();
    VehicleKey();
    File();
    Begins();
    Slow();
    Sources();
    std::printf("seatinputstest: %d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
