// The M1911's hands, the campaign's train M9's own (src/pistolposes.h; the owner, 2026-12-06: "have the same finger positions as the m9"). The two
// pistols share one rig and the arms' and gloves' bind space is one rest pose, so each M9 hand goes on this gun as it is: only where it sits is
// fitted (tools/magfit.cpp gripfrom ... asis <up> <forward> <across> keep: the hold moved on the frame, each finger kept as the M9 has it unless it
// would go through, then opened only as far as it must). Where every finger is the M9's, the rows (m1911rows.h) take pistolposes.h's own table.

// The carry, G2 (kOnPalmG2, kCarryG2: the index straight up the magazine's front, the thumb on its left, the other three round its right, the
// floorplate on the palm's far part; the owner's choice on the M9, 2026-10-31): 8 mm down and 10 mm forward on the frame. This magazine is deeper
// front to back than the M9's, so wherever it's held the M9's thumb and index tips go 4.5 to 6.5 mm into it: the index opened 13 degrees, the
// middle 4, the thumb 1; the ring and little fingers the M9's. The palm and every tip on it (-1.5 to 1.0 mm).
inline constexpr float kM1911Hold[12] = {-0.88827f, -0.45664f, -0.04954f, 0.48805f, 0.42497f, -0.85798f, 0.28857f, 0.98765f, -0.17427f, 0.23527f, 0.95618f, 0.19335f};
inline constexpr float kM1911Fingers[handpose::kBones][12] = {
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.11700f, -0.99242f, 0.03728f, 1.49816f, 0.39516f, 0.01209f, -0.91852f, 1.09120f, 0.91112f, 0.12220f, 0.39359f, -0.45585f},
    {-0.45746f, -0.35014f, -0.81738f, 1.36176f, -0.19155f, -0.85882f, 0.47510f, 1.93670f, -0.86834f, 0.37392f, 0.32581f, 0.23346f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.88193f, 0.37519f, -0.28538f, -0.27451f, -0.45457f, 0.83718f, -0.30414f, 0.50278f, 0.12479f, 0.39795f, 0.90888f, -0.48081f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.60488f, 0.53565f, -0.58923f, -0.22637f, -0.78909f, 0.50265f, -0.35309f, 1.05991f, 0.10704f, 0.67854f, 0.72672f, -0.73335f},
    {-0.15431f, 0.06497f, -0.98588f, 0.82129f, -0.75696f, -0.64906f, 0.07571f, 2.12643f, -0.63497f, 0.75796f, 0.14934f, -0.23338f},
    {0.83099f, 0.46785f, -0.30094f, -0.34341f, -0.55615f, 0.68687f, -0.46787f, 0.75026f, -0.01219f, 0.55616f, 0.83098f, -0.55498f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.65270f, 0.66813f, -0.35717f, -0.45011f, -0.69919f, 0.34971f, -0.62356f, 1.21357f, -0.29172f, 0.65673f, 0.69541f, -0.47955f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.68880f, 0.51235f, -0.51290f, -0.27030f, -0.71110f, 0.61516f, -0.34047f, 0.89259f, 0.14107f, 0.59924f, 0.78804f, -0.68533f},
    {-0.22843f, 0.26432f, -0.93698f, 0.61390f, -0.68446f, -0.72802f, -0.03850f, 2.21144f, -0.69232f, 0.63254f, 0.34722f, -0.14509f},
    {0.20105f, -0.91603f, -0.34703f, 1.47547f, 0.42987f, 0.40083f, -0.80903f, 0.61879f, 0.88021f, 0.01348f, 0.47437f, -0.34300f},
    {0.24383f, -0.82756f, -0.50564f, 1.39137f, 0.43044f, 0.55955f, -0.70824f, 0.41845f, 0.86905f, -0.04496f, 0.49264f, -0.27634f},
    {0.65729f, 0.52318f, -0.54246f, -0.25515f, -0.74245f, 0.57307f, -0.34692f, 0.95691f, 0.12937f, 0.63077f, 0.76511f, -0.70533f},
    {0.21120f, 0.45705f, -0.86400f, 0.16552f, -0.92508f, -0.19196f, -0.32768f, 1.85565f, -0.31562f, 0.86848f, 0.38227f, -0.59796f},
    {0.38233f, 0.50562f, -0.77342f, 0.00329f, -0.92112f, 0.14219f, -0.36238f, 1.52203f, -0.07326f, 0.85096f, 0.52010f, -0.74399f},
    {0.00764f, 0.25106f, -0.96794f, 0.54340f, -0.91869f, -0.38050f, -0.10595f, 1.99537f, -0.39490f, 0.89005f, 0.22774f, -0.51462f},
};

