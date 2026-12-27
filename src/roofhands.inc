// The player's own hands beside the Abrams' roof gun (roofgun.h, roofrun.h). Part of hands.cpp (included once there, in its anonymous helpers' namespace):
// it needs that file's own helpers and tuning, and stands apart so that hands.cpp gains a line.
//
// Each hand where its controller is, bent by its trigger, grip and thumb, with its arm solved from it (PlaceForearms), as empty hands are on foot; handed to
// the arms' draws of the seat (roofrun::Place). Nothing of the free hands runs there (no held gun, no holster, no magazine). A controller not seen: that
// hand and its arm folded away.

// Hand side's glove as its controller has it and as it's drawn outside the gun's metal: said as it begins to stop there, at most every two seconds.
void NoteMetal(int side, const float* real, const float* drawn) {
    static bool s_stopped[2] = {};
    static ULONGLONG s_said[2] = {};
    const float off[3] = {drawn[3] - real[3], drawn[7] - real[7], drawn[11] - real[11]};
    const float far_ = std::sqrt(off[0] * off[0] + off[1] * off[1] + off[2] * off[2]);
    const bool stopped = far_ > 0.002f;
    if (stopped && !s_stopped[side])
        if (const ULONGLONG now = GetTickCount64(); now - s_said[side] >= 2000) {
            s_said[side] = now;
            Log("Roof gun (turretmetal 1): the free %s hand stops at the gun's metal, %.1f cm from the real one", side ? "right" : "left", far_ * 100.0f);
        }
    s_stopped[side] = stopped;
}

constexpr double kMetalKept = 0.5;  // s
constexpr float kRoundSoon = 0.15f;  // s: a hand clear of the gun, its glove on the gun's other side: back to it (handleap.h Keep::round)

