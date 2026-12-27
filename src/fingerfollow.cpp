#include "fingerfollow.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <string>
#include <vector>

#include "config.h"
#include "fingerfit.h"
#include "fingeroff.h"
#include "fingerrules.h"
#include "fingertouches.h"
#include "gunshape.h"
#include "log.h"
#include "thumbstill.h"
#include "weaponwords.h"

namespace fingerfollow {
namespace {

const char* const kSide[2] = {"left", "right"};

// The words, as the reader's thread puts them on.
std::atomic<bool> g_follow{kFollowDefault}, g_trigger{kTriggerDefault};
// "fingersense N" (tests, nobody holding a controller): both hands' controls sensed as said, not as the runtime has them: 1 off the trigger, 2 off the grip,
// 4 the thumb down, added up; 8 all resting. -1 (off) with 0 or without its line.
std::atomic<int> g_pretend{-1};
bool g_lineFollow = kFollowDefault, g_lineTrigger = kTriggerDefault;
// "thumbstill" (thumbstill.h), "thumbstill 1 log" with its line every few seconds.
std::atomic<bool> g_still{thumbstill::kDefault}, g_stillLog{false};
bool g_lineStill = thumbstill::kDefault, g_lineStillLog = false;
int g_linePretend = -1;

XrInstance g_instance = XR_NULL_HANDLE;
XrAction g_touch[2][3] = {};  // [side][0 the trigger, 1 the grip, 2 the thumb]
const char* const kTouchName[3] = {"trigger", "grip", "thumb"};
bool g_made = false;
std::atomic<bool> g_unbound{false};  // the start went by without them (no word of theirs in weapon.txt then, or left out)

fingerrules::Sense g_sense[2];
fingerrules::Hand g_hand[2];
int g_saidSense[2] = {-1, -1};
float g_seconds = 0.0f;  // this frame's (Step)
bool g_pullIsTouch[2] = {};
bool g_thumbBeside[2] = {};  // the controller has more for a thumb than its stick (fingertouches::Paths), bound or not
thumbstill::Hand g_thumbDrawn[2], g_thumbFelt[2];  // each thumb as it's drawn, and by all the controller feels whatever the words say (ThumbUp)
int g_unread = 1000;     // frames (Step) since the controllers were last read (Read)
constexpr int kStale = 3;

// The joints (XR_EXT_hand_tracking).
bool g_joints = false;
XrHandTrackerEXT g_tracker[2] = {};
PFN_xrLocateHandJointsEXT g_locate = nullptr;
bool g_jointsTried = false, g_jointsSaid[2] = {};

bool On() {
    return g_follow.load(std::memory_order_relaxed) || g_trigger.load(std::memory_order_relaxed);
}

// The weapon.txt beside the mod's DLL names one of the words (its first 1023 bytes, as the reader has them).
bool NamedInFile() {
    wchar_t path[MAX_PATH];
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&NamedInFile), &self);
    GetModuleFileNameW(self, path, MAX_PATH);
    wchar_t* slash = wcsrchr(path, L'\\');
    if (!slash)
        return false;
    wcscpy_s(slash + 1, MAX_PATH - (slash + 1 - path), L"weapon.txt");
    FILE* f = nullptr;
    if (_wfopen_s(&f, path, L"rb") || !f)
        return false;
    char text[4096] = {};  // (as much of it as skin.cpp's ReadWeaponSelection reads)
    fread(text, 1, sizeof(text) - 1, f);
    fclose(f);
    return fingertouches::Named(text);
}

bool MakeOne(XrActionSet set, int side, int finger) {
    static const char* const kSaid[3] = {"trigger", "grip", "thumb rest or buttons"};
    XrActionCreateInfo ci{XR_TYPE_ACTION_CREATE_INFO};
    ci.actionType = XR_ACTION_TYPE_BOOLEAN_INPUT;
    std::snprintf(ci.actionName, sizeof(ci.actionName), "%s_%s_felt", kSide[side], kTouchName[finger]);
    std::snprintf(ci.localizedActionName, sizeof(ci.localizedActionName), "%s finger on the %s", side ? "Right" : "Left", kSaid[finger]);
    return XR_SUCCEEDED(xrCreateAction(set, &ci, &g_touch[side][finger]));
}

