// hands.cpp's side of a gun drawn or picked being in the hand in the picture of the squeeze (holsternow.h): included once, inside hands.cpp's own unnamed
// namespace, right before FreeHands. With the word off nothing here runs but a flag's read.

// ---- What each gun was like in the hands: its hold, and the game's own hands on it, for the time before it's in them again ----
struct NowHold {
    uint32_t id = 0;
    const char* name = "gun";
    holsternow::Grip grip[2];
    bool haveGrip = false, haveFront = false;
    float right[handpose::kRightBones][12] = {};  // the game's own right hand on its pistol grip (bones 23-44 on the gun)
    float front[handpose::kBones][12] = {};       // ... and its left hand on its front (bones 0-22)
    gunprofile::Profile profile;                  // ... and its shape, for the walls: its body a copy of its own (a held gun's with its sight on it is built anew
    loose::Spec body{};                           // for each gun: hands.cpp's g_attachedBody)
    float hull[bodyfit::kMostHullLauncher][3] = {};
};
NowHold g_nowHolds[24];
int g_nowHoldsNext = 0;
NowHold* NowHoldOf(uint32_t id) {
    for (NowHold& h : g_nowHolds)
        if (id && h.id == id)
            return &h;
    return nullptr;
}
void NowNote(const gunprofile::Profile& p) {
    if (!p.id || p.pose == gunprofile::Pose::kNone || g_bridging)
        return;
    NowHold* h = NowHoldOf(p.id);
    if (!h) {
        h = &g_nowHolds[g_nowHoldsNext];
        g_nowHoldsNext = (g_nowHoldsNext + 1) % static_cast<int>(std::size(g_nowHolds));
        *h = NowHold{};
        h->id = p.id;
    }
    static uint32_t s_shapeOf = 0;
    static unsigned s_turn = 0;
    if (s_shapeOf != p.id || ++s_turn % 64 == 0) {  // (again now and then: its sight's points come a moment after it)
        s_shapeOf = p.id;
        h->profile = p;
        if (p.body) {
            h->body = *p.body;
            h->body.hullPoints = p.body->hull ? std::clamp(p.body->hullPoints, 0, static_cast<int>(std::size(h->hull))) : 0;
            for (int i = 0; i < h->body.hullPoints; ++i)
                std::memcpy(h->hull[i], p.body->hull[i], sizeof(h->hull[i]));
            h->body.hull = h->body.hullPoints ? h->hull : nullptr;
            h->profile.body = &h->body;
        }
    }
    h->name = p.name ? p.name : "gun";
    for (int s = 0; s < 2; ++s) {
        std::memcpy(h->grip[s].at, p.anchor[s], sizeof(h->grip[s].at));
        h->grip[s].up = p.up, h->grip[s].right = p.right;
    }
    if (g_haveRightGrip && g_rightGripFor == p.id) {
        std::memcpy(h->right, g_gameRightGrip, sizeof(h->right));
        h->haveGrip = true;
    }
}

// ---- The gun shown ----
struct Now {
    holsternow::State state;
    bool have = false;         // its place this frame, on the glove it's in
    float onGlove[12] = {};
    float view[12] = {};
    float aimFrom = 0.0f;      // 0: the game's aim still where it was, 1 along the gun shown
    bool solid = false;        // the solid world has its shape this frame: the hand on it goes with it
    bool lies = false;         // the gun before lies on the floor, the game drawing it there still
    uint32_t liesKind = 0;
    char name[48] = "";
    ULONGLONG at = 0;
};
Now g_now;
holsternow::KnifeWay g_nowKnife;
uint32_t g_nowStepped = 0;  // the Update the hands last ran in (NowArrives)
float g_nowDt = 0.0f;

void NowEnd(holsternow::End why) {
    const double s = static_cast<double>(GetTickCount64() - g_now.at) / 1000.0;
    uint32_t passes[2] = {};
    skin::GrabbedPasses(passes);
    const bool owed = holsternow::Over(holsternow::g_trigger, why == holsternow::End::kTaken, GetTickCount64());
    Log("Holster now: %s was shown in the %s hand %.2f s (%d frames; its own last draws in %u passes of the left eye, %u of the right): %s%s", g_now.name,
        kHandName[g_now.state.ask.side == 0 ? 0 : 1], s, g_now.state.frames, passes[0], passes[1], holsternow::Words(why),
        owed ? "; the trigger was pulled meanwhile: it fires as soon as the game lets it" : "");
    if (!g_grab.on)
        skin::SetGrabbed(0, nullptr);
    skin::HoldArms(false);
    g_now = Now{};
}

