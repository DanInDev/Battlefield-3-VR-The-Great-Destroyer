#pragma once
// A drawn handle's sounds at the moments it's felt (leverfeel.h; the brief of 2026-12-21: one event, sound and buzz together). Its clips are the game's
// own, each a stretch of a reload with one loud hit somewhere in it: a "lever" (the handle drawn back till it stops) 48 to 240 ms in, a "bolt" (home) 24
// to 178 ms in. Played whole from the pull's 2 cm and from the let-go, the hits came whenever they came. Here the clip goes in two at its hit: what's before
// it as the handle starts back, the hit and the rest at the handle's own stop; and let go of, its hit where the handle is home. docs/research/levers.md.
// Pure, header only (tools/leverfeeltest.cpp); sounds.cpp cuts and plays by it.

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

namespace handlesound {

// "leverbuzz" (leverfeelrun.cpp tells it): off, each clip whole at the times it had before, and nothing at the stop.
inline std::atomic<bool> g_on{true};

enum class When {
    kDrawn,  // started back (2 cm)
    kAtEnd,  // at its stop
    kLetGo,  // let go of, home kSpringHome later
};
constexpr float kSpringHome = 0.06f;  // s: handmag.cpp's kLeverSpring, reload.cpp's kSpringHome

enum class Part {
    kWhole,      // from now
    kBeforeHit,  // up to its hit
    kFromHit,    // its hit now
    kHitHome,    // its hit kSpringHome from now
    kNone,
};
constexpr Part PartOf(When when, bool on) {
    if (!on)
        return when == When::kAtEnd ? Part::kNone : Part::kWhole;
    return when == When::kDrawn ? Part::kBeforeHit : when == When::kAtEnd ? Part::kFromHit : Part::kHitHome;
}

// Where a clip's loudest hit begins (its frame): the loudest 2 ms of it, and back from there while they're still over a third of it, 20 ms at most. 16-bit.
inline int HitAt(const int16_t* pcm, int frames, int channels, int rate) {
    const int step = std::max(rate / 500, 1);
    if (!pcm || frames < step || channels < 1)
        return 0;
    std::vector<float> loud;
    for (int from = 0; from + step <= frames; from += step) {
        double sum = 0.0;
        for (int i = from * channels; i < (from + step) * channels; ++i)
            sum += static_cast<double>(pcm[i]) * pcm[i];
        loud.push_back(static_cast<float>(std::sqrt(sum / (step * channels))));
    }
    const int peak = static_cast<int>(std::max_element(loud.begin(), loud.end()) - loud.begin());
    int at = peak;
    while (at > 0 && peak - at < 10 && loud[at - 1] > 0.35f * loud[peak])
        --at;
    return at * step;
}

// That part of it: the frames from `from` on, `count` of them, after `silence` frames of nothing.
struct Cut {
    int silence = 0, from = 0, count = 0;
};
inline Cut CutOf(Part part, int hit, int frames, int rate) {
    const int home = static_cast<int>(kSpringHome * rate + 0.5f);
    switch (part) {
    case Part::kBeforeHit: return {0, 0, hit};
    case Part::kFromHit: return {0, hit, frames - hit};
    case Part::kHitHome: return {std::max(home - hit, 0), std::max(hit - home, 0), frames - std::max(hit - home, 0)};
    case Part::kNone: return {};
    default: return {0, 0, frames};
    }
}
// The part's own samples, eased where it was cut (1 ms in, 4 ms out): no click of the cutting's.
inline std::vector<int16_t> Samples(const int16_t* pcm, int frames, int channels, int rate, Part part) {
    const Cut cut = CutOf(part, HitAt(pcm, frames, channels, rate), frames, rate);
    if (!pcm || channels < 1 || cut.count <= 0)
        return {};
    std::vector<int16_t> out(static_cast<size_t>(cut.silence) * channels, 0);
    out.insert(out.end(), pcm + static_cast<size_t>(cut.from) * channels, pcm + static_cast<size_t>(cut.from + cut.count) * channels);
    const auto ease = [&](int frame, int of, int over) {
        for (int c = 0; c < channels; ++c) {
            int16_t& s = out[static_cast<size_t>(cut.silence + frame) * channels + c];
            s = static_cast<int16_t>(s * of / over);
        }
    };
    if (cut.from > 0)
        for (int i = 0, over = std::min(std::max(rate / 1000, 1), cut.count); i < over; ++i)
            ease(i, i, over);
    if (cut.from + cut.count < frames)
        for (int i = 0, over = std::min(std::max(rate / 250, 1), cut.count); i < over; ++i)
            ease(cut.count - 1 - i, i, over);
    return out;
}

}  // namespace handlesound
