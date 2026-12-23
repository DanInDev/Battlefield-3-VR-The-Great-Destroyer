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
    {"M416", 3.5f, 0.012f},         // the HK416 D14.5RS
    {"M82A3", 14.0f, 0.114f},       // without its scope; .50 BMG
    // The expansions' guns and three more held by the shipped rows (gunshipped.h), 2026-12-23: approximate public figures.
    {"FAMAS", 3.6f, 0.012f},
    {"G53", 3.05f, 0.012f},
    {"L96", 6.5f, 0.025f},
    {"MG36", 3.6f, 0.012f},
    {"PP-19", 2.1f, 0.01f},
    {"QBB-95", 3.95f, 0.013f},
    {"QBU-88", 4.1f, 0.013f},
    {"QBZ-95B", 2.9f, 0.013f},
    {"MK3A1", 4.6f, 0.045f},
    {"M417", 4.2f, 0.024f},
    {"JNG-90", 6.4f, 0.024f},
    {"L86A2", 5.4f, 0.012f},
    {"LSAT", 4.2f, 0.0085f},
    {"M5K", 2.0f, 0.012f},
    {"MTAR-21", 2.95f, 0.012f},
    {"SPAS-12", 4.4f, 0.045f},
    {"AUG A3", 3.6f, 0.012f},
    {"SCAR-L", 3.3f, 0.012f},
    {"SKS", 3.85f, 0.0165f},
    {"93R", 1.12f, 0.012f},
    {"MP412 Rex", 0.9f, 0.016f},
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
