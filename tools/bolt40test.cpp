// Night Shift's M40A5 with its bolt and its magazine worked by hand (weapon.txt "bolt40 1"; src/bolt40.h), without the game: tools/longrifle.h's checks on it
// (its tables, its numbers against its own mesh and clips, the whole reload by either hand), and its own. docs/research/m40a5-bolt.md.
// Usage: bolt40test   (reads build\handover\army_1221\antclips and src beside its build folder; each check skipped, and named, without its files)
//
//   W1  the word: on with no line, off, on, with the game's own cycle left running; each change said once
//   Q1  two shots 1.5 s apart by a practised hand, the bolt worked between them at 72 frames a second
//   Q2  a handle grabbed well beside its knob, as far as its reach is; not from the pistol grip, 17 cm from it
//   G1  the game's own cycle off (boltmode.h) on made memory: the server's firing state and the client's two; put back with the word; nothing else written
//   G2  ... refused: another class, a weapon with no bolt action, a list that isn't one, another weapon's client states, an address that can't be read
//   R1  its brass (boltbrass.h): the case's and the live round's runs in its rounds' mesh and in its depth pass, each on the one bone they're said to be on
//   R2  what's on the bolt's face, and the next round under it, through a whole cycle
//   S2  ... that another gun's reload and a gun the game gave leave its bolt alone, that its sounds go by boltcues.h
//   X1  the magazine button held: after the first shot of a full rifle, after a fresh magazine by hand, with no round spare, the hold works the bolt; with
//       something for the game's own reload to put in, a live round chambered, the magazine out, an empty rifle or no such gun it doesn't
//   S1  the places in the sources that carry it, and that each asks the word

#include "../src/bolt40.h"
#include "../src/boltbrass.h"
#include "../src/boltmode.h"
#include "longrifle.h"

#include <map>
#include <set>

