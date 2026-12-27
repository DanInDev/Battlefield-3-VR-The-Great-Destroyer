#pragma once

// On which of Windows' outputs the mod's own sounds play: where the game's do, and after them when they move (the headset's link lost and back, another
// output made the default in the middle of a level, a headset taken to another program). Decided here from what src/sounds.cpp finds: which outputs are
// there, which of them have this process's sound on them, which is Windows' default for games.
//
// This process's sound is the game's and the mod's own together, which Windows doesn't tell apart. So an output with sound on it that isn't the mod's is
// the game's; whether the game still plays on the mod's own output can't be seen. Hence:
//   - moved only when two looks running say the same, Windows' default too (a look every 5 s, the second 1 s after the first);
//   - back to an output they left as soon as the game is known to have come back to it: its sound was off that output since, or Windows made it the default
//     again since. Without either sign (it was there at every look: gone and back between two of them, or the game plays on two at once) a minute after they
//     left it, and each further time such a return is made after twice as long: never on the wrong one for good, hardly to and fro. If the mod's own output
//     went away: at once to where the game plays, or to Windows' default.
//   - the looks (some milliseconds) wait for 300 ms without a sound, so that they hold none up; under steady asking they wait no longer than 1.5 s.
// Also the count of the sounds let go because too many were asked for at once. Pure: tools/soundroutetest.cpp, with made-up outputs.

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

namespace soundroute {

constexpr double kLookMs = 5000.0, kUnstartedMs = 2000.0, kAgainMs = 1000.0;  // between looks; not started yet; the second look
constexpr double kQuietMs = 300.0, kMostLateMs = 1500.0;
constexpr double kBackMs = 60000.0;       // an output left isn't gone back to sooner without a sign that the game came back to it (then twice as long, ...)
constexpr int kMostDoubled = 6;
constexpr double kNotFoundMs = 60000.0;   // the game's sound not found so long after the start: Windows' default
constexpr double kRetryMs = 10000.0;      // after a start that failed

struct Outputs {
    std::vector<std::wstring> heard;  // with this process's sound on them, Windows' default first
    std::vector<std::wstring> there;  // all that can play now
    std::wstring fallback;            // Windows' default for games; empty: none
};

enum class What { kStay, kStart, kMove };
struct Step {
    What what = What::kStay;
    std::wstring to;    // empty: XAudio2's own default
    bool game = false;  // the game plays there (else: Windows' default)
    bool lost = false;  // the mod's own output isn't there any more
};

class Route {
public:
    void Begin(double now) { begun_ = now, looked_ = now - kUnstartedMs; }
    // The sounds started on that output (empty: XAudio2's own default), or couldn't.
    void Started(double now, const std::wstring& on, bool game) {
        if (!left_.empty() && left_.back().id == on)
            left_.pop_back();
        on_ = on, game_ = game, running_ = true, failed_ = gone_ = false, looked_ = now;
        wanted_.clear(), again_ = false;
    }
    void Failed(double now) { failedAt_ = now, failed_ = true, running_ = false; }
    bool MayStart(double now) const { return !failed_ || now - failedAt_ >= kRetryMs; }
    // The engine went with its output: looked for a new one at once, Windows' default when the game's sound isn't found (no minute's wait).
    void Lost(double now) {
        running_ = false, gone_ = true, on_.clear();
        looked_ = now - kUnstartedMs;
        wanted_.clear(), again_ = false;
        left_.clear(), unsure_ = 0;
    }

    // The time till the next look is due (ms).
    double Left(double now) const { return std::max(0.0, looked_ + Every() - now); }
    // Whether to look now, the last sound having been asked for at lastAsked.
    bool Due(double now, double lastAsked) const {
        const double late = now - looked_ - Every();
        return late >= 0.0 && (now - lastAsked >= kQuietMs || late >= kMostLateMs);
    }

