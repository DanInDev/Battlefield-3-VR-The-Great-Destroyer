#pragma once
// The kit's items seen on the body in 3D (#55, the owner 2026-12-02; BF4-VR's src/stereo/extra_mesh captured::knife and ::grenade): the knife on the
// left chest and the M67 on the right, drawn from their own draws kept while the game had them in hand (skin.cpp KeepItemDraw: the game's draw drawn
// with the game's own palette, noted for gunhost), hosted at their place while another weapon is out (hands.cpp HangStep, skin::SetHang's
// kHangKnife and kHangGrenade). No game calls and no logs.
//
// Each row as the bench measured it (2026-12-15, US Assault on MP_Subway, `learnguns 1`: the learner's "too short for a gun" line names the draw and
// its frame bone): the knife (Weapons/XP2_Knife_RazorBlade, slot 7, key 6) draw 4182 from 1920, every one of its 1198 vertices on palette bone 0,
// 0.345 m long along its y (from -0.260 to 0.085: the blade towards -y, the grip at the bone); the M67 (slot 6, key 5) draw 7065 from 0, 1630 of its
// 2013 vertices on bone 0, 0.104 m along y. A knife of another blueprint (the default Weapons/Knife) has no row yet: it hangs nowhere till measured.

#include <cmath>
#include <cstdint>
#include <cstring>

