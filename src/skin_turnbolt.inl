// A turn bolt by hand drawn (turnbolt.h, turnboltrows.h: the M98B, the M40A5, the SV-98; included in skin.cpp's unnamed namespace after skin_cylinder.inl). hands_turnbolt.inl sets the targets'
// heldTurnBolt fields each frame; the held gun's draws call PoseTurnBolt with the bones they're about to upload, in the view's space as t.launcherPose is.
//
// The bolt (Wep_Slide: its row's boltBone in both passes) at rest is unturned on the frame at its row's boltRest (the recording's own): drawn as
// launcherPose x BoltMove(lift, back) x rest, where the hand has it, whatever the game's own cycle after a shot has it at (it plays that cycle unseen:
// its row's gameCycle). The round or case at its face (the rounds' draw's Wep_Physic1: its own draw's bone 1, the depth pass's 5) rides it back from
// where the game keeps it at rest (physicAt), and is gone with nothing there (thrown out of the port, or no round fed).

void PoseTurnBolt(const turnboltrows::Row& row, const skin::HandTargets& t, bool colour, bool depth, unsigned count, unsigned start, float* bones) {
    if (colour || depth) {
        float move[12], onFrame[12];
        turnbolt::BoltMove(row.gun, t.heldBoltLift, t.heldTurnBack, move);
        const float rest[12] = {1, 0, 0, row.boltRest[0], 0, 1, 0, row.boltRest[1], 0, 0, 1, row.boltRest[2]};
        Compose(move, rest, onFrame);
        Compose(t.launcherPose, onFrame, bones + row.boltBone * 12);
    }
    if (row.depthPhysic < 0)
        return;  // (no round drawn at its face: the L96, the JNG-90)
    const bool roundsDraw = count == row.roundsCount && start == row.roundsStart;
    if (!depth && !roundsDraw)
        return;
    float* physic = bones + (depth ? row.depthPhysic : row.roundsPhysic) * 12;
    if (!t.heldBoltRound) {
        std::memset(physic, 0, 48);  // all on one point
        return;
    }
    const float back[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, -t.heldTurnBack};
    float onFrame[12];
    Compose(back, row.physicAt, onFrame);
    Compose(t.launcherPose, onFrame, physic);
}
