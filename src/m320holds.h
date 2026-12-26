#pragma once
// The hands on the standalone M320 as it's loaded by hand (m320open.h): nothing in them deeper than the glove's 1.5 mm in its barrel, its round or its frame
// (the owner's rule: no part in the mesh), measured on its own meshes by tools/m320opentest.cpp e. The launcher under the M416 keeps its own holds.
//   - A round, in the hand or by its rim: the round held by its base end, the thumb under, the index and middle on top (m320carry.h, the owner's pick), its
//     fingers opened by the few degrees that take them out of the round (the index was 2.25 mm in it, the thumb 2.07). The game's own pinch at the rim has the
//     thumb 6.5 mm in the round and its fingers 12 mm in the barrel, the right hand's 26 mm in the frame, so it isn't used here.
//   - The rim itself lies 2.4 mm inside the barrel's back end (16 mm on its left side): no finger can hold it there without going through the barrel. So the
//     hand is drawn no further in along the barrel than where its fingers clear the back end (kClearOf); the case comes out into them and goes with them
//     from there. Only the drawn glove: what the real hand does to the round is m320.h's as ever.
//   - The barrel's back end swung shut (the left hand's): the game's own hand there, its index and middle opened a little (they were 3.3 and 5.7 mm in it).
// Pure.
#include <algorithm>
#include <cstring>

#include "m320.h"
#include "m320carry.h"

