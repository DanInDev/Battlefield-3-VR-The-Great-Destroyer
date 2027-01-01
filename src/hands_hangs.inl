// Part of hands.cpp: what hangs on the body: the sling, the hip, the chest, the shoulders (#55, #95, #97)
// Included there where it stood, inside its unnamed namespace, with its includes and its state; not compiled alone. The fork's own code, kept out
// of the original's file so upstream merges meet one line instead of it.

// The primary on the sling (#55, the owner's BF4-VR layout; BF4-VR's src/body/arm_pose.cpp publish_sling_primary): the kit's slot 0 gun, once the mod's
// hands have held it this life, hangs at bodyzones' sling place while another weapon is out, drawn from its draws kept while it was in hand (skin::SetSling,
// gunhost). Only with the together holsters on (togetherdraw::On: [together] holsters 1). head and fromHead: Update's (the room's head, the room into
// the view's space).
// The sidearm at the right hip (#95; BF4-VR's weapon_swap.cpp #171: a released pistol goes to the hip, in the sling's pose) the same way: the kit's slot
// 1 gun, once the mod's hands have held it this life, hangs at bodyzones' hip place while another weapon is out or it's let go of.
struct SlingState {
    float palm[3] = {};              // its right palm on its frame (the hang's grip)
    char name[gunslots::kName] = ""; // its slot's blueprint when it was held: another (a new kit) forgets it
    float bodyYaw = 0.0f;
    bool haveYaw = false;
    bool hung = false;
    ULONGLONG keptAt = 0;  // (#120: last drawn at the right hand while the left had a grenade, and where: a let-go flies from there)
    float keptFrom[12] = {};
    bool atHandSaid = false;  // (#131: "in the right hand from the press" said for this draw)
    ULONGLONG flightAt = 0;  // a let-go's flight there began (0: none under way)
    float flightFrom[12] = {};
    ULONGLONG saidAt = 0;  // the once-a-second line
    ULONGLONG hungSince = 0;  // on the body itself since then, and its save asked for, once a hang (itemcache.h)
    bool saveAsked = false;
    uint32_t candidate = 0;  // the kind in the hands now, and since when (taken after kHangSettleMs)
    ULONGLONG candidateSince = 0;
};
SlingState g_hang[skin::kHangs];
// What each place last carried, kept through a death and a respawn (the owner, 2026-12-16: "make the objects like grenade and knife persistent"): its
// kind, blueprint and hang state. A new life with the same thing in that slot of the kit hangs it at once from the draws kept before, no draw needed;
// Sweep keeps these kinds (gunhost's copies are the mod's own buffers, the game's states held by reference: safe after the game's own let go).
struct HangKnown {
    uint32_t kind = 0;
    SlingState st;
};
HangKnown g_hangKnown[skin::kHangs];

// The kit swept at a life's start (kitsweep.h, the owner 2026-12-21: every item in 3D at its body place from the first spawn): each item not kept yet
// selected by its key for a moment, its draws kept hidden (skin::SetSweepHidden), the primary held at the right hand meanwhile, the fire held back.
// g_sweeping: last frame's word (HangStep runs before the sweep's step): the primary at the hand, the items' VR-hand drawing off, the hang's settle short.
kitsweep::Sweep g_kitSweep;
bool g_sweeping = false;
bool KitSweeping() { return g_sweeping; }
// An item's kind is its row's (never a lagging hand's): kept once its slot has been current this long. In play as in the sweep (2026-12-27): the M67 no
// hand holds is put back after 0.6 s and the ammo box thrown after 0.8 s, so at a gun's second neither was ever kept.
constexpr ULONGLONG kItemSettleMs = 300;

