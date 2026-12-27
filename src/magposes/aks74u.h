// Fitted by tools\magfit.cpp: y -0.109, slide 0.443, tilt 0, yaw 0. Each part's gap to the magazine in mm: palm 9.5; thumb 3.3 6.7 -0.7; index 15.5 6.9 -0.4; middle 1.2 3.2 -0.9; ring 0.6 1.6 4.1; little 1.8 -0.2 2.0.
// Made again on 2026-12-17 from the game's own hand. The table before (magfit grip on the same recording, 2026-11-18; refitted on 12-12 and twice on
// 12-16) had the fist behind the magazine and the thumb laid straight across its right side, its root turned 66 degrees from rest; the owner on
// 2026-12-17: "I don't like this one either, thumb looks really messed up". This is the game's own left hand at 3703 ms of its part-used reload
// (build\survey\AKS74u_partial_gloves.bin), taken on the magazine it carries: the game holds the magazine in that one grip from 2.70 s, when its hand
// takes the seated one, to 3.94 s, the old one rocked out from 2.75 s and the fresh one rocked home from 3.70 to 3.86 s. The palm on the magazine's
// left side, the four fingers round its front edge, the thumb up behind its back edge with its tip just round it on the right side: beside the
// magazine, not across it. Of it the owner said "I do like the thumb placement". As recorded, that hand is up to 15.1 mm into the magazine (the
// thumb's root 12.2 to 15.1 mm on the four hands, Dima's palm 14.1), so it was moved out of it and its fingers opened, the least that takes, on all
// four real hands at once: the palm's middle 20.3 mm further out to the gun's left, 8.1 higher and 16.6 further forward, the hand turned 9.7 degrees;
// the thumb's root bent 14.3 degrees more, swung 25 away from the fingers and rolled 18.1, its other two joints bent 2.2 and 1.1 more (the root now
// 49 degrees from rest, the game's 16); the index opened 5.6, 12.2 and 4.6 degrees at its three joints, the middle 28.6, 20.9 and 12.7, the ring 19.3
// at its knuckle (its other two as the game has them), the little finger 12.1, 6.5 and 3.0; each finger turned sideways 2.5 to 7.4 degrees. Measured
// on the drawn skin itself (points 1 mm apart over its triangles, not only their corners) and the other way round (the gun's surface inside the
// closed hand), with the Marines' glove and with Dima's hand, the left and the right (each right glove its own mesh, the table mirrored), the PK-A
// and the Kobra on the rail, every degree of the rock out and 40 steps of the way in: nothing more than 1.28 mm into anything (Dima's right middle
// finger's root, into the magazine; the glove's softness is 1.5); the fingers not into each other on the left hands and on them mirrored as the right
// (the right gloves' own meshes not measured for that); on Dima's left hand no bare finger more than 1.8 mm into his own glove (the little finger's
// middle part; the table before had the index's 3.1).
inline constexpr float kAks74uHold[12] = {0.69391f, -0.04148f, 0.71887f, 0.17248f, 0.71227f, -0.10702f, -0.69370f, 1.35105f, 0.10571f, 0.99339f, -0.04471f, 0.32894f};
inline constexpr float kAks74uFingers[handpose::kBones][12] = {
    {0.81284f, 0.55794f, 0.16731f, -0.55681f, -0.40305f, 0.74611f, -0.52997f, 0.57484f, -0.42052f, 0.36335f, 0.83135f, -0.16598f},
    {1.00000f, -0.00000f, -0.00000f, 0.00000f, -0.00000f, 1.00000f, 0.00000f, 0.00000f, -0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.55160f, -0.83381f, -0.02275f, 1.08891f, 0.45309f, 0.32241f, -0.83112f, 0.74487f, 0.70032f, 0.44814f, 0.55563f, -0.74653f},
    {-0.64624f, 0.29496f, -0.70382f, 0.74948f, -0.69334f, -0.61225f, 0.38004f, 1.97632f, -0.31882f, 0.73359f, 0.60017f, -0.51428f},
    {0.57161f, -0.07031f, 0.81751f, 0.30453f, 0.78296f, 0.34473f, -0.51781f, 0.48427f, -0.24541f, 0.93606f, 0.25210f, -1.77538f},
    {0.57161f, -0.07031f, 0.81751f, 0.30453f, 0.78296f, 0.34473f, -0.51781f, 0.48427f, -0.24541f, 0.93606f, 0.25210f, -1.77538f},
    {0.97860f, 0.13841f, -0.15228f, -0.11829f, -0.15579f, 0.98178f, -0.10880f, 0.11862f, 0.13445f, 0.13020f, 0.98233f, -0.21173f},
    {0.67040f, 0.72283f, -0.16755f, -0.58493f, -0.69888f, 0.53927f, -0.46984f, 0.98056f, -0.24926f, 0.43208f, 0.86670f, -0.30258f},
    {0.99273f, 0.07143f, -0.09687f, -0.05958f, -0.07948f, 0.99347f, -0.08190f, 0.06196f, 0.09039f, 0.08900f, 0.99192f, -0.14435f},
    {0.87144f, 0.48781f, -0.05140f, -0.46228f, -0.48115f, 0.82975f, -0.28284f, 0.50596f, -0.09533f, 0.27121f, 0.95779f, -0.23583f},
    {-0.73535f, 0.01934f, -0.67741f, 1.09175f, -0.49969f, -0.69072f, 0.52271f, 1.89282f, -0.45779f, 0.72286f, 0.51759f, -0.39433f},
    {0.46769f, 0.79918f, -0.37759f, -0.49598f, -0.85761f, 0.30688f, -0.41271f, 1.30349f, -0.21395f, 0.51684f, 0.82891f, -0.40178f},
    {0.98073f, 0.16600f, -0.10300f, -0.15848f, -0.17582f, 0.97983f, -0.09501f, 0.12887f, 0.08515f, 0.11129f, 0.99013f, -0.16652f},
    {0.50501f, 0.82260f, -0.26132f, -0.56990f, -0.81796f, 0.35949f, -0.44911f, 1.21953f, -0.27551f, 0.44056f, 0.85440f, -0.29043f},
    {0.94936f, 0.28654f, -0.12887f, -0.27232f, -0.30081f, 0.94738f, -0.10949f, 0.23266f, 0.09071f, 0.14271f, 0.98560f, -0.20386f},
    {-0.37355f, 0.43584f, -0.81885f, 0.50492f, -0.90808f, -0.35201f, 0.22690f, 1.85148f, -0.18934f, 0.82833f, 0.52727f, -0.65112f},
    {-0.09450f, 0.76048f, -0.64246f, -0.07402f, -0.96902f, -0.21817f, -0.11571f, 1.84225f, -0.22816f, 0.61163f, 0.75753f, -0.47680f},
    {0.53528f, -0.33078f, -0.77721f, 0.74624f, 0.10545f, 0.93911f, -0.32706f, 0.10222f, 0.83806f, 0.09311f, 0.53757f, -0.41896f},
    {0.69412f, 0.37654f, -0.61352f, -0.15953f, -0.19402f, 0.91860f, 0.34428f, 0.12195f, 0.69322f, -0.11994f, 0.71068f, -0.14832f},
    {0.23296f, 0.74742f, -0.62217f, -0.22634f, -0.97249f, 0.17780f, -0.15053f, 1.44055f, -0.00188f, 0.64013f, 0.76827f, -0.63010f},
    {-0.14781f, 0.67681f, -0.72117f, 0.07396f, -0.95555f, -0.28580f, -0.07237f, 1.90024f, -0.25509f, 0.67841f, 0.68897f, -0.51355f},
    {-0.31579f, 0.61221f, -0.72490f, 0.24382f, -0.91601f, -0.39592f, 0.06466f, 1.95358f, -0.24741f, 0.68443f, 0.68581f, -0.52307f},
    {-0.81868f, -0.23475f, -0.52407f, 1.36253f, -0.26073f, -0.66118f, 0.70346f, 1.66402f, -0.51165f, 0.71255f, 0.48008f, -0.33930f},
};
