// Part of hands.cpp: the bags, C4 and the mines let go of by hand in together mode (#97)
// Included there where it stood, inside its unnamed namespace, with its includes and its state; not compiled alone. The fork's own code, kept out
// of the original's file so upstream merges meet one line instead of it.

// ---- #97: a gadget in the VR hand, let go of (bagthrow.h; gadgetrules' LetGoBag and LetGo) ----
// A medic bag, ammo box, C4, mine, T-UGS or radio beacon drawn at a VR glove (itemrows' rows, SlingStep's g_itemHand) is held while that hand's grip is. Opening it throws
// it at the hand's speed from the hand (input::ThrowGadget: our server writes that gadget's shot, speed and start, the game throws), lets it go at the
// hand when slow, and puts it back (the weapon before's key) at its own shoulder. The last three are never thrown: let go, they leave the hand at 0 m/s,
// onto the ground below it (bagthrow::SetDown). [together] holsters only (togetherdraw::On), as the grenades.
bagthrow::Hand g_bagHand;
ULONGLONG g_bagLast = 0;
int g_bagHandSide = -1;      // the hand g_bagHand follows (-1 none)
int g_bagSlotBefore = -1;    // the last of slots 0 and 1 in hand: put back takes it again

// The beacon and the T-UGS let go of: the game is asked for room there first (placecheck.h), set down at the hand's place or the nearest that has it; with
// none within reach the hand feels a long buzz and the gadget stays in it.
constexpr ULONGLONG kPlaceAnswerMs = 400;  // (the game asks once a frame; no answer by then, the check not hooked: it stays in the hand, since the server
                                           // no longer has the game ask for itself)
int g_placedKind = bagthrow::kNone, g_placedSide = 1;
posewire::V g_placedAt;
ULONGLONG g_placeAsked = 0;

void PlaceStep() {
    if (!g_placeAsked)
        return;
    const char* what = bagthrow::NameOf(g_placedKind);
    float left = g_placedAt.x, ahead = g_placedAt.z;
    const placecheck::Answer a = placecheck::Answered(left, ahead);
    if (a == placecheck::Answer::kNone && GetTickCount64() - g_placeAsked < kPlaceAnswerMs)
        return;
    g_placeAsked = 0;
    if (a == placecheck::Answer::kRefused || a == placecheck::Answer::kNone) {
        Log(a == placecheck::Answer::kNone ? "Gadget: the game gave no answer on room for %s: it stays in the hand" : "Gadget: no room for %s within reach of the hand: it stays in it",
            what);
        input::Buzz(g_placedSide, 0.6f, 0.15f);
        return;
    }
    if (a == placecheck::Answer::kElsewhere)
        Log("Gadget: no room for %s at the hand: set down %.2f m from it", what, std::hypot(left - g_placedAt.x, ahead - g_placedAt.z));
    const float v[3] = {0, 0, 0}, o[3] = {left, g_placedAt.y, ahead};
    const bool went = input::ThrowGadget(g_placedKind, v, o, "a gadget set down by hand");
    Log("Gadget: %s set down below the hand at 0.0 m/s%s", what, went ? "" : " (a throw already under way: this one not sent)");
}

void BagStep(const XrPosef& head) {
    PlaceStep();
    const ULONGLONG now = GetTickCount64();
    const float seconds = g_bagLast ? std::min(0.1f, (now - g_bagLast) / 1000.0f) : 0.0f;
    g_bagLast = now;
    gunslots::Slots slots;
    const bool soldier = posebridge::GunSlots(slots) && slots.current >= 0 && slots.current < gunslots::kSlots;
    if (soldier && (slots.current == 0 || slots.current == 1))
        g_bagSlotBefore = slots.current;
    const int kind = soldier ? bagthrow::GadgetOf(slots.name[slots.current]) : bagthrow::kNone;
    const int side = kind && g_itemHand >= 0 ? g_itemHand : -1;
    float yaw = 0.0f;
    XrPosef hand;
    if (!togetherdraw::On() || side < 0 || !togetherdraw::BodyYaw(yaw)) {
        if (g_bagHand.Holding())
            Log("Gadget: the hold ended (%s)", !togetherdraw::On() ? "the together holsters off" : side < 0 ? "no gadget in a VR hand" : "no body yaw");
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
    // (Its own place: gadget 2's, the left shoulder, for slot 5; gadget 1's, the right, for 2 to 4. A bag sits in 2 to 4 in every kit, C4 and the mines in 5.)
    f.place = bodyzones::BodyPoint(eyes, yaw, slots.current == 5 ? bodyzones::kGadget2 : bodyzones::kGadget1, false, size);
    const bagthrow::Result r = g_bagHand.Update(f);
    const char* what = bagthrow::NameOf(kind);
    switch (r.event) {
    case bagthrow::Event::Held: Log("Gadget: %s held by the %s hand's grip", what, side ? "right" : "left"); break;
    case bagthrow::Event::Lost: Log("Gadget: %s's hand lost while held: not let go of", what); break;
    case bagthrow::Event::PutBack: {
        const int back = g_bagSlotBefore == 0 || g_bagSlotBefore == 1 ? g_bagSlotBefore + 1 : 1;
        Log("Gadget: %s put back at its shoulder: the weapon before's key (%d) %s", what, back, input::SelectKey(back) ? "pressed" : "not sent");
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
        const bool setDown = bagthrow::SetDown(kind);
        const bool thrown = r.event == bagthrow::Event::Thrown && !setDown;
        const posewire::V velocity = setDown ? posewire::V{0, 0, 0} : posewire::V{r.velocity.x, r.velocity.y, r.velocity.z};
        if (throwwire::FromRoom(h, aim ? &a : nullptr, velocity, {r.position.x, r.position.y, r.position.z}, t)) {
            const float v[3] = {t.velocity.x, t.velocity.y, t.velocity.z}, o[3] = {t.offset.x, t.offset.y, t.offset.z};
            if (kind == bagthrow::kBeacon || kind == bagthrow::kTugs) {
                g_placedKind = kind, g_placedSide = side, g_placedAt = t.offset, g_placeAsked = now;
                placecheck::Aim(t.offset.x, t.offset.z, kind == bagthrow::kBeacon);
                break;  // (PlaceStep sets it down)
            }
            const bool went =
                input::ThrowGadget(kind, v, o, thrown ? "a gadget thrown by hand" : setDown ? "a gadget set down by hand" : "a gadget let go of slowly");
            Log("Gadget: %s %s at %.1f m/s%s", what, thrown ? "thrown" : setDown ? "set down below the hand" : "let go at the hand",
                std::sqrt(posewire::Dot(t.velocity, t.velocity)), went ? "" : " (a throw already under way: this one not sent)");
        } else {
            Log("Gadget: %s let go, but no body frame (no flat forward): not let go of", what);
        }
        break;
    }
    default: break;
    }
}