// As each Update begins, before any of its ways out: the hands not run in the one before (holsternow::Missed), nothing is shown nor owed any more.
void NowWatch() {
    if (!holsternow::Missed(g_nowStepped, g_updateSerial))
        return;
    if (g_now.state.on)
        NowEnd(holsternow::End::kStopped);
    holsternow::Drop(holsternow::g_trigger);
    g_nowKnife.away = false;
}
// The gun of his own that lies on the floor while another is shown: the mod's copy of it is drawn there in every picture, the game's own there or not (the same
// gun at the same place: HostedPose::both).
bool NowLies(int looseId) { return g_now.state.on && looseId && looseId == g_gunLoose.id; }

// before: what was in the hand (null: nothing).
bool NowBegin(const holsternow::Ask& a, const char* before, bool pick) {
    const ULONGLONG at = GetTickCount64();
    char name[48] = "the gun";
    HolsterGun(a.slot, name, sizeof(name));
    if (g_now.state.on)
        NowEnd(holsternow::End::kReplaced);
    const bool kept = a.gun && skin::LyingHostOn() && gunhost::Ready(holsternow::KeptKind(a.gun), at);
    if (!holsternow::Shows(a, kept) || g_grab.on) {
        if (a.gun)
            Log("Holster now: %s comes with the game's own first picture of it (%s)", name,
                g_grab.on ? "a gun off the floor is on its way" : "none of its draws kept yet: not in the hands since the level was loaded");
        return false;
    }
    holsternow::Begin(g_now.state, a);
    g_now.at = at;
    g_now.lies = g_graspNow.holder == grasp::Holder::kLoose && g_gunLoose.have, g_now.liesKind = g_profile.id;
    uint32_t passes[2];
    skin::GrabbedPasses(passes);  // (counted from here)
    strncpy_s(g_now.name, name, _TRUNCATE);
    holsternow::Shown(holsternow::g_trigger, a.side);
    skin::HoldArms(a.from != holsternow::From::kKnife || holsternow::Blade(a.gun));  // (a gun asked for with the knife up: the arms are empty hands' own, and a gun
                                                                                 // last drawn before the knife is none of now)
    if (a.from != holsternow::From::kKnife || pick)
        sounds::Play("take");  // (the knife's own draws and put-backs have theirs: KnifeHipStep)
    if (pick)
        input::BuzzBy(g_holsterSet.buzz, a.side, holster::kClickAmp, holster::kClickSeconds);  // (a draw's own click comes with its squeeze)
    Log("Holster now: %s in the %s hand in the picture of %s, by its own last draws%s%s%s; the game's switch behind it", name,
        kHandName[a.side], pick ? "the pick" : a.from == holsternow::From::kKnife && !holsternow::Blade(a.gun) && !g_nowKnife.shoulder ? "the knife's put-back" : "the squeeze",
        before ? ", the " : "", before ? before : "", before ? " gone from it" : "");
    return true;
}

// Straight after a change of gun is settled (OnGunChanged), before the grasp runs: the gun shown is the game's own now, in that hand: its glove on the grip
// at once, and a pull made meanwhile fires it without a let-go first.
void NowArrives(const gunprofile::Profile& p) {
    g_nowStepped = g_updateSerial;
    holsternow::Beat(holsternow::g_trigger, GetTickCount64());
    const holsternow::Ask& a = g_now.state.ask;
    if (!g_now.state.on || p.id != a.gun || g_bridging || g_grasp.holder != grasp::Holder::kHeld || g_grasp.trigger != a.side)
        return;
    if (const NowHold* h = NowHoldOf(p.id); h && h->haveGrip && g_rightGripFor != p.id) {
        std::memcpy(g_gameRightGrip, h->right, sizeof(g_gameRightGrip));
        handpose::RightToLeft(g_gameRightGrip, g_leftOnPistol);
        g_haveRightGrip = true;
        g_rightGripFor = p.id;
    }
    if (a.side == 1) {
        g_rightBlend = 1.0f;
        g_rightHold = 1;
        g_holdOutOfReachBy[1] = false;
    } else {
        g_leftGripProfile = p;
        g_glovesOnPistol = true;
        g_gripBlend = 1.0f;
    }
    if (holsternow::g_trigger.owed || holsternow::g_trigger.ready)  // (or on its way down: Over)
        g_grasp.fireReset[a.side] = true;
}

