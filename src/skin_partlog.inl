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

// The held guns' sights (kHeldSights) on the M416, in together mode, where its loadout fits any of them (#78: before, its glass was empty of a mark and
// showed nothing nearer). What DrawHeldPart does with a sight's draws, along the rifle's own sights' line (kSightsFall), as its ACOG's lens goes.
struct RifleSight {
    size_t row = 0;
    bool zoom = false, cut = false, leaveOut = false;  // its glass is the lens; its body has the window; its own marks, the lens showing the real ones
    LONG window[4] = {};
    scopezoom::Lens lens;
};

// Whether this draw of the M416's, its bones already moved with the gun, is one of a sight's, and what's done with it.
bool RifleSightOf(ID3D11DeviceContext* ctx, const DrawKey& here, const float* bones, uint32_t frameNow, RifleSight& out) {
    std::lock_guard lock(g_handsMutex);
    skin::HandTargets t = g_hands;
    const float power = g_scopePower.load(std::memory_order_relaxed);
    if (!g_handsOn || !t.gun || power <= 1.0f || !ToArms(t, ctx))
        return false;
    const unsigned gun = kWeapon.indexCount;
    const int own = SightOwnRow(here, frameNow, gun);
    for (size_t n = 0; n < std::size(kHeldSights); ++n) {
        const HeldSight& sight = kHeldSights[n];
        const bool body = here == sight.body || here == sight.depth;
        if (body)
            g_heldSightFrame[n] = frameNow;
        const bool mine = own == static_cast<int>(n);
        out.row = n;
        if (mine && sight.ownMarks.indexCount && here == sight.ownMarks && frameNow - g_heldLensFrame[n] <= 1)
            return out.leaveOut = true;
        const bool glass = mine && here == sight.glass && scopezoom::InScene(ctx);
        if ((!glass && !body && !(mine && SightPart(sight, here))) || SightRefused(sight, gun))
            continue;
        float at[3], lensAt[3];
        const float* off = g_sightLensOff[n];
        for (int i = 0; i < 3; ++i)
            lensAt[i] = sight.eyepiece[i] + off[i];
        TransformPoint(bones, lensAt, at);
        const float radius = sight.radius + off[3];
        if (glass) {
            if (SayRefusedOnce(n, gun, true))  // (once a launch: tools\weaponrun.ps1 reads it, #96)
                Log("Scope: the %s on the M416: its lens drawn (its row's)", kHeldSightNames[n]);
            float toGun[12], onGun[3];
            if (Invert(t.gunPose, toGun)) {
                TransformPoint(toGun, at, onGun);
                if (grenadedraw::Finite(onGun, 3))
                    g_rifleGlass = {frameNow, n, {onGun[0], onGun[1], onGun[2]}, true};
            }
            out.zoom = ScopeLens(ctx, t, t.gunPose, at, kSightsFall, radius, sight.power, SightReflex(sight), out.lens);
            out.lens.marks = SightMarks(sight, gun);
            out.lens.night = togethersights::Night(TogetherSight(sight));
            NoteGlass(ctx, here);
        } else if (sight.power > 1.5f) {
            float vp[16];
            int eye = -1;
            out.cut = ViewOfDraw(ctx, vp, eye) && !(scopeview::PictureNow() && (eye == 0 || eye == 1)) &&
                      ScopeWindow(ctx, vp, t.eyeInArms, t.gunPose, at, kSightsFall, radius, sight.power, out.window);
            if (out.cut)
                NoteLensHole(eye, out.window);
        }
        return out.zoom || out.cut;
    }
    return false;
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
    WorldPlacing m26Placing;
    bool m26 = false, m26InHand = false, m26Shell = true;
    float m26Pose[12];
    if (InTogether()) {
        std::lock_guard lock(g_handsMutex);
        skin::HandTargets t = g_hands;
        if (g_handsOn && ToArms(t, ctx))
            PoseBipod(kWeapon.indexCount, count, start, t.gunPose, t.bipodOut, t.gun, frameNow, bones);  // (#78: skin_bipod.inl)
        if (underbarrel::M26Draw(count, start) && t.gun) {  // (#78: the M26 under it, skin_launcherpart.inl; its place read off the parts just moved with the gun)
            float inverse[12];
            if (Invert(t.gunPose, inverse))
                NoteHeldM26(kM416Launcher, inverse, bones, count, start);
            PlaceHeldM26(t, kM416Launcher, t.gunPose, count, bones);
            m26Placing.Take(t);
            m26 = true, m26InHand = t.m320HandRound, m26Shell = t.m26Shell;
            std::memcpy(m26Pose, t.m320HandRoundPose, sizeof(m26Pose));
        }
    }
    NoNearCut nearEye(ctx, !g_gunNearCut.load(std::memory_order_relaxed));  // (as the gun's body and a held gun's parts: no 6 cm cut at the cheek)
    // A sight of the held guns' table on it (together mode: the campaign's M416 has its ACOG alone, DrawArms's).
    RifleSight sight;
    if (InTogether() && RifleSightOf(ctx, {count, start, base}, bones, frameNow, sight)) {
        bool marked = false;
        if (sight.zoom && scopezoom::Begin(ctx, sight.lens, &marked)) {
            t_noHole = true;
            DrawWithPalette(which, ctx, count, start, base, u.resource, t_part.data(), kGloveUploadSize);
            t_noHole = false;
            scopezoom::End(ctx);
            if (marked) {
                std::lock_guard lock(g_handsMutex);
                g_heldLensFrame[sight.row] = frameNow;
            }
            if (!g_scopeGlassOver.load(std::memory_order_relaxed))
                return true;
        }
        if (sight.leaveOut || (sight.cut && DrawWithWindow(which, ctx, count, start, base, u.resource, t_part.data(), sight.window)))
            return true;
    }
    if (!DrawWithPalette(which, ctx, count, start, base, u.resource, t_part.data(), kGloveUploadSize))
        return false;
    if (m26)
        DrawHeldM26Loose(which, ctx, count, start, base, u.resource, m26InHand, m26Pose, m26Shell, m26Placing);
    if (g_gunPartLog.load(std::memory_order_relaxed))
        NotePartPath('R', 0, count, start);
    return true;
}
