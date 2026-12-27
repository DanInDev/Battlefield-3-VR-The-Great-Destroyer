// A turn bolt by hand in the game (turnbolt.h, turnboltrows.h: the M98B, the M40A5, the SV-98; included in hands.cpp's unnamed namespace after hands_cylinder.inl, whose helpers it shares).
// Once a frame with one drawn and its bolt by hand on (skin::HeldTurnBolt): the hand not holding the gun closes on the knob (its grip or its
// trigger, within turnbolt's reach), turns it up, draws the bolt back, pushes it home and turns it down (TurnBoltFrame); the drawing's half
// (TurnBoltTargets) poses the bolt and the round at its face (skin_turnbolt.inl). For input.cpp: no shot unless the bolt is home and turned down on a
// live round, nor till the game's own cycle after the last shot is over (TurnBoltWhyNot).
//
// The count stays the game's (all three magazines go by hand, the M98B's since 2026-12-23, and their seating keeps the chamber; ammo::Get's, less its hidden round): the module's chamber follows it. A round fewer is a shot (Fire:
// the live round a fired case till the hand throws it out); a round more is the game's own reload, which ends with the bolt home on a round (Reset). A
// live round thrown out by hand is lost to nothing (the game's count keeps it: forgiving, as the M1014's double pump isn't). The magazine fed to the
// module is the count less what's in front of the bolt.
//
// weapon.txt "bolttest 1" (the bench: the stand-in holds the M98B in its right hand): a scripted left hand works one whole cycle in 3.4 s: onto the
// knob, squeezed, turned up, drawn back to the stop, pushed home, turned down, let go. Once; "bolttest 1" again runs it again (after "bolttest 0").
// "bolttest 2": the same, held at the stop 4 s (pictures of the bolt drawn back). "bolttest 3": the hand only straight back and forward, for the
// Straight Pull Bolt fitted (turnbolt.h Frame::straight).

std::atomic<int> g_boltWhyNot{0};  // 0 may fire; 1 not home and turned down on a live round; 2 the game's own cycle after the last shot not over
unsigned long long g_boltShotAt = 0;
int g_boltLoadedWas = -1;
// (How long after a magazine seated by hand (hands.cpp g_seatedAt) the count's rise is that magazine's: the server's answer rides the pose reply, well
// under a second on our server.)
constexpr unsigned long long kBoltSeatedByHandMs = 2000;
int g_boltGunHand = 1;
float g_boltTestClock = -1.0f;
int g_boltTestWas = 0;

