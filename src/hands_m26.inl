// The M26 under a rifle by hand (#78, m26.h), included by hands.cpp before M320ByHand, which hands over to it while it's the launcher under the gun in hand. What it
// gives is an m320::Result, so all that takes the M320's from there (the glove on its hold, the fingers, the belly, the holsters, the use, the fall) serves it alike:
// its "round" is the magazine and its barrel's angle the handle's way back.
bool g_m26InUse = false;       // it's the launcher worked by hand this frame
bool g_m26Shell = true;        // a shell at its magazine's top
std::atomic<bool> g_m26Ready{true};
constexpr int kLooseM26Mag = 7;

// Its handle worked by the hand on its grip: that hand slides along the gun with it, as with a pump's fore-end.
bool M26HandlePulled(int side) {
    return g_onM320By[side] && g_m26InUse && !g_m26Ready.load(std::memory_order_relaxed);
}

// Under the M416, whose handguard and grip are found in its own space: the palm on the M26's handle rather than the handguard (InM320Zone, in the launcher's space).
bool OnRifleM26(const float* palm, float* distanceOut) {
    float mount[12], toSpace[12], guard[3], bones[handpose::kBones][12], at[3], front[3];
    if (!skin::HeldM320Mount(mount) || !Invert(mount, toSpace))
        return false;
    std::memcpy(guard, kGuardWristGuess, sizeof(guard));
    if (skin::GameLeftGrip(bones))
        Transform(bones[0], g_leftAnchor, guard);
    Transform(toSpace, palm, at);
    Transform(toSpace, guard, front);
    return InM320Zone(at, distanceOut, front);
}

// The hand on the rifle's grip, never the one at work: M320ByHand's rule, changed only with nothing in the hand.
void M26GunHand() {
    const grasp::Result& held = g_graspNow;
    if (!g_freeOn)
        g_m320GunHand = 1;
    else if ((held.holder == grasp::Holder::kHeld || held.holder == grasp::Holder::kGlide) && (held.trigger == 0 || held.trigger == 1))
        g_m320GunHand = held.trigger;
    else if (held.holder == grasp::Holder::kBarrel && (held.barrel == 0 || held.barrel == 1))
        g_m320GunHand = held.barrel;
}

// A palm as this glove draws it, times the table's palm's inverse: what M320ByHand's caller re-anchors a hold's table by.
void M26Rebase(int side, const float (*table)[12], float* out) {
    float palm[handpose::kBones][12], inverse[12], skinned[handpose::kBones][12];
    float width = 1.0f, slim = 1.0f;
    freetune::RightWidth(width, slim);
    if (side == 0)
        handpose::Pose(handpose::Fingers{}, LeftWidth(), palm);
    else
        handpose::PoseSafe(handpose::Fingers{}, width, palm);
    const leftlike::Table drawn = leftlike::Skinned(side == 0 ? g_leftLike : leftlike::WholeRight(g_leftLike, width, slim), table, skinned);
    if (!Invert(drawn[1], inverse))
        std::memcpy(inverse, m26::kMagRest, sizeof(inverse));  // (never: a recorded palm is rigid)
    Compose(palm[1], inverse, out);
}

// The magazine's bone in a glove as drawn (the right's: the left's mirrored, the magazine symmetric about its middle).
void M26MagInGlove(int side, float* out) {
    float rebase[12], left[12];
    M26Rebase(side, m26::kMagFingers, rebase);
    Compose(rebase, m26::kMagInGlove, left);
    if (side == 1)
        handpose::Mirror(left, out);
    else
        std::memcpy(out, left, sizeof(left));
}

