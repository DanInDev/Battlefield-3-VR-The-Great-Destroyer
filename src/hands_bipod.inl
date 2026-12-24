// A bipod by hand in the game (bipod.h; #78, #75; together mode): included in hands.cpp's unnamed namespace after hands_turnbolt.inl. Once a frame, after the
// holds are known and before the gun is steered (steer::Update): a free hand's trigger near the legs swings them; with them out, a ray down through the
// hinge finds what's under it (the game's own cast, a frame or two late), and planted the gun is steered by the line from the trigger hand to the hinge, as a
// hand on its front steers it. The kick is a fifth then (bipod::KickOf, recoilrun::In::rest).
//
// Places: the hands' poses are in the view's space; the world's by this frame's head and loose.h's frame (RoomPointToWorld), so a head turning moves nothing.
// weapon.txt "bipodbyhand 0": the game's own legs again; "bipodtest 1" and "2": out and folded with no hand on them (pictures).
bool RoomPointToWorld(const float room[3], float world[3]);  // (further down in hands.cpp)
bipod::Legs g_bipodLegs;
bipod::Rest g_bipodRest;
bool g_bipodBusyBy[2] = {};  // each hand carrying or working something else this frame (hands.cpp's handBusy)
// May that hand take the legs? Not one carrying anything, nor one on the gun's front: there its trigger is the light's and the laser's (input.cpp), and on
// the short rifles the handguard is within reach of the legs.
bool BipodHandFree(int side) {
    return !g_bipodBusyBy[side] && !g_supportingBy[side] && !g_onLauncherBy[side] && !(g_itemHand == side || g_itemBoth) && pouch::HoldingSide() != side &&
           !QteHand(side) && !g_useOwnsBy[side] && !grenades::Holding(side) && !turnbolt::Now().held;
}
uint32_t g_bipodBody = 0;
uint32_t g_bipodCast = 0;
unsigned long long g_bipodCastAt = 0;

