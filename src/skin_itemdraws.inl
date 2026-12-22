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

// The kit sweep's keep (kitsweep.h): the game's draw of the item being kept drawn writing nothing (no colour target, no depth, no stencil) while its
// draws are noted, so it is kept as any other and never seen where the game holds it. The states made once a device; the game's put back after.
class SweepMute {
public:
    explicit SweepMute(ID3D11DeviceContext* ctx) : ctx_(ctx) {
        if (!ctx_)
            return;
        ID3D11Device* device = nullptr;
        ctx_->GetDevice(&device);
        static std::mutex s_mutex;
        static ID3D11Device* s_device = nullptr;
        static ID3D11BlendState* s_blend = nullptr;
        static ID3D11DepthStencilState* s_depth = nullptr;
        ID3D11BlendState* blend = nullptr;
        ID3D11DepthStencilState* depth = nullptr;
        {
            std::lock_guard lock(s_mutex);
            if (device && device != s_device) {
                if (s_blend)
                    s_blend->Release();
                if (s_depth)
                    s_depth->Release();
                s_blend = nullptr, s_depth = nullptr;
                D3D11_BLEND_DESC b{};
                b.RenderTarget[0].RenderTargetWriteMask = 0;  // (IndependentBlendEnable off: every target as the first, none written)
                D3D11_DEPTH_STENCIL_DESC d{};
                d.DepthEnable = FALSE, d.StencilEnable = FALSE, d.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO, d.DepthFunc = D3D11_COMPARISON_ALWAYS;
                if (SUCCEEDED(device->CreateBlendState(&b, &s_blend)) && SUCCEEDED(device->CreateDepthStencilState(&d, &s_depth)))
                    s_device = device;
            }
            blend = s_device == device ? s_blend : nullptr;
            depth = s_device == device ? s_depth : nullptr;
        }
        if (device)
            device->Release();
        if (!blend || !depth) {
            ctx_ = nullptr;
            return;
        }
        ctx_->OMGetBlendState(&blend_, factor_, &mask_);
        ctx_->OMGetDepthStencilState(&depth_, &ref_);
        ctx_->OMSetBlendState(blend, factor_, mask_);
        ctx_->OMSetDepthStencilState(depth, ref_);
    }
    bool muted() const { return ctx_ != nullptr; }
    void Restore() {
        if (!ctx_)
            return;
        ctx_->OMSetBlendState(blend_, factor_, mask_);
        ctx_->OMSetDepthStencilState(depth_, ref_);
        if (blend_)
            blend_->Release();
        if (depth_)
            depth_->Release();
        blend_ = nullptr, depth_ = nullptr, ctx_ = nullptr;
    }
    ~SweepMute() { Restore(); }

private:
    ID3D11DeviceContext* ctx_;
    ID3D11BlendState* blend_ = nullptr;
    ID3D11DepthStencilState* depth_ = nullptr;
    FLOAT factor_[4] = {};
    UINT mask_ = 0, ref_ = 0;
};