namespace itemrows {

// A part of an item each hand holds (#97: the defibrillator's two paddles, each rigid on a bone of its own): the palette bone, and its place in the
// glove's bind space (the palm bone there: no finger moves it), as the game's own hand holds it (palm^-1 bone, weapon.txt "itemgrip").
struct HandPart {
    int bone;
    float onHand[12];
};

// The defibrillator's paddles, left hand then right (bench 2026-12-16, MP_Subway, `itemgrip 5664`: the same to 0.2 mm over four seconds). Its mesh is
// two rigid pieces: bone 0 (732 of its 1399 vertices) the right hand's, bone 1 (667) the left's, no cable between them.
inline constexpr HandPart kPaddles[2] = {
    {1, {0.6351f, -0.5343f, 0.5578f, 0.3946f, 0.7643f, 0.3309f, -0.5534f, 1.1560f, 0.1111f, 0.7778f, 0.6186f, 0.2291f}},
    {0, {0.8535f, 0.3891f, -0.3466f, -0.5075f, -0.5209f, 0.6230f, -0.5835f, 1.0728f, -0.0111f, 0.6786f, 0.7344f, 0.2280f}},
};

// A hand that holds no part of an item (bone -1): the left of a gadget held in the right hand alone.
inline constexpr HandPart kNoPart = {-1, {}};

// The repair tool, in the right hand alone (bench 2026-12-16, `itemgrip 3636`, docs/research/mp-loadouts.md): one rigid piece, bone 0 with all its
// vertices, 0.40 m long along its y; its bone 0.072 m from the right palm (0.378 m from the left: not held by it).
inline constexpr HandPart kRepairTool[2] = {
    kNoPart,
    {0, {0.4107f, 0.4246f, 0.8069f, -0.5191f, 0.7245f, 0.3854f, -0.5715f, 1.0608f, -0.5536f, 0.8193f, -0.1493f, 0.1702f}},
};

// The medic bag and the ammo box (bench 2026-12-18, MP_Subway, `itemgrip 10155` / `itemgrip 10185`, the same to 0.1 mm over two seconds): the game
// holds each with a hand at either side, its bone (the middle of the 0.59 m bag) 0.24-0.26 m from each palm. One rigid piece can't follow two
// controllers, so the VR right hand carries it by the game's right-hand hold and the left stays the player's own.
inline constexpr HandPart kMedicBag[2] = {
    kNoPart,
    {0, {0.5188f, 0.7879f, -0.3317f, -0.3513f, -0.5570f, 0.0172f, -0.8304f, 0.9172f, -0.6486f, 0.6155f, 0.4478f, 0.1617f}},
};
inline constexpr HandPart kAmmoBox[2] = {
    kNoPart,
    {0, {0.3182f, 0.8284f, -0.4610f, -0.4152f, -0.5825f, -0.2128f, -0.7845f, 0.9099f, -0.7480f, 0.5182f, 0.4148f, 0.1314f}},
};

// The other gadgets (bench 2026-12-18, MP_Subway, given by `bfvr.sync give`, `itemgrip <draw> [start]`; the bones from `learnguns 1`'s lines). Each in
// the hand the game holds it nearest with, by that hand's reading:
//   the radio beacon 10914 from 0: its body bone 4 (3999 of 4184 vertices; 1, 2, 3, 5 the aerial), 0.166 m from the right palm (0.133 the left);
//   the C4 8070 from 7239: the brick on bone 7 (1087 of 2541), 0.078 m from the right palm (7239 from 0 is held by neither: 0.6-0.7 m, left alone);
//   the SOFLAM's tablet 6972 from 30: one rigid piece, 0.167 m from the right palm (the left's reading came out degenerate);
//   the claymore 8124 from 0: one rigid piece, 0.172 m from the right palm (0.133 the left: both hands on it, as the bags);
//   the M15 mine 6234 from 0: its body bone 0 (964 of 1594), 0.244 m from the right palm (0.177 the left; a 0.31 m disc held at its rim);
//   the T-UGS 9126 from 0: its body bone 0 (1651 of 3512; 1-6 the legs) in the LEFT hand, 0.064 m from its palm (the right only reaches a leg).
// The MAV's and the EOD bot's tablets (MAV_PDA, EODBot_PDA) are the SOFLAM's: the same draw 6972 from 30, and the same hold to 0.1 mm (the sim bench,
// 2026-12-20, `itemgrip 6972 30` with the EOD bot's in hand; the learner's "draw 6972 from 30 not learned: too short for a gun"). One draw for three
// rows: ByDraw gives the first, the SOFLAM's, and everything it's used for (the kept kind, the hold) is the same; no kit carries two of them (the
// SOFLAM and the MAV are both the Recon's slot 2). The mortar: kMortar, below.
inline constexpr HandPart kRadioBeacon[2] = {
    kNoPart,
    {4, {0.4731f, 0.5848f, -0.6589f, -0.4963f, -0.8810f, 0.3240f, -0.3449f, 0.9768f, 0.0118f, 0.7437f, 0.6685f, 0.2161f}},
};
inline constexpr HandPart kC4[2] = {
    kNoPart,
    {7, {0.7034f, 0.2041f, 0.6808f, -0.5119f, 0.6673f, 0.1402f, -0.7315f, 1.0695f, -0.2447f, 0.9689f, -0.0376f, 0.1994f}},
};
inline constexpr HandPart kSoflam[2] = {
    kNoPart,
    {0, {0.7034f, 0.2040f, 0.6809f, -0.5343f, 0.6674f, 0.1400f, -0.7314f, 1.0405f, -0.2446f, 0.9689f, -0.0377f, 0.2884f}},
};
inline constexpr HandPart kClaymore[2] = {
    kNoPart,
    {0, {0.4934f, 0.3549f, -0.7941f, -0.4613f, -0.8674f, 0.2685f, -0.4189f, 0.9915f, 0.0646f, 0.8955f, 0.4403f, 0.2430f}},
};
inline constexpr HandPart kM15[2] = {
    kNoPart,
    {0, {0.6591f, 0.2887f, 0.6944f, -0.4871f, -0.7419f, 0.4011f, 0.5374f, 0.9146f, -0.1235f, -0.8693f, 0.4785f, 0.2654f}},
};
// (The left hand's part, the right holding none: a gadget in the left hand alone.)
inline constexpr HandPart kTugs[2] = {
    {0, {0.8630f, -0.3805f, 0.3323f, 0.5205f, 0.4716f, 0.3708f, -0.8001f, 1.0421f, 0.1812f, 0.8472f, 0.4995f, 0.1814f}},
    kNoPart,
};

// The M224 mortar 13155 from 0 (the Support's, slot 5), carried as in the campaign (m224hold.h's kFrameOnRightPalm, bone 0 the tube's): the sim bench of
// 2026-12-24, `itemgrip 13155`, read a small part, bone 6, in both hands; taken onto the tube by the campaign's two holds it's at one place, 0.1 mm apart.
// (Its bone is at the muzzle's end, 0.57 m along the tube from the palm: read till then as "held by neither hand".) The right hand carries it, as the bags.
inline constexpr HandPart kMortar[2] = {
    kNoPart,
    {0, {-0.199166f, -0.865363f, -0.459871f, -0.269875f, -0.824713f, 0.401486f, -0.398320f, 1.296511f, 0.529323f, 0.299929f, -0.793638f, 0.651085f}},
};

// Whether both hands hold a part of it (the left's part a bone of its own and the right's too), or one alone.
inline constexpr bool BothHands(const HandPart* hands) {
    return hands && hands[0].bone >= 0 && hands[1].bone >= 0;
}
// The hand that holds it alone (0 left, 1 right), or -1: both, or neither.
inline constexpr int OneHand(const HandPart* hands) {
    return !hands || BothHands(hands) ? -1 : hands[1].bone >= 0 ? 1 : hands[0].bone >= 0 ? 0 : -1;
}

// A further draw of an item's (its indices and from where), kept and hosted with the row's own under the row's kind: the ammo box is three.
struct Draw {
    uint32_t count;
    uint32_t start;
};
// The ammo box (#50's bench, docs/research/mp-loadouts.md): 10185 from 0 (the row's own), 4458 from 10185 and 3777 from 14643 (10185 + 4458 + 3777 =
// its 18420 indices).
inline constexpr Draw kAmmoBoxDraws[] = {{4458, 10185}, {3777, 14643}};

struct Row {
    const char* nameHas;  // in the slot's blueprint name (the client Lua's slots line)
    uint32_t count;       // its draw: indices, and from where (its kind for gunhost, as a gun's body's index count)
    uint32_t start;
    int frameBone;        // the palette bone its vertices go with: its frame, rigid
    int place;            // skin::SetHang's place (2 kHangKnife, 3 kHangGrenade), or kGadget: over a shoulder by the kit's gadget slot it's in
    const char* what;     // the log's
    const HandPart* hands = nullptr;  // an item in the VR hands: the left's part (kNoPart: the right alone) and the right's (its frame bone); null: none yet
    const Draw* more = nullptr;       // its further draws (ByDraw finds the row by any of them), moreCount of them
    int moreCount = 0;
};

// The places (skin.h's kHangKnife .. kHangGadget2; hands.cpp asserts they match), and a gadget's: gadget 1 over the right shoulder, gadget 2 over the
// left (bodyzones' kGadget1, kGadget2; the owner's layout, #35), whichever gadget the kit has there.
inline constexpr int kKnifePlace = 2, kGrenadePlace = 3, kGadget1Place = 4, kGadget2Place = 5, kGadget = -1;

// The gadgets (bench 2026-12-15, US Assault, `learnguns 1`): the defibrillator (slot 5, key 4) draw 5664 from 0, frame bone 0 with 732 of its 1399
// vertices (its paddles' other bones kept as they were on it, gunhost's palette relative to the frame); the medic bag (slot 4, key 3) draw 10155 from
// 0, frame bone 0 with all 3883, 0.586 m across (#44's medicbag_1p_Mesh): given by `bfvr.sync give <me> Weapons/Gadgets/Medicbag/U_Medkit 4` it stays in
// hand, is kept and hangs over the right shoulder (bench); from the kit's key 3 the game put the weapon before back within ~2 s. The repair tool
// (Engineer, slot 5) draw 3636 from 0, frame bone 0 (bench 2026-12-16, #97); the ammo box (Support, slot 4) three draws, frame bone 0 (#97). Every
// other gadget has no row yet.
inline constexpr Row kRows[] = {
    {"Knife_RazorBlade", 4182, 1920, 0, kKnifePlace, "the knife"},
    {"/M67/", 7065, 0, 0, kGrenadePlace, "the M67"},
    {"Defibrillator", 5664, 0, 0, kGadget, "the defibrillator", kPaddles},
    {"Medicbag/MedicBag", 10155, 0, 0, kGadget, "the medic bag", kMedicBag},
    {"Repairtool/Repairtool", 3636, 0, 0, kGadget, "the repair tool", kRepairTool},
    {"Ammobag/Ammobag", 10185, 0, 0, kGadget, "the ammo box", kAmmoBox, kAmmoBoxDraws,
     static_cast<int>(sizeof(kAmmoBoxDraws) / sizeof(kAmmoBoxDraws[0]))},
    {"RadioBeacon/Radio_Beacon", 10914, 0, 4, kGadget, "the radio beacon", kRadioBeacon},
    {"Gadgets/C4/C4", 8070, 7239, 7, kGadget, "the C4", kC4},
    {"SOFLAM/SOFLAM_PDA", 6972, 30, 0, kGadget, "the SOFLAM", kSoflam},
    {"MAV/MAV_PDA", 6972, 30, 0, kGadget, "the MAV's tablet", kSoflam},
    {"EODBot/EODBot_PDA", 6972, 30, 0, kGadget, "the EOD bot's tablet", kSoflam},
    {"Claymore/Claymore", 8124, 0, 0, kGadget, "the claymore", kClaymore},
    {"Gadgets/M15/M15", 6234, 0, 0, kGadget, "the M15 mine", kM15},
    {"T-UGS/T-UGS", 9126, 0, 0, kGadget, "the T-UGS", kTugs},
    {"M224/M224", 13155, 0, 0, kGadget, "the mortar", kMortar},
};
inline constexpr int kCount = static_cast<int>(sizeof(kRows) / sizeof(kRows[0]));

// The row whose blueprint a slot's name is; null none (or no name).
inline const Row* ByName(const char* name) {
    if (!name || !*name || std::strstr(name, "M224_SP"))  // (the campaign's mortar, M224_SPOnly: m224hold.h's)
        return nullptr;
    for (const Row& r : kRows)
        if (std::strstr(name, r.nameHas))
            return &r;
    return nullptr;
}

// The row whose draw this is; null none.
inline const Row* ByDraw(uint32_t count, uint32_t start) {
    for (const Row& r : kRows) {
        if (r.count == count && r.start == start)
            return &r;
        for (int k = 0; k < r.moreCount; ++k)
            if (r.more[k].count == count && r.more[k].start == start)
                return &r;
    }
    return nullptr;
}

// The kit's slot whose weapon hangs at place (the first whose name has that place's row), -1 none; row: that row, or null. A gadget place: the kit's
// gadget 1 (the lowest filled of slots 2-4, as the game's key 3 goes: drawrules::SlotFor) or gadget 2 (slot 5), if a row knows what's there.
template <std::size_t N>
inline int SlotFor(int place, const char (*names)[N], int slots, const Row** row = nullptr) {
    if (row)
        *row = nullptr;
    if (place == kGadget1Place || place == kGadget2Place) {
        int s = -1;
        if (place == kGadget1Place) {
            for (int k = 2; k <= 4 && k < slots && s < 0; ++k)
                if (names[k][0])
                    s = k;
        } else if (slots > 5 && names[5][0]) {
            s = 5;
        }
        const Row* r = s >= 0 ? ByName(names[s]) : nullptr;
        if (!r || r->place != kGadget)
            return -1;
        if (row)
            *row = r;
        return s;
    }
    for (int s = 0; s < slots; ++s)
        if (const Row* r = ByName(names[s]); r && r->place == place) {
            if (row)
                *row = r;
            return s;
        }
    return -1;
}

// "Never two" (the review of e9c2900): a hung item isn't hosted in a frame the game drew it in the player's own first person, nor the frame after
// (the slots line lags the game's draw at a switch, as the guns' g_heldAtKind rule has it). drawnKind and drawnFrame: the last such draw's (0: none);
// frameNow: the frame being drawn (skin.cpp's g_frameSerial, wrapping).
inline bool HangAllowed(uint32_t hangKind, uint32_t drawnKind, uint32_t drawnFrame, uint32_t frameNow) {
    return hangKind && !(drawnKind == hangKind && frameNow - drawnFrame <= 1);
}

// A draw of the player's own first person that is no item's row, while the mod draws an item itself (in a VR hand, or the kit sweep keeping it): the
// item's other draws, its depth pass above all (the knife's 5802 from 6102, which cut a see-through knife out of the picture where the game holds it:
// #118) and its trimmings (the knife's dog tags). Left out, unless it's the arms' or a gun was drawn within the last frame (a switch: its own then).
inline constexpr bool LeftOut(bool itemIsTheMods, bool arms, int gunFramesAgo) {
    return itemIsTheMods && !arms && !(gunFramesAgo >= 0 && gunFramesAgo <= 1);
}

// Whether a VR hand can hold the item of that draw count at all (the knife, the M67, a gadget with its hands' rows: every row now). Any other stays the
// game's, in its own arms, from the first frame.
inline bool Holdable(uint32_t count) {
    for (const Row& r : kRows)
        if (r.count == count)
            return r.hands || r.place != kGadget;
    return false;
}

// Whether the game's own draws of a kept item are left out though it's in no VR hand yet, or no longer (#118: the switch, where the game's whole arm and
// knife flashed at the view till the hand took it): always while the hands can hold items, but not once the item has been up for kStuckMs in no hand.
struct Hosts {
    static constexpr unsigned long long kStuckMs = 1000;
    unsigned long long waitingSince = 0;
    bool Step(bool handsCan, bool itemUp, bool inHand, unsigned long long now) {
        if (!itemUp || inHand)
            waitingSince = 0;
        else if (!waitingSince)
            waitingSince = now;
        return handsCan && !(waitingSince && now - waitingSince > kStuckMs);
    }
};

// An item's frame at its place (hostrules::BodyRoom's hang: the body's frame x to the side, y up, z back): upright as the game holds it upright, its
// frame bone at the place, flat to the chest (its thin z along the body's z). The knife's blade points down, the M67 stands on its base.
inline void ItemHang(float* out) {
    const float r[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    std::memcpy(out, r, sizeof(r));
}

// The knife held at the right controller (BF4-VR's knife_in_hand: the blade along the controller's ray), its frame in the controller's aim axes at its grip (OpenXR's aim pose:
// x right, y up, -z ahead along the ray): the knife's own y (its blade towards -y) back along +z so the blade points ahead, its x the grip's x, its z the
// grip's -y; then turned by turnDegrees (pitch about x, + the blade up; yaw about y, + to the left; roll about z), and its frame bone placed at at (m:
// the default (0 0 -0.04) puts its 8.5 cm grip in the fist round the palm, the blade from 4 cm ahead of it).
inline void KnifeInHand(const float* turnDegrees, const float* at, float* out) {
    constexpr float kRad = 3.14159265f / 180.0f;
    const float cp = std::cos(turnDegrees[0] * kRad), sp = std::sin(turnDegrees[0] * kRad);
    const float cy = std::cos(turnDegrees[1] * kRad), sy = std::sin(turnDegrees[1] * kRad);
    const float cr = std::cos(turnDegrees[2] * kRad), sr = std::sin(turnDegrees[2] * kRad);
    const float rx[9] = {1, 0, 0, 0, cp, -sp, 0, sp, cp};
    const float ry[9] = {cy, 0, sy, 0, 1, 0, -sy, 0, cy};
    const float rz[9] = {cr, -sr, 0, sr, cr, 0, 0, 0, 1};
    const float base[9] = {1, 0, 0, 0, 0, -1, 0, 1, 0};  // (columns: the knife's x, y, z in the grip's axes)
    auto mul = [](const float* a, const float* b, float* o) {
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j)
                o[i * 3 + j] = a[i * 3] * b[j] + a[i * 3 + 1] * b[3 + j] + a[i * 3 + 2] * b[6 + j];
    };
    float a[9], b[9], c[9];
    mul(rx, ry, a);
    mul(a, rz, b);
    mul(b, base, c);
    for (int i = 0; i < 3; ++i) {
        out[i * 4] = c[i * 3], out[i * 4 + 1] = c[i * 3 + 1], out[i * 4 + 2] = c[i * 3 + 2];
        out[i * 4 + 3] = at[i];
    }
}

// A part held by a glove: glove, the gloves' bind space into the view's (hands.cpp's leftPose, its free right glove's), times the part's place on the hand.
inline void PartInHand(const HandPart& part, const float* glove, float* out) {
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 4; ++c)
            out[r * 4 + c] = glove[r * 4] * part.onHand[c] + glove[r * 4 + 1] * part.onHand[4 + c] + glove[r * 4 + 2] * part.onHand[8 + c] +
                             (c == 3 ? glove[r * 4 + 3] : 0.0f);
}