void BipodStep(skin::HandTargets& t, const float* headPose, const float* headTurn, bool trackedLeft, const float* tracked, bool heldByGrip, bool front,
               const float* gunPose, const float* turn, const float* anchor, const float* at, float dt) {
    skin::BipodNow now;
    const bool have = g_on && t.gun && skin::HeldBipod(now);
    static unsigned long long s_seenAt = 0;
    const unsigned long long ms = GetTickCount64();
    if (have) {
        s_seenAt = ms;
        if (now.body != g_bipodBody) {
            g_bipodBody = now.body;
            g_bipodLegs = bipod::Legs{};
            g_bipodRest = bipod::Rest{};
            Log("Bipod: the %s's in hand, its legs %.0f cm, their hinge at (%.3f %.3f %.3f) on the gun, their feet folded (%.3f %.3f %.3f), out (%.3f %.3f %.3f)", now.name,
                bipod::LegLength(now.gun) * 100.0f, now.gun.hinge[0], now.gun.hinge[1], now.gun.hinge[2], now.gun.folded[0], now.gun.folded[1], now.gun.folded[2],
                now.gun.out[0], now.gun.out[1], now.gun.out[2]);
        }
    } else if (g_bipodBody && ms - s_seenAt > 1000) {
        g_bipodBody = 0;  // (another gun, or none: folded when it's back)
        g_bipodLegs = bipod::Legs{};
        g_bipodRest = bipod::Rest{};
    }
    t.bipodOut = g_bipodLegs.out;
    if (!have) {
        g_bipodRest.on = false;
        g_bipodRest.weight = 0.0f;
        return;
    }
    const bool scripted = g_scripted.load(std::memory_order_relaxed);
    // ---- The legs ----
    bipod::Hand hands[2];
    float toGun[12];
    InvertRigid(gunPose, toGun);
    const grasp::Result& held = g_graspNow;
    const int gunHand = g_freeOn && (held.trigger == 0 || held.trigger == 1) ? held.trigger : 1;
    XrPosef grip{};
    float fist[3];
    if (gunHand == 1 && trackedLeft && !g_lining && !scripted && HandPoseOf(0, grip) && !g_leftSpent && BipodHandFree(0)) {
        hands[0].may = true;
        GlovePoint(0, tracked, cylinder::kHandInGlove, fist);
        Transform(toGun, fist, hands[0].at);
    }
    if (gunHand == 0 && g_rightWorks && !scripted && HandPoseOf(1, grip) && !g_spentBy[1] && BipodHandFree(1)) {
        hands[1].may = true;
        GlovePoint(1, g_rightFree, cylinder::kHandInGlove, fist);
        Transform(toGun, fist, hands[1].at);
    }
    hands[0].trigger = TriggerOf(0);
    hands[1].trigger = TriggerOf(1);
    if (const int test = skin::BipodTest(); test == 1 || test == 2)
        g_bipodLegs.to = test == 1 ? 1.0f : 0.0f;
    const bipod::LegsOut legs = bipod::StepLegs(now.gun, hands, dt, g_bipodLegs);
    if (legs.taken >= 0) {
        input::Buzz(legs.taken, 0.2f, 0.020f);
        Log("Bipod: the %s hand on the %s's legs (%.0f%% out)", kHandName[legs.taken], now.name, g_bipodLegs.out * 100.0f);
    }
    if (legs.missed >= 0)
        Log("Bipod: the %s hand's pinch missed the legs by %.0f mm, at (%.3f %.3f %.3f) on the gun", kHandName[legs.missed], legs.by * 1000.0f, hands[legs.missed].at[0],
            hands[legs.missed].at[1], hands[legs.missed].at[2]);
    if (legs.stopped) {
        input::Buzz(1 - gunHand, 0.45f, 0.030f);
        Log("Bipod: the %s's legs %s", now.name, g_bipodLegs.out > 0.5f ? "out" : "folded");
    }
    t.bipodOut = g_bipodLegs.out;
    // ---- The rest ----
    const float model[3] = {now.gun.hinge[0] - anchor[0], now.gun.hinge[1] - anchor[1], now.gun.hinge[2] - anchor[2]};
    float armsToRoom[12];
    bipod::RestIn in;
    in.dt = dt;
    in.arm = Length(model);
    in.leg = bipod::LegLength(now.gun);
    in.two = front;
    const bool placed = g_haveLooseFrame && Invert(g_looseFrame.roomToArms, armsToRoom);
    in.may = placed && heldByGrip && !scripted && g_bipodLegs.side < 0 && g_bipodLegs.out >= bipod::kOut && in.arm > 0.15f && !input::InCutscene() &&
             !mountseat::InVehicle();
    // Where the hands alone have the hinge: the trigger hand's own hold, turned by the hand on its front.
    float lean[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    if (front && g_steerIn.holding && g_steerIn.lineOk) {
        const steer::Quat q = steer::Arc(g_steerIn.from, g_steerIn.to);
        QuatToMatrix(XrQuaternionf{q.x, q.y, q.z, q.w}, lean);
    }
    float turned[9], hingeView[3], room[3];
    Mul3(turn, lean, turned);
    for (int i = 0; i < 3; ++i)
        hingeView[i] = at[i] + turned[i * 3] * model[0] + turned[i * 3 + 1] * model[1] + turned[i * 3 + 2] * model[2];
    in.level = headTurn[3] * turned[1] + headTurn[4] * turned[4] + headTurn[5] * turned[7];  // (the gun's y in the room: its height)
    Transform(headPose, hingeView, room);
    in.may = in.may && RoomPointToWorld(room, in.hinge);
    Transform(headPose, at, room);
    in.may = in.may && RoomPointToWorld(room, in.hand);
    if (g_bipodCast) {
        ground::SweepHit h;
        const int back = ground::SweepBack(g_bipodCast, h);
        if (back == 1) {
            in.cast = true;
            in.hit = h.hit && h.what != ground::kCharacter;
            std::memcpy(in.point, h.point, sizeof(in.point));
            in.normalY = h.normal[1];
        }
        if (back != 0 || ms - g_bipodCastAt > 400)
            g_bipodCast = 0;
    }
    const bipod::RestOut rest = bipod::StepRest(in, g_bipodRest);
    static unsigned long long s_toldAt = 0;
    if (g_bipodRest.on && ms - s_toldAt > 1000) {
        s_toldAt = ms;
        Log("Bipod: planted, the hands' own hinge %.0f mm over the legs', the gun's up %.2f, the kick x%.2f, a hand on its front: %d", (in.hinge[1] - g_bipodRest.feet[1] - in.leg) * 1000.0f,
            in.level, bipod::KickOf(g_bipodRest), front ? 1 : 0);
    }
    if (rest.planted) {
        input::Buzz(0, 0.3f, 0.030f);
        input::Buzz(1, 0.3f, 0.030f);
        Log("Bipod: the %s planted at (%.2f %.2f %.2f), its hinge %.0f mm lower in the hands", now.name, g_bipodRest.feet[0], g_bipodRest.feet[1], g_bipodRest.feet[2],
            (g_bipodRest.feet[1] + in.leg - in.hinge[1]) * 1000.0f);
    }
    if (rest.lifted)
        Log("Bipod: the %s in the hands again (%s)", now.name, rest.why);
    if (!in.may)
        return;
    float hinge[3];
    if (g_bipodRest.on)
        bipod::HingeOver(g_bipodRest, in.leg, hinge);
    else
        std::memcpy(hinge, in.hinge, sizeof(hinge));
    if (!g_bipodCast) {
        const float from[3] = {hinge[0], hinge[1] + 0.05f, hinge[2]}, to[3] = {hinge[0], hinge[1] - in.leg - 0.15f, hinge[2]};
        g_bipodCast = ground::Sweep(from, to, knifestrike::kFlags);
        g_bipodCastAt = ms;
    }
    if (!g_bipodRest.on)
        return;
    // Planted: the hinge's own place, back into the view's space, steers the gun in the front hand's stead.
    float arms[3], inRoom[3], apart[3];
    for (int i = 0; i < 3; ++i)
        arms[i] = hinge[i] - static_cast<float>(g_looseFrame.origin[i]);
    Transform(armsToRoom, arms, inRoom);
    float roomToView[12];
    InvertRigid(headPose, roomToView);
    Transform(roomToView, inRoom, apart);
    for (int i = 0; i < 3; ++i)
        apart[i] -= at[i];
    g_steerIn.freeze = false;  // (a hand on its front past the body's limits froze its own line, not this one)
    GiveSteer(model, apart, Length(apart), turn, headTurn);
}
