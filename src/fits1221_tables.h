#pragma once
// The list of fits1221.h: each table fitted again, by the table it stands in for. (Included by fits1221.h alone.) How each was made, and how deep the hands
// went before and after: docs/research/holdsweep-1221.md.

#include "fronthold.h"
#include "handmag.h"
#include "handpose.h"
#include "magposes.h"

namespace fits1221 {

namespace fitted {  // (the tables by the names of the ones they stand in for)
#include "magposes/f1221/an94.h"
#include "magposes/f1221/an94_lever.h"
#include "magposes/f1221/an94_lever_under.h"
#include "magposes/f1221/g3a3.h"
#include "magposes/f1221/g3a3_lever.h"
#include "magposes/f1221/kh2002.h"
#include "magposes/f1221/m16a4.h"
#include "magposes/f1221/m16a4_lever.h"
#include "magposes/f1221/m240.h"
#include "magposes/f1221/m240_lever_over.h"
#include "magposes/f1221/m240_lever_under.h"
#include "magposes/f1221/m240_lid.h"
#include "magposes/f1221/m249_lever_over.h"
#include "magposes/f1221/m249_lever_under.h"
#include "magposes/f1221/m4a1.h"
#include "magposes/f1221/m4a1_lever.h"
#include "magposes/f1221/mk11.h"
#include "magposes/f1221/mk11_lever.h"
#include "magposes/f1221/pkp_front.h"
#include "magposes/f1221/r870_front.h"
#include "magposes/f1221/rpk.h"
#include "magposes/f1221/rpk_lever_over.h"
#include "magposes/f1221/rpk_lever_under.h"
#include "magposes/f1221/saiga12k.h"
#include "magposes/f1221/saiga12k_lever.h"
#include "magposes/f1221/saiga12k_lever_under.h"
#include "magposes/f1221/scarh.h"
#include "magposes/f1221/scarh_front.h"
#include "magposes/f1221/ump45_front.h"
}  // namespace fitted

struct Swap {
    const float* was;            // the table it stands in for, by where it lies
    const float* hold;           // the gun's frame in the left glove's bind space, as that one
    const float (*fingers)[12];  // the glove's bones, as that one's
    float lidSlideMost = 0.0f;   // a lid's: how far along it from its back end this hand may go (handmag::BeltGun::lidSlideMost); 0: as it was
};

inline constexpr Swap kSwaps[] = {
    {magposes::kAn94Hold, fitted::kAn94Hold, fitted::kAn94Fingers},
    {magposes::kAn94LeverHold, fitted::kAn94LeverHold, fitted::kAn94LeverFingers},
    {magposes::kAn94LeverUnderHold, fitted::kAn94LeverUnderHold, fitted::kAn94LeverUnderFingers},
    {magposes::kG3a3Hold, fitted::kG3a3Hold, fitted::kG3a3Fingers},
    {magposes::kG3a3LeverHold, fitted::kG3a3LeverHold, fitted::kG3a3LeverFingers},
    {magposes::kKh2002Hold, fitted::kKh2002Hold, fitted::kKh2002Fingers},
    {magposes::kM16a4Hold, fitted::kM16a4Hold, fitted::kM16a4Fingers},
    {magposes::kM16a4LeverHold, fitted::kM16a4LeverHold, fitted::kM16a4LeverFingers},
    {magposes::kM240Hold, fitted::kM240Hold, fitted::kM240Fingers},
    {magposes::kM240LeverOverHold, fitted::kM240LeverOverHold, fitted::kM240LeverOverFingers},
    {magposes::kM240LeverUnderHold, fitted::kM240LeverUnderHold, fitted::kM240LeverUnderFingers},
    {magposes::kM240LidHold, fitted::kM240LidHold, fitted::kM240LidFingers, 0.09f},
    {magposes::kM249LeverOverHold, fitted::kM249LeverOverHold, fitted::kM249LeverOverFingers},
    {magposes::kM249LeverUnderHold, fitted::kM249LeverUnderHold, fitted::kM249LeverUnderFingers},
    {magposes::kM4a1Hold, fitted::kM4a1Hold, fitted::kM4a1Fingers},
    {magposes::kM4a1LeverHold, fitted::kM4a1LeverHold, fitted::kM4a1LeverFingers},
    {magposes::kMk11Hold, fitted::kMk11Hold, fitted::kMk11Fingers},
    {magposes::kMk11LeverHold, fitted::kMk11LeverHold, fitted::kMk11LeverFingers},
    {magposes::kRpkHold, fitted::kRpkHold, fitted::kRpkFingers},
    {magposes::kRpkLeverOverHold, fitted::kRpkLeverOverHold, fitted::kRpkLeverOverFingers},
    {magposes::kRpkLeverUnderHold, fitted::kRpkLeverUnderHold, fitted::kRpkLeverUnderFingers},
    {magposes::kSaiga12kHold, fitted::kSaiga12kHold, fitted::kSaiga12kFingers},
    {magposes::kSaiga12kLeverHold, fitted::kSaiga12kLeverHold, fitted::kSaiga12kLeverFingers},
    {magposes::kSaiga12kLeverUnderHold, fitted::kSaiga12kLeverUnderHold, fitted::kSaiga12kLeverUnderFingers},
};

// The SCAR-H's magazine, which had no hold of its own but the M416's moved onto it, 11 mm in the palm: the M16A4's fitted hand laid on this one (the look it had: the thumb along its side).
inline constexpr handmag::LeverHand kScarhMag{fitted::kScarHHold, fitted::kScarHFingers};

// The front hands (fronthold.h's rows, by the gun; given where that one's is: weapon.txt "fronthold"). The last number, how far a light grip opens the fingers: none
// where an opened one would go into the gun (the PKP's ring finger 4.5 mm, the SCAR-H's little finger 2.2 with 1: frontholdtest's H2 measures these too).
inline constexpr fronthold::Fitted kFronts[] = {
    fronthold::detail::Row("PKP", 23298, fitted::kPkpFrontHold, fitted::kPkpFrontFingers, 0.0f),
    fronthold::detail::Row("870 MCS", 12246, fitted::kR870FrontHold, fitted::kR870FrontFingers, 1.0f),
    fronthold::detail::Row("SCAR-H", 15030, fitted::kScarHFrontHold, fitted::kScarHFrontFingers, 0.0f),
    fronthold::detail::Row("UMP-45", 19314, fitted::kUmp45FrontHold, fitted::kUmp45FrontFingers, 0.0f),
};

}  // namespace fits1221