// The M67 held in a hand: its frame in that controller's aim axes at the glove's palm, upright as the controller is (its y up the aim's y), turned by
// turnDegrees (as KnifeInHand's, no base turn: the grenade stands as it does on the chest) and its frame bone placed at at (m; the default (0 0 0), the bench's
// test fist round it, 2026-12-16).
inline void GrenadeInHand(const float* turnDegrees, const float* at, float* out) {
    constexpr float kRad = 3.14159265f / 180.0f;
    const float cp = std::cos(turnDegrees[0] * kRad), sp = std::sin(turnDegrees[0] * kRad);
    const float cy = std::cos(turnDegrees[1] * kRad), sy = std::sin(turnDegrees[1] * kRad);
    const float cr = std::cos(turnDegrees[2] * kRad), sr = std::sin(turnDegrees[2] * kRad);
    const float rx[9] = {1, 0, 0, 0, cp, -sp, 0, sp, cp};
    const float ry[9] = {cy, 0, sy, 0, 1, 0, -sy, 0, cy};
    const float rz[9] = {cr, -sr, 0, sr, cr, 0, 0, 0, 1};
    float a[9], c[9];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            a[i * 3 + j] = rx[i * 3] * ry[j] + rx[i * 3 + 1] * ry[3 + j] + rx[i * 3 + 2] * ry[6 + j];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            c[i * 3 + j] = a[i * 3] * rz[j] + a[i * 3 + 1] * rz[3 + j] + a[i * 3 + 2] * rz[6 + j];
    for (int i = 0; i < 3; ++i) {
        out[i * 4] = c[i * 3], out[i * 4 + 1] = c[i * 3 + 1], out[i * 4 + 2] = c[i * 3 + 2];
        out[i * 4 + 3] = at[i];
    }
}

}  // namespace itemrows