// The gun in a slot by its profile's id, a blade by its own (0: none the hands know).
uint32_t NowIn(int slot) {
    if (slot < 0 || slot >= holster::kSlots || !ammo::SlotCarried(slot))
        return 0;
    const slotkeys::Kind kind = slotkeys::KindOf(true, ammo::NameInSlot(slot));
    if (kind == slotkeys::Kind::kKnife)
        return kniferows::HoldReady() && skin::KnifeHandMode() != static_cast<int>(knifehand::Mode::kOff) ? holsternow::kKnife : 0;
    if (kind == slotkeys::Kind::kMachete)
        return skin::MacheteInHand() && skin::KnifeHandMode() != static_cast<int>(knifehand::Mode::kOff) ? holsternow::kMachete : 0;
    return UnderbarrelSlot(slot, ammo::RowInSlot(slot)) ? 0 : ProfileIdOfRow(ammo::RowInSlot(slot));
}

// Once a second: the guns he carries never idle out of the kept draws, however long they hang; another level's kit starts afresh.
void NowKeepKinds() {
    static ULONGLONG s_at = 0;
    static uint32_t s_kinds[holster::kSlots] = {};
    static bool s_other = false;
    const ULONGLONG now = GetTickCount64();
    if (now - s_at < 1000)
        return;
    s_at = now;
    const bool other = g_holster.memoForgot, fresh = other && !s_other;
    s_other = other;
    for (int k = 0; k < holster::kSlots; ++k) {
        if (fresh && s_kinds[k])
            gunhost::Forget(s_kinds[k]);
        const uint32_t id = NowIn(k);
        s_kinds[k] = holsternow::KeptKind(id);
        if (id && !fresh)
            gunhost::Touch(s_kinds[k], now);
    }
}

// The knife's switches (holsternow::KnifeStep). True: one was asked for this frame.
bool NowKnifeStep(const gunprofile::Profile& p, const holster::Frame& hf, bool enabled, bool quiet) {
    holsternow::KnifeSeen s;
    s.now = GetTickCount64();
    s.hip = &g_knifeHip;
    s.quiet = quiet, s.awake = enabled, s.inHand = g_knifeInHand >= 0 || g_knifeInNoHand.load(std::memory_order_relaxed), s.up = g_knifeHandNow.load(std::memory_order_relaxed) >= 0;
    s.picked = hf.picked, s.pickSlot = hf.pickSlot, s.gameSlot = hf.gameSlot;
    s.gun = p.id, s.wasGun = g_knifeGunId, s.wasHand = g_knifeGunHand, s.wasPut = g_sleptStowedId != 0;
    s.in = &NowIn;
    const holsternow::KnifeAsk o = holsternow::KnifeStep(g_nowKnife, s);
    if (!o.asked)
        return false;
    const bool blade = holsternow::Blade(o.ask.gun) || !o.ask.gun, none = o.ask.side != 0 && o.ask.side != 1;
    if ((none || NowBegin(o.ask, blade ? nullptr : "knife", o.pick)) && !blade)
        holsternow::KnifeGoes(g_nowKnife, s.now);
    return true;
}
// After the knife's own gate and empty hands' (Update): the knife in no hand, both hands the player's own.
void NowKnifeAway(skin::HandTargets& t) {
    if (!g_nowKnife.away || g_freeOn)
        return;
    g_knifeInHand = -1;
    t.knifeHand = -1;
    t.knifeHide = t.hideKnife = t.emptyHands = true;
}