// The slide racked overhand, S1 (kSlidePalm inverted, kSlide: the palm on its top over the rear serrations, the fingers over its right side, the
// thumb down its left; the owner's "great" on the M9): 16 mm down, 28 mm forward and 14 mm to the gun's left onto this narrower, lower slide. Every
// finger the M9's (pistolposes::kSlide); the palm and every fingertip on the slide (-0.5 to 1.0 mm), the thumb's tip 14 mm off its side; nothing
// into the frame (bone 1) more than 0.5 mm.
inline constexpr float kM1911SlideHold[12] = {-0.70111f, 0.52516f, 0.48234f, 0.45459f, 0.55312f, 0.82744f, -0.09691f, 1.03485f, -0.45000f, 0.19884f, -0.87061f, 0.24382f};

// The magazine pushed in: the flat base, B (kOnPalmFlat, kFlat: the floorplate on the palm, the fingers up the grip; the game's own on the M9),
// 2 mm up and 8 mm to the gun's left: the palm on the floorplate (-0.5 mm), nothing into the magazine or the grip more than 0.5 mm. Then the push
// home, B2 (kOnPalmSeated, kSeated: the palm centred under the floorplate), 8 mm to the gun's left: the palm and the thumb's base 1.5 mm into it,
// nothing else in. Every finger the M9's (pistolposes::kFlat, kSeated). Both measured on the magazine seated with the frame (bones 0+1).
inline constexpr float kM1911FlatHold[12] = {-0.30836f, -0.88194f, 0.35651f, 0.43302f, 0.91568f, -0.37674f, -0.13998f, 1.04263f, 0.25776f, 0.28328f, 0.92375f, 0.20031f};
inline constexpr float kM1911PushHold[12] = {-0.42094f, -0.80780f, 0.41263f, 0.43464f, 0.83980f, -0.51899f, -0.15932f, 1.03623f, 0.34285f, 0.27946f, 0.89685f, 0.19697f};

