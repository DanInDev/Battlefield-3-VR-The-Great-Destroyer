// The M60E4's belt, as the game's own empty reload has it (build\survey\M60_empty.bin, "allrec"): its FOUR bones (2832/0) on the frame (bone 5),
// numbered from the feed as the M240's (bone 0 across the tray, 3 into the box: handmag::BeltGun::pieces 4). The fifth row repeats the fourth (the
// tables are the five-bone guns' shape; BeltGun::pieceCount 4 never reads it). Hanging out of the fresh box: 4.000 s, the box seated (its last move
// at 3.984 s). Lying in the feed: 10.000 s, of its still stretch 6.1 to 13.9 s (within 3.0 mm).
inline constexpr float kM60BeltHanging[5][12] = {
    {0.96954f, 0.24495f, -0.00000f, 0.05394f, -0.24495f, 0.96954f, 0.00000f, 0.11077f, 0.00000f, 0.00000f, 1.00000f, 0.03101f},
    {0.96054f, 0.26341f, 0.08933f, 0.06560f, -0.26788f, 0.96253f, 0.04223f, 0.09477f, -0.07486f, -0.06449f, 0.99511f, 0.02869f},
    {0.97813f, 0.19672f, 0.06756f, 0.09111f, -0.19853f, 0.97987f, 0.02120f, 0.09445f, -0.06203f, -0.03415f, 0.99749f, 0.02827f},
    {0.99581f, 0.06159f, 0.06756f, 0.09167f, -0.06315f, 0.99778f, 0.02120f, 0.08063f, -0.06610f, -0.02538f, 0.99749f, 0.02853f},
    {0.99581f, 0.06159f, 0.06756f, 0.09167f, -0.06315f, 0.99778f, 0.02120f, 0.08063f, -0.06610f, -0.02538f, 0.99749f, 0.02853f},
};
inline constexpr float kM60BeltLaid[5][12] = {
    {1.00000f, 0.00000f, 0.00000f, 0.01957f, -0.00000f, 1.00000f, 0.00000f, 0.11455f, -0.00000f, 0.00000f, 1.00000f, 0.02313f},
    {0.99713f, -0.00537f, 0.07549f, 0.03358f, -0.00000f, 0.99748f, 0.07100f, 0.09941f, -0.07568f, -0.07080f, 0.99462f, 0.02058f},
    {0.99830f, -0.00393f, 0.05813f, 0.06370f, 0.00124f, 0.99894f, 0.04612f, 0.10573f, -0.05825f, -0.04597f, 0.99724f, 0.01970f},
    {0.99830f, -0.00393f, 0.05813f, 0.07774f, 0.00124f, 0.99894f, 0.04612f, 0.09302f, -0.05825f, -0.04597f, 0.99724f, 0.01947f},
    {0.99830f, -0.00393f, 0.05813f, 0.07774f, 0.00124f, 0.99894f, 0.04612f, 0.09302f, -0.05825f, -0.04597f, 0.99724f, 0.01947f},
};
