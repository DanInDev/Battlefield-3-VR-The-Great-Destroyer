// The GP-30 under a rifle reloaded by hand (src/gp30.h over src/m320.cpp, as hands.cpp runs it), without the game: its places against its mesh as measured
// (docs/research/mp-weapons.md), then a round from the belly in at the muzzle, by either hand, let go of, taken back out, and the belly's two claims.
//   1  the round seated: the module's place for it is the game's, its base in the barrel, its nose 8 mm out of the muzzle
//   2  the trigger where the M320's is under the finger
//   3  a round loaded at first sight: ready; fired: the barrel empty (no case), the belly the launcher's
//   4  empty at first sight: the belly gives a round; the rifle's magazine out after that: the belly is the rifle's
//   5  a round from the belly in at the muzzle and pushed home, by the left and by the right: counted once, then ready
//   6  the same the wrong way round (nose first), and from behind the launcher: never in
//   7  let go of part way: muzzle up it slides home and counts, muzzle down it slides out and falls, level it stays and is taken again
//   8  home it stays, muzzle down and jabbed; its nose squeezed takes nothing
//   9  its trigger pulled empty: a dry pull, nothing unlatched; back on the M320: as the M320 is
//  10  let go of in the air: it falls, a live round, never counted
//  11  a new kit's round with one part way in: loaded, ready; one home the server never counts: empty again, the belly's a round
// Usage: gp30test   The exit code is the number of failed checks.
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>

#include "../src/gp30.h"

