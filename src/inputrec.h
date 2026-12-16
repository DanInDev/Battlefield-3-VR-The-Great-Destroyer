#pragma once
// The headset's head, controllers and buttons written down as they come (issue #25), as a script the bench's simulated headset plays back
// (tools/simxr/simtrack.h's format): what the owner did once in the headset, the bench does again after any change. weapon.txt "inputrec 1" starts
// inputrec.txt beside the DLL, "inputrec 0" ends it. Everything raw as the runtime gives it, in the room's own space (a recenter moves nothing in it);
// no name, no picture, no sound. Engine-free: tools/simxrtest.cpp writes one and plays it.

#include <cmath>
#include <cstdio>
#include <string>

namespace inputrec {

struct Place {
    float q[4] = {0, 0, 0, 1};  // x y z w
    float p[3] = {};
    bool tracked = true;
};

// The controls written, by the script's own names; a hand's without one stays 0.
enum Control { kTrigger, kSqueeze, kA, kB, kX, kY, kMenu, kStickClick, kThumb, kStickX, kStickY, kControls };
inline constexpr const char* kName[kControls] = {"trigger", "squeeze", "a", "b", "x", "y", "menu", "stickclick", "thumb", "stickx", "sticky"};

struct Frame {
    double at = 0;  // seconds, any start
    Place head;
    Place hand[2];  // the grip's place with its aim's turn (AimOfGrip)
    float control[2][kControls] = {};
};

// A grip's turn as its controller's aim: the script turns a hand by its aim, 60 degrees about the right from the grip on a Touch (simxr.cpp's
// kGripFromAim, the mod's own standin.txt).
inline void AimOfGrip(const float grip[4], float aim[4]) {
    const float x = -0.5f, w = 0.8660254f;
    aim[0] = grip[3] * x + grip[0] * w;
    aim[1] = grip[1] * w + grip[2] * x;
    aim[2] = grip[2] * w - grip[1] * x;
    aim[3] = grip[3] * w - grip[0] * x;
}

// A turn as the script's yaw, pitch and roll, degrees (yaw about the room's up, then pitch, then roll).
inline void Angles(const float q[4], float& yaw, float& pitch, float& roll) {
    const float x = q[0], y = q[1], z = q[2], w = q[3], d = 180.0f / 3.14159265358979f;
    const float s = 2 * (x * w - y * z);
    pitch = std::asin(s > 1 ? 1.0f : s < -1 ? -1.0f : s) * d;
    if (std::fabs(s) > 0.99999f) {  // (straight up or down: the roll taken as none)
        yaw = std::atan2(-2 * (x * z - y * w), 1 - 2 * (y * y + z * z)) * d;
        roll = 0;
        return;
    }
    yaw = std::atan2(2 * (x * z + y * w), 1 - 2 * (x * x + y * y)) * d;
    roll = std::atan2(2 * (x * y + z * w), 1 - 2 * (x * x + z * z)) * d;
}

class Writer {
public:
    // This frame's lines. The poses go from the last frame's to this one's over the time between them; a control only as it changes.
    std::string Add(const Frame& f) {
        std::string out;
        if (!begun_)
            from_ = last_ = f.at;
        const double at = f.at - from_, was = last_ - from_;
        if (begun_ && at <= was)
            return out;  // (two reads of one frame)
        char line[200];
        auto pose = [&](const char* who, const Place& p) {
            float yaw, pitch, roll;
            Angles(p.q, yaw, pitch, roll);
            int n = std::snprintf(line, sizeof(line), "%.4f %s %.4f %.4f %.4f %.2f %.2f %.2f", was, who, p.p[0], p.p[1], p.p[2], yaw, pitch, roll);
            if (begun_)
                std::snprintf(line + n, sizeof(line) - static_cast<size_t>(n), " over %.4f linear", at - was);
            out += line;
            out += '\n';
        };
        static const char* const hands[2] = {"left", "right"};
        pose("head", f.head);
        for (int i = 0; i < 2; ++i)
            if (f.hand[i].tracked)
                pose(hands[i], f.hand[i]);
        for (int i = 0; i < 2; ++i) {
            if (f.hand[i].tracked != tracked_[i]) {
                std::snprintf(line, sizeof(line), "%.4f %s %s\n", at, hands[i], f.hand[i].tracked ? "seen" : "lost");
                out += line;
                tracked_[i] = f.hand[i].tracked;
            }
            for (int c = 0; c < kControls; ++c) {
                const float v = std::round(f.control[i][c] * 100.0f) / 100.0f;
                if (v == control_[i][c] || !std::isfinite(v))
                    continue;
                control_[i][c] = v;
                std::snprintf(line, sizeof(line), "%.4f %s %s %.2f\n", at, hands[i], kName[c], v);
                out += line;
            }
        }
        begun_ = true;
        last_ = f.at;
        return out;
    }
    double Seconds() const { return last_ - from_; }

private:
    bool begun_ = false;
    double from_ = 0, last_ = 0;
    bool tracked_[2] = {true, true};
    float control_[2][kControls] = {};
};

}  // namespace inputrec