namespace m320holds {

// How far out along the open barrel's line (metres; the round home is 0) the round a hand holds must be for its fingers to clear the barrel and the frame: the
// left's, the right's.
constexpr float kClearOf[2] = {0.0475f, 0.0325f};

// The carry's fingers, opened: the thumb at its knuckle by 1.32 degrees, the index by 0.99 (now 1.2 mm in it at the most, all three still touching).
constexpr float kRoundFingers[23][12] = {
    {1.000000f, -0.000001f, -0.000000f, -0.000000f, -0.000000f, 1.000000f, 0.000000f, -0.000000f, -0.000000f, 0.000001f, 1.000000f, -0.000000f},
    {1.000000f, -0.000000f, 0.000000f, -0.000000f, -0.000000f, 1.000000f, 0.000000f, -0.000000f, 0.000000f, 0.000000f, 1.000000f, -0.000000f},
    {0.001377f, -0.999957f, 0.007902f, 1.554913f, 0.266663f, -0.007248f, -0.963752f, 1.194223f, 0.963779f, 0.003434f, 0.266645f, -0.327104f},
    {-0.186691f, -0.204597f, -0.960878f, 1.085970f, -0.680924f, -0.678079f, 0.276680f, 2.076733f, -0.708160f, 0.705938f, -0.012723f, -0.123167f},
    {1.000000f, -0.000001f, -0.000000f, -0.000000f, -0.000000f, 1.000000f, 0.000000f, -0.000000f, -0.000000f, 0.000001f, 1.000000f, -0.000000f},
    {1.000000f, -0.000001f, -0.000000f, -0.000000f, -0.000000f, 1.000000f, 0.000000f, -0.000000f, -0.000000f, 0.000001f, 1.000000f, -0.000000f},
    {1.000000f, -0.000000f, 0.000000f, -0.000000f, -0.000000f, 1.000000f, 0.000000f, -0.000000f, 0.000000f, 0.000000f, 1.000000f, -0.000000f},
    {0.742769f, 0.483011f, -0.463674f, -0.271854f, -0.658859f, 0.650528f, -0.377780f, 0.837188f, 0.119162f, 0.586101f, 0.801429f, -0.656799f},
    {1.000000f, -0.000000f, 0.000000f, -0.000000f, -0.000000f, 1.000000f, 0.000000f, -0.000000f, 0.000000f, 0.000000f, 1.000000f, -0.000000f},
    {0.748051f, 0.511894f, -0.422357f, -0.319447f, -0.657660f, 0.657057f, -0.368454f, 0.823489f, 0.088905f, 0.553390f, 0.828164f, -0.611771f},
    {-0.152266f, -0.147714f, -0.977239f, 1.031864f, -0.741078f, -0.637145f, 0.211777f, 2.073312f, -0.653926f, 0.756457f, -0.012454f, -0.182507f},
    {0.740319f, 0.460816f, -0.489465f, -0.244345f, -0.661120f, 0.631044f, -0.405839f, 0.856105f, 0.121857f, 0.624046f, 0.771828f, -0.690773f},
    {1.000000f, -0.000000f, 0.000000f, -0.000000f, -0.000000f, 1.000000f, 0.000000f, -0.000000f, 0.000000f, 0.000000f, 1.000000f, -0.000000f},
    {0.695137f, 0.484004f, -0.531530f, -0.243013f, -0.711496f, 0.568898f, -0.412465f, 0.944723f, 0.102752f, 0.664903f, 0.739830f, -0.720230f},
    {1.000000f, -0.000000f, 0.000000f, -0.000000f, -0.000000f, 1.000000f, 0.000000f, -0.000000f, 0.000000f, 0.000000f, 1.000000f, -0.000000f},
    {0.620095f, 0.563582f, -0.545764f, -0.267656f, -0.783373f, 0.482534f, -0.391774f, 1.086529f, 0.042552f, 0.670474f, 0.740712f, -0.685629f},
    {0.058961f, 0.231723f, -0.970993f, 0.488417f, -0.933936f, -0.330707f, -0.135632f, 1.960367f, -0.352545f, 0.914844f, 0.196916f, -0.599933f},
    {0.102475f, -0.892293f, -0.439649f, 1.506414f, 0.310759f, 0.448571f, -0.837969f, 0.639353f, 0.944939f, -0.050756f, 0.323259f, -0.273520f},
    {0.237955f, -0.491275f, -0.837858f, 1.081577f, 0.292626f, 0.858816f, -0.420457f, 0.095746f, 0.926137f, -0.145130f, 0.348123f, -0.164441f},
    {0.673379f, 0.547536f, -0.496755f, -0.295393f, -0.736501f, 0.555220f, -0.386389f, 0.981275f, 0.064247f, 0.626047f, 0.777135f, -0.661624f},
    {0.115910f, 0.266593f, -0.956813f, 0.437018f, -0.948529f, -0.256119f, -0.186268f, 1.903522f, -0.294716f, 0.929157f, 0.223183f, -0.636033f},
    {0.666106f, 0.511603f, -0.542737f, -0.237204f, -0.739995f, 0.544365f, -0.395063f, 1.000767f, 0.093332f, 0.664777f, 0.741189f, -0.709353f},
    {0.611293f, 0.522339f, -0.594543f, -0.201822f, -0.788307f, 0.468290f, -0.399096f, 1.109742f, 0.069955f, 0.712647f, 0.698026f, -0.733633f},
};
// The game's own hand on the barrel's back end (its reload's frame 7469), opened: the index at its knuckle by 3 degrees, the middle by 3 there and 3 at its middle joint (now 0.4 mm in it at the most, both still touching).
constexpr float kBarrelFingers[23][12] = {
    {0.999998f, 0.000000f, -0.000001f, 0.000000f, 0.000000f, 0.999999f, -0.000000f, 0.000000f, -0.000001f, -0.000000f, 0.999999f, 0.000000f},
    {0.963338f, 0.260154f, 0.065554f, -0.283392f, -0.261438f, 0.965149f, 0.011672f, 0.170184f, -0.060233f, -0.028383f, 0.997780f, 0.062793f},
    {0.525134f, 0.522177f, 0.671983f, -0.491717f, -0.372432f, 0.851005f, -0.370246f, 0.429936f, -0.765197f, -0.055839f, 0.641368f, 0.511145f},
    {0.963636f, 0.258735f, 0.066770f, -0.282497f, -0.260086f, 0.965506f, 0.012250f, 0.168887f, -0.061297f, -0.029170f, 0.997692f, 0.064278f},
    {0.999917f, -0.009966f, -0.008047f, 0.012496f, 0.009899f, 0.999915f, -0.008225f, -0.003647f, 0.008128f, 0.008144f, 0.999933f, -0.013268f},
    {0.929437f, -0.312355f, -0.196414f, 0.417474f, 0.258057f, 0.930755f, -0.259035f, -0.012134f, 0.263724f, 0.190071f, 0.945686f, -0.338481f},
    {0.963317f, 0.260212f, 0.065619f, -0.283506f, -0.261494f, 0.965134f, 0.011631f, 0.170200f, -0.060304f, -0.028364f, 0.997775f, 0.062794f},
    {0.970053f, 0.224356f, 0.093046f, -0.254764f, -0.228694f, 0.972722f, 0.038804f, 0.137187f, -0.081803f, -0.058921f, 0.994903f, 0.108686f},
    {0.963308f, 0.260258f, 0.065575f, -0.283560f, -0.261543f, 0.965119f, 0.011699f, 0.170261f, -0.060244f, -0.028421f, 0.997778f, 0.062801f},
    {0.970786f, 0.223152f, 0.088170f, -0.252577f, -0.227020f, 0.973205f, 0.036463f, 0.136534f, -0.077672f, -0.055414f, 0.995436f, 0.102403f},
    {0.966132f, 0.014560f, 0.257629f, -0.073897f, -0.055024f, 0.987067f, 0.150562f, -0.006635f, -0.252106f, -0.159639f, 0.954440f, 0.322802f},
    {0.959571f, 0.270861f, 0.076517f, -0.295182f, -0.272834f, 0.961920f, 0.016428f, 0.179095f, -0.069154f, -0.036641f, 0.996932f, 0.076881f},
    {0.963333f, 0.260186f, 0.065505f, -0.283450f, -0.261472f, 0.965138f, 0.011755f, 0.170257f, -0.060163f, -0.028452f, 0.997782f, 0.062845f},
    {0.963094f, 0.261310f, 0.064523f, -0.284361f, -0.262523f, 0.964862f, 0.010950f, 0.171282f, -0.059395f, -0.027486f, 0.997855f, 0.061367f},
    {0.963332f, 0.260182f, 0.065518f, -0.283478f, -0.261470f, 0.965139f, 0.011767f, 0.170234f, -0.060173f, -0.028467f, 0.997781f, 0.062871f},
    {0.967879f, -0.042128f, 0.247855f, -0.011421f, -0.000713f, 0.985395f, 0.170272f, -0.039668f, -0.251409f, -0.164980f, 0.953715f, 0.327968f},
    {0.963268f, 0.260489f, 0.065240f, -0.283755f, -0.261745f, 0.965068f, 0.011364f, 0.170523f, -0.060002f, -0.028023f, 0.997804f, 0.062295f},
    {0.524458f, 0.524667f, 0.670571f, -0.493744f, -0.370955f, 0.849702f, -0.374696f, 0.431837f, -0.766377f, -0.052240f, 0.640261f, 0.508063f},
    {0.938283f, 0.267932f, 0.218711f, -0.306221f, -0.250956f, 0.962549f, -0.102553f, 0.187606f, -0.237998f, 0.041336f, 0.970384f, 0.075679f},
    {0.968393f, -0.039105f, 0.246336f, -0.014455f, -0.003089f, 0.985675f, 0.168619f, -0.038125f, -0.249402f, -0.164051f, 0.954402f, 0.325644f},
    {0.966558f, 0.017584f, 0.255842f, -0.076809f, -0.057358f, 0.987193f, 0.148851f, -0.004932f, -0.249949f, -0.158548f, 0.955189f, 0.320198f},
    {0.957997f, -0.082697f, 0.274590f, 0.029196f, 0.025050f, 0.977988f, 0.207143f, -0.058233f, -0.285677f, -0.191565f, 0.938983f, 0.380663f},
    {0.957561f, -0.084616f, 0.275521f, 0.031185f, 0.026481f, 0.977718f, 0.208236f, -0.059101f, -0.287003f, -0.192103f, 0.938467f, 0.382148f},
};

inline void Multiply(const float* a, const float* b, float* out) {  // 3x4 rows, rotation | translation
    float r[12];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 4; ++j)
            r[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j] + (j == 3 ? a[i * 4 + 3] : 0.0f);
    std::memcpy(out, r, sizeof(r));
}
inline void Undo(const float* m, float* out) {  // a rigid one's inverse
    float r[12];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            r[i * 4 + j] = m[j * 4 + i];
        r[i * 4 + 3] = -(m[i] * m[3] + m[4 + i] * m[7] + m[8 + i] * m[11]);
    }
    std::memcpy(out, r, sizeof(r));
}