    // What a look found, and what to do about it. After kStart and kMove: Started or Failed.
    Step Seen(double now, const Outputs& o) {
        looked_ = now;
        const auto in = [](const std::vector<std::wstring>& list, const std::wstring& id) { return std::find(list.begin(), list.end(), id) != list.end(); };
        for (LeftOne& l : left_)
            if (!in(o.heard, l.id))
                l.quiet = true;
        Step step;
        if (running_ && !on_.empty() && !in(o.there, on_)) {
            step.lost = true;
            Lost(now);
            looked_ = now;
        }
        if (!running_) {
            if (!MayStart(now))
                return step;
            if (!o.heard.empty())
                step.what = What::kStart, step.to = o.heard.front(), step.game = true;
            else if (gone_ || now - begun_ > kNotFoundMs)
                step.what = What::kStart, step.to = o.fallback;
            return step;
        }
        std::wstring to;
        bool game = true;
        for (const std::wstring& id : o.heard)
            if (id != on_ && !Barred(now, id, o)) {
                to = id;
                break;
            }
        // (On Windows' default because the game's sound wasn't found, and it still isn't: after the default when that changes.)
        if (to.empty() && !game_ && !on_.empty() && !o.fallback.empty() && o.fallback != on_ && !Barred(now, o.fallback, o) &&
            std::none_of(o.heard.begin(), o.heard.end(), [&](const std::wstring& id) { return id != on_; }))
            to = o.fallback, game = false;
        if (to.empty() || to != wanted_ || o.fallback != wantedDefault_) {
            again_ = !to.empty();
            wanted_ = to, wantedDefault_ = o.fallback;
            return step;
        }
        for (const LeftOne& l : left_)
            if (l.id == to && !CameBack(l, o))
                unsure_ = std::min(unsure_ + 1, kMostDoubled);
        left_.erase(std::remove_if(left_.begin(), left_.end(), [&](const LeftOne& l) { return l.id == on_; }), left_.end());
        left_.push_back({on_, now, false, o.fallback});
        running_ = false;
        step.what = What::kMove, step.to = to, step.game = game;
        return step;
    }

private:
    struct LeftOne {
        std::wstring id;
        double at;
        bool quiet;  // the game's sound was off it since
        std::wstring fallback;  // Windows' default as they left it
    };
    static bool CameBack(const LeftOne& l, const Outputs& o) { return l.quiet || (o.fallback == l.id && l.fallback != l.id); }
    double Every() const { return !running_ ? kUnstartedMs : again_ ? kAgainMs : kLookMs; }
    bool Barred(double now, const std::wstring& id, const Outputs& o) const {
        for (const LeftOne& l : left_)
            if (l.id == id)
                return !CameBack(l, o) && now - l.at < kBackMs * (1 << unsure_);
        return false;
    }
    std::wstring on_, wanted_, wantedDefault_;
    int unsure_ = 0;  // returns made without a sign
    std::vector<LeftOne> left_;
    double begun_ = 0.0, looked_ = -1e12, failedAt_ = 0.0;
    bool running_ = false, game_ = false, failed_ = false, again_ = false, gone_ = false;
};

// The sounds not played because too many were asked for at once: counted, said at most once a minute.
class Dropped {
public:
    void Queue() { ++queue_; }
    void Voices() { ++voices_; }
    // The line, or empty: nothing new, or said less than a minute ago.
    std::string Line(double now) {
        if ((!queue_ && !voices_) || (said_ && now - saidAt_ < 60000.0))
            return "";
        char text[200];
        std::snprintf(text, sizeof(text), "Sounds: too many at once, not played: %d (16 already asked for), %d (16 already playing), since the last such line", queue_, voices_);
        said_ = true, saidAt_ = now, queue_ = voices_ = 0;
        return text;
    }

private:
    int queue_ = 0, voices_ = 0;
    double saidAt_ = 0.0;
    bool said_ = false;
};

}  // namespace soundroute