// The primary at the right hand while the sweep has another weapon out: the gun along the controller's aim ray (its barrel, the gun's z, ahead: the aim's
// -z; its top, y, up the aim's y), its right palm (palmOnGun, on its frame) at the drawn glove's palm, as the knife in hand is placed (KnifeInHand); with
// free hands awake (their grasp has the swept item, the bench's sidearm) at the right controller's grip point instead.
bool SweepPrimaryPose(const float* fromHead, const float* palmOnGun, float* pose) {
    XrPosef aim, grip;
    if (!input::AimPose(aim))
        return false;
    float controller[12], room[12], palm[3];
    if (!g_freeOn && g_rightSeen) {
        std::memcpy(palm, g_rightPalm, sizeof(palm));
    } else if (HandPoseOf(1, grip)) {
        const float at[3] = {grip.position.x, grip.position.y, grip.position.z};
        Transform(fromHead, at, palm);
    } else {
        return false;
    }
    PoseMatrix(aim, controller);
    Compose(fromHead, controller, room);
    for (int r = 0; r < 3; ++r)
        room[r * 4 + 3] = palm[r];
    const float onPalm[12] = {-1, 0, 0, palmOnGun[0], 0, 1, 0, -palmOnGun[1], 0, 0, -1, palmOnGun[2]};  // (R = diag(-1, 1, -1); -R palm)
    Compose(room, onPalm, pose);
    return hostrules::Finite(pose, 12);
}

struct HangPlace {
    int slot;              // the kit's slot that hangs there (-1: an item's, found by its blueprint name: itemrows.h)
    bodyzones::V3 offset;  // bodyzones' place
    const char* tag;       // the log's
    const char* what;
    const char* at;
};
const HangPlace kHangPlaces[skin::kHangs] = {
    {0, bodyzones::kSling, "Sling:", "the primary", "the sling"},
    {1, bodyzones::kHip, "Hip:", "the sidearm", "the hip"},
    {-1, bodyzones::kKnife, "Chest:", "the knife", "the left chest"},
    {-1, bodyzones::kGrenade, "Chest:", "the M67", "the right chest"},
    {-1, bodyzones::kGadget1, "Shoulder:", "gadget 1", "the right shoulder"},
    {-1, bodyzones::kGadget2, "Shoulder:", "gadget 2", "the left shoulder"},
};
static_assert(itemrows::kKnifePlace == skin::kHangKnife && itemrows::kGrenadePlace == skin::kHangGrenade && itemrows::kGadget1Place == skin::kHangGadget1 &&
                  itemrows::kGadget2Place == skin::kHangGadget2,
              "itemrows' places are skin.h's");

void HangForget(int i, const char* why) {
    if (g_hangKind[i]) {
        g_hangKnown[i] = HangKnown{g_hangKind[i], g_hang[i]};
        g_hangKnownKind[i] = g_hangKind[i];
        g_hangKnown[i].st.hung = false;
        g_hangKnown[i].st.flightAt = 0;
        g_hangKnown[i].st.candidate = 0;
        Log("%s %s forgotten (%s); remembered for a new life with it in the kit", kHangPlaces[i].tag, kHangPlaces[i].what, why);
    }
    g_hangKind[i] = 0;
    g_hang[i] = SlingState{};
    skin::SetHang(i, 0, 0, nullptr);
}

