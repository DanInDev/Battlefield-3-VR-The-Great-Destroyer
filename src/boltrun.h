// A turn bolt worked by hand, in play (bolt40.h: the M40A5): its chamber kept in step with the game's count (boltplay.h), its four sounds at the moments of
// the hand's way, what's felt, the case thrown. A part of hands.cpp, which includes it inside namespace hands before Update; nothing of it does anything
// with a gun in the hands that has no bolt (handmag::Gun::bolt).
//
// The bolt's own events are turnbolt.cpp's; the hand that takes the knob and its glove are handbolt.h's.

boltplay::Play g_boltPlay;
boltcues::Play g_boltCues;
std::atomic<bool> g_boltCycling{false};  // the game's own cycle after a shot running where it isn't off (any thread)
bool g_boltSpent = false;                // its bolt threw a live round out this frame: off the count already

// The turn bolt's gun boltplay was fed last is the one in the hands.
bool HeldBoltNow() {
    const handmag::Gun* gun = g_on && g_boltPlay.gun && skin::HeldByHand() ? skin::HeldMagGun() : nullptr;
    return gun && gun->bolt == g_boltPlay.gun;
}

// The case (or the live round) out of the port: where it lies on the bolt's face, thrown to the gun's right. False: nothing falls now.
bool ThrowBrass(int brass, float back, const float* gun, const float* headPose, int hand) {
    const loose::Spec* spec = boltbrass::SpecOf(brass);
    if (!spec || !skin::LooseOn() || !g_haveLooseFrame)
        return false;
    float face[12], view[12], room[12], gunRoom[12], velocity[3];
    boltbrass::OnFace(back, face);
    Compose(gun, face, view);
    Compose(headPose, view, room);
    Compose(headPose, gun, gunRoom);
    for (int i = 0; i < 3; ++i)
        velocity[i] = gunRoom[i * 4] * boltbrass::kThrown[0] + gunRoom[i * 4 + 1] * boltbrass::kThrown[1] + gunRoom[i * 4 + 2] * boltbrass::kThrown[2];
    QueueLoose(boltbrass::kLooseFirst + brass, spec, room, velocity, false, 1, hand);
    return true;
}

// Its clip of a kind, or the shared one: what's before its hit as the bolt sets out (kDrawn), the hit where it strikes (kAtEnd: handlesound.h).
void BoltClip(const char* kind, const char* otherwise, handlesound::When when) {
    char name[48];
    const char* const shape = skin::HeldShape();
    std::snprintf(name, sizeof(name), "%s_%s", kind, shape ? shape : "");
    sounds::PlayHandle(shape && sounds::Have(name) ? name : otherwise, when);
}

// This frame's, once handmag.cpp has moved the bolt. gun: the gun's frame in the view.
void BoltEvents(const handmag::Gun* magGun, const handmag::Result& m, const float* gun, const float* headPose, const char* byHand) {
    static uint64_t s_tookAt = 0;
    g_boltSpent = false;
    if (!magGun || !magGun->bolt)
        return;
    const turnbolt::Result& b = m.bolt;
    const int hand = m.side == 1 ? 1 : 0;
    if (b.taken) {
        boltcues::Arm(g_boltCues, *magGun->bolt, b.lift, b.back);
        s_tookAt = GetTickCount64();
        Log("Held bolt: the hand on its knob%s: turned up %.0f degrees, %.0f mm back, %s", byHand, b.lift * 57.29578f, b.back * 1000.0f,
            b.chamber == turnbolt::Chamber::kFired ? "the fired case in it" : b.chamber == turnbolt::Chamber::kLive ? "a live round in it" : "nothing in it");
    }
    // Heard and felt where the hand has it: boltcues.h.
    const boltcues::Cues cue = b.held && !b.taken ? boltcues::Step(g_boltCues, *magGun->bolt, b.lift, b.back) : boltcues::Cues{};
    using handlesound::When;
    if (cue.turnsUp)
        BoltClip("bolt_up", "lever", When::kDrawn);
    if (cue.up)
        BoltClip("bolt_up", "lever", When::kAtEnd);
    if (cue.goesBack)
        BoltClip("bolt_back", "lever", When::kDrawn);
    if (cue.stop) {
        BoltClip("bolt_back", "lever", When::kAtEnd);
        leverrun::Struck(leverrun::Hit::kPumpBack, skin::HeldShape(), hand, 1 - hand);
    }
    if (b.thrown) {
        const bool live = b.thrownWhat == turnbolt::Chamber::kLive;
        int loaded = 0, spare = 0;
        if (live)
            g_boltSpent = ammo::ThrowChambered(loaded, spare, true);
        const bool falls = ThrowBrass(live ? boltbrass::kLive : boltbrass::kCase, b.back, gun, headPose, hand);
        Log("Held bolt: drawn back %.0f mm%s: %s%s", b.back * 1000.0f, byHand,
            !live ? "the empty case thrown out of the port" : g_boltSpent ? "a live round thrown out, one less" : "a live round thrown out (its count left alone)",
            falls ? "" : " (not drawn: nothing falls now)");
    }
    if (cue.goesForward)
        BoltClip("bolt_fwd", "bolt", When::kDrawn);
    if (cue.home) {
        BoltClip("bolt_fwd", "bolt", When::kAtEnd);
        leverrun::Struck(leverrun::Hit::kLatch, skin::HeldShape(), hand, 1 - hand);
    }
    if (cue.turnsDown)
        BoltClip("bolt_down", "notch", When::kDrawn);
    if (cue.down) {
        BoltClip("bolt_down", "notch", When::kAtEnd);
        leverrun::Struck(leverrun::Hit::kPumpHome, skin::HeldShape(), hand, 1 - hand);
        Log("Held bolt: home and turned down%s, %.2f s from the hand's taking it: %s", byHand, static_cast<double>(GetTickCount64() - s_tookAt) / 1000.0,
            b.chamber == turnbolt::Chamber::kLive ? "a round chambered, it may fire" : "nothing chambered (an empty magazine, or none in)");
    }
    if (b.blocked)
        Log("Held bolt: it doesn't go: %s", b.back > 0.0f ? "it's turned down only once it's home" : "it's turned up first");
    if (b.letGo && !b.locked)
        Log("Held bolt: let go of%s, turned up %.0f degrees, %.0f mm back: it stays there", byHand, b.lift * 57.29578f, b.back * 1000.0f);
}