void RoofHands(const XrPosef& head) {
    seathands::Hands out;
    static LARGE_INTEGER s_frequency{}, s_last{};
    if (!s_frequency.QuadPart)
        QueryPerformanceFrequency(&s_frequency);
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    const float dt = s_last.QuadPart ? std::fmin(static_cast<float>(now.QuadPart - s_last.QuadPart) / static_cast<float>(s_frequency.QuadPart), 0.1f) : 0.0f;
    s_last = now;
    const auto poseOf = [](const XrPosef& p, float* m) {
        float turn[9];
        QuatToMatrix(p.orientation, turn);
        const float none[3] = {}, at[3] = {p.position.x, p.position.y, p.position.z};
        PlaceAt(turn, none, at, m);
    };
    float headTurn[9], toView[9], headPose[12], fromHead[12];
    QuatToMatrix(head.orientation, headTurn);
    Transpose3(headTurn, toView);
    poseOf(head, headPose);
    InvertRigid(headPose, fromHead);
    pouch::SeatBody(head, dt);  // (the body's frame kept up for the arms, where Update isn't run)
    MakeLeftOffset();
    ThumbsUpStep(true, dt);
    skin::HandTargets t;
    // ("turretmetal": a hand that doesn't hold the gun stays outside its metal, as a free hand stays outside the rifle: collide.cpp, against the mounted gun's own shape. The gun is where the
    // last picture's build had it in the room; the hand goes back to its controller as the gun is taken: turrethands.h.)
    // (A picture that took a tenth of a second has no gun for a moment, or is too long to be a step: the gun stays where it was last in the room, and each glove on the side of it it was on. Begun
    // afresh there, a hand pushed into the gun came out on its other side and stayed there for up to 3 s: 2026-12-23, the Humvee's.)
    float gunRoom[12], gunView[12];
    static float s_gunRoom[12] = {};
    static int s_gunMount = -1;
    static LARGE_INTEGER s_gunAt{};
    int mount = -1;
    const bool gunNow = turretwords::On(turretwords::kMetal) && roofrun::GunInRoom(gunRoom, mount);
    const bool lately = s_gunMount >= 0 && static_cast<double>(now.QuadPart - s_gunAt.QuadPart) < kMetalKept * static_cast<double>(s_frequency.QuadPart);
    const bool gunKept = !gunNow && lately && turretwords::On(turretwords::kMetal);
    if (gunNow)
        std::memcpy(s_gunRoom, gunRoom, sizeof(gunRoom)), s_gunMount = mount, s_gunAt = now;
    else if (gunKept)
        std::memcpy(gunRoom, s_gunRoom, sizeof(gunRoom)), mount = s_gunMount;
    else
        s_gunMount = -1;
    const turretmetal::Metal* const metal = gunNow || gunKept ? turretmetal::Of(mount) : nullptr;
    const gunshape::While shape(metal ? metal->name : nullptr, metal ? metal->boxes : nullptr, metal ? metal->count : 0);
    static bool s_metal = false;
    if (metal)
        Compose(fromHead, gunRoom, gunView);
    if (!shape.ready || !s_metal || (gunNow && !lately))
        for (int side = 0; side < 2; ++side)
            collide::Reset(g_collideBy[side]), g_leapBy[side] = handleap::Drawn{};
    s_metal = shape.ready;
    for (int side = 0; side < 2; ++side) {
        XrPosef grip;
        if (!HandPoseOf(side, grip))
            continue;
        float controller[12], hand[12], offset[12];
        poseOf(grip, controller);
        std::memcpy(offset, g_leftOffset, sizeof(offset));
        if (side == 1)
            knifehand::Mirror(offset, offset);
        Compose(controller, offset, hand);
        Compose(fromHead, hand, out.glove[side]);
        out.seen[side] = Finite(out.glove[side], 12);
        if (!out.seen[side])
            continue;
        g_indexBy[side] += (TriggerOf(side) - g_indexBy[side]) * 0.35f;
        g_gripBy[side] += (SqueezeOf(side) - g_gripBy[side]) * 0.35f;
        g_thumbBy[side] += ((ThumbOf(side) ? 1.0f : 0.0f) - g_thumbBy[side]) * ThumbEase(side);
        handpose::Fingers fingers;
        fingers.curl[0] = g_indexBy[side];
        fingers.curl[1] = fingers.curl[2] = fingers.curl[3] = g_gripBy[side];
        fingers.thumb = g_thumbBy[side] * (0.6f + 0.4f * g_gripBy[side]);
        thumbsuprun::Fingers(side, fingers, 1.0f);
        fingers.spread = g_spread;
        if (side == 0) {
            fingers.slim = leftlike::Slim(g_leftLike, fingers.slim);
            handpose::Pose(fingers, LeftWidth(), t.leftFingers);
            std::memcpy(t.leftPose, out.glove[0], sizeof(t.leftPose));
            t.left = true;
            if (shape.ready) {
                float touch[3];
                const bool held = roofrun::Holding(0);
                g_collideBy[0].leap.round = kRoundSoon;
                KeepOutOfGun(t, gunView, fingers, touch, dt, !held, out.glove[0], true, held);
                g_collideBy[0].leap.round = 0.0f;
                NoteMetal(0, out.glove[0], t.leftPose);
                std::memcpy(out.glove[0], t.leftPose, sizeof(out.glove[0]));
            }
        } else {
            float width = 1.0f, slim = 1.0f;
            freetune::RightWidth(width, slim);
            fingers.slim = slim;
            handpose::PoseRight(fingers, width, t.rightFingers);
            if (shape.ready) {
                float touch[3], off[3] = {};
                const bool held = roofrun::Holding(1);
                float drawn[12];
                std::memcpy(drawn, out.glove[1], sizeof(drawn));
                g_collideBy[1].leap.round = kRoundSoon;
                KeepOutOfGunRight(gunView, drawn, fingers, width, off, touch, dt, !held, true, held);
                g_collideBy[1].leap.round = 0.0f;
                for (int i = 0; i < 3; ++i)
                    drawn[i * 4 + 3] += off[i];
                NoteMetal(1, out.glove[1], drawn);
                std::memcpy(out.glove[1], drawn, sizeof(drawn));
            }
            std::memcpy(t.rightGlovePose, out.glove[1], sizeof(t.rightGlovePose));
        }
    }
    t.rightGlove = out.seen[1] ? skin::kRightOwn : skin::kRightHidden;
    PlaceForearms(t, fromHead, toView, false);
    static_assert(sizeof(out.left) == sizeof(t.leftFingers) && sizeof(out.right) == sizeof(t.rightFingers) && sizeof(out.forearm) == sizeof(t.forearm) &&
                  sizeof(out.fold) == sizeof(t.fold) && sizeof(out.chest) == sizeof(t.chest));
    std::memcpy(out.left, t.leftFingers, sizeof(out.left));
    std::memcpy(out.right, t.rightFingers, sizeof(out.right));
    std::memcpy(out.forearm, t.forearm, sizeof(out.forearm));
    std::memcpy(out.fold, t.fold, sizeof(out.fold));
    std::memcpy(out.chest, t.chest, sizeof(out.chest));
    for (int side = 0; side < 2; ++side) {
        out.arm[side] = out.seen[side] && t.arm[side] && Finite(&t.forearm[side][0][0], 5 * 12) && Finite(t.fold[side], 3);
        if (t.arm[side] && !out.arm[side])
            g_armState[side] = armik::State{};  // (a number not finite: the hand alone this frame, its arm solved afresh)
    }
    out.haveChest = t.haveChest && Finite(t.chest, 3);
    // His own body, for the arms of hands that hold the gun (heldarms.h).
    heldarms::Body body;
    if (float neck[3], yaw = 0.0f; g_armsOn && pouch::BodyFrame(neck, yaw) && SquareShoulder(0, fromHead, toView, body.shoulder[0]) && SquareShoulder(1, fromHead, toView, body.shoulder[1])) {
        const float left[3] = {-std::cos(yaw), 0.0f, std::sin(yaw)}, back[3] = {std::sin(yaw), 0.0f, std::cos(yaw)};
        for (int i = 0; i < 3; ++i) {
            const float* r = toView + i * 3;
            body.left[i] = r[0] * left[0] + r[1] * left[1] + r[2] * left[2];
            body.up[i] = r[1];
            body.back[i] = r[0] * back[0] + r[1] * back[1] + r[2] * back[2];
        }
        body.params[0] = g_armParams[0], body.params[1] = g_armParams[1];
        body.have = true;
    }
    roofrun::SetHands(&out, &body);
}
