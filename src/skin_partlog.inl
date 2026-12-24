// #47: what becomes of each first-person draw of the player's own gun that isn't its body, said once per draw a launch or a new "gunpartlog <n>" (at most 60 lines), so the bench
// shows which attachments ride the held gun and which stay where the game holds it. Included in skin.cpp before DrawHeldPart. Its draws come on the
// deferred contexts' threads too: under its own lock.
#include <mutex>
#include <unordered_map>
#include <unordered_set>

inline void NotePartPath(char path, UINT kindBody, UINT count, UINT start) {
    static std::mutex s_lock;
    static std::unordered_set<uint64_t> s_said;
    static unsigned s_run = 0;
    std::lock_guard hold(s_lock);
    if (const unsigned run = g_gunPartRun.load(std::memory_order_relaxed); run != s_run)
        s_run = run, s_said.clear();
    if (s_said.size() >= 60 || !s_said.insert((static_cast<uint64_t>(path) << 56) ^ (static_cast<uint64_t>(count) << 28) ^ start).second)
        return;
    if (path == 'R')
        Log("Gun parts: draw %u %u of the M416 (no row) moved by its body's move: it rides the gun", count, start);
    else if (path == 'H')
        Log("Gun parts: draw %u %u of the M416 (no row) hidden with it (put away, or the knife in the hand)", count, start);
    else if (path == 'M')
        Log("Gun parts: draw %u %u moved with the held gun's body (%u indices): it rides the gun", count, start, kindBody);
    else
        Log("Gun parts: draw %u %u of the player's own gun while the M416 path is on: drawn where the game holds it (not yet learned as the M416's: its first 30 frames; or no fresh move of the gun: lying, flying, not held)", count, start);
}

// The M416 is drawn by the rifle's own path (DrawGun), which moves only its own draws and its rowed parts (kGunPartDraws); any other draw of its palette
// (its suppressor 282, its other part 2178, on the bench 2026-12-22) came here and was drawn where the game holds it, floating off the gun in the hand.
// Each now takes the move the gun's body took this frame (g_gunDelta, worked out from its bone 2 while a hand holds it), as DrawHeldPart moves a held
// gun's parts by its body's; put away or with the knife in the hand it is drawn nowhere, as the gun is. Lying or flying (no fresh move) it stays as before.
// True: drawn (or hidden) here. Called for a first-person draw of the player's own palette while the rifle was drawn this frame or the last two.
bool RideRiflePart(int which, ID3D11DeviceContext* ctx, UINT count, UINT start, INT base, const Upload& u, uint32_t frameNow) {
    // Only a draw learned as the M416's: seen in kRiflePartFrames frames in a row with it drawn. Another gun's body, a gadget or arms the mod doesn't know, drawn
    // in the frame or two a switch has both, never get there, and keep the game's place as before.
    constexpr int kRiflePartFrames = 30;
    static std::unordered_map<uint64_t, std::pair<uint32_t, int>> s_seen;  // the draw: the last frame counted, how many frames
    float delta[12];
    bool hide = false;
    {
        std::lock_guard lock(g_handsMutex);
        auto& [last, frames] = s_seen[(static_cast<uint64_t>(count) << 32) | start];
        // Frames in a row (a part is drawn every frame the M416 is; another gun's draws overlap it a switch's 1-3 frames, again and again over a
        // match): a gap of more than a frame starts the count again. Once learned it stays so for the launch.
        if (last != frameNow && frames < kRiflePartFrames) {
            frames = last && frameNow - last <= 1 ? frames + 1 : 1;
            last = frameNow;
        }
        if (frames < kRiflePartFrames)
            return false;
        // Put away (or the knife in the hand) newer than the hand's last move of it: drawn nowhere, as the gun is. (Not the 100 ms after it's taken in
        // hand: g_rifleStowedAt stays as it was then, older than the move.)
        hide = KnifeInAHand() || (g_rifleStowedAt > g_gunDeltaTime && GetTickCount64() - g_rifleStowedAt <= 100);
        if (!hide) {
            if (!g_haveGunDelta || GetTickCount64() - g_gunDeltaTime > 100)
                return false;
            std::memcpy(delta, g_gunDelta, sizeof(delta));
        }
    }
    if (hide) {
        if (g_gunPartLog.load(std::memory_order_relaxed))
            NotePartPath('H', 0, count, start);
        return true;
    }
    thread_local std::vector<uint8_t> t_part;
    t_part = u.bytes;
    auto* bones = reinterpret_cast<float*>(t_part.data());
    for (UINT k = 0; k < kPaletteBones; ++k)
        MoveBy(delta, bones + k * 12);
    NoNearCut nearEye(ctx, !g_gunNearCut.load(std::memory_order_relaxed));  // (as the gun's body and a held gun's parts: no 6 cm cut at the cheek)
    if (!DrawWithPalette(which, ctx, count, start, base, u.resource, t_part.data(), kGloveUploadSize))
        return false;
    if (g_gunPartLog.load(std::memory_order_relaxed))
        NotePartPath('R', 0, count, start);
    return true;
}
