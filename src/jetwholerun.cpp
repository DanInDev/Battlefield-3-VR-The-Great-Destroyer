// The pilot's whole body in the jet's back seat: the game's side (jetwholerun.h; where and how in jetwhole.h).

#include "jetwholerun.h"

#include <windows.h>

#include <cmath>
#include <cstring>

#include "jetgrips.h"
#include "jetgripsrun.h"
#include "log.h"

namespace jetwholerun {

void ReadWords(char* text) {
    const bool on = jetwhole::TakeLine(text);
    if (g_on.exchange(on, std::memory_order_relaxed) != on)
        Log("Jet body: %s", on ? "on (weapon.txt jetwhole 1, the default): in the jet's back seat the pilot's whole body where she sits, your arms on it"
                               : "off (weapon.txt jetwhole 0): in the jet's back seat her arms alone");
}

const jetwhole::Worn* Step(const seathands::Hands* hands, const float* turn, const float* at) {
    enum class Is { kNew, kNoRoom, kNear, kNoArm, kDrawn };
    static jetwhole::Worn s_worn;  // (one thread's: the drawing's)
    static Is s_said = Is::kNew;
    static ULONGLONG s_since = 0;
    static uint32_t s_drawn = 0;
    if (!hands || !On()) {
        s_said = Is::kNew, s_since = 0;
        return nullptr;
    }
    const ULONGLONG now = GetTickCount64();
    const uint32_t drawn = g_drawn.load(std::memory_order_relaxed);
    if (!s_since)
        s_since = now, s_drawn = drawn;
    float shift[3], seatFromHead[12] = {};
    Is is = Is::kNoRoom;
    jetwhole::Pose pose;
    s_worn.body.have = false;
    if (jetgripsrun::RoomShift(shift)) {
        float room[12], headFromSeat[12];
        for (int i = 0; i < 3; ++i) {
            std::memcpy(room + 4 * i, turn + 3 * i, 3 * sizeof(float));
            room[4 * i + 3] = at[i];
        }
        jetgrips::IntoMesh(shift, room, seatFromHead);
        jetwhole::Inverse(seatFromHead, headFromSeat);
        pose = jetwhole::Sit(seatFromHead);
        jetwhole::Place(pose, headFromSeat, s_worn.body);
        is = !s_worn.body.have ? Is::kNear : jetwhole::Join(*hands, s_worn) ? Is::kDrawn : Is::kNoArm;
    }
    // Said as it changes: her body from the first picture it was drawn in, the rest once it has lasted half a second.
    if (is == s_said) {
        s_since = now, s_drawn = drawn;
    } else if (is == Is::kDrawn ? drawn != s_drawn : now - s_since >= 500) {
        s_said = is, s_since = now, s_drawn = drawn;
        if (is == Is::kNoRoom) {
            Log("Jet body: her arms alone: where the headset's room stands in the jet isn't known yet (no picture of the seat's own)");
        } else if (is == Is::kNear) {
            Log("Jet body: her arms alone: an eye %.1f cm from her trunk however low she sits (under %.1f she isn't drawn)", pose.clear * 100.0f, jetwhole::kTooNear * 100.0f);
        } else if (is == Is::kNoArm) {
            Log("Jet body: her arms alone: a hand is seen but no arm was solved from it (arms.txt off?), so there is no sleeve to her shoulder");
        } else {
            float hisNeck[3];
            seathands::At(seatFromHead, jetwhole::kNeckAt, hisNeck);
            float reach[2] = {};
            for (int s = 0; s < 2; ++s)
                if (s_worn.arm[s].have) {
                    const float elbow[3] = {s == 0 ? armik::kElbow[0] : -armik::kElbow[0], armik::kElbow[1], armik::kElbow[2]};
                    float e[3];
                    seathands::At(s_worn.arm[s].upper, elbow, e);
                    for (int i = 0; i < 3; ++i)
                        reach[s] += (e[i] - s_worn.body.shoulder[s][i]) * (e[i] - s_worn.body.shoulder[s][i]);
                    reach[s] = std::sqrt(reach[s]);
                }
            const float off[3] = {pose.neck[0] - hisNeck[0], pose.neck[1] - hisNeck[1], pose.neck[2] - hisNeck[2]};
            Log("Jet body: the pilot's whole body drawn where she sits, your arms on it (weapon.txt jetwhole 1, the default): her hips %.0f cm under your eyes and %.0f cm behind them, her collar "
                "%.1f cm from your neck and %.1f cm from the nearer eye, leant %.0f degrees ahead and %.0f to the left, sunk %.1f cm; shoulder to elbow left %.1f cm (gives %.1f), right %.1f (gives %.1f)",
                (seatFromHead[7] - jetwhole::kHerHips[1]) * 100.0f, (seatFromHead[11] - jetwhole::kHerHips[2]) * 100.0f, std::sqrt(off[0] * off[0] + off[1] * off[1] + off[2] * off[2]) * 100.0f, pose.clear * 100.0f,
                pose.ahead / jetwhole::kDeg, pose.side / jetwhole::kDeg, pose.sunk * 100.0f, reach[0] * 100.0f, s_worn.arm[0].gives * 100.0f, reach[1] * 100.0f, s_worn.arm[1].gives * 100.0f);
        }
    }
    return s_worn.body.have ? &s_worn : nullptr;
}

}  // namespace jetwholerun
