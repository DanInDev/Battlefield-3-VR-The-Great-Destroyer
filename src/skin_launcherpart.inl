// The M320 under another rifle than the M416, worked by hand (#78, underbarrel.h): included by skin.cpp before DrawHeldPart. The launcher is one mesh on both, so
// its reload by hand (m320.h), its grip (InM320Zone, the game's left hand there) and its moving parts, all in the M416's body's space, serve every rifle once that
// space's place on the gun in hand is known: the mount. From the launcher's own frame (bone 0 of its tube's draw), which no reload moves, against its rest on the M416
// (kPartRests' first row). All under g_handsMutex.
constexpr float kM320FrameRest[3] = {0.000f, 0.008f, -0.142f}, kM320TubeRest[3] = {-0.019f, 0.012f, 0.454f}, kM320RoundRest[3] = {0.015f, 0.023f, 0.231f};
float g_heldM320Mount[12] = {};      // the M416's body's space into the held gun's frame
uint32_t g_heldM320Kind = 0;         // the gun it was measured on (its body's indices); 0 none
ULONGLONG g_heldM320SeenAt = 0;      // when that gun last had it drawn
bool g_heldLauncherMuzzle = false;   // it's the GP-30 (gp30.h), loaded at its muzzle, the space the hands know it in laid on its grip

// Which bone of an M320 draw is its tube's and its round's; -1 none in it.
int HeldM320TubeBone(UINT count, UINT start) {
    return (count == 7848 && start == 0) || (count == 9288 && start == 9288) ? 1 : -1;
}
int HeldM320RoundBone(UINT count, UINT start) {
    return count == 1440 && start == 7848 ? 0 : count == 9288 && start == 9288 ? 2 : -1;
}

// Its frame on the gun as the game draws the two in one view.
void NoteHeldM320(uint32_t kind, const float* gunInverse, const float* game, UINT count, UINT start) {
    if (!kind || count != 7848 || start != 0)
        return;
    const float back[12] = {1, 0, 0, -kM320FrameRest[0], 0, 1, 0, -kM320FrameRest[1], 0, 0, 1, -kM320FrameRest[2]};
    float on[12], mount[12];
    Compose(gunInverse, game, on);
    Compose(on, back, mount);
    for (const float v : mount)
        if (!std::isfinite(v) || std::fabs(v) > 2.0f)
            return;
    if (g_heldM320Kind != kind)
        Log("Held gun: the M320 under it (%u indices): the M416's space on its frame at (%.3f %.3f %.3f), its z (%.3f %.3f %.3f), its y (%.3f %.3f %.3f)", kind, mount[3], mount[7],
            mount[11], mount[2], mount[6], mount[10], mount[1], mount[5], mount[9]);
    std::memcpy(g_heldM320Mount, mount, sizeof(mount));
    g_heldM320Kind = kind;
    g_heldLauncherMuzzle = false;
    g_heldM320SeenAt = GetTickCount64();
}

// The GP-30's, from its body's bone.
void NoteHeldGp30(uint32_t kind, const float* gunInverse, const float* game, UINT count, UINT start) {
    if (!kind || count != gp30::kIndices || start != gp30::kColourStart)
        return;
    float on[12], mount[12];
    Compose(gunInverse, game + gp30::kBodyBone * 12, on);
    Compose(on, gp30::kSpaceOnBody, mount);
    for (const float v : mount)
        if (!std::isfinite(v) || std::fabs(v) > 2.0f)
            return;
    if (g_heldM320Kind != kind || !g_heldLauncherMuzzle)
        Log("Held gun: the GP-30 under it (%u indices): its body on its frame at (%.3f %.3f %.3f), its z (%.3f %.3f %.3f), its y (%.3f %.3f %.3f)", kind, on[3], on[7], on[11], on[2],
            on[6], on[10], on[1], on[5], on[9]);
    std::memcpy(g_heldM320Mount, mount, sizeof(mount));
    g_heldM320Kind = kind;
    g_heldLauncherMuzzle = true;
    g_heldM320SeenAt = GetTickCount64();
}
// Its round as the reload by hand has it: none in it, or on its way in; else the game's.
void PlaceHeldGp30(const skin::HandTargets& t, uint32_t kind, const float* gunPose, float* bones) {
    if (!t.m320Own || !t.m320Round || !kind || g_heldM320Kind != kind || !g_heldLauncherMuzzle)
        return;
    float* round = bones + gp30::kRoundBone * 12;
    if (t.m320Round == 1) {
        std::memset(round, 0, 12 * sizeof(float));
        return;
    }
    float space[12], at[12];
    Compose(gunPose, g_heldM320Mount, space);
    Compose(space, t.m320RoundOnGun, at);
    gp30::RoundBone(at, round);
}

// Its barrel and its round as the reload by hand has them (M320PartNow), on the gun where it's drawn (gunPose).
void PlaceHeldM320(const skin::HandTargets& t, uint32_t kind, const float* gunPose, UINT count, UINT start, float* bones) {
    if (!t.m320Own || !kind || g_heldM320Kind != kind)
        return;
    float space[12];
    Compose(gunPose, g_heldM320Mount, space);
    const auto place = [&](int bone, int part, const float* rest) {
        if (bone < 0)
            return;
        const float rel[12] = {1, 0, 0, rest[0], 0, 1, 0, rest[1], 0, 0, 1, rest[2]};
        if (float now[12]; M320PartNow(t, part, rel, now))
            Compose(space, now, bones + bone * 12);
        else
            std::memset(bones + bone * 12, 0, 12 * sizeof(float));  // (all its vertices on one point)
    };
    place(HeldM320TubeBone(count, start), 1, kM320TubeRest);
    place(HeldM320RoundBone(count, start), 2, kM320RoundRest);
}

// After its own draw: a round in the hand, and the cases lying or falling, each the round's mesh again with every other bone on one point (DrawArms' drawRounds).
void DrawHeldM320Rounds(int which, ID3D11DeviceContext* ctx, UINT count, UINT start, INT base, ID3D11Resource* resource, bool inHand, const float* inHandPose, const WorldPlacing& placing) {
    const bool gp = underbarrel::Gp30Draw(count, start);  // (the same round as the module has it, the GP-30's own drawn there)
    const int bone = gp ? gp30::kRoundBone : HeldM320RoundBone(count, start);
    if (bone < 0)
        return;
    thread_local std::vector<uint8_t> t_round;
    t_noHole = true;
    if (inHand) {
        t_round.assign(kGloveUploadSize, 0);
        float* const at = reinterpret_cast<float*>(t_round.data()) + bone * 12;
        std::memcpy(at, inHandPose, 12 * sizeof(float));
        if (gp)
            gp30::RoundBone(inHandPose, at);
        DrawWithPalette(which, ctx, count, start, base, resource, t_round.data(), kGloveUploadSize);
    }
    if (placing.have) {
        std::lock_guard lock(g_looseMutex);
        for (int p = 0; p < g_loosePoseCount; ++p) {
            if (g_loosePoses[p].kind != kLooseM320Case)
                continue;
            float world[12];
            Compose(g_loosePoses[p].bone, kM320RoundToCase, world);
            if (gp)
                gp30::RoundBone(world, world);
            t_round.assign(kGloveUploadSize, 0);
            WorldToDrawn(placing, world, g_looseOrigin, reinterpret_cast<float*>(t_round.data()) + bone * 12);
            if (DrawWithPalette(which, ctx, count, start, base, resource, t_round.data(), kGloveUploadSize))
                g_looseDraws.fetch_add(1, std::memory_order_relaxed);
        }
    }
    t_noHole = false;
}
