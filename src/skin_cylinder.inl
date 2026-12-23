// The .44 Magnum's cylinder by hand drawn (cylinder.h; included in skin.cpp's unnamed namespace after TubeOf). hands_cylinder.inl sets the targets'
// heldCylinder fields each frame; the held gun's draw (its colour pass and its depth pass, the same bones: taurus44rows.h) calls PoseCylinder with the bones
// it's about to upload, in the view's space as t.launcherPose is.
//
// Each moving part's bone at rest relative to the frame bone is a move alone (taurus44rows.h's rests, from the dump): placed as launcherPose x move x rest, the
// part where the hands have it, whatever the game's animation has it at (its own reload swings them too; hands.cpp leaves heldCylinder off then).

// The gun's own moving bones and their rests on the frame, and where its depth pass's bones for the body start.
struct CylinderBones {
    int optIn;
    int crane, rod, cylinder, loader;  // (rod -1: none)
    const float *craneRest, *rodRest, *cylinderRest;
    int depthFrom;
};
constexpr CylinderBones kCylinderBones[] = {
    {kOptInTaurus44, taurus44rows::kCraneBone, taurus44rows::kRodBone, taurus44rows::kCylinderBone, taurus44rows::kLoaderBone, taurus44rows::kCraneRest,
     taurus44rows::kRodRest, taurus44rows::kCylinderRest, 0},
    {kOptInMp412, mp412rows::kBarrelBone, -1, mp412rows::kCylinderBone, mp412rows::kLoaderBone, mp412rows::kBarrelRest, nullptr, mp412rows::kCylinderRest,
     mp412rows::kDepthFrame},
};
const CylinderBones* CylinderBonesOf(int optIn) {
    for (const CylinderBones& row : kCylinderBones)
        if (row.optIn == optIn)
            return &row;
    return nullptr;
}

// The six cartridges at their bone (the first), every other of their draw's bones on one point (its thrown cases).
void PoseRounds(const skin::HandTargets& t, float* bones) {
    std::memset(bones, 0, (1 + mp412rows::kCaseBones) * 48);
    if (!t.heldRounds)
        return;
    const float on[12] = {1, 0, 0, mp412rows::kRoundsOnLoader[0], 0, 1, 0, mp412rows::kRoundsOnLoader[1], 0, 0, 1, mp412rows::kRoundsOnLoader[2]};
    float at[12];
    Compose(t.heldRoundsPose, on, at);
    if (t.heldRoundsOnGun)
        Compose(t.launcherPose, at, bones);
    else
        std::memcpy(bones, at, 48);
}

void PoseCylinder(const CylinderBones& row, const skin::HandTargets& t, bool depth, float* palette) {
    float* const bones = palette + (depth ? row.depthFrom : 0) * 12;
    const auto place = [&](int bone, const float* move, const float* rest) {
        const float at[12] = {1, 0, 0, rest[0], 0, 1, 0, rest[1], 0, 0, 1, rest[2]};
        float onFrame[12];
        Compose(move, at, onFrame);
        Compose(t.launcherPose, onFrame, bones + bone * 12);
    };
    place(row.crane, t.heldCraneMove, row.craneRest);
    if (row.rod >= 0)
        place(row.rod, t.heldRodMove, row.rodRest);
    place(row.cylinder, t.heldCylinderMove, row.cylinderRest);
    if (t.heldLoader) {
        float* loader = bones + row.loader * 12;
        if (t.heldLoaderOnGun)
            Compose(t.launcherPose, t.heldLoaderPose, loader);
        else
            std::memcpy(loader, t.heldLoaderPose, 48);
    } else if (row.depthFrom) {
        std::memset(bones + row.loader * 12, 0, 48);  // (the MP412's own is drawn only in its own reload)
    }
    if (depth && row.depthFrom)
        PoseRounds(t, palette);
}
