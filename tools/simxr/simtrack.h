#pragma once
// The simulated headset's head, hands and buttons over time (issue #25): what simxr.cpp, an OpenXR runtime for the bench, answers the mod with.
// A script moves them; nothing else does. Engine-free and runtime-free: tools/simxrtest.cpp checks it.
//
// A script is text, one step a line, '#' starting a comment:
//
//   <time> head  <x> <y> <z> [<yaw> <pitch> <roll>] [over <s> [linear]]     linear: at one speed (a recording's frames, src/inputrec.h)
//   <time> left|right <x> <y> <z> [<yaw> <pitch> <roll>] [over <s>]    the hand moved there; seen again if it was lost
//   <time> left|right <control> <value> [over <s>]                     trigger, squeeze, a, b, x, y, menu, thumb, stickclick, trigger.touch ...
//   <time> left|right <control> tap [<s>]                              1, then 0 after that long (0.15 s)
//   <time> left|right stick <x> <y>
//   <time> left|right lost | seen                                      tracking lost; back where the hand now is
//   <time> headset on | off                                            taken off: no frames asked for, no controllers
//   <time> buzz refused | taken                                       every pulse given an error, as by a runtime that can't play it; taken again
//   <time> recenter                                                    the runtime's own recenter: the space moved to the head
//   <time> save <name>                                                 the next picture handed over, one file an eye: <name>_left.bmp, <name>_right.bmp
//   <time> say <words>                                                 into simxr.log
//
// <time>: seconds from the script's start; "+<s>" counts from the step before. Places are metres in the room's own space: x right, y up, -z ahead, the
// head at 0 0 0 to begin with (the floor is at -1.6). Angles are degrees: yaw + turns left, pitch + looks up, roll + tips to the left. A hand's angles
// are where its controller points (OpenXR's aim), its place the palm's (the grip). Angles left out stay as they were.
//
// A new script starts from wherever the last one left everything, so short scripts sent one after another add up.

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <deque>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace simtrack {

struct Vec {
    float x = 0, y = 0, z = 0;
};
struct Quat {
    float x = 0, y = 0, z = 0, w = 1;
};
struct Pose {
    Quat q;
    Vec p;
};

inline Vec operator+(const Vec& a, const Vec& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec operator-(const Vec& a, const Vec& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec operator*(const Vec& a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline Quat operator*(const Quat& a, const Quat& b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
inline Quat Conjugate(const Quat& q) { return {-q.x, -q.y, -q.z, q.w}; }
inline Quat Normalized(const Quat& q) {
    const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return n > 1e-9f ? Quat{q.x / n, q.y / n, q.z / n, q.w / n} : Quat{};
}
inline Vec Turn(const Quat& q, const Vec& v) {
    const Quat r = q * Quat{v.x, v.y, v.z, 0.0f} * Conjugate(q);
    return {r.x, r.y, r.z};
}
// b in a's place: a pose given in a's frame, in the frame a is given in.
inline Pose operator*(const Pose& a, const Pose& b) { return {Normalized(a.q * b.q), a.p + Turn(a.q, b.p)}; }
inline Pose Inverse(const Pose& a) {
    const Quat q = Conjugate(a.q);
    return {q, Turn(q, a.p * -1.0f)};
}

constexpr float kDegree = 3.14159265358979f / 180.0f;

// Yaw about the room's up, then pitch about the turned right, then roll about the way it points.
inline Quat FromAngles(float yaw, float pitch, float roll) {
    const float y = yaw * kDegree / 2, p = pitch * kDegree / 2, r = roll * kDegree / 2;
    return Normalized(Quat{0, std::sin(y), 0, std::cos(y)} * Quat{std::sin(p), 0, 0, std::cos(p)} * Quat{0, 0, std::sin(r), std::cos(r)});
}

inline float Dot(const Quat& a, const Quat& b) { return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w; }
inline Quat Slerp(const Quat& a, Quat b, float t) {
    float d = Dot(a, b);
    if (d < 0)
        b = {-b.x, -b.y, -b.z, -b.w}, d = -d;
    if (d > 0.9995f)
        return Normalized({a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t});
    const float whole = std::acos(d), s = std::sin(whole), from = std::sin((1 - t) * whole) / s, to = std::sin(t * whole) / s;
    return Normalized({a.x * from + b.x * to, a.y * from + b.y * to, a.z * from + b.z * to, a.w * from + b.w * to});
}
// The angle between two turns, degrees.
inline float Apart(const Quat& a, const Quat& b) { return 2.0f * std::acos(std::min(1.0f, std::fabs(Dot(a, b)))) / kDegree; }

// The turn from `a` to `b` as radians a second about each of the room's axes, over dt seconds.
inline Vec Spin(const Quat& a, const Quat& b, float dt) {
    Quat d = b * Conjugate(a);
    if (d.w < 0)
        d = {-d.x, -d.y, -d.z, -d.w};
    const float s = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
    if (s < 1e-7f || dt <= 0)
        return {};
    const float rate = 2.0f * std::atan2(s, d.w) / dt / s;
    return {d.x * rate, d.y * rate, d.z * rate};
}

enum Part { kLeft = 0, kRight = 1, kHead = 2, kParts = 3 };

// One thing over time: from a value to another, eased at both ends (a hand starts and stops, and its speed has no steps).
template <class T>
struct Move {
    T from{}, to{};
    double start = 0, length = 0;
    bool linear = false;
    float Share(double t) const {
        if (length <= 0 || t >= start + length)
            return 1.0f;
        if (t <= start)
            return 0.0f;
        const float s = static_cast<float>((t - start) / length);
        return linear ? s : s * s * (3 - 2 * s);
    }
};
inline Pose At(const Move<Pose>& m, double t) {
    const float s = m.Share(t);
    return {Slerp(m.from.q, m.to.q, s), m.from.p + (m.to.p - m.from.p) * s};
}
inline float At(const Move<float>& m, double t) { return m.from + (m.to - m.from) * m.Share(t); }

enum class Do { kPose, kControl, kSeen, kHeadset, kRecenter, kSave, kSay, kBuzz };

struct Step {
    double at = 0;
    Do what = Do::kSay;
    int part = kHead;
    Vec place;
    bool turned = false;
    float yaw = 0, pitch = 0, roll = 0;
    double over = 0;
    bool linear = false;
    std::string name;  // the control's OpenXR name after "input/", a save's file, or the words
    float value = 0;
};

// A control's short name as the rest of its OpenXR path, or empty for one no controller here has.
inline std::string ControlPath(std::string_view name) {
    static const std::map<std::string, std::string, std::less<>> known = {
        {"trigger", "trigger/value"},       {"trigger.touch", "trigger/touch"}, {"squeeze", "squeeze/value"},  {"a", "a/click"},
        {"a.touch", "a/touch"},             {"b", "b/click"},                   {"b.touch", "b/touch"},        {"x", "x/click"},
        {"x.touch", "x/touch"},             {"y", "y/click"},                   {"y.touch", "y/touch"},        {"menu", "menu/click"},
        {"thumb", "thumbstick/touch"},      {"stickclick", "thumbstick/click"}, {"stickx", "thumbstick/x"},    {"sticky", "thumbstick/y"},
        {"trackpad", "trackpad/force"},     {"thumbrest", "thumbrest/touch"}};
    const auto it = known.find(name);
    return it == known.end() ? std::string() : it->second;
}

// A script read into its steps, in time order. False, with the line and the reason in `why`, for anything not understood: nothing half-read.
inline bool Parse(std::string_view text, std::vector<Step>& out, std::string& why) {
    out.clear();
    int lineNumber = 0;
    double last = 0;
    size_t at = 0;
    while (at < text.size()) {
        size_t end = text.find('\n', at);
        if (end == std::string_view::npos)
            end = text.size();
        std::string_view line = text.substr(at, end - at);
        at = end + 1;
        ++lineNumber;
        line = line.substr(0, line.find('#'));
        std::vector<std::string> w;
        for (size_t i = 0; i < line.size();) {
            while (i < line.size() && (line[i] == ' ' || line[i] == '\t' || line[i] == '\r'))
                ++i;
            const size_t from = i;
            while (i < line.size() && line[i] != ' ' && line[i] != '\t' && line[i] != '\r')
                ++i;
            if (i > from)
                w.emplace_back(line.substr(from, i - from));
        }
        if (w.empty())
            continue;
        auto fail = [&](const std::string& reason) {
            out.clear();
            why = "line " + std::to_string(lineNumber) + ": " + reason;
            return false;
        };
        auto number = [](const std::string& s, double& v) {
            char* stop = nullptr;
            v = std::strtod(s.c_str(), &stop);
            return !s.empty() && stop && *stop == 0 && std::isfinite(v);
        };
        double time = 0;
        const bool after = w[0][0] == '+';
        if (!number(after ? w[0].substr(1) : w[0], time) || time < 0)
            return fail("no time first ('" + w[0] + "')");
        if (w.size() < 2)
            return fail("a time alone");
        Step s;
        s.at = after ? last + time : time;
        if (s.at < last)
            return fail("earlier than the step before it");
        last = s.at;

        double over = 0;
        bool hasOver = false;
        if (w.size() >= 5 && w.back() == "linear" && w[w.size() - 3] == "over") {
            s.linear = true;
            w.pop_back();
        }
        if (w.size() >= 4 && w[w.size() - 2] == "over") {
            if (!number(w.back(), over) || over < 0)
                return fail("'over' without its seconds");
            hasOver = true;
            w.resize(w.size() - 2);
        }
        s.over = over;
        const std::string& who = w[1];
        if (who == "say") {
            for (size_t i = 2; i < w.size(); ++i)
                s.name += (i > 2 ? " " : "") + w[i];
            s.what = Do::kSay;
        } else if (who == "save" && w.size() == 3) {
            // (a plain name: these pictures go beside the runtime and nowhere else)
            if (w[2].find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-") != std::string::npos)
                return fail("a picture's name is letters, digits, - and _ ('" + w[2] + "')");
            s.what = Do::kSave;
            s.name = w[2];
        } else if (who == "recenter" && w.size() == 2) {
            s.what = Do::kRecenter;
        } else if (who == "headset" && w.size() == 3 && (w[2] == "on" || w[2] == "off")) {
            s.what = Do::kHeadset;
            s.value = w[2] == "on" ? 1.0f : 0.0f;
        } else if (who == "buzz" && w.size() == 3 && (w[2] == "refused" || w[2] == "taken")) {
            s.what = Do::kBuzz;
            s.value = w[2] == "refused" ? 1.0f : 0.0f;
        } else if (who == "head" || who == "left" || who == "right") {
            s.part = who == "head" ? kHead : who == "left" ? kLeft : kRight;
            if (w.size() < 3)
                return fail("nothing for the " + who + " to do");
            double v[6] = {};
            if (number(w[2], v[0])) {
                const size_t n = w.size() - 2;
                if (n != 3 && n != 6)
                    return fail("a place is x y z, or x y z yaw pitch roll");
                for (size_t i = 0; i < n; ++i)
                    if (!number(w[2 + i], v[i]))
                        return fail("not a number: '" + w[2 + i] + "'");
                s.what = Do::kPose;
                s.place = {static_cast<float>(v[0]), static_cast<float>(v[1]), static_cast<float>(v[2])};
                s.turned = n == 6;
                s.yaw = static_cast<float>(v[3]), s.pitch = static_cast<float>(v[4]), s.roll = static_cast<float>(v[5]);
            } else if (s.part == kHead) {
                return fail("the head only moves");
            } else if ((w[2] == "lost" || w[2] == "seen") && w.size() == 3) {
                s.what = Do::kSeen;
                s.value = w[2] == "seen" ? 1.0f : 0.0f;
            } else if (w[2] == "stick" && w.size() == 5) {
                double y = 0;
                if (!number(w[3], v[0]) || !number(w[4], y) || std::fabs(v[0]) > 1 || std::fabs(y) > 1)
                    return fail("the stick is two numbers from -1 to 1");
                s.what = Do::kControl;
                s.name = ControlPath("stickx");
                s.value = static_cast<float>(v[0]);
                out.push_back(s);
                s.name = ControlPath("sticky");
                s.value = static_cast<float>(y);
            } else {
                s.name = ControlPath(w[2]);
                if (s.name.empty())
                    return fail("no control called '" + w[2] + "'");
                s.what = Do::kControl;
                if (w.size() >= 4 && w[3] == "tap" && w.size() <= 5 && !hasOver) {
                    double held = 0.15;
                    if (w.size() == 5 && (!number(w[4], held) || held <= 0))
                        return fail("a tap's length isn't a number");
                    s.value = 1;
                    out.push_back(s);
                    s.at += held;
                    s.value = 0;
                } else if (w.size() == 4 && number(w[3], v[0]) && std::fabs(v[0]) <= 1) {
                    s.value = static_cast<float>(v[0]);
                } else {
                    return fail("a control takes a number from -1 to 1, or tap");
                }
            }
        } else {
            return fail("not understood: '" + who + "'");
        }
        out.push_back(s);
    }
    std::stable_sort(out.begin(), out.end(), [](const Step& a, const Step& b) { return a.at < b.at; });
    return true;
}

// When the last step, its movement included, is over.
inline double Length(const std::vector<Step>& steps) {
    double end = 0;
    for (const Step& s : steps)
        end = std::max(end, s.at + s.over);
    return end;
}

// Where the hands are with no script: held out in front of the belly, pointing ahead, as someone standing at ease with the controllers.
constexpr Vec kRest[2] = {{-0.18f, -0.45f, -0.30f}, {0.18f, -0.45f, -0.30f}};

// How far ahead a script's movements are laid down before they begin: a picture asks where the hands will be when it's shown, a frame or two on.
constexpr double kAhead = 0.1;

// Everything as it is. Steps are applied in time order, each at its own time; movements may be given up to kAhead before they begin.
class World {
public:
    World() {
        for (int i = 0; i < 2; ++i)
            part_[i].front().from.p = part_[i].front().to.p = kRest[i];
    }
    void Apply(const Step& s, double now) {
        if (s.what == Do::kPose) {
            std::deque<Move<Pose>>& moves = part_[s.part];
            Move<Pose> m;
            m.from = Along(s.part, now);
            m.linear = s.linear;
            if (s.turned)
                yaw_[s.part] = s.yaw, pitch_[s.part] = s.pitch, roll_[s.part] = s.roll;
            m.to = {FromAngles(yaw_[s.part], pitch_[s.part], roll_[s.part]), s.place};
            m.start = now, m.length = s.over;
            // (kept a second back: nothing asks further)
            while (moves.size() > 1 && moves[1].start < now - 1.0)
                moves.pop_front();
            moves.push_back(m);
            if (s.part != kHead)
                seen_[s.part] = true;
        } else if (s.what == Do::kControl) {
            Move<float>& m = control_[s.part][s.name];
            m.from = simtrack::At(m, now);
            m.to = s.value;
            m.start = now, m.length = s.over;
            m.linear = s.linear;
        } else if (s.what == Do::kSeen) {
            seen_[s.part] = s.value > 0;
        } else if (s.what == Do::kHeadset) {
            worn_ = s.value > 0;
        } else if (s.what == Do::kRecenter) {
            // The head becomes 0 0 0, ahead where it looks: its yaw alone, as a runtime does it.
            const Pose head = At(kHead, now);
            const Vec ahead = Turn(head.q, {0, 0, -1});
            const float yaw = std::atan2(-ahead.x, -ahead.z);
            origin_ = origin_ * Pose{{0, std::sin(yaw / 2), 0, std::cos(yaw / 2)}, head.p};
        }
    }
    // A new script takes over: what the last one had laid down and not begun is gone.
    void Cut(double now) {
        for (std::deque<Move<Pose>>& moves : part_)
            while (moves.size() > 1 && moves.back().start > now)
                moves.pop_back();
    }
    // In the room as it is recentered now. A hand's is its aim's turn at its palm's place.
    Pose At(int part, double t) const { return Inverse(origin_) * Along(part, t); }
    float Control(int side, const std::string& name, double t) const {
        const auto it = control_[side].find(name);
        return it == control_[side].end() ? 0.0f : simtrack::At(it->second, t);
    }
    bool Seen(int side) const { return seen_[side]; }
    bool Worn() const { return worn_; }

private:
    // The last movement begun by then.
    Pose Along(int part, double t) const {
        const std::deque<Move<Pose>>& moves = part_[part];
        size_t i = moves.size() - 1;
        while (i > 0 && moves[i].start > t)
            --i;
        return simtrack::At(moves[i], t);
    }

    std::deque<Move<Pose>> part_[kParts] = {std::deque<Move<Pose>>(1), std::deque<Move<Pose>>(1), std::deque<Move<Pose>>(1)};
    float yaw_[kParts] = {}, pitch_[kParts] = {}, roll_[kParts] = {};
    std::map<std::string, Move<float>> control_[2];
    bool seen_[2] = {true, true};
    bool worn_ = true;
    Pose origin_;
};

}  // namespace simtrack
