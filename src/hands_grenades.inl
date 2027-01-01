// Part of hands.cpp: grenades by hand in together mode (#54)
// Included there where it stood, inside its unnamed namespace, with its includes and its state; not compiled alone. The fork's own code, kept out
// of the original's file so upstream merges meet one line instead of it.

// ---- #54: grenades by hand in together mode (BF4-VR's grenade_hands and physical_grenade, the throw written by our server) ----
// The off hand takes a grenade at the right chest (bodyzones' kGrenade): the game's M67 put in the hands (its key, 5). The gun hand pulls the pin (open,
// close on it within 18 cm, the hands 5 cm further apart: BF4-VR's), the gun held still meanwhile. A let-go throws it along the arm at the hand's speed (input::ThrowGrenade: our
// server writes the M67's shot, the game throws); slow with the pin out, it falls at the hand; with the pin in, back to the weapon before.
// [together] holsters only (togetherdraw::On), a right-handed body as the draws'.
grenadehands::Hands g_grenadeHands;
ULONGLONG g_grenadeLast = 0, g_grenadeReleaseUntil = 0;
int g_grenadeSlotBefore = -1;
bool g_grenadeFreeWas[2] = {};
grenadehands::GripLatch g_grenadeGrip[2];  // (#124: each grip as the grenade reads it, a near-half-closed hand never a let-go for one frame)
ULONGLONG g_grenadeBackAt = 0;  // (#124: a throw's end, when the weapon before comes back out: the game kept the M67 in its hands after a throw)
bool g_grenadeSqueezeWas[2] = {};  // (each hand's raw squeeze last frame: a fresh one at the chest that took nothing is said)  // (each hand free to take, as last said: the log's line when it changes)

// (#120: the gun kept in the right hand while the left holds a grenade, gunkept.h: the slot whose gun hands_hangs.inl draws at that hand, -1 none.)
gunkept::Kept g_gunKept;
int g_gunKeptSlot = -1;
std::atomic<ULONGLONG> g_gunAskedAt{0};  // (GunAsked: a grab at the sling or the hip)
void GunKeptStep(float seconds, bool valid, int grenadeHand, bool gripped) {
    gunslots::Slots slots;
    gunkept::Frame f;
    f.seconds = seconds;
    f.valid = valid && posebridge::GunSlots(slots) && slots.current >= 0;
    f.holding = g_grenadeHands.Holding();
    f.hand = grenadeHand;
    f.gripped = gripped;
    f.gunInRight = g_freeOn && g_gripHandNow.load(std::memory_order_relaxed) == 1 && !g_stowedNow.load(std::memory_order_relaxed);
    f.slot = f.valid ? underbarrel::HeldSlot(slots) : -1;  // (the launcher under the rifle selected: the rifle, as SlingStep has it)
    static ULONGLONG s_asked = 0, s_picked = 0;
    const ULONGLONG askedAt = g_gunAskedAt.load(std::memory_order_relaxed), pickedAt = input::LastPickAt();
    f.asked = askedAt != s_asked || pickedAt != s_picked;
    s_asked = askedAt, s_picked = pickedAt;
    f.stowed = g_stowedNow.load(std::memory_order_relaxed);
    const int was = g_gunKeptSlot;
    g_gunKeptSlot = g_gunKept.Update(f);
    if (g_gunKeptSlot != was)
        Log("Grenade: the gun %s", g_gunKeptSlot >= 0 ? "kept in the right hand, the M67 the game's weapon meanwhile (#120)" :
            !f.valid ? "no longer kept in the right hand: no soldier, or the hands not seen" : f.slot == was ? "is the game's own again in the right hand" :
            f.gripped ? "no longer kept in the right hand: it didn't come back" : "let go of: to its place on the body");
}

void GrenadeEnd(int side) {
    if (g_grenadeClaims[side] && RawSqueezeOf(side) < 0.5f && side == 1 && GetTickCount64() < g_grenadeReleaseUntil)
        return;  // (the gun hand stays the grenade's until it closes again on the gun, or 1.5 s: #54's note, an open hand isn't a let-go of the gun)
    g_grenadeClaims[side] = false;
}

