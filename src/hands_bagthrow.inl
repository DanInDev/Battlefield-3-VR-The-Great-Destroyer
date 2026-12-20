// Part of hands.cpp: the medic bag and the ammo box let go of by hand in together mode (#97)
// Included there where it stood, inside its unnamed namespace, with its includes and its state; not compiled alone. The fork's own code, kept out
// of the original's file so upstream merges meet one line instead of it.

// ---- #97: a bag in the VR hand, let go of (bagthrow.h; gadgetrules' LetGoBag) ----
// A medic bag or ammo box drawn at a VR glove (itemrows' rows, SlingStep's g_itemHand) is held while that hand's grip is. Opening it throws the bag at
// the hand's speed (input::ThrowBag: our server writes the bag's shot, the game throws), lets it go at the hand when slow, and puts it back (the
// weapon before's key) at its own shoulder. [together] holsters only (togetherdraw::On), as the grenades.
bagthrow::Hand g_bagHand;
ULONGLONG g_bagLast = 0;
int g_bagHandSide = -1;      // the hand g_bagHand follows (-1 none)
int g_bagSlotBefore = -1;    // the last of slots 0 and 1 in hand: put back takes it again

void BagStep(const XrPosef& head) {
    const ULONGLONG now = GetTickCount64();
    const float seconds = g_bagLast ? std::min(0.1f, (now - g_bagLast) / 1000.0f) : 0.0f;
    g_bagLast = now;
    gunslots::Slots slots;
    const bool soldier = posebridge::GunSlots(slots) && slots.current >= 0 && slots.current < gunslots::kSlots;
    if (soldier && (slots.current == 0 || slots.current == 1))
        g_bagSlotBefore = slots.current;
    const int bag = soldier ? bagthrow::BagOf(slots.name[slots.current]) : 0;
    const int side = bag && g_itemHand >= 0 ? g_itemHand : -1;
    float yaw = 0.0f;
    XrPosef hand;
    if (!togetherdraw::On() || side < 0 || !togetherdraw::BodyYaw(yaw)) {
        if (g_bagHand.Holding())
            Log("Bag: the hold ended (%s)", !togetherdraw::On() ? "the together holsters off" : side < 0 ? "no bag in a VR hand" : "no body yaw");
        g_bagHand = bagthrow::Hand{};
        g_bagHandSide = -1;
        return;
    }
    if (side != g_bagHandSide) {
        g_bagHand = bagthrow::Hand{};
        g_bagHandSide = side;
    }
    const bodyzones::Q4 q{head.orientation.x, head.orientation.y, head.orientation.z, head.orientation.w};
    const bodyzones::V3 eyes = bodyzones::LevelHead({head.position.x, head.position.y, head.position.z}, q);
    const bodyzones::Size size = bodyzones::SizeFor({config::Get().togetherHeight, 0.0f, 0.0f});
    bagthrow::Frame f;
    f.seconds = seconds;
    f.bagInHand = true;
    f.handValid = HandPoseOf(side, hand);
    f.hand = {hand.position.x, hand.position.y, hand.position.z};
    f.grip = RawSqueezeOf(side) > 0.5f;
    // (Its own place: gadget 2's, the left shoulder, for slot 5; gadget 1's, the right, for 2 to 4. A bag sits in 2 to 4 in every kit.)
    f.place = bodyzones::BodyPoint(eyes, yaw, slots.current == 5 ? bodyzones::kGadget2 : bodyzones::kGadget1, false, size);
    const bagthrow::Result r = g_bagHand.Update(f);
    const char* what = bag == 1 ? "the medic bag" : "the ammo box";
    switch (r.event) {
    case bagthrow::Event::Held: Log("Bag: %s held by the %s hand's grip", what, side ? "right" : "left"); break;
    case bagthrow::Event::Lost: Log("Bag: %s's hand lost while held: not thrown", what); break;
    case bagthrow::Event::PutBack: {
        const int back = g_bagSlotBefore == 0 || g_bagSlotBefore == 1 ? g_bagSlotBefore + 1 : 1;
        Log("Bag: %s put back at its shoulder: the weapon before's key (%d) %s", what, back, input::SelectKey(back) ? "pressed" : "not sent");
        break;
    }
    case bagthrow::Event::Thrown:
    case bagthrow::Event::Dropped: {
        posewire::Pose h, a;
        h.q = {head.orientation.x, head.orientation.y, head.orientation.z, head.orientation.w};
        h.p = {head.position.x, head.position.y, head.position.z};
        XrPosef aimPose;
        const bool aim = input::AimPose(aimPose);
        a.q = {aimPose.orientation.x, aimPose.orientation.y, aimPose.orientation.z, aimPose.orientation.w};
        a.p = {aimPose.position.x, aimPose.position.y, aimPose.position.z};
        throwwire::Throw t;
        const bool thrown = r.event == bagthrow::Event::Thrown;
        if (throwwire::FromRoom(h, aim ? &a : nullptr, {r.velocity.x, r.velocity.y, r.velocity.z}, {r.position.x, r.position.y, r.position.z}, t)) {
            const float v[3] = {t.velocity.x, t.velocity.y, t.velocity.z}, o[3] = {t.offset.x, t.offset.y, t.offset.z};
            const bool went = input::ThrowBag(v, o, thrown ? "a bag thrown by hand" : "a bag let go of slowly");
            Log("Bag: %s %s at %.1f m/s%s", what, thrown ? "thrown" : "let go at the hand", std::sqrt(posewire::Dot(t.velocity, t.velocity)),
                went ? "" : " (a throw already under way: this one not sent)");
        } else {
            Log("Bag: %s let go, but no body frame (no flat forward): not thrown", what);
        }
        break;
    }
    default: break;
    }
}
