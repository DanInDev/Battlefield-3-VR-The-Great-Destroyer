// hands.cpp's side of the toy dinosaur in a hand (weapon.txt "loosegrab": toygrab.h, toygrabrun.h): included once, inside hands.cpp's own unnamed namespace, right
// before FreeHands. With the word off one relaxed read.

// The hands as the grenades had them (gi), after what the grenades (go), the charges and a ladder took of them.
void ToyHands(const grenades::HandsIn& gi, const grenades::HandsOut& go, grasp::Frame& f) {
    if (!toygrabrun::On())
        return;
    toygrabrun::HandsIn in;
    in.dt = gi.dt, in.scene = gi.frozen, in.world = gi.world;
    std::memcpy(in.roomToArms, gi.roomToArms, sizeof(in.roomToArms));
    std::memcpy(in.origin, gi.origin, sizeof(in.origin));
    for (int s = 0; s < 2; ++s) {
        const grenades::HandIn& g = gi.hand[s];
        toygrabrun::HandIn& h = in.hand[s];
        h.tracked = g.tracked && g.own && gi.awake && g_leftOffsetSet, h.read = g.read, h.down = f.hand[s].reachDown;
        h.empty = charge::HandEmpty(gi.awake, g_grasp, s,
                                    go.busy[s] || (f.hand[s].busy && !toygrabrun::Holding(s)) || f.hand[s].onSupport || g_supportingBy[s] || g_onLauncherBy[s] || g_useOwnsBy[s] || g_useSpentBy[s]);
        std::memcpy(h.grip, g.pose, sizeof(h.grip));
        pinhand::Glove(g.pose, g_leftOffset, s, h.glove);
        h.squeeze = g.squeeze;
    }
    bool busy[2] = {};
    toygrabrun::Hands(in, busy);
    for (int s = 0; s < 2; ++s)
        if (busy[s]) {
            f.hand[s].busy = true;
            g_freshBy[s] = false;
        }
}

// Its fingers on the left hand (onSkin: the left's own, as every fitted hand's).
template <typename OnSkin>
void ToyFingersLeft(skin::HandTargets& t, const OnSkin& onSkin) {
    float grip[handpose::kBones][12], share = 0.0f;
    if (!toygrabrun::On() || !toygrabrun::GripTable(0, grip, share))
        return;
    const float (*const table)[12] = onSkin(grip);
    for (int b = 0; b < handpose::kBones; ++b) {
        float pivot[3], blended[12];
        handpose::Pivot(b, pivot);
        BlendAbout(t.leftFingers[b], table[b], share, pivot, blended);
        std::memcpy(t.leftFingers[b], blended, sizeof(blended));
    }
}
