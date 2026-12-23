// The revolvers' cylinders by hand in the game: the .44 Magnum's on its crane, the MP412 Rex's in its barrel that breaks open (cylinder.h; included in hands.cpp's unnamed namespace before TubeByHand, whose helpers it shares).
// Once a frame with the .44 drawn (CylinderByHand): its frame from the hands, its events into the server's count (ammo::TogetherMagazine: the ejector's
// 'out' puts every round back in the pouch, the speedloader's 'in' fills six; the server's revolvers rule, bfvr-sync), the buzz and the log. For input.cpp:
// no shot with the cylinder unlatched (CylinderOpen), and the magazine button (B tapped; X off the menu) as the cylinder's release (CylinderRelease).
// For the drawing: the crane, rod and cylinder and the speedloader (skin_cylinder.inl), the left glove on the seated loader, the knob's pinch.
//
// The release is a tap, not a held button: the thumb pushes the latch for kReleaseHold after it, long enough to tip or flick the cylinder out (or take it
// by the other hand); home still then, it latches again.
//
// weapon.txt "cylindertest 1" (the bench: the stand-in or the simulated headset holds the .44 in its right hand): a scripted left hand runs the whole reload in 9 s:
// the release, the cylinder taken and swung out, the rod pushed (every round out), a speedloader from the belly onto the axis and pushed (six in), let go
// of at the belly, the cylinder pushed home by a finger. Once; "cylindertest 1" again runs it again.

std::atomic<bool> g_cylinderInHand{false}, g_cylinderUnlatchedNow{false};
std::atomic<unsigned long long> g_cylinderReleaseUntil{0};
constexpr unsigned long long kReleaseHold = 1000;  // ms
int g_cylinderGunHand = 1;
float g_cylinderGameMoving = 0.0f;  // s the game's own move has played on it: past kGameReloadAfter, its reload (X held), not a shot's kick
constexpr float kGameReloadAfter = 0.5f;
float g_cylinderTestClock = -1.0f;  // the scripted hand's clock (-1 not running)
int g_cylinderTestWas = 0;

// The .44 counted by the server mod, its cylinder by hand on: the module's.
bool CylinderLive(int& loaded, int& spare) {
    int capacity = 0;
    return g_on && skin::CylinderByHand() && skin::HeldCylinderGun() && posebridge::ServerAmmo(loaded, spare, capacity);
}