// Each frame as FreeHands ends: a draw's key or a pick shows its gun from this very picture; one shown goes on or ends.
void NowStep(const gunprofile::Profile& p, const grasp::Frame& f, const holster::Frame& hf, const holster::Result& hr, bool enabled) {
    g_nowDt = f.dt;
    if (!holsternow::On()) {
        if (g_now.state.on)
            NowEnd(holsternow::End::kOff);
        g_nowKnife.away = false;
        return;
    }
    NowNote(p);
    NowKeepKinds();
    const grasp::Result& now = g_graspNow;
    const bool scene = g_scripted.load(std::memory_order_relaxed);
    const holster::Wait& w = g_holster.wait;
    if (NowKnifeStep(p, hf, enabled, scene || f.newLife || !g_on))
        return;
    holsternow::Ask ask;
    holsternow::Seen seen;
    seen.key = hr.key, seen.waits = w.on, seen.slot = w.slot, seen.side = w.side, seen.presses = w.presses, seen.gameWay = w.gameWay, seen.giveBack = w.giveBack;
    seen.picked = hf.picked, seen.pickSlot = hf.pickSlot, seen.gameSlot = hf.gameSlot;
    seen.held = now.holder == grasp::Holder::kHeld, seen.put = now.holder == grasp::Holder::kStowed, seen.front = now.holder == grasp::Holder::kBarrel;
    seen.by = now.trigger, seen.shown = g_now.state.on;
    const bool asks = enabled && !scene && !f.newLife && holsternow::Asks(seen, ask);
    if (asks) {
        const bool pick = ask.from == holsternow::From::kPick;
        ask.gun = NowIn(ask.slot), ask.inHand = p.id;
        if (pick && ask.gun == ask.inHand && !g_now.state.on)
            return;  // (the other gun of its very kind: nothing changes in the hand)
        if (holsternow::Blade(ask.gun))
            ask.from = holsternow::From::kKnife, ask.side = 1, g_nowKnife.shoulder = false;  // (picked, the knife comes into the right hand)
        NowBegin(ask, seen.put || !pick ? nullptr : p.name ? p.name : "gun before", pick);
        return;
    }
    if (!g_now.state.on)
        return;
    if (g_grab.on) {
        NowEnd(holsternow::End::kReplaced);
        return;
    }
    holsternow::In in;
    in.dt = f.dt;
    const bool knife = g_now.state.ask.from == holsternow::From::kKnife;
    in.awake = enabled || (knife && (holsternow::Blade(g_now.state.ask.gun) ? g_knifeHandNow.load(std::memory_order_relaxed) >= 0 : g_nowKnife.away));
    in.scene = scene, in.newLife = f.newLife;
    in.gameSlot = hf.gameSlot;
    in.gun = p.pose != gunprofile::Pose::kNone ? p.id : 0, in.bridged = g_bridging;
    const int ago = skin::GunDrawnFramesAgo();
    in.drawn = ago >= 0 && ago <= 1;
    in.held = now.holder == grasp::Holder::kHeld, in.by = now.trigger;
    in.put = now.holder == grasp::Holder::kStowed;
    in.waits = w.on && w.slot == g_now.state.ask.slot, in.keeps = w.keeps;
    if (knife)
        in.waits = g_nowKnife.shoulder && g_knifeHip.sw.kind == knifehip::SwitchKind::kShoulder, in.keeps = g_knifeHip.sw.keeps;
    in.harm = f.gameReload || hf.m320 || hf.pendingTake;
    if (const holsternow::End e = holsternow::Step(g_now.state, in); e != holsternow::End::kNone)
        NowEnd(e);
}

// A glove (side) put on a gun (its frame in the view) by a hand's bones on it (that side's own layout; root: the bone its glove goes by).
void NowGlove(skin::HandTargets& t, int side, const float* gun, const float (*bones)[12]) {
    const int root = side == 0 ? 0 : 37 - handpose::kRightFirst, count = side == 0 ? handpose::kBones : handpose::kRightBones;
    float inverse[12], pose[12], fingers[handpose::kBones][12];
    if (!Invert(bones[root], inverse))
        return;
    Compose(gun, bones[root], pose);
    for (int b = 0; b < count; ++b)
        Compose(inverse, bones[b], fingers[b]);
    if (!Finite(pose, 12) || !Finite(&fingers[0][0], count * 12))
        return;
    if (side == 0) {
        std::memcpy(t.leftPose, pose, sizeof(t.leftPose));
        std::memcpy(t.leftFingers, fingers, sizeof(t.leftFingers));
        Transform(t.leftPose, g_leftAnchor, t.leftWrist);
    } else {
        std::memcpy(t.rightGlovePose, pose, sizeof(t.rightGlovePose));
        std::memcpy(t.rightFingers, fingers, sizeof(t.rightFingers));
        t.rightGlove = skin::kRightOwn;
    }
    t.fingersOnGun[side] = true;
}

