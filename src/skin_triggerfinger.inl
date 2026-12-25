// The trigger finger off the trigger during a reload by hand (triggerfinger.h, #72), in the gloves' three passes: included by skin.cpp.
// Measured from the gloves' colour draw before anything bends it (its grip is the gun's own), kept for the depth passes, which haven't all its bones.
void TriggerFingerOff(int armDraw, float (*palette)[12], float share) {
    static float s_bends[3] = {};
    static bool s_have = false;
    static float s_said[3] = {-1000.0f, 0.0f, 0.0f};
    if (armDraw == 0 && handpose::RightIndexBends(palette, s_bends)) {
        s_have = true;
        if (share >= 1.0f && std::fabs(s_bends[0] - s_said[0]) + std::fabs(s_bends[1] - s_said[1]) + std::fabs(s_bends[2] - s_said[2]) > 15.0f) {
            std::memcpy(s_said, s_bends, sizeof(s_said));
            Log("Trigger finger: off the trigger, along the frame: this grip bends it %.0f, %.0f and %.0f degrees", s_bends[0], s_bends[1], s_bends[2]);
        }
    }
    if (!s_have)
        return;
    float open[3];
    triggerfinger::Open(s_bends, share, open);
    if (armDraw == 0)
        handpose::BendRightJoints(palette, 1, open);
    else if (armDraw == 1)
        handpose::BendRightJoints(palette, 1, open, handpose::kGloveDepthRight, std::size(handpose::kGloveDepthRight));
    else if (armDraw == 4)
        handpose::BendRightJoints(palette, 1, open, handpose::kBodyDepthRight, std::size(handpose::kBodyDepthRight));
}
