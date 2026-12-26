// Fitted from the game's own hand on the seated magazine (F2000_partial_gloves.bin, 4.812 s), its fingers closed round it. Each part's gap to the magazine (tools\wholefit.cpp's own measure, the magazine alone) in mm: palm 4.6; thumb 2.4 2.2 -0.5; index 2.0 -1.5 -0.5; middle -1.5 1.0 1.0; ring -1.5 2.0 1.0; little 6.1 4.0 4.1.
// Fitted again on 2026-12-17 at the owner's word. Shown the hold before in six views he wrote "I hope you work on this one because it looks terrible
// hahaha": seen from the gun's left its fingers stuck out flat and straight forward under the gun instead of closing round the magazine, from the
// front they stood in a column with the thumb's tip out to the side, and the hand held only the magazine's top, pressed up under the stock like a
// card between finger pads. Of the three holds then drawn for him (this one, the magazine standing on an upturned palm, the game's own fist from its
// push home) he chose this one; of the palm-up one he said "even in the base hold it looks awkward and weird especially the thumb".
// The start is the game's own: the left hand as the tactical reload has it on the seated magazine before the pull
// (build\survey\F2000_partial_gloves.bin, on it from 4.703 to 4.906 s, taken at 4.812 s: the frames magfit's grip took), the palm on the magazine's
// left side, the thumb round its back edge, the fingers round its front. As recorded it goes into the magazine (the Marines' glove, its drawn skin,
// measured both ways round): the middle finger up to 10.3 mm, the ring 10.1, the index 7.3, the thumb 5.9, the palm 4.5; and the small loop under the
// gun in front of the magazine (the body's bone 3, Wep_Physic2) is 11.5 mm into the index's tip. Fitted from it on all four real hands (the Marines'
// left and right glove, Dima's left and right hand) over the magazine's whole recorded way off and on, the gun's own sight, the EoTech, the RX01 and
// the ACOG on it, no part more than 1.5 mm into anything, each finger asked onto a face of the magazine: the index's tip onto its front, the middle's
// first part onto its left side, the ring low along the left side, round the front edge and onto the right side, the little finger under the base,
// the thumb's tip onto the right side. Then the little finger closed by hand (its knuckle 8 degrees more, its middle joint 10, its last 5, swung 6 to
// its outer side), under the base beside the ring and not into it.
// From the game's own hand: the hand's middle 7.0 mm further to the gun's left, 2.5 up and 2.7 forward (7.9 mm), turned 12.1 degrees; its joints
// (knuckle, middle, last; degrees), the game's -> this: thumb 15 66 75 -> 20 93 66, index 5 33 56 -> 17 39 66, middle 24 71 41 -> 32 79 15, ring 30
// 70 51 -> 68 52 69, little 50 72 125 -> 104 36 64. From the hold before: the hand's middle 24.3 mm further forward, 6.4 lower and 3.3 further to the
// gun's left (25.4 mm), turned 10.0 degrees; the ring closed 34 degrees more at its knuckle and 36 at its last joint, the little finger 95 and 40,
// the thumb 29 more at its middle joint, the middle finger 25. The hand's middle (handmag's kHandInGlove) 60.0 mm from kGrab (68.7 before; the take's
// reach 90), its palm facing the gun's right as before.
// The hold: the palm on the magazine's left side; the index along it under the stock, round the front edge, its tip on the right side; the middle
// finger round the front edge below it; the ring under the base and up the right side; the little finger curled under the base without touching it
// (its last two parts 2.6 and 3.6 mm off it on the Marines' glove, 1.2 and 5.1 on Dima's hand); the thumb round the back edge under the stock and
// along the right side, as the game has it. The middle finger's last joint is nearly straight (15 degrees): seen from the front its tip passes the
// right side.
// Measured on the drawn skin itself (points 1 mm apart over its triangles, not only their corners) and the other way round (the gun's surface inside
// the closed hand), with the Marines' glove and with Dima's hand, the left and the mirrored right, every millimetre of the recorded way off and on
// (97 poses), the four sights on the gun: nothing more than 1.28 mm into anything (the glove's softness is 1.5; the index's middle part in the
// magazine's front edge, seated), the fingers not into each other; of the gun itself only the thumb's middle part 0.3 mm into the stock's underside
// behind the magazine and the index's outer parts 0.8 into the loop before it. The right gloves' own meshes (a right hand on the magazine, the gun in
// the left): at most 1.09 (the index's outer parts in the loop, the ring's middle part in the magazine). Dima's bare fingers in his own cut-off
// glove: the index's middle part 2.8 mm, the little finger's middle and last parts 2.5 and 1.9, the thumb's middle part 1.7 (the hold before: 2.8,
// 2.7, and the thumb's last part 2.0).
inline constexpr float kF2000Hold[12] = {0.69263f, -0.44308f, 0.56915f, 0.32060f, 0.71628f, 0.32973f, -0.61499f, 1.23954f, 0.08482f, 0.83364f, 0.54576f, 0.22689f};
inline constexpr float kF2000Fingers[handpose::kBones][12] = {
    {0.99479f, 0.01827f, -0.10030f, -0.00168f, 0.03582f, 0.85845f, 0.51164f, 0.05809f, 0.09545f, -0.51257f, 0.85333f, 0.54934f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, -0.00000f, 0.00000f, 0.00000f, -0.00000f, 1.00000f, 0.00000f},
    {-0.53769f, -0.83755f, 0.09704f, 1.60926f, 0.42532f, -0.36880f, -0.82649f, 1.49795f, 0.72801f, -0.40313f, 0.55451f, 0.16594f},
    {-0.71268f, -0.57413f, -0.40305f, 1.61800f, -0.10965f, -0.47632f, 0.87240f, 1.40953f, -0.69286f, 0.66594f, 0.27653f, -0.16123f},
    {0.89459f, 0.36513f, 0.25767f, -0.39693f, -0.43742f, 0.59737f, 0.67217f, 0.56560f, 0.09151f, -0.71403f, 0.69411f, 0.80269f},
    {0.94329f, 0.29112f, 0.15956f, -0.32304f, -0.32206f, 0.68587f, 0.65258f, 0.41084f, 0.08055f, -0.66696f, 0.74073f, 0.74804f},
    {0.99277f, 0.10463f, -0.05888f, -0.10354f, -0.11090f, 0.98706f, -0.11581f, 0.09089f, 0.04600f, 0.12150f, 0.99152f, -0.15823f},
    {0.89096f, 0.23237f, 0.39011f, -0.29092f, -0.10210f, 0.93966f, -0.32652f, 0.18662f, -0.44244f, 0.25109f, 0.86093f, 0.00103f},
    {0.99892f, 0.04646f, -0.00282f, -0.05117f, -0.04653f, 0.99527f, -0.08532f, 0.04384f, -0.00115f, 0.08536f, 0.99635f, -0.09465f},
    {0.97071f, 0.22737f, -0.07762f, -0.21518f, -0.23742f, 0.95732f, -0.16484f, 0.20893f, 0.03683f, 0.17844f, 0.98326f, -0.21422f},
    {-0.86643f, -0.15454f, -0.47477f, 1.30978f, -0.21645f, -0.74064f, 0.63609f, 1.74563f, -0.44993f, 0.65390f, 0.60827f, -0.34794f},
    {0.53146f, 0.82776f, -0.17988f, -0.59866f, -0.76624f, 0.37924f, -0.51869f, 1.19801f, -0.36113f, 0.41350f, 0.83582f, -0.20918f},
    {0.98526f, 0.15157f, -0.07933f, -0.14860f, -0.15899f, 0.98246f, -0.09744f, 0.11765f, 0.06317f, 0.10862f, 0.99207f, -0.15252f},
    {0.10570f, 0.65504f, -0.74817f, -0.06420f, -0.93421f, -0.19240f, -0.30042f, 1.85501f, -0.34073f, 0.73070f, 0.59159f, -0.50691f},
    {0.97230f, 0.18134f, -0.14744f, -0.16425f, -0.18587f, 0.98242f, -0.01747f, 0.11924f, 0.14168f, 0.04439f, 0.98892f, -0.12151f},
    {-0.19195f, 0.40366f, -0.89454f, 0.48563f, -0.95903f, -0.27066f, 0.08366f, 1.83926f, -0.20834f, 0.87396f, 0.43908f, -0.65495f},
    {-0.43487f, 0.35523f, -0.82747f, 0.58145f, -0.80785f, -0.55986f, 0.18421f, 2.06360f, -0.39782f, 0.74858f, 0.53044f, -0.47978f},
    {-0.23789f, -0.62410f, -0.74425f, 1.45528f, 0.26369f, 0.69597f, -0.66790f, 0.36699f, 0.93481f, -0.35513f, -0.00101f, 0.16131f},
    {0.95540f, 0.01093f, -0.29510f, 0.06430f, 0.04139f, 0.98449f, 0.17047f, -0.03987f, 0.29239f, -0.17508f, 0.94014f, 0.06120f},
    {0.67425f, 0.57301f, -0.46587f, -0.31233f, -0.72735f, 0.62448f, -0.28459f, 0.87103f, 0.12785f, 0.53074f, 0.83784f, -0.60157f},
    {-0.21185f, 0.75261f, -0.62346f, 0.01987f, -0.94101f, -0.32931f, -0.07777f, 1.93623f, -0.26384f, 0.57021f, 0.77798f, -0.41625f},
    {0.18172f, 0.87154f, -0.45541f, -0.33775f, -0.94569f, 0.02795f, -0.32386f, 1.63412f, -0.26952f, 0.48953f, 0.82929f, -0.34201f},
    {-0.00648f, 0.80155f, -0.59788f, -0.11408f, -0.97905f, -0.12677f, -0.15935f, 1.76544f, -0.20352f, 0.58432f, 0.78558f, -0.46659f},
};
