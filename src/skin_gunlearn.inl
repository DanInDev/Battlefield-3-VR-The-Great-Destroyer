// Part of skin.cpp: guns never seen learned from their draws, and weapon.txt "owntrace" (#36, #29)
// Included there where it stood, inside its unnamed namespace, with its includes and its state; not compiled alone. The fork's own code, kept out
// of the original's file so upstream merges meet one line instead of it.

// weapon.txt "owntrace N" (issue #29, read only): once a second for each kind of the arms' (A), held guns' (G) and the rifle's (W) draws, what
// PlayersOwn and BoundSlot see there: this thread's last 4096-byte upload (how much of it is kept, bone 0, own or not, bound or not) and each
// constant buffer bound to the vertex shader (its size, and a gloves-sized one's bone 0 as last uploaded on this thread).
void OwnTrace(ID3D11DeviceContext* ctx, UINT count, UINT start, INT base) {
    const ULONGLONG now = GetTickCount64();
    const ULONGLONG until = g_ownTraceUntil.load(std::memory_order_relaxed);
    if (!until)
        return;
    if (now > until) {
        if (g_ownTraceUntil.exchange(0) == until)
            Log("Own trace: done");
        return;
    }
    const char kind = FpBatchKind(DrawKey{count, start, base});
    if (kind != 'A' && kind != 'G' && kind != 'W')
        return;
    {
        static std::mutex s_mutex;
        static std::unordered_map<uint64_t, ULONGLONG> s_last;
        std::lock_guard lock(s_mutex);
        ULONGLONG& last = s_last[(static_cast<uint64_t>(count) << 32) ^ start];
        if (now - last < 1000)
            return;
        last = now;
    }
    char upload[200];
    const Upload& u = t_upload;
    if (!u.resource || u.bytes.size() < 48) {
        std::snprintf(upload, sizeof(upload), "none kept on this thread");
    } else {
        const auto* b = reinterpret_cast<const float*>(u.bytes.data());
        const int slot = BoundSlot(ctx, u.resource);
        char where[24];
        std::snprintf(where, sizeof(where), slot >= 0 ? "bound in slot %d" : "not bound", slot);
        std::snprintf(upload, sizeof(upload), "%zu bytes kept, %u uploads ago, bone 0 (%.2f %.2f %.2f): own %s, %s", u.bytes.size(),
                      t_uploadSerial - u.serial, b[3], b[7], b[11], PlayersOwn(u.bytes) ? "yes" : "NO", where);
    }
    char buffers[700] = {};
    size_t used = 0;
    ID3D11Buffer* bound[D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT] = {};
    ctx->VSGetConstantBuffers(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT, bound);
    for (UINT i = 0; i < D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT; ++i) {
        if (!bound[i])
            continue;
        D3D11_BUFFER_DESC desc{};
        bound[i]->GetDesc(&desc);
        int n = std::snprintf(buffers + used, sizeof(buffers) - used, "%sslot %u %u B", used ? ", " : "", i, desc.ByteWidth);
        if (n > 0 && used + n < sizeof(buffers))
            used += static_cast<size_t>(n);
        for (const PaletteSeen& p : t_palettes)
            if (p.resource && p.resource == bound[i]) {
                n = std::snprintf(buffers + used, sizeof(buffers) - used, " (bone 0 (%.2f %.2f %.2f), %u uploads ago)", p.bone0[0], p.bone0[1], p.bone0[2],
                                  t_uploadSerial - p.serial);
                if (n > 0 && used + n < sizeof(buffers))
                    used += static_cast<size_t>(n);
            }
        bound[i]->Release();
    }
    Log("Own trace: %u/%u/%d (%c): the last 4096-byte upload: %s; bound to the vertex shader: %s", count, start, base, kind, upload, used ? buffers : "nothing");
}