cylinder::Result CylinderFrame(const skin::HandTargets& t, const float* headPose, const float* tracked, bool trackedLeft, bool gunLeftHands, float dt, bool* scripted,
                               float* scriptGlove) {
    *scripted = false;
    int loaded = 0, spare = 0;
    const cylinder::Gun* gun = skin::HeldCylinderGun();
    static const cylinder::Gun* s_holdOf = nullptr;
    if (gun && gun != s_holdOf) {
        // Another revolver: nothing of the last one's stays in the hand or open, and its own speedloader's place in the pinch.
        if (s_holdOf)
            cylinder::Clear();
        s_holdOf = gun;
        const float* on = mp412rows::kOnTaurusLoader;
        const float moved[12] = {1, 0, 0, on[0], 0, 1, 0, on[1], 0, 0, 1, on[2]};
        float hold[12];
        Compose(loaderposes::kLoaderInGlove, moved, hold);
        cylinder::SetHold(gun->breaks ? hold : loaderposes::kLoaderInGlove, loaderposes::kFingers);
        Log("%s: a speedloader carried by its knob, pinched by the thumb, index and middle (loaderposes.h)", gun->name);
    }
    const char* const name = gun ? gun->name : ".44";
    const bool live = CylinderLive(loaded, spare);
    cylinder::Frame f;
    f.dt = dt;
    f.gun = gun;
    f.active = live && t.gun && !gunLeftHands;
    f.gunTracked = t.gun;
    std::memcpy(f.gunPose, t.launcherPose, sizeof(f.gunPose));
    std::memcpy(f.headPose, headPose, sizeof(f.headPose));
    if (!cylinder::Holding()) {
        const grasp::Result& held = g_graspNow;
        if (!g_freeOn)
            g_cylinderGunHand = 1;
        else if ((held.holder == grasp::Holder::kHeld || held.holder == grasp::Holder::kGlide) && (held.trigger == 0 || held.trigger == 1))
            g_cylinderGunHand = held.trigger;
    }
    f.gunHand = g_cylinderGunHand;
    f.releaseHeld = GetTickCount64() < g_cylinderReleaseUntil.load(std::memory_order_relaxed);
    static float s_tips[2][3];
    static bool s_haveTips = false;
    if (!s_haveTips) {
        float joints[5][4][3];
        handpose::Joints(joints);
        std::memcpy(s_tips[0], joints[1][3], sizeof(s_tips[0]));
        std::memcpy(s_tips[1], joints[2][3], sizeof(s_tips[1]));
        s_haveTips = true;
    }
    auto touches = [&](int side, cylinder::HandIn& h) {
        GlovePoint(side, h.glove, cylinder::kHandInGlove, h.touch[0]);
        GlovePoint(side, h.glove, s_tips[0], h.touch[1]);
        GlovePoint(side, h.glove, s_tips[1], h.touch[2]);
        h.touches = 3;
    };
    cylinder::HandIn& left = f.hand[0];
    XrPosef leftGrip{};
    left.tracked = trackedLeft && !g_lining && HandPoseOf(0, leftGrip);
    std::memcpy(left.glove, tracked, sizeof(left.glove));
    left.gripRoom[0] = leftGrip.position.x, left.gripRoom[1] = leftGrip.position.y, left.gripRoom[2] = leftGrip.position.z;
    left.squeeze = SqueezeOf(0);
    left.trigger = TriggerOf(0);
    left.busy = pouch::HoldingSide() == 0 || g_onLauncherBy[0] || g_leftOnGrip || g_leftSpent || QteHand(0) || g_useOwnsBy[0] || grenades::Holding(0);
    touches(0, left);
    cylinder::HandIn& right = f.hand[1];
    XrPosef rightGrip{};
    right.tracked = g_rightWorks && HandPoseOf(1, rightGrip) && g_cylinderGunHand == 0;
    std::memcpy(right.glove, g_rightFree, sizeof(right.glove));
    right.gripRoom[0] = rightGrip.position.x, right.gripRoom[1] = rightGrip.position.y, right.gripRoom[2] = rightGrip.position.z;
    right.squeeze = SqueezeOf(1);
    right.trigger = TriggerOf(1);
    right.busy = pouch::HoldingSide() == 1 || g_onLauncherBy[1] || g_onGripBy[1] || g_spentBy[1] || QteHand(1) || g_useOwnsBy[1] || grenades::Holding(1);
    touches(1, right);
    f.haveBody = pouch::BodyFrame(f.neck, f.yaw);
    f.loaded = loaded;
    f.spare = spare;
    g_cylinderGameMoving = f.active && skin::HeldGameMoving() ? g_cylinderGameMoving + dt : 0.0f;
    f.gameReload = g_cylinderGameMoving > kGameReloadAfter;
    // ---- The scripted hand ----
    // (Over a tracked left hand too: the simulated headset's bench (-Sim), the one with the server's counts, has one.)
    const int test = f.active ? skin::CylinderTest() : 0;
    if (test != g_cylinderTestWas) {
        g_cylinderTestClock = test == 1 ? 0.0f : -1.0f;
        g_cylinderTestWas = test;
        if (test == 1)
            Log("%s: cylindertest 1: the scripted left hand's reload begins (%d loaded, %d spare)", name, loaded, spare);
    }
    if (test == 1 && g_cylinderTestClock >= 0.0f && gun) {
        const float c = g_cylinderTestClock += dt;
        const cylinder::Gun& g = *gun;
        float glove[12];
        // The hand's turn: the left controller's own where it's tracked (the simulated headset's), else the gun's; its middle placed where the script says.
        auto handAt = [&](const float* onGun) {
            float view[3];
            Transform(f.gunPose, onGun, view);
            std::memcpy(glove, trackedLeft && Finite(tracked, 12) ? tracked : f.gunPose, sizeof(glove));
            float middle[3];
            GlovePoint(0, glove, cylinder::kHandInGlove, middle);
            glove[3] += view[0] - middle[0], glove[7] += view[1] - middle[1], glove[11] += view[2] - middle[2];
        };
        auto ease = [](float from, float to, float now) {
            const float s = std::fmin(std::fmax((now - from) / (to - from), 0.0f), 1.0f);
            return s * s * (3.0f - 2.0f * s);
        };
        float squeeze = 0.0f;
        left.forceBelly = false;
        left.busy = false;
        f.releaseHeld = c < 1.0f;  // (the tap's hold, kReleaseHold: the cylinder taken within it)
        // (Its cylinder's middle; a break's barrel, over the hinge from it.)
        const float held[3] = {g.axis[0], g.axis[1], g.breaks ? 0.5f * (g.front + g.barrelEnd) + 0.02f : g.middleZ};
        auto aroundHinge = [&](float swing, float* at) { cylinder::PlaceAt(g, swing, held, at); };
        if (c < 0.5f) {
            float at[3];
            aroundHinge(0.0f, at);
            at[0] += 0.08f;
            handAt(at);
        } else if (c < 1.6f) {  // on the cylinder, squeezed, round the hinge to the stop
            float at[3];
            aroundHinge(g.open * ease(0.7f, 1.5f, c), at);
            handAt(at);
            squeeze = c >= 0.6f ? 1.0f : 0.0f;
        } else if (c < 2.6f && g.breaks) {  // (no rod: its cases went as it opened)
            float at[3];
            aroundHinge(g.open, at);
            at[0] += 0.15f;
            handAt(at);
        } else if (c < 2.6f) {  // the rod's tip pushed back
            float crane[12], tip[3];
            cylinder::CraneMove(g, g.open, crane);
            Transform(crane, g.rodTip, tip);
            tip[2] += 0.004f - (g.rodTravel + 0.002f) * ease(1.8f, 2.4f, c);
            handAt(tip);
        } else if (c < 3.2f) {  // to the belly, squeezed there
            float at[3];
            aroundHinge(g.open, at);
            at[1] -= 0.10f;
            handAt(at);
            left.forceBelly = true;
            squeeze = c >= 2.9f ? 1.0f : 0.0f;
        } else if (c < 5.0f) {  // onto the axis and pushed past its seat
            const float seat = g.middleZ - g.loaderSeat;
            float bone[12], view[12];
            cylinder::LoaderOnAxis(g, g.open, seat - 0.02f + (0.02f + g.loaderPush) * ease(3.4f, 4.6f, c), bone);
            Compose(f.gunPose, bone, view);
            cylinder::GloveFor(0, view, glove);
            squeeze = 1.0f;
        } else if (c < 5.6f) {  // let go of at the belly
            float at[3];
            aroundHinge(g.open, at);
            at[1] -= 0.10f;
            handAt(at);
            left.forceBelly = true;
            squeeze = c < 5.3f ? 1.0f : 0.0f;
        } else if (c < 8.0f) {  // a finger on its outer side, pushing it home round the hinge
            const float swing = g.open * (1.0f - ease(6.0f, 7.4f, c));
            float way[3], home[3], at[3];
            cylinder::WayOut(g, held[2], way);
            const float n = std::hypot(way[0], way[1]);  // (across its line: a break's from under its barrel)
            for (int k = 0; k < 3; ++k)
                home[k] = held[k] + (k < 2 ? way[k] / n * (g.radius + 0.006f) : 0.0f);
            cylinder::PlaceAt(g, swing, home, at);
            handAt(at);
        } else {
            float at[3];
            aroundHinge(0.0f, at);
            at[0] += 0.08f;
            handAt(at);
            if (c >= 9.0f) {
                g_cylinderTestClock = -1.0f;
                Log("%s: cylindertest 1: done (%d loaded, %d spare)", name, loaded, spare);
            }
        }
        left.tracked = true;
        std::memcpy(left.glove, glove, sizeof(left.glove));
        float at[3], room[3];
        GlovePoint(0, glove, cylinder::kHandInGlove, at);
        Transform(headPose, at, room);
        std::memcpy(left.gripRoom, room, sizeof(left.gripRoom));
        left.squeeze = squeeze;
        left.trigger = 0.0f;
        if (c >= 2.6f && c < 5.6f)
            left.touches = 0;  // (the hand with a loader, or on its way to one: nothing pushed)
        else
            touches(0, left);
        std::memcpy(scriptGlove, glove, 12 * sizeof(float));
        *scripted = true;
    }
    const cylinder::Result r = cylinder::Update(f);
    const int side = r.side == 1 ? 1 : 0;
    const int gunSide = side == 0 ? 1 : 0;
    if (r.spentSqueeze)
        g_freshBy[side] = false;
    // ---- Its events ----
    if (r.released) {
        input::Buzz(gunSide, 0.3f, 0.020f);
        Log("%s: the cylinder's latch let go", name);
    }
    if (r.swungOut) {
        input::Buzz(gunSide, 0.5f, 0.030f);
        Log("%s: %s", name, gun && gun->breaks ? "broken open, the barrel down" : "the cylinder out on its crane");
    }
    if (r.closed) {
        input::Buzz(gunSide, 0.6f, 0.040f);
        Log("%s: the cylinder home, latched", name);
    }
    if (r.ejected) {
        input::Buzz(side, 0.4f, 0.030f);
        input::Buzz(gunSide, 0.3f, 0.030f);
        const bool sent = ammo::TogetherMagazine(false, "the revolver's rounds (the ejector)");
        Log("%s: the ejector %s: %d rounds and %d cases out%s", name, gun && gun->breaks ? "as it opened" : "pushed", r.ejectedLive, r.ejectedCases, sent ? "" : " (no server mod: nothing counted)");
    }
    if (r.took) {
        input::Buzz(side, 0.15f, 0.020f);
        Log("%s: a speedloader from the belly (the %s hand; %d spare)", name, kHandName[side], spare);
    }
    if (r.squeezed)
        Log("%s: squeezed at the belly: no speedloader (%s)", name, *r.note ? r.note : "nothing to take");
    if (r.onCylinder)
        Log("%s: the speedloader onto the cylinder's axis", name);
    if (r.offCylinder)
        Log("%s: the speedloader off the cylinder", name);
    if (r.loaded) {
        input::Buzz(side, 0.5f, 0.030f);
        const bool sent = ammo::TogetherMagazine(true, "a revolver's speedloader");
        Log("%s: the speedloader let its %d rounds go into the chambers%s", name, r.loadedRounds, sent ? "" : " (no server mod: nothing counted)");
    }
    if (r.putBack)
        Log("%s: the speedloader put back at the belly", name);
    if (r.letGo)
        Log("%s: the speedloader let go of (it falls)", name);
    g_cylinderInHand.store(live && t.gun, std::memory_order_relaxed);
    g_cylinderUnlatchedNow.store(r.active && r.outOfBattery, std::memory_order_relaxed);
    return r;
}

