// The Type 88's box's way off and on (handmag::BoxWay), its own empty reload's, the part along its rail only: off it slides 3.2 cm to the gun's left,
// level (free 2.8 cm along: past that the game's hand drops it, turning it 62 degrees; the last row carries the slide on to 10 cm, since a
// hand's pull counts only past handmag.cpp's kPullDead: at 3.2 cm it would never be free); on from 3.9 cm to the left, level (the game's hand brings it
// there turned over by up to 100 degrees: not wanted in a hand that holds it upright), pushed home in 0.14 s.
// Written by tools\boxway.cpp from build/type88live/t88_empty.bin: its box's way off (6450 to 6650 ms) and on (7600 to 8620 ms) in the gun's own reload, each row {how far along it
// (off: metres its grab point has come; on: seconds), the box on the gun's frame from its seat (3x4)}. Off: free 2.8 cm along (as given); on: from the frame at the moment given,
// 0.14 s, to the seat.
inline constexpr float kType88WayOff[9][13] = {
    {0.0000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.0020f, 1.00000f, -0.00000f, 0.00000f, 0.00197f, -0.00000f, 1.00000f, 0.00000f, -0.00016f, 0.00000f, -0.00000f, 1.00000f, 0.00014f},
    {0.0056f, 1.00000f, -0.00000f, -0.00000f, 0.00556f, -0.00000f, 1.00000f, -0.00000f, -0.00030f, -0.00000f, -0.00000f, 1.00000f, 0.00019f},
    {0.0094f, 1.00000f, -0.00000f, 0.00000f, 0.00934f, -0.00000f, 1.00000f, -0.00000f, -0.00044f, 0.00000f, -0.00000f, 1.00000f, 0.00024f},
    {0.0164f, 1.00000f, -0.00000f, 0.00000f, 0.01635f, -0.00000f, 1.00000f, 0.00000f, -0.00057f, 0.00000f, -0.00000f, 1.00000f, 0.00028f},
    {0.0232f, 1.00000f, -0.00000f, -0.00000f, 0.02318f, -0.00000f, 1.00000f, 0.00000f, -0.00070f, -0.00000f, -0.00000f, 1.00000f, 0.00032f},
    {0.0277f, 1.00000f, -0.00006f, 0.00004f, 0.02761f, 0.00006f, 1.00000f, 0.00003f, -0.00095f, -0.00004f, -0.00003f, 1.00000f, 0.00048f},
    {0.0316f, 1.00000f, -0.00013f, 0.00009f, 0.03145f, 0.00013f, 1.00000f, 0.00008f, -0.00122f, -0.00009f, -0.00008f, 1.00000f, 0.00066f},
    {0.10000f, 1.00000f, -0.00013f, 0.00009f, 0.09953f, 0.00013f, 1.00000f, 0.00008f, -0.00386f, -0.00009f, -0.00008f, 1.00000f, 0.00209f},  // (not recorded: the same way on, to 10 cm)
};
inline constexpr float kType88WayFree = 0.0277f;
inline constexpr float kType88WayOn[10][13] = {
    {0.0000f, 0.99977f, -0.02118f, 0.00309f, 0.03430f, 0.02115f, 0.99974f, 0.00838f, -0.00333f, -0.00326f, -0.00832f, 0.99996f, -0.00145f},
    {0.0157f, 1.00000f, 0.00093f, 0.00052f, 0.03639f, -0.00093f, 1.00000f, 0.00056f, -0.00049f, -0.00052f, -0.00057f, 1.00000f, -0.00066f},
    {0.0313f, 0.99999f, 0.00427f, -0.00007f, 0.03710f, -0.00427f, 0.99999f, 0.00097f, 0.00002f, 0.00007f, -0.00097f, 1.00000f, -0.00072f},
    {0.0470f, 0.99997f, 0.00760f, -0.00066f, 0.03781f, -0.00760f, 0.99997f, 0.00138f, 0.00053f, 0.00067f, -0.00137f, 1.00000f, -0.00077f},
    {0.0627f, 0.99994f, 0.01085f, -0.00123f, 0.03850f, -0.01084f, 0.99994f, 0.00177f, 0.00102f, 0.00125f, -0.00176f, 1.00000f, -0.00082f},
    {0.0783f, 0.99990f, 0.01409f, -0.00180f, 0.03919f, -0.01408f, 0.99990f, 0.00217f, 0.00152f, 0.00183f, -0.00215f, 1.00000f, -0.00087f},
    {0.0940f, 0.99993f, 0.01133f, -0.00151f, 0.03079f, -0.01133f, 0.99993f, 0.00177f, 0.00124f, 0.00153f, -0.00175f, 1.00000f, -0.00070f},
    {0.1097f, 0.99999f, 0.00473f, -0.00076f, 0.01304f, -0.00473f, 0.99999f, 0.00083f, 0.00053f, 0.00077f, -0.00083f, 1.00000f, -0.00033f},
    {0.1253f, 1.00000f, 0.00005f, -0.00019f, 0.00028f, -0.00005f, 1.00000f, 0.00015f, 0.00002f, 0.00019f, -0.00015f, 1.00000f, -0.00007f},
    {0.1410f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
};
