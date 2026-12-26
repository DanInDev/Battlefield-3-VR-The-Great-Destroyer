// Fitted by tools\magfit.cpp: y 0.070, slide 0.596, tilt 0, yaw 0. Each part's gap to the magazine in mm: palm 13.2; thumb 42.5 50.0 50.0; index 50.0 50.0 50.0; middle 33.7 50.0 50.0; ring 12.4 27.2 22.2; little -0.1 5.8 5.2.
// Fitted again on 2026-12-16 against the whole gun, not only the bolt's handle. The little finger had gone 10.3 mm into the rail on the gun's side
// over the whole pull (8.2 on Dima's hand, his palm 2.0 into the frame), the handle stood 2.3 mm in his little finger, and the ring and the little
// finger 3.3 into each other. Now the hand is 28 mm higher, turned 17 degrees, so the little finger passes over the gun's top edge and not through
// its side; the ring opened 10 degrees at its knuckle, the little finger closed 6, the others bent as they were. The hold as the game has it on this
// gun: the open hand, the palm back, the handle's knob behind the little finger's knuckle at the palm's edge. Measured on the drawn skin itself
// (points 1 mm apart over its triangles, not only their corners) and the other way round (the gun's surface inside the closed hand), with the
// Marines' glove and with Dima's hand, every mm of the 83 mm pull, the holographic sight on the gun: nothing more than 1.3 mm into anything (the
// glove's softness is 1.5), the ring and the little finger at most 2.3 into each other's sides.
inline constexpr float kUmp45LeverHold[12] = {-0.66484f, -0.04648f, 0.74554f, 0.14022f, 0.72327f, -0.28956f, 0.62693f, 0.69591f, 0.18674f, 0.95603f, 0.22613f, -0.00747f};
inline constexpr float kUmp45LeverFingers[handpose::kBones][12] = {
    {0.90197f, -0.41755f, -0.11003f, 0.53543f, 0.38801f, 0.89556f, -0.21776f, -0.04537f, 0.18946f, 0.15372f, 0.96978f, -0.26377f},
    {1.00000f, 0.00000f, -0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, -0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.96879f, -0.15861f, 0.19046f, 0.14202f, 0.23391f, 0.83921f, -0.49095f, 0.18355f, -0.08197f, 0.52018f, 0.85012f, -0.49716f},
    {-0.31318f, -0.01645f, -0.94955f, 0.95974f, -0.84491f, -0.45171f, 0.28648f, 1.93378f, -0.43363f, 0.89201f, 0.12757f, -0.50006f},
    {-0.57862f, -0.79038f, 0.20123f, 2.13449f, 0.81434f, -0.57356f, 0.08878f, 2.15255f, 0.04525f, 0.21524f, 0.97551f, -0.67941f},
    {-0.57862f, -0.79038f, 0.20123f, 2.13449f, 0.81434f, -0.57356f, 0.08878f, 2.15255f, 0.04525f, 0.21524f, 0.97551f, -0.67941f},
    {0.99994f, 0.00622f, 0.00918f, -0.00853f, -0.00607f, 0.99985f, -0.01601f, 0.00594f, -0.00927f, 0.01595f, 0.99983f, -0.01311f},
    {0.86611f, 0.37834f, -0.32665f, -0.26179f, -0.46867f, 0.84187f, -0.26758f, 0.49074f, 0.17375f, 0.38485f, 0.90648f, -0.49293f},
    {0.99979f, 0.00378f, 0.02019f, -0.00773f, -0.00337f, 0.99979f, -0.02028f, 0.00548f, -0.02026f, 0.02021f, 0.99959f, -0.01240f},
    {0.91340f, 0.32057f, -0.25087f, -0.24240f, -0.36977f, 0.91110f, -0.18210f, 0.33866f, 0.17020f, 0.25909f, 0.95073f, -0.36442f},
    {-0.27151f, 0.02560f, -0.96210f, 0.91951f, -0.84847f, -0.47823f, 0.22671f, 1.96384f, -0.45430f, 0.87786f, 0.15156f, -0.45618f},
    {0.79588f, 0.43733f, -0.41871f, -0.26654f, -0.57328f, 0.76677f, -0.28880f, 0.63462f, 0.19475f, 0.46989f, 0.86097f, -0.58548f},
    {0.99993f, -0.00906f, 0.00798f, 0.00879f, 0.00904f, 0.99995f, 0.00297f, -0.00505f, -0.00801f, -0.00290f, 0.99996f, 0.00738f},
    {0.73307f, 0.47518f, -0.48663f, -0.26515f, -0.64564f, 0.71116f, -0.27819f, 0.72831f, 0.21389f, 0.51813f, 0.82812f, -0.64148f},
    {0.99980f, 0.00643f, -0.01873f, -0.00418f, -0.00624f, 0.99992f, 0.01050f, 0.00170f, 0.01879f, -0.01038f, 0.99977f, 0.00180f},
    {0.23230f, 0.53976f, -0.80912f, 0.06400f, -0.96714f, 0.21654f, -0.13322f, 1.39619f, 0.10330f, 0.81349f, 0.57233f, -0.80827f},
    {0.05249f, 0.36334f, -0.93018f, 0.34432f, -0.99647f, -0.04211f, -0.07268f, 1.67960f, -0.06558f, 0.93071f, 0.35984f, -0.81106f},
    {0.99256f, -0.12121f, 0.01201f, 0.13708f, 0.12102f, 0.97026f, -0.20961f, 0.01940f, 0.01376f, 0.20951f, 0.97771f, -0.23672f},
    {0.99992f, -0.01230f, 0.00008f, 0.01410f, 0.01229f, 0.99913f, -0.03974f, 0.00218f, 0.00041f, 0.03973f, 0.99921f, -0.04472f},
    {0.55803f, 0.55611f, -0.61592f, -0.19539f, -0.80319f, 0.54848f, -0.23247f, 0.98198f, 0.20853f, 0.62443f, 0.75273f, -0.72180f},
    {0.10009f, 0.39292f, -0.91411f, 0.30547f, -0.99182f, -0.03378f, -0.12312f, 1.67930f, -0.07926f, 0.91895f, 0.38633f, -0.78262f},
    {0.47390f, 0.54993f, -0.68774f, -0.12338f, -0.86829f, 0.42186f, -0.26098f, 1.16241f, 0.14661f, 0.72084f, 0.67742f, -0.77249f},
    {0.14568f, 0.48843f, -0.86035f, 0.18204f, -0.98930f, 0.07901f, -0.12266f, 1.55114f, 0.00806f, 0.86901f, 0.49471f, -0.79375f},
};
