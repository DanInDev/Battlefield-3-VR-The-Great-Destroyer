// The brass of a turn bolt worked by hand, drawn (boltbrass.h): a part of skin.cpp, which includes it beside its other loose rounds' drawing.

// One of it with this draw of the gun's: at (three rows: its base's middle, its nose along z, as drawn).
void DrawBrass(int brass, const float* at, int which, ID3D11DeviceContext* ctx, UINT count, UINT start, INT base, ID3D11Resource* original) {
    const boltbrass::Part* part = boltbrass::PartOf(brass, count, start);
    if (!part)
        return;
    const float toBase[12] = {1, 0, 0, -part->base[0], 0, 1, 0, -part->base[1], 0, 0, 1, -part->base[2]};
    thread_local std::vector<uint8_t> t_brass;
    t_brass.assign(kGloveUploadSize, 0);  // every other bone on one point
    Compose(at, toBase, reinterpret_cast<float*>(t_brass.data()) + part->bone * 12);
    t_noHole = true;
    for (const boltbrass::Run& run : part->run)
        if (run.count)
            DrawWithPalette(which, ctx, run.count, start + run.first, base, original, t_brass.data(), kGloveUploadSize);
    t_noHole = false;
}

// After a draw of the M40A5's: what's on its bolt's face (onBolt, gun: its frame as drawn, back: how far the bolt is), and what its bolt threw out, lying or
// flying. Nothing for any other draw.
void DrawBoltBrass(int onBolt, const float* gun, float back, const WorldPlacing& placing, int which, ID3D11DeviceContext* ctx, UINT count, UINT start, INT base,
                   ID3D11Resource* original) {
    if (!boltbrass::PartOf(boltbrass::kCase, count, start))
        return;
    float at[12];
    if (onBolt) {
        float face[12];
        boltbrass::OnFace(back, face);
        Compose(gun, face, at);
        DrawBrass(onBolt, at, which, ctx, count, start, base, original);
    }
    if (!placing.have)
        return;
    std::lock_guard lock(g_looseMutex);
    for (int p = 0; p < g_loosePoseCount; ++p) {
        if (!boltbrass::Is(g_loosePoses[p].kind))
            continue;
        WorldToDrawn(placing, g_loosePoses[p].bone, g_looseOrigin, at);
        DrawBrass(g_loosePoses[p].kind - boltbrass::kLooseFirst, at, which, ctx, count, start, base, original);
        g_looseDraws.fetch_add(1, std::memory_order_relaxed);
    }
}