void GrenadeStep(const XrPosef& head) {
    const ULONGLONG now = GetTickCount64();
    const float seconds = g_grenadeLast ? std::min(0.1f, (now - g_grenadeLast) / 1000.0f) : 0.0f;
    g_grenadeLast = now;
    XrPosef hand[2];
    float yaw = 0.0f;
    if (!cockpit::OwnHands(mountseat::Cockpit()) || !togetherdraw::On() || !togetherdraw::BodyYaw(yaw) || !HandPoseOf(0, hand[0]) || !HandPoseOf(1, hand[1])) {
        g_grenadeHands = grenadehands::Hands{};
        g_grenadeClaims[0] = g_grenadeClaims[1] = false;
        GunKeptStep(seconds, false, 0, false);
        return;
    }
    const bodyzones::Q4 q{head.orientation.x, head.orientation.y, head.orientation.z, head.orientation.w};
    const bodyzones::V3 eyes = bodyzones::LevelHead({head.position.x, head.position.y, head.position.z}, q);
    const bodyzones::Size size = bodyzones::SizeFor({config::Get().togetherHeight, 0.0f, 0.0f});
    grenadehands::Frame f;
    f.seconds = seconds;
    f.handsValid = true;
    f.offHand = {hand[0].position.x, hand[0].position.y, hand[0].position.z};
    f.gunHand = {hand[1].position.x, hand[1].position.y, hand[1].position.z};
    f.grenade = grenadehands::GrenadePlace(eyes, yaw, false, size);
    // Either hand takes, if it's a true free hand (the owner 2026-12-21; grenadefree.h): nothing in it by hands.cpp's own record as the last Update
    // left it (g_emptyNow: no pistol grip, handguard, front, magazine, knife or gadget part; the defibrillator's both). A hand on the gun lets go
    // first: the right's gun goes to the sling, the left's handguard is let go of; then its squeeze at the chest takes.
    const bool freeHand[2] = {g_emptyNow[0].load(std::memory_order_relaxed), g_emptyNow[1].load(std::memory_order_relaxed)};
    // (#131: the zones are larger now; a hand nearer a draw zone's centre than the grenade's takes no grenade: that zone draws instead.)
    bool nearerGrenade[2];
    for (int side = 0; side < 2; ++side) {
        const bodyzones::V3 p{hand[side].position.x, hand[side].position.y, hand[side].position.z};
        const float dx = p.x - f.grenade.x, dy = p.y - f.grenade.y, dz = p.z - f.grenade.z;
        nearerGrenade[side] = std::sqrt(dx * dx + dy * dy + dz * dz) <= bodyzones::NearestZone(eyes, yaw, false, size, p);
    }
    f.offFree = freeHand[0] && (nearerGrenade[0] || g_grenadeHands.Holding());
    f.eitherHand = freeHand[1] && (nearerGrenade[1] || g_grenadeHands.Holding());
    if (!g_grenadeHands.Holding() && (freeHand[0] != g_grenadeFreeWas[0] || freeHand[1] != g_grenadeFreeWas[1]))
        Log("Grenade: free to take one at the right chest: the left %s, the right %s", freeHand[0] ? "yes" : "no (it holds something)",
            freeHand[1] ? "yes" : "no (it holds something)");
    g_grenadeFreeWas[0] = freeHand[0];
    g_grenadeFreeWas[1] = freeHand[1];
    // (A fresh squeeze at the grenade's place by a hand that holds something takes nothing: said, so a player's "it won't take" has its reason.)
    for (int side = 0; side < 2; ++side) {
        const bool squeezed = RawSqueezeOf(side) > 0.5f;
        const XrVector3f& at = hand[side].position;
        const float dx = at.x - f.grenade.x, dy = at.y - f.grenade.y, dz = at.z - f.grenade.z;
        if (squeezed && !g_grenadeSqueezeWas[side] && !freeHand[side] && !g_grenadeHands.Holding() && posebridge::ServerGrenades() != 0 &&
            std::sqrt(dx * dx + dy * dy + dz * dz) < grenadehands::Config{}.reachTake * size.scale)
            Log("Grenade: the %s hand squeezed at the right chest and took nothing: it holds something (grenadefree.h)", side ? "right" : "left");
        g_grenadeSqueezeWas[side] = squeezed;
    }
    f.offGrip = g_grenadeGrip[0].Step(RawSqueezeOf(0)) && !togetherdraw::CockpitGrip(0);
    f.gunGrip = g_grenadeGrip[1].Step(RawSqueezeOf(1)) && !togetherdraw::CockpitGrip(1);
    f.hasMouth = true;  // (the pin in the teeth, BF4-VR's: the mouth 10 cm below the eyes and 8 cm ahead, turning and tipping with the head)
    f.mouth = grenadehands::MouthPoint({head.position.x, head.position.y, head.position.z}, q);
    f.reachScale = size.scale;
    // (A death, a respawn or the last grenade gone ends a hold: never a frozen grip waiting on a let-go that would throw nothing, #54's review.)
    gunslots::Slots before;
    const bool soldier = posebridge::GunSlots(before);
    const bool hasM67 = soldier && before.current >= 0 && std::strstr(before.name[6], "M67") && posebridge::ServerGrenades() != 0;
    if (g_grenadeHands.Holding() && !hasM67) {
        Log("Grenade: the hold ended (%s)", soldier ? "no M67 left in the kit" : "no soldier: a death or a respawn");
        g_grenadeHands = grenadehands::Hands{};
        g_grenadeClaims[0] = g_grenadeClaims[1] = false;
    }
    // (The ring hooked on the left hand on the gun: on it as the right hand took the grenade, and its grip never opened since.)
    static bool s_leftOnGun = false;
    if (!g_grenadeHands.Holding())
        s_leftOnGun = !freeHand[0] && f.offGrip;
    s_leftOnGun = s_leftOnGun && f.offGrip;
    f.offHoldsGun = s_leftOnGun;
    f.haveGrenade = hasM67;  // (the M67 in the kit, the server not saying none are left)
    const grenadehands::Result r = g_grenadeHands.Update(f);
    for (int side = 0; side < 2; ++side) {
        const bool busy = side == 0 ? r.offBusy : r.gunBusy;
        if (busy && !g_grenadeClaims[side]) {
            g_grenadeClaims[side] = true;
            g_grenadeFrozen[side] = RawSqueezeOf(side);
        } else if (!busy && g_grenadeClaims[side]) {
            GrenadeEnd(side);
        }
    }
    GunKeptStep(seconds, true, r.hand, f.gunGrip);
    gunslots::Slots slots;
    const bool slotsKnown = posebridge::GunSlots(slots);
    if (r.biteNow) {
        input::Buzz(r.hand, 0.4f, 0.03f);  // (a tick: the teeth have the pin; pull the grenade away to pull it)
        Log("Grenade: the pin in the teeth (the %s hand's grenade at the mouth): pull it away to pull the pin", r.hand ? "right" : "left");
    }
    switch (r.event) {
    case grenadehands::Event::Taken:
        g_grenadeBackAt = 0;
        g_grenadeSlotBefore = slotsKnown ? slots.current : -1;
        Log("Grenade: taken at the right chest by the %s hand: the M67's key (5) %s", r.hand ? "right (gun)" : "left (off)",
            input::SelectKey(5) ? "pressed" : "not sent (bf3 not in front)");
        break;
    case grenadehands::Event::PinPulled:
        // (The M67's own pin sound, cut from the player's game files at the mod's start, as the campaign's grenades play it; a firm buzz in the
        // holding hand: the pin is out, the grenade is live.)
        sounds::Play("pin_m67");
        input::Buzz(r.hand, 0.8f, 0.06f);
        Log("Grenade: the pin pulled (%s)", r.byTeeth ? "in the teeth" : "by hand");
        break;
    case grenadehands::Event::Thrown:
    case grenadehands::Event::Dropped: {
        g_grenadeReleaseUntil = now + 1500;
        g_grenadeBackAt = now + 1200;
        posewire::Pose h, a;
        h.q = {head.orientation.x, head.orientation.y, head.orientation.z, head.orientation.w};
        h.p = {head.position.x, head.position.y, head.position.z};
        XrPosef aimPose;
        const bool aim = input::AimPose(aimPose);
        a.q = {aimPose.orientation.x, aimPose.orientation.y, aimPose.orientation.z, aimPose.orientation.w};
        a.p = {aimPose.position.x, aimPose.position.y, aimPose.position.z};
        throwwire::Throw t;
        const bool thrown = r.event == grenadehands::Event::Thrown;
        // (#124: a throw's hand speed scaled up to a real throw's, capped at the game's own; a drop as slow as the hand.)
        const grenadehands::V3 launch = grenadehands::LaunchVelocity(r.velocity, thrown);
        if (throwwire::FromRoom(h, aim ? &a : nullptr, {launch.x, launch.y, launch.z}, {r.position.x, r.position.y, r.position.z}, t)) {
            const float v[3] = {t.velocity.x, t.velocity.y, t.velocity.z}, o[3] = {t.offset.x, t.offset.y, t.offset.z};
            const bool went = input::ThrowGrenade(v, o, thrown ? "a grenade thrown by hand" : "a grenade let go of slowly, the pin out");
            Log("Grenade: %s at %.1f m/s (the hand at %.1f)%s", thrown ? "thrown" : "dropped at the hand", std::sqrt(posewire::Dot(t.velocity, t.velocity)),
                std::sqrt(r.velocity.x * r.velocity.x + r.velocity.y * r.velocity.y + r.velocity.z * r.velocity.z),
                went ? "" : " (a throw already under way: this one not sent)");
        } else {
            Log("Grenade: let go, but no body frame (no flat forward): not thrown");
        }
        break;
    }
    case grenadehands::Event::PutBack: {
        g_grenadeReleaseUntil = now + 1500;
        const int back = g_grenadeSlotBefore == 0 || g_grenadeSlotBefore == 1 ? g_grenadeSlotBefore + 1 : 1;
        const char* sent = input::SelectKey(back) ? "pressed" : "not sent";
        Log("Grenade: put back (%s): the weapon before's key (%d) %s; %.2f s after it was taken, the hand at %.1f m/s",
            r.lost ? "the hands' tracking lost" : "the pin in", back, sent, r.held,
            std::sqrt(r.velocity.x * r.velocity.x + r.velocity.y * r.velocity.y + r.velocity.z * r.velocity.z));
        break;
    }
    default: break;
    }
    // (#124: after a throw the game keeps the M67 out (more in the kit). With no grenade held by a VR hand, the weapon before comes back once the throw
    // has fired: else the M67 sat in the hands, drawn in one, and that hand was "holding something" for the next take.)
    if (g_grenadeBackAt && now >= g_grenadeBackAt && !input::ThrowUnderWay()) {
        g_grenadeBackAt = 0;
        if (!g_grenadeHands.Holding() && slotsKnown && slots.current == 6 && std::strstr(slots.name[6], "M67")) {
            const int back = g_grenadeSlotBefore == 0 || g_grenadeSlotBefore == 1 ? g_grenadeSlotBefore + 1 : 1;
            Log("Grenade: thrown, the M67 still out: the weapon before's key (%d) %s", back, input::SelectKey(back) ? "pressed" : "not sent");
        }
    }
    // The game's own grenade, held out before the player like a gun and thrown by the trigger, is never the player's (the owner, 2026-12-28): with the M67
    // the game's weapon and no VR hand holding one, the weapon before is asked for till it comes. (A let-go soon after the take: the game, still bringing
    // the M67 out, took no other key, and it stayed out.) Till then its own draws are left out (hands_hangs.inl) and the trigger fires nothing (input.cpp).
    static ULONGLONG s_outSince = 0, s_askedAt = 0;
    const bool gamesOwn = slotsKnown && slots.current == 6 && std::strstr(slots.name[6], "M67") && !g_grenadeHands.Holding() && !hands::KitSweeping() &&
                          !g_grenadeBackAt && !input::ThrowUnderWay();
    if (!gamesOwn)
        s_outSince = 0;
    else if (!s_outSince)
        s_outSince = now;
    else if (now - s_outSince >= 250 && now - s_askedAt >= 500) {
        s_askedAt = now;
        const int back = g_grenadeSlotBefore == 0 || g_grenadeSlotBefore == 1 ? g_grenadeSlotBefore + 1 : 1;
        Log("Grenade: the game has the M67 out and no hand holds one: the weapon before's key (%d) %s", back, input::SelectKey(back) ? "pressed" : "not sent");
    }
}

bool GrenadeClaims(int side) {
    return side >= 0 && side < 2 && g_grenadeClaims[side];
}
