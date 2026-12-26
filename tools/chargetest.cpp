// Claymores and C4 held and placed by hand (src/chargerules.h), as src/charges.cpp runs it, without the game: scripted frames at 72 Hz for a seated body.
//   A  weapon.txt's words, the claymore's on by default; the draws and the blueprints
//   B  the take at the right chest by either hand, and what refuses it
//   C  the game's own charge up: into a hand by itself, held without a squeeze till the first
//   D  the trigger and the let-go: placed against a surface, put down on the floor below, refused, back in the chest
//   W  the claymore's way with "whackdown" on: whacked down, the next at once, let go of higher up, a slope, the chest
//   E  where it stands and how the game's shot is started there (the shot frame, back into the world)
//   F  the placing asked of the game: its Fire, its key (placing at once, or only raising it), given up
//   G  the Fire kept from the game while the charge is up; the clacker
//   H  src's own hooks, read
//   M  the hold on the game's own meshes: no part deeper than 1.5 mm (SKIP without build\charges)
#define CHARGEFIT_NO_MAIN
#include "chargefit.cpp"

#include <fstream>
#include <sstream>

#include "../src/chargerules.h"
#include "../src/emptyhands.h"

namespace {

using charge::Event;
using charge::Why;
int g_failed = 0, g_ran = 0;
void Check(const char* id, const char* what, bool ok, const std::string& more = "") {
    ++g_ran, g_failed += !ok;
    std::printf("%s %-3s %s%s%s\n", ok ? "PASS" : "FAIL", id, what, more.empty() ? "" : ": ", more.c_str());
}
std::string Num(const char* f, double a, double b = 0, double c = 0) {
    char t[160];
    std::snprintf(t, sizeof(t), f, a, b, c);
    return t;
}

constexpr float kDt = 1.0f / 72.0f;
// A seated player: his neck point, both hands resting, a claymore carried with a gun up.
struct Sim {
    charge::Words w;
    charge::Frame f;
    charge::State s;
    charge::Result last;
    std::vector<charge::Result> events;
    Sim() {
        w.on[charge::kClaymore] = true;
        f.dt = kDt, f.awake = true, f.body = true;
        f.neck[1] = 1.2f;
        f.count[charge::kClaymore] = 2;
        for (int h = 0; h < 2; ++h) {
            charge::Hand& a = f.hand[h];
            a.tracked = a.read = a.own = a.empty = true;
            At(h, h ? 0.3f : -0.3f, 0.8f, -0.4f);
        }
        Run(3);
    }
    void At(int h, float x, float y, float z) { f.hand[h].at[0] = x, f.hand[h].at[1] = y, f.hand[h].at[2] = z; }
    void Chest(int h) { At(h, 0.08f, 1.2f - 0.18f, -0.12f); }  // (the right chest: 8 cm right, 18 below, 12 in front of the neck point)
    void Run(int n) {
        for (int i = 0; i < n; ++i) {
            last = charge::Update(w, f, s);
            if (last.event != Event::kNone)
                events.push_back(last);
        }
    }
    void Squeeze(int h, float v) { f.hand[h].squeeze = v; }
    void Take(int h) { Chest(h), Squeeze(h, 0.9f), Run(2); }
    void Ground(float gap, float ny = 1.0f, bool blocked = false) {
        f.surface = {};
        f.surface.known = f.surface.hit = true, f.surface.gap = gap, f.surface.normal[1] = ny, f.surface.blocked = blocked;
        f.surface.normal[0] = std::sqrt(std::max(0.0f, 1.0f - ny * ny));
    }
    Event End() const { return events.empty() ? Event::kNone : events.back().event; }
    Why EndWhy() const { return events.empty() ? Why::kNone : events.back().why; }
};

void Words() {
    charge::Words w;
    Check("A1", "the claymore's word on by default, the C4's off", w.on[0] && !w.on[1] && w.Any() && w.hold == charge::Hold::kGame);
    const bool ours = charge::ReadLine("heldclaymore 1", w) && charge::ReadLine("  heldc4 1\r", w) && charge::ReadLine("chargehold live", w);
    Check("A2", "each word read on a line of its own", ours && w.on[0] && w.on[1] && w.hold == charge::Hold::kLive && charge::ReadLine("chargehold fit", w) && w.hold == charge::Hold::kFit);
    Check("A3", "off again, and a value of neither kind changes nothing", charge::ReadLine("heldclaymore 0", w) && !w.on[0] && charge::ReadLine("heldc4 x", w) && w.on[1]);
    bool others = false;
    for (const char* line : {"held 1", "heldlog 1", "heldtest 1", "heldc41 1", "heldclaymores 1", "gearcarry 1", "", "chargeholder fit", "hold heldc4 1"})
        others = others || charge::ReadLine(line, w);
    Check("A4", "no other word's line taken", !others);
    Check("A5", "the draws: the claymore's and the C4's two each, never another's, never from another base",
          charge::DrawOf(8124, 0, 0) == charge::kClaymore && charge::DrawOf(8124, 8124, 0) == charge::kClaymore && charge::DrawOf(7239, 0, 0) == charge::kC4 &&
              charge::DrawOf(15309, 15309, 0) == charge::kC4 && charge::DrawOf(8070, 7239, 0) == charge::kC4 && charge::DrawOf(8124, 1, 0) < 0 && charge::DrawOf(8124, 0, 5) < 0 && charge::DrawOf(0, 0, 0) < 0 &&
              charge::DrawOf(7065, 0, 0) < 0);
    // (Wherever they stand in empty hands' table: charges.cpp finds its rows by name.)
    const int mine = emptyhands::GearOf(charge::kKind[0].blueprint), c4 = emptyhands::GearOf(charge::kKind[1].blueprint);
    Check("A6", "the blueprints in any case, and empty hands have a row for each",
          charge::ItemOf("weapons/gadgets/claymore/claymore") == charge::kClaymore && charge::ItemOf("Weapons/Gadgets/C4/C4") == charge::kC4 && charge::ItemOf("Weapons/M67/M67") < 0 &&
              charge::ItemOf("") < 0 && mine >= 0 && c4 >= 0 && mine != c4 && emptyhands::GearDrawOf(8124, 0) == mine &&
              emptyhands::GearDrawOf(8124, 8124) == mine && emptyhands::GearDrawOf(7239, 0) == c4 && emptyhands::GearDrawOf(15309, 15309) == c4);
}

void Takes() {
    for (int h = 0; h < 2; ++h) {
        Sim m;
        m.Take(h);
        Check(h ? "B1" : "B2", h ? "the right hand takes one at the right chest" : "the left hand takes one there", m.End() == Event::kTaken && m.s.side == h && m.s.item == charge::kClaymore && m.last.busy[h] && !m.last.busy[1 - h]);
        m.At(h, 0.0f, 1.0f, -0.6f), m.Run(200);
        Check(h ? "B3" : "B4", "held as long as the grip is", m.s.side == h && m.events.size() == 1);
    }
    struct Case {
        const char* what;
        void (*set)(Sim&);
    };
    const Case cases[] = {
        {"its word off", [](Sim& m) { m.w.on[0] = false; }},
        {"none carried", [](Sim& m) { m.f.count[0] = 0; }},
        {"its slot not there", [](Sim& m) { m.f.count[0] = -1; }},
        {"a gun in that hand", [](Sim& m) { m.f.hand[1].empty = false; }},
        {"the hand not seen", [](Sim& m) { m.f.hand[1].tracked = false; }},
        {"the stand-in's hand", [](Sim& m) { m.f.hand[1].own = false; }},
        {"a scripted moment", [](Sim& m) { m.f.frozen = true; }},
        {"the hands asleep", [](Sim& m) { m.f.awake = false; }},
        {"the last one still being placed", [](Sim& m) { m.f.placing = true; }},
        {"no body known", [](Sim& m) { m.f.body = false; }},
    };
    std::string took;
    for (const Case& c : cases) {
        Sim m;
        c.set(m);
        m.Take(1);
        if (m.s.side >= 0)
            took += std::string(took.empty() ? "" : ", ") + c.what;
    }
    Check("B5", "nothing taken with any of ten things in the way", took.empty(), took);
    Sim held;
    held.At(1, 0.4f, 0.9f, -0.3f), held.Squeeze(1, 0.9f), held.Run(3), held.Chest(1), held.Run(20);
    Check("B6", "a squeeze from before the chest takes nothing", held.s.side < 0);
    Sim left;
    left.At(1, -0.08f, 1.02f, -0.12f), left.Squeeze(1, 0.9f), left.Run(3);
    Check("B7", "nor one at the left chest (the grenades')", left.s.side < 0);
    float size = 0.0f;
    const float right[3] = {0.08f, -0.18f, 0.12f}, belly[3] = {0.0f, -0.45f, 0.15f};
    Check("B8", "the right chest is the left's mirror, the belly the magazines'", charge::AtChest(right, &size) && size < 0.01f && !charge::AtChest(belly));
    Sim at;
    at.Chest(1), at.Run(1);
    Check("B9", "an empty hand there is told (a prompt's use leaves its squeeze)", at.last.atChest[1] && !at.last.atChest[0]);
}

void Empties() {
    // Free hands asleep (the claymore the game's weapon: no gun drawn): grasp.h clears its state each frame, which says "held by the right".
    grasp::State g;
    g.holder = grasp::Holder::kLoose;
    grasp::Frame f;
    f.enabled = false;
    grasp::Update(f, g);
    const bool said = g.holder == grasp::Holder::kHeld && g.trigger == 1;
    Check("B10", "free hands asleep: both hands empty, whatever the cleared state says", said && charge::HandEmpty(false, g, 1, false) && charge::HandEmpty(false, g, 0, false));
    Check("B11", "awake: the gun's hand isn't, nor one another thing has", !charge::HandEmpty(true, g, 1, false) && charge::HandEmpty(true, g, 0, false) && !charge::HandEmpty(true, g, 0, true) && !charge::HandEmpty(false, g, 0, true));
    g.holder = grasp::Holder::kGlide, g.trigger = 1, g.barrel = 0;
    const bool both = !charge::HandEmpty(true, g, 0, false) && !charge::HandEmpty(true, g, 1, false);
    g.holder = grasp::Holder::kStowed, g.pendingSide = 0;
    Check("B12", "both on the gun: neither; put away: the hand a take waits for isn't, the other is", both && !charge::HandEmpty(true, g, 0, false) && charge::HandEmpty(true, g, 1, false));
}

void Given() {
    Sim m;
    m.f.gameHas = charge::kClaymore;
    m.Run(1);
    Check("C1", "the game's claymore up: in the right hand by itself, nothing squeezed", m.End() == Event::kGiven && m.s.side == 1 && m.last.busy[1]);
    m.Run(300);
    Check("C2", "and stays there with the grip open", m.s.side == 1 && m.events.size() == 1);
    m.Squeeze(1, 0.9f), m.Run(3), m.Squeeze(1, 0.0f), m.Run(3);
    Check("C3", "once squeezed, letting go of it in the air puts it back in the chest", m.End() == Event::kPutBack && m.EndWhy() == Why::kNoAnswer && m.s.side < 0);
    m.Run(300);
    Check("C4", "not given again while the game still has it up", m.s.side < 0);
    m.Take(0);
    Check("C5", "taken from the chest by the other hand then", m.s.side == 0 && m.End() == Event::kTaken);
    Sim l;
    l.f.hand[1].tracked = false;
    l.f.gameHas = charge::kClaymore, l.Run(1);
    Check("C6", "the right hand not seen: the left's", l.s.side == 0);
    Sim n;
    n.f.gameHas = charge::kClaymore, n.Ground(0.6f), n.Run(5), n.f.hand[1].trigger = 1.0f, n.Run(1);
    const bool placed = n.End() == Event::kPlace;
    n.f.hand[1].trigger = 0.0f, n.f.placing = true, n.Run(20), n.f.placing = false, n.f.count[0] = 1, n.Run(10);
    const bool wait = n.s.side < 0;
    n.Run(60);
    Check("C7", "after one is placed the next comes 0.7 s later, into the same hand", placed && wait && n.s.side == 1 && n.End() == Event::kGiven);
    n.f.count[0] = 0, n.Run(2);
    Check("C8", "none left: none in the hand", n.s.side < 0);
    // Placed by its key with a gun up: the game's own is up for a moment after it (empty hands with it), before the gun is back.
    Sim k;
    k.Take(1), k.Ground(0.03f), k.Run(3), k.f.hand[1].trigger = 1.0f, k.Run(1);
    const bool put = k.End() == Event::kPlace;
    k.f.hand[1].trigger = 0.0f, k.f.placing = true, k.Run(20), k.f.placing = false, k.f.count[0] = 1, k.f.gameHas = charge::kClaymore, k.Run(30);
    Check("C9", "nor one given in the moment after a placing by its key", put && k.s.side < 0);
}

void Whack() {
    Sim m;
    m.f.whack = true, m.f.gameHas = charge::kClaymore, m.f.count[0] = 3;
    m.Run(5), m.Squeeze(1, 0.9f), m.Run(5), m.Ground(0.004f), m.f.contact = true, m.Run(1);
    const bool down = m.End() == Event::kPlace && m.s.side < 0;
    m.f.contact = false, m.f.count[0] = 2;
    int empty = 1;
    for (; empty < 40 && m.s.side < 0; ++empty)
        m.Run(1);
    Check("W1", "whacked down: placed, the hand empty in that picture, the next in it at once", down && m.s.side == 1 && m.End() == Event::kGiven && empty >= 2 && empty <= 6, Num("%.0f frames", empty));
    const size_t events = m.events.size();
    m.Run(20), m.Squeeze(1, 0.0f), m.Run(20);
    Check("W2", "the grip still held from the whack: opening it now lets go of nothing", m.s.side == 1 && m.events.size() == events);
    m.Squeeze(1, 0.9f), m.Run(5), m.Ground(0.9f), m.Squeeze(1, 0.0f), m.Run(3);
    Check("W3", "squeezed anew, let go of 90 cm up: placed (it falls)", m.events.size() == events + 1 && m.End() == Event::kPlace);
    Sim s;
    s.f.whack = true, s.Take(1), s.At(1, 0.1f, 0.5f, -0.5f), s.Ground(0.03f, 0.6f), s.Squeeze(1, 0.0f), s.Run(60);
    Check("W4", "let go of against a slope over 45 degrees: it stays in the hand, said once", s.s.side == 1 && s.End() == Event::kRefused && s.EndWhy() == Why::kTooSteep && s.events.size() == 2);
    Sim c;
    c.f.whack = true, c.Take(1), c.Ground(1.0f), c.Run(5), c.Squeeze(1, 0.0f), c.Run(3);
    Check("W5", "let go of at the chest: put away", c.s.side < 0 && c.End() == Event::kPutBack && c.EndWhy() == Why::kStowed);
    Sim a;
    a.f.whack = true, a.Take(1), a.At(1, 0.1f, 0.5f, -0.5f), a.Ground(2.4f), a.Squeeze(1, 0.0f), a.Run(3);
    Check("W6", "let go of with no surface within reach: back in the chest", a.s.side < 0 && a.EndWhy() == Why::kInAir);
    Sim k;
    k.f.whack = true, k.Take(1), k.Ground(0.03f), k.Run(3), k.f.contact = true, k.Run(1), k.f.contact = false;
    const bool put = k.End() == Event::kPlace;
    k.f.placing = true, k.Run(20), k.f.placing = false, k.f.count[0] = 1, k.f.gameHas = charge::kClaymore, k.Run(30);
    Check("W7", "with a gun up (its key): none given in the moment after it", put && k.s.side < 0);
    Sim b;
    b.f.whack = b.f.cant = true, b.f.gameHas = charge::kClaymore, b.f.count[0] = 3;
    b.Run(5), b.Ground(0.004f), b.f.contact = true, b.Run(1), b.f.contact = false;
    const bool kept = b.s.side == 1 && b.End() == Event::kRefused && b.EndWhy() == Why::kCant;
    b.Squeeze(1, 0.9f), b.Run(5), b.At(1, 0.1f, 0.5f, -0.5f), b.Squeeze(1, 0.0f), b.Run(5);
    Check("W8", "the game can't be asked for one: it stays in the hand, whacked or let go of", kept && b.s.side == 1 && b.EndWhy() == Why::kCant && b.s.out[0] == 0);
    Sim n;
    n.f.whack = true, n.f.gameHas = charge::kClaymore, n.f.count[0] = 3;
    n.Run(5), n.Ground(0.004f), n.f.contact = true, n.Run(1), n.f.contact = false, n.f.count[0] = 2, n.f.clear[1] = false, n.Run(100);
    const bool waits = n.s.side < 0;
    n.f.clear[1] = true, n.Run(1);
    Check("W9", "the next one only once that hand is clear of the last, then at once and never in the other", waits && n.s.side == 1 && n.End() == Event::kGiven);
}

void Places() {
    const auto pull = [](float gap, float ny, bool blocked, bool known) {
        Sim m;
        m.Take(1), m.At(1, 0.1f, 0.5f, -0.5f), m.Ground(gap, ny, blocked);
        m.f.surface.known = known;
        m.Run(3), m.f.hand[1].trigger = 1.0f, m.Run(40);
        return m;
    };
    const auto drop = [](float gap, float ny) {
        Sim m;
        m.Take(1), m.At(1, 0.1f, 0.5f, -0.5f), m.Ground(gap, ny), m.Run(3), m.Squeeze(1, 0.1f), m.Run(40);
        return m;
    };
    Sim a = pull(0.6f, 1.0f, false, true);
    Check("D1", "the trigger puts it on the floor 60 cm under it, once", a.End() == Event::kPlace && a.events.size() == 2 && a.s.side < 0 && a.s.out[0] == 1);
    Sim b = pull(1.9f, 1.0f, false, true);
    Check("D2", "not on one 1.9 m under it; it stays in the hand", b.End() == Event::kRefused && b.EndWhy() == Why::kTooFar && b.s.side == 1 && b.events.size() == 2);
    Sim c = pull(0.1f, 0.6f, false, true);
    Check("D3", "nor on one steeper than 45 degrees", c.End() == Event::kRefused && c.EndWhy() == Why::kTooSteep && c.s.side == 1);
    Sim d = pull(0.1f, 1.0f, true, true);
    Check("D4", "nor through a wall between the eye and it", d.EndWhy() == Why::kBlocked && d.s.side == 1);
    Sim e = pull(0.1f, 1.0f, false, false);
    Check("D5", "nor before the game's cast has answered", e.EndWhy() == Why::kNoAnswer && e.s.side == 1);
    Sim f = drop(0.03f, 1.0f);
    Check("D6", "let go of 3 cm above the floor: placed", f.End() == Event::kPlace && f.events.size() == 2);
    Sim g = drop(0.20f, 1.0f);
    Check("D7", "let go of 20 cm above it: back in the chest, nothing placed", g.End() == Event::kPutBack && g.EndWhy() == Why::kInAir && g.s.out[0] == 0);
    Sim h;
    h.Take(1), h.Ground(0.03f), h.Squeeze(1, 0.1f), h.Run(1), h.Squeeze(1, 0.9f), h.Run(10);
    Check("D8", "one frame's bad read of the grip lets go of nothing", h.s.side == 1 && h.events.size() == 1);
    Sim i;
    i.Take(1), i.f.hand[1].tracked = false, i.Run(60);
    const bool kept = i.s.side == 1;
    i.Run(60);
    Check("D9", "the hand not seen 0.8 s: kept; 1.7 s: back in the chest", kept && i.s.side < 0 && i.EndWhy() == Why::kUnseen);
    Sim j;
    j.Take(1), j.f.frozen = true, j.Run(1);
    Check("D10", "a scripted moment takes it out of the hand at once", j.s.side < 0 && j.EndWhy() == Why::kScene);
    Sim k;
    k.f.hand[1].trigger = 1.0f, k.Run(3), k.Take(1), k.Ground(0.03f), k.Run(20);
    Check("D11", "a trigger held from before the take places nothing till pulled afresh", k.s.side == 1 && k.events.size() == 1);
    Sim t;
    t.Take(1);
    t.w.on[0] = false, t.Run(1);
    Check("D12", "its word gone off: out of the hand at once", t.s.side < 0);
}

void Launches() {
    float worst = 0.0f, dets = 0.0f, stands = 0.0f;
    bool ok = true;
    for (float yaw = -3.0f; yaw < 3.1f; yaw += 0.37f)
        for (float pitch = -1.2f; pitch < 1.3f; pitch += 0.4f) {
            const float eye[3] = {120.3f, 14.2f, -77.0f}, point[3] = {120.7f, 12.6f, -76.2f}, normal[3] = {0.0995037f, 0.9950372f, 0.0f};
            const charge::Launch l = charge::MakeLaunch(point, normal, eye, yaw, pitch);
            grenade::Basis b;
            float at[3], v[3];
            ok = ok && l.ok && grenade::ShotBasis(yaw, pitch, b);
            grenade::FromShot(b, l.start, at), grenade::FromShot(b, l.speed, v);
            for (int i = 0; i < 3; ++i) {
                worst = std::max(worst, std::fabs(eye[i] + at[i] - (point[i] + normal[i] * charge::kLift)));
                worst = std::max(worst, std::fabs(v[i] + normal[i] * charge::kPush));
            }
            float s[12];
            ok = ok && charge::Standing(charge::kClaymore, point, normal, yaw, s);
            dets = std::max(dets, std::fabs(grenadedraw::Det3(s) - 1.0f));
            // Its legs' feet on the surface, its front along the aim.
            const float foot[3] = {0.0f, charge::kKind[0].lo[1], 0.0f};
            float on[3];
            grenadedraw::Transform(s, foot, on);
            float off = 0.0f;
            for (int i = 0; i < 3; ++i)
                off += (on[i] - point[i]) * normal[i];
            stands = std::max(stands, std::fabs(off));
            ok = ok && s[2] * -std::sin(yaw) + s[10] * std::cos(yaw) > 0.98f;
        }
    Check("E1", "the game's shot starts 5 cm off the surface and goes into it, at every aim", ok && worst < 1e-3f, Num("%.5f m or m/s off at most", worst));
    Check("E2", "it stands on its legs there, a turn and a place, its front along the aim", ok && dets < 1e-4f && stands < 1e-4f, Num("det off %.6f, feet off %.6f m", dets, stands));
    const float eye[3] = {0, 1.6f, 0}, far[3] = {0, 0, 3.0f}, up[3] = {0, 1, 0};
    Check("E3", "nothing written for a place 3.4 m from the eye", !charge::MakeLaunch(far, up, eye, 0, 0).ok);
    // The C4 on a floor and on a wall: its flat back (+z) on the surface, its receiver's side (-z) off it.
    bool lies = true;
    for (const auto& n : {std::array<float, 3>{0, 1, 0}, std::array<float, 3>{0, 0, -1}, std::array<float, 3>{0.6f, 0, 0.8f}}) {
        float s[12], on[3], off[3];
        const float point[3] = {1.0f, 2.0f, 3.0f}, back[3] = {0, 0, charge::kKind[1].hi[2]}, front[3] = {0, 0, charge::kKind[1].lo[2]};
        lies = lies && charge::Standing(charge::kC4, point, n.data(), 0.4f, s) && grenadedraw::IsRigid(s);
        grenadedraw::Transform(s, back, on), grenadedraw::Transform(s, front, off);
        float a = 0.0f, b = 0.0f;
        for (size_t i = 0; i < 3; ++i)
            a += (on[i] - point[i]) * n[i], b += (off[i] - point[i]) * n[i];
        lies = lies && std::fabs(a) < 1e-4f && b > 0.05f;
    }
    Check("E6", "the C4 lies on its back, its receiver off the surface, on floors and walls", lies);
    const float own[3] = {0, -2, 1}, start[3] = {}, ahead[3] = {0, 0, 1}, bullet[3] = {0, 0, 600}, grenadeV[3] = {0, 3.0f, 17.0f};
    Check("E4", "the claymore's own launch data taken, a bullet's or the M67's not", charge::ShotSane(start, ahead, own) && !charge::ShotSane(start, ahead, bullet) && !charge::ShotSane(start, ahead, grenadeV));
    float body[12];
    grenadedraw::Identity(body);
    const float down[3] = {0, -1, 0};
    Check("E5", "how far it reaches down as it's held", std::fabs(charge::ReachAlong(charge::kKind[0], body, down) - 0.09805f) < 1e-4f);
}

// The game for the placer: what its Fire and its key do.
struct Game {
    enum Key { kPlaces, kRaises, kNothing } key = kPlaces;
    int slot = 0, count = 2;
    float pressed = -1.0f, fired = -1.0f, t = 0.0f;
    int fires = 0, backs = 0, keys = 0;
    bool overSaid = false, failed = false;
    float placedAt = -1.0f, overAt = -1.0f;
    void Run(charge::Placer& p) {
        bool wasFire = false;
        for (int i = 0; i < 72 * 6 && !overSaid; ++i, t += kDt) {
            const charge::PlacerOut o = charge::Step(p, {kDt, count, slot, 4});
            if (o.selectItem)
                ++keys, pressed = t;
            if (o.selectBack)
                ++backs, slot = 0;
            if (o.fire && !wasFire)
                ++fires, fired = t;
            wasFire = o.fire;
            if (o.placedNow)
                placedAt = t;
            if (o.over)
                overSaid = true, overAt = t, failed = o.failed;
            if (pressed >= 0.0f && t - pressed > 0.1f && key != kNothing && slot == 0 && backs == 0 && count == 2) {
                slot = 4;
            }
            if (key == kPlaces && slot == 4 && t - pressed > 0.35f && count == 2 && pressed >= 0.0f)
                --count, slot = 0;
            if (slot == 4 && o.fire && count == 2)
                --count;
        }
    }
};
void Placings() {
    charge::Placer p;
    Game g;
    g.slot = 4;
    charge::Begin(p, 2, true, -1, 0.15f);
    g.Run(p);
    Check("F1", "the charge up: one tap of the Fire places it, no key pressed", g.fires == 1 && g.keys == 0 && g.backs == 0 && g.count == 1 && !g.failed && g.overAt - g.placedAt < 0.25f, Num("over %.2f s after it", g.overAt - g.placedAt));
    Game k;
    charge::Begin(p, 2, false, 0, 0.15f);
    k.Run(p);
    Check("F2", "a gun up, its key placing at once: no Fire, no gun's key (the game's own return)", k.keys == 1 && k.fires == 0 && k.backs == 0 && k.count == 1 && !k.failed);
    Game r;
    r.key = Game::kRaises;
    charge::Begin(p, 2, false, 0, 0.15f);
    r.Run(p);
    Check("F3", "a gun up, its key only raising it: its Fire after 0.6 s, then the gun's key", r.keys == 1 && r.fires == 1 && r.backs == 1 && r.count == 1 && !r.failed, Num("over at %.2f s", r.overAt));
    Game n;
    n.key = Game::kNothing;
    charge::Begin(p, 2, false, 0, 0.15f);
    n.Run(p);
    Check("F4", "its key doing nothing: given up at 3 s, the gun never fired", n.failed && n.fires == 0 && n.count == 2 && std::fabs(n.overAt - 3.0f) < 0.05f && p.phase == charge::Placer::Phase::kIdle);
    charge::State s;
    s.out[1] = 1, s.clackerNext = true;
    charge::NotPlaced(s, charge::kC4);
    Check("F5", "one the game didn't place isn't counted as out there", s.out[1] == 0 && !s.clackerNext);
}

void Clackers() {
    charge::FireGate g;
    const bool shut = !charge::FireNow(g, true, false, true), tap = charge::FireNow(g, true, true, false);
    charge::FireNow(g, true, false, true);
    const bool after = !charge::FireNow(g, false, false, true);
    charge::FireNow(g, false, false, false);
    Check("G1", "the trigger fires nothing while the charge is up, only its placing's tap; held on after it, nothing till let go", shut && tap && after && charge::FireNow(g, false, false, true));
    charge::FireGate off;
    Check("G2", "with the words off the Fire as it was", charge::FireNow(off, false, false, true) && !charge::FireNow(off, false, false, false));
    Sim m;
    m.w.on[0] = false, m.w.on[1] = true, m.f.count[0] = -1, m.f.count[1] = 1;
    m.Take(1), m.At(1, 0.2f, 0.8f, -0.5f), m.Ground(0.02f, 0.0f), m.Run(2), m.f.hand[1].trigger = 1.0f, m.Run(1);
    const bool wall = m.End() == Event::kPlace;
    m.f.hand[1].trigger = 0.0f, m.f.placing = true, m.Run(10), m.f.placing = false, m.f.count[1] = 0, m.Run(2);
    Check("G3", "C4 on a wall by the trigger, then the clacker in that hand", wall && m.End() == Event::kClacker && m.s.clacker && m.s.side == 1);
    m.f.hand[1].trigger = 0.3f, m.Run(1);
    const float half = m.last.lever;
    m.f.hand[1].trigger = 1.0f, m.Run(2);
    Check("G4", "its lever goes with the trigger, and its squeeze sets the C4 off once", half > 0.45f && half < 0.55f && m.End() == Event::kClack && m.EndWhy() == Why::kNone && m.s.out[1] == 0);
    m.f.hand[1].trigger = 0.0f, m.Squeeze(1, 0.0f), m.Run(3), m.Squeeze(1, 0.9f), m.Run(3), m.Squeeze(1, 0.0f), m.Run(4);
    Check("G5", "let go of: back in the chest, and none there with no C4 out", m.s.side < 0 && m.End() == Event::kClackerBack);
    charge::Clack c;
    c.on = true, c.byKey = true, c.backSlot = 0;
    int slot = 0, alts = 0, backs = 0, keys = 0;
    bool was = false, over = false;
    for (int i = 0; i < 400 && !over; ++i) {
        const charge::ClackOut o = charge::Step(c, kDt, slot == 4);
        keys += o.selectItem, backs += o.selectBack, alts += o.alt && !was, was = o.alt, over = o.over;
        if (o.selectItem)
            slot = 4;
    }
    Check("G6", "the clack with a gun up: the C4's key, one tap of its other fire, the gun's key", keys == 1 && alts == 1 && backs == 1 && over);
}

std::string Text(const char* path) {
    std::ifstream in(path, std::ios::binary);
    std::stringstream s;
    s << in.rdbuf();
    std::string t = s.str();
    t.erase(std::remove(t.begin(), t.end(), '\r'), t.end());
    return t;
}
void Hooks() {
    const std::string hands = Text("src/hands.cpp"), skin = Text("src/skin.cpp"), input = Text("src/input.cpp"), grenades = Text("src/grenades.cpp"), xr = Text("src/xr_runtime.cpp");
    if (hands.empty()) {
        std::printf("SKIP H  src not here (run from the project's folder)\n");
        return;
    }
    const auto has = [](const std::string& t, const char* s) { return t.find(s) != std::string::npos; };
    Check("H1", "the hands: after the grenades', the fingers of both, the gear with its word off left to the game",
          has(hands, "ChargeHands(gi, go, f);") && has(hands, "if (charges::GripTable(1, lever, charge, share))\n                ontoTable(charge, share, false);") && has(hands, "if (!charges::GripTable(0, lever, grip, share))") && has(hands, "if (charges::GearOff(in.gear))\n        in.gear = -1;"));
    Check("H9", "the last one put down: the hands the player's own till his gun is drawn", has(hands, "if (charges::LastGone())\n        in.gear = -1;") && has(hands, "if (charges::LastGone() && !in.knife)\n        in.gunDue = true;"));
    Check("H11", "the claymore in the hand kept out of things: after the solid world's own lift, before the arms are solved from it",
          has(hands, "    solidLifts = charges::HoldOut(fromHead, solidLift, solidrun::Any()) || solidLifts;") && hands.find("solidLifts = charges::HoldOut(") < hands.find("PlaceForearms(t, fromHead, toView, standInLeft, haveRigLeft ? rigLeft : nullptr);"));
    const std::string effects = Text("src/effects.cpp");
    size_t saw = 0;
    for (size_t at = 0; (at = effects.find("whackrun::SawDraw(c, count, start, instances);", at)) != std::string::npos; ++at)
        ++saw;
    Check("H10", "the game's own standing one's draws told, both kinds", saw == 2 && has(skin, "whackrun::SawDraw(ctx, count, start, 1);"));
    Check("H2", "a hand with one is a hand with something in it everywhere the grenade's is", has(grenades, "if (charges::Holding(hand))\n        return true;"));
    // (The next thing done to it after them, whatever else stands between: the trigger's log keeps what they said.)
    const std::string own = " down = FireButton(m, down, g_leftTrigger, g_rightTrigger.load(std::memory_order_relaxed));\n", gate = " down = charges::FireNow(down);";
    const size_t rules = input.find(own), next = rules == std::string::npos ? rules : input.find(" down = ", rules + own.size());
    Check("H3", "the Fire goes through its gate right after its own rules", next != std::string::npos && !input.compare(next, gate.size(), gate));
    Check("H4", "drawn after the arms, the game's own kept before it's left out, each line of weapon.txt offered",
          has(skin, "    DrawCharge(which, ctx);\n") && has(skin, "if (charges::Any() && NoteCharge(which, ctx, count, start, base))\n                return;") && has(skin, "if (charges::ReadWord(line)) {") && has(skin, "charges::EndWords();"));
    Check("H6", "a missing weapon.txt puts the words back to their defaults", has(skin, "charges::BeginWords(), charges::EndWords();"));
    Check("H5", "once a frame, headset on or off", has(xr, "charges::OnFrame();"));
    Check("H7", "whether a hand is empty: by HandEmpty, the grenades' and the prompts' things in it asked too",
          has(hands, "c.empty = charge::HandEmpty(gi.awake, g_grasp, s, go.busy[s] || f.hand[s].busy || f.hand[s].onSupport || g_supportingBy[s] || g_onLauncherBy[s] || g_useOwnsBy[s] || g_useSpentBy[s]);"));
    Check("H8", "the hands and the view stay on the gun through a placing by its key, by the grenades' own way",
          has(grenades, "return charges::ViewHands() || g_bridge") && has(grenades, "return charges::ViewHands() ? charges::ViewMs() : g_bridgeMs") && has(grenades, "if (charges::ViewHands())\n        return true;"));
}

void Meshes() {
    const std::string dir = "build\\charges";
    Claymore c;
    std::ifstream there(dir + "\\claymore\\mesh_8124_0_vb0.bin"), hands(dir + "\\hands\\mesh_13755_15051_vb0.bin");
    if (!there || !hands) {
        std::printf("SKIP M  build\\charges\\claymore or build\\charges\\hands not in this checkout\n");
        return;
    }
    if (!LoadAll(dir + "\\hands", dir + "\\claymore", c)) {
        Check("M0", "the meshes read", false);
        return;
    }
    for (int side = 1; side >= 0; --side)
        for (int skin = 0; skin < 2; ++skin) {
            const Hand& h = c.hands[side][skin];
            Judged j;
            Judge(c, h, chargerows::kHold[side], chargerows::kFingers[side][skin], 0.0007f, j);
            int on = 0;
            for (int f = 0; f < 5; ++f)
                on += std::min(j.me.gap[SetOf(f, 2)], j.me.gap[SetOf(f, 3)]) <= 0.7f;
            Check(side ? (skin ? "M2" : "M1") : (skin ? "M4" : "M3"), (h.name + " holds the claymore: nothing deeper than 1.5 mm, the thumb and three fingers at least on it").c_str(),
                  j.Deepest() <= 1.5f && on >= 4 && j.me.gap[SetOf(0, 3)] <= 0.7f, Num("deepest %.2f mm, %.0f of five on it", j.Deepest(), on));
        }
    static OwnSet own;
    if (!LoadThings("build", own)) {
        Check("O0", "the C4's meshes read", false);
        return;
    }
    // The game's own hands on each (src/chargeposes.h): the clacker's lever a quarter, half and three quarters in too, as charges.cpp draws it.
    for (int k = 0; k < kBetween; ++k) {
        float way[10][12];
        for (int p = 0; p < 10; ++p)
            charge::PartWay(chargeposes::kPart[0][p], chargeposes::kPart[1][p], Between(k), way[p]);
        LoadThing("build\\charges\\c4_1p_mesh", 8070, 7239, 96288, way, 10, own.m[kThings + k]);
    }
    int n = 0;
    for (int t = 0; t < kThings + kBetween; ++t)
        for (int side = 1; side >= 0; --side)
            for (int skin = 0; skin < 2; ++skin) {
                Held held = OwnRow(std::min(t, static_cast<int>(kTheClackerIn)), side, skin);
                if (t >= kThings)
                    for (int b = 0; b < handpose::kBones; ++b)
                        charge::PartWay(chargeposes::kFingers[chargeposes::kClacker][side][skin][b], chargeposes::kClackerIn[side][skin][b], Between(t - kThings), held.fingers[b]);
                Judged j;
                JudgeBones(own.m[t], own.hands[side][skin], held.on, held.fingers, 0.001f, j);
                int on = 0;
                for (int f = 0; f < 5; ++f)
                    on += std::min(j.me.gap[SetOf(f, 2)], j.me.gap[SetOf(f, 3)]) <= 1.0f;
                char id[8];
                std::snprintf(id, sizeof(id), "O%d", ++n);
                Check(id, (own.hands[side][skin].name + " on the " + (t >= kThings ? "clacker, its lever " + std::to_string(t - kThings + 1) + " of 4 in" : std::string(kThing[t])) + ": nothing deeper than 1.5 mm, two fingers at least on it").c_str(),
                      j.Deepest() <= 1.5f && on >= 2, Num("deepest %.2f mm, %.0f of five on it", j.Deepest(), on));
            }
    bool rigid = true;
    for (const auto& thing : chargeposes::kOn)
        for (const auto& side : thing)
            for (const auto& hold : side)
                rigid = rigid && grenadedraw::IsRigid(hold);
    for (const auto& pose : chargeposes::kPart)
        for (const auto& part : pose)
            rigid = rigid && grenadedraw::IsRigid(part);
    Check("M6", "the game's own holds and the clacker's parts turns and places", rigid);
    Check("M5", "each hold a turn and a place", std::fabs(grenadedraw::Det3(chargerows::kHold[0]) - 1.0f) < 1e-3f && std::fabs(grenadedraw::Det3(chargerows::kHold[1]) - 1.0f) < 1e-3f);
}

}  // namespace

int main() {
    setvbuf(stdout, nullptr, _IONBF, 0);
    Words(), Takes(), Empties(), Given(), Whack(), Places(), Launches(), Placings(), Clackers(), Hooks(), Meshes();
    std::printf("%d checks, %d failed\n", g_ran, g_failed);
    return g_failed ? 1 : 0;
}
