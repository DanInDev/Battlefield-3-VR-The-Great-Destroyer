// The medic bag and the ammo box let go of by hand (src/bagthrow.h, #97; gadgetrules' LetGoBag): held while the grip is, thrown at the hand's speed,
// let go at the hand when slow, put back at its own place, nothing thrown from a stale pose. At 90 Hz in room metres, as grenadehandstest.
// Each check prints PASS or FAIL; the exit code is the number failed.
//   1  held: a bag coming into a hand whose grip is closed (drawn with it held) is held; a grip closed later is; an open hand with a bag holds nothing
//   2  thrown: a swing at 4 m/s then the fingers open leaves at that speed (5 percent) along the swing; a hand stopped 0.1 s before still throws
//   3  slow: a let-go at 0.5 m/s is "let go at the hand", at the hand's place
//   4  put back: the grip opened 10 cm from its place puts it back, 30 cm away doesn't
//   5  lost: tracking lost while held says so and throws nothing; a bag gone (thrown, a key) ends the hold, nothing after
//   6  the names: the told slots' blueprints for the two bags, nothing for the others
// Usage: bagthrowtest

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

#include "../src/bagthrow.h"

namespace {

using bagthrow::Event;
using bagthrow::V3;

int g_failed = 0, g_counted = 0;
void Check(bool ok, const char* fmt, ...) {
    char text[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    printf("  %s  %s\n", ok ? "PASS" : "FAIL", text);
    ++g_counted;
    g_failed += !ok;
}

float Length(V3 v) { return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z); }

constexpr float kStep = 1.0f / 90.0f;
const V3 kPlace{0.20f, 1.50f, 0.15f};  // the right shoulder, behind the eyes

bagthrow::Frame At(V3 hand, bool grip, bool bag = true) {
    bagthrow::Frame f;
    f.seconds = kStep;
    f.bagInHand = bag;
    f.handValid = true;
    f.hand = hand;
    f.grip = grip;
    f.place = kPlace;
    return f;
}

// Held at start, moved along dir at speed for seconds, then stopped for still seconds, then opened: the let-go's result.
bagthrow::Result Swing(bagthrow::Hand& h, V3 start, V3 dir, float speed, float seconds, float still) {
    V3 at = start;
    h.Update(At(at, true));
    for (float t = 0.0f; t < seconds; t += kStep) {
        at = {at.x + dir.x * speed * kStep, at.y + dir.y * speed * kStep, at.z + dir.z * speed * kStep};
        h.Update(At(at, true));
    }
    for (float t = 0.0f; t < still; t += kStep)
        h.Update(At(at, true));
    return h.Update(At(at, false));
}

void Held() {
    printf("1  held\n");
    bagthrow::Hand a;
    a.Update(At({0.3f, 1.2f, -0.3f}, true, false));
    const bagthrow::Result r = a.Update(At({0.3f, 1.2f, -0.3f}, true, true));
    Check(r.event == Event::Held && a.Holding(), "drawn with the grip held: held as it comes into the hand");
    bagthrow::Hand b;
    b.Update(At({0.3f, 1.2f, -0.3f}, false));
    Check(!b.Holding(), "a bag in an open hand: nothing held");
    Check(b.Update(At({0.3f, 1.2f, -0.3f}, true)).event == Event::Held, "the grip closed on it later: held");
    bagthrow::Hand c;
    c.Update(At({0.3f, 1.2f, -0.3f}, true, false));
    Check(!c.Update(At({0.3f, 1.2f, -0.3f}, true, false)).holding, "a closed grip and no bag: nothing held");
}

void Thrown() {
    printf("2  thrown\n");
    bagthrow::Hand h;
    const V3 dir{0.0f, 0.6f, -0.8f};
    const bagthrow::Result r = Swing(h, {0.3f, 1.1f, -0.2f}, dir, 4.0f, 0.3f, 0.0f);
    const float s = Length(r.velocity);
    const float along = (r.velocity.x * dir.x + r.velocity.y * dir.y + r.velocity.z * dir.z) / (s > 0 ? s : 1);
    Check(r.event == Event::Thrown && std::fabs(s - 4.0f) < 0.2f && along > 0.99f, "a 4 m/s swing let go: thrown at %.2f m/s along it (%.3f)", s, along);
    bagthrow::Hand k;
    const bagthrow::Result late = Swing(k, {0.3f, 1.1f, -0.2f}, dir, 4.0f, 0.3f, 0.1f);
    Check(late.event == Event::Thrown && Length(late.velocity) > 3.8f, "stopped 0.1 s before the fingers open: still thrown (%.2f m/s)", Length(late.velocity));
    bagthrow::Hand o;
    const bagthrow::Result old = Swing(o, {0.3f, 1.1f, -0.2f}, dir, 4.0f, 0.3f, 0.3f);
    Check(old.event == Event::Dropped, "stopped 0.3 s before: let go at the hand (%s)", bagthrow::EventName(old.event));
    Check(!h.Holding(), "the hand empty after");
}

void Slow() {
    printf("3  slow\n");
    bagthrow::Hand h;
    const V3 start{0.3f, 1.1f, -0.4f};
    const bagthrow::Result r = Swing(h, start, {1.0f, 0.0f, 0.0f}, 0.5f, 0.3f, 0.0f);
    Check(r.event == Event::Dropped && Length(r.velocity) < 0.6f && std::fabs(r.position.x - (start.x + 0.15f)) < 0.02f,
          "a 0.5 m/s let-go: at the hand (%.2f m/s, x %.3f)", Length(r.velocity), r.position.x);
}

void PutBack() {
    printf("4  put back\n");
    bagthrow::Hand h;
    h.Update(At({kPlace.x, kPlace.y - 0.10f, kPlace.z}, true));
    Check(h.Update(At({kPlace.x, kPlace.y - 0.10f, kPlace.z}, false)).event == Event::PutBack, "opened 10 cm from its place: put back");
    bagthrow::Hand far;
    far.Update(At({kPlace.x, kPlace.y - 0.30f, kPlace.z}, true));
    Check(far.Update(At({kPlace.x, kPlace.y - 0.30f, kPlace.z}, false)).event == Event::Dropped, "30 cm away: not put back");
}

void Lost() {
    printf("5  lost\n");
    bagthrow::Hand h;
    h.Update(At({0.3f, 1.1f, -0.2f}, true));
    bagthrow::Frame f = At({0.3f, 1.1f, -0.2f}, true);
    f.handValid = false;
    const bagthrow::Result r = h.Update(f);
    Check(r.event == Event::Lost && !h.Holding(), "tracking lost while held: lost, nothing thrown");
    Check(h.Update(At({0.3f, 1.1f, -0.2f}, false)).event == Event::None, "the grip opened after: nothing");
    bagthrow::Hand g;
    g.Update(At({0.3f, 1.1f, -0.2f}, true));
    Check(g.Update(At({0.3f, 1.1f, -0.2f}, true, false)).event == Event::None && !g.Holding(), "the bag gone while held: the hold ends");
    Check(g.Update(At({0.3f, 1.1f, -0.2f}, false, false)).event == Event::None, "its grip opened after: nothing thrown");
}

void Names() {
    printf("6  the names\n");
    Check(bagthrow::GadgetOf("Weapons/Gadgets/Medicbag/MedicBag") == 1 && bagthrow::GadgetOf("Weapons/Gadgets/Ammobag/Ammobag") == 2 &&
              bagthrow::GadgetOf("Weapons/Gadgets/C4/C4") == 3 && bagthrow::GadgetOf("Weapons/Gadgets/Claymore/Claymore") == 4 &&
              bagthrow::GadgetOf("Weapons/Gadgets/M15/M15") == 5 && bagthrow::GadgetOf("Weapons/Gadgets/T-UGS/T-UGS") == 6 &&
              bagthrow::GadgetOf("Weapons/Gadgets/RadioBeacon/Radio_Beacon") == 7 && bagthrow::GadgetOf("Weapons/Gadgets/M224/M224") == 8 &&
              bagthrow::GadgetOf("Weapons/Gadgets/M224/M224_SPOnly") == 0,
          "the medic bag 1, the ammo box 2, C4 3, the claymore 4, the M15 5, the T-UGS 6, the radio beacon 7, the mortar 8 (the campaign's none)");
    {
        // The server's list in the same order: the kind sent is its place in it.
        std::ifstream in("server/mods/bfvr-sync/ext/Server/grenadethrow.lua", std::ios::binary);
        const std::string lua((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        size_t at = lua.find("local bags = {");
        bool same = at != std::string::npos;
        for (int k = 1; same && k < bagthrow::kKinds && bagthrow::WrittenByServer(k); ++k) {
            const size_t name = lua.find("name = '", at), end = name == std::string::npos ? name : lua.find('\'', name + 8);
            same = end != std::string::npos && bagthrow::GadgetOf(("Weapons/" + lua.substr(name + 8, end - name - 8)).c_str()) == k &&
                   lua.find(std::string("what = '") + bagthrow::NameOf(k) + "'", name) < lua.find('\n', name);
            at = end;
        }
        Check(same, "grenadethrow.lua's bags[] has the same kinds in the same order, by the same names");
    }
    Check(!bagthrow::GadgetOf("Weapons/M67/M67") && !bagthrow::GadgetOf("Weapons/Gadgets/Defibrillator/Defibrillator") && !bagthrow::GadgetOf(nullptr) &&
              !bagthrow::GadgetOf("") && !bagthrow::GadgetOf("Weapons/Gadgets/MAV/MAV"),
          "the M67, the defibrillator, the MAV, none: 0");
    Check(bagthrow::SetDown(4) && bagthrow::SetDown(5) && bagthrow::SetDown(6) && bagthrow::SetDown(7) && bagthrow::SetDown(8) && !bagthrow::SetDown(1) && !bagthrow::SetDown(3) &&
              std::string(bagthrow::NameOf(3)) == "the C4" && std::string(bagthrow::NameOf(9)) == "nothing",
          "the mines set down, never thrown; C4 and the bags thrown; the names");
    Check(!bagthrow::WrittenByServer(8) && bagthrow::WrittenByServer(0) && bagthrow::WrittenByServer(1) && bagthrow::WrittenByServer(3) && bagthrow::WrittenByServer(7),
          "the mortar alone has no shot for the server to write");
    Check(bagthrow::ThrownByAim(3) && !bagthrow::ThrownByAim(0) && !bagthrow::ThrownByAim(1) && !bagthrow::ThrownByAim(2) && !bagthrow::ThrownByAim(4) &&
              !bagthrow::ThrownByAim(5),
          "C4 alone leaves the hand by the game's aim button (its fire is the detonator's); the M67, the bags and the mines by fire");
}

}  // namespace

int main() {
    Held();
    Thrown();
    Slow();
    PutBack();
    Lost();
    Names();
    printf("%d of %d passed\n", g_counted - g_failed, g_counted);
    return g_failed;
}
