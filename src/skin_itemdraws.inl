// Part of skin.cpp: the knife's, grenade's and gadgets' draws kept for the body and the hand (#55, #97)
// Included there where it stood, inside its unnamed namespace, with its includes and its state; not compiled alone. The fork's own code, kept out
// of the original's file so upstream merges meet one line instead of it.

// weapon.txt "itemgrip <indices>" (#97): how the game's own hands hold an item, the measure itemrows.h's HandPart rows are written from. The gloves' draw
// and the item's, in one view (g_viewUploads: their palettes share that view's arms' space): for each hand, the item's bone nearest its palm and that
// bone in the palm bone's space (palm^-1 bone), which the mod's own glove carries it by. A line a second for each hand. Nothing drawn differently.
void NoteItemGrip(ID3D11DeviceContext* ctx, UINT count, UINT start) {
    constexpr int kMostItemBones = 8;
    constexpr size_t kPalmBone[2] = {1, 32};  // the gloves' hand bones, left and right (RigLeftHand)
    struct Seen {
        uint32_t view = 0;
        bool have = false;
        float bones[kMostItemBones][12] = {};
    };
    static std::mutex s_mutex;
    static Seen s_palms, s_item;
    static ULONGLONG s_saidAt = 0;
    const bool gloves = kArmDraws[0].key == DrawKey{count, start, 0};
    const bool item = count == g_itemGripCount.load(std::memory_order_relaxed) && start == g_itemGripStart.load(std::memory_order_relaxed);
    const Upload& u = t_upload;
    if ((!gloves && !item) || !u.resource || u.bytes.size() != kGloveUploadSize || !PlayersOwn(u.bytes) || BoundSlot(ctx, u.resource) < 0)
        return;
    const auto* bones = reinterpret_cast<const float*>(u.bytes.data());
    const uint32_t view = g_viewUploads.load(std::memory_order_relaxed);
    std::lock_guard lock(s_mutex);
    Seen& seen = gloves ? s_palms : s_item;
    seen.view = view, seen.have = true;
    for (int k = 0; k < (gloves ? 2 : kMostItemBones); ++k)
        std::memcpy(seen.bones[k], bones + (gloves ? kPalmBone[k] : static_cast<size_t>(k)) * 12, sizeof(seen.bones[k]));
    const ULONGLONG now = GetTickCount64();
    if (!s_palms.have || !s_item.have || s_palms.view != s_item.view || now - s_saidAt < 1000)
        return;
    s_saidAt = now;
    for (int side = 0; side < 2; ++side) {
        float inverse[12], palm[3], best[12] = {};
        if (!Invert(s_palms.bones[side], inverse))
            continue;
        TransformPoint(s_palms.bones[side], side ? kRightPalm : kLeftPalm, palm);
        int nearest = -1;
        float nearestAt = 1e9f;
        for (int k = 0; k < kMostItemBones; ++k) {
            const float* b = s_item.bones[k];
            const float d = Length3(b[3] - palm[0], b[7] - palm[1], b[11] - palm[2]);
            if (!hostrules::Finite(b, 12) || hostrules::AllZero(b) || d >= nearestAt)
                continue;
            nearest = k, nearestAt = d;
            Compose(inverse, b, best);
        }
        if (nearest >= 0)
            Log("Item grip: draw %u in the game's %s hand: bone %d, %.3f m from its palm; on the palm bone {%.4ff, %.4ff, %.4ff, %.4ff, %.4ff, %.4ff, %.4ff, "
                "%.4ff, %.4ff, %.4ff, %.4ff, %.4ff}", g_itemGripCount.load(std::memory_order_relaxed), side ? "right" : "left", nearest, nearestAt, best[0],
                best[1], best[2], best[3], best[4], best[5], best[6], best[7], best[8], best[9], best[10], best[11]);
    }
}

// The knife and the M67 in the game's hands (#55, itemrows.h): its draw drawn by the mod instead, with the game's own palette as uploaded for it (so it
// looks the same), and noted for gunhost on the way, its frame its row's bone: kept as the held primary's draws are for the sling, hosted on the chest
// once another weapon is out (HostLying). Only while hands.cpp keeps that item (SetHang's keepKind), with hosting on, for the player's own palette
// bound for this draw and the first-person stencil (MarkSlingAfter's test). True: drawn here (the game's draw not made again).
bool KeepItemDraw(int which, ID3D11DeviceContext* ctx, UINT count, UINT start, INT base) {
    const Upload& u = t_upload;
    // Its second draw of the same indices from their end (the M67's 7065 from 7065, stride 16: the bench's drawscan, 2026-12-16), the player's own, while
    // it's held in a VR hand: left out too (it showed the grenade where the game holds it, beside the one in the hand).
    if (const uint32_t held = g_itemInHand.load(std::memory_order_relaxed); held && count == held && start == count &&
        g_lyingHostOn.load(std::memory_order_relaxed) && u.resource && u.bytes.size() == kGloveUploadSize && PlayersOwn(u.bytes) &&
        BoundSlot(ctx, u.resource) >= 0 && gunhost::Ready(held, GetTickCount64()))
        return true;
    const itemrows::Row* row = itemrows::ByDraw(count, start);
    if (!row)
        return false;
    if (!u.resource || u.bytes.size() != kGloveUploadSize || !PlayersOwn(u.bytes) || BoundSlot(ctx, u.resource) < 0)
        return false;
    // Held in a VR hand by the mod (hands.cpp's knife or M67 in hand): the game's own draw left out once its draws are kept, in every pass of the player's own
    // (the M67 also comes in a pass without the first-person stencil: left in, it showed where the game holds it), the kept one hosted at the hand
    // (HostLying), never stamped as drawn in hand.
    // (An item of several draws, the ammo box: each left out once it is kept itself. On the first one's word the others were left out before they were
    // ever kept, and the box in the hand was a third of itself: the bench, 2026-12-18.)
    if (row->count == g_itemInHand.load(std::memory_order_relaxed) && g_lyingHostOn.load(std::memory_order_relaxed) &&
        (row->moreCount == 0 ? gunhost::Ready(row->count, GetTickCount64()) : gunhost::ReadyDraw(row->count, count, start, GetTickCount64())))
        return true;
    ID3D11DepthStencilState* state = nullptr;
    UINT stencil = 0;
    ctx->OMGetDepthStencilState(&state, &stencil);
    if (state)
        state->Release();
    if (stencil != kFirstPersonStencil)
        return false;
    // The game draws it in hand now: stamped whether or not it's kept, so its hang isn't hosted this frame or the next (never two at a switch, while the
    // slots line still says another slot: the review of e9c2900).
    g_itemDrawnKind.store(row->count, std::memory_order_relaxed);
    g_itemDrawnFrame.store(g_frameSerial.load(std::memory_order_relaxed), std::memory_order_relaxed);
    if (!HangKeeps(row->count) || !g_lyingHostOn.load(std::memory_order_relaxed) || row->frameBone < 0 ||
        row->frameBone >= static_cast<int>(kPaletteBones))
        return false;
    float pose[12];
    std::memcpy(pose, u.bytes.data() + static_cast<size_t>(row->frameBone) * 12 * sizeof(float), sizeof(pose));
    if (!hostrules::Finite(pose, 12))
        return false;
    HostNoting noting(true);
    if (!DrawWithPalette(which, ctx, count, start, base, u.resource, u.bytes.data(), kGloveUploadSize))
        return false;  // (nothing drawn: the game's own draw goes on; the noting cancelled)
    noting.End(which, ctx, row->count, count, start, base, pose, u.resource);
    return true;
}