// Its seated magazine taken by its floorplate, the 1.4 cm of it out of the grip: the hand upright under the grip, the thumb's tip on the floorplate's
// right side and the index's on its left, the other three curled out of the way (tools/magfit.cpp pinch 17: the tips 17.2 mm apart), the palm 6 cm
// to the gun's left: the left hand from its own side. Placed by hand on the frame (the pinch's point 5 mm under the floorplate's middle on the well's
// frame; scratchpad pinch.py, 2026-12-06): the thumb's tip 1.0 mm off the magazine and the index's 1.5 into it; 6.0 and -1.9 mm from the frame (the
// index's tip at the grip's bottom edge). handmag draws the hand so until the magazine's top is out of the well, then eases it into the carry above.
inline constexpr float kM1911PinchHold[12] = {0.98744f, 0.15801f, 0.00006f, 0.49993f, 0.04647f, -0.29002f, -0.95589f, 1.02625f, -0.15102f, 0.94389f, -0.29372f, 0.34682f};
inline constexpr float kM1911PinchFingers[handpose::kBones][12] = {
    {1.03005f, -0.01804f, -0.03205f, 0.01030f, -0.01804f, 1.01083f, 0.01924f, -0.00619f, -0.03205f, 0.01924f, 1.03417f, -0.01099f},
    {1.06010f, -0.03608f, -0.06409f, 0.02061f, -0.03608f, 1.02166f, 0.03847f, -0.01237f, -0.06409f, 0.03847f, 1.06834f, -0.02198f},
    {0.99502f, -0.09455f, -0.03136f, 0.11149f, 0.04731f, 0.72559f, -0.68650f, 0.41697f, 0.08766f, 0.68160f, 0.72645f, -0.75006f},
    {-0.22207f, -0.68123f, -0.63174f, 1.52850f, -0.14115f, -0.67842f, 0.69963f, 1.66796f, -0.91829f, 0.21292f, -0.06051f, 0.51469f},
    {1.03005f, -0.01804f, -0.03205f, 0.01030f, -0.01804f, 1.01083f, 0.01924f, -0.00619f, -0.03205f, 0.01924f, 1.03417f, -0.01099f},
    {1.03005f, -0.01804f, -0.03205f, 0.01030f, -0.01804f, 1.01083f, 0.01924f, -0.00619f, -0.03205f, 0.01924f, 1.03417f, -0.01099f},
    {1.06010f, -0.03608f, -0.06409f, 0.02061f, -0.03608f, 1.02166f, 0.03847f, -0.01237f, -0.06409f, 0.03847f, 1.06834f, -0.02198f},
    {0.68654f, 0.52057f, -0.41775f, -0.29288f, -0.64995f, 0.61062f, -0.42123f, 0.88632f, 0.15190f, 0.57348f, 0.72999f, -0.64371f},
    {1.06010f, -0.03608f, -0.06409f, 0.02061f, -0.03608f, 1.02166f, 0.03847f, -0.01237f, -0.06409f, 0.03847f, 1.06834f, -0.02198f},
    {0.80520f, 0.45605f, -0.25721f, -0.33308f, -0.49919f, 0.77793f, -0.34944f, 0.60220f, 0.15795f, 0.40413f, 0.82896f, -0.48276f},
    {-0.25037f, -0.55467f, -0.73540f, 1.44896f, -0.31724f, -0.72603f, 0.58389f, 1.82553f, -0.86477f, 0.36594f, -0.11321f, 0.36501f},
    {0.63115f, 0.50766f, -0.50505f, -0.22801f, -0.69961f, 0.52644f, -0.44956f, 0.99850f, 0.15278f, 0.65866f, 0.66135f, -0.72374f},
    {1.06010f, -0.03608f, -0.06409f, 0.02061f, -0.03608f, 1.02166f, 0.03847f, -0.01237f, -0.06409f, 0.03847f, 1.06834f, -0.02198f},
    {0.57065f, 0.52537f, -0.55752f, -0.20829f, -0.75621f, 0.44256f, -0.44940f, 1.11046f, 0.12243f, 0.70555f, 0.61600f, -0.75469f},
    {1.06010f, -0.03608f, -0.06409f, 0.02061f, -0.03608f, 1.02166f, 0.03847f, -0.01237f, -0.06409f, 0.03847f, 1.06834f, -0.02198f},
    {0.07786f, 0.46691f, -0.83571f, 0.22555f, -0.92956f, -0.21458f, -0.25759f, 1.87214f, -0.22879f, 0.84405f, 0.33268f, -0.59400f},
    {-0.20402f, -0.09069f, -0.92878f, 0.97163f, -0.71821f, -0.65289f, 0.16605f, 2.10681f, -0.59585f, 0.73156f, -0.04510f, -0.21998f},
    {0.99502f, -0.09455f, -0.03136f, 0.11149f, 0.04731f, 0.72559f, -0.68650f, 0.41697f, 0.08766f, 0.68160f, 0.72645f, -0.75006f},
    {0.99502f, -0.09455f, -0.03136f, 0.11149f, 0.04731f, 0.72559f, -0.68650f, 0.41697f, 0.08766f, 0.68160f, 0.72645f, -0.75006f},
    {0.35957f, 0.59014f, -0.66703f, -0.11490f, -0.89030f, 0.16984f, -0.39369f, 1.48261f, -0.02362f, 0.77419f, 0.52490f, -0.69328f},
    {-0.11776f, 0.05464f, -0.94567f, 0.79165f, -0.82426f, -0.53763f, 0.01581f, 2.07760f, -0.46678f, 0.82260f, 0.00330f, -0.37573f},
    {-0.03773f, 0.27839f, -0.91538f, 0.51104f, -0.89212f, -0.39784f, -0.13625f, 2.01793f, -0.34573f, 0.85846f, 0.16842f, -0.51125f},
    {-0.29736f, -0.26962f, -0.86932f, 1.22324f, -0.51775f, -0.75935f, 0.35783f, 2.03834f, -0.74856f, 0.56869f, -0.03290f, 0.08405f},
};