void ReadJoints(XrSession session, XrSpace base, XrTime time) {
    if (!g_jointsTried) {
        g_jointsTried = true;
        PFN_xrCreateHandTrackerEXT create = nullptr;
        xrGetInstanceProcAddr(g_instance, "xrCreateHandTrackerEXT", reinterpret_cast<PFN_xrVoidFunction*>(&create));
        xrGetInstanceProcAddr(g_instance, "xrLocateHandJointsEXT", reinterpret_cast<PFN_xrVoidFunction*>(&g_locate));
        for (int side = 0; side < 2 && create && g_locate; ++side) {
            XrHandTrackerCreateInfoEXT ci{XR_TYPE_HAND_TRACKER_CREATE_INFO_EXT};
            ci.hand = side ? XR_HAND_RIGHT_EXT : XR_HAND_LEFT_EXT;
            ci.handJointSet = XR_HAND_JOINT_SET_DEFAULT_EXT;
            if (XR_FAILED(create(session, &ci, &g_tracker[side])))
                g_tracker[side] = XR_NULL_HANDLE;
        }
        Log("Fingers: the runtime's finger joints: %s", g_tracker[0] && g_tracker[1] ? "read" : "asked for, but it makes none for this headset");
    }
    for (int side = 0; side < 2; ++side) {
        g_sense[side].haveCurl = false;
        if (!g_tracker[side] || !g_locate || base == XR_NULL_HANDLE)
            continue;
        XrHandJointLocationEXT at[XR_HAND_JOINT_COUNT_EXT];
        XrHandJointLocationsEXT out{XR_TYPE_HAND_JOINT_LOCATIONS_EXT};
        out.jointCount = XR_HAND_JOINT_COUNT_EXT;
        out.jointLocations = at;
        XrHandJointsLocateInfoEXT li{XR_TYPE_HAND_JOINTS_LOCATE_INFO_EXT};
        li.baseSpace = base;
        li.time = time;
        if (XR_FAILED(g_locate(g_tracker[side], &li, &out)) || !out.isActive)
            continue;
        float p[XR_HAND_JOINT_COUNT_EXT][3];
        bool valid = true;
        for (int j = 0; j < XR_HAND_JOINT_COUNT_EXT; ++j) {
            valid = valid && (at[j].locationFlags & XR_SPACE_LOCATION_POSITION_VALID_BIT);
            p[j][0] = at[j].pose.position.x, p[j][1] = at[j].pose.position.y, p[j][2] = at[j].pose.position.z;
        }
        if (!valid)
            continue;
        fingerrules::Curls(p, g_sense[side].curl);
        g_sense[side].haveCurl = true;
        if (!g_jointsSaid[side]) {
            g_jointsSaid[side] = true;
            const float* c = g_sense[side].curl;
            Log("Fingers: the %s hand's joints first seen: thumb %.2f, index %.2f, middle %.2f, ring %.2f, little %.2f closed", kSide[side], c[0], c[1], c[2], c[3], c[4]);
        }
    }
}

// Where the trigger finger goes on each gun: fingeroff.h's row, else fitted once from the grip and the gun's shape.
struct Known {
    uint32_t gun = 0;
    bool have[2] = {}, tried[2] = {};
    fingerpose::Way off[2];  // [0 the left hand, 1 the right]
};
Known g_known[48];
int g_knownCount = 0;