const loose::Spec* M26MagSpec() {
    static const loose::Spec s_spec = [] {
        loose::Spec s{};
        s.name = "m26 magazine as drawn";
        const float low[3] = {-0.016f, -0.135f, 0.533f}, high[3] = {0.016f, 0.034f, 0.640f};
        std::memcpy(s.boxMin, low, sizeof(low));
        std::memcpy(s.boxMax, high, sizeof(high));
        s.massEmpty = 0.12f, s.massRound = 0.045f, s.capacity = m26::kHolds - 1, s.bounce = 1.0f;
        return s;
    }();
    return &s_spec;
}

m320::Result M26ByHand(const skin::HandTargets& t, const float* space, const float* headPose, const float* tracked, bool trackedLeft, bool active, float dt) {
    static m26::State s_state;
    static float s_glove = 0.0f, s_fingers = 0.0f;       // the hold's share of the glove and its fingers
    static m26::Hand s_hold = m26::Hand::kFree;          // the hold they're eased on, or off
    static int s_side = 0;
    if (s_state.hold == m26::Hand::kFree && !g_m320Easing)
        M26GunHand();
    m26::Frame f;
    f.dt = dt;
    f.active = active;
    f.gunHand = g_m320GunHand;
    f.rifleOpen = skin::MagazineOut() || reload::BoltBack();
    f.loaded = ammo::M320Loaded();
    f.spare = ammo::M320Spare();
    float toSpace[12], neck[3], yaw = 0.0f, magInGlove[2][12], glove[2][12], gripRoom[2][3] = {};
    InvertRigid(space, toSpace);
    const bool haveBody = pouch::BodyFrame(neck, yaw);
    std::memcpy(glove[0], tracked, sizeof(glove[0]));
    std::memcpy(glove[1], g_rightFree, sizeof(glove[1]));
    for (int i = 0; i < 2; ++i) {
        m26::HandIn& h = f.hand[i];
        XrPosef grip{};
        h.tracked = HandPoseOf(i, grip) && (i == 0 ? trackedLeft && !g_lining : g_rightWorks && g_m320GunHand == 0);
        gripRoom[i][0] = grip.position.x, gripRoom[i][1] = grip.position.y, gripRoom[i][2] = grip.position.z;
        h.squeeze = SqueezeOf(i);
        const bool onGrip = OnM320(i) && !g_holdOutOfReachBy[i];
        h.busy = pouch::HoldingSide() == i || reload::HandleSide() == i || ((g_supportingBy[i] || g_onLauncherBy[i]) && !onGrip) || QteHand(i) || g_useOwnsBy[i] ||
                 grenades::Holding(i) || (i == 0 ? g_leftOnGrip || g_leftSpent : g_onGripBy[1] || g_spentBy[1]);
        const float middle[3] = {i == 0 ? m320::kHandInGlove[0] : -m320::kHandInGlove[0], m320::kHandInGlove[1], m320::kHandInGlove[2]};
        float view[3], onSpace[12];
        Transform(glove[i], middle, view);
        Transform(toSpace, view, h.middle);
        M26MagInGlove(i, magInGlove[i]);
        Compose(toSpace, glove[i], onSpace);
        Compose(onSpace, magInGlove[i], h.mag);
        if (haveBody) {
            const float d[3] = {gripRoom[i][0] - neck[0], gripRoom[i][1] - neck[1], gripRoom[i][2] - neck[2]};
            const float fromNeck[3] = {d[0] * std::cos(yaw) - d[2] * std::sin(yaw), d[1], -d[0] * std::sin(yaw) - d[2] * std::cos(yaw)};
            h.atBelly = ammozone::Inside(fromNeck, s_state.hold == m26::Hand::kCarry ? ammozone::kPutBackMore : 0.0f);
        }
    }
    m320::TakeReleasePress();  // (nothing on it to open: a pull when it isn't ready is only a dry one)
    const m26::Result r = m26::Step(s_state, f);
    if (r.drawn && !g_m26InUse)
        m320::Clear();  // (the M320's module isn't stepped while this one is)
    g_m26InUse = r.drawn;
    g_m26Shell = r.shell;
    g_m26Ready.store(!r.drawn || r.ready, std::memory_order_relaxed);

    // ---- The count, the sounds ----
    if (r.magOut)
        posebridge::NoteLauncherMagazine(false, r.chambered);
    if (r.magIn)
        posebridge::NoteLauncherMagazine(true, 0);
    if (r.liveOut)
        ammo::M320Unload();
    const auto play = [](const char* own, const char* like) { sounds::Play(sounds::Have(own) ? own : like); };  // (the Saiga's till its own are cut: a box magazine of 12 gauge too)
    if (r.magOut)
        play("mag_out_m26", "mag_out_saiga12k");
    if (r.magIn)
        play("mag_in_m26", "mag_in_saiga12k");
    if (r.pulledBack)
        play("bolt_m26", "bolt_saiga12k");

    // ---- What falls: a magazine let go of, a fired case thrown out to its right ----
    if (skin::LooseOn() && g_haveLooseFrame) {
        float onView[12], room[12];
        const float still[3] = {};
        if (r.dropped) {
            if (r.magDown > 0.0f || s_hold == m26::Hand::kMagazine) {
                float bone[12];
                m26::MagBone(m26::kFree, bone);
                Compose(space, bone, onView);
            } else {
                Compose(glove[r.side], magInGlove[r.side], onView);
            }
            Compose(headPose, onView, room);
            QueueLoose(kLooseM26Mag, M26MagSpec(), room, still, true, r.shell ? m26::kHolds - 1 : 0, r.side);
        }
        if (r.caseOut || r.liveOut) {
            const float port[12] = {1, 0, 0, -0.030f, 0, 1, 0, -0.020f, 0, 0, 1, 0.560f};
            Compose(space, port, onView);
            Compose(headPose, onView, room);
            const float out[3] = {-1.6f, 0.9f, -0.2f};
            float view[3], velocity[3];
            for (int k = 0; k < 3; ++k)
                view[k] = space[k * 4] * out[0] + space[k * 4 + 1] * out[1] + space[k * 4 + 2] * out[2];
            for (int k = 0; k < 3; ++k)
                velocity[k] = headPose[k * 4] * view[0] + headPose[k * 4 + 1] * view[1] + headPose[k * 4 + 2] * view[2];
            QueueLoose(kLooseShell, loose::SpecFor(r.liveOut ? "12g" : "12g_hull"), room, velocity, false, 1, r.side);
        }
    }

    // ---- As the M320's ----
    m320::Result out;
    out.drawn = r.drawn;
    out.barrel = r.back;
    m26::MagBone(r.magDown, out.roundOnGun);
    out.round = r.mag == m26::Mag::kIn && r.magDown <= 0.0f ? m320::Round::kGame : r.mag == m26::Mag::kOut ? m320::Round::kHidden : m320::Round::kOnGun;
    out.side = r.side;
    out.fireReady = out.latched = r.ready;
    out.bellyForM320 = r.belly;
    out.wantsRound = r.belly && f.spare >= 1 && r.hold == m26::Hand::kFree;
    out.spentSqueeze = r.spentSqueeze && !(r.hold == m26::Hand::kHandle && OnM320(r.side));
    out.holding = r.hold == m26::Hand::kMagazine || r.hold == m26::Hand::kCarry || (r.hold == m26::Hand::kHandle && !OnM320(r.side));  // (on its grip as it pulls: still that hold)
    out.handRound = r.carried;
    out.handSide = r.side;
    if (r.carried) {
        std::memcpy(out.roundInGlove, magInGlove[r.side], sizeof(out.roundInGlove));
        Compose(glove[r.side], out.roundInGlove, out.handRoundView);
    }
    if (out.spentSqueeze)
        g_freshBy[r.side] = false;
    if (r.shut && r.ready && r.side == 0 && f.hand[0].squeeze > 0.6f && !OnM320(0))  // (the right reached across to it: it isn't at its own hold there)
       
        g_freshBy[r.side] = true;  // (home again and still held: the launcher's grip, its trigger fires the next one)
    // The glove on what it works. (The handle's on the left: a right hand reaching across works it as it is.)
    const bool hold = r.hold != m26::Hand::kFree && !(r.hold == m26::Hand::kHandle && r.side == 1);
    if (hold)
        s_hold = r.hold, s_side = r.side;
    const float ease = std::clamp(dt / 0.09f, 0.0f, 1.0f);
    s_fingers = std::clamp(s_fingers + (hold ? ease : -ease), 0.0f, 1.0f);
    s_glove = std::clamp(s_glove + (hold && r.hold != m26::Hand::kCarry ? ease : -ease), 0.0f, 1.0f);
    if (!r.drawn)
        s_fingers = s_glove = 0.0f;
    out.fingersShare = s_fingers;
    out.gloveBlend = s_glove;
    if (s_fingers > 0.0f || s_glove > 0.0f) {
        out.side = r.hold == m26::Hand::kFree ? s_side : r.side;
        const bool handle = s_hold == m26::Hand::kHandle;
        out.fingers = handle ? m26::kHandleFingers : m26::kMagFingers;
        if (handle) {
            std::memcpy(out.gloveOnGun, m26::kGripOnBody[0], sizeof(out.gloveOnGun));
            out.gloveOnGun[11] -= r.back;
        } else {
            float inverse[12], bone[12], left[12];
            InvertRigid(m26::kMagInGlove, inverse);
            m26::MagBone(r.magDown, bone);
            Compose(bone, inverse, left);
            if (out.side == 1)
                handpose::Mirror(left, out.gloveOnGun);
            else
                std::memcpy(out.gloveOnGun, left, sizeof(left));
        }
    }
    g_m320Easing = s_glove > 0.0f || s_fingers > 0.0f;

    // ---- The log ----
    char what[200] = "";
    const auto add = [&what](bool on, const char* word) {
        if (on)
            strcat_s(what, *what ? ", " : ""), strcat_s(what, word);
    };
    add(r.fired, "fired"), add(r.pulledBack, "the handle back"), add(r.caseOut, "the fired case out"), add(r.liveOut, "a live shell out"), add(r.shut, "the handle home"),
        add(r.magOut, "the magazine out"), add(r.took, "a magazine from the belly"), add(r.magIn, "the magazine in"), add(r.putBack, "the magazine put back"),
        add(r.dropped, "the magazine let go of: it falls"), add(r.cancelled, "the magazine in the hand gone"), add(r.reloaded, "whole again without the hand");
    static ULONGLONG s_at = 0;
    if (*what || (skin::M320Log() && r.drawn && GetTickCount64() - s_at > 200)) {
        s_at = GetTickCount64();
        static const char* const kHolds[] = {"free", "on the handle", "on the magazine", "carrying a magazine"};
        static const char* const kMags[] = {"in", "on its line", "out"};
        const m26::HandIn& h = f.hand[r.side];
        Log("M26: %s; %d loaded, %d spare; %s; the handle %.0f mm back; the magazine %s (%.0f mm down); the %s hand %s, its middle at (%.3f %.3f %.3f)", *what ? what : "state", f.loaded,
            f.spare, r.ready ? "ready" : "not ready", r.back * 1000.0f, kMags[static_cast<int>(r.mag)], r.magDown * 1000.0f, kHandName[r.side], kHolds[static_cast<int>(r.hold)], h.middle[0],
            h.middle[1], h.middle[2]);
        if (r.carried)
            Log("M26: the magazine in the hand %.0f mm off the well's line, %.0f mm below home, turned %.0f degrees", r.aside * 1000.0f, r.below * 1000.0f,
                std::acos(std::clamp(r.turned, -1.0f, 1.0f)) * 57.2958f);
    }
    return out;
}
