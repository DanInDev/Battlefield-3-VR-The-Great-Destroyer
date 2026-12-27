// Fitted by tools\magfit.cpp: y 0.017, slide 0.431, tilt 0, yaw 0. Each part's gap to the magazine in mm: palm 10.9; thumb 2.4 2.0 37.8; index 5.3 0.7 0.3; middle 15.5 15.2 14.9; ring 39.1 38.6 42.5; little 50.0 50.0 50.0.
// Fitted again on 2026-12-16 against the whole gun over the knobs' whole pull, not only the knob: the thumb had gone under the gun and, at the end
// of the pull, 17 mm into it, and no finger touched the knob (the index 6 mm off it). Now the index is hooked over the knob from its front, the
// other fingers closed beside it, the thumb along the gun's side under the knob. Still from the gun's left, the palm down and the fingers forward,
// as the game's own hand comes; turned 45 degrees, its middle 7 mm from where it was. Measured on the drawn skin itself (points 1 mm apart over its
// triangles, not only their corners) and the other way round (the gun's surface inside the closed hand), with the Marines' glove and with Dima's
// hand, the left and the mirrored right on its own knob, every mm of the 101 mm pull, the gun's own two sights, the EoTech and the RX01 on it:
// nothing more than 1.1 mm into anything (the glove's softness is 1.5), the fingers not into each other.
inline constexpr float kP90LeverHold[12] = {0.71953f, 0.58711f, 0.37093f, 0.31605f, -0.13882f, 0.64494f, -0.75152f, 1.42032f, -0.68045f, 0.48924f, 0.54556f, 0.01170f};
inline constexpr float kP90LeverFingers[handpose::kBones][12] = {
    {0.95480f, 0.02703f, 0.29601f, -0.05490f, -0.14358f, 0.91391f, 0.37966f, 0.10847f, -0.26027f, -0.40500f, 0.87649f, 0.60611f},
    {1.00000f, -0.00000f, 0.00000f, 0.00000f, -0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.94670f, 0.17258f, -0.27198f, -0.09284f, -0.31039f, 0.26308f, -0.91348f, 1.15072f, -0.08609f, 0.94921f, 0.30262f, -0.86589f},
    {-0.14687f, -0.08991f, -0.98506f, 0.95318f, -0.76719f, -0.61826f, 0.17082f, 2.08791f, -0.62438f, 0.78081f, 0.02182f, -0.25329f},
    {0.72752f, 0.23746f, 0.64368f, -0.23096f, -0.63547f, 0.58689f, 0.50174f, 0.70554f, -0.25863f, -0.77406f, 0.57787f, 1.06684f},
    {0.60187f, 0.25561f, 0.75658f, -0.20556f, -0.77437f, 0.41838f, 0.47467f, 0.96935f, -0.19520f, -0.87156f, 0.44975f, 1.16444f},
    {0.99228f, 0.03045f, 0.12024f, -0.05055f, -0.01470f, 0.99144f, -0.12972f, 0.03905f, -0.12316f, 0.12695f, 0.98423f, -0.07643f},
    {0.86901f, 0.39234f, -0.30149f, -0.28213f, -0.47801f, 0.82305f, -0.30675f, 0.53182f, 0.12779f, 0.41068f, 0.90278f, -0.49488f},
    {0.99653f, -0.00990f, 0.08263f, -0.00169f, 0.01285f, 0.99929f, -0.03526f, 0.00045f, -0.08222f, 0.03620f, 0.99596f, 0.00168f},
    {0.94506f, 0.27532f, -0.17625f, -0.22808f, -0.30164f, 0.94225f, -0.14554f, 0.26265f, 0.12599f, 0.19071f, 0.97353f, -0.27050f},
    {-0.18371f, -0.23166f, -0.95529f, 1.13413f, -0.69093f, -0.66083f, 0.29312f, 2.04846f, -0.69918f, 0.71389f, -0.03866f, -0.10227f},
    {0.77605f, 0.44754f, -0.44435f, -0.25987f, -0.61484f, 0.69374f, -0.37511f, 0.75603f, 0.14039f, 0.56431f, 0.81354f, -0.64591f},
    {0.99574f, 0.08207f, 0.04195f, -0.09634f, -0.07677f, 0.99035f, -0.11540f, 0.06937f, -0.05101f, 0.11169f, 0.99243f, -0.09710f},
    {0.78018f, 0.44902f, -0.43555f, -0.27228f, -0.61221f, 0.69108f, -0.38420f, 0.75212f, 0.12848f, 0.56639f, 0.81406f, -0.64362f},
    {0.97148f, 0.23667f, -0.01481f, -0.24630f, -0.23610f, 0.95952f, -0.15357f, 0.19235f, -0.02214f, 0.15269f, 0.98803f, -0.15652f},
    {-0.02999f, 0.29640f, -0.95459f, 0.51293f, -0.93228f, -0.35273f, -0.08022f, 1.97166f, -0.36048f, 0.88754f, 0.28690f, -0.54576f},
    {0.12239f, 0.29618f, -0.94726f, 0.38284f, -0.95121f, -0.23735f, -0.19712f, 1.88547f, -0.28321f, 0.92517f, 0.25269f, -0.65919f},
    {0.98455f, 0.17377f, -0.02172f, -0.17854f, -0.10738f, 0.50109f, -0.85871f, 0.77728f, -0.13834f, 0.84777f, 0.51201f, -0.78475f},
    {0.98350f, 0.15056f, 0.10028f, -0.17960f, -0.01176f, 0.60640f, -0.79507f, 0.59827f, -0.18052f, 0.78078f, 0.59817f, -0.70860f},
    {0.33531f, 0.53974f, -0.77217f, -0.00637f, -0.94079f, 0.14846f, -0.30475f, 1.51161f, -0.04985f, 0.82864f, 0.55756f, -0.73973f},
    {0.07860f, 0.23504f, -0.96880f, 0.49712f, -0.94701f, -0.28597f, -0.14621f, 1.92462f, -0.31141f, 0.92897f, 0.20011f, -0.61758f},
    {0.17322f, 0.40374f, -0.89833f, 0.26313f, -0.95893f, -0.13885f, -0.24732f, 1.81085f, -0.22458f, 0.90427f, 0.36311f, -0.67252f},
    {-0.16771f, -0.01194f, -0.98576f, 0.92197f, -0.77627f, -0.61476f, 0.13952f, 2.09321f, -0.60767f, 0.78862f, 0.09385f, -0.25182f},
};