// The item the game draws in the player's first person now (its row's count) and in which frame, whether or not it's left out (ItemDrawnNow).
std::atomic<uint32_t> g_itemSeenKind{0}, g_itemSeenFrame{0};
std::atomic<ULONGLONG> g_itemsHostedAt{0};  // SetItemsHosted's last "on"
bool ItemsHosted() {
    return GetTickCount64() - g_itemsHostedAt.load(std::memory_order_relaxed) < 300 && g_lyingHostOn.load(std::memory_order_relaxed);
}
uint32_t ItemSeenNow() {
    const uint32_t kind = g_itemSeenKind.load(std::memory_order_relaxed);
    return kind && g_frameSerial.load(std::memory_order_relaxed) - g_itemSeenFrame.load(std::memory_order_relaxed) <= 2 ? kind : 0;
}
// The item the mod draws itself instead of the game: in a VR hand, or up while the game's own is left out (a switch); 0 none.
uint32_t ItemTheMods() {
    if (!g_lyingHostOn.load(std::memory_order_relaxed))
        return 0;
    if (const uint32_t held = g_itemInHand.load(std::memory_order_relaxed))
        return held;
    const uint32_t seen = ItemSeenNow();
    return seen && ItemsHosted() && itemrows::Holdable(seen) && gunhost::Ready(seen, GetTickCount64()) ? seen : 0;
}
char FpBatchKind(const DrawKey& key);  // skin.cpp: the arms, a gun, its parts or its sight; 0 none of them
// The draws that come with an item's own (itemrows::LeftOut), each said once. The item drawn in the last two frames, never a gun's or the arms' own draws.
bool LeaveItemPart(ID3D11DeviceContext* ctx, UINT count, UINT start, INT base) {
    const uint32_t swept = SweepHidden(), mods = ItemTheMods();
    const bool sweptItem = swept && ItemSeenNow() == swept;
    if (!sweptItem && !(mods && ItemSeenNow() == mods && gunhost::Ready(mods, GetTickCount64())))
        return false;
    const DrawKey key{count, start, base};
    if (!itemrows::LeftOut(true, FpBatchKind(key) != 0, skin::GunDrawnFramesAgo()))
        return false;
    ID3D11DepthStencilState* state = nullptr;
    UINT stencil = 0;
    ctx->OMGetDepthStencilState(&state, &stencil);
    if (state)
        state->Release();
    if (stencil != kFirstPersonStencil)
        return false;
    static std::mutex s_mutex;
    static std::unordered_set<uint64_t> s_said;
    std::lock_guard lock(s_mutex);
    if (s_said.size() < 64 && s_said.insert((static_cast<uint64_t>(count) << 32) | start).second)
        Log("Item: the game's draw %u from %u that comes with the item %u left out (its depth pass or a trimming: #118)", count, start, sweptItem ? swept : mods);
    return true;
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
    if (!row && !g_itemInHand.load(std::memory_order_relaxed) && !SweepHidden() && !ItemSeenNow())
        return false;
    if (!u.resource || u.bytes.size() != kGloveUploadSize || !PlayersOwn(u.bytes) || BoundSlot(ctx, u.resource) < 0)
        return false;
    if (!row)
        return LeaveItemPart(ctx, count, start, base);
    // Held in a VR hand by the mod (hands.cpp's knife or M67 in hand): the game's own draw left out once its draws are kept, in every pass of the player's own
    // (the M67 also comes in a pass without the first-person stencil: left in, it showed where the game holds it), the kept one hosted at the hand
    // (HostLying), never stamped as drawn in hand.
    // (An item of several draws, the ammo box: each left out once it is kept itself. On the first one's word the others were left out before they were
    // ever kept, and the box in the hand was a third of itself: the bench, 2026-12-18.)
    if (row->count == g_itemInHand.load(std::memory_order_relaxed)) {
        g_itemSeenKind.store(row->count, std::memory_order_relaxed);
        g_itemSeenFrame.store(g_frameSerial.load(std::memory_order_relaxed), std::memory_order_relaxed);
    }
    if (row->count == g_itemInHand.load(std::memory_order_relaxed) && g_lyingHostOn.load(std::memory_order_relaxed) &&
        (row->moreCount == 0 ? gunhost::Ready(row->count, GetTickCount64()) : gunhost::ReadyDraw(row->count, count, start, GetTickCount64())))
        return true;
    ID3D11DepthStencilState* state = nullptr;
    UINT stencil = 0;
    ctx->OMGetDepthStencilState(&state, &stencil);
    if (state)
        state->Release();
    if (stencil == kFirstPersonStencil) {
        g_itemSeenKind.store(row->count, std::memory_order_relaxed);
        g_itemSeenFrame.store(g_frameSerial.load(std::memory_order_relaxed), std::memory_order_relaxed);
        // (Up but in no VR hand yet, or no longer: never at the view where the game holds it, once it's kept. #118)
        const bool hosted = ItemsHosted(), holdable = itemrows::Holdable(row->count);
        const bool ready = row->moreCount == 0 ? gunhost::Ready(row->count, GetTickCount64())
                                               : gunhost::ReadyDraw(row->count, count, start, GetTickCount64());
        if (SweepHidden() != row->count && hosted && holdable && ready)
            return true;
        // (#135: why the game's own draw of a kept item is seen in first person, its switch animation included; once a second at most)
        static std::atomic<ULONGLONG> s_whyAt{0};
        const ULONGLONG now = GetTickCount64();
        if (now - s_whyAt.load(std::memory_order_relaxed) >= 1000) {
            s_whyAt.store(now, std::memory_order_relaxed);
            Log("Item: the game's own draw of %s (%u) seen in first person: hosting %s (the hands' word %s, the host %s), holdable %s, kept and ready %s, "
                "in a VR hand %u",
                row->what, row->count, hosted ? "on" : "off",
                GetTickCount64() - g_itemsHostedAt.load(std::memory_order_relaxed) < 300 ? "on" : "off",
                g_lyingHostOn.load(std::memory_order_relaxed) ? "on" : "off", holdable ? "yes" : "no", ready ? "yes" : "no",
                g_itemInHand.load(std::memory_order_relaxed));
        }
    }
    // (The kit sweep's item: none of its draws of the player's own seen while it's kept, any pass; the keep below drawn muted.)
    const bool hidden = SweepHidden() == row->count;
    if (stencil != kFirstPersonStencil)
        return hidden;
    // The game draws it in hand now: stamped whether or not it's kept, so its hang isn't hosted this frame or the next (never two at a switch, while the
    // slots line still says another slot: the review of e9c2900).
    g_itemDrawnKind.store(row->count, std::memory_order_relaxed);
    g_itemDrawnFrame.store(g_frameSerial.load(std::memory_order_relaxed), std::memory_order_relaxed);
    if (!HangKeeps(row->count) || !g_lyingHostOn.load(std::memory_order_relaxed) || row->frameBone < 0 ||
        row->frameBone >= static_cast<int>(kPaletteBones))
        return hidden;
    float pose[12];
    std::memcpy(pose, u.bytes.data() + static_cast<size_t>(row->frameBone) * 12 * sizeof(float), sizeof(pose));
    if (!hostrules::Finite(pose, 12))
        return hidden;
    HostNoting noting(true);
    SweepMute mute(hidden ? ctx : nullptr);
    if (hidden && !mute.muted())
        return true;  // (no muting states: left out, not kept this frame)
    if (!DrawWithPalette(which, ctx, count, start, base, u.resource, u.bytes.data(), kGloveUploadSize))
        return hidden;  // (nothing drawn: the game's own draw goes on, unless it's the sweep's; the noting cancelled)
    mute.Restore();  // (the game's own states back before they're kept with it)
    noting.End(which, ctx, row->count, count, start, base, pose, u.resource);
    return true;
}