turnbolt::Result TurnBoltFrame(const skin::HandTargets& t, const float* tracked, bool trackedLeft, bool gunLeftHands, float dt, bool* scripted,
                               float* scriptGlove) {
    *scripted = false;
    const turnboltrows::Row* row = skin::HeldTurnBolt();
    const turnbolt::Gun* gun = row ? &row->gun : nullptr;
    const char* name = row ? row->name : "";
    int loaded = 0, spare = 0;
    // (Why it's off, said as it changes while the gun is the mod's: the count above all, which it follows.)
    const char* off = !g_on ? "the hands off" : !gun ? nullptr : !t.gun ? "the gun not in the hands" : gunLeftHands ? "the gun left the hands"
                    : !ammo::Get(loaded, spare) ? "its count isn't read (the server mod's)" : nullptr;
    static const char* s_offSaid = nullptr;
    static const turnboltrows::Row* s_rowWas = nullptr;
    if (row != s_rowWas) {
        // (Another turn bolt gun drawn: its count read afresh, its bolt home as the game has it.)
        s_rowWas = row;
        g_boltLoadedWas = -1;
        g_boltShotAt = 0;
    }
    if (gun && off != s_offSaid) {
        s_offSaid = off;
        if (off)
            Log("%s: its bolt by hand waits: %s", name, off);
    }
    // (ammo::Get's count is one more than the gun has, the campaign's hidden round: 1 is empty.)
    loaded = std::max(loaded - 1, 0);
    if (!gun || off) {
        if (g_boltLoadedWas >= 0)
            turnbolt::LetGo();
        g_boltLoadedWas = -1;
        g_boltWhyNot.store(0, std::memory_order_relaxed);
        // (The scripted hand's word kept as it is: a frame without the gun, as when it's drawn, doesn't start it again.)
        return turnbolt::Result{};
    }
    // ---- The game's count, followed ----
    const unsigned long long now = GetTickCount64();
    if (g_boltLoadedWas < 0) {
        turnbolt::Reset(loaded > 0 ? turnbolt::Chamber::kLive : turnbolt::Chamber::kEmpty);
        Log("%s: its bolt by hand, home and turned down on %s (%d loaded, %d spare)", name, loaded > 0 ? "a live round" : "an empty chamber", loaded, spare);
    } else if (loaded < g_boltLoadedWas && skin::MagazineOut()) {
        // (The magazine out by hand: the server's count drops to the round in the chamber (bfvr-sync's "out"). That's the magazine gone, not a shot:
        // a live round chambered stays live (the verifier, 2026-12-22: it was taken for a shot, and a reload with rounds left lost the chambered one).)
        Log("%s: the magazine out by hand (%d loaded): the chamber as it was", name, loaded);
    } else if (loaded < g_boltLoadedWas) {
        const bool fired = turnbolt::Fire();
        g_boltShotAt = now;
        Log("%s: a shot (%d loaded): %s", name, loaded, fired ? "the round a fired case in the chamber (work the bolt)" : "but the bolt wasn't locked on a round (the count's)");
    } else if (loaded > g_boltLoadedWas && g_seatedAt && now - g_seatedAt < kBoltSeatedByHandMs) {
        // (A magazine seated by hand (the M40A5's, the SV-98's: m40a5mprows.h, sv98rows.h): the chamber stays as it was, as the real gun's: a fresh
        // magazine under an empty chamber or a fired case feeds nothing till the bolt is worked.)
        Log("%s: a magazine seated by hand (%d loaded): the chamber as it was (work the bolt)", name, loaded);
    } else if (loaded > g_boltLoadedWas) {
        turnbolt::Reset(turnbolt::Chamber::kLive);
        Log("%s: the game's own reload (%d loaded): the bolt home on a round", name, loaded);
    }
    g_boltLoadedWas = loaded;
    // ---- The hand at work ----
    if (!turnbolt::Now().held) {
        const grasp::Result& held = g_graspNow;
        if (!g_freeOn)
            g_boltGunHand = 1;
        else if ((held.holder == grasp::Holder::kHeld || held.holder == grasp::Holder::kGlide) && (held.trigger == 0 || held.trigger == 1))
            g_boltGunHand = held.trigger;
    }
    const turnbolt::Result was = turnbolt::Now();
    const int inFront = was.chamber == turnbolt::Chamber::kLive || was.roundUp ? 1 : 0;
    turnbolt::Frame f;
    f.dt = dt;
    f.gun = gun;
    f.gunTracked = t.gun;
    std::memcpy(f.gunPose, t.launcherPose, sizeof(f.gunPose));
    f.magazine = std::max(loaded - inFront, 0);
    // (Its Straight Pull Bolt, as the server mod tells it fitted.)
    f.straight = posebridge::ServerStraightPull();
    // Each hand that may: tracked, not the gun's, not busy; the one holding the knob, else the nearer to it.
    struct Hand {
        bool may = false;
        float at[3] = {};
        float squeeze = 0.0f, trigger = 0.0f;
    } hands[2];
    {
        XrPosef grip{};
        Hand& left = hands[0];
        left.may = trackedLeft && !g_lining && HandPoseOf(0, grip) && g_boltGunHand == 1 &&
                   !(pouch::HoldingSide() == 0 || g_onLauncherBy[0] || g_leftSpent || QteHand(0) || g_useOwnsBy[0] || grenades::Holding(0));
        GlovePoint(0, tracked, cylinder::kHandInGlove, left.at);
        left.squeeze = SqueezeOf(0);
        left.trigger = TriggerOf(0);
        Hand& right = hands[1];
        right.may = g_rightWorks && HandPoseOf(1, grip) && g_boltGunHand == 0 &&
                    !(pouch::HoldingSide() == 1 || g_onLauncherBy[1] || g_spentBy[1] || QteHand(1) || g_useOwnsBy[1] || grenades::Holding(1));
        GlovePoint(1, g_rightFree, cylinder::kHandInGlove, right.at);
        right.squeeze = SqueezeOf(1);
        right.trigger = TriggerOf(1);
    }
    // ---- The scripted hand ----
    const int test = skin::BoltTest();
    if (test != g_boltTestWas) {
        g_boltTestClock = test >= 1 && test <= 3 ? 0.0f : -1.0f;
        g_boltTestWas = test;
        if (test >= 1 && test <= 3)
            Log("%s: bolttest %d: the scripted left hand's bolt cycle begins (%d loaded)", name, test, loaded);
    }
    if (test >= 1 && test <= 3 && g_boltTestClock >= 0.0f) {
        const float clock = g_boltTestClock += dt;
        const float hold = test == 2 ? 4.0f : 0.0f;  // (held at the stop, 1.7 s into the cycle)
        const float c = clock < 1.7f ? clock : clock < 1.7f + hold ? 1.7f : clock - hold;
        auto ease = [](float from, float to, float now) {
            const float s = std::fmin(std::fmax((now - from) / (to - from), 0.0f), 1.0f);
            return s * s * (3.0f - 2.0f * s);
        };
        const float lift = test == 3 ? 0.0f : gun->lift * (ease(0.6f, 1.0f, c) - ease(2.6f, 2.9f, c));
        const float back = (gun->travel + 0.004f + (test == 3 ? turnbolt::kCam : 0.0f)) * (ease(1.1f, 1.6f, c) - ease(1.9f, 2.4f, c));
        float knob[3], view[3];
        turnbolt::KnobAt(*gun, lift, back, knob);
        Transform(f.gunPose, knob, view);
        float glove[12];
        std::memcpy(glove, f.gunPose, sizeof(glove));
        float middle[3];
        GlovePoint(0, glove, cylinder::kHandInGlove, middle);
        glove[3] += view[0] - middle[0], glove[7] += view[1] - middle[1], glove[11] += view[2] - middle[2];
        Hand& left = hands[0];
        left.may = true;
        std::memcpy(left.at, view, sizeof(left.at));
        left.squeeze = c >= 0.4f && c < 3.1f ? 1.0f : 0.0f;
        left.trigger = 0.0f;
        hands[1].may = false;
        std::memcpy(scriptGlove, glove, sizeof(glove));
        *scripted = true;
        if (c >= 3.4f) {
            g_boltTestClock = -1.0f;
            const turnbolt::Result r = turnbolt::Now();
            Log("%s: bolttest %d: done (lift %.1f degrees, back %.1f mm, %s, %s)", name, test, r.lift * 57.29578f, r.back * 1000.0f, r.locked ? "locked" : "not locked",
                r.canFire ? "a live round chambered" : "nothing to fire");
        }
    }
    int side = -1;
    if (was.held) {
        side = hands[was.side].may ? was.side : -1;
    } else {
        float best = 1e9f, knobOnFrame[3], knob[3];
        turnbolt::KnobAt(*gun, was.lift, was.back, knobOnFrame);
        Transform(f.gunPose, knobOnFrame, knob);
        for (int s = 0; s < 2; ++s) {
            if (!hands[s].may)
                continue;
            const float d[3] = {hands[s].at[0] - knob[0], hands[s].at[1] - knob[1], hands[s].at[2] - knob[2]};
            if (Length(d) < best)
                best = Length(d), side = s;
        }
    }
    turnbolt::Result r;
    if (side < 0) {
        if (was.held) {
            turnbolt::LetGo();
            Log("%s: the bolt let go of (the hand busy or lost) at %.1f degrees up, %.0f mm back", name, was.lift * 57.29578f, was.back * 1000.0f);
        }
        r = turnbolt::Now();
    } else {
        f.side = side;
        std::memcpy(f.hand, hands[side].at, sizeof(f.hand));
        f.squeeze = hands[side].squeeze;
        f.trigger = hands[side].trigger;
        r = turnbolt::Update(f);
    }
    // ---- Its events ----
    const int hand = r.side == 1 ? 1 : 0;
    const int gunSide = g_boltGunHand;
    if (r.taken) {
        g_freshBy[hand] = false;  // (the squeeze is the knob's: nothing else of the gun takes it)
        input::Buzz(hand, 0.2f, 0.020f);
        Log("%s: the %s hand on the bolt's knob (%.1f degrees up, %.0f mm back)", name, kHandName[hand], r.lift * 57.29578f, r.back * 1000.0f);
    }
    if (r.letGo)
        Log("%s: the bolt let go of at %.1f degrees up, %.0f mm back%s", name, r.lift * 57.29578f, r.back * 1000.0f, r.locked ? " (locked)" : "");
    if (r.unlocked) {
        PlayTube("bolt_up");
        input::Buzz(hand, 0.4f, 0.030f);
        Log("%s: the bolt turned up: unlocked", name);
    }
    if (r.blocked) {
        input::Buzz(hand, 0.25f, 0.030f);
        Log("%s: the bolt doesn't go: %s", name, r.back > 0.0f ? "turned down off home" : "pulled back still turned down (turn it up first)");
    }
    if (r.thrown) {
        PlayTube("bolt_back");
        input::Buzz(hand, 0.5f, 0.040f);
        input::Buzz(gunSide, 0.3f, 0.030f);
        Log("%s: %s out of the port", name, r.thrownWhat == turnbolt::Chamber::kFired ? "the fired case flies" : "a live round flies (the game's count keeps it)");
    }
    if (r.fed)
        Log("%s: the magazine's top round up in front of the bolt (%d left under it)", name, std::max(f.magazine - 1, 0));
    if (r.home) {
        PlayTube("bolt_fwd");
        input::Buzz(hand, 0.4f, 0.030f);
        Log("%s: the bolt home%s", name, r.chambered ? ", a round chambered" : "");
    }
    if (r.turnedDown) {
        PlayTube("bolt_down");
        input::Buzz(hand, 0.5f, 0.030f);
        input::Buzz(gunSide, 0.3f, 0.020f);
        Log("%s: the bolt turned down: locked%s", name, r.canFire ? " on a live round" : "");
    }
    const bool cycling = g_boltShotAt && now - g_boltShotAt < static_cast<unsigned long long>(row->gameCycle * 1000.0f);
    g_boltWhyNot.store(!r.canFire ? 1 : cycling ? 2 : 0, std::memory_order_relaxed);
    return r;
}

// The drawing's half: the bolt where the hand has it, and whether a round or case is at its face.
void TurnBoltTargets(skin::HandTargets& t, const turnbolt::Result& r) {
    if (g_boltLoadedWas < 0 || !skin::HeldTurnBolt())
        return;
    t.heldTurnBolt = true;
    t.heldBoltLift = r.lift;
    t.heldTurnBack = r.back;
    t.heldBoltRound = r.chamber != turnbolt::Chamber::kEmpty || r.roundUp;
}