// These holds given to the module for the standalone, or its own back for the one under the M416. When the launcher in the hands changes (the module is
// cleared there): nothing's held then.
inline void Give(bool standalone) {
    static bool s_given = false, s_saved = false;
    static float s_own[3][12];  // the round in the glove at its pinch, at its push; the barrel
    constexpr m320::Hold kWhich[3] = {m320::Hold::kPinch, m320::Hold::kPush, m320::Hold::kBarrel};
    if (standalone == s_given)
        return;
    s_given = standalone;
    if (!s_saved) {
        const float none[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
        for (int i = 0; i < 3; ++i) {
            float on[12];
            m320::GloveFor(kWhich[i], 0, none, on);
            Undo(on, s_own[i]);
        }
        s_saved = true;
    }
    for (int i = 0; i < 2; ++i)
        m320::SetHold(kWhich[i], standalone ? m320carry::kRoundInGlove : s_own[i], standalone ? kRoundFingers : nullptr);
    m320::SetHold(m320::Hold::kBarrel, s_own[2], standalone ? kBarrelFingers : nullptr);
    m320::SetHold(m320::Hold::kCarry, m320carry::kRoundInGlove, standalone ? kRoundFingers : m320carry::kFingers);
}

// The glove as the module puts it on the standalone, kept out of the barrel: moved straight back along the barrel's line while the round it would hold is
// further in than its fingers can go. How far it was moved (metres).
inline float KeepOut(m320::Result& r) {
    if (r.gloveBlend <= 0.0f || r.hold == m320::Hold::kNone || r.hold == m320::Hold::kBarrel)
        return 0.0f;
    const int side = r.side == 1 ? 1 : 0;
    float held[12], round[12], home[12], away[12];
    std::memcpy(held, m320carry::kRoundInGlove, sizeof(held));
    if (side == 1)  // (the right's hold is the left's flipped)
        for (int k : {1, 2, 3, 4, 8})
            held[k] = -held[k];
    Multiply(r.gloveOnGun, held, round);
    m320::RoundOnLine(r.barrel, 0.0f, home);
    m320::RoundOnLine(r.barrel, 1.0f, away);
    const float* base = m320::kRoundBaseOnBone;
    float along = 0.0f, way[3];
    for (int i = 0; i < 3; ++i) {
        way[i] = away[i * 4 + 3] - home[i * 4 + 3];  // (a metre back along it)
        const float x = side == 1 ? -base[0] : base[0];
        const float at = round[i * 4] * x + round[i * 4 + 1] * base[1] + round[i * 4 + 2] * base[2] + round[i * 4 + 3];
        const float from = home[i * 4] * base[0] + home[i * 4 + 1] * base[1] + home[i * 4 + 2] * base[2] + home[i * 4 + 3];
        along += (at - from) * way[i];
    }
    const float back = std::max(kClearOf[side] - along, 0.0f);
    for (int i = 0; i < 3; ++i)
        r.gloveOnGun[i * 4 + 3] += way[i] * back;
    return back;
}

}  // namespace m320holds
