// A bipod by hand drawn (bipod.h, bipodrows.h; #78): included in skin.cpp's unnamed namespace before skin_partlog.inl. Together mode only: the campaign's
// bipods stay the game's. The game folds the legs and swings them down by itself (lying down and aiming), so each of the bones that swing is put where the
// hands have it instead: its folded place, turned about its hinge by the share hands_bipod.inl set (HandTargets::bipodOut).
//
// The places are relative to the draw's bone 0 as it stands folded. On the big guns bone 0 is a leg itself: where it stood on the gun is remembered from the
// draws that have it folded (told by the other bones' places on it), and used while the game has it swung.
struct BipodSeen {
    const bipodrows::Row* row = nullptr;
    uint32_t frame = 0;
    float base[12] = {};  // the draw's bone 0 on the gun, folded
};
BipodSeen g_bipodSeen;  // (under g_handsMutex)

// Has the game the row's bones folded now? (A row whose bone 0 stays put: always good to measure from.)
bool BipodFolded(const bipodrows::Row& row, const float* bones) {
    if (row.leg[0].bone != 0 || row.still)
        return true;
    float inverse[12];
    if (!Invert(bones, inverse))
        return false;
    for (int i = 1; i < row.legs; ++i) {
        float now[12];
        Compose(inverse, bones + row.leg[i].bone * 12, now);
        for (int k = 0; k < 12; ++k)
            if (!(std::fabs(now[k] - row.leg[i].fold[k]) < 0.06f))
                return false;
    }
    return true;
}

// bones: the draw's, already on the gun in the hand (or lying). gunPose: the gun's there. hand: a hand has it. Under g_handsMutex.
void PoseBipod(unsigned body, unsigned count, unsigned start, const float* gunPose, float out, bool hand, uint32_t frameNow, float* bones) {
    const bipodrows::Row* row = InTogether() && g_bipodByHand.load(std::memory_order_relaxed) ? bipodrows::For(body, count, start) : nullptr;
    if (!row)
        return;
    float base[12];
    std::memcpy(base, bones, sizeof(base));
    float inverse[12], onGun[12];
    if (BipodFolded(*row, bones)) {
        if (hand && start == 0 && Invert(gunPose, inverse)) {
            Compose(inverse, bones, onGun);
            if (grenadedraw::Finite(onGun, 12)) {
                g_bipodSeen.row = row;
                g_bipodSeen.frame = frameNow ? frameNow : 1;
                std::memcpy(g_bipodSeen.base, onGun, sizeof(onGun));
            }
        }
    } else {
        if (!hand || g_bipodSeen.row != row)
            return;  // (never seen folded: as the game has it)
        Compose(gunPose, g_bipodSeen.base, base);
        if (start == 0)
            g_bipodSeen.frame = frameNow ? frameNow : 1;
    }
    for (int i = 0; i < row->legs; ++i) {
        const bipodrows::Leg& leg = row->leg[i];
        float turn[12], onBase[12];
        bipodrows::Turn(leg, out, turn);
        Compose(turn, leg.fold, onBase);
        Compose(base, onBase, bones + leg.bone * 12);
    }
}
