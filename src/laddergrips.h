#pragma once
// The hands round a ladder's bars: each hand's place on each kind of bar the campaign's ladders have and its fingers there, both meshes of the hands, each
// fitted round the bar's own section by tools/laddergripfit.cpp (docs/research/ladders.md; its --check: none deeper than 1.5 mm, no palm and no finger over
// 1 mm off). The right hand's in the left's layout: its mirror image is the hand on the ladder.

#include "handpose.h"

namespace laddergrips {

// A bar's section in the ladder's axes (x across it, y up, z towards the climber): half its width and depth (a rail's x and z, a rung's y and z);
// turned: a square standing on its corner (half its diagonals). lean: how the fit began, degrees about the bar.
struct Bar {
    const char* name;
    bool rail, turned;
    float half[2];
    float lean;
};
constexpr int kBars = 4;
enum Kind { kFlatRail, kSquareRail, kSquareRung, kFlatRung };
inline constexpr Bar kBar[kBars] = {
    {"a flat rail, 1.0 by 3.4 cm", true, false, {0.0051f, 0.0172f}, 0.0f},
    {"a 5 cm square rail on its corner", true, true, {0.0354f, 0.0354f}, 0.0f},
    {"a 4 cm square rung on its corner", false, true, {0.0280f, 0.0280f}, 45.0f},
    {"a rung of 2.8 by 3.0 cm", false, false, {0.0140f, 0.0150f}, 45.0f},
};

// The bar in the hand's own space (its middle and the ladder's axes): [bar][0 the left, 1 the right (in the left's layout)][0 the Marines' gloves, 1 Dima's].
inline constexpr float kOn[kBars][2][2][12] = {
    {{
         {-0.661246f, -0.524213f, -0.536613f, 0.523582f, -0.710449f, 0.207933f, 0.672329f, 1.056880f, -0.240864f, 0.825811f, -0.509922f, 0.218648f},
         {-0.661246f, -0.524213f, -0.536613f, 0.523582f, -0.710449f, 0.207933f, 0.672329f, 1.056880f, -0.240864f, 0.825811f, -0.509922f, 0.218648f},
     },
     {
         {-0.661246f, -0.524213f, -0.536613f, 0.523582f, -0.710449f, 0.207933f, 0.672329f, 1.056880f, -0.240864f, 0.825811f, -0.509922f, 0.218648f},
         {-0.661246f, -0.524213f, -0.536613f, 0.523582f, -0.710449f, 0.207933f, 0.672329f, 1.056880f, -0.240864f, 0.825811f, -0.509922f, 0.218648f},
     }},
    {{
         {-0.799788f, -0.410267f, -0.438200f, 0.500330f, -0.512273f, 0.085951f, 0.854511f, 1.045658f, -0.312914f, 0.907906f, -0.278911f, 0.219913f},
         {-0.799788f, -0.410267f, -0.438200f, 0.500330f, -0.512273f, 0.085951f, 0.854511f, 1.045658f, -0.312914f, 0.907906f, -0.278911f, 0.219913f},
     },
     {
         {-0.799788f, -0.410267f, -0.438200f, 0.500330f, -0.512273f, 0.085951f, 0.854511f, 1.045658f, -0.312914f, 0.907906f, -0.278911f, 0.219913f},
         {-0.799788f, -0.410267f, -0.438200f, 0.500330f, -0.512273f, 0.085951f, 0.854511f, 1.045658f, -0.312914f, 0.907906f, -0.278911f, 0.219913f},
     }},
    {{
         {-0.572329f, 0.802475f, 0.168738f, 0.517657f, 0.312163f, 0.022930f, 0.949752f, 1.045396f, 0.758283f, 0.596245f, -0.263627f, 0.219707f},
         {-0.590355f, 0.788371f, 0.173067f, 0.517957f, 0.298887f, 0.014348f, 0.954181f, 1.043705f, 0.749765f, 0.615033f, -0.244104f, 0.219968f},
     },
     {
         {-0.572329f, 0.802475f, 0.168738f, 0.517657f, 0.312163f, 0.022930f, 0.949752f, 1.045396f, 0.758283f, 0.596245f, -0.263627f, 0.219707f},
         {-0.572329f, 0.802475f, 0.168738f, 0.517657f, 0.312163f, 0.022930f, 0.949752f, 1.045396f, 0.758283f, 0.596245f, -0.263627f, 0.219707f},
     }},
    {{
         {-0.408566f, 0.849582f, 0.333591f, 0.516721f, 0.249414f, -0.247655f, 0.936194f, 1.058477f, 0.877990f, 0.465700f, -0.110714f, 0.220346f},
         {-0.437741f, 0.840243f, 0.319961f, 0.515660f, 0.182577f, -0.265382f, 0.946698f, 1.055233f, 0.880368f, 0.472826f, -0.037241f, 0.220589f},
     },
     {
         {-0.408566f, 0.849582f, 0.333591f, 0.516721f, 0.249414f, -0.247655f, 0.936194f, 1.058477f, 0.877990f, 0.465700f, -0.110714f, 0.220346f},
         {-0.408566f, 0.849582f, 0.333591f, 0.516721f, 0.249414f, -0.247655f, 0.936194f, 1.058477f, 0.877990f, 0.465700f, -0.110714f, 0.220346f},
     }},
};
// The fingers there: the same.
inline constexpr handpose::JointPose kFingers[kBars][2][2] = {
    {{
         {{{34.8f, 42.8f, 27.7f}, {44.6f, 54.3f, 18.4f}, {41.3f, 64.5f, 38.6f}, {34.4f, 56.4f, 34.8f}}, {17.6f, 0.5f, -3.5f, -17.8f}, 4.4f, 16.1f, 17.3f, 8.0f, 21.9f, 24.3f},
         {{{35.7f, 52.7f, 23.8f}, {46.9f, 46.7f, 49.5f}, {41.2f, 68.9f, 31.2f}, {31.9f, 54.7f, 28.6f}}, {20.5f, 4.6f, -2.8f, -30.8f}, 5.5f, 13.7f, 6.1f, -1.4f, 19.0f, 23.5f},
     },
     {
         {{{37.5f, 36.9f, 28.6f}, {46.8f, 50.1f, 26.6f}, {47.5f, 58.7f, 34.8f}, {35.9f, 54.2f, 40.8f}}, {16.0f, -4.4f, -10.0f, -17.2f}, -2.6f, 17.0f, 19.1f, 7.4f, 17.5f, 17.6f},
         {{{40.4f, 39.5f, 44.2f}, {45.6f, 49.2f, 43.4f}, {43.9f, 53.4f, 62.4f}, {33.0f, 54.0f, 40.7f}}, {18.3f, 4.1f, -6.3f, -14.6f}, 1.5f, 13.6f, 5.8f, -2.4f, 18.4f, 23.7f},
     }},
    {{
         {{{41.8f, 20.7f, 8.4f}, {57.7f, 11.3f, -0.5f}, {54.4f, 26.7f, 2.8f}, {62.4f, 11.8f, 0.8f}}, {12.6f, -3.2f, -4.0f, -21.1f}, 18.8f, 46.7f, 19.6f, 9.8f, 21.1f, 26.5f},
         {{{43.1f, 16.5f, 5.8f}, {55.5f, 15.6f, 1.9f}, {51.4f, 36.8f, -4.0f}, {62.2f, 3.1f, 9.1f}}, {20.9f, 6.4f, -1.0f, -12.6f}, 25.0f, 45.7f, 24.8f, 7.3f, 22.4f, 27.4f},
     },
     {
         {{{43.5f, 16.2f, 11.2f}, {58.5f, 10.9f, -1.0f}, {60.9f, 13.4f, 2.1f}, {64.2f, 5.0f, 3.1f}}, {13.9f, -3.8f, -10.7f, -23.8f}, 16.9f, 46.6f, 12.0f, 15.9f, 25.2f, 25.0f},
         {{{43.4f, 17.9f, 5.3f}, {55.2f, 16.5f, -0.0f}, {61.5f, 13.3f, 5.4f}, {54.5f, 23.9f, 1.3f}}, {18.7f, 5.5f, -2.9f, -17.1f}, 17.8f, 40.8f, 14.2f, 10.0f, 26.1f, 27.1f},
     }},
    {{
         {{{30.1f, 45.1f, 39.0f}, {37.8f, 46.4f, 22.5f}, {32.5f, 52.1f, 25.9f}, {18.6f, 35.8f, 27.5f}}, {16.0f, -2.8f, -5.5f, -17.2f}, 1.5f, 34.4f, 11.0f, 10.9f, 25.3f, 22.2f},
         {{{32.6f, 42.5f, 30.8f}, {37.8f, 40.5f, 32.5f}, {29.2f, 51.4f, 31.9f}, {13.4f, 38.4f, 20.4f}}, {20.0f, 4.4f, -1.8f, -27.3f}, -4.2f, 30.7f, 3.6f, 18.2f, 15.7f, 22.9f},
     },
     {
         {{{30.5f, 44.0f, 41.0f}, {40.2f, 40.1f, 30.8f}, {34.3f, 53.5f, 13.9f}, {13.2f, 53.5f, 22.9f}}, {16.6f, 0.0f, -6.5f, -14.4f}, -1.5f, 33.5f, 13.1f, 11.2f, 24.0f, 18.6f},
         {{{35.4f, 40.0f, 32.8f}, {37.6f, 46.7f, 23.9f}, {30.0f, 57.8f, 23.1f}, {15.5f, 45.5f, 37.7f}}, {16.8f, 3.3f, -6.6f, -14.7f}, 4.1f, 31.7f, 12.5f, 10.6f, 31.3f, 22.0f},
     }},
    {{
         {{{35.8f, 42.5f, 27.0f}, {49.6f, 45.1f, 18.3f}, {45.8f, 58.9f, 29.9f}, {50.2f, 43.1f, 4.7f}}, {16.0f, 2.5f, -1.6f, -17.3f}, -6.9f, 25.4f, 17.9f, 13.1f, 16.8f, 21.8f},
         {{{44.1f, 32.3f, 11.2f}, {50.4f, 44.7f, 15.8f}, {42.9f, 69.2f, 3.7f}, {54.6f, 26.6f, 21.2f}}, {17.9f, -4.8f, -12.0f, -21.3f}, -2.3f, 19.4f, 11.9f, 37.4f, 22.7f, 20.5f},
     },
     {
         {{{29.1f, 58.8f, 7.0f}, {50.4f, 43.0f, 19.5f}, {52.4f, 50.5f, 27.1f}, {55.9f, 27.1f, 3.2f}}, {19.5f, 5.5f, -1.6f, -14.0f}, -14.7f, 22.7f, 15.2f, 16.0f, 15.2f, 21.8f},
         {{{37.4f, 54.0f, 10.4f}, {50.1f, 49.0f, 23.9f}, {52.9f, 52.4f, 34.5f}, {49.8f, 37.4f, 18.5f}}, {16.0f, 4.0f, -7.6f, -16.1f}, -2.1f, 21.7f, 19.1f, 12.1f, 19.7f, 22.4f},
     }},
};

// Blackburn's bare hands (thinner than the gloves: by their rows the fingers stood up to 5.5 mm off), on the two bars of The Great Destroyer's ladder, the
// only one climbed with them: [0 the flat rail, 1 the flat rung][the left, the right].
inline constexpr float kBareOn[2][2][12] = {
    {
        {-0.675695f, -0.520005f, -0.522523f, 0.524603f, -0.706162f, 0.253130f, 0.661256f, 1.058531f, -0.211591f, 0.815794f, -0.538247f, 0.218651f},
        {-0.694907f, -0.484132f, -0.531715f, 0.523951f, -0.679807f, 0.201203f, 0.705252f, 1.057066f, -0.234453f, 0.851548f, -0.468933f, 0.221123f},
    },
    {
        {-0.427797f, 0.837606f, 0.339714f, 0.517775f, 0.217096f, -0.269623f, 0.938175f, 1.058812f, 0.877416f, 0.475099f, -0.066497f, 0.221214f},
        {-0.414234f, 0.843671f, 0.341511f, 0.518667f, 0.217853f, -0.272405f, 0.937196f, 1.058501f, 0.883714f, 0.462617f, -0.070957f, 0.218951f},
    },
};
inline constexpr handpose::JointPose kBareFingers[2][2] = {
    {
        {{{43.9f, 55.4f, 41.2f}, {49.9f, 62.4f, 51.2f}, {48.9f, 75.0f, 50.8f}, {40.8f, 57.8f, 45.1f}}, {3.1f, 1.2f, -5.5f, -9.2f}, 4.2f, 14.7f, 19.0f, 0.6f, 18.9f, 22.2f},
        {{{39.7f, 48.2f, 40.7f}, {47.3f, 60.4f, 42.8f}, {49.9f, 71.0f, 52.9f}, {42.8f, 56.1f, 42.8f}}, {2.5f, 6.7f, -3.9f, -11.2f}, 1.2f, 13.9f, 22.2f, 5.1f, 26.9f, 21.9f},
    },
    {
        {{{44.8f, 45.2f, 30.9f}, {54.3f, 49.6f, 37.5f}, {58.2f, 56.8f, 42.3f}, {51.4f, 46.1f, 30.4f}}, {6.1f, 0.6f, -5.2f, -12.8f}, -8.6f, 23.7f, 18.3f, 11.6f, 18.6f, 21.9f},
        {{{43.4f, 44.0f, 35.6f}, {54.4f, 49.5f, 38.2f}, {58.8f, 56.5f, 41.9f}, {52.8f, 45.2f, 30.6f}}, {11.8f, 1.5f, -5.2f, -11.4f}, -15.2f, 20.6f, 12.5f, 17.8f, 14.6f, 19.9f},
    },
};
// By whose hands are drawn: 0 the Marines' gloves, 1 Dima's, 2 bare ones (on the other two bars by the gloves' rows).
enum Mesh { kMarines, kDima, kBareHands };
constexpr int BareRow(int bar) {
    return bar == kFlatRail ? 0 : bar == kFlatRung ? 1 : -1;
}
inline const float* On(int bar, int side, int mesh) {
    return mesh == kBareHands && BareRow(bar) >= 0 ? kBareOn[BareRow(bar)][side] : kOn[bar][side][mesh == kDima ? 1 : 0];
}
inline const handpose::JointPose& Fingers(int bar, int side, int mesh) {
    return mesh == kBareHands && BareRow(bar) >= 0 ? kBareFingers[BareRow(bar)][side] : kFingers[bar][side][mesh == kDima ? 1 : 0];
}

}  // namespace laddergrips
