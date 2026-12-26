#pragma once
// Where each controller senses a finger's touch (the paths added to its suggested bindings for weapon.txt "fingerfollow" and "triggerfinger"), in what
// turn they're tried, and whether a weapon.txt asks for them at all. Pure, no runtime calls: src/fingerfollow.cpp does the suggesting,
// tools/fingerrulestest.cpp runs the turns on a pretend runtime, tools/xrprofilestest.cpp checks every path against the profiles' own lists.

#include <vector>

#include "weaponwords.h"

namespace fingertouches {

struct Paths {
    const char* profile;
    std::vector<const char*> on[2][3];  // [the left, the right][the trigger, the grip, the thumb], after "/user/hand/<hand>/input/"
    bool pullIsTouch = false;           // its grip's squeeze/value senses the fingers themselves (the Index's; what squeezes it is squeeze/force): fingerrules::Sense
};

inline const std::vector<Paths>& Profiles() {
    static const std::vector<Paths> kProfiles = {
        {"/interaction_profiles/valve/index_controller",
         {{{"trigger/touch"}, {}, {"trackpad/touch", "a/touch", "b/touch"}}, {{"trigger/touch"}, {}, {"trackpad/touch", "a/touch", "b/touch"}}}, true},
        {"/interaction_profiles/oculus/touch_controller",
         {{{"trigger/touch"}, {}, {"thumbrest/touch", "x/touch", "y/touch"}}, {{"trigger/touch"}, {}, {"thumbrest/touch", "a/touch", "b/touch"}}}},
        {"/interaction_profiles/valve/frame_controller",
         {{{"trigger/touch"}, {"squeeze/touch"}, {"dpad_up/touch", "dpad_down/touch", "dpad_left/touch", "dpad_right/touch", "view/touch"}},
          {{"trigger/touch"}, {"squeeze/touch"}, {"a/touch", "b/touch", "x/touch", "y/touch", "menu/touch"}}}},
        {"/interaction_profiles/htc/vive_focus3_controller",
         {{{"trigger/touch"}, {"squeeze/touch"}, {"thumbrest/touch"}}, {{"trigger/touch"}, {"squeeze/touch"}, {"thumbrest/touch"}}}},
        {"/interaction_profiles/bytedance/pico4_controller",
         {{{"trigger/touch"}, {}, {"x/touch", "y/touch"}}, {{"trigger/touch"}, {}, {"a/touch", "b/touch"}}}},
    };
    return kProfiles;
}

// A weapon.txt's text names either word, on or off: only then are the touches bound at the start (they can't be later), so a player without the words
// has the controllers' bindings exactly as they were, and a session that has a line can switch it live.
inline bool Named(const char* text) {
    return weaponwords::WordAt(text, "fingerfollow") || weaponwords::WordAt(text, "triggerfinger");
}

// One profile's suggestion in turn. attempt(n): suggest with the touches of the first n fingers (3 the trigger, the grip and the thumb; 0 as given), true
// when it was taken. have: which of the three the profile has. All of them first; refused, exactly as given, and refused then too the runtime doesn't know
// the profile: no more tries. Else with fewer (one path a runtime doesn't know refuses the whole; the last one taken stays). Returns how many went in.
template <class Attempt>
int InTurn(const bool have[3], Attempt&& attempt, bool& taken) {
    int n = 3;
    while (n > 0 && !have[n - 1])
        --n;
    taken = attempt(n);
    if (taken || n == 0)
        return taken ? n : 0;
    taken = attempt(0);
    if (!taken)
        return 0;
    for (--n; n > 0; --n)
        if (have[n - 1] && attempt(n))
            return n;
    return 0;
}

}  // namespace fingertouches