const fingerpose::Way* OffFor(int side, uint32_t gun, const char* name, const float (*grip)[12]) {
    if (!gun || fingeroff::Stays(gun))
        return nullptr;
    Known* k = nullptr;
    for (int i = 0; i < g_knownCount && !k; ++i)
        if (g_known[i].gun == gun)
            k = &g_known[i];
    if (!k) {
        if (g_knownCount >= static_cast<int>(std::size(g_known)))
            return nullptr;
        k = &g_known[g_knownCount++];
        k->gun = gun;
        if (const fingeroff::Row* row = fingeroff::Find(gun)) {
            k->have[0] = k->have[1] = k->tried[0] = k->tried[1] = true;
            k->off[0] = row->left, k->off[1] = row->right;
        }
    }
    if (!k->tried[side]) {
        float at[3] = {}, d;
        if (grip) {
            float line[4][3];
            fingerfit::Line(grip, line);
            std::memcpy(at, line[1], sizeof(at));
            if (side == 0)
                at[0] = -at[0];
        }
        if (!grip || !gunshape::Distance(at, d))
            return nullptr;  // (its grip or its shape not there yet: the finger on the trigger till they are)
        k->tried[side] = true;
        const auto distance = [](const float* p) {
            float away;
            return gunshape::Distance(p, away) ? away : 1.0f;
        };
        const fingerfit::Result r = fingerfit::FitRods(grip, side == 0, distance);
        float past = 0.0f;
        k->off[side] = r.good ? fingerfit::RodWay(grip, side == 0, r.off, fingeroff::kRows, gun, distance, past) : fingerpose::Way{r.off};
        k->have[side] = r.good && past <= fingerfit::kWayPast;
        Log("Fingers: the %s's %s trigger finger off the trigger %s: %.0f %.0f %.0f degrees at its joints, %.0f sideways, %.1f mm from the gun, %.0f degrees off its bore, "
            "%.1f mm deeper than it may on its way",
            name ? name : "gun", kSide[side], k->have[side] ? "fitted to its shape" : "NOT fitted (it stays on the trigger)", r.off.bend[0], r.off.bend[1], r.off.bend[2], r.off.swing,
            r.clear * 1000.0f, r.along, past * 1000.0f);
    }
    return k->have[side] ? &k->off[side] : nullptr;
}

// "thumbstill 1 log" (or 0): what the controller felt of each thumb and what was drawn of it (drawn: down), every kThumbSay seconds in which it felt any change.
void SayThumbs(const bool touched[2], const bool drawn[2], const float push[2], float seconds) {
    constexpr float kThumbSay = 5.0f;
    static bool s_touched[2] = {}, s_drawn[2] = {};
    static int s_touches[2] = {}, s_moves[2] = {};
    static float s_pushed[2] = {}, s_for = 0.0f;
    for (int side = 0; side < 2; ++side) {
        s_touches[side] += touched[side] != s_touched[side], s_moves[side] += drawn[side] != s_drawn[side];
        s_touched[side] = touched[side], s_drawn[side] = drawn[side];
        s_pushed[side] += push[side] > thumbstill::kPushed[side] ? seconds : 0.0f;
    }
    if ((s_for += seconds) < kThumbSay)
        return;
    if (g_stillLog.load(std::memory_order_relaxed))
        for (int side = 0; side < 2; ++side)
            if (s_touches[side] || s_moves[side])
                Log("Thumbs: the %s one on and off the controller %d times in %.0f s, its stick pushed %.1f s of them; drawn it moved %d times, now %s", kSide[side], s_touches[side], s_for,
                    s_pushed[side], s_moves[side], drawn[side] ? "down" : "up");
    for (int side = 0; side < 2; ++side)
        s_touches[side] = s_moves[side] = 0, s_pushed[side] = 0.0f;
    s_for = 0.0f;
}

}  // namespace

