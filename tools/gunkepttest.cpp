// The gun kept in the right hand while the left holds a grenade (src/gunkept.h, #120), frame by frame at 72 a second, and that the hands use it.
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>

#include "../src/grasp.h"
#include "../src/gunkept.h"

namespace {
int g_failed = 0, g_checks = 0;
void Check(bool good, const char* what) {
    ++g_checks;
    if (!good)
        ++g_failed;
    printf("%s %s\n", good ? "ok  " : "FAIL", what);
}
constexpr float kFrame = 1.0f / 72.0f;
constexpr int kGrenade = 6;
bool g_stowed = false, g_asked = false;

// Frames of one state; true if every one of them gave want.
bool Run(gunkept::Kept& k, float seconds, bool holding, int hand, bool gripped, bool gunInRight, int slot, int want, bool valid = true) {
    bool good = true;
    for (float t = 0.0f; t < seconds; t += kFrame)
        good = k.Update({kFrame, valid, holding, hand, gripped, gunInRight, g_stowed, g_asked, slot}) == want && good;
    return good;
}
std::string Text(const char* path) {
    std::ifstream in(path, std::ios::binary);
    std::string s((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    std::erase(s, '\r');
    return s;
}
}  // namespace

int main() {
    for (const int gun : {0, 1}) {
        gunkept::Kept k;
        bool good = Run(k, 0.5f, false, 0, true, true, gun, -1);
        good = Run(k, 0.25f, true, 0, true, true, gun, -1) && good;
        Check(good, gun ? "K1 the pistol: the game's own draw till the grenade is its weapon" : "K1 the rifle: the game's own draw till the grenade is its weapon");
        Check(Run(k, 5.0f, true, 0, true, false, kGrenade, gun), "K1 the grenade the game's weapon: in the right hand all the while it's held");
        Check(Run(k, 1.4f, false, 0, true, false, kGrenade, gun), "K1 thrown, the game still with the grenade: in the right hand till the gun is back");
        Check(Run(k, 1.0f, false, 0, true, true, gun, -1), "K1 the game's own gun back: its own draw");
        Check(Run(k, 1.0f, false, 0, true, true, kGrenade, -1), "K1 a grenade by its key afterwards, none in a hand: not kept");
    }
    {
        gunkept::Kept k;
        Run(k, 0.25f, true, 0, true, true, 0, -1);
        Run(k, 1.0f, true, 0, true, false, kGrenade, 0);
        Check(Run(k, 0.5f, true, 0, false, false, kGrenade, 0) && Run(k, 1.0f, true, 0, true, false, kGrenade, 0) && Run(k, 0.5f, true, 0, false, false, kGrenade, 0) &&
                  Run(k, 1.0f, true, 0, true, false, kGrenade, 0), "K2 the hand opened and closed again, as for the pin: kept");
        Run(k, gunkept::kOpenSeconds + 0.05f, true, 0, false, false, kGrenade, 0);
        Check(Run(k, 1.0f, true, 0, false, false, kGrenade, -1), "K2 the hand left open: let go of, to the sling");
        Check(Run(k, 1.0f, true, 0, true, false, kGrenade, -1), "K2 ... and a grip closed again on nothing brings no gun");
    }
    {
        gunkept::Kept k;
        Check(Run(k, 2.0f, true, 1, true, false, 0, -1) && Run(k, 2.0f, true, 1, true, false, kGrenade, -1), "K3 the grenade in the right hand: never a gun in it too");
        gunkept::Kept l;
        Check(Run(l, 0.25f, true, 0, false, false, 0, -1) && Run(l, 2.0f, true, 0, true, false, kGrenade, -1), "K3 the gun on the sling as the grenade was taken: stays there");
        gunkept::Kept m;
        Check(Run(m, 0.25f, true, 0, true, true, 5, -1) && Run(m, 2.0f, true, 0, true, true, kGrenade, -1), "K3 a gadget, not a gun, in the right hand: nothing kept");
        gunkept::Kept n;
        Check(Run(n, 2.0f, true, 0, true, true, kGrenade, -1), "K3 the grenade already the game's weapon as it's taken: no gun known, none shown");
    }
    {
        gunkept::Kept k;
        Run(k, 0.25f, true, 0, true, true, 0, -1);
        Run(k, 1.0f, true, 0, true, false, kGrenade, 0);
        Run(k, 0.5f, false, 0, true, false, kGrenade, 0);
        Check(Run(k, 3.0f, true, 0, true, false, kGrenade, 0), "K4 a second grenade before the gun was back: still in the hand");
        Check(Run(k, gunkept::kBackSeconds - 0.1f, false, 0, true, false, kGrenade, 0) && (Run(k, 0.2f, false, 0, true, false, kGrenade, 0), true) &&
                  Run(k, 1.0f, false, 0, true, false, kGrenade, -1), "K4 the gun never back: given up after kBackSeconds");
    }
    {
        gunkept::Kept k;
        Run(k, 0.25f, true, 0, true, true, 0, -1);
        Run(k, 1.0f, true, 0, true, false, kGrenade, 0);
        Check(Run(k, kFrame, true, 0, true, false, kGrenade, -1, false) && Run(k, 1.0f, true, 0, true, false, kGrenade, -1), "K5 a death or the hands not seen: over, and not begun again mid-hold");
    }
    {
        gunkept::Kept k;
        Run(k, 0.1f, true, 0, true, true, 0, -1);
        Check(Run(k, 0.2f, false, 0, true, true, 0, -1) && Run(k, 0.8f, false, 0, true, false, kGrenade, 0) && Run(k, 1.0f, false, 0, true, true, 0, -1) && Run(k, 1.0f, false, 0, true, true, kGrenade, -1),
              "K6 put back before the game had it out, the game bringing it out late: the gun in the hand till its own draw");
    }
    {
        gunkept::Kept k;
        Run(k, 0.25f, true, 0, true, true, 0, -1);
        Run(k, 1.0f, true, 0, true, false, kGrenade, 0);
        Run(k, 0.5f, true, 0, false, false, kGrenade, 0);
        bool good = k.LetGo() < 0;
        Run(k, 0.5f, true, 0, false, false, kGrenade, 0);
        good = good && k.LetGo() == 0;
        Run(k, 6.0f, true, 0, true, false, kGrenade, -1);  // (closed again on nothing, the hold going on)
        good = good && k.LetGo() == 0;
        Run(k, 1.5f, false, 0, true, false, kGrenade, -1);
        Run(k, 0.1f, false, 0, true, true, 0, -1);
        good = good && k.LetGo() == 0;
        Run(k, 1.0f, true, 0, true, true, kGrenade, -1);  // (a second grenade before the hands heard of it)
        good = good && k.LetGo() == 0;
        g_stowed = true;
        Run(k, kFrame, false, 0, true, false, 0, -1);
        g_stowed = false;
        Check(good && k.LetGo() < 0, "K8 let go of during the hold: remembered till the hands have put the gun away, a hand closed again or not");
        Run(k, 0.25f, true, 0, true, true, 0, -1);
        Run(k, 1.0f, true, 0, true, false, kGrenade, 0);
        Run(k, 1.0f, true, 0, false, false, kGrenade, 0);
        good = k.LetGo() == 0;
        Run(k, gunkept::kBackSeconds + 0.1f, false, 0, false, false, kGrenade, -1);
        Check(good && k.LetGo() < 0, "K8 ... and no longer than kBackSeconds after the hold, should the gun never come back");
        Run(k, 0.25f, true, 0, true, true, 0, -1);
        Run(k, 1.0f, true, 0, true, false, kGrenade, 0);
        Run(k, 1.0f, false, 0, true, false, kGrenade, 0);
        Check(k.LetGo() < 0, "K8 held all the while: no let-go told");
    }
    for (const int gun : {0, 1}) {
        gunkept::Kept k;
        Run(k, 0.25f, true, 0, true, true, gun, -1);
        Run(k, 1.0f, true, 0, true, false, kGrenade, gun);
        Run(k, 1.0f, true, 0, false, false, kGrenade, gun);
        bool good = k.LetGo() == gun;
        g_stowed = true;
        Run(k, 0.2f, true, 0, false, false, 1 - gun, -1);  // (the other gun put away: says nothing of this one)
        g_stowed = false;
        good = good && k.LetGo() == gun;
        g_asked = true;
        Run(k, kFrame, true, 0, true, false, kGrenade, -1);
        g_asked = false;
        Check(good && k.LetGo() < 0, gun ? "K8 the pistol's let-go is the pistol's alone; asked for again during the hold: forgotten, not put away"
                                         : "K8 the rifle's let-go is the rifle's alone; asked for again during the hold: forgotten, not put away");
    }
    for (const float squeeze : {0.0f, 1.0f}) {
        // hands.cpp's grasp as it is after a grenade: asleep through it (cleared every frame), then its first frame awake with the gun.
        grasp::State s;
        grasp::Frame f;
        f.dt = kFrame;
        f.haveGun = true;
        const float unit[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
        std::memcpy(f.gunRoom, unit, sizeof(unit));
        for (auto& h : f.hand) {
            h.tracked = h.own = h.read = true;
            std::memcpy(h.pose, unit, sizeof(unit));
        }
        f.hand[1].squeeze = squeeze;
        f.enabled = false;
        for (int i = 0; i < 10; ++i)
            grasp::Update(f, s);
        f.enabled = true;
        const grasp::State asleep = s;
        grasp::State untold = asleep;
        f.stowSide = -1;
        for (int i = 0; i < 30; ++i)
            grasp::Update(f, untold);
        f.stowSide = 1;
        const grasp::Result r = grasp::Update(f, s);
        bool good = untold.holder == grasp::Holder::kHeld && r.stowed == 1 && s.holder == grasp::Holder::kStowed;
        f.stowSide = -1;
        for (int i = 0; i < 72; ++i)
            grasp::Update(f, s);
        Check(good && s.holder == grasp::Holder::kStowed, squeeze > 0.5f ? "K9 the real grasp, just awake, the hand closed on nothing: told, the gun is put away and stays there (untold it's in the hand)"
                                                                         : "K9 the real grasp, just awake, the hand open: told, the gun is put away and stays there (untold it's in the hand)");
    }
    const std::string grenades = Text("src/hands_grenades.inl"), hangs = Text("src/hands_hangs.inl"), cmake = Text("src/hands.cpp");
    Check(grenades.find("g_gunKept.Update(") != std::string::npos && hangs.find("g_gunKeptSlot == slot") != std::string::npos &&
              Text("src/togetherdraw.cpp").find("hands::GunAsked();") != std::string::npos && hangs.find("g_gunKept.LetGo() == slot)") != std::string::npos &&
              hangs.find("st.hung = hang && !atKept;") != std::string::npos && grenades.find("GunKeptStep(seconds, true, r.hand, f.gunGrip);") != std::string::npos &&
              cmake.find("#include \"gunkept.h\"") != std::string::npos && cmake.find("if (togetherPrimary && g_gunKept.LetGo() == togetherSlot && f.enabled") != std::string::npos, "K7 the grenade's step steps it, the hung guns' reads it; the hand's own grip, not the one frozen through a hold (r.gunBusy); in the hand isn't on the body");
    printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed;
}