// The knife shown: its hand's glove with the game's own hold on it, as KnifeInHandStep and KnifeRightGlove have it once it's the game's.
void NowBlade(skin::HandTargets& t) {
    const holsternow::Ask& a = g_now.state.ask;
    float firm[knifehand::kBones][12];
    knifehand::GloveHand(knifehand::Hold::kSteady, !skin::KnifeHandLoose(), g_knifeTable, firm, a.gun == holsternow::kMachete);
    if (a.side == 0) {
        if (!t.left)
            return;
        handpose::RightToLeft(firm, t.leftFingers);
    } else {
        if (!g_rightSeen)
            return;
        std::memcpy(t.rightGlovePose, g_rightFree, sizeof(t.rightGlovePose));
        std::memcpy(t.rightFingers, firm, sizeof(t.rightFingers));
        t.rightGlove = skin::kRightOwn;
    }
    g_now.have = true;
}
// A gun's frame at the left controller by its own grip, as FreeHands has it once awake (it's asleep with the knife up).
bool NowAtLeft(const holsternow::Grip& g, const float* fromHead, const float* toView, float* out) {
    XrPosef grip{}, aim{};
    if (!HandPoseOf(0, grip) || !input::AimFromGrip(0, grip, aim))
        return false;
    const float flip[9] = {-1, 0, 0, 0, 1, 0, 0, 0, -1};
    float aimTurn[9], turn[9], gunTurn[9], raise[9], held[9], at[3];
    QuatToMatrix(aim.orientation, aimTurn);
    Mul3(toView, aimTurn, turn);
    Mul3(turn, flip, gunTurn);
    SightsTurn(g.up, g.right, raise);
    Mul3(gunTurn, raise, held);
    const float room[3] = {grip.position.x, grip.position.y, grip.position.z};
    Transform(fromHead, room, at);
    PlaceAt(held, g.at, at, out);
    return Finite(out, 12);
}

// The gun shown at walls and on cover, as the game's own in a hand is (SolidGun, which leaves these frames to this): by its own shape, so the game's own goes on
// from the same push as it takes over. pose: its frame as the hand has it (null: not known this frame); front: the other hand is on its front.
bool NowSolid() { return g_now.state.on && !holsternow::Blade(g_now.state.ask.gun) && solidrun::Any(); }
void NowSolidGun(const skin::HandTargets& t, const float* fromHead, const float* toView, const NowHold* h, const float* pose, bool front, float* move) {
    move[0] = move[1] = move[2] = 0.0f;
    g_now.solid = false;
    if (!NowSolid())
        return;
    const int s = g_now.state.ask.side;
    const uint32_t gun = g_now.state.ask.gun;
    float headPose[12], inverse[12], eyes[2][3];
    InvertRigid(fromHead, headPose);
    solidrun::GunIn in;
    in.serial = g_updateSerial;
    in.seconds = g_nowDt;
    in.headPose = headPose, in.fromHead = fromHead;
    in.scene = g_scripted.load(std::memory_order_relaxed);
    if (pose && h && h->profile.id == gun && h->profile.body) {
        InvertRigid(pose, inverse);
        for (int e = 0; e < 2; ++e) {
            float offset = views::EyeOffset(e);
            if (!(std::fabs(offset) > 0.005f && std::fabs(offset) < 0.1f))
                offset = e == 0 ? -kHalfIpd : kHalfIpd;
            const float eye[3] = {offset, 0.0f, 0.0f};
            Transform(inverse, eye, eyes[e]);
        }
        in.inHand = in.shown = true;
        in.profile = &h->profile, in.id = gun;
        in.pose = pose, in.eyes = eyes, in.grip = h->grip[s].at;
        in.haveShoulder = SquareShoulder(s, fromHead, toView, in.shoulder);
        in.on[s] = true, in.on[1 - s] = front;
    }
    in.away[0] = t.left && !in.on[0] ? t.leftWrist : nullptr;
    in.away[1] = g_rightSeen && !in.on[1] ? g_rightPalm : nullptr;
    for (int k = 0; k < 2; ++k)
        in.idle[k] = !g_busyWasBy[k] && reload::HandleSide() != k && (!g_holdsNow[k].load(std::memory_order_relaxed) || g_supportingBy[k] || g_onLauncherBy[k]) &&
                     !grenades::Holding(k);  // (still on the front of the gun before: at no work)
    g_now.solid = in.inHand;
    if (!solidrun::Gun(in, move))
        move[0] = move[1] = move[2] = 0.0f;
}
// The hand that has the gun shown: on it, for the hands' own walls (SolidHands).
bool NowOn(int side) { return g_now.state.on && g_now.solid && g_now.state.ask.side == side; }

