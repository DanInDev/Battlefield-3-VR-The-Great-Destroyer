#pragma once
// A VR player's pose lines kept and played back (issue #66, #25): the pose bridge (posebridge.cpp) keeps the last kKeepMs of the lines it
// publishes; GET /record/save writes them beside the DLL as poserec.txt, and GET /replay/start serves a saved file back at its own timing, in
// a loop, as if a headset were there. So the real stream of a headset session (its rate, its noise, the hands' recoil) reaches the client Lua,
// the server and a mirrored VR_Stand on the bench, where the monitor can watch what the headset showed.
//
// The file: a first line "bf3vr-poses 1", then one line a pose: the milliseconds since the first pose, a tab, the pose line as posewire.h
// formats it. Engine-free: tools/poserectest.cpp checks it.

#include <algorithm>
#include <cstdlib>
#include <deque>
#include <string>
#include <string_view>
#include <vector>

namespace poserec {

constexpr unsigned long long kKeepMs = 60000;
constexpr char kHead[] = "bf3vr-poses 1";

struct Line {
    unsigned long long ms = 0;  // since the first line (a file's), or the tick it was published (the ring's)
    std::string text;
};

// The newest lines, none older than kKeepMs before the newest.
class Ring {
public:
    void Push(unsigned long long ms, std::string_view text) {
        if (text.empty() || text.find('\n') != std::string_view::npos)
            return;  // (one pose a line: a line with a break would split in the file)
        lines_.push_back({ms, std::string(text)});
        while (!lines_.empty() && ms - lines_.front().ms > kKeepMs)
            lines_.pop_front();
    }
    size_t Size() const { return lines_.size(); }
    unsigned long long SpanMs() const { return lines_.empty() ? 0 : lines_.back().ms - lines_.front().ms; }
    // The file's text: the head, then each line's time since the first.
    std::string Dump() const {
        std::string out = std::string(kHead) + "\n";
        for (const Line& l : lines_)
            out += std::to_string(l.ms - lines_.front().ms) + "\t" + l.text + "\n";
        return out;
    }

private:
    std::deque<Line> lines_;
};

// A saved file read: its lines in time order. False (with why) for anything else, nothing half-read.
inline bool Read(std::string_view file, std::vector<Line>& out, std::string* why = nullptr) {
    out.clear();
    auto fail = [&](const char* reason) {
        out.clear();
        if (why)
            *why = reason;
        return false;
    };
    size_t at = 0;
    bool head = false;
    unsigned long long last = 0;
    while (at < file.size()) {
        size_t end = file.find('\n', at);
        if (end == std::string_view::npos)
            end = file.size();
        std::string_view line = file.substr(at, end - at);
        at = end + 1;
        if (!line.empty() && line.back() == '\r')
            line.remove_suffix(1);
        if (line.empty())
            continue;
        if (!head) {
            if (line != kHead)
                return fail("not a pose recording (its first line isn't \"bf3vr-poses 1\")");
            head = true;
            continue;
        }
        const size_t tab = line.find('\t');
        if (tab == 0 || tab == std::string_view::npos || tab + 1 >= line.size())
            return fail("a line without its time and pose");
        const std::string number(line.substr(0, tab));
        char* stop = nullptr;
        const unsigned long long ms = std::strtoull(number.c_str(), &stop, 10);
        if (stop == nullptr || *stop != 0 || ms < last)
            return fail("a time that isn't a number or goes back");
        last = ms;
        out.push_back({ms, std::string(line.substr(tab + 1))});
    }
    if (!head)
        return fail("an empty file");
    if (out.empty())
        return fail("no poses in it");
    return true;
}

// The loop's length: the recording's span plus one typical gap (its median), so the last pose doesn't hold twice as long or the first come
// at once after it. One line: 1 ms.
inline unsigned long long LoopMs(const std::vector<Line>& lines) {
    if (lines.size() < 2)
        return 1;
    std::vector<unsigned long long> gaps;
    for (size_t i = 1; i < lines.size(); ++i)
        gaps.push_back(lines[i].ms - lines[i - 1].ms);
    std::nth_element(gaps.begin(), gaps.begin() + gaps.size() / 2, gaps.end());
    const unsigned long long gap = gaps[gaps.size() / 2] > 0 ? gaps[gaps.size() / 2] : 1;
    return lines.back().ms - lines.front().ms + gap;
}

// Which line plays at `elapsed` ms after the replay started: the last one whose time has come, the loop starting over after `loop` ms
// (LoopMs, worked out once by the caller).
inline size_t At(const std::vector<Line>& lines, unsigned long long elapsed, unsigned long long loop) {
    if (lines.empty())
        return 0;
    const unsigned long long t = lines.front().ms + elapsed % (loop > 0 ? loop : 1);
    size_t lo = 0, hi = lines.size();
    while (hi - lo > 1) {
        const size_t mid = (lo + hi) / 2;
        if (lines[mid].ms <= t)
            lo = mid;
        else
            hi = mid;
    }
    return lo;
}

}  // namespace poserec
