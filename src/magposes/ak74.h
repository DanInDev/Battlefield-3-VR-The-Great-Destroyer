// Fitted by tools\magfit.cpp: y -0.112, slide 0.450, tilt 0, yaw 0. Each part's gap to the magazine in mm: palm 8.3; thumb -0.5 1.0 0.1; index 4.6 -0.6 1.6; middle -0.3 1.7 0.7; ring 0.8 2.4 2.7; little 0.5 4.4 6.4.
// Made again on 2026-12-17 from the game's own hand. The table before (magfit grip y -0.102, slide 0.418, tilt 5; refitted twice on 2026-12-16) had
// the thumb bent round the magazine's back edge onto its right side in a lump (48, 76 and 82 degrees from rest at its three joints) and the four
// fingertips stacked up its right side: the look-over of 2026-12-17 found the fault the owner had turned down on the AKS-74u, and the owner on
// 2026-12-17 of this one: every finger and the thumb wrong, "very awkward. It's not fitted properly". Of the AKS-74u's hand remade from the game's own
// that morning he said "it's looking a lot better. I do like the thumb placement", and his rule is that a hold that doesn't look right takes the game's
// own hand from that gun's reload. This is the game's own left hand at 4609 ms of its part-used reload (build\survey\AK74M_partial.bin, Rock and a Hard
// Place, the Marines' gloves), taken on the magazine it carries: the game holds the magazine in that one grip from 4.50 s, when its hand takes the
// seated one, to 5.86 s (the rock out from 4.55 s, home again at 5.75 s), its four fingers within 4 degrees all along; its thumb lies straight (9, 14
// and 8 degrees from rest) from 4.53 to 4.64 s, later hooks across the magazine's right side (12, 39 and 55 by the gun) and once home stands at its
// back edge with the tip bent 46 degrees. Taken where it's straight: the palm on the magazine's left side, the four fingers round its front edge, the
// thumb up its back edge. As recorded that hand is up to 26.5 mm into the magazine (the thumb's root 25.9 to 26.5 mm on the four hands, the palm 15.3
// to 25.6, the index's knuckle up to 25.7), so it was moved out of it and its fingers opened, the least that takes with the thumb kept as the game has
// it (its five numbers not touched), on all four real hands at once: the hand 21.4 mm further out to the gun's left, 12.7 higher and 2.3 further
// forward, turned 19.4 degrees (14.5, -12.5 and -3.2 about the gun's sideways, up and forward lines); the index bent 20.5 degrees more at its knuckle,
// opened 64.8 at its middle joint and bent 9.1 more at its last (now 55, 11 and 56 degrees from rest; the game's 36, 66 and 47); the middle finger
// opened 29.3, 35.0 and 6.6 (52, 56 and 67; the game's 76, 90 and 73); the ring opened 25.2 at its knuckle, bent 6.8 more at its middle joint and
// opened 1.4 at its last (59, 49 and 51; the game's 82, 42 and 52); the little finger opened 21.8 and 1.9 at its first two, its last as the game has it
// (46, 46 and 45; the game's 64, 48 and 45); each finger turned sideways a little (the index 7.8 degrees, the middle 6.8, the ring -4.5, the little
// finger -7.9). So the thumb stands straight up the magazine's back edge on the palm's side, its tip by the receiver, beside the magazine and not
// across it (as on the SG 553 and the AKS-74u), and the fingertips lie round the front edge on its right side. Measured on the drawn skin itself
// (points 1 mm apart over its triangles, not only their corners) and the other way round (the gun's surface inside the closed hand), with the Marines'
// glove and with Dima's hand, the left and the right (each right glove its own mesh, the table mirrored; and the left glove mirrored as the right),
// every sight and rail the campaign puts on it standing on its own socket at once (the Kobra, the PK-A, the PK-AS, the PSO-1, the IRNV, the sight rail
// and both side rails) and the Kobra where its place was estimated before, every degree of the rock out and 40 steps of the way in: nothing more than
// 1.17 mm into anything (the Marines' right index's middle part, into the magazine; the glove's softness is 1.5); the fingers not into each other by
// the project's own measure, on the Marines' left glove, their right glove's own mesh and Dima's left hand (the game's own hand has the Marines' left
// thumb and middle finger 1.6 mm into each other); on Dima's left hand no bare finger more than 2.8 mm into his own glove (the index's middle part; the
// little finger's 2.0; the table before had the little finger's last part 2.7 in, the game's own hand the middle finger's 3.4).
inline constexpr float kAk74Hold[12] = {0.62500f, -0.21601f, 0.75014f, 0.13920f, 0.75828f, -0.06023f, -0.64913f, 1.33927f, 0.18540f, 0.97452f, 0.12616f, 0.24874f};
inline constexpr float kAk74Fingers[handpose::kBones][12] = {
    {0.83733f, 0.38876f, -0.38436f, -0.29098f, -0.50456f, 0.82021f, -0.26958f, 0.50159f, 0.21046f, 0.41966f, 0.88294f, -0.55846f},
    {1.00000f, -0.00000f, 0.00000f, 0.00000f, -0.00000f, 1.00000f, -0.00000f, 0.00000f, 0.00000f, -0.00000f, 1.00000f, 0.00000f},
    {0.93320f, 0.24945f, -0.25866f, -0.19528f, -0.17067f, 0.94112f, 0.29183f, 0.07661f, 0.31622f, -0.22820f, 0.92083f, 0.11787f},
    {-0.66017f, 0.26480f, -0.70290f, 0.79206f, -0.67582f, -0.61780f, 0.40199f, 1.96525f, -0.32781f, 0.74041f, 0.58680f, -0.51156f},
    {0.78932f, 0.58399f, -0.18955f, -0.51665f, -0.61398f, 0.75241f, -0.23855f, 0.62823f, 0.00331f, 0.30467f, 0.95245f, -0.33541f},
    {0.83465f, 0.26308f, -0.48388f, -0.13282f, -0.44028f, 0.84654f, -0.29920f, 0.44410f, 0.33092f, 0.46277f, 0.82240f, -0.65839f},
    {0.97862f, 0.13840f, -0.15213f, -0.11832f, -0.15575f, 0.98179f, -0.10872f, 0.11857f, 0.13431f, 0.13009f, 0.98236f, -0.21156f},
    {0.55700f, 0.81914f, -0.13695f, -0.63457f, -0.80076f, 0.48596f, -0.35018f, 1.06674f, -0.22029f, 0.30471f, 0.92662f, -0.19447f},
    {0.99273f, 0.07153f, -0.09678f, -0.05969f, -0.07956f, 0.99346f, -0.08188f, 0.06201f, 0.09029f, 0.08898f, 0.99193f, -0.14429f},
    {0.53563f, 0.73763f, -0.41111f, -0.46510f, -0.84201f, 0.50355f, -0.19354f, 1.03582f, 0.06426f, 0.44982f, 0.89081f, -0.50101f},
    {-0.75000f, -0.03323f, -0.66059f, 1.15080f, -0.45626f, -0.69709f, 0.55308f, 1.86743f, -0.47887f, 0.71621f, 0.50766f, -0.37266f},
    {0.48949f, 0.79591f, -0.35627f, -0.50954f, -0.84690f, 0.33657f, -0.41168f, 1.26545f, -0.20775f, 0.50324f, 0.83881f, -0.39282f},
    {0.98072f, 0.16602f, -0.10303f, -0.15851f, -0.17585f, 0.97983f, -0.09494f, 0.12887f, 0.08518f, 0.11123f, 0.99014f, -0.16648f},
    {0.57115f, 0.79682f, -0.19716f, -0.59230f, -0.77631f, 0.44630f, -0.44516f, 1.10218f, -0.26672f, 0.40730f, 0.87349f, -0.26345f},
    {0.94943f, 0.28632f, -0.12884f, -0.27211f, -0.30057f, 0.94747f, -0.10933f, 0.23240f, 0.09077f, 0.14253f, 0.98562f, -0.20368f},
    {-0.32640f, 0.48348f, -0.81222f, 0.41028f, -0.94414f, -0.12539f, 0.30478f, 1.61404f, 0.04551f, 0.86633f, 0.49740f, -0.81162f},
    {-0.07614f, 0.76440f, -0.64022f, -0.08635f, -0.97361f, -0.19555f, -0.11769f, 1.82052f, -0.21515f, 0.61436f, 0.75912f, -0.48630f},
    {0.95283f, 0.18835f, -0.23798f, -0.14327f, -0.15453f, 0.97596f, 0.15372f, 0.06741f, 0.26121f, -0.10970f, 0.95903f, 0.00433f},
    {0.98842f, -0.00282f, -0.15170f, 0.03489f, 0.00197f, 0.99998f, -0.00572f, 0.00004f, 0.15171f, 0.00536f, 0.98841f, -0.07829f},
    {0.48182f, 0.73269f, -0.48064f, -0.41043f, -0.84039f, 0.54172f, -0.01664f, 0.94541f, 0.24818f, 0.41194f, 0.87676f, -0.55916f},
    {-0.21254f, 0.62969f, -0.74721f, 0.16843f, -0.93718f, -0.34781f, -0.02654f, 1.94334f, -0.27660f, 0.69463f, 0.66406f, -0.51137f},
    {-0.24395f, 0.75749f, -0.60555f, 0.01254f, -0.96886f, -0.21776f, 0.11789f, 1.78425f, -0.04257f, 0.61545f, 0.78703f, -0.58840f},
    {-0.87714f, -0.12671f, -0.46321f, 1.26357f, -0.32535f, -0.55266f, 0.76727f, 1.57131f, -0.35322f, 0.82371f, 0.44354f, -0.52571f},
};
