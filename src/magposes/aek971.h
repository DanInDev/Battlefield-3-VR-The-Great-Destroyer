// Fitted by tools\magfit.cpp: y -0.087, slide 0.412, tilt 5, yaw 0. Each part's gap to the magazine in mm: palm 7.1; thumb 1.8 0.9 -0.3; index 13.5 0.9 0.5; middle 0.1 -0.3 -1.0; ring 1.2 2.1 0.3; little 0.1 1.3 1.0.
// Fitted again on 2026-12-16 (it was the AK-74M's hand, moved). The middle finger went 7.0 mm into the magazine's front edge, the ring 5.4, the
// index 3.6 and the little finger 1.7; on Dima's hand the middle 7.0, the ring 6.7, the little finger 3.2 and the thumb 2.3. Now the hand is turned
// 14 degrees where it is (2 mm moved); the index closed 10 degrees at its knuckle and straightened 15 at its last joint, the little finger and the
// ring opened 9 and 6 at their knuckles and closed at their last ones, the middle opened 8 and 7 at its outer two, and the four lie along the front
// edge again; the thumb lies higher on the right side. The hold as it was: the fist behind the magazine, the thumb across its right side, the four
// fingers round its front. Measured on the drawn skin itself (points 1 mm apart over its triangles, not only their corners) and the other way round
// (the gun's surface inside the closed hand), with the Marines' glove and with Dima's hand, the left and the mirrored right, every degree of the
// rock out and of the way in: nothing more than 1.3 mm into anything (the glove's softness is 1.5), the fingers not into each other.
inline constexpr float kAek971Hold[12] = {0.69126f, -0.37358f, 0.61855f, 0.21056f, 0.65758f, -0.02968f, -0.75280f, 1.36825f, 0.29959f, 0.92713f, 0.22514f, 0.17841f};
inline constexpr float kAek971Fingers[handpose::kBones][12] = {
    {0.82015f, 0.48358f, -0.30579f, -0.40112f, -0.54361f, 0.82531f, -0.15283f, 0.49697f, 0.17846f, 0.29157f, 0.93975f, -0.40780f},
    {1.00000f, -0.00000f, 0.00000f, 0.00000f, -0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {-0.32951f, -0.67393f, 0.66125f, 1.18062f, -0.73318f, -0.25862f, -0.62894f, 1.87672f, 0.59487f, -0.69205f, -0.40890f, 0.76247f},
    {-0.60132f, 0.44341f, -0.66468f, 0.59064f, -0.77540f, -0.52457f, 0.35154f, 1.92941f, -0.19279f, 0.72678f, 0.65926f, -0.58210f},
    {0.60382f, 0.78947f, 0.11016f, -0.70070f, -0.77688f, 0.61379f, -0.14043f, 0.85066f, -0.17848f, -0.00079f, 0.98394f, 0.09429f},
    {0.68615f, 0.72744f, -0.00478f, -0.65465f, -0.72164f, 0.67981f, -0.13072f, 0.74700f, -0.09184f, 0.09315f, 0.99141f, -0.05628f},
    {0.97860f, 0.13841f, -0.15228f, -0.11829f, -0.15579f, 0.98178f, -0.10880f, 0.11862f, 0.13444f, 0.13019f, 0.98233f, -0.21173f},
    {0.73352f, 0.67836f, -0.04211f, -0.60179f, -0.64324f, 0.67286f, -0.36537f, 0.77927f, -0.21952f, 0.29510f, 0.92991f, -0.18516f},
    {0.99273f, 0.07143f, -0.09687f, -0.05957f, -0.07948f, 0.99347f, -0.08190f, 0.06196f, 0.09039f, 0.08900f, 0.99192f, -0.14435f},
    {0.79798f, 0.58373f, -0.14997f, -0.50321f, -0.59931f, 0.74223f, -0.29986f, 0.66990f, -0.06373f, 0.32916f, 0.94212f, -0.31249f},
    {-0.65116f, 0.28923f, -0.70167f, 0.79097f, -0.69939f, -0.58768f, 0.40681f, 1.92374f, -0.29469f, 0.75564f, 0.58495f, -0.52876f},
    {0.71054f, 0.70303f, -0.02978f, -0.60400f, -0.65857f, 0.64950f, -0.38003f, 0.81599f, -0.24783f, 0.28964f, 0.92450f, -0.15890f},
    {0.98073f, 0.16600f, -0.10300f, -0.15848f, -0.17582f, 0.97983f, -0.09501f, 0.12887f, 0.08515f, 0.11129f, 0.99013f, -0.16652f},
    {0.78603f, 0.57173f, 0.23510f, -0.55646f, -0.49058f, 0.80831f, -0.32550f, 0.52927f, -0.37614f, 0.14053f, 0.91584f, 0.07615f},
    {0.94936f, 0.28654f, -0.12887f, -0.27232f, -0.30081f, 0.94738f, -0.10949f, 0.23266f, 0.09071f, 0.14271f, 0.98560f, -0.20386f},
    {0.41865f, 0.65882f, -0.62503f, -0.24205f, -0.88665f, 0.44541f, -0.12440f, 1.09597f, 0.19644f, 0.60626f, 0.77062f, -0.70524f},
    {0.46819f, 0.85577f, -0.22012f, -0.57211f, -0.87236f, 0.40799f, -0.26931f, 1.15943f, -0.14067f, 0.31812f, 0.93756f, -0.25196f},
    {0.16489f, -0.82767f, -0.53645f, 1.42996f, -0.60937f, 0.34218f, -0.71524f, 1.18166f, 0.77555f, 0.44483f, -0.44794f, -0.56070f},
    {0.80190f, -0.13178f, -0.58275f, 0.35108f, -0.12346f, 0.91777f, -0.37742f, 0.22477f, 0.58456f, 0.37461f, 0.71968f, -0.65120f},
    {0.39921f, 0.74325f, -0.53685f, -0.34458f, -0.91321f, 0.37449f, -0.16061f, 1.19981f, 0.08167f, 0.55437f, 0.82825f, -0.60295f},
    {0.15463f, 0.84339f, -0.51458f, -0.31032f, -0.97790f, 0.05648f, -0.20129f, 1.58116f, -0.14071f, 0.53433f, 0.83348f, -0.45609f},
    {0.21872f, 0.82401f, -0.52265f, -0.33502f, -0.97567f, 0.19273f, -0.10443f, 1.40866f, 0.01468f, 0.53278f, 0.84612f, -0.54885f},
    {-0.75554f, 0.05571f, -0.65273f, 1.07341f, -0.56934f, -0.54870f, 0.61218f, 1.73962f, -0.32406f, 0.83416f, 0.44628f, -0.55076f},
};