// The drawing's half (after the gloves are placed, before skin's): the moved parts, the loader.
void CylinderTargets(skin::HandTargets& t, const cylinder::Result& r) {
    const cylinder::Gun* gun = skin::HeldCylinderGun();
    if (!gun || !r.active)
        return;
    t.heldCylinder = true;
    cylinder::CraneMove(*gun, r.swing, t.heldCraneMove);
    cylinder::RodMove(*gun, r.swing, r.rod, t.heldRodMove);
    cylinder::CylinderMove(*gun, r.swing, r.spin, t.heldCylinderMove);
    if (r.loader == cylinder::Loader::kOnCylinder) {
        t.heldLoader = true;
        t.heldLoaderOnGun = true;
        std::memcpy(t.heldLoaderPose, r.loaderOnGun, sizeof(t.heldLoaderPose));
    } else if (r.loader == cylinder::Loader::kInHand) {
        t.heldLoader = true;
        t.heldLoaderOnGun = false;
        if (r.side == 0 && t.left)
            Compose(t.leftPose, r.loaderInGlove, t.heldLoaderPose);
        else
            std::memcpy(t.heldLoaderPose, r.loaderView, sizeof(t.heldLoaderPose));
    }
    // Its cartridges, where they're a draw of their own (the MP412's): in the loader till it lets them go, then in the chambers with it open.
    if (t.heldLoader && r.loaderFull) {
        t.heldRounds = true;
        t.heldRoundsOnGun = t.heldLoaderOnGun;
        std::memcpy(t.heldRoundsPose, t.heldLoaderPose, sizeof(t.heldRoundsPose));
    } else if (r.chambersFull) {
        t.heldRounds = true;
        t.heldRoundsOnGun = true;
        cylinder::LoaderOnAxis(*gun, r.swing, gun->middleZ - gun->loaderSeat + gun->loaderPush + mp412rows::kRoundsHome, t.heldRoundsPose);
    }
}
