#include "buzzrun.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <string>

#include "buzzpanel.h"
#include "buzzsaved.h"
#include "launchreport.h"
#include "log.h"
#include "novr.h"

namespace buzzrun {
namespace {

using buzzplan::Kind;
using buzzplan::Pulse;

constexpr float kHintSeconds = 14.0f;  // the panel in the headset

// The planner's state (Buzz comes from the render thread's step and the game's own threads alike).
SRWLOCK g_lock = SRWLOCK_INIT;
struct Hold {
    Hold() { AcquireSRWLockExclusive(&g_lock); }
    ~Hold() { ReleaseSRWLockExclusive(&g_lock); }
    Hold(const Hold&) = delete;
    Hold& operator=(const Hold&) = delete;
};
buzzplan::Words g_words;
buzzplan::Way g_way = buzzplan::kOtherWay;
buzzplan::Rule g_rule[2];
buzzplan::Hand g_hand[2];
float g_vibration = 1.0f;

// The render thread's own.
std::string g_runtime = "(unnamed)";
XrPath g_profile[2] = {};
std::string g_profileName[2];
buzzplan::Hello g_hello;
bool g_hinted = false, g_unreadSaid = false;
std::string g_binding[2];  // what's known of the binding each hand goes by, for the hello's line

const char* const kSide[2] = {"left", "right"};

double Now() {
    static LARGE_INTEGER frequency{};
    if (!frequency.QuadPart)
        QueryPerformanceFrequency(&frequency);
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return static_cast<double>(t.QuadPart) / static_cast<double>(frequency.QuadPart);
}

std::string TextOf(XrInstance instance, XrPath path) {
    char name[XR_MAX_PATH_LENGTH] = "";
    uint32_t length = 0;
    return path != XR_NULL_PATH && XR_SUCCEEDED(xrPathToString(instance, path, sizeof(name), &length, name)) ? name : "";
}

// The rule each hand goes by now (under the lock), said when it changes.
void SetRule(int side, const char* why) {
    const buzzplan::Pad pad = buzzplan::PadOf(g_profileName[side].c_str());
    const buzzplan::Rule r = buzzplan::WithWord(buzzplan::RuleOf(g_way, pad), g_words.least);
    g_rule[side] = r;
    if (!g_words.least)
        Log("Controllers: the %s hand's pulses%s: each as long and as strong as it's asked for (weapon.txt \"buzzleast 0\")", kSide[side], why);
    else if (!(r.least > 0.0f) && !(r.weakest > 0.0f))
        Log("Controllers: the %s hand's pulses%s: %s by %s: each as long and as strong as it's asked for%s", kSide[side], why, buzzplan::PadWords(pad), buzzplan::WayWords(g_way),
            r.hertz ? "" : ", its own frequency");
    else
        Log("Controllers: the %s hand's pulses%s: %s by %s: none under %.0f ms or weaker than %.2f, two ticks %.0f ms apart%s", kSide[side], why, buzzplan::PadWords(pad),
            buzzplan::WayWords(g_way), r.least * 1000.0f, r.weakest, r.apart * 1000.0f, r.hertz ? "" : ", its own frequency");
}

// Beside the mod's DLL: the starts since the hint was last said.
std::wstring HintFile() {
    wchar_t path[MAX_PATH] = L"";
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&HintFile), &self);
    GetModuleFileNameW(self, path, MAX_PATH);
    const std::wstring whole = path;
    return whole.substr(0, whole.find_last_of(L'\\') + 1) + L"buzzhint.txt";
}
bool HintNow() {
    const std::wstring path = HintFile();
    int since = -1;
    FILE* f = nullptr;
    if (_wfopen_s(&f, path.c_str(), L"r") == 0 && f) {
        if (fscanf_s(f, "%d", &since) != 1)
            since = -1;
        fclose(f);
    }
    const bool now = buzzplan::HintNow(since);
    if (_wfopen_s(&f, path.c_str(), L"w") == 0 && f) {
        fprintf(f, "%d\n", since);
        fclose(f);
    }
    return now;
}

int Sources(XrSession session, XrAction action) {
    XrBoundSourcesForActionEnumerateInfo bound{XR_TYPE_BOUND_SOURCES_FOR_ACTION_ENUMERATE_INFO};
    bound.action = action;
    uint32_t count = 0;
    return action != XR_NULL_HANDLE && XR_SUCCEEDED(xrEnumerateBoundSourcesForAction(session, &bound, 0, &count, nullptr)) ? static_cast<int>(count) : -1;
}

