// A turn bolt in the lever's place (handmag.h's Gun::bolt; turnbolt.h has the bolt itself): the hand that takes its knob, the glove on it by its fitted
// holds, and where the bolt is drawn. A part of handmag.cpp, which includes it inside its namespace, where its state and its helpers are; every program
// with handmag.cpp in it has turnbolt.cpp by it too. Nothing here runs for a gun with no bolt.

// ---- A turn bolt (Gun::bolt) ----
constexpr float kBoltLost = 0.18f;  // m: the hand this far from where the knob is lets go of it
float g_boltTook[3] = {}, g_boltKnob[3] = {};  // where the hand's middle and the knob were as it was taken, on the gun
float g_boltFingers[handpose::kBones][12] = {};
bool g_boltStepped = false;

// The lever's knob now: a turn bolt's where it stands; any other's at rest, or held back on its stop (a slide run dry: held).
void LeverNow(const Gun& gun, float held, float* at) {
    if (gun.bolt) {
        const turnbolt::Result now = turnbolt::Now();
        turnbolt::KnobAt(*gun.bolt, now.lift, now.back, at);
    } else {
        std::memcpy(at, gun.lever, 3 * sizeof(float));
        at[2] -= held;
    }
}

turnbolt::Result BoltFrame(const Frame& f, int side, const float* onGun, bool held) {
    turnbolt::Frame b;
    b.dt = f.dt;
    b.gun = f.gun->bolt;
    b.gunTracked = f.gunTracked;
    b.gunPose[0] = b.gunPose[5] = b.gunPose[10] = 1.0f;  // (the hand's already on the gun's frame)
    b.side = side;
    std::memcpy(b.hand, onGun, sizeof(b.hand));
    b.squeeze = held ? 1.0f : 0.0f;
    b.magazine = f.boltRounds;
    return turnbolt::Update(b);
}

// The hand on the bolt, this frame: the bolt follows its move from where it took the knob; the glove on the knob by its fitted holds.
void BoltHeld(const Frame& f, const float* onGun, int side, float grasp, Result& r) {
    const Gun& gun = *f.gun;
    if (r.leverTaken) {
        std::memcpy(g_boltTook, onGun, sizeof(g_boltTook));
        LeverNow(gun, 0.0f, g_boltKnob);
    }
    float at[3], knob[3];
    for (int i = 0; i < 3; ++i)
        at[i] = g_boltKnob[i] + onGun[i] - g_boltTook[i];
    LeverNow(gun, 0.0f, knob);
    const bool keeps = grasp >= kArm && Apart(at, knob) < kBoltLost;
    r.bolt = BoltFrame(f, side, at, keeps);
    g_boltStepped = true;
    if (!keeps) {
        g_state = State::kNone;
        Compose(f.gunPose, g_gloveInGun, r.glove);
        r.gloveBlend = g_gloveBlend;
        return;
    }
    r.fist = true;
    g_gloveBlend = std::min(g_gloveBlend + 0.35f, 1.0f);
    r.gloveBlend = g_gloveBlend;
    float homeKnob[3];
    turnbolt::KnobAt(*gun.bolt, r.bolt.lift, 0.0f, homeKnob);
    float mirrored[2][12];
    const float (*downFingers)[12] = nullptr;
    const float* down = LeverHoldFor(gun, side, g_leverUnder, mirrored[0], &downFingers);
    if (!down) {  // (no fitted hand: the fist on the knob, the wrist as the real hand has it)
        float gunInverse[12], glove[12], closes[3], on[3];
        InvertRigid(f.gunPose, gunInverse);
        Transform(f.gunPose, r.bolt.knob, on);
        Transform(f.glove, kFistGrip[side], closes);
        std::memcpy(glove, f.glove, sizeof(glove));
        for (int i = 0; i < 3; ++i)
            glove[i * 4 + 3] += on[i] - closes[i];
        Compose(gunInverse, glove, g_gloveInGun);
        std::memcpy(r.glove, glove, sizeof(glove));
        return;
    }
    // Its fitted hands from turned down (0: the lever's own) to turned up, evenly: the two about where the bolt is, and between them the glove's turn on the
    // gun, the knob's place in it and its fingers.
    const LeverHand* turned = gun.boltTurned[side == 1 ? 1 : g_leverUnder && gun.leverUnderHold ? 2 : 0];
    const int keys = turned ? kBoltTurned : 0;
    const float along = gun.bolt->lift > 0.0f ? std::clamp(r.bolt.lift / gun.bolt->lift, 0.0f, 1.0f) * static_cast<float>(keys) : 0.0f;
    const int first = std::min(static_cast<int>(along), std::max(keys - 1, 0));
    const float share = keys ? along - static_cast<float>(first) : 0.0f;
    float gloves[2][12], in[2][3], glove[12];
    const float (*fingers[2])[12] = {downFingers, downFingers};
    for (int k = 0; k < 2; ++k) {
        const int key = keys ? first + k : 0;
        const float* hold = down;
        if (key > 0) {
            hold = turned[key - 1].hold;
            if (side == 1)
                MirrorHold(turned[key - 1].hold, 0.0f, mirrored[k]), hold = mirrored[k];
            fingers[k] = turned[key - 1].fingers;
        }
        float at[3];
        turnbolt::KnobAt(*gun.bolt, keys ? gun.bolt->lift * static_cast<float>(key) / static_cast<float>(keys) : 0.0f, 0.0f, at);
        Transform(hold, at, in[k]);
        InvertRigid(hold, gloves[k]);
    }
    BlendTurn(gloves[0], gloves[1], share, glove);
    for (int i = 0; i < 3; ++i) {
        float reach = 0.0f;
        for (int k = 0; k < 3; ++k)
            reach += glove[i * 4 + k] * (in[0][k] + (in[1][k] - in[0][k]) * share);
        glove[i * 4 + 3] = homeKnob[i] - reach;
    }
    glove[11] -= r.bolt.back;
    std::memcpy(g_gloveInGun, glove, sizeof(glove));
    Compose(f.gunPose, g_gloveInGun, r.glove);
    if (fingers[0] && fingers[1]) {
        for (int b = 0; b < handpose::kBones; ++b)
            for (int k = 0; k < 12; ++k)
                g_boltFingers[b][k] = fingers[0][b][k] + (fingers[1][b][k] - fingers[0][b][k]) * share;
        r.leverFingers = g_boltFingers;
    }
}

// Every frame of a gun with a turn bolt, after the hand's: the bolt stands where it was left, nothing springs, and where it's to be drawn.
void BoltAfter(const Frame& f, Result& r) {
    const Gun& gun = *f.gun;
    if (!g_boltStepped) {
        const bool held = turnbolt::Now().held && g_state != State::kLever;
        if (held)
            turnbolt::LetGo();
        const float away[3] = {gun.bolt->knob[0], gun.bolt->knob[1], gun.bolt->knob[2] + 10.0f};
        r.bolt = g_state == State::kLever ? turnbolt::Now() : BoltFrame(f, r.side, away, false);
        r.bolt.letGo = held;
    }
    r.leverBack = r.bolt.back;
    r.leverNotch = gun.bolt->knob[0] < gun.bolt->axis[0] ? -r.bolt.lift : r.bolt.lift;
    r.leverLet = r.charged = r.leverMoving = false;
    r.leverPulled = 0.0f;
}
