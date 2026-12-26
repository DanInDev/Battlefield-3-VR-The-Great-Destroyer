// The mounted guns, the tank and the jet felt in the hands (src/gunrumble.h), without the game or a headset:
//   r1  every weapon of the tank missions' two tanks and of the jet told by its own numbers, laid in memory as the game's files have them (a magazine's
//       rounds and how many magazines are two numbers: the cannon's 1 and 1000), and whose seat it's felt in
//   r2  10 s of the .50 at 550 a minute, the game counting in thirtieths of a second, at 30, 72 and 144 pictures a second: 91 or 92 beats, none run into
//       the next, each of them within a fifth of a second of its shot; the tank's machine gun at 750 the same, 125 or 126
//   r3  one hand, both, the hand changing in the middle: each beat in the hands that hold it alone, none lost
//   r4  the .50 through its overheat by its own heat: every shot counted, one light tap for the pull after it, none for a pull that fires
//   r5  the tank's cannon: one shot a round, about 0.3 s in both hands, falling away; the jet's cannon: a hit, a hum with no hole, stopped as it stops;
//       a missile's push; the pictures up to 0.7 ms early or late
//   r6  a seat left, a load, a death: everything stopped that instant, nothing after
//   r7  the taps on a handle: taken stronger than left, told twice felt once, never over a shot's beat
//   r8  the weapons found in a made-up vehicle's memory: each once, never a firing state that no weapon holds, nothing in a torn or foreign one
//   r9  the shots reckoned from the trigger: 550 a minute, the overheat, the cannon's reload
//   r10 weapon.txt's words
//   r11 the wiring's lines in the sources
//   r12 a player's own longest pulse ("buzzleast 80", 200): beats, pushes and taps longer, no two beats run into one
//   r13 the hands: told that none holds it, none feels it; nothing told, the squeezed ones or both; a grip's squeeze and its opening
//   r14 one of a tank's two guns not found: named, and reckoned from the trigger only while it's the one in use, whatever was thought at first
//   r15 a gun with neither magazine nor heat, by its timer
// Usage: gunrumbletest   (r11 from the project folder)
#include "../src/gunrumble.h"

#include <cstdarg>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

using namespace gunrumble;