void HangStep(int i, const XrPosef& head, const float* fromHead, const skin::HeldNowOut& held, const gunslots::Slots& slots) {
    const HangPlace& place = kHangPlaces[i];
    SlingState& st = g_hang[i];
    uint32_t& kind = g_hangKind[i];
    // The knife and the M67 (#55): their slot by their blueprint, their kind their row's draw (never a palm: drawn upright, itemrows::ItemHang).
    const itemrows::Row* item = nullptr;
    const int slot = place.slot >= 0 ? place.slot : itemrows::SlotFor(i, slots.name, gunslots::kSlots, &item);
    if (slot < 0) {
        g_itemAtHand[i] = false;  // (none of it in the kit: never in a hand)
        if (kind || st.hung)
            HangForget(i, "not in the kit");
        return;
    }
    if (kind && std::strcmp(st.name, slots.name[slot]) != 0)
        HangForget(i, "another weapon in its slot of the kit");
    // A new life (or a kit back) with what this place carried before: hung at once from its kept draws, never waiting for a draw in the hands.
    // Nothing of it this run: from its save (itemcache.h), taken as if it had hung here before.
    if (!kind && slots.name[slot][0] && (!g_hangKnown[i].kind || std::strcmp(g_hangKnown[i].st.name, slots.name[slot]) != 0 || !gunhost::Ready(g_hangKnown[i].kind, GetTickCount64()))) {
        itemcache::Item saved;
        if (itemcache::Take(slots.name[slot], saved) && saved.place == i && (!item || saved.kind == item->count)) {
            HangKnown back;
            back.kind = saved.kind;
            strcpy_s(back.st.name, slots.name[slot]);
            std::memcpy(back.st.palm, saved.palm, sizeof(back.st.palm));
            g_hangKnown[i] = back;
            g_hangKnownKind[i] = back.kind;
        }
    }
    const HangKnown& known = g_hangKnown[i];
    bool knownFree = true;  // (never a kind another place has: one gun can't hang at two)
    for (int other = 0; other < skin::kHangs; ++other)
        if (other != i && g_hangKind[other] == known.kind)
            knownFree = false;
    if (!kind && known.kind && knownFree && slots.name[slot][0] && std::strcmp(known.st.name, slots.name[slot]) == 0 &&
        gunhost::Ready(known.kind, GetTickCount64())) {
        kind = known.kind;
        st = known.st;
        Log("%s %s (%s, its body %u indices) taken back from before: hung from the draws kept then, no draw needed", place.tag, place.what, slots.name[slot],
            kind);
    }
    // Its kind taken only once it has held still in the hands for kHangSettleMs (BF4-VR's sling_primary settle_seconds): at a switch the hands still
    // report the gun before for a few frames (the bench, 2026-12-14: the M1911 kept as the M16A4's body, 17013 indices, the frame its slot came), and
    // never a kind another place has (one gun can't hang at two).
    const uint32_t handKind = item ? item->count : held.id;
    bool inHand = slots.current == slot && (item || (held.held && held.id && held.palms));
    for (int other = 0; other < skin::kHangs && inHand; ++other)
        if (other != i && g_hangKind[other] == handKind)
            inHand = false;
    const ULONGLONG nowSettle = GetTickCount64();
    if (!inHand || handKind != st.candidate) {
        st.candidate = inHand ? handKind : 0;
        st.candidateSince = nowSettle;
    }
    constexpr ULONGLONG kHangSettleMs = 1000;
    inHand = inHand && nowSettle - st.candidateSince >= (item || (g_sweeping && i != skin::kHangSling) ? kItemSettleMs : kHangSettleMs);
    if (inHand && handKind != kind) {
        kind = handKind;
        g_hangKnown[i] = HangKnown{};  // (one kind per place kept at most: the one in use now; gunhost keeps kMostKinds, one per place)
        g_hangKnownKind[i] = 0;
        if (item)
            std::memset(st.palm, 0, sizeof(st.palm));
        else
            std::memcpy(st.palm, held.rightPalm, sizeof(st.palm));
        strcpy_s(st.name, slots.name[slot]);
        Log("%s %s (%s, its body %u indices) in the hands: its draws kept for %s", place.tag, place.what, slots.name[slot], handKind, place.at);
    }
    // The body's yaw follows the head's lazily (bodyzones::Zones' slack), as the draw zones' do.
    const bodyzones::Q4 q{head.orientation.x, head.orientation.y, head.orientation.z, head.orientation.w};
    const float len = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    // (Hung while another slot is out, or while it is the game's weapon itself but let go of: put away there, #67, #95.)
    // (And the M67 the game's weapon with no VR hand holding one: on the chest, the game's own view of it in its arms left out, 2026-12-28.)
    const bool letGo = slots.current == slot && (item ? i == skin::kHangGrenade && !g_grenadeHands.Holding() && !g_sweeping
                                                      : g_stowedNow.load(std::memory_order_relaxed) || g_gunKept.LetGo() == slot);  // (#120: let go of during a grenade's hold)
    // (The M67 with none left, as the server tells the count: off the chest, as a real vest's last grenade gone; kept for when more come.)
    const bool spent = i == itemrows::kGrenadePlace && posebridge::ServerGrenades() == 0;
    // (#124: the M67 in a VR hand from the grab on, the game still bringing it out: off the chest, drawn in that hand at once, not a bare fist for its
    // switch; and in a hand only while one holds it: the game's M67 left out after a throw is in neither, so that hand is free for the next.)
    const bool grenadeHeld = i == skin::kHangGrenade && g_grenadeHands.Holding();
    bool hang = kind && !spent && ((slots.current != slot && !grenadeHeld) || letGo) && std::isfinite(len) && len > 0.5f && gunhost::Ready(kind, GetTickCount64());
    float pose[12];
    // (The kit sweep: the primary stays at the right hand while the items' keys have another weapon out, never put on the sling for it.)
    const bool sweepHeld = hang && i == skin::kHangSling && g_sweeping && slots.current != slot;
    // (#131: a gun asked out by a grip here, the right hand empty: in that hand at once, its hung draw, till the game's own comes; the review's
    // measure: 170-340 ms from the press to the slot, the hand empty all that while before)
    // Kept past the slot's switch, till the hand takes the game's own gun (the grasp no longer stowed: let go of here) or the arrival's draw gives up
    // (DrawAtHand(-1)), never on the body between (the review of a726f23: hand, sling, hand). Only with the grip still held (a tap: no gun in an open
    // hand) and nothing else in the right hand (the knife or the M67 drawn there).
    const int atHandSlot = g_drawAtHandSlot.load(std::memory_order_relaxed);
    if (atHandSlot >= 0 && atHandSlot == slot && g_grasp.holder != grasp::Holder::kStowed)
        g_drawAtHandSlot.store(-1, std::memory_order_relaxed);  // (in the hand: done)
    const bool drawAtHand = kind && !item && atHandSlot >= 0 && atHandSlot == slot && g_grasp.holder == grasp::Holder::kStowed && SqueezeOf(1) >= 0.5f &&
                            g_itemHand != 1 && GetTickCount64() - g_drawAtHandAt.load(std::memory_order_relaxed) < kDrawAtHandMs &&
                            std::isfinite(len) && len > 0.5f && gunhost::Ready(kind, GetTickCount64());
    if (!drawAtHand && st.atHandSaid) {
        Log("%s %s (%s) no longer drawn at the hand: %s", place.tag, place.what, st.name,
            g_grasp.holder != grasp::Holder::kStowed ? "the hand has the game's own gun" : SqueezeOf(1) < 0.5f ? "the grip let go of" :
            g_itemHand == 1 ? "an item in the right hand" : "the draw given up (no gun came, or its time out)");
        st.atHandSaid = false;
    }
    bool atKept = false;  // (#120: at the right hand, not on the body)
    if (drawAtHand) {
        hang = SweepPrimaryPose(fromHead, st.palm, pose);
        if (hang && !st.atHandSaid)
            Log("%s %s (%s) in the right hand from the grip's press, the game still switching (#131)", place.tag, place.what, st.name);
        st.atHandSaid = hang;
        st.haveYaw = false;
    } else if (atKept = hang && !item && g_gunKeptSlot == slot && g_itemHand != 1 && SweepPrimaryPose(fromHead, st.palm, pose); atKept) {
        st.haveYaw = false;
        st.keptAt = GetTickCount64();
        std::memcpy(st.keptFrom, pose, sizeof(st.keptFrom));  // (#120: the left holds a grenade, this hand still the gun: in it, not on the body; gunkept.h)
    } else if (sweepHeld) {
        hang = SweepPrimaryPose(fromHead, st.palm, pose);
        if (hang && !st.hung)
            Log("%s %s (%s) held at the right hand while the kit sweep keeps the items (another weapon the game's)", place.tag, place.what, st.name);
        st.haveYaw = false;
    } else if (hang) {
        const bodyzones::Q4 unit{q.x / len, q.y / len, q.z / len, q.w / len};
        const bodyzones::V3 forward = bodyzones::Rotate(unit, {0.0f, 0.0f, -1.0f});
        const float headYaw = std::atan2(-forward.x, -forward.z);
        // (The draw zones' own yaw when they have one, so the gun hangs where a grab there draws it: the review of dd21f72.)
        if (float zonesYaw = 0.0f; togetherdraw::BodyYaw(zonesYaw))
            st.bodyYaw = zonesYaw;
        else
            st.bodyYaw = st.haveYaw ? hostrules::FollowYaw(st.bodyYaw, headYaw, bodyzones::Config{}.yawSlack) : headYaw;
        st.haveYaw = true;
        const bodyzones::V3 eyes = bodyzones::LevelHead({head.position.x, head.position.y, head.position.z}, unit);
        const bodyzones::V3 at = bodyzones::BodyPoint(eyes, st.bodyYaw, place.offset, false, bodyzones::SizeFor({config::Get().togetherHeight, 0.0f, 0.0f}));
        const float point[3] = {at.x, at.y, at.z};
        float hangOn[12], room[12];
        if (item)
            itemrows::ItemHang(hangOn);  // (the knife and the M67 upright on the chest)
        else
            hostrules::SlingHang(st.palm, hangOn);  // (BF4-VR: the pistol at the hip in the sling's pose, barrel 75 degrees down)
        hostrules::BodyRoom(point, st.bodyYaw, hangOn, room);
        Compose(fromHead, room, pose);
        hang = hostrules::Finite(pose, 12);
        // A let-go flies there (#67), as a gun picked up flies into the hand: from where the hand held it a moment ago, over kSlingFlight seconds, eased.
        const ULONGLONG nowMs = GetTickCount64();
        if (hang && !st.hung) {
            st.flightAt = letGo && g_slingFromAt && nowMs - g_slingFromAt < 200 ? nowMs : 0;
            if (st.flightAt)
                std::memcpy(st.flightFrom, g_slingFrom, sizeof(st.flightFrom));
            else if (st.keptAt && nowMs - st.keptAt < 200)
                st.flightAt = nowMs, std::memcpy(st.flightFrom, st.keptFrom, sizeof(st.flightFrom));
        }
        constexpr float kSlingFlight = 0.3f;
        if (hang && st.flightAt) {
            const float k = static_cast<float>(nowMs - st.flightAt) / (kSlingFlight * 1000.0f);
            if (k >= 1.0f) {
                st.flightAt = 0;
            } else {
                const float e = k * k * (3.0f - 2.0f * k);
                float mix[12];
                BlendAbout(st.flightFrom, pose, e, st.palm, mix);  // (about the palm: the grip flies straight)
                if (hostrules::Finite(mix, 12))
                    std::memcpy(pose, mix, sizeof(mix));
            }
        }
        if (hang && !st.hung)
            Log("%s %s (%s) hung at %s, %s: its palm at (%.2f %.2f %.2f), the eyes at (%.2f %.2f %.2f), the body's yaw %.0f degrees", place.tag, place.what,
                st.name, place.at, letGo ? "let go of (flying there)" : "another slot in hand", point[0], point[1], point[2], eyes.x, eyes.y, eyes.z,
                st.bodyYaw * 57.29578f);
    } else {
        st.haveYaw = false;
    }
    // The knife held by the VR hand (BF4-VR's knife_in_hand, the owner 2026-12-16): while it is the game's weapon, drawn from its kept draws at the right
    // controller (itemrows::KnifeInHand, weapon.txt "knifehand"), the game's own drawn knife left out (skin::SetItemInHand) and the right glove a fist on it.
    // The knife (BF4-VR's knife_in_hand, the owner 2026-12-16) or the M67 (#54: the grenade drawn in the hand) in a VR hand: while it is the game's weapon,
    // drawn from its kept draws at that hand's controller (itemrows::KnifeInHand, GrenadeInHand; weapon.txt "knifehand", "grenadehand"), the game's own draw
    // of it left out (skin::SetItemInHand, SlingStep's pick). The knife in the right; the M67 in the hand holding it (the off hand unless the gun hand took it).
    bool atHand = false;
    int side = 1, partBone = -1;
    float part[12] = {};
    if (item && item->hands) {
        // A gadget in the VR hands (#97: the defibrillator's paddles, one in each; the repair tool in the right alone): while it is the game's weapon, each
        // part on its own hand's glove as the game's hand holds it (itemrows::PartInHand), the right's its frame. Only with each holding glove the player's
        // own: else the game's arms and item, as before.
        // (The T-UGS in the left alone (#97): its frame on the left glove, the right hand free; the gun hand's glove and controller not needed for it.)
        const bool both = itemrows::BothHands(item->hands);
        const bool leftOnly = itemrows::OneHand(item->hands) == 0;
        side = leftOnly ? 0 : 1;
        const bool gloves = leftOnly ? g_leftPalmHave : g_rightSeen && (!both || g_leftPalmHave);
        if (kind && slots.current == slot && skin::GadgetHand() && !g_freeOn && gloves && !g_sweeping) {
            itemrows::PartInHand(item->hands[side], g_gloveNow[side], pose);
            atHand = hostrules::Finite(pose, 12);
            if (both) {
                itemrows::PartInHand(item->hands[0], g_gloveNow[0], part);
                partBone = item->hands[0].bone;
                atHand = atHand && hostrules::Finite(part, 12);
            }
        }
        if (atHand != g_itemAtHand[i])
            Log("%s %s %s", place.tag, item->what,
                !atHand   ? "not in the VR hands (put away, not kept yet, gadgethand 0, or a glove not the player's)"
                : both    ? "in both hands: a part drawn at each glove from its kept draws (the game's own left out)"
                : leftOnly ? "in the left hand: drawn at its glove from its kept draws (the game's own left out)"
                           : "in the right hand: drawn at its glove from its kept draws (the game's own left out)");
        g_itemAtBoth[i] = both;
        g_itemAtHand[i] = atHand;
        g_itemAtSide[i] = side;
        g_itemAtKind[i] = atHand ? kind : 0;
    } else if (i == skin::kHangKnife || i == skin::kHangGrenade) {
        const bool knife = i == skin::kHangKnife;
        side = knife ? 1 : g_grenadeHands.Holding() ? g_grenadeHands.Holder() : 0;
        float turn[3], at[3];
        bool hold = false;
        XrPosef grip, aim;
        // (Turned by the controller's aim, its ray, as the rifle is (the grip pose tilts along the fist), at the drawn glove's own palm point, the view's. The
        // right only where its glove can close round it (RightGlove: free hands asleep, its controller seen); the left only while its glove is the player's.)
        const bool byTest = g_test[side].on && g_test[side].step.where != freetest::Where::kStandIn;
        const bool gloveFollows = side == 1 ? !g_freeOn && g_rightSeen : g_leftPalmHave;
        const bool on = knife ? skin::KnifeHand(turn, at) : skin::GrenadeHand(turn, at);
        if (item && kind && (knife ? slots.current == slot : grenadeHeld) && !g_sweeping && gloveFollows && on && HandPoseOf(side, grip) &&
            (side == 1 && !byTest ? input::AimPose(aim) : input::AimFromGrip(side, grip, aim))) {
            float onGrip[12], controller[12], room[12];
            if (knife && !skin::KnifeOnRay()) {
                razorhold::Place(g_gloveNow[1], pose);  // (as the game holds it, on the glove: its fingers RightGlove's, #119)
                hold = true;
            } else if (knife)
                itemrows::KnifeInHand(turn, at, onGrip);
            else
                itemrows::GrenadeInHand(turn, at, onGrip);
            PoseMatrix(aim, controller);
            Compose(fromHead, controller, room);  // (the aim in the view's space)
            const float* palm = side == 1 ? g_rightPalm : g_leftPalmNow;
            for (int r = 0; r < 3; ++r)
                room[r * 4 + 3] = palm[r];
            if (!hold)
                Compose(room, onGrip, pose);
            atHand = hostrules::Finite(pose, 12);
            float back[12], in[12];
            if (hold && atHand && !g_itemAtHand[i] && knifehand::Invert(room, back)) {  // (what the others see it held by: skeleton.lua heldBase, heldAt)
                Compose(back, pose, in);
                Log("Knife: held at %.3f %.3f %.3f m in the aim axes at the palm, its axes %.3f %.3f %.3f / %.3f %.3f %.3f / %.3f %.3f %.3f", in[3], in[7], in[11],
                    in[0], in[4], in[8], in[1], in[5], in[9], in[2], in[6], in[10]);
            }
        }
        if (atHand != g_itemAtHand[i])
            Log("%s %s %s", place.tag, place.what,
                atHand ? (side == 1 ? "in the right hand: drawn at its controller from its kept draws (the game's own left out)"
                                    : "in the left hand: drawn at its controller from its kept draws (the game's own left out)")
                       : "not in a VR hand (put away, not kept yet, its weapon.txt line 0, or that hand's glove not the player's)");
        g_itemAtHand[i] = atHand;
        g_itemAtSide[i] = side;
        g_itemAtKind[i] = atHand ? kind : 0;
    } else {
        g_itemAtHand[i] = false;
    }
    if (!hang && st.hung)
        Log("%s %s off %s (%s)", place.tag, place.what, place.at, slots.current == slot ? "in hand again" : !kind ? "forgotten" : "its kept draws not ready");
    // Put away for a second, its draws as they stay there: saved for the next run's first spawn (itemcache.h).
    if (!hang || drawAtHand || sweepHeld || atKept)
        st.hungSince = 0;
    else if (!st.hungSince)
        st.hungSince = GetTickCount64();
    if (!hang)
        st.saveAsked = false;
    if (st.hungSince && !st.saveAsked && GetTickCount64() - st.hungSince >= 1000) {
        st.saveAsked = true;
        itemcache::PutAway(kind, slots.name[slot], i, st.palm);
    }
    st.hung = hang && !atKept;
    skin::SetHang(i, inHand ? kind : 0, hang || atHand ? kind : 0, hang || atHand ? pose : nullptr, letGo || atHand,
                  atHand ? partBone : -1, atHand && partBone >= 0 ? part : nullptr);
    if (const ULONGLONG now = GetTickCount64(); (hang || atHand) && now - st.saidAt >= 1000) {
        st.saidAt = now;
        uint32_t byEye[3] = {};
        skin::TakeHangPasses(i, byEye);
        gunhost::KindInfo info;
        const bool kept = gunhost::Info(kind, info);
        Log("%s the %s drawn at %s in the second: passes left %u, right %u, eye not known %u; kept: %s", place.tag, st.name,
            atHand ? (partBone >= 0 ? "both hands" : side == 1 ? "the right hand" : "the left hand") : atKept ? "the right hand (#120)" : place.at, byEye[1], byEye[2],
            byEye[0], kept ? info.draws : "nothing");
    }
}

