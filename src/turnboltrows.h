// The turn bolt guns whose bolt is worked by hand in play (turnbolt.h; hands_turnbolt.inl, skin_turnbolt.inl): one row each, found by the held gun's body.
// Each from the game's own bolt cycle after a shot, recorded on our server (allrec, the bolt's bone on the frame every 16 ms; build\<gun>live\<gun>_shot.bin):
// how far its handle turns up about the bore and how far the bolt comes back to its stop. In each the fired case (the rounds' draw's Wep_Physic1) rides the
// face and flies at the stop and the magazine's top round never moves, so as the M98B's (m98brows.h): what's chambered is out 1.2 cm short of the stop, a
// live round 7 mm short, the next round up 4 mm short. Their families' rows (turnbolts.h: the bones, the rest, the bore, the knob's ball, BoltActionTime)
// hold them (m98btest T3). Pure.
#pragma once
#include "jngrows.h"
#include "l96rows.h"
#include "m98brows.h"
#include "turnbolt.h"
#include "turnbolts.h"

namespace turnboltrows {

struct Row {
    const char* name;
    unsigned body;            // its body's index count (the held kind's bodyIndices)
    int frameBone, boltBone;  // in its body's draw and its depth pass alike
    int depthPhysic;          // (-1: none drawn) the round or case at the bolt's face in the depth pass (its body's four, the rounds, then it)
    unsigned roundsCount, roundsStart;
    int roundsPhysic;         // ... in the rounds' own draw (the rounds 0, it 1)
    float boltRest[3];        // the bolt's bone at rest on the frame, unturned
    float physicAt[12];       // the round at its face as the game poses it at rest on the frame (3x4, rows)
    float gameCycle;          // the game's own bolt cycle after a shot (s): it fires nothing till over
    float liftDegrees, travel;
    turnbolt::Gun gun;
};

constexpr float kRad = 3.14159265f / 180.0f;
constexpr turnbolt::Gun Make(float boreY, float kx, float ky, float kz, float liftDegrees, float travel) {
    return {{0.0f, boreY}, {kx, ky, kz}, liftDegrees * kRad, travel, travel - 0.012f, travel - 0.007f, travel - 0.004f, 0.08f};
}

inline constexpr Row kRows[] = {
    // The M98B: m98brows.h's own (66.6 degrees, 15.24 cm).
    {"M98B", m98brows::kBody, m98brows::kFrameBone, m98brows::kBoltBone, m98brows::kDepthPhysic, m98brows::kRoundsCount, m98brows::kRoundsStart,
     m98brows::kRoundsPhysic, {m98brows::kBoltRest[0], m98brows::kBoltRest[1], m98brows::kBoltRest[2]},
     {m98brows::kPhysicAt[0], m98brows::kPhysicAt[1], m98brows::kPhysicAt[2], m98brows::kPhysicAt[3], m98brows::kPhysicAt[4], m98brows::kPhysicAt[5],
      m98brows::kPhysicAt[6], m98brows::kPhysicAt[7], m98brows::kPhysicAt[8], m98brows::kPhysicAt[9], m98brows::kPhysicAt[10], m98brows::kPhysicAt[11]},
     m98brows::kGameCycle, m98brows::kLiftDegrees, m98brows::kTravel, m98brows::kBolt},
    // The M40A5 (build\m40a5live\m40a5_shot.bin, 2026-12-20): the bolt's origin swung from (-0.0006 -0.0366) to (-0.0748 0.0200), the two 7.77 cm from
    // the line it turns about at y 0.0411 (1.6 mm under the bore's 0.0427: the bolt's own axis), 73.8 degrees apart; the bolt back 8.30 cm (z 0.0336 to
    // -0.0494), the case flying at the stop (5.16 s). Not 90 (a Remington 700's two lugs, the family's guess): the game's own turn. Its knob the middle of
    // its ball; its round at the face unturned at (0.0002 -0.0946 0.4576).
    {"M40A5", 14127, 3, 1, 5, 552, 14127, 1, {-0.000625415f, -0.0365671f, 0.0335933f},
     {1.0f, 0.0f, 0.0f, 0.00018f, 0.0f, 1.0f, 0.0f, -0.09464f, 0.0f, 0.0f, 1.0f, 0.45755f}, 1.1f, 73.8f, 0.0830f,
     Make(0.0411f, -0.04385f, 0.00635f, 0.4110f, 73.8f, 0.0830f)},
    // The SV-98 (build\sv98live\sv98_shot.bin, 2026-12-20): up 56.4 degrees (its origin to (-0.0640 0.0072), 7.7 cm about the bore), back 10.27 cm (z 0.0059
    // to -0.0968), the case at the stop (4.98 s); its round at the face turned as the M98B's, at (-0.0644 -0.0454 0.5148).
    {"SV-98", 16866, 2, 1, 5, 678, 16866, 1, {0.0000355911f, -0.0270628f, 0.00585985f},
     {0.82189f, 0.56965f, 0.0f, -0.06443f, -0.56965f, 0.82189f, 0.0f, -0.04537f, 0.0f, 0.0f, 1.0f, 0.51476f}, 1.25f, 56.4f, 0.1027f,
     Make(0.0498f, -0.0416f, 0.02895f, 0.40015f, 56.4f, 0.1027f)},
    // The L96 and the JNG-90 (multiplayer's: no family row in turnbolts.h, whose numbers are the campaign's files'; build\l96live, build\jnglive, l96_shot.bin and
    // jng_shot.bin, 2026-12-23): the SV-98's animation, up 56.4 degrees and back 10.29 cm. The line each turns about MEASURED from its lifted place (the L96's
    // on its muzzle's height within 0.1 mm, the JNG-90's 1.4 mm under it). No round is drawn at either's face, in the hand or in the game: none to move
    // (roundsCount 0, depthPhysic -1). The game's own cycle: its data's BoltActionTime (bfvr.sync gundata bolt_time).
    {"L96", l96rows::kBody, l96rows::kFrameBone, l96rows::kHandleBone, -1, 0, 0, -1, {0.0f, -0.0127f, 0.0059f},
     {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f}, 1.38f, 56.4f, l96rows::kHandleTravel,
     Make(0.0642f, l96rows::kKnob[0], l96rows::kKnob[1], l96rows::kKnob[2], 56.4f, l96rows::kHandleTravel)},
    {"JNG-90", jngrows::kBody, jngrows::kFrameBone, jngrows::kHandleBone, -1, 0, 0, -1, {0.0008f, -0.0265f, -0.0917f},
     {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f}, 1.3f, 56.4f, jngrows::kHandleTravel,
     Make(0.0504f, jngrows::kKnob[0], jngrows::kKnob[1], jngrows::kKnob[2], 56.4f, jngrows::kHandleTravel)},
};

constexpr const Row* For(unsigned body) {
    for (const Row& r : kRows)
        if (r.body == body)
            return &r;
    return nullptr;
}

// Each row is its family's (turnbolts.h): the body, the bones, the rest, the bore (its bolt's own axis within 2 mm of it), the knob inside its ball, the game's own cycle, the rounds' draw.
constexpr bool RowsAreTheFamilys() {
    for (const Row& r : kRows) {
        const turnbolts::Bolt* b = nullptr;
        for (const turnbolts::Bolt& f : turnbolts::kBolts)
            if (f.body == r.body)
                b = &f;
        if (!b && r.roundsCount == 0 && r.depthPhysic < 0)
            continue;  // (one of multiplayer's alone: held to its recording by boxmagtest)
        if (!b || b->frameBone != r.frameBone || b->slideBone != r.boltBone || b->rounds != r.roundsCount || b->roundsStart != r.roundsStart ||
            b->slideRest[0] != r.boltRest[0] || b->slideRest[1] != r.boltRest[1] || b->slideRest[2] != r.boltRest[2] || b->bore[1] - r.gun.axis[1] > 0.002f || r.gun.axis[1] - b->bore[1] > 0.002f ||
            b->boltTime != r.gameCycle || r.gun.knob[0] < b->knobMin[0] || r.gun.knob[0] > b->knobMax[0] || r.gun.knob[1] < b->knobMin[1] ||
            r.gun.knob[1] > b->knobMax[1] || r.gun.knob[2] < b->knobMin[2] || r.gun.knob[2] > b->knobMax[2] || r.gun.travel != r.travel)
            return false;
    }
    return true;
}
static_assert(RowsAreTheFamilys(), "each turn bolt row is its family's (turnbolts.h)");

}  // namespace turnboltrows
