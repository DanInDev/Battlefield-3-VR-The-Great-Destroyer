// Fitted by tools\magfit.cpp: y 0.063, slide 0.501, tilt 0, yaw 0. Each part's gap to the magazine in mm: palm 22.2; thumb 37.4 50.0 50.0; index 40.8 50.0 50.0; middle 22.0 36.7 42.3; ring 0.5 2.6 2.9; little -0.6 0.2 0.4.
// Fitted again on 2026-12-16 against the whole gun, not only the bolt's handle. Over the whole pull the little finger went 8.2 mm into the
// receiver's right side (6.3 on Dima's hand) and the palm 7.1 at its start, the handle stood 4.7 mm inside the little finger, the palm 2.9 in the
// PK-A at the pull's end, and the thumb went 9.7 mm into the index. Now the hand is 6 mm further to the gun's right, 7 higher and 5 further back,
// turned 3 degrees: its side stands beside the receiver, the little finger opened 12 degrees at its knuckle and the ring closed 13 at its middle
// joint round the handle, the thumb lying on the index's last joint. The hold as the game has it: over the top, the little finger and the ring
// hooked in front of the handle, the palm back. Measured on the drawn skin itself (points 1 mm apart over its triangles, not only their corners) and
// the other way round (the gun's surface inside the closed hand), with the Marines' glove and with Dima's hand, every mm of the 94 mm pull, the PK-A
// and the Kobra on the gun: nothing more than 1.2 mm into anything (the glove's softness is 1.5), the ring and the little finger at most 2.1 into
// each other's sides.
inline constexpr float kAks74uLeverHold[12] = {0.03830f, -0.61799f, 0.78525f, 0.18464f, -0.54548f, 0.64549f, 0.53460f, 0.75424f, -0.83725f, -0.44882f, -0.31238f, 0.33808f};
inline constexpr float kAks74uLeverFingers[handpose::kBones][12] = {
    {0.73883f, -0.64140f, 0.20671f, 0.81831f, 0.67259f, 0.68282f, -0.28527f, 0.05904f, 0.04183f, 0.34980f, 0.93589f, -0.40289f},
    {1.00000f, -0.00000f, 0.00000f, 0.00000f, -0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.97375f, -0.02928f, 0.22572f, -0.02268f, 0.18197f, 0.69581f, -0.69478f, 0.42443f, -0.13671f, 0.71763f, 0.68288f, -0.64254f},
    {-0.72761f, -0.13428f, -0.67273f, 1.24841f, -0.49130f, -0.58240f, 0.64764f, 1.77803f, -0.47875f, 0.80174f, 0.35778f, -0.42848f},
    {-0.63338f, -0.74415f, 0.21231f, 2.12184f, 0.51846f, -0.20439f, 0.83032f, 1.13556f, -0.57449f, 0.63598f, 0.51527f, -1.37813f},
    {-0.63338f, -0.74415f, 0.21231f, 2.12184f, 0.51846f, -0.20439f, 0.83032f, 1.13556f, -0.57449f, 0.63598f, 0.51527f, -1.37813f},
    {0.99611f, 0.06167f, -0.06299f, -0.05644f, -0.06481f, 0.99669f, -0.04903f, 0.04517f, 0.05976f, 0.05292f, 0.99681f, -0.08937f},
    {0.70080f, 0.69837f, -0.14540f, -0.56732f, -0.71178f, 0.67104f, -0.20754f, 0.79166f, -0.04737f, 0.24894f, 0.96736f, -0.23658f},
    {0.99753f, 0.03009f, -0.06338f, -0.02147f, -0.03141f, 0.99931f, -0.01992f, 0.02017f, 0.06274f, 0.02186f, 0.99779f, -0.05600f},
    {0.73509f, 0.63863f, -0.22759f, -0.50737f, -0.67258f, 0.72916f, -0.12632f, 0.68639f, 0.08528f, 0.24593f, 0.96553f, -0.30565f},
    {-0.54021f, -0.79419f, -0.27828f, 1.73606f, 0.28181f, -0.48232f, 0.82943f, 1.15433f, -0.79294f, 0.36964f, 0.48436f, 0.17850f},
    {0.68132f, 0.68312f, -0.26297f, -0.50951f, -0.71973f, 0.55968f, -0.41079f, 0.95822f, -0.13345f, 0.46914f, 0.87298f, -0.40171f},
    {0.99095f, 0.10519f, -0.08342f, -0.09910f, -0.10924f, 0.99297f, -0.04555f, 0.07174f, 0.07804f, 0.05426f, 0.99547f, -0.10007f},
    {0.64621f, 0.72423f, -0.24062f, -0.54127f, -0.76078f, 0.58646f, -0.27798f, 0.91773f, -0.06020f, 0.36269f, 0.92996f, -0.33901f},
    {0.97859f, 0.17332f, -0.11103f, -0.16434f, -0.17858f, 0.98314f, -0.03923f, 0.11806f, 0.10235f, 0.05822f, 0.99304f, -0.11705f},
    {-0.70163f, -0.03858f, -0.71149f, 1.14718f, -0.61965f, -0.45992f, 0.63600f, 1.69847f, -0.35177f, 0.88712f, 0.29879f, -0.55111f},
    {-0.40456f, 0.42435f, -0.81010f, 0.50808f, -0.89335f, -0.37286f, 0.25082f, 1.88851f, -0.19561f, 0.82516f, 0.52993f, -0.65962f},
    {0.99846f, 0.04156f, -0.03680f, -0.04236f, -0.04753f, 0.98252f, -0.17998f, 0.08370f, 0.02868f, 0.18146f, 0.98298f, -0.21443f},
    {0.99557f, 0.02033f, -0.09187f, -0.00485f, -0.01472f, 0.99801f, 0.06135f, -0.00231f, 0.09294f, -0.05973f, 0.99388f, 0.02245f},
    {-0.12575f, 0.63496f, -0.76225f, 0.12407f, -0.98972f, -0.02752f, 0.14035f, 1.59875f, 0.06814f, 0.77205f, 0.63190f, -0.76661f},
    {-0.60392f, 0.02293f, -0.79672f, 1.06205f, -0.58222f, -0.69534f, 0.42131f, 1.99476f, -0.54433f, 0.71831f, 0.43328f, -0.31741f},
    {-0.25619f, 0.63031f, -0.73286f, 0.20822f, -0.96457f, -0.21603f, 0.15140f, 1.78055f, -0.06289f, 0.74568f, 0.66333f, -0.67309f},
    {-0.70642f, 0.11697f, -0.69806f, 0.99683f, -0.63966f, -0.52768f, 0.55891f, 1.79900f, -0.30299f, 0.84134f, 0.44758f, -0.57076f},
};