// The kit sweep's step (kitsweep.h), after every place's HangStep: what's kept now, the key to press, the item hidden. slots null: no soldier (or the
// holsters off): the sweep let go of, the next life sweeps again.
void KitSweepStep(const gunslots::Slots* slots, const skin::HeldNowOut& held) {
    kitsweep::In in;
    in.on = slots && togetherdraw::On() && skin::KitSweep();
    in.life = slots != nullptr;
    if (slots) {
        in.current = slots->current;
        in.primarySlot = skin::kHangSling;  // (the kit's slot 0: kHangPlaces[0].slot)
        for (int i = 0; i < skin::kHangs; ++i) {
            const int s = kHangPlaces[i].slot >= 0 ? kHangPlaces[i].slot : itemrows::SlotFor(i, slots->name, gunslots::kSlots);
            in.slot[i] = s >= 0 && slots->name[s][0] ? s : -1;
            in.kept[i] = g_hangKind[i] && gunhost::Ready(g_hangKind[i], GetTickCount64());
        }
        in.primaryKept = in.kept[skin::kHangSling];
    }
    in.pickAt = input::LastPickAt();
    in.fireAt = input::FireAskedAt();
    in.now = GetTickCount64();
    const kitsweep::Out o = g_kitSweep.Step(in);
    if (o.said) {
        const int p = o.donePlace;
        Log("Kit sweep: %s%s%s", p >= 0 ? kHangPlaces[p].what : "", p >= 0 ? " " : "", o.said);
    }
    if (o.key) {
        const bool sent = input::SelectKey(o.key);
        Log("Kit sweep: key %d %s (%s)", o.key, sent ? "pressed" : "not sent (bf3 not in front, or the launcher's shot under way)",
            o.place >= 0 ? kHangPlaces[o.place].what : "the primary back");
    }
    g_sweeping = o.sweeping;
    input::HoldBackFire(o.sweeping);
    // (The item being kept hidden: an item's its row's draw; the sidearm's the gun in the hands now once it isn't the primary's.)
    uint32_t hidden = 0;
    if (o.place >= 0 && slots) {
        const itemrows::Row* row = nullptr;
        if (kHangPlaces[o.place].slot < 0 && itemrows::SlotFor(o.place, slots->name, gunslots::kSlots, &row) >= 0 && row)
            hidden = row->count;
        else if (o.place == skin::kHangHip && slots->current == kHangPlaces[o.place].slot && held.id && held.id != g_hangKind[skin::kHangSling])
            hidden = held.id;
    }
    skin::SetSweepHidden(hidden);
}

