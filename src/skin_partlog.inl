// #47: what becomes of each first-person draw of the player's own gun that isn't its body, said once per draw a launch (at most 60 lines), so the bench
// shows which attachments ride the held gun and which stay where the game holds it. Included in skin.cpp before DrawHeldPart; render thread only.
#include <unordered_set>

inline void NotePartPath(char path, UINT kindBody, UINT count, UINT start) {
    static std::unordered_set<uint64_t> s_said;
    if (s_said.size() >= 60 || !s_said.insert((static_cast<uint64_t>(path) << 56) ^ (static_cast<uint64_t>(count) << 28) ^ start).second)
        return;
    if (path == 'R')
        Log("Gun parts: draw %u %u of the M416 (no row) moved by its body's move: it rides the gun", count, start);
    else if (path == 'H')
        Log("Gun parts: draw %u %u of the M416 (no row) hidden with it (put away, or the knife in the hand)", count, start);
    else if (path == 'M')
        Log("Gun parts: draw %u %u moved with the held gun's body (%u indices): it rides the gun", count, start, kindBody);
    else
        Log("Gun parts: draw %u %u of the player's own gun while the M416 path is on: drawn where the game holds it (no fresh move of the gun: lying, flying or not held)", count, start);
}

// The M416 is drawn by the rifle's own path (DrawGun), which moves only its own draws and its rowed parts (kGunPartDraws); any other draw of its palette
// (its suppressor 282, its other part 2178, on the bench 2026-12-22) came here and was drawn where the game holds it, floating off the gun in the hand.
// Each now takes the move the gun's body took this frame (g_gunDelta, worked out from its bone 2 while a hand holds it), as DrawHeldPart moves a held
// gun's parts by its body's; put away or with the knife in the hand it is drawn nowhere, as the gun is. Lying or flying (no fresh move) it stays as before.
// True: drawn (or hidden) here. Called for a first-person draw of the player's own palette while the rifle was drawn this frame or the last two.
bool RideRiflePart(int which, ID3D11DeviceContext* ctx, UINT count, UINT start, INT base, const Upload& u) {
    if (KnifeInAHand() || GetTickCount64() - g_rifleStowedAt <= 100) {
        if (g_gunPartLog.load(std::memory_order_relaxed))
            NotePartPath('H', 0, count, start);
        return true;
    }
    float delta[12];
    {
        std::lock_guard lock(g_handsMutex);
        if (!g_haveGunDelta || GetTickCount64() - g_gunDeltaTime > 100)
            return false;
        std::memcpy(delta, g_gunDelta, sizeof(delta));
    }
    thread_local std::vector<uint8_t> t_part;
    t_part = u.bytes;
    auto* bones = reinterpret_cast<float*>(t_part.data());
    for (UINT k = 0; k < kPaletteBones; ++k)
        MoveBy(delta, bones + k * 12);
    if (!DrawWithPalette(which, ctx, count, start, base, u.resource, t_part.data(), kGloveUploadSize))
        return false;
    if (g_gunPartLog.load(std::memory_order_relaxed))
        NotePartPath('R', 0, count, start);
    return true;
}