namespace {

int g_passed = 0, g_failed = 0;
void Report(const char* id, bool ok, const char* form, ...) {
    char text[600];
    va_list args;
    va_start(args, form);
    std::vsnprintf(text, sizeof(text), form, args);
    va_end(args);
    std::printf("%s %-4s %s\n", ok ? "ok  " : "FAIL", id, text);
    ++(ok ? g_passed : g_failed);
}

const Data kM2{550.0f, 3.6f, -1, 0.075f, 0.5f, 1.2f}, kCoax{750.0f, 3.6f, -1, 0.06f, 0.5f, 1.2f}, kShell{120.0f, 3.0f, 1, 0.0f, 0.2f, 3.0f},
    kVulcan{3000.0f, 3.0f, -1, 0.018f, 0.3f, 0.0f}, kSeeker{30.0f, 3.0f, 1, 0.0f, 0.2f, 3.0f};

// The game's own gun: its rate, its heat, in ticks of a thirtieth of a second.
struct GameGun {
    Data d;
    Reading r;
    double tick = 0.0, next = 0.0, coolFrom = 0.0;
    int fired = 0;
    bool heats = true;
    std::vector<double> at;
    explicit GameGun(const Data& data) : d(data) { r.loaded = data.magazine; }
    void To(double now, bool trigger) {
        for (; tick <= now; tick += 1.0 / 30.0) {
            r.left = std::max(r.left - 1.0f / 30.0f, 0.0f);
            r.held = trigger;
            if (tick >= coolFrom)
                r.heat = std::max(r.heat - d.cooling / 30.0f, 0.0f);
            if (r.over && r.heat <= 0.0f)
                r.over = false;
            if (!trigger)
                next = std::max(next, tick);
            while (trigger && !r.over && r.loaded != 0 && next <= tick + 1e-9) {
                next += 60.0 / d.rate;
                ++fired, at.push_back(tick);
                r.left = static_cast<float>(60.0 / d.rate);
                if (r.loaded > 0)
                    --r.loaded;
                if (heats && d.heat > 0.0f && (r.heat += d.heat) >= 1.0f)
                    r.heat = 1.0f, r.over = true, coolFrom = tick + d.penalty;
            }
        }
    }
};

struct Sent {
    double at;
    float amplitude, seconds;
    bool shot;
};
struct Heard {
    std::vector<Sent> hand[2];
    std::vector<double> stop[2];
    int beats = 0;
    void Take(const Out& o, double now) {
        for (int i = 0; i < 2; ++i) {
            if (o.what[i] == Out::kPulse)
                hand[i].push_back({now, o.amplitude[i], o.seconds[i], o.shot[i]});
            if (o.what[i] == Out::kStop)
                stop[i].push_back(now);
        }
        beats += o.beats;
    }
    // The shortest silence between two pulses in a hand.
    double Silence(int i) const {
        double least = 1e9;
        for (size_t k = 1; k < hand[i].size(); ++k)
            least = std::min(least, hand[i][k].at - hand[i][k - 1].at - hand[i][k - 1].seconds);
        return least;
    }
};

// r2 and r3: a burst with heat left out of the gun's stopping (a gun that doesn't overheat within it), counted by the loaded rounds as a magazine's would.
Heard Burst(const Data& numbers, double fps, double seconds, int (*holds)(double), int& fired, double& latest, float least = 0.0f) {
    Data d = numbers;
    d.heat = 0.0f, d.magazine = 1000;
    GameGun gun(d);
    Mixer mixer;
    Counter counter;
    Heard heard;
    latest = 0.0;
    const Gun what = TellGun(numbers);
    size_t felt = 0;
    for (int f = 0; f < static_cast<int>((seconds + 1.0) * fps); ++f) {
        const double now = f / fps + 0.0021;
        gun.To(now, now < seconds);
        In in;
        in.now = now, in.alive = true, in.gun = what, in.least = least;
        in.shots = Shots(counter, d, gun.r, now);
        if (f == 0)
            in.shots = gun.fired;
        const int h = holds(now);
        in.hold[0] = h & 1, in.hold[1] = (h & 2) != 0;
        const Out o = mixer.Step(in);
        heard.Take(o, now);
        if (o.beats && felt < gun.at.size())
            latest = std::max(latest, now - gun.at[felt++]);
    }
    fired = gun.fired;
    return heard;
}

struct Memory {
    std::map<uint32_t, uint8_t> byte;
    template <class T>
    void Put(uint32_t at, T v) {
        const auto* b = reinterpret_cast<const uint8_t*>(&v);
        for (size_t i = 0; i < sizeof(T); ++i)
            byte[at + static_cast<uint32_t>(i)] = b[i];
    }
    void Room(uint32_t at, uint32_t n) {
        for (uint32_t i = 0; i < n; ++i)
            byte.emplace(at + i, uint8_t{0});
    }
    bool operator()(uint32_t at, void* out, size_t n) const {
        auto* b = static_cast<uint8_t*>(out);
        for (size_t i = 0; i < n; ++i) {
            const auto it = byte.find(at + static_cast<uint32_t>(i));
            if (it == byte.end())
                return false;
            b[i] = it->second;
        }
        return true;
    }
};
const Image kImage{0x400000, 0x2800000, 0x021AD810, 0x021C2A68};
void PutFiring(Memory& m, uint32_t firing, uint32_t data, const Data& d, int magazines) {
    const uint32_t function = data + 0x1000;
    m.Room(firing, 0x120), m.Room(data, 0x80), m.Room(function, 0x1A0);
    m.Put(firing, kImage.firing), m.Put(firing + kFiringData, data), m.Put(firing + kLoaded, d.magazine), m.Put(data + kPrimary, function);
    m.Put(function, kImage.function), m.Put(function + kRate, d.rate), m.Put(function + kReload, d.reload), m.Put(function + 0x158, d.magazine), m.Put(function + 0x15C, magazines);
    m.Put(function + kOverHeat, d.heat), m.Put(function + kOverHeat + 4, d.cooling), m.Put(function + kOverHeat + 8, d.penalty);
}

std::string Text(const char* name) {
    std::ifstream f(std::string("src\\") + name, std::ios::binary);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}

}  // namespace