// ---- SteamVR's own files (buzzsaved.h) ----
std::wstring Wide(const std::string& utf8) {
    const int n = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
    std::wstring out(static_cast<size_t>(std::max(n, 0)), L'\0');
    if (n > 0)
        MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), out.data(), n);
    return out;
}
// A small file whole ("": not there, too big, unreadable). Opened so that whoever writes it isn't kept from it.
std::string Whole(const std::wstring& path) {
    const HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE)
        return {};
    std::string text;
    LARGE_INTEGER size{};
    if (GetFileSizeEx(f, &size) && size.QuadPart > 0 && size.QuadPart < 4 * 1024 * 1024) {
        text.resize(static_cast<size_t>(size.QuadPart));
        DWORD read = 0;
        if (!ReadFile(f, text.data(), static_cast<DWORD>(text.size()), &read, nullptr))
            read = 0;
        text.resize(read);
    }
    CloseHandle(f);
    return text;
}
// The binding SteamVR has for this game and one controller.
struct Saved {
    bool known = false;  // looked for already, this start
    bool read = false;   // SteamVR's settings were read
    bool own = false;    // ... and the player has chosen a binding of his own there (false: the default, the mod's)
    int hands = -1;      // whose vibration it has (buzzsaved::Hands); -1: its file not read
};
Saved g_saved[buzzplan::kSimple + 1];
const Saved& SavedFor(buzzplan::Pad pad) {
    Saved& s = g_saved[pad];
    if (s.known)
        return s;
    s = {};
    s.known = true;
    wchar_t local[MAX_PATH] = L"";
    const DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", local, MAX_PATH);
    if (!n || n >= MAX_PATH)
        return s;
    const std::string paths = Whole(std::wstring(local) + L"\\openvr\\openvrpaths.vrpath");
    std::string url;
    for (const std::string& config : buzzsaved::Folders(paths, "config")) {
        bool read = false;
        url = buzzsaved::Chosen(Whole(Wide(config) + L"\\steamvr.vrsettings"), pad, read);
        s.read = s.read || read;
        if (!url.empty())
            break;
    }
    s.own = !url.empty();
    const buzzsaved::Place at = buzzsaved::PlaceOf(url);
    if (!at.file.empty())
        s.hands = buzzsaved::Hands(Whole(Wide(at.file)));
    for (const std::string& runtime : buzzsaved::Folders(paths, "runtime")) {  // (...\steamapps\common\SteamVR: its workshop's beside "common")
        if (at.workshop.empty() || s.hands >= 0)
            break;
        const std::wstring folder = Wide(runtime) + L"\\..\\..\\workshop\\content\\250820\\" + Wide(at.workshop) + L"\\";
        WIN32_FIND_DATAW found{};
        const HANDLE look = FindFirstFileW((folder + L"*").c_str(), &found);
        for (BOOL more = look != INVALID_HANDLE_VALUE; more && s.hands < 0; more = FindNextFileW(look, &found))
            if (!(found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
                s.hands = buzzsaved::Hands(Whole(folder + found.cFileName));
        if (look != INVALID_HANDLE_VALUE)
            FindClose(look);
    }
    return s;
}

// ---- a profile's bindings ----
struct Refused {
    XrPath profile = XR_NULL_PATH;
    std::string name;
    std::vector<XrActionSuggestedBinding> bindings;
    std::vector<XrActionSuggestedBinding> taken;  // a later try's, taken
} g_refused;
struct Accepted {
    XrPath profile;
    std::vector<XrAction> actions;
};
std::vector<Accepted> g_accepted;

bool Holds(XrPath profile, XrAction action) {
    for (const Accepted& a : g_accepted)
        if (a.profile == profile)
            return std::find(a.actions.begin(), a.actions.end(), action) != a.actions.end();
    return false;
}

bool Suggest(XrInstance instance, XrPath profile, const std::vector<XrActionSuggestedBinding>& b) {
    XrInteractionProfileSuggestedBinding info{XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING};
    info.interactionProfile = profile;
    info.countSuggestedBindings = static_cast<uint32_t>(b.size());
    info.suggestedBindings = b.data();
    return XR_SUCCEEDED(xrSuggestInteractionProfileBindings(instance, &info));
}

}  // namespace

void SetRuntime(const char* name) {
    g_runtime = name && *name ? name : "(unnamed)";
    Hold hold;
    g_way = buzzplan::WayOf(name);
}

void SetVibration(float scale) {
    const float s = std::isfinite(scale) ? std::clamp(scale, 0.0f, 1.0f) : 1.0f;
    {
        Hold hold;
        g_vibration = s;
    }
    if (s <= 0.0f)
        Log("Controllers: no vibration at all ([controllers] vibration=0 in bf3vr.ini)");
    else if (s < 1.0f)
        Log("Controllers: every vibration at %.2f of its strength ([controllers] vibration in bf3vr.ini)", s);
}

void Read(const char* text) {
    const buzzplan::Words w = buzzplan::ReadAll(text);
    Hold hold;
    if (w == g_words)
        return;
    const bool least = w.least != g_words.least;
    if (w.hint != g_words.hint)
        Log("Controllers: the message about a SteamVR binding without vibration %s (weapon.txt \"buzzhint %d\")", w.hint ? "on" : "off", w.hint);
    if (w.hello != g_words.hello)
        Log("Controllers: the pulse in both hands at the start %s (weapon.txt \"buzzhello %d\")", w.hello ? "on" : "off", w.hello);
    if (w.hello && !g_words.hello)
        g_hello = {};  // (switched off and on again: once more, for a test)
    if (w.hint && !g_words.hint)
        g_hinted = g_unreadSaid = false;
    g_words = w;
    for (int side = 0; least && side < 2; ++side)
        if (g_profile[side] != XR_NULL_PATH)
            SetRule(side, " from now on");
}

bool Own(const char* line) {
    buzzplan::Words w;
    return buzzplan::ReadWord(line, w);
}

void NoteAccepted(XrPath profile, const XrInteractionProfileSuggestedBinding& info) {
    if (g_refused.profile == profile)
        g_refused.taken.assign(info.suggestedBindings, info.suggestedBindings + info.countSuggestedBindings);  // (Rescue: its vibration still)
    g_accepted.erase(std::remove_if(g_accepted.begin(), g_accepted.end(), [&](const Accepted& a) { return a.profile == profile; }), g_accepted.end());
    Accepted a{profile, {}};
    for (uint32_t i = 0; i < info.countSuggestedBindings; ++i)
        a.actions.push_back(info.suggestedBindings[i].action);
    g_accepted.push_back(std::move(a));
}

void NoteRefused(XrPath profile, const char* name, const std::vector<XrActionSuggestedBinding>& bindings) {
    if (g_refused.profile != profile) {
        g_refused = {};
        g_refused.profile = profile;
        g_refused.name = name;
    }
    for (const XrActionSuggestedBinding& b : bindings) {
        const bool have = std::any_of(g_refused.bindings.begin(), g_refused.bindings.end(),
                                      [&](const XrActionSuggestedBinding& k) { return k.action == b.action && k.binding == b.binding; });
        if (!have)
            g_refused.bindings.push_back(b);
    }
}

void ForgetRefused() { g_refused = {}; }

bool Rescue(XrInstance instance, const XrAction (&haptics)[2], SuggestAs last, XrPath& profile, int& hands) {
    const Refused r = std::move(g_refused);
    g_refused = {};
    profile = r.profile;
    hands = 0;
    if (r.profile == XR_NULL_PATH)
        return false;
    const auto isHaptic = [&](const XrActionSuggestedBinding& b) { return b.action != XR_NULL_HANDLE && (b.action == haptics[0] || b.action == haptics[1]); };
    std::vector<XrActionSuggestedBinding> order = r.bindings, kept = r.taken;
    const bool taken = !kept.empty();
    if (taken) {  // (its controls are in: each hand's vibration it hasn't got, alone beside them. Refused, what was taken stays: nothing to give again)
        order.erase(std::remove_if(order.begin(), order.end(), [&](const XrActionSuggestedBinding& b) { return !isHaptic(b); }), order.end());
        if (order.empty() || std::any_of(kept.begin(), kept.end(), isHaptic))
            return false;
    }
    std::stable_partition(order.begin(), order.end(), isHaptic);
    std::string without;
    int refused = 0;
    for (const XrActionSuggestedBinding& b : order) {
        kept.push_back(b);
        if (Suggest(instance, r.profile, kept))
            continue;
        kept.pop_back();
        ++refused;
        without += (without.empty() ? "" : ", ") + TextOf(instance, b.binding);
        if (kept.empty() && refused >= 4)
            return false;  // (it doesn't know this controller at all)
    }
    const size_t buzzes = static_cast<size_t>(std::count_if(kept.begin(), kept.end(), isHaptic));
    if (kept.size() == buzzes || (taken && !buzzes))
        return false;
    XrInteractionProfileSuggestedBinding info{XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING};
    info.interactionProfile = r.profile;
    info.countSuggestedBindings = static_cast<uint32_t>(kept.size());
    info.suggestedBindings = kept.data();
    if (XR_FAILED(last(instance, info, r.name.c_str())))
        return false;
    for (const XrActionSuggestedBinding& b : kept)
        hands |= !isHaptic(b) ? 0 : b.action == haptics[0] ? 1 : 2;
    NoteAccepted(r.profile, info);
    if (hands)
        Log("Controllers: bindings for %s accepted (%zu) with the haptics (%zu in all)", r.name.c_str(), kept.size() - buzzes, kept.size());
    else
        Log("Controllers: bindings for %s accepted (%zu)", r.name.c_str(), kept.size());
    Log("Controllers: ... path by path, without the %d this runtime refused: %s", refused, without.empty() ? "none alone" : without.c_str());
    return true;
}

void NoteProfile(XrInstance instance, int side, XrPath profile) {
    g_profile[side] = profile;
    if (profile == XR_NULL_PATH)
        return;  // (asleep: the rule it had, for when it's back)
    const std::string name = TextOf(instance, profile);
    if (name == g_profileName[side])
        return;
    Hold hold;
    g_profileName[side] = name;
    g_hand[side] = {};
    SetRule(side, "");
}

bool NoSource(XrSession session, int side, XrAction trigger, std::initializer_list<XrAction> asOld) {
    if (g_way != buzzplan::kSteamVr)
        return false;
    const Saved& saved = SavedFor(buzzplan::PadOf(g_profileName[side].c_str()));
    const int has = saved.hands < 0 ? -1 : (saved.hands >> side) & 1;
    bool old = false;
    const int triggers = Sources(session, trigger);
    for (const XrAction a : asOld)
        if (a != XR_NULL_HANDLE && Holds(g_profile[side], a))
            old = old || buzzplan::OldBinding(triggers, Sources(session, a));
    const char* const own = "a binding of the player's own, chosen in SteamVR";
    g_binding[side] = has == 1                   ? std::string(own) + ", the vibration in it"
                      : has == 0                 ? std::string(own) + ", without the vibration"
                      : old                      ? "an old binding saved in SteamVR, most likely without the vibration"
                      : saved.own                ? std::string(own) + ", its file not read: its vibration isn't known"
                      : saved.read               ? "the mod's default: none of the player's own is chosen in SteamVR"
                                                 : "SteamVR's files not read: a player's own binding, if there's one, isn't known";
    Log("Controllers: the %s hand's buzz: SteamVR names no source for a vibration, whatever the binding. By %s: %s; sent all the same", kSide[side],
        has >= 0 || saved.read ? "its own files" : "the binding's inputs", g_binding[side].c_str());
    if (!(g_vibration > 0.0f))
        return true;  // (he wants none: nothing to tell him to set)
    if (!buzzplan::HintDue(old, has)) {
        if (saved.own && has < 0 && !g_unreadSaid) {
            g_unreadSaid = true;
            launchreport::Line("a controller binding of your own is chosen for this game in SteamVR, and the mod can't tell whether the vibration is in it. If your controllers "
                               "never vibrate (each gives one short pulse at the start): %s", buzzplan::kHintTodo);
        }
        return true;
    }
    if (g_hinted)
        return true;
    g_hinted = true;
    launchreport::Line("%s %s (%s)", buzzplan::kHintWhat, buzzplan::kHintTodo,
                       has == 0 ? "By that binding's own file" : "One saved under an older version, most likely: SteamVR keeps it as it was saved");
    if (!g_words.hint) {
        Log("Controllers: ... not said in the headset (weapon.txt \"buzzhint 0\")");
    } else if (!HintNow()) {
        Log("Controllers: ... said in the headset once in %d starts, not in this one (build\\buzzhint.txt)", buzzplan::kHintEvery);
    } else {
        novr::Words w;
        w.title = "No vibration in your controllers";
        w.what = buzzplan::kHintWhat;
        w.todo = buzzplan::kHintTodo;
        w.foot = "The game plays on as it is. Not to see this again: a line \"buzzhint 0\" in build\\weapon.txt";
        buzzpanel::Show(w, kHintSeconds);
        Log("Controllers: ... said in the headset for %.0f s", kHintSeconds);
    }
    return true;
}

void Drop() {
    g_refused = {};
    g_accepted.clear();
    g_profile[0] = g_profile[1] = XR_NULL_PATH;
    g_binding[0].clear(), g_binding[1].clear();
    for (Saved& s : g_saved)
        s = {};  // (looked for again: the player may have been in SteamVR's settings meanwhile)
    buzzpanel::Drop();
    Hold hold;
    g_profileName[0].clear(), g_profileName[1].clear();
    g_hand[0] = g_hand[1] = {};
}

bool Take(int side, Kind kind, float& amplitude, float& seconds, float& hertz, float scale) {
    if (side < 0 || side > 1)
        return false;
    Hold hold;
    if (!(g_vibration > 0.0f))
        return false;
    if (kind == buzzplan::kAsIs)
        return true;
    Pulse p{amplitude, seconds, std::isfinite(hertz) && hertz > 0.0f ? hertz : 0.0f};
    if (!buzzplan::Take(g_hand[side], g_rule[side], kind, Now(), p, scale))
        return false;
    amplitude = p.amplitude * g_vibration, seconds = p.seconds, hertz = p.hertz;
    return true;
}

float Least(int side) {
    Hold hold;
    return side < 0 || side > 1 ? 0.0f : g_rule[side].least;
}

bool Due(int side, float& amplitude, float& seconds, float& hertz) {
    if (!g_hand[side].waits)  // (no lock for the frames with nothing waiting: read again under it)
        return false;
    Hold hold;
    Pulse p;
    if (!buzzplan::Due(g_hand[side], Now(), p))
        return false;
    amplitude = p.amplitude * g_vibration, seconds = p.seconds, hertz = p.hertz;
    return true;
}

int HelloDue(bool left, bool right) {
    if (g_hello.said[0] && g_hello.said[1])
        return 0;
    if (!g_words.hello || !(g_vibration > 0.0f))
        return 0;
    const bool up[2] = {left, right};
    return buzzplan::HelloStep(g_hello, up, Now());
}

Pulse HelloPulse(int side) {
    Hold hold;
    Pulse p = buzzplan::kHello;
    const float asked = p.seconds;
    p.amplitude = buzzplan::Strength(g_rule[side], p.amplitude);
    p.seconds = std::max(p.seconds, g_rule[side].least);
    const double now = Now();
    buzzplan::Sent(g_hand[side], p, now + asked, now);
    p.amplitude *= g_vibration;
    return p;
}

void SayHello(XrInstance instance, XrSession session, int hands, const XrAction (&haptics)[2], const XrResult (&results)[2]) {
    for (int side = 0; side < 2; ++side) {
        if (!(hands & (1 << side)))
            continue;
        XrBoundSourcesForActionEnumerateInfo bound{XR_TYPE_BOUND_SOURCES_FOR_ACTION_ENUMERATE_INFO};
        bound.action = haptics[side];
        XrPath sources[4] = {};
        uint32_t count = 0;
        const XrResult read = xrEnumerateBoundSourcesForAction(session, &bound, 4, &count, sources);
        const std::string to = XR_FAILED(read) ? "a source that couldn't be read"
                               : count         ? TextOf(instance, sources[0])
                               : g_way == buzzplan::kSteamVr ? "no source named (SteamVR names none for a vibration; " + (g_binding[side].empty() ? "its binding not looked at" : g_binding[side]) + ")"
                                                             : "nothing";
        char result[XR_MAX_RESULT_STRING_SIZE] = "?";
        xrResultToString(instance, results[side], result);
        const float strength = buzzplan::Strength(g_rule[side], buzzplan::kHello.amplitude) * g_vibration;
        Log("Controllers: hello pulse in the %s hand, %.2f for %.0f ms: runtime %s, profile %s, by the mod's own action set, bound to %s: the runtime answered %s",
            kSide[side], strength, std::max(buzzplan::kHello.seconds, g_rule[side].least) * 1000.0f, g_runtime.c_str(),
            g_profileName[side].empty() ? "(none)" : g_profileName[side].c_str(), to.c_str(), result);
    }
}

}  // namespace buzzrun