// The gun shown put in its hand, and its hand on it, once the hands are where they'll be drawn (Update, before the arms are solved from them).
void NowGloves(skin::HandTargets& t, const float* fromHead, const float* toView) {
    const gunprofile::Profile& p = g_profile;
    const bool lp = p.pose == gunprofile::Pose::kLauncher;
    if (!g_now.state.on) {
        // (The game's own left hand on this gun's front, as it holds it: learnt now and then, for a switch in two hands.)
        static unsigned s_turn = 0;
        if (holsternow::On() && !g_bridging && t.gun && !t.stowed && (lp ? g_onLauncherBy[0] : g_supporting && !g_onM320) && ++s_turn % 32 == 1)
            if (NowHold* h = NowHoldOf(p.id)) {
                float bones[handpose::kBones][12];
                if ((lp ? skin::LauncherLeftGrip(bones, true) : skin::GameLeftGrip(bones)) && Finite(&bones[0][0], handpose::kBones * 12)) {
                    std::memcpy(h->front, bones, sizeof(h->front));
                    h->haveFront = true;
                }
            }
        return;
    }
    const holsternow::Ask& a = g_now.state.ask;
    const int s = a.side;
    g_now.have = false;
    if (holsternow::Blade(a.gun) && g_knifeInHand >= 0) {
        NowEnd(holsternow::End::kTaken);  // (the game's own is in the hand in this picture: KnifeInHandStep)
        return;
    }
    const int drawnAgo = skin::GunDrawnFramesAgo();
    g_now.lies = holsternow::LiesOn(g_now.lies, g_graspNow.holder == grasp::Holder::kLoose && p.id == g_now.liesKind, drawnAgo >= 0 && drawnAgo <= 1);
    t.stowed = !g_now.lies;  // (every draw of the game's own weapon left out: the gun before from this picture on, the new one's till it's in the hand)
    if (holsternow::Blade(a.gun)) {
        NowBlade(t);
        return;
    }
    const NowHold* h = NowHoldOf(a.gun);
    const bool none = p.pose == gunprofile::Pose::kNone;  // (the knife up: no gun's profile)
    float atLeft[12];
    const bool ownLeft = s == 0 && !g_haveHandGun[0] && h && NowAtLeft(h->grip[0], fromHead, toView, atLeft);
    const bool seen = s == 0 ? t.left && (g_haveHandGun[0] || ownLeft) : g_rightSeen && g_haveHandGun[1];
    float move[3];
    if (!seen) {
        NowSolidGun(t, fromHead, toView, h, nullptr, false, move);
        return;  // (a hand not seen: its glove isn't drawn, nor what's in it)
    }
    const bool inIt = g_freeOn && g_graspNow.holder == grasp::Holder::kHeld && g_graspNow.trigger == s && t.gun;
    const float* from = inIt ? AsHeld(t, lp ? t.launcherPose : t.gunPose) : ownLeft ? atLeft : g_handGun[s];
    const bool easingOff = s == 0 && !inIt && g_glovesOnPistol && g_gripBlend > 0.0f && g_leftGripProfile.id != p.id;
    const gunprofile::Profile& on = easingOff ? g_leftGripProfile : p;
    holsternow::Grip had;
    std::memcpy(had.at, on.anchor[s], sizeof(had.at));
    had.up = on.up, had.right = on.right;
    if (ownLeft) {
        had = h->grip[0];
    } else if (none) {
        std::memcpy(had.at, g_anchorBy[s], sizeof(had.at));  // (Update's place for the right hand with no gun: the rifle's)
        had.up = skin::RifleUp(), had.right = 0.0f;
    }
    if (!holsternow::Onto(from, had, h ? h->grip[s] : had, g_now.view)) {
        NowSolidGun(t, fromHead, toView, h, nullptr, false, move);
        return;
    }
    // The other hand, on the gun before's front: on this one's as the game holds it there, if that's by it.
    const int o = 1 - s;
    float flipped[handpose::kRightBones][12];
    bool front = false;
    if (inIt && h && h->haveFront && (lp ? g_onLauncherBy[o] : g_supportingBy[o] && !g_onM320By[o]) && !g_holdOutOfReachBy[o] &&
        (o == 0 ? t.left : t.rightGlove == skin::kRightOwn)) {
        float at[12];
        const float* root = h->front[0];
        if (o == 1) {
            handpose::LeftToRight(h->front, flipped);
            root = flipped[37 - handpose::kRightFirst];
        }
        Compose(g_now.view, root, at);
        const float* is = o == 0 ? t.leftPose : t.rightGlovePose;
        const float off[3] = {at[3] - is[3], at[7] - is[7], at[11] - is[11]};
        front = Length(off) < 0.15f;
    }
    NowSolidGun(t, fromHead, toView, h, g_now.view, front, move);
    for (int i = 0; i < 3; ++i) {
        g_now.view[i * 4 + 3] += move[i];
        if (!(h && h->haveGrip) && s == 0)  // (its own hold on it not known: the glove as it is, with it)
            t.leftPose[i * 4 + 3] += move[i], t.leftWrist[i] += move[i];
        else if (!(h && h->haveGrip) && t.rightGlove == skin::kRightOwn)
            t.rightGlovePose[i * 4 + 3] += move[i];
    }
    if (h && h->haveGrip) {
        float right[handpose::kRightBones][12], left[handpose::kBones][12];
        std::memcpy(right, h->right, sizeof(right));
        fingerpose::Off index;
        const bool own = fingerfollow::TriggerIndex(s, a.gun, h->name, nullptr, false, TriggerOf(s), index);
        if (s == 1) {
            if (own)
                fingerpose::RightIndexTable(right, index);
            NowGlove(t, 1, g_now.view, right);
        } else {
            handpose::RightToLeft(right, left);
            if (own)
                fingerpose::LeftIndexTable(left, index);
            NowGlove(t, 0, g_now.view, left);
        }
    }
    if (front)
        NowGlove(t, o, g_now.view, o == 0 ? h->front : flipped);
    float inverse[12];
    const float* glove = s == 0 ? t.leftPose : t.rightGlovePose;
    if (s == 1 && t.rightGlove != skin::kRightOwn)
        return;
    if (!Invert(glove, inverse))
        return;
    Compose(inverse, g_now.view, g_now.onGlove);
    g_now.have = Finite(g_now.onGlove, 12);
}

