#pragma once
// The knife's second hold ("knifefree"; knifefree.h says when): the blade up out of the fist at the thumb's side. (The first, the game's own, has it down out of
// the fist at the little finger's side: kniferows.h kHold.) Its rows, made and measured by tools/knifeup.cpp. Pure.

#include <atomic>

#include "kniferows.h"

namespace knifeup {

// Where the hand starts from: the machete's fist (kniferows.h kMacheteFist, kMacheteFistHand), the knife in it for the machete, turned half round about its
// flat's own line (its x: the edge stays on the side the fingers go round), the palm 5 cm behind the guard: the knife's point at y is where the machete's
// at kAlong - y was.
inline constexpr float kAlong = -0.001f;
inline constexpr const float (&kFist)[12] = kniferows::kMacheteFist.rel;
inline constexpr float kFrom[12] = {
    kFist[0], -kFist[1], -kFist[2],  kFist[3] + kAlong * kFist[1],
    kFist[4], -kFist[5], -kFist[6],  kFist[7] + kAlong * kFist[5],
    kFist[8], -kFist[9], -kFist[10], kFist[11] + kAlong * kFist[9]};
constexpr kniferows::Fist kUp = {
    {0.668836f, -0.515899f, -0.535347f, -0.510603f, 0.542569f, -0.153646f, 0.825820f, 1.056728f, -0.508280f, -0.842822f, 0.177125f, 0.219315f},
    {0.0782f, 0.0444f, 0.0444f},
    {-0.3843f, 1.0944f, 0.4257f},
    {0.491f, 20.216f, 8.554f},
    {11.026f, -7.300f, 9.251f},
    {1.688f, -27.343f, 6.091f, 58.617f, 5.688f},
    {{-9.136f, -4.731f, 10.141f, -1.012f}, {-2.840f, -10.700f, 21.271f, 0.885f}, {-2.669f, 9.749f, -0.603f, 2.918f}, {-0.478f, 25.756f, -17.068f, 3.263f}},
    {0.98f, 1.81f, 1.48f, 1.40f},
    {{0.05f, 1.07f, 0.44f, 0.37f, 0.89f, -0.42f},
     {0.36f, -1.81f, -0.03f, 0.40f, 0.52f, -1.17f},
     {-0.52f, 0.39f, -0.35f, -0.02f, -1.48f, 0.49f},
     {0.30f, -0.52f, -1.07f, -1.40f, -0.94f, -0.02f}},
    "fitted 2026-12-23 from the machete's fist by tools/knifeup.cpp --fit on the four hands' meshes at once (docs/research/knife.md 12), measured by it"};
inline constexpr float kUpHand[22][12] = {
    {1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.000000f, 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.000000f, 1.000000f, 0.000000f},  // 23
    {1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.000000f, 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.000000f, 1.000000f, 0.000000f},  // 24
    {0.673582f, -0.429264f, 0.601681f, 0.147124f, 0.709526f, 0.603566f, -0.363705f, 0.906391f, -0.207028f, 0.671892f, 0.711126f, -0.776652f},  // 25
    {0.788397f, -0.410884f, 0.457825f, 0.225084f, 0.576973f, 0.752043f, -0.318641f, 0.659006f, -0.213380f, 0.515369f, 0.829978f, -0.637842f},  // 26
    {0.659397f, -0.449399f, 0.602691f, 0.165059f, 0.718483f, 0.612693f, -0.329226f, 0.889690f, -0.221310f, 0.650114f, 0.726893f, -0.765718f},  // 27
    {1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.000000f, 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.000000f, 1.000000f, 0.000000f},  // 28
    {0.747162f, -0.404361f, 0.527485f, 0.189267f, 0.635310f, 0.667672f, -0.388065f, 0.789408f, -0.195269f, 0.625065f, 0.755754f, -0.732921f},  // 29
    {1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.000000f, 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.000000f, 1.000000f, 0.000000f},  // 30
    {-0.321692f, -0.072700f, 0.944049f, -0.894510f, 0.863458f, -0.431655f, 0.260988f, 1.907066f, 0.388529f, 0.899105f, 0.201633f, -0.524688f},  // 31
    {1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.000000f, 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.000000f, 1.000000f, 0.000000f},  // 32
    {0.015930f, -0.278009f, 0.960446f, -0.462513f, 0.997163f, -0.066262f, -0.035719f, 1.693949f, 0.073572f, 0.958291f, 0.276165f, -0.824326f},  // 33
    {0.179236f, -0.340696f, 0.922930f, -0.293682f, 0.976931f, -0.049080f, -0.207840f, 1.702487f, 0.116108f, 0.938892f, 0.324039f, -0.788053f},  // 34
    {0.925517f, 0.219872f, -0.308341f, -0.223295f, -0.222342f, 0.974579f, 0.027572f, -0.085250f, 0.306566f, 0.043039f, 0.950877f, 0.110731f},  // 35
    {0.907233f, 0.092056f, 0.410431f, -0.251078f, 0.205633f, 0.754141f, -0.623688f, 0.519515f, -0.366935f, 0.650229f, 0.665253f, -0.832404f},  // 36
    {0.966419f, -0.252916f, -0.045481f, 0.273591f, 0.256620f, 0.959131f, 0.119221f, 0.157298f, 0.013469f, -0.126888f, 0.991826f, 0.150396f},  // 37
    {0.296570f, -0.471544f, 0.830477f, -0.087236f, 0.934877f, 0.320968f, -0.151606f, 1.273499f, -0.195068f, 0.821356f, 0.536027f, -0.873625f},  // 38
    {0.759209f, 0.598892f, 0.254816f, -0.836390f, 0.384889f, -0.097413f, -0.917808f, 1.617919f, -0.524845f, 0.794883f, -0.304463f, -0.809622f},  // 39
    {-0.416542f, 0.188676f, 0.889322f, -1.196259f, 0.752665f, -0.477079f, 0.453751f, 1.846406f, 0.509889f, 0.858368f, 0.056713f, -0.387802f},  // 40
    {-0.042627f, -0.294337f, 0.954751f, -0.491104f, 0.997842f, -0.060325f, 0.025953f, 1.672128f, 0.049956f, 0.953796f, 0.296273f, -0.822392f},  // 41
    {0.201281f, -0.416269f, 0.886682f, -0.211696f, 0.965397f, 0.237531f, -0.107637f, 1.372427f, -0.165810f, 0.877667f, 0.449676f, -0.902401f},  // 42
    {-0.405232f, 0.178659f, 0.896586f, -1.191180f, 0.702004f, -0.567436f, 0.430355f, 1.907366f, 0.585643f, 0.803802f, 0.104524f, -0.287559f},  // 43
    {0.893607f, -0.393527f, -0.215877f, 0.421498f, 0.434309f, 0.879514f, 0.194503f, 0.324803f, 0.113325f, -0.267567f, 0.956852f, 0.364455f},  // 44
};

// Its rows are made, and within the owner's rule on the Marines' two hands (no more than the glove's give in; what touches no farther off than 1 mm). Dima's two
// were fitted with them but don't both keep it (one thumb 1.1 mm off, the other 1.8 in: the two are not each other's mirror image there); he carries the
// machete, which has no second hold, and knifefreerun.inl gives his hands none.
constexpr bool Ready() {
    if (kUp.rel[0] == 0.0f && kUp.rel[5] == 0.0f)
        return false;
    for (int h = 2; h < 4; ++h) {
        if (kUp.deepest[h] > kniferows::kFistGive)
            return false;
        for (float on : kUp.on[h])
            if (on > 1.0f || on < -kniferows::kFistGive)
                return false;
    }
    return true;
}
inline constexpr bool kReady = Ready();

// Which of the two the knife in the hand is drawn in (knifehand.h RestOf, GloveHand). Written by knifefreerun.inl alone, on the frame's thread; the draws read it
// on theirs. False without "knifefree".
inline std::atomic<bool> g_held{false};
inline bool Held() { return g_held.load(std::memory_order_relaxed); }
inline void Hold(bool up) { g_held.store(up && kReady, std::memory_order_relaxed); }

}  // namespace knifeup
