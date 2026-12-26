// skin.cpp's side of the toy dinosaur in the player's hands (weapon.txt "loosegrab": toygrab.h, toygrabrun.h): included once, right after DrawCharge. The game's own
// draws of it told, its near colour draw kept as the game sent it; drawn at the hand or where it lies right after the arms, each eye and pass once, the game's
// own left out meanwhile. With the word off: one relaxed read for a draw of its count of indices.

void BuffersOf(ID3D11DeviceContext* ctx, UINT& ib, UINT& vb);
constexpr uint32_t kToyKind = 0x544F0000u;  // (a gun's kind is its body's index count, never this)
grenadedraw::FirstWins g_toyWins;           // under g_m67Mutex
std::atomic<uint32_t> g_toyArmsPass{0};     // the kind of pass the arms' colour is drawn in: the only one its draw is kept from (never a mirror's or a shadow's)

// A draw as the game sends it. True: left out, the mod has the toy.
bool ToyLeftOut(int which, ID3D11DeviceContext* ctx, UINT count, UINT start, INT base, bool instanced) {
    if (!toygrab::MayBe(count, start) || !toygrabrun::On())
        return false;
    UINT ib = 0, vb = 0;
    BuffersOf(ctx, ib, vb);
    const toygrab::Draw* d = toygrab::Which(count, start, ib, vb);
    if (!d)
        return false;
    const Upload& u = t_upload;
    const bool own = !instanced && u.resource && u.bytes.size() >= 48 && BoundSlot(ctx, u.resource) >= 0;
    const float* rows = own ? reinterpret_cast<const float*>(u.bytes.data()) : nullptr;
    if (!rows || !toygrab::Placed(rows)) {
        toygrabrun::Note(nullptr, instanced ? "it comes by DrawIndexedInstanced" : !rows ? "its constants aren't the last sent" : "its constants don't begin with a place in the room");
        return false;
    }
    toygrabrun::Note(rows, "");
    if (d->colour && d->lod == 0 && u.bytes.size() == kGloveUploadSize && gunhost::PassNow(ctx) == g_toyArmsPass.load(std::memory_order_relaxed)) {
        gunhost::KeepAsDrawn(ctx, HostFns(which), kToyKind, count, start, base, u.resource, u.bytes.data(), static_cast<UINT>(u.bytes.size()), GetTickCount64());
        gunhost::Pin(kToyKind);
        if (gunhost::KeptAsDrawn(kToyKind))
            toygrabrun::Kept(u.bytes.data());
    }
    return toygrabrun::LeftOut(g_frameSerial.load(std::memory_order_relaxed));
}

void DrawToy(int which, ID3D11DeviceContext* ctx) {
    if (!toygrabrun::On() || scopeview::Drawing() || !g_handsActive.load(std::memory_order_relaxed))
        return;
    hostrules::Pass pass;
    if (const uint32_t hash = gunhost::PassNow(ctx, &pass); hash && pass.colour)
        g_toyArmsPass.store(hash, std::memory_order_relaxed);
    toygrabrun::Drawn d;
    if (!toygrabrun::DrawNow(d))
        return;
    skin::HandTargets t;
    {
        std::lock_guard lock(g_handsMutex);
        if (!g_handsOn)
            return;
        t = g_hands;
    }
    int eye = -1;
    if (!ToArms(t, ctx, &eye))
        return;
    float at[12], palm[12], bones[toygrab::kMatrices * 12];
    bool inHand = d.hand >= 0;
    if (d.hand == 1 && t.rightGlove == skin::kRightOwn)
        grenadedraw::HandBone(t.rightGlovePose, 32, t.rightFingers[32 - handpose::kRightFirst], palm);
    else if (d.hand == 0 && t.left)
        grenadedraw::HandBone(t.leftPose, 1, t.leftFingers[1], palm);
    else if (inHand = false; !t.haveDrawnFromWorld || !t.seenHaveOrigin)
        return;  // (lying; or in a hand that isn't drawn, not seen for a moment: there it stays where that was last, never the game's own back on the papers)
    if (inHand)
        grenadedraw::BodyInHand(palm, d.hold, at);
    else
        hostrules::FrameInDraw(t.drawnFromWorld, d.bone, d.origin, t.seenOrigin, at);
    gunhost::Fns fns = HostFns(which);
    M67Key key;
    if (!toygrab::Moved(d.block, at, bones) || !M67KeyNow(ctx, fns, eye, key))
        return;
    {
        std::lock_guard lock(g_m67Mutex);
        if (g_toyWins.Claimed(key.frame, key.eye, key.pass, key.view))
            return;
    }
    fns.stencilRef = looselook::StencilFor(!inHand);
    fns.depthOfColour = true;  // (its own depth draw is the shadows': the hand's depth passes have it by its colour draw)
    const gunhost::HostOut out = gunhost::HostBones(ctx, fns, kToyKind, bones, toygrab::kMatrices, inHand, GetTickCount64(), eye, key.frame);
    toygrabrun::Drew(key.frame, pass.colour, out.draws, out.why);
    if (out.draws > 0) {
        std::lock_guard lock(g_m67Mutex);
        g_toyWins.Claim(key.frame, key.eye, key.pass, key.view);
    }
}
