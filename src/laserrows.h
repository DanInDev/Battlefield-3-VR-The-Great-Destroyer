#pragma once
// The laser's dot (laserdot.h, docs/research/laser-dot.md): every campaign gun that carries a laser, and the game's own dot's data.
//
// The owner, 2026-12-09, in Operation Guillotine with the 870: the beam follows the gun, but the dot "is on the wall wherever I'm looking at, rather than
// sticking to wherever my gun is aiming at", and it sways with the walk. The game's dot is a light on its own first-person gun (in front of its camera,
// which follows the head, with its walk's sway), along its irons' line; the mod draws its own dot where the held gun's beam meets the world instead, and
// skips the game's (H2), or switches it off in its data (H1).
//
// Places are on the gun's Wep_Root, x+ toward the gun's left (read from the game's files: the guns' TargetPointer and U_..._TargetPointer partitions).
// The beam itself is laserbeam_1p_mesh, draw 12/0 (its depth 12/12): two crossed quads 0.5 mm each side of its bone 0's z, from 0 to 1.396 m along it.
// So the dot's line is the drawn bone 0's origin along its +z, whatever the gun; the emitters below only check that a draw 12/0 is that beam.

#include <cstdint>

namespace laserrows {

struct LaserRow {
    unsigned body;        // the held gun's body colour draw (skin.cpp kHeldKinds' bodyIndices, checked there); 0: not a held kind yet (no dot)
    const char* name;     // for the log
    float emitter[3];     // the beam's start on Wep_Root, metres
    float light[3];       // the first-person light's place on Wep_Root
    float lightPitch;     // ... its pitch, degrees (only said)
    bool torchToo;        // its kit carries a flashlight beside the laser (Kaffarov's Saiga 12K, the AEK-971): its light is never the laser's
};

// Every gun a campaign kit gives a laser (2026-12-16: the game's files' kits gone through again, these 11 and no other; each emitter within 0.07 mm of
// the beam's object in its gun's own file, on Wep_Root with no turn; the held ones' read from the game's files as the update of 2026-12-10 left them,
// their light places and pitches too), in the order of the study (docs/research/laser-dot.md section 3). Each held one is held by its Wep_Root (skeleton
// bone 1 at its frame bone's entry of its body's palette). A gun that becomes a held kind later gets its dot with its body number put here, nothing
// else: no per-level code anywhere. A gun whose weapon.txt word is off is the game's own (skin.cpp KindOn: DrawHeldPart leaves its draws alone), and so
// is its dot.
inline constexpr LaserRow kRows[] = {
    {12246, "870 MCS", {0.0269f, 0.1013f, 0.8657f}, {0.0f, 0.1298f, 1.000f}, -0.30f, false},  // module pistol_laser_1p at (0.0146 0.1013 0.8351)
    {14970, "Saiga 12K", {-0.0329f, 0.0553f, 0.6908f}, {0.0f, 0.100f, 0.750f}, 0.0f, true},
    {21585, "AEK-971", {-0.0308f, 0.0901f, 0.6710f}, {0.0f, 0.100f, 1.000f}, -0.15f, true},
    {19314, "UMP-45", {-0.0374f, 0.0157f, 0.6150f}, {0.0f, 0.0800f, 0.6500f}, -0.35f, false},
    // The MP7, the G36C, the SG 553 and the P90: held kinds since the street guns' lane (docs/research/street-guns.md), each behind its own word ("mp7 1",
    // "g36c 1", "sg553 1", "p90 1"), each held by its Wep_Root (its header's kFrameBone), so the emitter here is the drawn beam's start on its frame. In
    // Comrades the GIGN at the SWAT van and the chase carry the G36C, the SG 553, the P90 and the UMP-45 with one (the MP7's there is bare).
    {24186, "MP7", {-0.0300f, -0.0001f, 0.4959f}, {0.0f, 0.100f, 0.500f}, 0.20f, false},      // mp7rows::kBody
    {0, "PDW-R", {-0.0002f, -0.0025f, 0.5884f}, {0.0f, 0.100f, 0.5625f}, -0.20f, false},
    {0, "USAS-12", {-0.0492f, 0.0563f, 0.6970f}, {0.0f, 0.100f, 1.000f}, 0.20f, false},
    {0, "DAO-12", {-0.0001f, 0.0182f, 0.7403f}, {-0.0001f, 0.0182f, 0.7403f}, 0.05f, false},  // its light at its emitter
    {21105, "G36C", {-0.0451f, 0.0467f, 0.6797f}, {0.0f, 0.0752f, 0.7163f}, 0.05f, false},    // g36crows::kBody
    {17937, "SG 553", {-0.0352f, 0.0247f, 0.6801f}, {0.0f, 0.0550f, 0.7344f}, -0.10f, false},  // sg553rows::kBody
    {16398, "P90", {0.0305f, 0.0721f, 0.5055f}, {0.0f, 0.1004f, 0.5103f}, -0.50f, false},      // p90rows::kBody
};
// The M416's beam socket (it goes through the rifle's path, not DrawHeldPart: one more hook only if a mission gives it the laser).
inline constexpr float kM416Emitter[3] = {-0.0394f, 0.0652f, 0.7149f};

// The row of a held gun's body, or null (0 is never a row's: not a held kind yet).
constexpr const LaserRow* RowOf(unsigned body) {
    if (!body)
        return nullptr;
    for (const LaserRow& r : kRows)
        if (r.body == body)
            return &r;
    return nullptr;
}
inline int IndexOf(const LaserRow* row) {
    return row ? static_cast<int>(row - kRows) : -1;
}
inline constexpr int kRowCount = static_cast<int>(sizeof(kRows) / sizeof(kRows[0]));

// The beam's draw: laserbeam_1p_mesh's 12 indices from 0 (decoded from its vertex buffer: positions as half floats).
inline constexpr unsigned kBeamCount = 12, kBeamStart = 0;
inline constexpr float kBeamLength = 1.396f;

// The game's dot, one data object for every gun: the first-person ANPEQ2 SpotLightEntityData dd9e6045 (prefab ce7bc643), a frustum spot.
// FrustumFov 0.22 degrees whole: tan(0.11 degrees) = 0.00191986 (3.8 cm across at 10 m); its ConeOuterAngle 0.1 read as a half angle agrees.
inline constexpr float kTanHalf = 0.00191986454f;
inline constexpr float kColour[3] = {1.0f, 0.0f, 0.0f};
inline constexpr float kIntensity = 100.0f;
inline constexpr float kRadius = 500.0f;             // Radius 500 and AttenuationOffset 500: as bright at 500 m as at 1
inline constexpr float kDefaultBrightness = 30.0f;   // red x 30 into the HDR picture: about intensity 100 on an albedo of 0.3 (tuned in R2)
inline constexpr float kDefaultSize = 1.0f;          // x the frustum's own size

// ---- From the surveys (laserdotsurvey 1 and 3 in the game, docs/research/laser-dot.md section 12, R1): survey 1 run on four of the guns on 2026-12-16,
// survey 3 on the UMP-45 alone, which found no draw of the light's own: what it gives (H2's numbers below) isn't known yet ----
// The first-person stencil bit the gun, the hands and the beam carry in the eye's depth (0x20 expected: the first-person draws' stencil ref is 32, and so
// was the beam's on those four, its masks FF/FF); 0: not used, the squeezed first-person depth alone (nearer than 0.25 m) tells them.
inline constexpr uint8_t kFirstPersonStencilBit = 0;
// Each gun's beam start as the game draws it on the frame the mod holds it by (survey 1: rel0's translation), by row. A row not measured has its beam's
// start checked only against the frame's axis (0.45 to 1.2 m ahead, within 0.15 m of it); a measured one's is within 3 cm of it too. MEASURED in Comrades
// on 2026-12-16, each gun with its own laser on it: the UMP-45, the G36C, the SG 553 and the P90 (build\survey\ump45_laser.txt, g36c_laser.txt,
// sg553_laser.txt, p90_laser.txt), the same in all 16 or 17 readings of each and within 0.1 mm of the table's emitter. Not measured, each needing survey 1
// with its laser on it: the 870 MCS, the Saiga 12K, the AEK-971 and the MP7; the PDW-R, the USAS-12 and the DAO-12 once they're held kinds. (No older
// recording has one: build\survey's 102 gone through 2026-12-16, every draw of them; the steady 12/0 draws are the ACOG's chevron.)
inline constexpr float kMeasuredEmitter[kRowCount][3] = {
    {}, {}, {},                    // the 870 MCS, the Saiga 12K, the AEK-971
    {-0.0374f, 0.0157f, 0.6150f},  // the UMP-45
    {}, {}, {}, {},                // the MP7, the PDW-R, the USAS-12, the DAO-12
    {-0.0451f, 0.0467f, 0.6797f},  // the G36C
    {-0.0352f, 0.0247f, 0.6801f},  // the SG 553
    {0.0305f, 0.0721f, 0.5055f},   // the P90
};
inline constexpr bool kEmitterMeasured[kRowCount] = {false, false, false, true, false, false, false, false, true, true, true};

// H2, the game's dot skipped where its light is drawn: the light draw's pixel shader (shaders::ChecksumOf), the pixel shader constant buffer that carries
// the light's place (its slot, its size, the place's offset in it and its space), and the LaserProjection texture it binds (its slot and description).
// kLightPs 0: not known, nothing is skipped and "laserdot 1" draws nothing (it says so) unless H1 is ready.
// The spaces survey 3 looks for the light's place in: the world, the world less the game's eye, the arms' space (the world less the first person's
// origin), and the draw's eye's own view (right, up, back from that eye: the mod's per-eye view of the arms' space).
enum Space : int { kSpaceUnknown = 0, kSpaceWorld = 1, kSpaceEyeRelative = 2, kSpaceArms = 3, kSpaceView = 4, kSpaces = 5 };
inline constexpr uint64_t kLightPs = 0;
inline constexpr int kLightCbSlot = -1;
inline constexpr unsigned kLightCbSize = 0;
inline constexpr unsigned kLightCbOffset = 0;
inline constexpr int kLightSpace = kSpaceUnknown;
inline constexpr int kTextureSlot = -1;
struct TextureDesc {
    unsigned width, height, format, mips;
};
inline constexpr TextureDesc kLaserTexture = {0, 0, 0, 0};
inline constexpr float kLightNear = 0.15f;  // the light's place within this of where the held gun's own light is (the 3p lasers of enemies are metres off)

// H1, the fallback (weapon.txt "laserdothide 1"): the first-person data's own floats, found by a scan of the game's read-write memory once a level.
// Radius, Intensity, AttenuationOffset; then, within kH1TailWithin bytes after them, ConeInnerAngle, ConeOuterAngle, FrustumFov, FrustumAspect, OrthoWidth
// and OrthoHeight (OrthoWidth 0.15: the third-person ANPEQ2_3p's is 5). Intensity, the lead's second float, is written 0 and back 100.
inline constexpr float kH1Lead[3] = {500.0f, 100.0f, 500.0f};
inline constexpr float kH1Tail[6] = {0.0f, 0.1f, 0.22f, 1.0f, 0.15f, 0.15f};
inline constexpr unsigned kH1TailWithin = 160;

}  // namespace laserrows