// ... and drawn there, as the hands are handed to the draw (a hand held off a wall has its gun with it).
void NowDraw(skin::HandTargets& t) {
    if (!g_now.state.on)
        return;
    if (g_now.have) {
        const int s = g_now.state.ask.side;
        const uint32_t gun = g_now.state.ask.gun;
        const float* glove = s == 0 ? t.leftPose : t.rightGlovePose;
        if (holsternow::Blade(gun)) {
            float rel[12];
            const bool machete = gun == holsternow::kMachete;
            std::memcpy(rel, knifehand::RestOf(machete, !skin::KnifeHandLoose()), sizeof(rel));
            knifehand::Place(s, glove, rel, g_now.view);
        } else {
            Compose(glove, g_now.onGlove, g_now.view);
        }
        if (Finite(g_now.view, 12)) {
            skin::SetGrabbed(holsternow::KeptKind(g_now.state.ask.gun), g_now.view, true);
            return;
        }
    }
    skin::SetGrabbed(0, nullptr);
}

XrQuaternionf Slerp(XrQuaternionf a, XrQuaternionf b, float s);  // (below, with the aim's own)
XrQuaternionf RifleLine(const float* gunPose, const float* headTurn, float upDegrees, float rightDegrees);
// The game's aim along the gun shown (put away as the game has it, it would go with the head till the switch was over: a pull at once shot past the sights).
XrQuaternionf NowAim(const XrQuaternionf& was, const XrPosef& aim, const float* headTurn, float dt) {
    if (!g_now.state.on || !g_now.have)
        return was;
    g_now.aimFrom = std::fmin(g_now.aimFrom + std::fmax(dt, 0.001f) / 0.08f, 1.0f);
    const NowHold* h = NowHoldOf(g_now.state.ask.gun);
    const int s = g_now.state.ask.side;
    const bool byTest = g_test[1].on && g_test[1].step.where != freetest::Where::kStandIn;
    const XrQuaternionf line = s == 1 && !byTest ? aim.orientation : h ? RifleLine(g_now.view, headTurn, h->grip[s].up, h->grip[s].right) : was;
    return Slerp(was, line, grasp::Smooth(g_now.aimFrom));
}