// Guns never seen (gunlearn.h, issue #36; off unless weapon.txt "learnguns"): what the learner is handed, as its header asks: a first-person draw (stencil
// 32) with the player's own palette, the whole upload, bound for this very draw; no arm draw, no part of the M416 and none of its passes; and while no
// gun the mod knows was drawn in the last 2 frames (with "learnguns test", the known gun is the one to learn, so not then). On the drawing thread, no
// lock of this file's held (the learner's mutex comes after g_handsMutex, never before).
// (A gun the mod knows is told by its draws' keys here, as fpbatchlog tags them (FpBatchKind 'G', 'W'), not by the hands' own frames: without hands
// active, the bench, g_heldFrame is never set, and the learner took the M249 for a gun never seen, 2026-12-02.)
std::atomic<uint32_t> g_learnKnownFrame{0};
std::atomic<bool> g_learnKnownSeen{false};
// The test gun's depth pass ("learnguns test <count>"): its row's, by count and start.
bool LearnTestDepth(const DrawKey& key, uint32_t test) {
    for (const HeldKind& held : kHeldKinds)
        if (held.bodyIndices == test && held.depthIndices && key.indexCount == held.depthIndices &&
            key.startIndex == (held.depthStart ? held.depthStart : held.depthIndices))
            return true;
    return false;
}
// A held sight's body or depth pass (kHeldSights: fpbatchlog tags none of them): never a gun to learn. The G36C's EoTech (9384/0, a row of its own)
// reached the learner and went into heldguns.txt as refused for good (the bench, 2026-12-02; the review of #36).
bool HeldSightDraw(const DrawKey& key) {
    for (const HeldSight& s : kHeldSights)
        if (SameDraw(key, s.body) || SameDraw(key, s.depth))
            return true;
    return false;
}
void LearnDraw(ID3D11DeviceContext* ctx, const DrawKey& key) {
    if (HeldSightDraw(key))
        return;
    const uint32_t frame = g_frameSerial.load(std::memory_order_relaxed);
    char kind = FpBatchKind(key);
    if (kind == 'B' && !barestate::SceneOnly(key.indexCount, key.startIndex, key.baseVertex,
                                                     GetTickCount64() - g_bareSeenAt.load(std::memory_order_relaxed) < 250))
        kind = 0;  // (the M9's depth pass, the train pistol's depth copy: barestate.h SceneOnly)
    const bool known = kind == 'G' || kind == 'W';
    if (known) {
        g_learnKnownFrame.store(frame, std::memory_order_relaxed);
        g_learnKnownSeen.store(true, std::memory_order_relaxed);
    }
    // (gunlearn::Handed: never a tagged draw; nothing while a known gun was drawn lately; the test's known gun let through.)
    const uint32_t test = gunlearn::TestBody();
    const bool testGun = test && known && (key.indexCount == test || (kind == 'G' && LearnTestDepth(key, test)));
    // Why the depth-only draws (the depth pass's hunt wants them) were kept from the learner, said every 30 s (#36: the G36C's depth pass never found
    // on the bench, 2026-12-14).
    static std::atomic<uint32_t> s_depthSeen, s_depthTagged, s_depthKnown, s_depthStencil, s_depthPalette, s_depthHanded;
    static std::atomic<ULONGLONG> s_depthSaid{0};
    const bool depthOnly = !gunlearn::ColourDraw(ctx);
    if (depthOnly) {
        s_depthSeen.fetch_add(1, std::memory_order_relaxed);
        const ULONGLONG now = GetTickCount64();
        ULONGLONG said = s_depthSaid.load(std::memory_order_relaxed);
        if (now - said >= 30000 && s_depthSaid.compare_exchange_strong(said, now))
            Log("Held gun: the learner's feed, depth-only draws in 30 s: %u, kept out as tagged %u, while a known gun was drawn %u, not first-person %u, "
                "not the player's palette %u; handed over %u", s_depthSeen.exchange(0), s_depthTagged.exchange(0), s_depthKnown.exchange(0),
                s_depthStencil.exchange(0), s_depthPalette.exchange(0), s_depthHanded.exchange(0));
    }
    if (!gunlearn::Handed(kind, test, testGun, g_learnKnownSeen.load(std::memory_order_relaxed), g_learnKnownFrame.load(std::memory_order_relaxed), frame)) {
        if (depthOnly)
            (kind ? s_depthTagged : s_depthKnown).fetch_add(1, std::memory_order_relaxed);
        return;
    }
    ID3D11DepthStencilState* state = nullptr;
    UINT ref = 0;
    ctx->OMGetDepthStencilState(&state, &ref);
    if (state)
        state->Release();
    if (!(ref & kFirstPersonStencil)) {
        if (depthOnly)
            s_depthStencil.fetch_add(1, std::memory_order_relaxed);
        return;
    }
    if (!t_upload.resource || t_upload.bytes.size() != kGloveUploadSize || !PlayersOwn(t_upload.bytes) || BoundSlot(ctx, t_upload.resource) < 0) {
        if (depthOnly)
            s_depthPalette.fetch_add(1, std::memory_order_relaxed);
        return;
    }
    if (depthOnly)
        s_depthHanded.fetch_add(1, std::memory_order_relaxed);
    // (A pistol's length is a sidearm's, not too short, #36: the game's slot as the client Lua says it, else the mod's; HandSlot alone said 0 with the
    // M9 in hand on the bench, 2026-12-14.)
    gunlearn::SetSidearm(ammo::GameSlot() == 1 || (ammo::GameSlot() < 0 && ammo::HandSlot() == 1));
    gunlearn::NoteDraw(ctx, key.indexCount, key.startIndex, key.baseVertex, reinterpret_cast<const float*>(t_upload.bytes.data()), kGloveUploadSize / 48, frame,
                       g_viewUploads.load(std::memory_order_relaxed));
}
