// The .44 Magnum's cylinder by hand drawn (cylinder.h; included in skin.cpp's unnamed namespace after TubeOf). hands_cylinder.inl sets the targets'
// heldCylinder fields each frame; the held gun's draw (its colour pass and its depth pass, the same bones: taurus44rows.h) calls PoseCylinder with the bones
// it's about to upload, in the view's space as t.launcherPose is.
//
// Each moving part's bone at rest relative to the frame bone is a move alone (taurus44rows.h's rests, from the dump): placed as launcherPose x move x rest, the
// part where the hands have it, whatever the game's animation has it at (its own reload swings them too; hands.cpp leaves heldCylinder off then).

void PoseCylinder(const skin::HandTargets& t, float* bones) {
    const auto place = [&](int bone, const float* move, const float* rest) {
        const float at[12] = {1, 0, 0, rest[0], 0, 1, 0, rest[1], 0, 0, 1, rest[2]};
        float onFrame[12];
        Compose(move, at, onFrame);
        Compose(t.launcherPose, onFrame, bones + bone * 12);
    };
    place(taurus44rows::kCraneBone, t.heldCraneMove, taurus44rows::kCraneRest);
    place(taurus44rows::kRodBone, t.heldRodMove, taurus44rows::kRodRest);
    place(taurus44rows::kCylinderBone, t.heldCylinderMove, taurus44rows::kCylinderRest);
    if (t.heldLoader) {
        float* loader = bones + taurus44rows::kLoaderBone * 12;
        if (t.heldLoaderOnGun)
            Compose(t.launcherPose, t.heldLoaderPose, loader);
        else
            std::memcpy(loader, t.heldLoaderPose, 48);
    }
}