// An item of the kit takes the hands (FreeHands, as KnifeTakesHands for the campaign's knife): the game draws it, or has it in hand kept, and no gun for
// more than two frames: free hands sleep for it at once, not 30 frames after the gun's last draw (the game's whole arm and knife at the view till then: #118).
bool ItemTakesHands() {
    if (!g_on || !togetherdraw::On() || g_sweeping)
        return false;
    const int gunAgo = skin::GunDrawnFramesAgo();
    if (gunAgo >= 0 && gunAgo <= knifehand::kGunFrames)
        return false;
    const uint32_t drawn = skin::ItemDrawnNow();
    if (!itemrows::Holdable(drawn))
        return false;
    for (const int i : {skin::kHangKnife, skin::kHangGrenade, skin::kHangGadget1, skin::kHangGadget2})
        if (g_hangKind[i] == drawn)
            return true;
    return false;
}

void SlingStep(const XrPosef& head, const float* fromHead, const skin::HeldNowOut& held) {
    // (An item in a VR hand only while HangStep finds it so: never left on with the holsters off or no soldier.)
    auto knifeOff = [](const char* why) {
        if (g_itemHand >= 0)
            Log("Item: none in a VR hand (%s)", why);
        g_itemHand = -1;
        g_itemBoth = false;
        g_itemHandNow.store(-1, std::memory_order_relaxed);
        g_itemWhatNow.store(0, std::memory_order_relaxed);
        std::memset(g_itemAtHand, 0, sizeof(g_itemAtHand));
        skin::SetItemInHand(0);
    };
    if (!togetherdraw::On()) {
        skin::SetItemsHosted(false);
        g_itemTakes = false;
        g_itemUpNow = false;
        KitSweepStep(nullptr, held);
        knifeOff("the together holsters off");
        for (int i = 0; i < skin::kHangs; ++i)
            if (g_hangKind[i] || g_hang[i].hung)
                HangForget(i, "the together holsters off");
        return;
    }
    gunslots::Slots slots;
    if (!posebridge::GunSlots(slots) || slots.current < 0) {
        skin::SetItemsHosted(false);
        g_itemTakes = false;
        g_itemUpNow = false;
        KitSweepStep(nullptr, held);
        knifeOff("no soldier");
        for (int i = 0; i < skin::kHangs; ++i)
            if (g_hangKind[i])
                HangForget(i, "no soldier: the slots aren't known");
        return;
    }
    slots.current = underbarrel::HeldSlot(slots);  // (the launcher under the rifle selected: the rifle is in the hands, not on the sling too, #78)
    for (int i = 0; i < skin::kHangs; ++i)
        HangStep(i, head, fromHead, held, slots);
    if (g_sweeping || !itemcache::Reading())  // (its saves read first, itemcache.h)
        KitSweepStep(&slots, held);
    // The item in a hand this frame (the knife's place first, then the M67's and the gadgets': the game has one weapon out): its hand for the gloves, its kind left out of
    // the game's draws.
    int hand = -1, what = 0;
    uint32_t inHand = 0;
    bool both = false;
    for (const int i : {skin::kHangKnife, skin::kHangGrenade, skin::kHangGadget1, skin::kHangGadget2})
        if (g_itemAtHand[i] && hand < 0) {
            hand = g_itemAtSide[i], inHand = g_itemAtKind[i], what = i == skin::kHangKnife ? 1 : i == skin::kHangGrenade ? 2 : 0;
            both = (i == skin::kHangGadget1 || i == skin::kHangGadget2) && g_itemAtBoth[i];
        }
    g_itemBoth = both;
    g_itemHand = hand;
    g_itemHandNow.store(hand, std::memory_order_relaxed);
    g_itemWhatNow.store(what, std::memory_order_relaxed);
    skin::SetItemInHand(inHand);
    // The game's own draws of the kit's items left out through the switches too (itemrows::Hosts, #118), where this item can be held in a VR hand at all.
    static itemrows::Hosts s_hosts;
    const itemrows::Row* up = slots.name[slots.current][0] ? itemrows::ByName(slots.name[slots.current]) : nullptr;
    float turn[3], at[3];
    const bool words = skin::KnifeHand(turn, at) && skin::GrenadeHand(turn, at) && skin::GadgetHand();
    skin::SetItemsHosted(s_hosts.Step(words && g_rightSeen && !g_sweeping, up != nullptr, hand >= 0, GetTickCount64()));
    // (#135: a gadget only, never the knife or the M67, whose G-key throw the hands bridge with the gun kept in them; never the life's kit sweep)
    g_itemUpNow = up && up->place == itemrows::kGadget && words && g_rightSeen && !g_sweeping;
    if (g_itemUpNow)
        skin::NoteItemUp(true);
    else if (!up)
        skin::NoteItemUp(false);  // (no item of the kit the slot's: no tail over a gun's arms)  // (#135: the game's arm animations of it never in the eyes)
    g_itemTakes = ItemTakesHands();
}
