#pragma once
// The M67 held in a hand: the numbers tools/grenadefit.cpp writes (docs/research/grenade-hand.md section "The rows"), a header of its own as kniferows.h
// is for the knife. Every number says where it comes from; a number not measured is OWED (kOwed below), and nothing runs from one: grenadedraw.h's hold is
// drawn only with every row it needs measured (HoldReady), the fingers closed onto the body only with the fit's rows (GripReady), the ring on the finger
// only with its own (RingReady).
//
// Where they come from (2026-12-16, all offline but the record itself):
//   - the M67's own mesh, its first LOD, read from the game's own files (gamesounds --mesh weapons/m67/m67_1p_mesh --out build\m67): kMesh,
//     kPulledColour, kPulledDepth;
//   - the game's own hold, recorded in the game (weapon.txt "grenadeprobe 3", "grenadethrow 0 50 14" twice: build\m67\record.txt, 114 frames): where the
//     game's own right hand holds the M67, and the ring's bone on the M67's with the pin in: kRingRest, and what every hold below starts from;
//   - tools\grenadefit on both meshes of the hands (the Marines' gloves, Dima's bare fingers in his cut gloves), the right and the left: kHold, kFingers,
//     kPinHand, kRingOnIndex, kContact. grenadefit with no word measures the rows here again, exactly, and grenadetest's q6 to q8 do wherever the dumps are.

#include "handpose.h"

