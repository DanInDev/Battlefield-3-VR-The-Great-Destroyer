// weapon.txt "solidfuzz" (solidfuzz.h), a part of src/hands.cpp: the scripted hands of this picture led by it, after build\freehands.txt's rounds have had their say (while one of those runs, nothing of
// this). The right hand's place goes to input.cpp's stand-in, the left's is given as a round's own hand is (g_test).
void RunSolidFuzz(const float* headPose, float dt) {
    using namespace solidfuzzrun;
    State& f = g_state;
    f.moves = false;
    if (!f.going)
        return;
    XrPosef real{};
    if (!input::StandInOn() || !input::StandingIn() || input::HandPose(0, real) || freetune::Test() > 0)
        return;  // (a controller tracked, no stand-in, a round of its own: it waits)
    // His head's yaw alone, at his eyes.
    const float yaw = std::atan2(headPose[2], headPose[10]), c = std::cos(yaw), s = std::sin(yaw);
    float held[2][3] = {};
    for (int k = 0; k < 2; ++k) {
        float view[3], room[3];
        if (!solidjudgerun::Held(k == 0 ? 1 : 0, view))
            continue;
        for (int i = 0; i < 3; ++i)
            room[i] = headPose[i * 4] * view[0] + headPose[i * 4 + 1] * view[1] + headPose[i * 4 + 2] * view[2];
        held[k][0] = c * room[0] - s * room[2], held[k][1] = room[1], held[k][2] = s * room[0] + c * room[2];
    }
    f.wander.Step(dt, held, f.hands);
    if (!f.wander.Going()) {
        f.going = false;
        Log("Solid: the scripted hands have wandered their %.0f s: %d ways while something held one of them", static_cast<double>(f.word.seconds), f.wander.Pressed());
        return;
    }
    f.moves = true;
    // The left: the scripted one's own turn (the right's mirrored), swung by its own; or on the gun's front, shut, where the game's own left palm rests on it (RunFreeTest's kGuard).
    TestHand& h = g_test[0];
    XrPosef standIn{};
    if (!input::HandPose(1, standIn))
        return;
    float grip[12], bones[handpose::kBones][12];
    const solidfuzz::Hand& w = f.hands[0];
    bool have = false;
    static bool s_onGun = false;
    static float s_toRight[12];  // that hand's grip from the right one's, as it took hold: the two go as one from there, so both press
    // It goes there and back as a hand does, and its speed is told as a runtime tells a real one's: the rules look ahead by it.
    static float s_was[12], s_from[12], s_into = 1.0f;
    static bool s_haveWas = false, s_to = false;
    static uint32_t s_picture = 0;
    s_haveWas = s_haveWas && s_picture + 1 == g_updateSerial, s_picture = g_updateSerial;
    if (w.onGun != s_to) {
        s_to = w.onGun, s_into = s_haveWas ? 0.0f : 1.0f;
        if (s_haveWas)
            std::memcpy(s_from, s_was, sizeof(s_from));
    }
    s_into = std::fmin(s_into + dt / solidfuzz::kOnto, 1.0f);
    float right[12];
    PoseMatrix(standIn, right);
    if (!w.onGun)
        s_onGun = false;
    if (s_onGun) {
        Compose(right, s_toRight, grip), have = true;
    } else if (w.onGun && g_haveLastGunRoom && SupportTable(bones)) {
        const bool front = g_profile.pose == gunprofile::Pose::kLauncher;
        float glove[12], back[12];
        Compose(g_lastGunRoom, bones[front ? 1 : 0], glove);
        if (front) {
            float at[3], now[3];
            Transform(g_lastGunRoom, g_profile.support[0], at), Transform(glove, kPalmMiddle, now);
            for (int i = 0; i < 3; ++i)
                glove[i * 4 + 3] += at[i] - now[i];
        }
        if (Invert(g_leftOffset, back)) {
            Compose(glove, back, grip);
            float toRight[12];
            InvertRigid(right, toRight);
            Compose(toRight, grip, s_toRight);
            have = Finite(grip, 12), s_onGun = have && s_into >= 1.0f;
        }
    }
    if (!have) {
        const float y = yaw + w.yaw * 0.7f, p = w.up;
        const float cy = std::cos(y), sy = std::sin(y), cp = std::cos(p), sp = std::sin(p);
        const float turn[12] = {cy, sy * sp, sy * cp, headPose[3] + c * w.at[0] + s * w.at[2], 0.0f, cp, -sp, headPose[7] + w.at[1], -sy, cy * sp, cy * cp, headPose[11] - s * w.at[0] + c * w.at[2]};
        std::memcpy(grip, turn, sizeof(grip));
    }
    if (s_into < 1.0f)
        solidfuzz::Between(s_from, grip, s_into * s_into * (3.0f - 2.0f * s_into), grip);
    h = TestHand{};
    h.on = true;
    h.grip = MatrixPose(grip);
    h.step.where = freetest::Where::kFront;
    h.step.squeeze = w.onGun && have && s_into >= 1.0f ? 1.0f : 0.0f;
    h.step.sensed = true;
    if (s_haveWas)
        solidfuzz::SpeedOf(s_was, grip, dt, h.velocity, h.spin);
    std::memcpy(s_was, grip, sizeof(s_was)), s_haveWas = true;
}
