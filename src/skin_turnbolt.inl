// The M98B's turn bolt by hand drawn (turnbolt.h; included in skin.cpp's unnamed namespace after skin_cylinder.inl). hands_turnbolt.inl sets the targets'
// heldTurnBolt fields each frame; the held gun's draws call PoseTurnBolt with the bones they're about to upload, in the view's space as t.launcherPose is.
//
// The bolt (Wep_Slide: colour bone 2, the depth pass's 2) at rest is unturned on the frame at kBoltRest (m98brows.h, the recording's own): drawn as
// launcherPose x BoltMove(lift, back) x rest, where the hand has it, whatever the game's own cycle after a shot has it at (it plays that cycle unseen:
// m98brows::kGameCycle). The round or case at its face (the rounds' draw's Wep_Physic1: its own draw's bone 1, the depth pass's 5) rides it back from
// where the game keeps it at rest (kPhysicAt), and is gone with nothing there (thrown out of the port, or no round fed).

void PoseTurnBolt(const skin::HandTargets& t, bool colour, bool depth, unsigned count, unsigned start, float* bones) {
    if (colour || depth) {
        float move[12], onFrame[12];
        turnbolt::BoltMove(m98brows::kBolt, t.heldBoltLift, t.heldTurnBack, move);
        const float rest[12] = {1, 0, 0, m98brows::kBoltRest[0], 0, 1, 0, m98brows::kBoltRest[1], 0, 0, 1, m98brows::kBoltRest[2]};
        Compose(move, rest, onFrame);
        Compose(t.launcherPose, onFrame, bones + m98brows::kBoltBone * 12);
    }
    const bool roundsDraw = count == m98brows::kRoundsCount && start == m98brows::kRoundsStart;
    if (!depth && !roundsDraw)
        return;
    float* physic = bones + (depth ? m98brows::kDepthPhysic : m98brows::kRoundsPhysic) * 12;
    if (!t.heldBoltRound) {
        std::memset(physic, 0, 48);  // all on one point
        return;
    }
    const float back[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, -t.heldTurnBack};
    float onFrame[12];
    Compose(back, m98brows::kPhysicAt, onFrame);
    Compose(t.launcherPose, onFrame, physic);
}