namespace grenaderows {

struct Owed {
    const char* what;
    const char* from;
    bool measured;
};
constexpr Owed kOwed[] = {
    {"the M67's mesh: its body's middle and radius, the spoon's line, the pin's axis and straight length, the ring's hole (kMesh)",
     "gamesounds --mesh weapons/m67/m67_1p_mesh --out build\\m67 (only with the game not running), then tools\\grenadefit --game", true},
    {"the game's own hold: the M67's bone 0 on the game's right palm, bone 32, and its ring's bone on it (kRingRest)",
     "weapon.txt grenadeprobe 3 and grenadethrow 0 50 14 (build\\m67\\record.txt), then tools\\grenadefit --game", true},
    {"the seat and every finger and the thumb closed onto the body, either hand, both meshes (kHold, kFingers, kContact)",
     "tools\\grenadefit --fit right, left and upright (build\\mesh_13755_15051_*, build\\gamemesh\\arms1p_rus_mesh, build\\m67)", true},
    {"the ring on the pin hand's index, its last segment, and that index hooked (kRingOnIndex, kPinHand)", "tools\\grenadefit --ring", true},
    {"the left hand's hold: the M67 turned over or upright (kLeftInverted)", "tools\\grenadefit --look (both fitted, the ring's side looked at)", true},
};
constexpr int kOwedCount = static_cast<int>(sizeof(kOwed) / sizeof(kOwed[0]));
// The first row owed (nullptr: none).
constexpr const Owed* Missing() {
    for (const Owed& o : kOwed)
        if (!o.measured)
            return &o;
    return nullptr;
}
constexpr bool kMeshMeasured = kOwed[0].measured;
constexpr bool kHoldMeasured = kOwed[0].measured && kOwed[1].measured && kOwed[2].measured && kOwed[4].measured;
constexpr bool kRingMeasured = kOwed[3].measured;
// The hold can be drawn at all (the M67's mesh, the game's own hold, the seat and the fingers). Whether it is: grenades.txt "show" (grenade.h ShowOn).
constexpr bool HoldReady() { return kHoldMeasured; }
// The fingers closed onto it (the fit's own rows: no finger closed from a start value).
constexpr bool GripReady() { return kHoldMeasured; }
// The ring on the finger (else it's drawn with the body while the pin is in, and gone once it's out).
constexpr bool RingReady() { return kHoldMeasured && kRingMeasured; }

// ---- The mesh (kOwed[0]): the M67's first-person mesh in its own space, its bone 0's (metres; grenadefit --game). The body a ball of 34 mm (its neck
// under the fuze up to 4.5 mm off that), the fuze on its top (+y), the spoon down its +x side, the cotter pin through both along z, its eye at +z with
// the pull ring in it. Bone 0 is all of it but the ring, bone 1 the ring alone, in a space of its own 40 cm away (kRingRest).
struct Mesh {
    float centre[3];     // the body's middle
    float radius;        // its body's (the sphere it's taken as for the copy's bounces and the seat)
    float spoonFrom[3];  // the spoon's centre line, from its hinge at the fuze ...
    float spoonTo[3];    // ... to its end along the body
    float pinAxis[3];    // the pin's axis, out of the fuze (unit): the way the ring pulls it
    float pinLength;     // its straight length (m): how far it slides out before its far end is out of the fuze
    float ringCentre[3]; // the ring's hole's middle, the pin in
    float ringNormal[3]; // ... its normal (unit)
    float ringHole;      // the hole's radius (m)
    float fuzeAxis[3];   // the fuze's axis (unit), out of the body's top
};
constexpr Mesh kMesh = {{-0.00081f, -0.00539f, -0.00005f}, 0.0340f, {-0.0163f, 0.0510f, 0.0f}, {0.0385f, -0.0278f, 0.0f}, {0.0f, 0.0f, 1.0f}, 0.0225f,
                        {0.00973f, 0.05188f, 0.02183f}, {0.080f, -0.888f, 0.453f}, 0.0102f, {0.0f, 1.0f, 0.0f}};
// The ring's bone (1) on the body's (0) with the pin in, as the game draws it (the record: the mean of 10 frames of two throws, none further than 0.005 mm
// from it): its bone is never the body's own (drawn so, the ring is 40 cm off).
constexpr float kRingRest[12] = {0.989973f, 0.070417f, -0.122452f, 0.053948f, 0.140265f, -0.387589f, 0.911098f, -0.290390f, 0.016696f, -0.919139f, -0.393580f, 0.241398f};
// The cotter pin (bone 0's) and the ring (bone 1's) among the mesh's indices, one run of them in each of the M67's two draws (the colour's 7065 from 0, the
// depth pass's 7065 from 7065): what comes out together, drawn apart from the rest once the ring pulls (grenadedraw.h PartSpans).
struct Run {
    unsigned start, count;
};
constexpr Run kPulledColour = {12, 2316}, kPulledDepth = {8316, 2316};

// ---- The hold (kOwed[1], [2], [4]): the M67's bone 0 (its mesh) on the palm that holds it: the right's bone 32, the left's bone 1 (its bind space, at the
// glove's own width). Each seated by its own fit (grenadefit --fit), for both meshes of that hand at once, from where the game's own right hand holds it:
// the steady frames of its throw, 0.556 to 0.619 s after the key in both throws (kGameHold: 10 frames, none further than 0.061 mm from their mean, none
// turned from it). The game's own hand has the body up to 20 mm in it (grenadefit --game), so the seat brings it 15 to 16 mm out of the palm and the
// fingers close round it: the fuze by the thumb, the spoon under the heel of the hand, the ring out of the palm, towards the other hand.
// The left's two: the same hold in a left hand can't be the right's mirror image (the M67 isn't one), so it's either turned over (across its equator: the
// fuze by the little finger, the spoon still under the hand, the ring towards the free hand) or upright (across the spoon's plane: the fuze by the thumb,
// the ring behind the index's knuckle, away from the free hand). kLeftInverted false: upright, the owner's word of 2026-12-17 on the turned-over one
// ("He's holding the grenade upside down"); grenades.txt "lefthold inverted" turns it over (as left-handed throwers are taught: the ring towards the
// other hand, the spoon under the hand, as in the right).
constexpr float kGameHold[12] = {0.371672f, 0.408499f, 0.833660f, -0.520597f, 0.756417f, 0.387368f, -0.527047f, 1.055632f, -0.538231f, 0.826483f, -0.165022f, 0.227850f};
enum Grip { kRight, kLeft, kLeftUpright, kGrips };
enum Skin { kMarines, kDima, kSkins };
constexpr bool kLeftInverted = false;
constexpr float kHold[kGrips][12] = {
    {0.328208f, 0.498222f, 0.802530f, -0.511478f, 0.833650f, 0.246738f, -0.494113f, 1.040932f, -0.444193f, 0.831201f, -0.334361f, 0.226546f},  // the right
    {-0.550412f, 0.153417f, -0.820677f, 0.513667f, 0.783785f, -0.243687f, -0.571225f, 1.040768f, -0.287624f, -0.957643f, 0.013882f, 0.217424f},  // the left, turned over
    {-0.494796f, -0.409224f, 0.766625f, 0.511715f, 0.696918f, 0.340125f, 0.631364f, 1.043253f, -0.519118f, 0.846670f, 0.116903f, 0.225407f},  // the left, upright
};
// ---- The fingers (kOwed[2]): each hold's, for each mesh (Dima's bare fingers are thinner than the gloves: 2 mm at the tips), as handpose::JointPose in the
// left glove's layout (the right's flipped onto it: handpose::LeftToRight): each finger's knuckle, middle and last joint towards the palm (index ...
// little) and its turn at the knuckle towards the thumb (degrees); the thumb's spread, out, roll, base, knuckle and last. Fitted at the glove's own width
// with the fingers whole, as either hand is drawn by default (weapon.txt leftlikeright, freehands.txt rightwidth).
constexpr handpose::JointPose kFingers[kGrips][kSkins] = {
    {{{{43.9f, 25.8f, 21.5f}, {31.0f, 33.9f, 16.7f}, {33.1f, 34.1f, 22.2f}, {59.0f, 44.0f, 30.0f}}, {15.0f, -3.0f, -6.8f, -11.7f}, 0.7f, 33.5f, 14.9f, 11.2f, 20.4f, 24.2f},  // the right: the Marines'
     {{{40.9f, 28.6f, 22.4f}, {32.9f, 28.1f, 25.9f}, {33.4f, 35.0f, 32.2f}, {43.0f, 43.0f, 27.1f}}, {8.4f, 0.3f, -8.0f, -4.3f}, 8.5f, 41.4f, 21.3f, 16.4f, 20.7f, 22.2f}},  // ... Dima's
    {{{{38.5f, 29.7f, 24.3f}, {30.9f, 34.5f, 22.3f}, {31.6f, 38.6f, 28.3f}, {54.6f, 37.4f, 28.4f}}, {17.3f, -0.7f, -4.8f, -1.6f}, 9.4f, 39.9f, 28.6f, 7.0f, 22.5f, 25.7f},  // the left, turned over: the Marines'
     {{{40.9f, 32.6f, 18.5f}, {31.5f, 38.3f, 16.0f}, {32.6f, 42.9f, 19.8f}, {53.8f, 37.9f, 26.0f}}, {17.2f, -0.8f, -4.5f, -14.5f}, 8.8f, 48.7f, 29.5f, 4.1f, 28.4f, 26.9f}},  // ... Dima's
    {{{{38.9f, 34.7f, 20.2f}, {29.9f, 36.8f, 20.6f}, {31.7f, 39.3f, 28.3f}, {63.9f, 38.9f, 30.0f}}, {13.9f, -4.6f, -7.0f, -17.7f}, 15.7f, 40.9f, 23.1f, 12.9f, 22.9f, 27.1f},  // the left, upright: the Marines'
     {{{45.1f, 28.7f, 17.8f}, {31.1f, 39.1f, 14.3f}, {32.6f, 43.8f, 19.0f}, {53.5f, 50.7f, 30.3f}}, {15.7f, -2.9f, -6.5f, -22.3f}, 21.6f, 42.7f, 24.4f, 10.4f, 29.1f, 27.7f}},  // ... Dima's
};
// The hand as the M67 leaves it (grenadedraw.h HandAfter): the fitted fingers opened joint by joint onto an open hand, one for every hold and mesh: the
// fingers straight, a little back at the knuckles (bent at all, a body thrown along them went through their tips) and spread (the meshes' own straight
// fingers lie up to 10 mm in each other; spread less, the index was 4.5 mm in the middle and the little 3.8 in the ring), the thumb swung away from them,
// off the body's side.
constexpr handpose::JointPose kOpenHand = {{{-6.0f, 5.0f, 4.0f}, {-6.0f, 6.0f, 4.0f}, {-5.0f, 7.0f, 5.0f}, {-6.0f, 8.0f, 5.0f}}, {14.0f, 1.0f, -4.0f, -27.0f}, 30.0f, 25.0f, 10.0f, 0.0f, 4.0f, 6.0f};
// grip: 1 the fitted hold's own numbers, 0 the open hand's.
constexpr handpose::JointPose Opening(const handpose::JointPose& fitted, float grip) {
    if (grip >= 1.0f)
        return fitted;
    const float g = grip > 0.0f ? grip : 0.0f;
    const auto at = [g](float open, float held) { return open + (held - open) * g; };
    handpose::JointPose o = kOpenHand;
    for (int f = 0; f < 4; ++f) {
        for (int j = 0; j < 3; ++j)
            o.finger[f][j] = at(o.finger[f][j], fitted.finger[f][j]);
        o.fingerApart[f] = at(o.fingerApart[f], fitted.fingerApart[f]);
    }
    o.thumbSpread = at(o.thumbSpread, fitted.thumbSpread);
    o.thumbOut = at(o.thumbOut, fitted.thumbOut);
    o.thumbRoll = at(o.thumbRoll, fitted.thumbRoll);
    o.thumbBase = at(o.thumbBase, fitted.thumbBase);
    o.thumbKnuckle = at(o.thumbKnuckle, fitted.thumbKnuckle);
    o.thumbLast = at(o.thumbLast, fitted.thumbLast);
    return o;
}
// Which hold a hand has: side 1 the right, 0 the left; inverted: the left's M67 turned over (LeftInverted below).
constexpr Grip GripOf(int side, bool inverted) { return side == 1 ? kRight : inverted ? kLeft : kLeftUpright; }
// Whether the left's M67 is turned over: grenades.txt "lefthold" (want: grenade::Settings::leftHold, -1 no line, 0 mirror, 1 inverted).
constexpr bool LeftInverted(int want) { return want < 0 ? kLeftInverted : want == 1; }

// ---- The pin hand (kOwed[3]): its index hooked into the ring while it pulls and while the ring's on it (the index's numbers alone are read; its other
// fingers by PinHandCurl): the last segment across the way it pulls.
constexpr handpose::JointPose kPinHand = {{{25.0f, 65.0f, 40.0f}, {}, {}, {}}, {}, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
// ... those others closed beside it at least this far while it's hooked (0 straight, 1 a fist; hook: grenades::HookShare), however little the grip is squeezed.
// Measured on the meshes (2026-12-16), the finger in the ring in the fuze: open they go through the M67 and the hand that holds it (17 to 32 mm), half
// closed the middle one has the ring and the pin in it (2.6 at 0.4, 1.9 at 0.5, 1.6 at 0.6, 0.9 at 0.65); from 0.7 to a fist they're in none of them.
// And no further by itself: from 0.72 on the bare ends of Dima's fingers go into his own palm (4.5 mm; 10 at 0.76: tools\m67roundtest.cpp m18).
constexpr float kPinHandCurl = 0.7f;
constexpr float PinHandCurl(float curl, float hook) { return curl < kPinHandCurl ? curl + (kPinHandCurl - curl) * hook : curl; }
// ---- The pulled pin and ring on that index (kOwed[3]): the M67's mesh space (its pin and ring as they sit in the fuze) on the index's last segment, the
// left's bone 15, the right's bone 31 (its bind space), so the ring's hole is round the finger and the pin on its back. [0 the left, 1 the right][mesh].
// The hole is 20.4 mm across: Dima's bare finger goes through it 12 mm past its last joint; the Marines' gloved one, thicker than the hole there, by the
// end of its tip alone, 24 mm past that joint (further on, the ring would be more than 1 mm in the glove).
constexpr float kRingOnIndex[2][kSkins][12] = {
    {{0.489739f, 0.328260f, -0.807713f, 0.575682f, -0.158390f, -0.877503f, -0.452659f, 1.098754f, -0.857361f, 0.349619f, -0.377755f, 0.305335f},  // the left: the Marines'
     {0.619592f, 0.126386f, -0.774682f, 0.576483f, -0.314508f, -0.864286f, -0.392548f, 1.102469f, -0.719160f, 0.486863f, -0.495756f, 0.290114f}},  // ... Dima's
    {{0.509334f, -0.050892f, 0.859063f, -0.600194f, 0.291657f, -0.928963f, -0.227955f, 1.091113f, 0.809639f, 0.366656f, -0.458310f, 0.289477f},  // the right: the Marines'
     {0.598248f, -0.037086f, 0.800452f, -0.594070f, 0.403510f, -0.849091f, -0.340918f, 1.094764f, 0.692300f, 0.526944f, -0.493002f, 0.275052f}},  // ... Dima's
};

// ---- What the fit comes to, measured exactly (grenadefit with no word: the skin's points half a millimetre apart in the M67, the M67's in the hand, the
// spoon, fuze, pin and ring among them), mm: the deepest of any part of the hand, either way; each finger's middle and last part (the thumb's first) from
// the body at their nearest (- in it); the palm off it; the deepest the pin and ring are in the hand at rest and on their way out; a finger in another.
struct Contact {
    float deepest;
    float finger[5][2];  // [0 the thumb ... 4 the little finger][its middle part, its last]
    float palm;
    float pulled;
    float fingers;
};
constexpr Contact kContact[kGrips][kSkins] = {
    {{0.78f, {{-0.15f, -0.70f}, {-0.66f, -0.70f}, {-0.64f, -0.71f}, {-0.71f, -0.76f}, {-0.77f, -0.73f}}, 5.71f, 0.00f, 0.62f},  // the right: the Marines'
     {0.80f, {{-0.75f, -0.76f}, {-0.70f, -0.74f}, {-0.79f, -0.80f}, {-0.48f, -0.78f}, {-0.74f, -0.73f}}, 6.22f, 0.00f, 0.60f}},  // ... Dima's
    {{0.92f, {{-0.14f, -0.64f}, {-0.64f, -0.73f}, {-0.62f, -0.63f}, {-0.69f, -0.73f}, {-0.79f, -0.92f}}, 4.38f, 0.00f, 0.38f},  // the left, turned over: the Marines'
     {0.80f, {{-0.14f, -0.69f}, {-0.71f, -0.80f}, {-0.67f, -0.72f}, {-0.66f, -0.77f}, {-0.72f, -0.71f}}, 6.19f, 0.00f, 0.00f}},  // ... Dima's
    {{0.86f, {{-0.17f, -0.67f}, {-0.65f, -0.79f}, {-0.68f, -0.79f}, {-0.65f, -0.73f}, {-0.63f, -0.84f}}, 4.50f, 0.00f, 0.48f},  // the left, upright: the Marines'
     {0.88f, {{-0.18f, -0.70f}, {-0.62f, -0.75f}, {-0.63f, -0.76f}, {-0.68f, -0.81f}, {-0.88f, -0.25f}}, 6.50f, 0.00f, 0.00f}},  // ... Dima's
};
// The hold's rule (the owner's: no part deeper than 1.5 mm in what it holds, every touching finger really touching, the palm close behind, not flat on it).
constexpr float kDeepest = 1.5f;
constexpr bool GripTouches() {
    if (!kHoldMeasured)
        return true;  // (owed: nothing posed from it)
    for (int grip = 0; grip < kGrips; ++grip)
        for (int skin = 0; skin < kSkins; ++skin) {
            const Contact& c = kContact[grip][skin];
            if (c.deepest > kDeepest || c.pulled > kDeepest || c.fingers > kDeepest || c.palm < 2.0f || c.palm > 7.0f)
                return false;
            for (int f = 0; f < 5; ++f)
                for (int part = 0; part < 2; ++part)
                    if (c.finger[f][part] > 0.0f || c.finger[f][part] < -kDeepest)
                        return false;
        }
    return true;
}
static_assert(GripTouches(), "kContact: every finger's last two parts and the thumb's on the body, nothing deeper than 1.5 mm, the palm 2-7 mm off");

}  // namespace grenaderows