bool Word(const char* line) {
    if (!line) {
        const bool still = g_lineStill;
        g_stillLog.store(g_lineStillLog, std::memory_order_relaxed);
        g_lineStill = thumbstill::kDefault, g_lineStillLog = false;
        if (g_still.exchange(still) != still)
            Log("Thumbs: %s (weapon.txt \"thumbstill %d\")", still ? "still while their stick is pushed, all they touch taken as one" : "with every touch as it comes again", still ? 1 : 0);
        const bool follow = g_lineFollow, trigger = g_lineTrigger;
        const int pretend = g_linePretend;
        g_lineFollow = kFollowDefault, g_lineTrigger = kTriggerDefault, g_linePretend = -1;
        if (g_follow.exchange(follow) != follow)
            Log("Fingers: the free hands' fingers %s (weapon.txt \"fingerfollow %d\")", follow ? "open and close with the player's own" : "by the trigger, the grip and the stick alone again",
                follow ? 1 : 0);
        if (g_trigger.exchange(trigger) != trigger)
            Log("Fingers: the trigger finger %s (weapon.txt \"triggerfinger %d\")", trigger ? "straight along the gun off the trigger" : "round the trigger always again", trigger ? 1 : 0);
        // (Said as a word goes on: with nothing bound the fingers can't follow till the next start.)
        static bool s_wasOn = false;
        const bool on = follow || trigger;
        if (on && !s_wasOn && g_unbound.load())
            Log("Fingers: the controllers' touches weren't bound at this start (finger_touches=0 in bf3vr.ini, or the runtime wouldn't make them): the fingers go by the trigger, the grip "
                "and the stick alone");
        s_wasOn = on;
        if (g_pretend.exchange(pretend) != pretend) {
            if (pretend >= 0)
                Log("Fingers: a test: %sboth hands sensed %s the trigger, %s the grip, the thumb %s (weapon.txt \"fingersense %d\")", pretend & 16 ? "a thumbs up with either hand, " : "", pretend & 1 ? "off" : "on", pretend & 2 ? "off" : "on",
                    pretend & 4 ? "down" : "up", pretend);
            else
                Log("Fingers: a test's sensing over");
        }
        return false;
    }
    const auto number = [](const char* at, int none) {
        while (*at == ' ' || *at == '\t')
            ++at;
        return (*at >= '0' && *at <= '9') || *at == '-' ? std::atoi(at) : none;
    };
    if (const char* at = weaponwords::WordAt(line, "fingerfollow"))
        g_lineFollow = number(at + 12, 1) != 0;
    else if (const char* tf = weaponwords::WordAt(line, "triggerfinger"))
        g_lineTrigger = number(tf + 13, 1) != 0;
    else if (const char* ts = weaponwords::WordAt(line, "thumbstill"))
        g_lineStill = number(ts + 10, 1) != 0, g_lineStillLog = weaponwords::WordAt(line, "log") != nullptr;
    else if (const char* fs = weaponwords::WordAt(line, "fingersense"))
        g_linePretend = fingerrules::Pretended(number(fs + 11, 3));
    else
        return false;
    return true;
}

const char* JointsExtension(bool (*offered)(const char* name)) {
    g_joints = false;
    if (!config::Get().fingerJoints)
        return nullptr;
    g_joints = offered(XR_EXT_HAND_TRACKING_EXTENSION_NAME);
    Log("Fingers: the runtime %s finger joints ([controllers] finger_joints=1)", g_joints ? "offers" : "doesn't offer");
    return g_joints ? XR_EXT_HAND_TRACKING_EXTENSION_NAME : nullptr;
}

void JointsRefused() {
    if (g_joints)
        Log("Fingers: the instance made without the finger joints");
    g_joints = false;
}

void MakeActions(XrInstance instance, XrActionSet set) {
    g_instance = instance;
    g_made = false;
    g_unbound = true;
    if (!kFollowDefault && !kTriggerDefault && !NamedInFile())
        return;  // (no word of theirs: the controllers' bindings exactly as they were)
    if (!config::Get().fingerTouches) {
        Log("Fingers: the controllers' touches left out ([controllers] finger_touches=0): only the trigger, the grip and the stick move the fingers");
        return;
    }
    for (int side = 0; side < 2; ++side)
        for (int finger = 0; finger < 3; ++finger)
            if (!MakeOne(set, side, finger)) {
                Log("Fingers: the runtime wouldn't make the %s %s's touch: none of them read", kSide[side], kTouchName[finger]);
                return;  // (unbound actions of the set do nothing)
            }
    g_made = true;
    g_unbound = false;
}