namespace {
int g_failed = 0, g_checks = 0;
void Check(bool ok, const char* format, ...) {
    ++g_checks, g_failed += !ok;
    char text[400];
    va_list args;
    va_start(args, format);
    std::vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    std::printf("%s  %s\n", ok ? "PASS" : "FAIL", text);
}
void At(const float* m, float x, float y, float z, float* out) {
    for (int i = 0; i < 3; ++i)
        out[i] = m[i * 4] * x + m[i * 4 + 1] * y + m[i * 4 + 2] * z + m[i * 4 + 3];
}
bool Near(float a, float b, float by) { return std::fabs(a - b) <= by; }

struct Sim {
    m320::Frame f;
    m320::Result r;
    bool muzzle = true, counts = true;
    int loaded = 0, spare = 3, seated = 0, unload = 0, took = 0, drops = 0, liveDrops = 0, dry = 0, released = 0, entered = 0;
    explicit Sim(int in, int hand = 0) : loaded(in) {
        m320::Clear();
        const float identity[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
        std::memcpy(f.headPose, identity, sizeof(identity));
        f.active = f.haveGunRoom = f.haveBody = true;
        f.gunHand = hand == 0 ? 1 : 0;
        f.neck[1] = -0.1f;
        for (m320::HandIn& h : f.hand)
            Away(h);
        Tilt(0.0f);
        Run(3);
    }
    static void Away(m320::HandIn& h) {
        const float at[12] = {1, 0, 0, -3, 0, 1, 0, -3, 0, 0, 1, 0};
        std::memcpy(h.glove, at, sizeof(at));
        h.gripRoom[0] = -3.0f, h.gripRoom[1] = -3.0f, h.tracked = true;
        h.forceBelly = false;
    }
    // The gun ahead of the chest, its muzzle this far up (its z to the view's -z, its x to the view's -x).
    void Tilt(float degrees) {
        const float a = degrees * 3.14159265f / 180.0f, c = std::cos(a), s = std::sin(a);
        const float pose[12] = {-1, 0, 0, 0.1f, 0, c, s, -0.2f, 0, s, -c, -0.1f};
        std::memcpy(f.gunPose, pose, sizeof(pose));
        std::memcpy(f.gunRoom, pose, sizeof(pose));
    }
    void Step() {
        f.dt = 1.0f / 72.0f;
        f.loaded = loaded >= 1, f.spare = spare >= 1;
        m320::Frame given = f;
        if (muzzle)
            gp30::In(given);
        r = m320::Update(given);
        if (m320::AtMuzzle())
            gp30::Out(r);
        f.releasePress = false;
        seated += r.seated, unload += r.unload, took += r.took, drops += r.drop, liveDrops += r.drop && r.dropLive, dry += r.dryPull, released += r.released, entered += r.entered;
        if (r.seated && counts)
            ++loaded, --spare;
        if (r.unload)
            --loaded, ++spare;
    }
    void Run(int frames) {
        for (int i = 0; i < frames; ++i)
            Step();
    }
    // The hand with the round it carries `out` metres from home along the barrel (turned: the other way round).
    void Hand(int side, float out, bool turned = false) {
        float line[12], space[12], view[12];
        m320::RoundOnLine(0.0f, out, line);
        if (turned) {
            const float flip[12] = {-1, 0, 0, 0.0006f, 0, 1, 0, 0.0f, 0, 0, -1, 0.66f};
            gp30::Compose(line, flip, line);
        }
        gp30::Compose(gp30::kModule, line, space);
        gp30::Compose(f.gunPose, space, view);
        m320::DrawnGloveFor(m320::Hold::kCarry, side, view, f.hand[side].glove);
    }
    void Squeeze(int side, float v) { f.hand[side].squeeze = v; }
    void FromBelly(int side) {
        Away(f.hand[side]);
        f.hand[side].forceBelly = true;
        Squeeze(side, 0.0f), Run(3);
        Squeeze(side, 1.0f), Run(3);
        f.hand[side].forceBelly = false;
    }
    void Push(int side, float from, float to, float speed = 0.5f, bool turned = false) {
        const float step = speed / 72.0f * (to > from ? 1.0f : -1.0f);
        for (float at = from; (at - to) * step < 0.0f; at += step)
            Hand(side, at, turned), Step();
    }
};
}  // namespace

int main() {
    float held[12];
    gp30::HeldRound(held);
    m320::SetHold(m320::Hold::kCarry, held, gp30::kRoundFingers);
    {
        float line[12], space[12], body[12], bone[12], base[3], nose[3];
        m320::RoundOnLine(0.0f, 0.0f, line);
        gp30::Compose(gp30::kModule, line, space);
        gp30::Compose(gp30::kSpaceOnBody, space, body);
        gp30::RoundBone(body, bone);
        bool same = true;
        const float seat[12] = {1, 0, 0, gp30::kSeat[0], 0, 1, 0, gp30::kSeat[1], 0, 0, 1, gp30::kSeat[2]};
        for (int i = 0; i < 12; ++i)
            same = same && Near(bone[i], seat[i], 1e-5f);
        At(bone, 0, gp30::kRoundAxisY, gp30::kRoundBaseZ, base), At(bone, 0, gp30::kRoundAxisY, gp30::kRoundNoseZ, nose);
        Check(same && Near(nose[2] - gp30::kMuzzleZ, 0.0084f, 0.0005f) && base[2] < gp30::kMuzzleZ - 0.10f, "1 seated where the game has it: its nose %.1f mm out, its base %.0f mm in",
              (nose[2] - gp30::kMuzzleZ) * 1000, (gp30::kMuzzleZ - base[2]) * 1000);
        float trigger[3];
        At(gp30::kSpaceOnBody, 0.0f, -0.098f, 0.574f, trigger);
        float grip[23][12], middle[3];
        gp30::Grip(grip);
        At(grip[0], 0.5363f, 1.0976f, 0.2092f, middle);
        float m320Middle[3];
        m320::GripMiddle(m320Middle);
        const float off = std::hypot(middle[0] - m320Middle[0], middle[1] - m320Middle[1], middle[2] - m320Middle[2]);
        Check(off < 0.03f, "2 the game's hand on its grip %.0f mm from where it holds the M320's", off * 1000);
        Check(Near(trigger[1], -0.037f, 0.002f) && Near(trigger[2], 0.820f, 0.002f), "2 the M320's trigger on this one's (y %.3f, z %.3f)", trigger[1], trigger[2]);
    }
    {
        Sim s(1);
        const bool ready = s.r.fireReady && !s.r.bellyForM320 && s.r.round == m320::Round::kGame;
        s.loaded = 0;
        s.Run(2);
        Check(ready && !s.r.fireReady && s.r.bellyForM320 && s.r.wantsRound && s.r.round == m320::Round::kHidden && s.drops == 0, "3 loaded: ready; fired: empty, no case, the belly's a round");
    }
    {
        Sim s(0);
        const bool belly = s.r.bellyForM320 && s.r.wantsRound;
        s.f.rifleOpen = true;
        s.Run(2);
        const bool rifles = !s.r.bellyForM320;
        s.f.rifleOpen = false;
        s.Run(2);
        Check(belly && rifles && s.r.bellyForM320, "4 empty at first: the belly's a round; the rifle's magazine out since: the rifle's; in again: a round");
    }
    for (int side = 0; side < 2; ++side) {
        Sim s(0, side);
        s.FromBelly(side);
        const bool carried = s.took == 1 && s.r.handRound && s.r.handSide == side;
        s.Push(side, 0.25f, 0.01f);
        const bool notYet = s.entered == 1;
        s.Run(30);
        Check(carried && notYet && s.seated == 1 && s.loaded == 1 && s.unload == 0 && s.drops == 0 && s.r.fireReady && !s.r.holding,
              "5 the %s hand: from the belly in at the muzzle and home (took %d, in %d, home %d)", side ? "right" : "left", s.took, s.entered, s.seated);
    }
    {
        Sim s(0);
        s.FromBelly(0);
        s.Push(0, 0.30f, 0.02f, 0.5f, true);
        const int wrong = s.entered;
        s.Push(0, -0.40f, -0.05f);
        Check(wrong == 0 && s.entered == 0 && s.seated == 0 && s.r.handRound, "6 nose first, or from behind it: never in");
    }
    for (int way = 0; way < 3; ++way) {
        Sim s(0);
        s.FromBelly(0);
        s.Push(0, 0.25f, 0.11f);
        const bool in = s.entered == 1 && s.seated == 0;
        s.Squeeze(0, 0.0f), s.Run(2);
        Sim::Away(s.f.hand[0]);
        s.Tilt(way == 0 ? 60.0f : way == 1 ? -60.0f : 0.0f);
        s.Run(72);
        if (way == 0)
            Check(in && s.seated == 1 && s.loaded == 1 && s.drops == 0 && s.r.fireReady, "7 let go of part way, muzzle up: slides home, counted");
        else if (way == 1)
            Check(in && s.seated == 0 && s.drops == 1 && s.liveDrops == 1 && s.unload == 0 && s.r.bellyForM320, "7 ... muzzle down: slides out and falls, never counted");
        else {
            const bool stays = s.seated == 0 && s.drops == 0 && s.r.round == m320::Round::kOnGun && !s.r.fireReady;
            float round[12], view[12];
            std::memcpy(round, s.r.roundOnGun, sizeof(round));
            gp30::Compose(s.f.gunPose, round, view);
            m320::DrawnGloveFor(m320::Hold::kPinch, 0, view, s.f.hand[0].glove);
            s.Run(2);
            s.Squeeze(0, 1.0f), s.Run(3);
            Check(in && stays && s.r.handState == m320::HandState::kPinch, "7 ... level: it stays there, drawn, and a hand takes it again");
        }
    }
    {
        Sim s(1);
        s.Tilt(-80.0f);
        s.Run(144);
        const bool kept = s.drops == 0 && s.loaded == 1 && s.r.fireReady;
        s.Hand(0, 0.0f), s.Run(2);
        s.Squeeze(0, 1.0f), s.Run(10);
        Check(kept && !s.r.holding && s.unload == 0 && s.r.fireReady, "8 home it stays, muzzle down 2 s; a squeeze at its nose takes nothing");
    }
    {
        Sim s(0);
        s.f.releasePress = true;
        s.Run(2);
        const bool dry = s.dry == 1 && s.released == 0 && s.r.latched;
        s.muzzle = false;
        s.Run(2);
        s.f.releasePress = true;
        s.Run(40);
        Check(dry && s.released == 1 && s.r.barrel > 0.2f, "9 pulled empty: dry, nothing unlatched; the M320 after it opens as ever");
    }
    {
        Sim s(0);
        s.FromBelly(0);
        s.Push(0, 0.40f, 0.35f);
        s.Squeeze(0, 0.0f), s.Run(3);
        Check(s.drops == 1 && s.liveDrops == 1 && s.unload == 0 && s.seated == 0 && s.r.bellyForM320, "10 let go of in the air: it falls, never counted");
    }
    {
        Sim s(0);
        s.FromBelly(0);
        s.Push(0, 0.25f, 0.11f);
        s.Squeeze(0, 0.0f), s.Run(60);
        const bool half = s.r.content == m320::Content::kSliding;
        s.loaded = 1;
        s.Run(2);
        const bool ready = s.r.fireReady && s.r.reloaded + (s.r.content == m320::Content::kSeated) >= 1;
        Sim n(0);
        n.counts = false;
        n.FromBelly(0);
        n.Push(0, 0.25f, 0.01f);
        n.Run(100);
        const bool in = n.seated == 1 && !n.r.fireReady && !n.r.bellyForM320;
        n.Run(200);
        Check(half && ready && in && n.r.bellyForM320 && n.r.wantsRound, "11 a kit's round over one part way in: ready; one never counted: empty again after 3 s");
    }
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed;
}