namespace longrifle {
namespace {

void W1() {
    using bolt40::Words;
    int said = 0;
    std::string last;
    const auto say = [&](const char* s) { ++said, last = s; };
    Words w;
    bool ok = bolt40::kOnByDefault && bolt40::On() && !w.Take("m40a5 0") && !w.Take("bolt400") && w.on;
    w.Apply(say);
    ok = ok && said == 0 && bolt40::Quiet();
    ok = ok && w.Take("bolt40 0") && !w.on;
    w.Apply(say), w.Apply(say);
    ok = ok && said == 1 && !bolt40::On() && !bolt40::Quiet();
    ok = ok && w.Take("bolt40 1") && w.on;
    w.Apply(say);
    ok = ok && said == 2 && bolt40::On() && bolt40::Quiet();
    ok = ok && w.Take("bolt40 1 0");
    w.Apply(say);
    ok = ok && said == 3 && bolt40::On() && !bolt40::Quiet();
    Words none;  // (its line taken away)
    none.Apply(say);
    ok = ok && said == 4 && bolt40::On() && bolt40::Quiet();
    CheckF(ok, "W1", "\"bolt40\": on with no line and with 1, off with 0, the game's cycle left running with \"1 0\"; each change said once (%d of 4)", said);
}

void Q1(const Rifle& g) {
    for (int side = 0; side < 2; ++side) {
        Play p(g, side, 9, 40);
        const float rest[3] = {side == 1 ? -0.057f : 0.0f, side == 1 ? -0.09f : -0.05f, side == 1 ? 0.26f : 0.52f};  // (its hand on the pistol grip, or the stock's front)
        const bool first = p.Fire();
        int frames = 0;
        const auto count = [&](int n) { frames += n; };
        std::copy(rest, rest + 3, p.hand);
        GloveAt(side, p.hand, p.f.glove);
        const turnbolt::Gun& b = *g.gun->bolt;
        float at[3];
        p.Knob(0.0f, 0.0f, at);
        p.HandTo(at, 18), count(18);  // to the knob, a quarter of a second
        p.f.squeeze = 1.0f;
        p.Step(), count(1);
        const bool taken = turnbolt::Now().held;
        p.Turn(0.0f, b.lift + 0.05f, 10, 0.0f), count(10);
        p.Knob(b.lift, b.travel + 0.01f, at), p.HandTo(at, 11), count(11);
        p.Knob(b.lift, -0.01f, at), p.HandTo(at, 11), count(11);
        p.Turn(b.lift, -0.05f, 10, 0.0f), count(10);
        p.f.squeeze = 0.0f, p.Step(), count(1);
        const bool ready = turnbolt::Now().canFire;
        p.HandTo(rest, 18), count(18);
        const bool second = p.Fire();
        const float seconds = static_cast<float>(frames) * kDt;
        // The game's own least time between two shots in "single fire": 60 / RateOfFire.
        CheckF(first && taken && ready && second && seconds <= 1.5f && p.thrownFired == 1, "Q1",
               "the %s hand from its place on the gun to the knob, up, back, home, down and back again in %.2f s: the second shot %d", kSide[side], seconds, second);
    }
}

void Q2(const Rifle& g) {
    const auto takes = [&](float dx, float dy, float dz) {
        Play p(g, 1, 9, 40);
        p.Fire();
        p.hand[0] = g.gun->lever[0] + dx, p.hand[1] = g.gun->lever[1] + dy, p.hand[2] = g.gun->lever[2] + dz;
        GloveAt(1, p.hand, p.f.glove);
        p.Wait(2);
        p.f.squeeze = 1.0f;
        p.Step();
        return turnbolt::Now().held;
    };
    const bool beside = takes(-0.08f, 0.0f, 0.0f) && takes(0.0f, 0.07f, 0.03f) && takes(-0.03f, -0.03f, -0.07f);
    const float* grip = g.rightPalm;
    const bool pistol = takes(grip[0] - g.gun->lever[0], grip[1] - g.gun->lever[1], grip[2] - g.gun->lever[2]);
    CheckF(beside && !pistol, "Q2", "the knob taken from 8 cm beside it %d; never from the pistol grip %d", beside, !pistol);
}

// ---------------------------------------------------------------- the game's own cycle

struct Memory {
    std::map<uint32_t, uint32_t> words;
    std::set<uint32_t> readOnly;
    int writes = 0;
    bool Read(uint32_t at, uint32_t* v) {
        const auto it = words.find(at);
        if (it == words.end())
            return false;
        *v = it->second;
        return true;
    }
    bool Write(uint32_t at, int v) {
        if (readOnly.count(at) || !words.count(at))
            return false;
        words[at] = static_cast<uint32_t>(v), ++writes;
        return true;
    }
};
constexpr uint32_t kWeaponType = 0x21AD810, kFunctionType = 0x21C2A68;
void PutFiring(Memory& m, uint32_t at, uint32_t data, uint32_t list, uint32_t mode, uint32_t type = kWeaponType) {
    m.words[at] = type, m.words[at + boltmode::kData] = data;
    m.words[at + boltmode::kModeIndex] = 0, m.words[at + boltmode::kModes] = list, m.words[at + boltmode::kModesEnd] = list + 4;
    m.words[list] = mode;
}
void PutData(Memory& m, uint32_t at, uint32_t function, uint32_t logic) {
    m.words[at + boltmode::kPrimary] = function;
    m.words[function] = kFunctionType, m.words[function + boltmode::kFireLogicType] = logic;
}
constexpr uint32_t kServer = 0x1000000, kClientA = 0x1100000, kClientB = 0x1200000, kRifle = 0x2000000, kPistol = 0x2100000, kSoldier = 0x3000000, kWeapons = 0x3100000,
                   kInHands = 0x3200000, kList = 0x3300000;
// (slot: the rifle's place in the client's list of eight, as the balcony's soldier has it: the rifle, a second gun with states of its own, empty ones between, the knife)
Memory World(uint32_t clientData = kRifle, uint32_t slot = 0) {
    Memory m;
    PutData(m, kRifle, 0x2010000, 1), PutData(m, kPistol, 0x2110000, 0);
    PutFiring(m, kServer, kRifle, 0x4000000, 1), PutFiring(m, kClientA, clientData, 0x4000100, 1), PutFiring(m, kClientB, clientData, 0x4000200, 1);
    m.words[kSoldier + boltmode::kComponent] = kWeapons, m.words[kWeapons + boltmode::kOwner] = kSoldier;
    m.words[kWeapons + boltmode::kFirst] = kList, m.words[kWeapons + boltmode::kEnd] = kList + 4 * 8;
    for (uint32_t i = 0; i < 8; ++i)
        m.words[kList + 4 * i] = 0;
    m.words[kList + 4 * slot] = kInHands;
    m.words[kInHands + boltmode::kClientFiring[0]] = kClientA, m.words[kInHands + boltmode::kClientFiring[1]] = kClientB;
    const uint32_t second = 0x3400000, itsFiring = 0x1300000;
    m.words[kList + 4 * (slot ? 0 : 1)] = second, m.words[second + boltmode::kClientFiring[0]] = itsFiring;
    PutFiring(m, itsFiring, kPistol, 0x4000300, 0);
    return m;
}
boltmode::Seen Look(Memory& m, bool quiet, uint32_t server = kServer, uint32_t soldier = kSoldier) {
    return boltmode::Look([&](uint32_t at, uint32_t* v) { return m.Read(at, v); }, [&](uint32_t at, int v) { return m.Write(at, v); },
                          boltmode::Types{kWeaponType, kFunctionType}, server, soldier, quiet);
}

void G1() {
    Memory m = World();
    const std::map<uint32_t, uint32_t> before = m.words;
    const boltmode::Seen off = Look(m, true);
    int changed = 0;
    for (const auto& w : m.words)
        changed += before.at(w.first) != w.second;
    const bool three = off.server == 1 && off.client == 2 && off.written == 3 && changed == 3 && m.words[0x4000000] == 0 && m.words[0x4000100] == 0 && m.words[0x4000200] == 0;
    const boltmode::Seen again = Look(m, true);
    const bool once = again.server == 1 && again.client == 2 && again.written == 0;
    m.words[0x4000100] = 1;  // (made anew by an attachment)
    const bool anew = Look(m, true).written == 1;
    const boltmode::Seen back = Look(m, false);
    const bool as = back.written == 3 && m.words == before;
    const bool nothing = Look(m, false).written == 0;
    Memory elsewhere = World(kRifle, 7);  // (that rifle not the first in the list)
    const bool found = Look(elsewhere, true).client == 2;
    CheckF(three && once && anew && as && nothing && found, "G1",
           "the game's own cycle off in the server's firing state and the client's two, %d words written of %zu; not again while they hold %d, one made anew again %d; put "
           "back as they were %d; found out of the hands too %d",
           changed, before.size(), once, anew, as && nothing, found);
}
void G2() {
    int wrong = 0;
    const auto no = [&](Memory m, int server, int client, const char* what) {
        const boltmode::Seen s = Look(m, true);
        const bool ok = s.server == server && s.client == client && m.writes == server + client;
        if (!ok)
            ++wrong, std::printf("       %s: %d %d, %d written\n", what, s.server, s.client, m.writes);
    };
    no(World(kPistol), 1, 0, "another weapon's client states");
    Memory m = World();
    m.words[kServer] = 0x21AD814;
    no(m, 0, 0, "another class");
    m = World(), m.words[0x2010000 + boltmode::kFireLogicType] = 0;
    no(m, 0, 0, "no bolt action by its data");
    m = World(), m.words[0x2010000] = kFunctionType + 4;
    no(m, 0, 0, "another firing function");
    m = World(), m.words[kServer + boltmode::kModesEnd] = 0x4000000;
    no(m, 0, 0, "an empty list");
    m = World(), m.words[kServer + boltmode::kModesEnd] = 0x4001000;
    no(m, 0, 0, "a list too long");
    m = World(), m.words[kServer + boltmode::kModeIndex] = 3;
    no(m, 0, 0, "an index past it");
    m = World(), m.words[0x4000000] = 7;
    no(m, 0, 0, "a mode that's neither");
    m = World(), m.words.erase(0x4000000);
    no(m, 0, 0, "a list that can't be read");
    m = World(), m.readOnly.insert(0x4000000);
    no(m, 0, 0, "a list that can't be written");
    m = World(), m.words.erase(kSoldier + boltmode::kComponent);
    no(m, 1, 0, "no client's weapons");
    m = World(), m.words[kWeapons + boltmode::kOwner] = kSoldier + 0x100;
    no(m, 1, 0, "another's weapons");
    m = World(), m.words[kWeapons + boltmode::kEnd] = kList + 0x1000;
    no(m, 1, 0, "a list of weapons too long");
    m = World();
    const boltmode::Seen none = Look(m, true, 0), alone = Look(m, true, kServer, 0);
    CheckF(wrong == 0 && none.server == 0 && alone.server == 1 && alone.client == 0, "G2", "refused, nothing written: %d of 13 wrong; no gun nothing, no client's soldier the server's alone", wrong);
}

// ---------------------------------------------------------------- the brass

void R1(const std::string& clips) {
    // The rounds' draw and the depth pass, by their runs' bones and their middles (their measures from the mesh: docs/research/m40a5-bolt.md).
    const auto look = [&](unsigned count, unsigned start, int brass) {
        const boltbrass::Part* p = boltbrass::PartOf(brass, count, start);
        const std::string dir = clips + "\\mesh\\M40A5\\mesh_" + std::to_string(count) + "_" + std::to_string(start) + "_";
        const Mesh m = clips.empty() ? Mesh{} : LoadMesh(dir, count, start);
        if (!m.ok)
            return -1;
        float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
        int other = 0;
        for (const boltbrass::Run& run : p->run)
            for (unsigned i = run.first; i < run.first + run.count; ++i) {
                const uint32_t v = m.tri[i];
                other += m.bone[v] != p->bone;
                const float* at = m.At(v);
                for (int k = 0; k < 3; ++k)
                    lo[k] = std::min(lo[k], at[k]), hi[k] = std::max(hi[k], at[k]);
            }
        const float length = hi[2] - lo[2], off = std::max({std::fabs((lo[0] + hi[0]) / 2 - p->base[0]), std::fabs((lo[1] + hi[1]) / 2 - p->base[1]), std::fabs(lo[2] - p->base[2])});
        std::printf("       %u at %u, %s: %.1f mm long, its base %.1f mm from the row's, %d corners of another bone\n", count, start, brass == boltbrass::kCase ? "the case" : "the live round",
                    length * 1000.0f, off * 1000.0f, other);
        return other == 0 && off <= 0.0015f && (brass == boltbrass::kCase ? length > 0.045f && length < 0.060f : length > 0.063f && length < 0.075f) ? 1 : 0;
    };
    int bad = 0, seen = 0;
    for (const int brass : {boltbrass::kCase, boltbrass::kLive}) {
        const int a = look(boltbrass::kColourCount, boltbrass::kColourStart, brass), b = look(boltbrass::kDepthCount, boltbrass::kDepthStart, brass);
        seen += (a >= 0) + (b >= 0), bad += (a == 0) + (b == 0);
    }
    if (!seen)
        Skip("R1", "no mesh of its rounds' draw");
    else
        CheckF(bad == 0, "R1", "its brass in its own mesh: %d of %d looked at not as its rows say", bad, seen);
    CheckF(!boltbrass::PartOf(boltbrass::kCase, 14127, 0) && !boltbrass::PartOf(0, 552, 14127) && boltbrass::NextBone(552, 14127) == 1 && boltbrass::NextBone(16011, 16011) == 5 &&
               boltbrass::NextBone(1332, 14679) == -1 && !leverfeel::IsRound(boltbrass::kLooseFirst + boltbrass::kCase) && !leverfeel::IsRound(boltbrass::kLooseFirst + boltbrass::kLive),
           "R1b", "nothing for any other draw; its loose kinds none of leverfeel's");
}

void R2(const Rifle& g) {
    Play p(g, 1, 3, 0);
    const turnbolt::Gun& b = *g.gun->bolt;
    float at[3];
    const auto on = [&] { return boltbrass::OnBolt(turnbolt::Now()); };
    bool ok = on() == boltbrass::kNone && p.Fire() && on() == boltbrass::kNone;
    p.TakeKnob(false);
    p.Turn(0.0f, b.lift + 0.05f, 10, 0.0f);
    ok = ok && on() == boltbrass::kNone;
    p.Knob(b.lift, 0.05f, at), p.HandTo(at, 6);
    const bool drawn = on() == boltbrass::kCase;
    p.Knob(b.lift, b.travel + 0.006f, at), p.HandTo(at, 6);
    const bool next = on() == boltbrass::kLive && p.thrownFired == 1;
    p.Knob(b.lift, 0.03f, at), p.HandTo(at, 6);
    const bool in = on() == boltbrass::kLive;
    p.Knob(b.lift, -0.004f, at), p.HandTo(at, 6);
    p.Turn(b.lift, -0.05f, 10, 0.0f), p.LetGo();
    const bool shut = on() == boltbrass::kNone && turnbolt::Now().canFire;
    p.Fire(), p.Work(false), p.Fire();  // (its last)
    p.TakeKnob(false);
    p.Turn(0.0f, b.lift + 0.05f, 10, 0.0f);
    p.Knob(b.lift, b.travel + 0.006f, at), p.HandTo(at, 10);
    const bool empty = on() == boltbrass::kNone && p.thrownFired == 3;
    CheckF(ok && drawn && next && in && shut && empty, "R2", "home nothing %d; drawn back the case on its face %d, at its stop the next round %d, forward with it %d, home nothing %d; the magazine empty, none %d",
           ok, drawn, next, in, shut, empty);
    float m[12];
    boltbrass::OnFace(0.02f, m);
    CheckF(std::fabs(m[11] - (boltbrass::kFace - 0.02f)) < 1e-6f && boltbrass::kThrown[0] < -1.0f && boltbrass::kThrown[1] > 0.0f, "R2b",
           "on the bolt's face in the bore's line, thrown to the gun's right and up");
}

void X1() {
    using boltplay::HoldWorksIt;
    constexpr int kTen = 10, kFloor = leverfeel::kFloor;
    turnbolt::Reset(turnbolt::Chamber::kEmpty);
    boltplay::Play p;
    boltplay::In in;
    in.dt = 1.0f / 72.0f, in.gun = &bolt40::kBolt, in.firing = 0x1000, in.counted = true, in.loaded = kTen + 1;
    boltplay::See(p, in);
    const bool ready = turnbolt::Now().canFire;
    in.loaded = kTen;
    const bool shot = boltplay::See(p, in) == boltplay::Seen::kShot && !turnbolt::Now().canFire;
    const auto chamber = [] { return turnbolt::Now().chamber == turnbolt::Chamber::kLive ? 1 : 0; };
    const bool works = HoldWorksIt(chamber(), false, in.loaded, kFloor, 40, 0, kTen);
    boltplay::Chambered(p, false, true);
    const bool fires = turnbolt::Now().canFire && !HoldWorksIt(chamber(), false, in.loaded, kFloor, 40, 0, kTen);  // (and a second hold does nothing more)
    const bool others = HoldWorksIt(0, false, 6, kFloor, 0, 0, kTen) && HoldWorksIt(0, false, 9, kFloor, 40, 1, kTen) &&  // (no round spare; one of its rounds out of the game's count)
                        !HoldWorksIt(0, false, 6, kFloor, 40, 0, kTen) && !HoldWorksIt(0, true, kTen, kFloor, 40, 0, kTen) && !HoldWorksIt(0, false, kFloor, kFloor, 0, 0, kTen) &&
                        !HoldWorksIt(-1, false, kTen, kFloor, 40, 0, kTen) && !HoldWorksIt(0, false, kTen, kFloor, 40, 0, 0);
    const std::string src = OwnFolder() + "\\src\\", input = ReadText(src + "input.cpp"), ammo = ReadText(src + "ammo.cpp");
    if (input.empty()) {
        CheckF(ready && shot && works && fires && others, "X1", "the magazine button held: %d %d %d %d %d (no sources beside this program: its place in play not looked at)", ready, shot, works, fires, others);
        return;
    }
    const size_t tube = input.find("hands::TubeInHand() && ammo::TubePumpFull() && pickups::GameWouldTake() == 0"), hold = input.find("pickups::GameWouldTake() == 0 && ammo::BoltByHold()"),
                 game = input.find("        ammo::HeldPress();\n");
    const bool wired = tube != std::string::npos && hold != std::string::npos && game != std::string::npos && tube < hold && hold < game &&
                       Has(ammo, "!boltplay::HoldWorksIt(hands::HeldBoltChamber(), skin::MagazineOut(), loaded, leverfeel::kFloor, spare, g_guns[firing].hidden, TableCapacity())");
    CheckF(ready && shot && works && fires && others && wired, "X1",
           "the magazine button held: a full rifle ready %d, its first shot leaves the case %d, the hold works the bolt %d, it fires again %d, the other cases %d; asked before the game's own reload %d", ready,
           shot, works, fires, others, wired);
}

void S1() {
    const std::string src = OwnFolder() + "\\src\\", skin = ReadText(src + "skin.cpp"), hands = ReadText(src + "hands.cpp"), run = ReadText(src + "boltrun.h"),
                      input = ReadText(src + "input.cpp"), ammo = ReadText(src + "ammo.cpp");
    if (skin.empty()) {
        Skip("S1", "no sources beside this program's build folder");
        return;
    }
    const bool word = Has(skin, "if (boltByHand.Take(line))") && Has(skin, "boltByHand.Apply(") && Has(skin, "bolt40::Words{}.Apply(");
    const bool row = Has(skin, "constexpr HeldMagBones kM40a5Bones{") && Has(skin, "&kM40a5Bones, m40a5rows::kDepth");
    // Every place in play that asks a row for its magazine asks MagOf (the word), but for the tables' own checks.
    size_t direct = 0;
    for (size_t at = skin.find("HeldKindNow().mag"); at != std::string::npos; at = skin.find("HeldKindNow().mag", at + 5))
        ++direct;
    const bool gate = Has(skin, "return kind.optIn == m40a5rows::kOptIn && !bolt40::On() ? nullptr : kind.mag;") && direct == 0;
    const bool count = Has(hands, "BoltSee(magGun, dryFiring") && Has(run, "boltplay::See(g_boltPlay, in)") && Has(hands, "hf.boltRounds = boltplay::Magazine(") &&
                       hands.find("BoltSee(magGun, dryFiring") < hands.find("// weapon.txt \"racklive\": with the magazine out the last round there was");
    const bool trigger = Has(input, "if (const char* why = hands::HeldBoltWhy())") && Has(input, "!g_fireHeldOff && hands::HeldBoltWhy()") && Has(input, "hands::HeldBoltWaits()");
    const bool quiet = Has(ammo, "    UpdateBoltMode();\n") && Has(ammo, "const bool quiet = bolt40::Quiet() && m40a5rows::On();");
    // Another gun's reload and a gun the game gave leave its bolt alone (B8's rule, asked with the gun in the hands).
    const bool leaves = Has(hands, "hands::HeldChambered(false, true);  // (a gun the game gave") && Has(hands, "    BoltChambered(newLife, swapped);\n") &&
                        Has(run, "boltplay::Chambered(g_boltPlay, newLife, !swapped && HeldBoltNow());") && Has(ammo, "                hands::HeldChambered(false);\n");
    const bool heard = Has(run, "boltcues::Step(g_boltCues, *magGun->bolt, b.lift, b.back)") && Has(run, "boltcues::Arm(g_boltCues, *magGun->bolt, b.lift, b.back)") &&
                       run.find("PlayGunsOwn") == std::string::npos;
    const std::string cuts = ReadText(OwnFolder() + "\\tools\\gamesounds.cpp");
    int clips = 0;
    for (const char* c : {"{\"bolt_up\", \"m40a5\"", "{\"bolt_back\", \"m40a5\"", "{\"bolt_fwd\", \"m40a5\"", "{\"bolt_down\", \"m40a5\"", "{\"mag_out\", \"m40a5\"", "{\"mag_in\", \"m40a5\""})
        clips += Has(cuts, c);
    for (const char* c : {"\"bolt_up\", \"lever\"", "\"bolt_back\", \"lever\"", "\"bolt_fwd\", \"bolt\"", "\"bolt_down\", \"notch\""})
        clips += Has(run, (std::string("BoltClip(") + c + ", When::kDrawn);").c_str()) && Has(run, (std::string("BoltClip(") + c + ", When::kAtEnd);").c_str());
    CheckF(leaves && heard, "S2", "in the sources: another gun's reload leaves its bolt alone %d; its sounds and knocks by boltcues.h %d", leaves, heard);
    CheckF(word && row && gate && count && trigger && quiet && clips == 10, "S1",
           "in the sources: its word %d, its row %d, the row's magazine only with the word %d (%zu asked past it), its chamber by the count %d, its trigger held off %d, the game's cycle's "
           "switch %d, its sounds cut and played %d of 10",
           word, row, gate, direct, count, trigger, quiet, clips);
}

}  // namespace

int Run() {
    using namespace m40a5rows;
    Rifle g{kName, kShape, "m40a5rows", "M40A5", &bolt40::kMag, kBody, 4, kFrameBone, kBoltBone, kMagBone,
            {bolt40::kRest[0], bolt40::kRest[1], bolt40::kRest[2]}, {0.0f, 0.0702f, 0.3781f},  // (its magazine's bone at rest)
            {bolt40::kBoxMin[0], bolt40::kBoxMin[1], bolt40::kBoxMin[2]}, {bolt40::kBoxMax[0], bolt40::kBoxMax[1], bolt40::kBoxMax[2]},
            {kRightPalm[0], kRightPalm[1], kRightPalm[2]}, {kLeftPalm[0], kLeftPalm[1], kLeftPalm[2]}, kRoundsChambered, {}};
    // (Every hand it has: the magazine's, and each hand's on the knob, turned down and up.)
    const handmag::Gun& m = bolt40::kMag;
    g.tables.push_back({"the magazine", m.hold, m.fingers});
    if (m.leverHold)
        g.tables.push_back({"the left on the knob", m.leverHold, m.leverFingers});
    if (m.rightLever[0].hold)
        g.tables.push_back({"the right on the knob", m.rightLever[0].hold, m.rightLever[0].fingers});
    if (m.leverUnderHold)
        g.tables.push_back({"the left from under", m.leverUnderHold, m.leverUnderFingers});
    for (const handmag::LeverHand* hand : m.boltTurned)
        for (int i = 0; hand && i < handmag::kBoltTurned; ++i)
            g.tables.push_back({"turned", hand[i].hold, hand[i].fingers});
    leverfeel::g_rackLive = true;
    const std::string clips = ClipsFolder();
    T1(g);
    T2(g);
    W1();
    M1(g, clips);
    C1(g, clips);
    C2(g, clips);
    Bolt(g);
    Q1(g);
    Q2(g);
    G1();
    G2();
    R1(clips);
    R2(g);
    X1();
    S1();
    return Totals("bolt40test");
}

}  // namespace longrifle

int main() {
    return longrifle::Run();
}