XrResult Suggest(XrInstance instance, const XrInteractionProfileSuggestedBinding& info, const char* profile) {
    const fingertouches::Paths* paths = nullptr;
    if (g_made)
        for (const fingertouches::Paths& p : fingertouches::Profiles())
            if (std::strcmp(p.profile, profile) == 0)
                paths = &p;
    if (!paths)
        return xrSuggestInteractionProfileBindings(instance, &info);
    int count[3] = {};
    XrResult last = XR_SUCCESS;
    const auto attempt = [&](int fingers) {
        std::vector<XrActionSuggestedBinding> with(info.suggestedBindings, info.suggestedBindings + info.countSuggestedBindings);
        std::fill(count, count + 3, 0);
        for (int side = 0; side < 2; ++side)
            for (int f = 0; f < fingers; ++f)
                for (const char* on : paths->on[side][f]) {
                    XrPath path = XR_NULL_PATH;
                    const std::string text = std::string("/user/hand/") + kSide[side] + "/input/" + on;
                    if (XR_SUCCEEDED(xrStringToPath(instance, text.c_str(), &path)))
                        with.push_back({g_touch[side][f], path}), ++count[f];
                }
        XrInteractionProfileSuggestedBinding all = info;
        all.countSuggestedBindings = static_cast<uint32_t>(with.size());
        all.suggestedBindings = with.data();
        last = xrSuggestInteractionProfileBindings(instance, &all);
        return XR_SUCCEEDED(last);
    };
    bool have[3] = {}, taken = false;
    for (int f = 0; f < 3; ++f)
        have[f] = !paths->on[0][f].empty() || !paths->on[1][f].empty();
    const int fingers = fingertouches::InTurn(have, attempt, taken);
    if (!taken)
        return last;  // (the profile itself refused: the caller says so)
    if (fingers)
        Log("Fingers: %s senses touches: %d of the triggers, %d of the grips, %d for the thumbs added to its bindings", profile, count[0], count[1], count[2]);
    else
        Log("Fingers: %s refused every touch: its bindings as they were", profile);
    return XR_SUCCESS;
}

// What the hand's controller now can feel (fingertouches.h's row, bound or not; null: no more than its stick, or none known).
const fingertouches::Paths* PathsNow(XrSession session, int side) {
    XrPath hand = XR_NULL_PATH;
    XrInteractionProfileState state{XR_TYPE_INTERACTION_PROFILE_STATE};
    char name[XR_MAX_PATH_LENGTH] = "";
    uint32_t length = 0;
    if (XR_FAILED(xrStringToPath(g_instance, side ? "/user/hand/right" : "/user/hand/left", &hand)) || XR_FAILED(xrGetCurrentInteractionProfile(session, hand, &state)) ||
        !state.interactionProfile || XR_FAILED(xrPathToString(g_instance, state.interactionProfile, sizeof(name), &length, name)))
        return nullptr;
    for (const fingertouches::Paths& p : fingertouches::Profiles())
        if (std::strcmp(p.profile, name) == 0)
            return &p;
    return nullptr;
}

