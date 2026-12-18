// The weights of the guns the mod holds by learned rows (gunlearn.cpp: no hand-made row, so no gunbodyfit recipe to carry them), by the name
// recoilguns.h gives each: its empty weight (no magazine, no optic) and one round's, public figures for the real gun each is drawn as. The learner's
// loose body takes them, with the game's magazine (recoilguns.h's MagazineCapacity), once the recoil names the gun in the hand (recoilrun.cpp), in
// place of its rifle-sized placeholder (3.5 kg, 30 rounds of 12 g). The hand-made rows carry their own (tools/gunbodyfit.cpp's recipes).
// tools/gunweightstest.cpp: every gun with no hand-made row has a line, each line names a gun in recoilguns.h, the figures within a gun's.

#pragma once

#include <cstring>

namespace gunweights {

struct Weight {
    const char* name;  // recoilguns.h Row::name
    float empty;       // kg, unloaded, no optic
    float round;       // kg, one cartridge (a shotgun's shell)
};

inline constexpr Weight kWeights[] = {
    {".44 Magnum", 1.5f, 0.023f},   // a .44 Magnum revolver of its 6.5-inch barrel (the Raging Bull's 1.5 kg); .44 Magnum about 23 g
    {"PP-2000", 1.4f, 0.012f},      // 9x19 mm
    {"PDW-R", 2.0f, 0.012f},        // Magpul's PDR (a prototype: its published 2.0 kg); 5.56 mm
    {"ACW-R", 3.2f, 0.012f},        // the ACR (Remington's, 14.5-inch: 3.2 kg)
    {"A-91", 1.8f, 0.012f},         // the A-91M; 5.56 mm
    {"L85A2", 3.8f, 0.012f},        // without its SUSAT
    {"M416", 3.5f, 0.012f},         // the HK416 D14.5RS
    {"Type 88", 6.0f, 0.013f},      // the QJY-88 on its bipod; 5.8x42 mm
    {"M60E4", 10.0f, 0.025f},       // 7.62 mm NATO, belted
    {"M27 IAR", 3.6f, 0.012f},
    {"USAS-12", 5.5f, 0.045f},      // 12 gauge
    {"DAO-12", 4.2f, 0.045f},       // the Armsel Striker
    {"M39 EMR", 6.6f, 0.025f},      // without its scope (7.5 kg with it); 7.62 mm NATO
    {"SVD", 4.3f, 0.022f},          // 7.62x54R
    {"M40A5", 6.6f, 0.025f},        // without its scope
    {"SV-98", 5.8f, 0.022f},        // without its scope; 7.62x54R
    {"M82A3", 14.0f, 0.114f},       // without its scope; .50 BMG
};

// By recoilguns.h's name; nullptr for a gun not listed (a hand-made row's: its own figures stand).
inline const Weight* Find(const char* name) {
    if (name)
        for (const Weight& w : kWeights)
            if (std::strcmp(w.name, name) == 0)
                return &w;
    return nullptr;
}

}  // namespace gunweights
