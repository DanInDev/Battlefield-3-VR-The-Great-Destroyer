// A vehicle's cockpit in input.cpp (cockpit.h's rules, docs/VEHICLES.md): the hands, triggers and thumbsticks as read this frame become the game's own
// two pad sticks. Included in input.cpp's unnamed namespace, after WalkStick. Render thread.
bool g_cockpitHolds[2] = {};  // (which hands are on the vehicle's controls)

void CockpitStep(XrSession session, Walk& walk) {
    static cockpit::State s_state;
    static double s_at = 0.0;
    const cockpit::Kind kind = mountseat::Cockpit();
    const double now = NowMs();
    cockpit::Input in;
    in.dt = static_cast<float>(std::clamp((now - s_at) / 1000.0, 0.0, 0.1));
    s_at = now;
    in.wheel = cockpit::WheelOf(mountseat::WheelIndex());
    if (cockpit::OwnHands(kind)) {
        g_cockpitHolds[0] = g_cockpitHolds[1] = false;
        cockpit::Step(s_state, kind, in);
        return;
    }
    const cockpit::Ride& ride = mountseat::RideNow();
    const float squeeze[2] = {g_leftSqueeze, g_rightSqueeze};
    for (int h = 0; h < 2; ++h) {
        const XrPosef& p = g_handPoses[h];
        in.hand[h].tracked = ride.on && g_handTracked[h];
        in.hand[h].squeeze = squeeze[h];
        in.hand[h].at = cockpit::ToSeat(ride, cockpit::V{p.position.x, p.position.y, p.position.z});
        in.hand[h].turn = cockpit::ToSeat(ride, cockpit::Q{p.orientation.x, p.orientation.y, p.orientation.z, p.orientation.w});
        in.hand[h].points = in.hand[h].turn;
        if (XrPosef points; input::AimFromGrip(h, p, points))
            in.hand[h].points = cockpit::ToSeat(ride, cockpit::Q{points.orientation.x, points.orientation.y, points.orientation.z, points.orientation.w});
    }
    in.trigger[0] = g_leftTrigger, in.trigger[1] = g_rightTriggerNow;
    const XrVector2f left = Stick(session, g_move), right = Stick(session, g_turn);
    in.leftX = left.x, in.leftY = left.y, in.rightX = right.x, in.rightY = right.y;
    in.invertPitch = config::Get().vehicleInvertPitch;
    static cockpit::Slide s_slide;
    if (float hull[9], yaw = 0.0f, pitch = 0.0f; kind == cockpit::Kind::kGunner && mountseat::Hull(hull) && camera::GameWeaponAngles(yaw, pitch))
        in.gunKnown = true, in.gun = cockpit::GunInHull(hull, yaw, pitch), in.door = mountseat::AtDoor(), in.slide = s_slide.Step(hull, yaw, pitch, in.dt);
    else if (float hull[9], yaw = 0.0f, pitch = 0.0f; kind == cockpit::Kind::kHelmet && mountseat::Hull(hull) && camera::SeatCameraAngles(yaw, pitch))
        in.gunKnown = true, in.gun = cockpit::GunInHull(hull, yaw, pitch), in.lookKnown = mountseat::Look(in.look), in.slide = s_slide.Step(hull, yaw, pitch, in.dt);
    else
        s_slide = {};
    const bool wasClosed[2] = {s_state.grip[0].closed, s_state.grip[1].closed};
    const cockpit::Out out = cockpit::Step(s_state, kind, in);
    // (The keys' fallback reads mo: W, A, S and D past half the way.)
    walk.x = walk.mo.x = out.leftX;
    walk.y = walk.mo.y = out.leftY;
    headmove::NoteStick(false);
    if (out.look)
        pad::SetSeatLook(out.rightX, out.rightY);
    for (int h = 0; h < 2; ++h) {
        g_cockpitHolds[h] = s_state.holds[h];
        if (out.took[h] || out.left[h])
            Log("Cockpit: the %s hand %s the controls", h ? "right" : "left", out.took[h] ? "takes" : "lets go of");
        else if (s_state.grip[h].closed && !wasClosed[h])
            Log("Cockpit: the %s hand closes and takes nothing: %.2f right, %.2f up, %.2f ahead of the eyes' place as he sat down", h ? "right" : "left", in.hand[h].at.x, in.hand[h].at.y, -in.hand[h].at.z);
        if (out.took[h])
            input::Buzz(h, 0.6f, 0.03f);
    }
    if (out.notch)
        input::Buzz(0, 0.4f, 0.02f);
    static double s_saidAt = 0.0;
    if (now - s_saidAt >= 1000.0) {
        s_saidAt = now;
        Log("Cockpit: the game's sticks: left %.2f %.2f, right %.2f %.2f%s", out.leftX, out.leftY, out.rightX, out.rightY, out.look ? "" : " (the right not sent)");
        if (in.gunKnown) {
            const cockpit::Aim right = cockpit::AimOf(cockpit::Rotate(in.hand[1].points, {0.0f, 0.0f, -1.0f}));
            if (in.lookKnown)
                Log("Cockpit: the head looks %.0f right, %.0f up of the vehicle's ahead", in.look.right / cockpit::kDeg, in.look.up / cockpit::kDeg);
            Log("Cockpit: the gun %.0f right, %.0f up of the vehicle's ahead; the right hand points %.0f right, %.0f up", in.gun.right / cockpit::kDeg,
                in.gun.up / cockpit::kDeg, right.right / cockpit::kDeg, right.up / cockpit::kDeg);
        }
    }
}