void Read(XrSession session, XrSpace base, XrTime time) {
    if (!On() && !g_made)
        return;
    static int s_ask = 0;  // (asked now and then: a controller hardly ever changes)
    if (g_unread > kStale || ++s_ask >= 90) {
        s_ask = 0;
        for (int side = 0; side < 2; ++side) {
            const fingertouches::Paths* p = PathsNow(session, side);
            g_pullIsTouch[side] = g_made && p && p->pullIsTouch, g_thumbBeside[side] = p && !p->on[side][2].empty();
        }
    }
    g_unread = 0;
    for (int side = 0; side < 2; ++side) {
        bool have[3] = {}, down[3] = {};
        for (int f = 0; f < 3 && g_made; ++f) {
            XrActionStateGetInfo get{XR_TYPE_ACTION_STATE_GET_INFO};
            get.action = g_touch[side][f];
            XrActionStateBoolean state{XR_TYPE_ACTION_STATE_BOOLEAN};
            have[f] = XR_SUCCEEDED(xrGetActionStateBoolean(session, &get, &state)) && state.isActive;
            down[f] = have[f] && state.currentState;
        }
        fingerrules::Sense& s = g_sense[side];
        s.haveTrigger = have[0], s.onTrigger = down[0];
        s.haveGrip = have[1], s.onGrip = down[1], s.pullIsTouch = g_pullIsTouch[side];
        s.haveThumb = have[2], s.thumbDown = down[2];
    }
    if (g_joints && On())
        ReadJoints(session, base, time);
    for (int side = 0; side < 2; ++side) {
        const fingerrules::Sense& s = g_sense[side];
        const int now = (s.haveTrigger ? 1 : 0) | (s.haveGrip ? 2 : 0) | (s.haveThumb ? 4 : 0) | (s.haveCurl ? 8 : 0) | (s.pullIsTouch && !s.haveGrip ? 16 : 0);
        if (now == g_saidSense[side])
            continue;
        g_saidSense[side] = now;
        static const char* const kWhat[5] = {"the trigger's touch", "the grip's touch", "the thumb's touch", "the finger joints", "the fingers by its grip's own pull"};
        std::string what;
        for (int i = 0; i < 5; ++i)
            if (now & (1 << i))
                what += std::string(what.empty() ? "" : ", ") + kWhat[i];
        Log("Fingers: the %s controller senses %s", kSide[side], now ? what.c_str() : "no touch (its fingers by the trigger, the grip and the stick alone)");
    }
}

void Thumbs(XrSession session, const XrAction onStick[2], const float push[2], const float pull[2], const float squeeze[2], const bool empty[2], XrTime time, bool thumb[2]) {
    static XrTime s_time = 0;
    const float seconds = s_time && time > s_time ? static_cast<float>(static_cast<double>(time - s_time) * 1e-9) : 0.0f;
    s_time = time;
    const bool follow = g_follow.load(std::memory_order_relaxed), still = g_still.load(std::memory_order_relaxed);
    bool touched[2] = {};
    for (int side = 0; side < 2; ++side) {
        XrActionStateGetInfo get{XR_TYPE_ACTION_STATE_GET_INFO};
        get.action = onStick[side];
        XrActionStateBoolean state{XR_TYPE_ACTION_STATE_BOOLEAN};
        const bool stick = onStick[side] != XR_NULL_HANDLE && XR_SUCCEEDED(xrGetActionStateBoolean(session, &get, &state)) && state.isActive;
        const fingerrules::Sense& other = g_sense[side];
        thumbstill::Sense s;
        s.push = push[side], s.least = thumbstill::kPushed[side], s.pull = pull[side], s.squeeze = squeeze[side], s.empty = empty[side];
        s.feels = stick || (follow && other.haveThumb), s.touched = thumb[side] || (follow && other.haveThumb && other.thumbDown);
        thumbstill::Step(g_thumbDrawn[side], s, seconds);
        s.feels = thumbstill::FeelsAll(stick, other.haveThumb, g_thumbBeside[side]), s.touched = touched[side] = thumb[side] || (other.haveThumb && other.thumbDown);
        thumbstill::Step(g_thumbFelt[side], s, seconds);
        if (still)
            thumb[side] = g_thumbDrawn[side].down;
    }
    SayThumbs(touched, thumb, push, seconds);
}

bool ThumbStill() {
    return g_still.load(std::memory_order_relaxed);
}

