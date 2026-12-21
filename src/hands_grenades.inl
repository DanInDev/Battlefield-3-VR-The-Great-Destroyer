// Part of hands.cpp: grenades by hand in together mode (#54)
// Included there where it stood, inside its unnamed namespace, with its includes and its state; not compiled alone. The fork's own code, kept out
// of the original's file so upstream merges meet one line instead of it.

// ---- #54: grenades by hand in together mode (BF4-VR's grenade_hands and physical_grenade, the throw written by our server) ----
// The off hand takes a grenade at the right chest (bodyzones' kGrenade): the game's M67 put in the hands (its key, 5). The gun hand pulls the pin (open,
// close on it within 10 cm, pull 5 cm), the gun held still meanwhile. A let-go throws it along the arm at the hand's speed (input::ThrowGrenade: our
// server writes the M67's shot, the game throws); slow with the pin out, it falls at the hand; with the pin in, back to the weapon before.
// [together] holsters only (togetherdraw::On), a right-handed body as the draws'.
grenadehands::Hands g_grenadeHands;
ULONGLONG g_grenadeLast = 0, g_grenadeReleaseUntil = 0;
int g_grenadeSlotBefore = -1;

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
    if (!togetherdraw::On() || !togetherdraw::BodyYaw(yaw) || !HandPoseOf(0, hand[0]) || !HandPoseOf(1, hand[1])) {
        g_grenadeHands = grenadehands::Hands{};
        g_grenadeClaims[0] = g_grenadeClaims[1] = false;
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
    f.offGrip = RawSqueezeOf(0) > 0.5f;
    f.gunGrip = RawSqueezeOf(1) > 0.5f;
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
    gunslots::Slots slots;
    const bool slotsKnown = posebridge::GunSlots(slots);
    if (r.biteNow) {
        input::Buzz(r.hand, 0.4f, 0.03f);  // (a tick: the teeth have the pin; pull the grenade away to pull it)
        Log("Grenade: the pin in the teeth (the %s hand's grenade at the mouth): pull it away to pull the pin", r.hand ? "right" : "left");
    }
    switch (r.event) {
    case grenadehands::Event::Taken:
        g_grenadeSlotBefore = slotsKnown ? slots.current : -1;
        Log("Grenade: taken at the right chest by the %s hand: the M67's key (5) %s", r.hand ? "gun" : "off",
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
        posewire::Pose h, a;
        h.q = {head.orientation.x, head.orientation.y, head.orientation.z, head.orientation.w};
        h.p = {head.position.x, head.position.y, head.position.z};
        XrPosef aimPose;
        const bool aim = input::AimPose(aimPose);
        a.q = {aimPose.orientation.x, aimPose.orientation.y, aimPose.orientation.z, aimPose.orientation.w};
        a.p = {aimPose.position.x, aimPose.position.y, aimPose.position.z};
        throwwire::Throw t;
        const bool thrown = r.event == grenadehands::Event::Thrown;
        if (throwwire::FromRoom(h, aim ? &a : nullptr, {r.velocity.x, r.velocity.y, r.velocity.z}, {r.position.x, r.position.y, r.position.z}, t)) {
            const float v[3] = {t.velocity.x, t.velocity.y, t.velocity.z}, o[3] = {t.offset.x, t.offset.y, t.offset.z};
            const bool went = input::ThrowGrenade(v, o, thrown ? "a grenade thrown by hand" : "a grenade let go of slowly, the pin out");
            Log("Grenade: %s at %.1f m/s%s", thrown ? "thrown" : "dropped at the hand", std::sqrt(posewire::Dot(t.velocity, t.velocity)),
                went ? "" : " (a throw already under way: this one not sent)");
        } else {
            Log("Grenade: let go, but no body frame (no flat forward): not thrown");
        }
        break;
    }
    case grenadehands::Event::PutBack: {
        g_grenadeReleaseUntil = now + 1500;
        const int back = g_grenadeSlotBefore == 0 || g_grenadeSlotBefore == 1 ? g_grenadeSlotBefore + 1 : 1;
        Log("Grenade: put back (the pin in): the weapon before's key (%d) %s", back, input::SelectKey(back) ? "pressed" : "not sent");
        break;
    }
    default: break;
    }
}

bool GrenadeClaims(int side) {
    return side >= 0 && side < 2 && g_grenadeClaims[side];
}
