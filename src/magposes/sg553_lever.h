// Fitted by tools\magfit.cpp: y 0.071, slide 0.519, tilt 0, yaw 0. Each part's gap to the magazine in mm: palm 35.9; thumb 50.0 50.0 50.0; index 48.4 50.0 50.0; middle 29.7 32.6 43.1; ring 2.9 9.0 27.5; little 3.3 0.0 4.3.
// Fitted again on 2026-12-16 against the whole gun and its optics, not only the handle's knob. The fist had been laid over the gun's top: 31 mm of
// the optic in the palm and the wrist, 30 in the thumb and the ring, 28 to 29 in the other fingers. The knob stands only 13 mm past the receiver and
// the optics stand over it, so no palm goes over the top: the hand hangs from above beside the gun's right now, the back of the hand forward, and
// draws the knob back with its little finger hooked over it from the front, the ring finger behind the knob's rod, the middle finger and the index
// half closed, the thumb outside them. (The game never works this handle: there is no hand of its own to go by.) Measured on the drawn skin itself
// (points 1 mm apart over its triangles, not only their corners) and the other way round (the gun's surface inside the closed hand), with the
// Marines' glove and with Dima's hand, every mm of the 80 mm pull, the irons, the EoTech, the RX01 and the ACOG on the gun: nothing more than 1.3 mm
// into anything (the glove's softness is 1.5), the fingers not into each other.
inline constexpr float kSg553LeverHold[12] = {0.34376f, 0.08490f, 0.93521f, 0.07259f, -0.73370f, 0.64586f, 0.21106f, 0.88360f, -0.58610f, -0.75872f, 0.28431f, 0.06666f};
inline constexpr float kSg553LeverFingers[handpose::kBones][12] = {
    {0.77745f, -0.44545f, -0.44401f, 0.68378f, 0.18437f, 0.83636f, -0.51625f, 0.17260f, 0.60132f, 0.31950f, 0.73235f, -0.62090f},
    {1.00000f, 0.00000f, -0.00000f, 0.00000f, 0.00000f, 1.00000f, -0.00000f, 0.00000f, -0.00000f, -0.00000f, 1.00000f, 0.00000f},
    {0.60956f, -0.70903f, 0.35459f, 0.84364f, 0.61873f, 0.14587f, -0.77195f, 0.82165f, 0.49560f, 0.68994f, 0.52761f, -0.89413f},
    {-0.32849f, 0.52818f, -0.78301f, 0.35603f, -0.94420f, -0.20474f, 0.25802f, 1.73537f, -0.02404f, 0.82408f, 0.56596f, -0.76166f},
    {0.50040f, -0.73413f, -0.45896f, 1.15064f, 0.25093f, 0.63033f, -0.73465f, 0.40470f, 0.82863f, 0.25246f, 0.49964f, -0.62405f},
    {-0.35905f, -0.93159f, 0.05668f, 1.72634f, -0.09024f, -0.02579f, -0.99559f, 1.35544f, 0.92894f, -0.36258f, -0.07480f, 0.10642f},
    {0.99727f, 0.05176f, -0.05263f, -0.04769f, -0.05396f, 0.99769f, -0.04131f, 0.03719f, 0.05037f, 0.04404f, 0.99776f, -0.07477f},
    {0.43060f, 0.70948f, -0.55787f, -0.33363f, -0.90177f, 0.31271f, -0.29838f, 1.30803f, -0.03725f, 0.63155f, 0.77444f, -0.61302f},
    {0.99807f, 0.02516f, -0.05671f, -0.01738f, -0.02601f, 0.99956f, -0.01425f, 0.01615f, 0.05633f, 0.01569f, 0.99829f, -0.04591f},
    {0.59740f, 0.68392f, -0.41876f, -0.43627f, -0.80078f, 0.53688f, -0.26553f, 1.00020f, 0.04322f, 0.49396f, 0.86841f, -0.53137f},
    {-0.35305f, -0.82963f, -0.43250f, 1.68528f, 0.26186f, -0.53142f, 0.80562f, 1.23296f, -0.89822f, 0.17117f, 0.40486f, 0.43829f},
    {0.34187f, 0.47219f, -0.81251f, 0.02541f, -0.92616f, 0.02280f, -0.37644f, 1.64502f, -0.15923f, 0.88120f, 0.44511f, -0.73910f},
    {0.99271f, 0.09481f, -0.07443f, -0.08990f, -0.09807f, 0.99432f, -0.04144f, 0.06379f, 0.07008f, 0.04844f, 0.99636f, -0.08962f},
    {0.73151f, 0.67297f, -0.10953f, -0.55856f, -0.67443f, 0.69057f, -0.26127f, 0.75493f, -0.10019f, 0.26500f, 0.95903f, -0.21789f},
    {0.98580f, 0.14434f, -0.08575f, -0.13983f, -0.14792f, 0.98831f, -0.03692f, 0.09596f, 0.07942f, 0.04908f, 0.99563f, -0.09533f},
    {-0.69420f, -0.51012f, -0.50780f, 1.57056f, -0.15303f, -0.58478f, 0.79663f, 1.52651f, -0.70332f, 0.63072f, 0.32789f, -0.10820f},
    {-0.03606f, 0.71677f, -0.69637f, -0.03178f, -0.99933f, -0.02120f, 0.02992f, 1.62874f, 0.00668f, 0.69699f, 0.71705f, -0.68166f},
    {0.71140f, -0.45724f, -0.53369f, 0.75503f, 0.25915f, 0.87657f, -0.40554f, 0.09644f, 0.65326f, 0.15020f, 0.74210f, -0.43559f},
    {0.92706f, 0.06494f, -0.36925f, 0.02886f, -0.10394f, 0.99079f, -0.08672f, 0.07282f, 0.36022f, 0.11877f, 0.92528f, -0.29910f},
    {-0.45973f, 0.28836f, -0.83993f, 0.69237f, -0.83931f, -0.45012f, 0.30486f, 1.91970f, -0.29017f, 0.84513f, 0.44896f, -0.60525f},
    {-0.42536f, -0.12326f, -0.89659f, 1.11702f, -0.60649f, -0.69651f, 0.38348f, 2.02985f, -0.67176f, 0.70688f, 0.22151f, -0.20390f},
    {-0.58881f, 0.07775f, -0.80452f, 0.98394f, -0.67467f, -0.59543f, 0.43623f, 1.94511f, -0.44511f, 0.79965f, 0.40304f, -0.45929f},
    {-0.67089f, -0.61023f, -0.42135f, 1.63973f, -0.02044f, -0.55277f, 0.83309f, 1.40459f, -0.74128f, 0.56752f, 0.35837f, -0.03130f},
};