bool ThumbHeld(int side) {
    return ThumbStill() && side >= 0 && side < 2 && g_unread <= kStale && g_thumbDrawn[side].held;
}

bool ThumbFelt(int side) {
    return side >= 0 && side < 2 && g_unread <= kStale && g_thumbFelt[side].feels;
}

bool ThumbUp(int side) {
    if (const int pretend = g_pretend.load(std::memory_order_relaxed); pretend >= 0 && (pretend & 16))
        return side == 0 || side == 1;
    return ThumbFelt(side) && thumbstill::Up(g_thumbFelt[side]);
}

void Drop() {
    for (int side = 0; side < 2; ++side) {
        g_thumbDrawn[side] = g_thumbFelt[side] = {};
        for (XrAction& touch : g_touch[side])
            touch = XR_NULL_HANDLE;
        g_tracker[side] = XR_NULL_HANDLE;  // (gone with the session)
        g_sense[side] = {};
    }
    g_locate = nullptr;     // (the instance's own: its runtime's library may be let go of)
    g_jointsTried = false;  // (made anew by the next session)
    g_made = false;
    g_instance = XR_NULL_HANDLE;
}

void Step(const float pull[2], const float squeeze[2], float seconds) {
    g_seconds = seconds;
    const bool on = On();
    // (Nothing read for a few frames: the headset off, its menu open, or the word only just on: what was sensed before is no longer so.)
    if (g_unread < 1000 && ++g_unread > kStale)
        g_unread = 1000, g_sense[0] = g_sense[1] = {};
    for (int side = 0; side < 2; ++side) {
        fingerrules::Hand& h = g_hand[side];
        if (!on && h.index == 0.0f && h.finger[0] == 0.0f && h.finger[1] == 0.0f && h.finger[2] == 0.0f && h.thumb == 0.0f && h.curled[0] == 0.0f)
            continue;  // (off: nothing to do)
        fingerrules::Sense s = g_sense[side];
        if (g_still.load(std::memory_order_relaxed))
            s.haveThumb = s.thumbDown = false;  // (all it touches is in the one thumb hands.cpp bends already: Thumbs)
        if (const int pretend = g_pretend.load(std::memory_order_relaxed); pretend >= 0) {
            s = {};
            s.haveTrigger = s.haveGrip = s.haveThumb = true;
            s.onTrigger = !(pretend & 1), s.onGrip = !(pretend & 2), s.thumbDown = (pretend & 4) != 0;
        }
        s.pull = pull[side], s.squeeze = squeeze[side];
        fingerrules::Step(h, s, on, seconds);
    }
}

void Free(int side, handpose::Fingers& fingers, float squeeze, float by) {
    if (g_follow.load(std::memory_order_relaxed))
        fingerrules::Free(g_hand[side], squeeze, by, fingers);
}

float IndexOff(int side) {
    return On() ? fingerpose::Ease(g_hand[side].index) : 0.0f;
}

bool TriggerIndex(int side, uint32_t gun, const char* name, const float (*grip)[12], bool busy, float pull, fingerpose::Off& out) {
    if (!g_trigger.load(std::memory_order_relaxed))
        return false;
    // (The game's own move on the gun: its hand's own fingers, eased back round the trigger and out again.)
    static float s_share[2] = {};
    static uint32_t s_gun[2] = {};
    const float want = busy ? 0.0f : g_hand[side].index;
    if (s_gun[side] != gun)
        s_gun[side] = gun, s_share[side] = want;  // (a new gun in the hand: as the finger is)
    fingerrules::Toward(s_share[side], want, std::min(g_seconds, 0.05f), 0.1f, busy ? 0.1f : 0.045f);
    const fingerpose::Way* off = s_share[side] > 0.0f ? OffFor(side, gun, name, grip) : nullptr;
    out = fingerpose::At(off ? *off : fingerpose::Way{}, off ? s_share[side] : 0.0f, pull);
    return true;
}

}  // namespace fingerfollow
