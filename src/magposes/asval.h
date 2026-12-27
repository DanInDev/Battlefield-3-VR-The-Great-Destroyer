// Fitted by tools\magfit.cpp: y -0.111, slide 0.441, tilt 0, yaw 0. Each part's gap to the magazine in mm: palm 19.4; thumb 0.2 1.8 -0.9; index 2.8 -0.6 0.4; middle -0.1 -1.0 1.5; ring 0.8 2.6 5.4; little 2.2 1.4 2.5.
// Made again on 2026-12-17 from the game's own hand. The table before (magfit grip y -0.098, slide 0.425, tilt 2; refitted twice on 2026-12-16) had
// the thumb round the magazine's back edge and across its right side, thick as a sausage (64, 46 and 63 degrees from rest at its three joints), and
// the four fingertips stacked up the front edge like knobs: the look-over of 2026-12-17 found the fault the owner had turned down on the AKS-74u, and
// the owner on 2026-12-17 of this one: "Especially with the thumb placements". Of the AKS-74u's hand remade from the game's own that morning he said
// "it's looking a lot better. I do like the thumb placement", and his rule is that a hold that doesn't look right takes the game's own hand from that
// gun's reload. This is the game's own left hand at 5594 ms of its tactical reload (build\survey\ASVal_partial.bin, Comrades; the gloves' bones as
// tools\dimagloves makes them), taken on the magazine it carries: the hand takes the seated one at 4.59 s and keeps that grip while the old one comes
// out and the fresh one comes back (to 5.44 s); from 5.50 s it holds the fresh one 2 cm further up, on the hook 22.5 mm below its seat and tilted 3.2
// degrees, and pushes it home at 5.64 s. As recorded that hand is up to 27.1 mm into the magazine (the thumb's root 26.1 to 27.1 mm on the four hands,
// the palm 18.5 to 27.0, the index's knuckle up to 26.3: its fingers close round a thinner one; 24 to 28 at the other moments looked at, 5.30 to 5.64 s
// and in the empty reload), so it was moved out of it and its fingers opened, the least that takes, on all four real hands at once: the hand 24.3 mm
// further out to the gun's left, 22.2 lower and 5.0 further forward, turned 17.5 degrees (13.5, -5.6 and 9.5 about the gun's sideways, up and forward
// lines); the thumb bent 14.0 more at its root, swung 25.1 and rolled 1.4, opened 19.5 at its knuckle and bent 3.0 more at its tip (now 42, 13 and 48
// degrees from rest; the game's 14, 17 and 46); the index bent 11.8 more at its knuckle, opened 39.6 at its middle joint and bent 14.0 more at its last
// (44, 28 and 61; the game's 33, 66 and 47); the middle finger opened 34.6, 14.1 and 25.8 (43, 76 and 48; the game's 72, 90 and 73); the ring opened
// 21.1 and 25.2 at its first two and bent 21.0 more at its last (59, 18 and 73; the game's 78, 42 and 52); the little finger opened 9.9, 27.8 and 12.8
// (53, 21 and 33; the game's 60, 48 and 45); each finger turned sideways a little (the index -2.2 degrees, the middle -5.3, the ring -8.5, the little
// finger -9.6). So the palm is on the magazine's left side, the four fingers round its front edge (the ring's tip 4.5 to 5.7 mm off it) and the thumb
// up its back edge, its tip under the receiver: beside the magazine and not across it (as on the AKS-74u, the SG 553 and the G36C). Measured on the
// drawn skin itself (points 1 mm apart over its triangles, not only their corners) and the other way round (the gun's surface inside the closed hand),
// with the Marines' glove and with Dima's hand, the left and the right (each right glove its own mesh, the table mirrored; and the left glove mirrored
// as the right), the rail, the Kobra and its glass on the gun, every degree of the rock out and 40 steps of the way in: nothing more than 1.31 mm into
// anything (the magazine in Dima's left little finger's first part; the glove's softness is 1.5); the fingers not into each other by the project's own
// measure, on the Marines' left glove, their right glove's own mesh and Dima's left hand (the table before had the Marines' left middle and ring 1.0 mm
// into each other, the game's own hand their right's 1.6); on Dima's left hand no bare finger more than 3.6 mm into his own glove (the index's middle
// part, no last part past 1.5; the table before had the index's and the little finger's middle parts 2.6 in and its last 1.6).
inline constexpr float kAsValHold[12] = {0.72024f, 0.02658f, 0.69321f, 0.18720f, 0.69289f, 0.02140f, -0.72073f, 1.37264f, -0.03399f, 0.99942f, -0.00300f, 0.32163f};
inline constexpr float kAsValFingers[handpose::kBones][12] = {
    {0.74172f, 0.40561f, -0.53416f, -0.23710f, -0.66700f, 0.52965f, -0.52400f, 0.95073f, 0.07038f, 0.74495f, 0.66339f, -0.81633f},
    {1.00000f, -0.00000f, 0.00000f, 0.00000f, -0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.93702f, -0.32987f, -0.11477f, 0.37631f, 0.21462f, 0.80306f, -0.55591f, 0.27299f, 0.27555f, 0.49627f, 0.82328f, -0.64344f},
    {-0.27792f, 0.63183f, -0.72357f, 0.18796f, -0.94169f, -0.32794f, 0.07533f, 1.89196f, -0.18970f, 0.70231f, 0.68613f, -0.57769f},
    {0.68241f, 0.68086f, -0.26598f, -0.55849f, -0.68244f, 0.46306f, -0.56555f, 1.03988f, -0.26190f, 0.56745f, 0.78065f, -0.46725f},
    {0.74048f, 0.46206f, -0.48805f, -0.30718f, -0.67205f, 0.51651f, -0.53064f, 0.96910f, 0.00690f, 0.72092f, 0.69299f, -0.76194f},
    {0.97857f, 0.13856f, -0.15232f, -0.11844f, -0.15592f, 0.98178f, -0.10864f, 0.11866f, 0.13449f, 0.13007f, 0.98234f, -0.21161f},
    {0.74761f, 0.65519f, -0.10868f, -0.56831f, -0.61446f, 0.62025f, -0.48756f, 0.84966f, -0.25203f, 0.43129f, 0.86629f, -0.30006f},
    {0.99271f, 0.07163f, -0.09688f, -0.05979f, -0.07968f, 0.99345f, -0.08190f, 0.06208f, 0.09037f, 0.08902f, 0.99192f, -0.14437f},
    {0.72990f, 0.64359f, -0.23025f, -0.51187f, -0.67908f, 0.64434f, -0.35166f, 0.83339f, -0.07796f, 0.41304f, 0.90737f, -0.38810f},
    {-0.65520f, 0.10506f, -0.74811f, 0.98362f, -0.58639f, -0.69507f, 0.41596f, 1.96541f, -0.47630f, 0.71122f, 0.51701f, -0.36961f},
    {0.53315f, 0.75627f, -0.37922f, -0.48633f, -0.81483f, 0.33841f, -0.47067f, 1.25792f, -0.22762f, 0.55994f, 0.79666f, -0.43350f},
    {0.98075f, 0.16583f, -0.10306f, -0.15830f, -0.17567f, 0.97984f, -0.09514f, 0.12880f, 0.08521f, 0.11142f, 0.99011f, -0.16669f},
    {0.49814f, 0.81510f, -0.29572f, -0.55131f, -0.81685f, 0.32674f, -0.47539f, 1.25909f, -0.29087f, 0.47837f, 0.82858f, -0.31724f},
    {0.94934f, 0.28661f, -0.12890f, -0.27237f, -0.30087f, 0.94737f, -0.10937f, 0.23267f, 0.09077f, 0.14261f, 0.98561f, -0.20377f},
    {-0.47289f, 0.34409f, -0.81116f, 0.64892f, -0.84309f, -0.44422f, 0.30307f, 1.88787f, -0.25605f, 0.82721f, 0.50017f, -0.60625f},
    {0.20392f, 0.83615f, -0.50918f, -0.35713f, -0.95936f, 0.06705f, -0.27411f, 1.57110f, -0.19506f, 0.54438f, 0.81583f, -0.43967f},
    {0.87979f, 0.08533f, -0.46764f, 0.04266f, -0.01332f, 0.98780f, 0.15520f, -0.00896f, 0.47517f, -0.13032f, 0.87019f, -0.06526f},
    {0.75887f, 0.05248f, -0.64912f, 0.17902f, 0.07309f, 0.98359f, 0.16497f, -0.04678f, 0.64712f, -0.17264f, 0.74259f, -0.07280f},
    {0.37836f, 0.74558f, -0.54858f, -0.33694f, -0.92426f, 0.33686f, -0.17964f, 1.25150f, 0.05087f, 0.57500f, 0.81657f, -0.60803f},
    {0.27309f, 0.79055f, -0.54813f, -0.33043f, -0.94512f, 0.11425f, -0.30610f, 1.52836f, -0.17936f, 0.60164f, 0.77837f, -0.50078f},
    {-0.30024f, 0.59634f, -0.74447f, 0.26181f, -0.90900f, -0.41540f, 0.03386f, 1.97678f, -0.28906f, 0.68689f, 0.66679f, -0.49678f},
    {-0.75576f, -0.06523f, -0.65160f, 1.18927f, -0.44933f, -0.67219f, 0.58844f, 1.81626f, -0.47637f, 0.73750f, 0.47870f, -0.38673f},
};
