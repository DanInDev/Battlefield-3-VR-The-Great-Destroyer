// hands.cpp's side of the light and laser button (lightbutton.h): included once, inside hands.cpp's own unnamed namespace. Off: a flag's read.

lightbutton::State g_light;

// The gun in the hands, what's drawn on it and what bars a press, now: all of the step's but the hands.
lightbutton::In LightNow() {
    namespace lb = lightbutton;
    lb::In in;
    in.nowMs = GetTickCount64();
    in.mode = lb::Mode();
    const bool held = skin::HeldGunInHand(), rifle = !held && skin::RifleInHand();
    if (hands::HoldsGun() && !hands::GunStowed())
        in.row = lb::RowOf(held ? skin::HeldGunKind() : rifle ? lb::kM416 : 0u);
    for (int k = 0; k < 2 && in.row; ++k)
        in.drawn[k] = lb::Drawn(in.row->part[k].kind, in.nowMs);
    in.scene = g_scripted.load(std::memory_order_relaxed) || input::InCutscene();
    in.event = QteHand(0) || QteHand(1) || input::QteKeyInPlay() || input::QteFightLive();
    in.seat = mountseat::Seated() || mountseat::InVehicle();
    in.menu = skin::GamePaused();
    return in;
}

// A free hand's trigger as the gun's own takes are to see it (handmag.h, shellload.h): none of a pull that is the light's, the nearer of the two
// (lightbutton.h's LightHas). glove: that hand's, as they are given it. The word off: the trigger itself, as before.
float TriggerForGun(const skin::HandTargets& t, int side, const float* glove) {
    namespace lb = lightbutton;
    static lb::Pull s_pull[2];
    const float trigger = TriggerOf(side);
    if (lb::Mode() <= 0)
        return trigger;
    float toModule = 1e9f, toGun = 1e9f;
    bool free = false;
    const bool fresh = !s_pull[side].pulled && trigger >= lb::kPullFrom;
    if (fresh && skin::HeldGunInHand()) {  // (the M416's handle and magazine are nowhere near its light)
        const lb::In in = LightNow();
        const float palm[3] = {side == 1 ? -g_leftAnchor[0] : g_leftAnchor[0], g_leftAnchor[1], g_leftAnchor[2]};
        const float middle[3] = {side == 1 ? -shellload::kHandInGlove[0] : shellload::kHandInGlove[0], shellload::kHandInGlove[1], shellload::kHandInGlove[2]};
        float inverse[12], at[3], onGun[3];
        InvertRigid(t.launcherPose, inverse);
        Transform(glove, palm, at);
        Transform(inverse, at, onGun);
        lb::Nearest(in, onGun, toModule);
        free = g_emptyNow[side].load(std::memory_order_relaxed) && SqueezeOf(side) < lb::kGripOpen && lb::Gate(in) == lb::Why::kPress;
        if (const handmag::Gun* gun = skin::HeldMagGun())
            toGun = handmag::TriggerNear(*gun, t.launcherPose, glove, side);
        if (const shellload::Gun* tube = skin::HeldTubeGun()) {
            Transform(glove, middle, at);
            Transform(inverse, at, onGun);
            const float d[3] = {onGun[0] - tube->handle[0], onGun[1] - tube->handle[1], onGun[2] - tube->handle[2]}, apart = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
            toGun = apart <= tube->handleReach ? std::fmin(toGun, apart) : toGun;
        }
    }
    const bool light = lb::LightHas(s_pull[side], trigger, free, toModule, toGun);
    if (fresh && free && !light && toModule <= lb::kReach)
        Log("Light button: the %s hand's trigger %.0f cm from the light or laser, but %.0f from the gun's own handle or magazine: the gun's, not the light's",
            side == 1 ? "right" : "left", toModule * 100.0f, toGun * 100.0f);
    return light ? 0.0f : trigger;
}

// The hands as this frame has them, on the gun they hold: a held gun by its Wep_Root (t.launcherPose), the M416 by its own (t.gunPose).
void LightButtonStep(const skin::HandTargets& t) {
    namespace lb = lightbutton;
    static const char* const kSide[2] = {"left", "right"};
    static ULONGLONG s_testAt = 0;
    if (lb::Mode() <= 0) {
        lb::Stop(g_light);
        return;
    }
    lb::In in = LightNow();
    float inverse[12];
    InvertRigid(skin::HeldGunInHand() ? t.launcherPose : t.gunPose, inverse);
    for (int s = 0; s < 2; ++s) {
        lb::HandIn& h = in.hand[s];
        XrPosef pose;
        h.read = (s == 0 || (g_freeOn && g_rightSeen)) && ReadOf(s) && HandPoseOf(s, pose);
        h.front = (g_supportingBy[s] || g_onLauncherBy[s]) && !g_onM320By[s];
        h.empty = g_emptyNow[s].load(std::memory_order_relaxed) && !h.front;  // (nothing in it as the last frame ended)
        h.trigger = TriggerOf(s), h.squeeze = SqueezeOf(s);
        Transform(inverse, s == 0 ? t.leftWrist : g_rightPalm, h.palm);
    }
    lb::Out o = lb::Step(g_light, in);
    // (weapon.txt "lightbuttontest N": N presses with nobody in the headset, 1.5 s apart, as fireselecttest.)
    const bool test = !o.press && lb::g_tests.load(std::memory_order_relaxed) > 0 && input::StandingIn() && (in.drawn[0] || in.drawn[1]) &&
                      in.nowMs - s_testAt > 1500;
    if (test) {
        s_testAt = in.nowMs;
        lb::g_tests.fetch_sub(1, std::memory_order_relaxed);
        o.why = lb::Gate(in);
        o.press = o.why == lb::Why::kPress, o.refused = !o.press;
        o.side = o.part = -1;
    }
    if (o.missed)
        Log("Light button: the %s hand's trigger %.0f cm from the %s's %s: too far for it (%.0f cm)", kSide[o.side], o.distance * 100.0f, in.row->name,
            o.part ? "laser" : "light", lb::kReach * 100.0f);
    if (!o.press && !o.refused)
        return;
    char by[96];
    if (o.side < 0)
        sprintf_s(by, "the test's press");
    else if (o.part < 0)
        sprintf_s(by, "the %s hand's trigger tapped on the gun's front", kSide[o.side]);
    else
        sprintf_s(by, "the %s hand's trigger at its %s (%.0f cm)", kSide[o.side], o.part ? "laser" : "light", o.distance * 100.0f);
    const char *no = lb::WhyWord(o.why), *const name = in.row ? in.row->name : "gun";
    char key[24] = "";
    if (o.press && input::TapWeaponLight(&no, key, sizeof(key))) {
        Log("Light button: the %s: %s: the game's light key (%s) sent", name, by, key);
        const int side = o.side < 0 ? 0 : o.side;
        input::Buzz(side, 0.4f, 0.02f);
        if (lb::g_click.load(std::memory_order_relaxed))
            sounds::Play("lightswitch", side == 0 ? -0.3f : 0.3f);
    } else {
        Log("Light button: the %s: %s: nothing sent: %s", name, by, no);
    }
}
