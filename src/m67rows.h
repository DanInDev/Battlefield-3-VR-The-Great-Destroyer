#pragma once
// The M67's record (docs/research/grenade-hand.md sections 1, 4 and 5): what weapon.txt "grenadeprobe 3" measures once in the game (step M, nobody in the
// headset: build\m67\record.txt) and the build ships to every player, as grenaderows.h holds the fit. Every number says where it comes from; what isn't
// measured yet is OWED, and every rule that needs it reads its flag first: nothing runs from a number not measured. Step M ran once (Comrades,
// 2026-12-16, four throws): it gave the mesh and the game's own hold (grenaderows.h) and settled none of what's owed here.
//   - the game's own grenade drawn in the world (its projectile's draws, every level of detail found): the copy is hidden in the frame it's first drawn
//     near the copy (grenades::NoteGameGrenadeDrawn); none known: hidden at the game's count's drop and a frame (grenadedraw::HideNow's kOutByCount);
//   - the write's lead (the game's tick and its render interpolation): 1/72 s till measured;
//   - "visual" and "deploy": the game's own (nothing written) till steps D and DT measure what writing them does;
//   - the key-to-out times (measured, Uprising's second session 2026-12-02: below);
//   - Layer 2's pieces (the run's first take before the game has drawn its M67) aren't the record's and aren't shipped: each player's PC learns them from
//     the first throw it sees (m67kit.h: the game's own two draws of the M67, their shaders, layouts, textures, states and constants, in build\m67\kit.bin
//     beside the DLL; deleted, forgotten).

namespace m67rows {

// ---- The game's grenade in the world (step M's fingerprint search: the world's draws found near the copy from the out on). OWED: none known. Of step M's
// four throws three came out of the game's weapon, but those were thrown by the key alone, with no copy to look near; the one with a copy (a throw by the
// hand) is the one whose grenade never came out. So the record's 732 world lines, 18 draws of which none moves as the copy does (the rifle in the hand,
// the arms, two things standing still), hold no grenade. It takes one throw by the hand whose grenade comes out, with "grenadeprobe 3" on.
struct Print {
    unsigned count;  // its index count
    unsigned start;  // its first index
    int base;        // its base vertex
};
constexpr bool kPrintMeasured = false;
constexpr Print kProjectile[] = {{0u, 0u, 0}};  // (a row to keep the array whole: kProjectileCount says how many are real)
constexpr int kProjectileCount = 0;
inline bool IsProjectile(unsigned count, unsigned start, int base) {
    for (int k = 0; k < kProjectileCount; ++k)
        if (kProjectile[k].count == count && kProjectile[k].start == start && kProjectile[k].base == base)
            return true;
    return false;
}

// ---- The write's lead (s): the copy's state this far ahead of the frame is what's written (the game spawns its grenade a tick and its render's
// interpolation after the data it read). OWED: a frame (grenadedraw::kLeadDefault) till the handover line ("the game's grenade X cm from ours at its
// first drawn frame") calibrates it.
constexpr bool kLeadMeasured = false;
constexpr float kLead = 1.0f / 72.0f;

// ---- What the key writes besides the start and speed ("visual copy": the shot's SpawnVisualAtWeaponBone 0; "camera off": its ForceSpawnToCamera 0;
// "deploy 0": the firing data's DeployTime 0). Their defaults with no word in grenades.txt. The first two: MEASURED (Comrades' gate, 2026-12-16 21:00 to
// 22:23, the pretend headset's films m67_16 to m67_19): with neither, or one alone, the game's own M67 comes out before the face as it takes over from the
// copy; with both it takes over where the copy is, one grenade from the open hand to the ground (dropped, thrown by either hand, the pin by hand or teeth).
// The third OWED: the game's own (nothing written) till step DT says writing it is right.
constexpr bool kVisualMeasured = true, kVisualCopy = true;
constexpr bool kCameraMeasured = true, kCameraOff = true;
constexpr bool kDeployMeasured = false, kDeployZero = false;

// ---- Which start the game honours (step D: the start written, within 2 cm of where its grenade first is, with visual game, visual copy, nocamera).
// -1 OWED: not known (the converge slides the copy onto the game's own start rule's path when "converge 1").
constexpr int kStartRule = -1;

// ---- The key to the out (s), MEASURED (Uprising's second session, 2026-12-02 11:11-11:16, DLL 96ba2a3; docs/research/grenades.md): both delays 0
// 0.30-0.37 s, the game's delays 0.94-0.97 s. The copy's expected out (the converge's t-hat) till its count drops; the late cut-off is grenades.txt's
// "late" (0.45 and 1.10 s by default: past these by a margin).
constexpr float kOutZeroDelays = 0.33f, kOutGameDelays = 0.96f;

// ---- Layer 2: nothing here. The game's own draws of the M67 are the player's game's to give: m67kit.h keeps them on each PC (build\m67\kit.bin, made
// at the first throw that PC sees, checked against the game's exe and the mod's version at every start), so there's nothing of them to measure once
// for everyone.

}  // namespace m67rows
