#pragma once

// A sound asked for whose clip isn't made yet (src/soundmake.h makes them all in the first seconds of a start): it waits up to 80 ms for it, off the
// queue, so that the others go on being played; made in that time it's played, else it's let go (a reload's click a tenth of a second late is worse than
// none), said once a clip. The next time it's there. Run by src/sounds.cpp's thread. Pure: tools/soundsinsidetest.cpp.

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace soundwait {

constexpr double kMostMs = 80.0;
constexpr size_t kMost = 16;

template <class Asked>
class Waiting {
public:
    // Asked for at that time (ms). False: too many wait (let go).
    bool Put(Asked asked, double at) {
        if (waiting_.size() >= kMost)
            return false;
        waiting_.push_back({std::move(asked), at});
        return true;
    }
    bool Empty() const { return waiting_.empty(); }
    // The time (ms) till the first of them is given up; `most` with none.
    double Left(double now, double most) const {
        double left = most;
        for (const Entry& e : waiting_)
            left = std::min(left, e.at + kMostMs - now);
        return std::max(left, 0.0);
    }
    // Each that's ready played, in the order asked; each that waited too long given up: late(asked, whether it's the clip's first time).
    template <class Ready, class Play, class Late>
    void Look(double now, Ready ready, Play play, Late late) {
        for (size_t i = 0; i < waiting_.size();) {
            const bool there = ready(waiting_[i].asked);
            if (!there && now - waiting_[i].at < kMostMs) {
                ++i;
                continue;
            }
            const Entry e = std::move(waiting_[i]);
            waiting_.erase(waiting_.begin() + static_cast<std::ptrdiff_t>(i));
            if (there && now - e.at < kMostMs + 20.0) {  // (looked for a moment late, as another sound was started)
                play(e.asked);
                continue;
            }
            const bool first = std::find(said_.begin(), said_.end(), e.asked.name) == said_.end();
            if (first)
                said_.push_back(e.asked.name);
            late(e.asked, first);
        }
    }

private:
    struct Entry {
        Asked asked;
        double at;
    };
    std::vector<Entry> waiting_;
    std::vector<std::string> said_;
};

}  // namespace soundwait