// Its chamber by the count, once the count's own reading of this frame is done (pickrules::SeeDry): firing the slot's firing state, counted: the count is this
// gun's own. dry: whether nothing's to fire (HeldChamberEmpty).
void BoltSee(const handmag::Gun* magGun, uint32_t firing, bool counted, bool seated, float dt, bool& dry) {
    if (!bolt40::On() && g_boltPlay.gun)
        boltplay::Forget(g_boltPlay);  // (the word off: on again, its chamber by its count)
    boltplay::In in;
    in.dt = dt;
    in.gun = magGun ? magGun->bolt : nullptr;
    in.firing = firing;
    int spare = 0;
    in.counted = in.gun && counted && ammo::Get(in.loaded, spare);
    in.magOut = skin::MagazineOut(), in.seated = seated, in.spent = g_boltSpent, in.oneIsNone = leverfeel::RackLive();
    const boltplay::Seen seen = boltplay::See(g_boltPlay, in);
    g_boltCycling.store(in.gun && ammo::BoltQuiet() < 2 && g_boltPlay.sinceShot < in.gun->gameCycle + 0.35f, std::memory_order_relaxed);
    if (seen == boltplay::Seen::kShot)
        Log("Held bolt: fired: its case is in the chamber till the bolt is worked (%d rounds left)", in.loaded > 1 ? in.loaded - 1 : 0);
    else if (seen == boltplay::Seen::kReloaded)
        Log("Held bolt: rounds in by the game's own reload: one chambered, the bolt home (%d rounds)", in.loaded - 1);
    else if (seen == boltplay::Seen::kAnother)
        Log("Held bolt: the %s in the hands, its bolt by hand: %s (%d rounds)", g_profile.name,
            turnbolt::Now().canFire ? "a round chambered" : "nothing to fire till the bolt is worked", in.loaded > 1 ? in.loaded - 1 : 0);
    if (in.gun && g_boltPlay.gun == in.gun)
        dry = !turnbolt::Now().canFire;
}

// What's drawn of it (boltbrass.h).
void BoltDrawn(const handmag::Gun* magGun, skin::HandTargets& t) {
    if (!magGun || !magGun->bolt)
        return;
    const turnbolt::Result now = turnbolt::Now();
    int loaded = 0, spare = 0;
    t.boltBrass = boltbrass::OnBolt(now);
    t.boltNext = !ammo::Get(loaded, spare) || boltplay::Magazine(loaded, skin::MagazineOut(), now.chamber) > (now.roundUp ? 1 : 0);
}

const char* HeldBoltWhy() {
    return HeldBoltNow() && !(skin::MagazineOut() && turnbolt::Now().chamber != turnbolt::Chamber::kLive && turnbolt::Now().locked) ? boltplay::Why(turnbolt::Now()) : nullptr;
}

int HeldBoltChamber() {
    return !HeldBoltNow() ? -1 : turnbolt::Now().chamber == turnbolt::Chamber::kLive ? 1 : 0;
}

bool HeldBoltCycling() {
    return g_boltCycling.load(std::memory_order_relaxed);
}

bool HeldBoltWaits() {
    return HeldBoltNow() && ammo::BoltQuiet() < 1 && g_boltPlay.sinceShot < g_boltPlay.gun->gameCycle;
}

// The magazine button held worked it (ammo::BoltByHold): heard and felt once, as it's turned down.
void HeldBoltByHold() {
    BoltClip("bolt_down", "notch", handlesound::When::kAtEnd);
    const int gun = FireHand() == 0 ? 0 : 1;
    leverrun::Struck(leverrun::Hit::kPumpHome, skin::HeldShape(), 1 - gun, gun);
}

// The game's own reload, a gun it gave (swapped) or a new life (HeldChambered): boltplay::Chambered, which says what of it is the bolt's.
void BoltChambered(bool newLife, bool swapped) {
    boltplay::Chambered(g_boltPlay, newLife, !swapped && HeldBoltNow());
}