int main() {
    {
        struct {
            const char* name;
            Data d;
            Gun gun;
            Seat seat;
            int magazines = -1;
        } const all[] = {{"the tank's and the Humvee's M2", kM2, Gun::kFifty, Seat::kGunner},
                         {"the tank's machine gun", kCoax, Gun::kTankGun, Seat::kTank},
                         {"the rail tank's machine gun", {750.0f, 1.5f, 10, 0.06f, 0.5f, 1.2f}, Gun::kTankGun, Seat::kTank},
                         {"the tank's cannon", kShell, Gun::kCannon, Seat::kTank, 1000},
                         {"the tank's smoke", {100.0f, 20.0f, 1, 0.0f, 0.2f, 3.0f}, Gun::kNone, Seat::kNone},
                         {"the jet's cannon", kVulcan, Gun::kJetCannon, Seat::kJetBack, 1},
                         {"the heat seeker", kSeeker, Gun::kMissile, Seat::kJetBack},
                         {"the HARM", {60.0f, 5.0f, 1, 0.0f, 0.2f, 3.0f}, Gun::kMissile, Seat::kJetPod},
                         {"the JDAM", {10.0f, 2.5f, 1, 0.0f, 0.2f, 3.0f}, Gun::kMissile, Seat::kJetPod},
                         {"the flares", {240.0f, 3.0f, 1, 0.0f, 0.2f, 3.0f}, Gun::kNone, Seat::kNone},
                         {"the trigger gun", {750.0f, 1.0f, 1, 0.0f, 0.2f, 3.0f}, Gun::kNone, Seat::kNone},
                         {"the called gun run", {10.0f, 9.0f, 1, 0.0f, 0.2f, 3.0f}, Gun::kNone, Seat::kNone},
                         {"the weapon check", {100.0f, 20.0f, 1, 0.0f, 0.2f, 3.0f}, Gun::kNone, Seat::kNone},
                         {"the grenade gun", {200.0f, 3.0f, 9, 0.0f, 0.2f, 3.0f}, Gun::kMounted, Seat::kGunner},
                         {"torn numbers", {std::nanf(""), 3.0f, 1, 0.0f, 0.2f, 3.0f}, Gun::kNone, Seat::kNone}};
        int wrong = 0;
        std::string first;
        for (const auto& w : all) {
            Memory m;
            PutFiring(m, 0x14000000, 0x18000000, w.d, w.magazines);
            Weapon read;
            const bool took = TakeFiring(m, kImage, 0x14000000, read);
            bool ok = TellGun(w.d) == w.gun && (took ? read.gun == w.gun && read.numbers.magazine == w.d.magazine : !Sound(w.d));
            for (const Seat s : {Seat::kGunner, Seat::kTank, Seat::kJetBack, Seat::kJetPod})
                ok = ok && Fits(s, w.gun) == (s == w.seat || (s == Seat::kJetPod && w.gun == Gun::kMissile) || (s == Seat::kJetBack && w.gun == Gun::kMissile));
            if (!ok && !wrong++)
                first = w.name;
        }
        Report("r1", !wrong, "%d of %d weapons told wrong%s%s", wrong, static_cast<int>(std::size(all)), wrong ? ", the first: " : "", first.c_str());
    }
    for (const double fps : {30.0, 72.0, 144.0}) {
        struct {
            const char* name;
            Data d;
            int least, most;
        } const guns[] = {{".50", kM2, 91, 92}, {"tank's gun", kCoax, 125, 126}};
        for (const auto& g : guns) {
            int fired = 0;
            double latest = 0.0;
            const Heard h = Burst(g.d, fps, 10.0, [](double) { return 3; }, fired, latest);
            const double quiet = std::min(h.Silence(0), h.Silence(1));
            Report("r2", h.beats >= g.least && h.beats <= g.most && h.beats == fired && h.hand[0].size() == static_cast<size_t>(h.beats) && h.hand[1].size() == static_cast<size_t>(h.beats) &&
                             quiet >= 0.010 && latest < 0.2,
                   "the %s, 10 s at %.0f pictures a second: %d shots, %d beats; the shortest pause between two %.0f ms, the latest %.0f ms after its shot", g.name, fps, fired, h.beats,
                   quiet * 1000.0, latest * 1000.0);
        }
    }
    {
        int fired = 0;
        double latest = 0.0;
        const Heard one = Burst(kM2, 72.0, 10.0, [](double) { return 2; }, fired, latest);
        Report("r3", one.hand[0].empty() && static_cast<int>(one.hand[1].size()) == fired, "the right hand alone: %d there, %d in the left, %d shots", static_cast<int>(one.hand[1].size()),
               static_cast<int>(one.hand[0].size()), fired);
        const Heard changed = Burst(kM2, 72.0, 10.0, [](double t) { return t < 5.0 ? 1 : 2; }, fired, latest);
        bool clean = true;
        for (const Sent& s : changed.hand[0])
            clean = clean && s.at < 5.0;
        for (const Sent& s : changed.hand[1])
            clean = clean && s.at >= 5.0;
        Report("r3", clean && static_cast<int>(changed.hand[0].size() + changed.hand[1].size()) == fired && changed.hand[0].size() > 40 && changed.hand[1].size() > 40,
               "from the left to the right at 5 s: %d and %d, %d shots", static_cast<int>(changed.hand[0].size()), static_cast<int>(changed.hand[1].size()), fired);
        const Heard joined = Burst(kM2, 72.0, 10.0, [](double t) { return t < 5.0 ? 1 : 3; }, fired, latest);
        Report("r3", static_cast<int>(joined.hand[0].size()) == fired && joined.hand[1].size() > 40 && joined.hand[1].size() < 50, "the right joins the left at 5 s: %d and %d, %d shots",
               static_cast<int>(joined.hand[0].size()), static_cast<int>(joined.hand[1].size()), fired);
    }
    for (const double fps : {30.0, 72.0, 144.0}) {
        for (const Data& d : {kM2, kCoax}) {
            GameGun gun(d);
            Counter counter;
            Mixer mixer;
            Dry dry;
            Heard heard;
            int counted = 0, taps = 0, tapsFirst = 0;
            // Held 6 s through the overheat (the .50's comes after 4.9, measured), let go, pulled at 6.7 s while it's too hot, let go; at 10.5 s, cold, a short burst.
            const auto trigger = [](double t) { return (t > 0.5 && t < 6.5) || (t > 6.7 && t < 7.0) || (t > 10.5 && t < 11.1); };
            for (int f = 0; f < static_cast<int>(12.5 * fps); ++f) {
                const double now = f / fps + 0.0013;
                gun.To(now, trigger(now));
                In in;
                in.now = now, in.alive = true, in.hold[0] = in.hold[1] = true, in.gun = TellGun(d);
                in.shots = Shots(counter, d, gun.r, now);
                in.dry = dry.Step(trigger(now), gun.r.held, CantFire(d, gun.r), gun.r.over, in.shots > 0, now);
                counted += in.shots, taps += in.dry, tapsFirst += in.dry && now < 6.6;
                heard.Take(mixer.Step(in), now);
            }
            Report("r4", counted == gun.fired && heard.beats == gun.fired && gun.fired > 20 && taps == 2 && tapsFirst == 1,
                   "%s at %.0f pictures a second, by its heat through the overheat: %d shots, %d counted, %d beats; %d light taps (one as it stopped, one for the pull while hot)",
                   GunName(TellGun(d)), fps, gun.fired, counted, heard.beats, taps);
        }
    }
    // A round, then four pulls while the cannon loads, which the game gives to no gun (its own "held" 0): a light tap each, no beat. The machine gun fired meanwhile: none.
    for (const double fps : {30.0, 72.0, 144.0}) {
        int taps[2] = {}, beats[2] = {};
        for (int other = 0; other < 2; ++other) {
            GameGun shell(kShell), coax(kCoax);
            Counter c1, c2;
            Mixer mixer;
            Dry d1, d2;
            bool taken = false;
            Heard heard;
            const auto trigger = [](double t) { return (t > 0.5 && t < 0.7) || (t > 1.0 && t < 3.0 && std::fmod(t - 1.0, 0.5) < 0.25); };
            for (int f = 0; f < static_cast<int>(3.2 * fps); ++f) {
                const double now = f / fps + 0.0011;
                const bool pull = trigger(now), fires = other && now > 0.9;
                shell.To(now, pull && !fires);
                Reading s = shell.r;
                s.held = s.held && shell.r.loaded != 0;
                if (fires)
                    coax.To(now, pull);
                In in;
                in.now = now, in.alive = true, in.hold[0] = in.hold[1] = true, in.gun = Gun::kCannon;
                in.shots = Shots(c1, kShell, s, now);
                const bool loads = Loads(taken, pull, kShell, s);  // (each gun asked at every look, as the mod does)
                in.dry = d1.Step(pull, s.held || loads, CantFire(kShell, s), s.over, in.shots > 0, now);
                const int more = Shots(c2, kCoax, coax.r, now);
                const bool empty = Loads(taken, pull, kCoax, coax.r);
                in.dry = d2.Step(pull, coax.r.held || empty, CantFire(kCoax, coax.r), coax.r.over, more > 0, now) || in.dry;
                taps[other] += in.dry;
                heard.Take(mixer.Step(in), now);
            }
            beats[other] = heard.beats;
        }
        Report("r9", taps[0] == 4 && beats[0] == 1 && taps[1] == 0 && beats[1] == 1, "at %.0f pictures a second, four pulls while the cannon loads: %d light taps, %d beat for its one round; the machine gun fired meanwhile: %d taps", fps,
               taps[0], beats[0], taps[1]);
    }
    // The game's older state as the reload ends (loaded 1, 0, 1 within 30 ms) and just after a round: no thump without one.
    {
        Counter c;
        int n = 0;
        double now = 1.0;
        const auto look = [&](int loaded, float left) {
            Reading r;
            r.loaded = loaded, r.left = left;
            n += Shots(c, kShell, r, now);
            now += 0.014;
        };
        look(1, 0.0f), look(0, 0.467f), look(1, 0.0f), look(0, 0.453f);
        const int first = n;
        now += 0.9;
        look(0, 0.0f);
        now += 0.9;
        look(0, 0.0f), look(1, 0.0f), look(0, 0.0f), look(1, 0.0f);
        const int after = n;
        look(0, 0.467f);
        Report("r9", first == 1 && after == 1 && n == 2, "an older state seen for one look, after the round and as the reload ends: %d, %d, then the next round %d", first, after, n);
    }
    {
        const auto run = [](const Data& d, double held, double fps, Counter& counter, GameGun& gun, double seconds) {
            Mixer mixer;
            Heard heard;
            for (int f = 0; f < static_cast<int>(seconds * fps); ++f) {
                const double now = f / fps + 0.0007 * std::sin(f * 2.3);
                gun.To(now, now > 0.5 && now < 0.5 + held);
                In in;
                in.now = now, in.alive = true, in.hold[0] = in.hold[1] = true, in.gun = TellGun(d);
                in.shots = Shots(counter, d, gun.r, now);
                heard.Take(mixer.Step(in), now);
            }
            return heard;
        };
        const auto whole = [](const std::vector<Sent>& v, double& hole) {
            hole = -1.0;
            for (size_t k = 1; k < v.size(); ++k)
                hole = std::max(hole, v[k].at - v[k - 1].at - v[k - 1].seconds);
            return v.empty() ? 0.0 : v.back().at + v.back().seconds - v.front().at;
        };
        for (const double fps : {30.0, 72.0, 144.0}) {
            Counter c1, c2, c3;
            GameGun shell(kShell), vulcan(kVulcan), seeker(kSeeker);
            double hole = 0.0;
            const Heard s = run(kShell, 0.2, fps, c1, shell, 3.0);
            const double long1 = whole(s.hand[0], hole);
            bool falls = s.hand[0].size() == 3 && s.hand[1].size() == 3;
            for (size_t k = 1; falls && k < 3; ++k)
                falls = s.hand[0][k].amplitude < s.hand[0][k - 1].amplitude;
            Report("r5", shell.fired == 1 && s.beats == 1 && falls && s.hand[0][0].amplitude == 1.0f && long1 >= 0.25 && long1 <= 0.36 && hole <= 0.0,
                   "the cannon at %.0f pictures a second: %d round, %d beat of %.0f ms in %d falling steps in both hands, no hole", fps, shell.fired, s.beats, long1 * 1000.0,
                   static_cast<int>(s.hand[0].size()));
            const Heard v = run(kVulcan, 1.0, fps, c2, vulcan, 3.0);
            const double long2 = whole(v.hand[1], hole);
            const double end = v.stop[1].empty() ? -1.0 : v.stop[1].back() - v.hand[1].front().at;
            Report("r5", v.beats == 1 && v.hand[1].size() > 5 && v.hand[1][0].amplitude > v.hand[1][1].amplitude && hole <= 0.0 && end > 0.95 && end < 1.25 && long2 > 0.9,
                   "the jet's cannon at %.0f, a second of it (%d rounds): a hit, then a hum in %d pieces with no hole, stopped %.2f s after its start", fps, vulcan.fired,
                   static_cast<int>(v.hand[1].size()) - 1, end);
            const Heard m = run(kSeeker, 0.2, fps, c3, seeker, 3.0);
            const double long3 = whole(m.hand[0], hole);
            Report("r5", m.beats == 1 && long3 >= 0.18 && long3 <= 0.25 && hole <= 0.0, "a missile at %.0f: a push of %.0f ms", fps, long3 * 1000.0);
        }
    }
    {
        Mixer mixer;
        In in;
        in.now = 1.0, in.alive = true, in.hold[0] = in.hold[1] = true, in.gun = Gun::kCannon, in.shots = 1;
        const Out began = mixer.Step(in);
        In gone;
        gone.now = 1.05;
        const Out ended = mixer.Step(gone);
        int after = 0;
        for (int f = 0; f < 100; ++f) {
            in.now = 1.06 + f / 72.0, in.shots = 0;
            const Out o = mixer.Step(in);
            after += o.what[0] != Out::kNothing || o.what[1] != Out::kNothing;
        }
        Report("r6", began.beats == 1 && ended.what[0] == Out::kStop && ended.what[1] == Out::kStop && after == 0, "50 ms into the cannon's shot the seat's gone: stopped in both hands, %d pulses after", after);
        // Let go in the middle of the hum: that hand alone stops.
        Mixer jet;
        bool stopped = false, right = true;
        for (int f = 0; f < 72; ++f) {
            In j;
            j.now = 2.0 + f / 72.0, j.alive = true, j.hold[0] = f < 36, j.hold[1] = true, j.gun = Gun::kJetCannon, j.shots = 1;
            const Out o = jet.Step(j);
            stopped = stopped || (f >= 36 && o.what[0] == Out::kStop);
            right = right && o.what[1] != Out::kStop && !(f > 36 + 9 && o.what[0] == Out::kPulse);
        }
        Report("r6", stopped && right, "a hand let go in the middle of the hum: that one stopped, the other goes on");
    }
    {
        Mixer mixer;
        Heard heard;
        for (int f = 0; f < 144; ++f) {
            In in;
            in.now = 3.0 + f / 72.0, in.alive = true, in.hold[1] = true, in.gun = Gun::kFifty;
            in.shots = f >= 72 && f < 108 && f % 8 == 0;
            if (f == 2 || f == 5)
                mixer.Took(1, in.now);
            if (f == 40)
                mixer.Left(1, in.now);
            if (f == 73)
                mixer.Took(0, in.now);  // the other hand comes while it fires
            if (f == 82)
                mixer.Left(1, in.now);
            heard.Take(mixer.Step(in), in.now);
        }
        int taps = 0;
        for (const Sent& s : heard.hand[1])
            taps += !s.shot;
        Report("r7", heard.hand[1].size() >= 2 && heard.hand[1][0].amplitude > heard.hand[1][1].amplitude && taps == 3 && heard.hand[0].size() == 1 && heard.Silence(1) >= 0.0 && heard.beats == 5,
               "taken (told twice), left, and a hand coming off while it fires: %d taps in the right hand, %d in the left, %d beats of 5, nothing over another (%.0f ms at the least)", taps,
               static_cast<int>(heard.hand[0].size()), heard.beats, heard.Silence(1) * 1000.0);
    }
    {
        Memory m;
        const uint32_t vehicle = 0x10000000, part = 0x11000000, other = 0x12000000, plain = 0x13000000;
        m.Room(vehicle, 0x800), m.Room(part, 0x300), m.Room(other, 0x180), m.Room(plain, 0x300);
        m.Put(vehicle, 0x02147000u), m.Put(vehicle + 0x320, part), m.Put(vehicle + 0x324, other), m.Put(vehicle + 0x328, plain), m.Put(vehicle + 0x400, part);
        m.Put(part, 0x02147838u), m.Put(part + 0xB0, 0x0214C9F0u), m.Put(part + 0xB4, 0x14000000u);
        m.Put(other, 0x02147838u), m.Put(other + 0x90, 0x0214C9F0u), m.Put(other + 0x94, 0x15000000u);
        m.Put(plain, 0x02140000u), m.Put(plain + 0x28, 0x16000000u);          // (the second firing state of the Humvee's M2: held by no weapon, a tick behind)
        m.Put(plain + 0x40, 0x0214C9F0u), m.Put(plain + 0x44, 0x17000000u);  // (a foreign thing beside a class)
        PutFiring(m, 0x14000000, 0x18000000, kM2, -1), PutFiring(m, 0x15000000, 0x18010000, kShell, 1000), PutFiring(m, 0x16000000, 0x18020000, kM2, -1);
        m.Room(0x17000000, 0x120), m.Put(0x17000000, 0x02100000u);
        Weapon w[8];
        const int n = Find(m, kImage, vehicle, w, 8);
        Reading r;
        const bool state = n > 0 && ReadState(m, w[0].firing, w[0].data, r) && r.loaded == -1 && !r.over;
        Memory torn = m;
        torn.Put(0x14000000 + kFiringData, 0x18010000u);
        Reading r2;
        const bool refused = n > 0 && !ReadState(torn, w[0].firing, w[0].data, r2);
        Memory hot = m;
        hot.Put(0x14000000 + kHeat, std::nanf(""));
        const bool nan = n > 0 && !ReadState(hot, w[0].firing, w[0].data, r2);
        Report("r8", n == 2 && w[0].gun == Gun::kFifty && w[1].gun == Gun::kCannon && state && refused && nan, "%d weapons of 2 (%s, %s), the one held by no weapon left out; another's data %s, a torn heat %s", n,
               GunName(w[0].gun), GunName(w[1].gun), refused ? "refused" : "TAKEN", nan ? "refused" : "TAKEN");
        const Memory nothing;
        Report("r8", Find(nothing, kImage, 0x10000000, w, 8) == 0 && Find(m, kImage, 0x19000000, w, 8) == 0, "no vehicle there: none, no harm");
    }
    for (const double fps : {30.0, 72.0, 144.0}) {
        Reckoned a, b, c;
        Data cool = kM2;
        cool.heat = 0.0f;
        int plain = 0, hot = 0, shells = 0;
        bool cant = false, over = false;
        for (int f = 0; f < static_cast<int>(10.0 * fps); ++f) {
            const double now = 5.0 + f / fps;
            plain += Reckon(a, cool, true, now, cant);
            hot += Reckon(b, kM2, true, now, cant);
            over = over || cant;
            shells += Reckon(c, kShell, f % static_cast<int>(fps / 2) < 5, now, cant);
        }
        Report("r9", plain >= 91 && plain <= 92 && over && hot > 20 && hot < 80 && shells == 3, "from the trigger alone at %.0f, 10 s: %d shots with no heat, %d through the overheats, %d shells of 3", fps, plain,
               hot, shells);
    }
    {
        const Words none = ReadAll(""), nul = ReadAll(nullptr), off = ReadAll("mountgun 1\r\ngunrumble 0\r\n"), strong = ReadAll("gunrumble 1 1.5 170\ngunrumblelog 1\ngunrumblefrom 1"),
                    mad = ReadAll("gunrumble 1 9 -4"), alone = ReadAll("gunrumble"), notMine = ReadAll("xgunrumble 0\ngunrumbles 0\ngunrumblelog 0");
        Words w;
        Report("r10", none == Words{} && nul == none && none.on && none.strength == 1.0f && !off.on && strong.strength == 1.5f && strong.hertz == 170.0f && strong.log && strong.trigger && mad.strength == 2.0f &&
                          mad.hertz == 0.0f && alone.on && notMine.on && !notMine.log && !ReadWord("rumble 0", w) && ReadWord("gunrumblelog 1", w),
               "on with no line, off by 0, the strength 0 to 2, no other word taken for one");
    }
    {
        const std::string input = Text("input.cpp"), skin = Text("skin.cpp"), mount = Text("mountseat.cpp"), roof = Text("roofrun.cpp"), tank = Text("tankrun.cpp"), buzz = Text("buzzplan.h"), run = Text("gunrumblerun.cpp");
        if (input.empty() || skin.empty()) {
            std::printf("skip r11  src not found (run from the project folder)\n");
        } else {
            struct {
                const std::string* in;
                const char* line;
            } const want[] = {{&input, "return xrStopHapticFeedback(g_session, &info);"},
                              {&input, "return BuzzOut(buzzplan::kBeat, side, amplitude, seconds, hertz, scale);"},
                              {&skin, "gunrumblerun::Read(\"\");"},
                              {&skin, "gunrumblerun::Read(text);"},
                              {&skin, "gunrumblerun::Own(line)"},
                              {&mount, "gunrumblerun::Frame(read, s.controllable, g_seat.seen >= 0);"},
                              {&mount, "gunrumble::Holds(r.holds.hold[0].on, r.holds.hold[1].on);"},
                              {&roof, "gunrumble::Holds("},
                              {&roof, "o.took[i] ? gunrumble::Took(i) : o.letGo[i] ? gunrumble::Left(i) : void();"},
                              {&tank, "gunrumblerun::Changed();"},
                              {&run, "in.least = std::max(buzzrun::Least(0), buzzrun::Least(1));"},
                              {&run, "if (log && g_second.shots)\r\n        SaySecond(now);"},
                              {&run, "const bool its = MissingInUse(r.changed, r.had, r.missing, fire, anyHeld, now - r.pressedAt);"},
                              {&run, "HandsOn(told, g_holds.load(), grip, hold);"},
                              {&buzz, "if (kind == kBeat) {"}};
            int missing = 0;
            std::string first;
            for (const auto& w : want)
                if (w.in->find(w.line) == std::string::npos && !missing++)
                    first = w.line;
            Report("r11", !missing, "%d of %d lines of the wiring missing%s%s", missing, static_cast<int>(std::size(want)), missing ? ": " : "", first.c_str());
        }
    }
    for (const double fps : {30.0, 72.0, 144.0}) {
        for (const Data& d : {kM2, kCoax}) {
            int fired = 0;
            double latest = 0.0;
            const Heard h = Burst(d, fps, 10.0, [](double) { return 3; }, fired, latest, 0.080f);
            const float length = h.hand[0].empty() ? 0.0f : h.hand[0][0].seconds;
            Report("r12", h.beats == fired && length > ShapeOf(TellGun(d)).seconds[0] && h.Silence(0) >= 0.010 && latest < 0.2,
                   "at least 80 ms asked for, %s at %.0f pictures a second: %d beats of %d, %.0f ms each, the shortest pause %.0f ms, the latest %.0f ms after its shot", GunName(TellGun(d)), fps,
                   h.beats, fired, length * 1000.0f, h.Silence(0) * 1000.0, latest * 1000.0);
        }
    }
    {
        const auto last = [](float least, bool tap, Gun gun) {
            Mixer mixer;
            float seconds = 0.0f;
            for (int f = 0; f < 72; ++f) {
                In in;
                in.now = 1.0 + f / 72.0, in.alive = in.hold[0] = true, in.least = least, in.gun = gun, in.shots = f == 0 && !tap;
                if (f == 0 && tap)
                    mixer.Took(0, in.now);
                const Out o = mixer.Step(in);
                if (o.what[0] == Out::kPulse)
                    seconds = o.seconds[0];
            }
            return seconds;
        };
        const float push = last(0.2f, false, Gun::kMissile), thump = last(0.2f, false, Gun::kCannon), tap = last(0.08f, true, Gun::kNone), asked = last(0.0f, true, Gun::kNone);
        Report("r12", push == 0.2f && thump == 0.2f && tap == 0.08f && asked == kTook.seconds, "at least 200 ms: a missile's and the cannon's last step %.0f and %.0f ms; at least 80: a tap %.0f ms (%.0f without the word)",
               push * 1000.0f, thump * 1000.0f, tap * 1000.0f, asked * 1000.0f);
    }
    {
        int wrong = 0;
        const auto check = [&](bool told, int held, bool left, bool right, int want) {
            const bool grip[2] = {left, right};
            bool hold[2] = {};
            HandsOn(told, held, grip, hold);
            wrong += (hold[0] ? 1 : 0) + (hold[1] ? 2 : 0) != want;
        };
        check(true, 0, false, false, 0), check(true, 0, true, true, 0), check(true, 1, false, true, 1), check(true, 2, true, false, 2), check(true, 3, false, false, 3);
        check(false, 3, true, false, 1), check(false, 0, false, true, 2), check(false, 0, false, false, 3), check(false, 0, true, true, 3);
        Grip open, shut;
        const int fromOpen[] = {open.Step(0.1f), open.Step(0.7f), open.Step(0.5f), open.Step(0.3f), open.Step(0.0f)}, fromShut[] = {shut.Step(0.9f), shut.Step(0.9f), shut.Step(0.1f)};
        const bool grips = fromOpen[0] == 0 && fromOpen[1] == 1 && fromOpen[2] == 0 && fromOpen[3] == 2 && fromOpen[4] == 0 && fromShut[0] == 0 && fromShut[1] == 0 && fromShut[2] == 2;
        Report("r13", !wrong && grips, "%d of 9 cases with the wrong hands; a grip squeezed and opened: %s", wrong, grips ? "taken once, left once" : "WRONG");
    }
    {
        Weapon w[2];
        w[0].gun = Gun::kTankGun, w[1].gun = Gun::kFifty;
        const bool named = Missing(Seat::kTank, w, 2) == Gun::kCannon && Missing(Seat::kGunner, w, 2) == Gun::kNone && Missing(Seat::kJetPod, w, 2) == Gun::kMissile;
        w[1].gun = Gun::kCannon;
        const bool all = Missing(Seat::kTank, w, 2) == Gun::kNone;
        w[0].gun = Gun::kMissile;
        const bool jet = Missing(Seat::kJetBack, w, 1) == Gun::kJetCannon && Missing(Seat::kJetPod, w, 1) == Gun::kNone;
        // The cannon or the machine gun missing; which one is in use as thought at first, and as it is. Two pulls of 0.5 s, 4 s apart; the found one has
        // the trigger a thirtieth of a second after the pull, and not in the middle of the burst (a reload).
        int wrong = 0;
        for (const Gun missing : {Gun::kCannon, Gun::kTankGun})
            for (const bool thought : {false, true})
                for (const bool is : {false, true}) {
                    bool machineGun = thought, had = false;
                    Reckoned k;
                    int shots[2] = {};
                    for (int f = 0; f < 72 * 6; ++f) {
                        const double now = f / 72.0, from = now < 4.0 ? 0.5 : 4.5, pulled = now - from;
                        const bool fire = pulled >= 0.0 && pulled < 0.5, uses = is == (missing == Gun::kTankGun), held = !uses && pulled > 0.034 && pulled < 0.3;
                        const bool its = MissingInUse(machineGun, had, missing, fire, held, pulled);
                        bool cant = false;
                        shots[now >= 4.0] += Reckon(k, ReckonedData(missing), fire && its, now, cant);
                    }
                    const bool uses = is == (missing == Gun::kTankGun);
                    const int most = missing == Gun::kCannon ? 1 : 7, least = missing == Gun::kCannon ? 1 : 4;
                    // (Thought wrong, the first pull may give one false shot, or come 0.15 s late; the second is right.)
                    wrong += uses ? shots[0] < least || shots[0] > most || shots[1] < least || shots[1] > most : shots[0] > 1 || shots[1] != 0;
                }
        Report("r14", named && all && jet && !wrong, "the missing one named %s; %d of 8 cases reckoned wrong", named && all && jet ? "right" : "WRONG", wrong);
    }
    for (const double fps : {30.0, 72.0, 144.0}) {
        GameGun gun({200.0f, 3.0f, -1, 0.0f, 0.2f, 3.0f});
        Counter counter;
        int counted = 0;
        for (int f = 0; f < static_cast<int>(6.0 * fps); ++f) {
            const double now = f / fps + 0.0013;
            gun.To(now, now > 0.5 && now < 5.0);
            counted += Shots(counter, gun.d, gun.r, now);
        }
        Report("r15", counted == gun.fired && counted > 10, "the grenade gun with no magazine at %.0f pictures a second: %d fired, %d counted", fps, gun.fired, counted);
    }
    std::printf("gunrumbletest: %d checks, %d failed\n", g_passed + g_failed, g_failed);
    return g_failed ? 1 : 0;
}
