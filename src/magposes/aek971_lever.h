// Fitted by tools\magfit.cpp: y 0.073, slide 0.494, tilt 0, yaw 0. Each part's gap to the magazine in mm: palm 50.0; thumb 22.4 3.8 1.2; index 12.9 4.1 0.6; middle 25.8 17.3 19.2; ring 47.7 38.4 40.2; little 50.0 50.0 50.0.
// Fitted again on 2026-12-16 against the whole gun, not only the bolt's handle. The thumb had gone 13.2 mm through the receiver and out of its left
// side, the index 10.2, the middle finger 7.6 and the ring 4.0 into it over the pull; the handle stood 11.4 mm inside the index and 11.3 inside the
// thumb, the thumb and the index 13.1 into each other. Now the hand is 9 mm further to the gun's right, 1 higher and 4 further forward, turned 8
// degrees, and the thumb, opened 10 degrees at its base and 11 at its knuckle, points down behind the handle beside the receiver; the four fingers
// are bent as they were (6 degrees at most). The hold as the game has it on this gun: the palm to the gun's right side, the index's last part in
// front of the handle, the thumb behind it. Measured on the drawn skin itself (points 1 mm apart over its triangles, not only their corners) and the
// other way round (the gun's surface inside the closed hand), with the Marines' glove and with Dima's hand, every mm of the 92 mm pull: nothing more
// than 1.3 mm into anything (the glove's softness is 1.5), the fingers not into each other.
inline constexpr float kAek971LeverHold[12] = {-0.74537f, -0.45142f, 0.49056f, 0.26688f, -0.66517f, 0.55275f, -0.50201f, 1.25155f, -0.04453f, -0.70049f, -0.71227f, 0.60619f};
inline constexpr float kAek971LeverFingers[handpose::kBones][12] = {
    {0.99229f, -0.04361f, 0.11603f, 0.03413f, 0.06785f, 0.97446f, -0.21406f, 0.02854f, -0.10373f, 0.22028f, 0.96990f, -0.18917f},
    {1.00000f, 0.00000f, -0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, -0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.93395f, -0.31026f, -0.17740f, 0.42146f, 0.28605f, 0.94650f, -0.14941f, -0.04775f, 0.21427f, 0.08880f, 0.97273f, -0.19990f},
    {-0.47072f, -0.65574f, -0.59028f, 1.62893f, -0.35368f, -0.47268f, 0.80715f, 1.55398f, -0.80829f, 0.58870f, -0.00942f, 0.05639f},
    {0.95877f, 0.10677f, 0.26337f, -0.14102f, -0.08980f, 0.99308f, -0.07570f, 0.06563f, -0.26963f, 0.04893f, 0.96172f, 0.08854f},
    {0.98756f, -0.15432f, 0.03027f, 0.17436f, 0.15596f, 0.93632f, -0.31460f, 0.04255f, 0.02021f, 0.31541f, 0.94874f, -0.35547f},
    {1.00000f, 0.00006f, 0.00007f, -0.00011f, -0.00006f, 1.00000f, -0.00002f, -0.00001f, -0.00007f, 0.00002f, 1.00000f, -0.00001f},
    {0.48534f, 0.51531f, -0.70633f, -0.11320f, -0.85890f, 0.43209f, -0.27493f, 1.15391f, 0.16353f, 0.74010f, 0.65231f, -0.81337f},
    {1.00000f, 0.00012f, 0.00021f, -0.00023f, -0.00012f, 1.00000f, -0.00014f, 0.00007f, -0.00021f, 0.00014f, 1.00000f, -0.00009f},
    {0.51900f, 0.56380f, -0.64247f, -0.20243f, -0.82951f, 0.51361f, -0.21937f, 1.03186f, 0.20630f, 0.64679f, 0.73424f, -0.75447f},
    {-0.27484f, -0.93049f, -0.24218f, 1.70981f, 0.09988f, -0.27814f, 0.95534f, 1.01976f, -0.95629f, 0.23838f, 0.16938f, 0.48301f},
    {0.60559f, 0.49978f, -0.61925f, -0.18582f, -0.75676f, 0.60235f, -0.25393f, 0.90617f, 0.24610f, 0.62241f, 0.74299f, -0.75358f},
    {1.00000f, 0.00004f, 0.00007f, -0.00011f, -0.00004f, 1.00000f, -0.00007f, 0.00008f, -0.00007f, 0.00007f, 1.00000f, -0.00003f},
    {0.59854f, 0.48332f, -0.63888f, -0.16829f, -0.75940f, 0.59626f, -0.26037f, 0.91151f, 0.25510f, 0.64100f, 0.72391f, -0.77769f},
    {1.00000f, 0.00006f, 0.00003f, -0.00015f, -0.00006f, 1.00000f, 0.00000f, 0.00005f, -0.00003f, -0.00000f, 1.00000f, 0.00003f},
    {-0.55852f, -0.29955f, -0.77351f, 1.35376f, -0.57036f, -0.53839f, 0.62034f, 1.77577f, -0.60227f, 0.78765f, 0.12986f, -0.28676f},
    {-0.26537f, 0.06597f, -0.96188f, 0.84215f, -0.93336f, -0.26769f, 0.23914f, 1.81250f, -0.24172f, 0.96124f, 0.13261f, -0.69769f},
    {0.93950f, -0.34098f, -0.03283f, 0.41414f, 0.33276f, 0.93117f, -0.14898f, -0.05342f, 0.08137f, 0.12904f, 0.98829f, -0.18406f},
    {0.98296f, 0.08955f, -0.16052f, -0.06214f, -0.11139f, 0.98489f, -0.13266f, 0.09610f, 0.14622f, 0.14828f, 0.97807f, -0.23340f},
    {-0.49928f, -0.11249f, -0.85910f, 1.14830f, -0.71820f, -0.50092f, 0.48299f, 1.86081f, -0.48467f, 0.85815f, 0.16930f, -0.43932f},
    {-0.41092f, -0.10620f, -0.90546f, 1.11126f, -0.80921f, -0.41497f, 0.41590f, 1.84234f, -0.41991f, 0.90362f, 0.08458f, -0.50166f},
    {-0.47490f, -0.22748f, -0.85013f, 1.26088f, -0.63912f, -0.57493f, 0.51086f, 1.88633f, -0.60498f, 0.78594f, 0.12764f, -0.28320f},
    {-0.51130f, -0.47481f, -0.71633f, 1.50179f, -0.39921f, -0.60692f, 0.68723f, 1.72895f, -0.76106f, 0.63734f, 0.12077f, -0.03502f},
};
