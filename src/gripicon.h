#pragma once
// The grip icon (weapon.txt "gripicon 2", on by default): the game's blue glowing prompt with a VR controller's lit grip and [GRIP] in it, drawn by the mod in
// the world where the game's own prompt stands, in both eyes, at its true distance, and in the middle of the picture for a quick-time event. The owner,
// 2026-12-21: "is there ANYWAY we can replicate the same style and blueish glow hue and instead make it say [GRIP] with a grip icon on a VR controller?", and
// of the drawing it is made after (gripiconart.h): "this one is the best one"; and for the quick-time events: "Like there's moments you have to tap grip
// consecutively". So an icon has a button (the grip, or the trigger) and a kind: once, hold (the ring fills as the game's own hold goes on), tap (it pulses).
//
// While the mod draws a prompt the game doesn't: its own tag isn't asked for that frame (gripprompts.cpp's TagHook: the game takes a tag nobody asked for off
// its screen by itself, ring, box and words together), and the quick-time clip gets its "Reset" (it hides itself). Never two rings, never none: a prompt whose
// place can't be read, or with the eyes not drawn, stays the game's, its key box reading GRIP.
//
// The view stays empty but for these (the owner, 2026-12-22: "the only ones that should ever stay is like a QuickTime event, or like if you need to open a
// door"; "I don't want a grip to pick up gun icon to always appear"): one icon at a time, a use point's from 2 m on and only as he's turned to it (Settle); over
// a gun on the ground none, the game's own neither (weapon.txt "gunsign 1" shows it), but over a launcher the level lays there for him (Laid).
//
// This header is the rules alone, no call of the game's or Direct3D: which prompts, their kinds, how they come and go, how big and where, which way they face.
// tools/gripicontest.cpp runs it. gripicon_run.h has the game's side, gripicondraw.h the drawing. docs/research/grip-icon.md: every quick-time event.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "gripprompts.h"
#include "weaponwords.h"

namespace gripicon {

// ---- weapon.txt ----
constexpr int kOnByDefault = 2;
struct Settings {
    int mode = kOnByDefault;  // 0: everything as the game has it (and "gripprompts" says what its boxes read); 1 or 2: the icon (the owner's variant 2)
    float size = 1.0f;        // "gripicon 2 1.2": that much bigger
    bool log = false;         // "gripiconlog 1": each prompt said as it comes and goes
    bool guns = false;        // "gunsign 1": over a gun on the ground too
};
// The whole text, before its reader goes line by line; its own lines are blanked out, so no other word of the reader's finds itself in them. The last stands.
inline Settings TakeLines(char* text) {
    Settings s;
    for (char* line = text; line && *line;) {
        char* end = std::strchr(line, '\n');
        const size_t n = end ? static_cast<size_t>(end - line) : std::strlen(line);
        const char kept = line[n];
        line[n] = 0;
        if (const char* at = weaponwords::WordAt(line, "gripicon")) {
            int mode = 0;
            float size = 0.0f;
            const int read = std::sscanf(at + std::strlen("gripicon"), "%d %f", &mode, &size);
            s.mode = read < 1 ? kOnByDefault : mode == 0 ? 0 : mode == 1 ? 1 : 2;
            s.size = read == 2 && std::isfinite(size) && size > 0.0f ? std::clamp(size, 0.7f, 2.0f) : 1.0f;
            std::memset(line, ' ', n);
        } else if (const char* log = weaponwords::WordAt(line, "gripiconlog")) {
            int on = 1;
            std::sscanf(log + std::strlen("gripiconlog"), "%d", &on);
            s.log = on != 0;
            std::memset(line, ' ', n);
        } else if (const char* gun = weaponwords::WordAt(line, "gunsign")) {
            int on = 1;
            std::sscanf(gun + std::strlen("gunsign"), "%d", &on);
            s.guns = on != 0;
            std::memset(line, ' ', n);
        }
        line[n] = kept;
        line = end ? end + 1 : nullptr;
    }
    return s;
}

// ---- What is shown ----
enum class Button : uint8_t { kGrip, kTrigger };
enum class Kind : uint8_t { kOnce, kHold, kTap };
constexpr int kLabels = 6;
inline int LabelOf(Button b, Kind k) { return static_cast<int>(b) * 3 + static_cast<int>(k); }
inline const char* LabelText(int label) {
    static constexpr const char* kText[kLabels] = {"GRIP", "HOLD GRIP", "TAP GRIP", "TRIGGER", "HOLD TRIGGER", "TAP TRIGGER"};
    return label >= 0 && label < kLabels ? kText[label] : "";
}
// The label's middle under the ring's, in the drawing's units (a tap's lower: clear of its rings), and the game's own words' under it.
inline float LabelDown(Kind k) { return k == Kind::kTap ? 232.0f : 212.0f; }
constexpr float kSentenceUnder = 72.0f;

// Which world prompts are the mod's: those whose key box would read GRIP or TRIGGER (gripprompts::TagWord), and a jump out of a scene the grips answer
// (finale.h's "jumpgrips": jumpNow, the prompt up now is one). hold: the game says to hold it.
struct Asked {
    bool take = false;
    Button button = Button::kGrip;
    Kind kind = Kind::kOnce;
};
constexpr int kActionJump = 12;
inline Asked OnTag(const gripprompts::Tag& t, const gripprompts::Answers& a, bool hold, bool jumpNow) {
    Asked q;
    const char* const word = gripprompts::TagWord(t, a);
    if (!word && !(a.on && jumpNow && t.icon == gripprompts::kIconUse && t.action == kActionJump && !hold))
        return q;
    q.take = true;
    q.button = word && word[0] == 'T' ? Button::kTrigger : Button::kGrip;
    q.kind = hold && t.icon != gripprompts::kIconGun && t.icon != gripprompts::kIconGun2 ? Kind::kHold : Kind::kOnce;  // (a gun's hold is the button's: a hand takes it at the squeeze)
    return q;
}

// A gun on the ground's: shown only while it is taught ("gunsign").
inline bool OverGun(uint32_t icon) { return icon == gripprompts::kIconGun || icon == gripprompts::kIconGun2; }
// ... but over the launchers no enemy of the campaign carries: the level laid it there and waits for it to be taken (the Javelin and the SMAW against the tanks).
// name: the prompt's own text id ("ID_P_WNAME_Javelin").
inline bool Laid(const char* name) {
    static constexpr const char* kThese[] = {"JAVELIN", "SMAW", "AT4", "STINGER"};
    char big[64] = {};
    for (int i = 0; name && name[i] && i < 63; ++i)
        big[i] = name[i] >= 'a' && name[i] <= 'z' ? static_cast<char>(name[i] - 32) : name[i];
    for (const char* t : kThese)
        if (std::strstr(big, t))
            return true;
    return false;
}

// The five states of the game's quick-time clip ("<what>;<state>"), and none.
enum class QteState : uint8_t { kNone, kStart, kMash, kHold, kSuccess, kFail };
inline QteState StateOf(const char* text) {
    const char* const semi = text ? std::strchr(text, ';') : nullptr;
    if (!semi)
        return QteState::kNone;
    static constexpr const char* kStates[] = {"start", "mash", "hold", "success", "fail"};
    for (int i = 0; i < 5; ++i)
        if (std::strcmp(semi + 1, kStates[i]) == 0)
            return static_cast<QteState>(i + 1);
    return QteState::kNone;
}
// SPACE is also what the clip shows for play's own Jump (The Great Destroyer's jump onto the train): no grip answers that one, and it is lost by whoever squeezes.
// So a SPACE is the grips' only while something they answer is awaited, or in a scene's camera (live); the other keys are only ever a quick-time event's.
inline bool GripsOwn(const char* text, bool live) { return live || std::strncmp(text, "EIAQuicktimeDown;", 17) != 0; }
inline Kind KindOf(QteState s) { return s == QteState::kMash ? Kind::kTap : s == QteState::kHold ? Kind::kHold : Kind::kOnce; }

// ---- The game's own table of words ----
// Its interface's translator (01756290, checked by gripprompts::kPlaces) asks it so: "movzx eax, byte [the flag]; push eax; push edi (the id); push esi (the
// answer, 0x400 bytes); call 0175FCD0". The original build's address of that, and the 2026-12-10 update's; the call's target and the flag are read from it.
struct WordsAsked {
    uint32_t old, now;
};
constexpr WordsAsked kWordsAsked{0x017562E8, 0x017FE508};
inline bool WordsAskedAsRead(const uint8_t (&code)[15], uint32_t at, uint32_t& to, uint32_t& flag) {
    if (code[0] != 0x0F || code[1] != 0xB6 || code[2] != 0x05 || code[7] != 0x50 || code[8] != 0x57 || code[9] != 0x56 || code[10] != 0xE8)
        return false;
    int32_t distance = 0;
    std::memcpy(&flag, code + 3, 4);
    std::memcpy(&distance, code + 11, 4);
    to = at + 15 + static_cast<uint32_t>(distance);
    return flag > 0x00400000 && to > 0x00400000 && to < 0x04000000;
}

// ---- How an icon looks at a moment ----
struct Look {
    float alpha = 0.0f;       // all of it
    float lit = 1.0f;         // the grip (or trigger): 1 lit, 0 dark
    float bright = 0.0f;      // a tap that counted, the end's flash: 0..1
    float arc = -1.0f;        // the hold's share done (below 0: none)
    float tap = -1.0f;        // the tap's rings: where in its beat, 0..1 (below 0: none)
    float end = -1.0f;        // the flash's ring as it's done: 0..1 (below 0: none)
};
constexpr double kPulse = 1.0, kBeat = 1.0 / 3.5;         // s: the gentle pulse, and a tap's beat (3 and a half a second)
constexpr double kPromptIn = 0.23, kPromptOut = 0.18;     // a world prompt comes as the game's own does (7 pictures at 30 a second) and goes
constexpr double kEventIn = 0.05, kEventOut = 0.15;       // a quick-time event's: there from the first picture (half), whole within 60 ms
constexpr double kGap = 0.25;                             // the next one this soon after: the icon stays up between them
constexpr double kDark = 0.13;                            // a new squeeze wanted: the grip dark this long, then lit again
constexpr double kFlash = 0.45;                           // done: the ring of light going out
constexpr double kFailed = 0.30;                          // missed: it dims and goes
constexpr double kJump = 0.14;                            // a tap that counted

inline float Share(double now, double from, double length) { return static_cast<float>(std::clamp((now - from) / length, 0.0, 1.0)); }
inline float Soft(float t) { return t * t * (3.0f - 2.0f * t); }
// The lit grip and the beat's rings for a kind, `t` seconds from when it came up (so every one begins lit).
inline void Pace(Kind k, double t, Look& l) {
    if (k == Kind::kTap) {
        const double beat = t / kBeat, in = beat - std::floor(beat);
        l.lit = 0.12f + 0.88f * static_cast<float>(0.5 + 0.5 * std::cos(6.283185307 * in));
        l.tap = static_cast<float>(in);
    } else {
        l.lit = 0.80f + 0.20f * static_cast<float>(std::cos(6.283185307 * t / kPulse));
    }
}

struct Camera {              // one picture's, as its views were built (views::BuiltCameras)
    float rows[9] = {};      // right, up, back
    float eye[3] = {};       // the middle of the eyes
    float fov = 0.0f, aspect = 1.0f;  // radians top to bottom, width over height
    float along[2] = {};     // each eye along the right
    float off[2][2] = {};    // each eye's window moved (views::OffCentre: shares of it, right and up)
};
constexpr float kDegree = 3.14159265f / 180.0f;
// A picture enlarged (the jet's targeting camera and the drone's all round him, the tank's own zoom) is drawn with an angle that many times narrower and the eyes that much nearer to each
// other, and handed over at the usual angle. What the mod lays into it is laid in at the usual angle, the eyes where they are: a sign is as large and as far before the head at every step
// of the zoom (Going Hunting, 2026-12-23: a card of the pod's was six times as large at its 24 degrees and out of the picture at 5). How many times: 1 for any other picture.
inline float TimesOf(float drawnFov, float shownFov) {
    if (!(drawnFov > 0.0f && shownFov > drawnFov * 1.001f && shownFov < 3.0f))
        return 1.0f;
    return std::tan(0.5f * shownFov) / std::tan(0.5f * drawnFov);
}
// ... and where a thing of the world stands for such a sign: that many times as far off the picture's middle, as far away as it is.
inline void OnEnlarged(const Camera& c, float times, const float* where, float* out) {
    float off[3] = {};
    for (int a = 0; a < 2; ++a) {
        const float* const axis = c.rows + 3 * a;
        const float d = (where[0] - c.eye[0]) * axis[0] + (where[1] - c.eye[1]) * axis[1] + (where[2] - c.eye[2]) * axis[2];
        for (int i = 0; i < 3; ++i)
            off[i] += axis[i] * d * (times - 1.0f);
    }
    for (int i = 0; i < 3; ++i)
        out[i] = where[i] + (times > 1.0f ? off[i] : 0.0f);
}
inline float Dot(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline void Cross(const float* a, const float* b, float* c) {
    c[0] = a[1] * b[2] - a[2] * b[1], c[1] = a[2] * b[0] - a[0] * b[2], c[2] = a[0] * b[1] - a[1] * b[0];
}
inline bool Unit(float* v) {
    const float l = std::sqrt(Dot(v, v));
    if (!(l > 1e-6f) || !std::isfinite(l))
        return false;
    v[0] /= l, v[1] /= l, v[2] /= l;
    return true;
}

// ---- The world's prompts, as the game asks for them each frame ----
constexpr double kGoneAfter = 0.15;  // not asked for this long, and this many pictures: gone (the game asks every frame a prompt is up)
constexpr uint32_t kGonePictures = 4;
struct Prompt {
    bool used = false;
    uint32_t key[3] = {};   // the entity, the id and the kind of icon the game gave it
    Button button = Button::kGrip;
    Kind kind = Kind::kOnce;
    float progress = 0.0f;  // the hold's
    float at[3] = {};
    bool ahead = false;     // one with no place in the world: it hangs before the eyes
    bool ranged = false;    // a use point's: shown from kNearBy on (a vehicle's place may be its middle, further off than he can stand)
    float show = 0.0f;      // how far it is let be seen (Settle), 0..1
    int sentence = -1;      // the words beside it (the run's; -1 none)
    double since = 0.0, asked = 0.0;
    uint32_t picture = 0;   // the picture it was last asked in
};
inline bool Gone(const Prompt& p, double now, uint32_t picture) { return now - p.asked > kGoneAfter && picture - p.picture >= kGonePictures; }
inline Look LookOf(const Prompt& p, double now, uint32_t picture) {
    Look l;
    const float in = Soft(Share(now, p.since, kPromptIn));
    l.alpha = Gone(p, now, picture) ? in * (1.0f - Share(now, p.asked + kGoneAfter, kPromptOut)) : in;
    l.alpha *= Soft(p.show);
    Pace(p.kind, now - p.since, l);
    if (p.kind == Kind::kHold && p.progress > 0.002f)
        l.arc = (std::min)(1.0f, p.progress), l.lit = 1.0f;
    return l;
}
constexpr float kNearBy = 2.0f, kNearByStill = 2.3f;     // m along the ground: a use point's shows from here on; up, it stays till there
constexpr float kFacing = 30.0f, kFacingStill = 36.0f;   // degrees he is turned from it (TurnedFrom), likewise
// ... and near it, till its place is this far aside of where he looks (sin), so 50 degrees at arm's length: a prompt may stand above or beside the thing itself
// (Comrades' wire: 35 and 44 degrees off for who looks straight at its box from 0.45 m, the sitting of 2026-12-22).
constexpr float kAsideNear = 0.40f, kFacingNear = 50.0f;  // m, degrees
inline float FacingAt(float metres) {
    return std::clamp(std::asin(std::clamp(kAsideNear / (std::max)(metres, 0.01f), 0.0f, 1.0f)) / kDegree, kFacing, kFacingNear);
}
constexpr float kOther = 8.0f;                           // another one takes its turn if it's that much nearer the middle
constexpr double kWaits = 5.0;                           // s asked for by the game and he comes no nearer (he may not be able to): shown where it is
constexpr double kShowIn = 0.15, kShowOut = 0.18;
// How far he is turned from a thing, degrees: sideways whole (less for one near underfoot or overhead, where the side means little), up or down by half: a door's
// handle at arm's length is 40 degrees under the eyes, a body on the ground 60. to: a unit vector from the eyes.
inline float TurnedFrom(const Camera& c, const float* to) {
    const float look = std::clamp(-c.rows[7], -1.0f, 1.0f), high = std::clamp(to[1], -1.0f, 1.0f);
    float x = -c.rows[6], z = -c.rows[8];
    if (x * x + z * z < 0.25f)  // (looking nearly straight up or down: the way ahead by the head's right)
        x = c.rows[2], z = -c.rows[0];
    const float a = std::sqrt(x * x + z * z), b = std::sqrt(to[0] * to[0] + to[2] * to[2]);
    const float side = a > 1e-4f && b > 1e-4f ? std::acos(std::clamp((x * to[0] + z * to[2]) / (a * b), -1.0f, 1.0f)) / kDegree * b : 0.0f;
    const float down = 0.5f * (std::asin(high) - std::asin(look)) / kDegree;
    return std::sqrt(side * side + down * down);
}
constexpr int kMostPrompts = 6;
struct Prompts {
    Prompt at[kMostPrompts];
    int up = -1;            // the one shown
    double settled = 0.0;
    // Once a picture: which one shows, the others none, and the next only as the last has gone: never two at once. event: a quick-time event's icon is up: none.
    void Settle(const Camera& c, double now, bool event) {
        const float step = static_cast<float>(std::clamp(now - settled, 0.0, 0.1));
        settled = now;
        int best = -1;
        float least = 1e9f;
        for (int i = 0; i < kMostPrompts && !event; ++i) {
            const Prompt& p = at[i];
            if (!p.used || now - p.asked > kGoneAfter)
                continue;
            const bool was = i == up;
            float aside = 0.0f;
            if (!p.ahead) {
                float to[3] = {p.at[0] - c.eye[0], p.at[1] - c.eye[1], p.at[2] - c.eye[2]};
                const float flat = std::sqrt(to[0] * to[0] + to[2] * to[2]), facing = FacingAt(std::sqrt(flat * flat + to[1] * to[1]));
                if (Unit(to))
                    aside = TurnedFrom(c, to);
                if ((p.ranged && flat > (was ? kNearByStill : kNearBy) && now - p.since < kWaits) || aside > facing + (was ? kFacingStill - kFacing : 0.0f))
                    continue;
            }
            const float score = aside - (was ? kOther : 0.0f);
            if (score < least)
                least = score, best = i;
        }
        bool clear = true;
        for (int i = 0; i < kMostPrompts; ++i)
            clear = clear && (i == best || !at[i].used || at[i].show <= 0.0f);
        for (int i = 0; i < kMostPrompts; ++i) {
            float& show = at[i].show;
            show = event ? 0.0f : std::clamp(show + (i == best && clear ? step / static_cast<float>(kShowIn) : -step / static_cast<float>(kShowOut)), 0.0f, 1.0f);
        }
        up = best;
    }
    // The slot for a prompt asked for now: its own, else a free one (fresh: it comes up now), else null: more at once than any level has.
    Prompt* Ask(const uint32_t (&key)[3], double now, uint32_t picture, bool* fresh = nullptr) {
        Prompt* slot = nullptr;
        for (Prompt& p : at) {
            if (p.used && std::memcmp(p.key, key, sizeof(key)) == 0) {
                const bool back = Gone(p, now, picture);  // (it was on its way out: it comes in again)
                if (back)
                    p.since = now;
                if (fresh)
                    *fresh = back;
                p.asked = now, p.picture = picture;
                return &p;
            }
            if (!p.used && !slot)
                slot = &p;
        }
        if (!slot)
            return nullptr;
        *slot = Prompt{};
        slot->used = true;
        std::memcpy(slot->key, key, sizeof(key));
        slot->since = slot->asked = now, slot->picture = picture;
        if (fresh)
            *fresh = true;
        return slot;
    }
    // Drops those gone and faded. How many stay.
    int Step(double now, uint32_t picture) {
        int n = 0;
        for (Prompt& p : at) {
            if (p.used && Gone(p, now, picture) && now > p.asked + kGoneAfter + kPromptOut)
                p.used = false;
            n += p.used;
        }
        return n;
    }
};

// ---- The quick-time event: one icon, before the eyes ----
struct Event {
    enum class At : uint8_t { kNone, kUp, kDone, kMissed, kLeft };
    At at = At::kNone;
    Kind kind = Kind::kOnce;
    uint32_t what = 0;       // which key the game asked for, so another one is told from the same said again
    double since = 0.0;      // when the icon came up (it stays through a scene's one key after another)
    double wanted = 0.0;     // when this press was asked for: the grip is dark a moment from there if the icon was up already
    bool again = false;      // ... it was
    double ended = 0.0;      // done, missed or taken away
    double counted = -1.0;   // the last tap that counted
    uint32_t presses = 0, prompts = 0;  // (the log's)

    bool Shown(double now) const {
        switch (at) {
        case At::kNone: return false;
        case At::kUp: return true;
        case At::kDone: return now - ended < kFlash;
        case At::kMissed: return now - ended < kFailed;
        default: return now - ended < kGap + kEventOut;
        }
    }
    // The game asks for a press. False: the same one said again.
    bool Ask(Kind k, uint32_t key, double now) {
        if (at == At::kUp && kind == k && what == key)
            return false;
        again = Shown(now);
        if (!again)
            since = now, presses = 0, prompts = 0;
        ++prompts;
        at = At::kUp, kind = k, what = key, wanted = now, counted = -1.0;
        return true;
    }
    void Counted(double now) {
        if (at == At::kUp)
            counted = now, ++presses;
    }
    void Done(double now) {
        if (at == At::kUp || at == At::kLeft)
            at = At::kDone, ended = now;
    }
    void Missed(double now) {
        if (at == At::kUp || at == At::kLeft)
            at = At::kMissed, ended = now;
    }
    // Its clip told to go (a flash under way goes on).
    void Leave(double now) {
        if (at == At::kUp)
            at = At::kLeft, ended = now;
    }
    Look LookNow(double now) const {
        Look l;
        if (!Shown(now))
            return l;
        l.alpha = 0.5f + 0.5f * Share(now, since, kEventIn);
        Pace(kind, now - wanted - (again ? kDark : 0.0), l);
        if (again && now - wanted < kDark)
            l.lit = 0.0f, l.tap = -1.0f;
        if (counted >= 0.0 && now - counted < kJump)
            l.bright = 1.0f - Share(now, counted, kJump);
        if (at == At::kDone) {
            const float t = Share(now, ended, kFlash);
            l.end = t, l.lit = 1.0f, l.tap = -1.0f, l.bright = (std::max)(l.bright, 1.0f - t);
            l.alpha *= now - ended < kGap ? 1.0f : 1.0f - Share(now, ended + kGap, kFlash - kGap);
            if (kind == Kind::kHold)
                l.arc = 1.0f;
        } else if (at == At::kMissed) {
            l.lit = 0.0f, l.tap = -1.0f;
            l.alpha *= 0.6f * (1.0f - Share(now, ended, kFailed));
        } else if (at == At::kLeft) {
            l.lit = 0.0f, l.tap = -1.0f;
            l.alpha *= 1.0f - Share(now, ended + kGap, kEventOut);
        }
        return l;
    }
};

// A file's path in the game (".../Weapons/..."), which a gun on the ground came with for its name (the sitting of 2026-12-22): never words for the player.
inline bool IsPath(const char* text) { return text && std::strpbrk(text, "/\\") && !std::strchr(text, ' '); }

// The level gone from under an icon (a checkpoint loaded, a death, a film): no two eyes' pictures this long, or his soldier gone who was there while it was up
// (none all through it says nothing: a scene may have none). Its clip's own end, or the "Reset" of the next, needn't come then.
constexpr double kLevelGone = 0.5;
struct LevelGone {
    double seen = -1.0;  // it was last there
    bool had = false;    // his soldier was
    bool Step(bool eyes, bool soldier, double now) {
        had |= soldier;
        if ((eyes && (soldier || !had)) || seen < 0.0)
            seen = now;
        return now - seen > kLevelGone;
    }
};

// ---- The scripted moments with one key and no clip of the game's (docs/research/grip-icon.md: Uprising's van, the blocked door, the rappel, the gas mask, the
// trains) ----
// The game awaits a quick-time action and shows nothing the mod can take: the icon comes up for it all the same, from what the game's input triggers await
// (qtewatch.h). Only in a scripted moment, or in play while it is young (input.cpp's same 10 s), never with a prompt of any other kind up.
constexpr double kSingleAfter = 0.03;   // awaited this long before it shows (a fight's or the game's own prompt comes first)
constexpr double kSingleGone = 0.12;    // not awaited this long: over
constexpr double kSingleMost = 20.0;    // unanswered this long: it goes (a trigger left live)
constexpr double kStillWanted = 0.35;   // a press the game saw, and it awaits the same this long after: it wants them again and again
constexpr uint32_t kSingle = 0x51000000u;  // (Event::what of one)
// InteractDrag alone (E): the game's data counts its releases, each close behind its press, and ends it at the fifth or sixth (Guillotine's blocked door,
// Uprising's van; Comrades' gas mask listens 5.5 s whatever is pressed): taps from its first picture. The others are told by what the game does next.
constexpr unsigned kDragKey = 1u;  // (qte::kKeyE)
inline bool SingleMash(unsigned awaited) { return awaited == kDragKey; }
struct SingleIn {
    unsigned awaited = 0;    // the quick-time actions' keys awaited, no fight's prompt up
    unsigned hold = 0;       // ... held
    bool fits = false;       // a scripted moment, or young in play; nothing else of the game's up
    bool repeat = false;     // the game's own row says so ("REPEAT")
    bool counted = false;    // a press the game saw, this frame
};
struct Single {
    unsigned key = 0;
    double since = 0.0, seen = 0.0, counted = -1.0, last = 0.0;
    bool up = false, spent = false, tap = false;
    // One frame: what the event is told.
    void Step(const SingleIn& in, double now, Event& e) {
        const bool now_ = in.awaited != 0 && in.fits;
        if (now_) {
            if (!key || in.awaited != key)
                key = in.awaited, since = now, last = now, up = false, spent = false, tap = false, counted = -1.0;
            seen = now;
        }
        if (!key)
            return;
        if (in.counted && up)
            counted = last = now;
        if (now - seen > kSingleGone || (in.awaited && !in.fits)) {
            if (up && e.at == Event::At::kUp && e.what == kSingle + key)
                counted >= 0.0 ? e.Done(now) : e.Leave(now);
            *this = Single{};
            return;
        }
        if (up && now - last > kSingleMost) {
            if (e.what == kSingle + key)
                e.Leave(now);
            up = false, spent = true;
        }
        if (spent || now - since < kSingleAfter)
            return;
        tap = tap || in.repeat || SingleMash(key) || (counted >= 0.0 && now - counted > kStillWanted);
        const Kind k = tap ? Kind::kTap : (in.hold & key) == key ? Kind::kHold : Kind::kOnce;
        if (!up || e.kind != k)
            e.Ask(k, kSingle + key, now);
        up = true;
    }
};

// ---- Where and how big ----
constexpr float kMetres = 0.055f;                      // the ring's radius at its true size: 11 cm across, the game's own at arm's length
constexpr float kLeastDegrees = 3.4f, kMostDegrees = 7.0f;  // across, as seen (the brief's floor: 2.2)
constexpr float kFloorDegrees = 2.2f;
constexpr float kAhead = 0.55f;                        // m: a quick-time event's, before all it's about: at 1.2 m it stood behind the face it was drawn over (0.6 to 0.7 m off), double
constexpr float kAheadAs = 1.2f;                       // ... as large to the eyes as one this far off
constexpr float kNearest = 0.30f;                      // m: never nearer to the eyes than this
constexpr float kRingUnits = 138.0f;

struct Placed {
    float at[3] = {}, right[3] = {}, up[3] = {};
    float unit = 0.0f;       // metres a unit of the drawing
    float distance = 0.0f;   // from the middle of the eyes
    float aside = 0.0f;      // degrees off the middle of the view
    bool ok = false;
};
inline float UnitAt(float distance, float size) {
    const float across = std::clamp(2.0f * std::atan(kMetres * size / distance) / kDegree, (std::max)(kFloorDegrees, kLeastDegrees * size), kMostDegrees * size);
    return distance * std::tan(0.5f * across * kDegree) / kRingUnits;
}
// A prompt at its own place: it faces the middle of the eyes and stands upright by the world (as a thing right overhead or underfoot can't: there by the head).
inline Placed PlaceAt(const Camera& c, const float* where, float size) {
    Placed p;
    float to[3] = {where[0] - c.eye[0], where[1] - c.eye[1], where[2] - c.eye[2]};
    float distance = std::sqrt(Dot(to, to));
    if (!std::isfinite(distance) || distance > 400.0f)
        return p;
    if (!Unit(to)) {
        for (int i = 0; i < 3; ++i)
            to[i] = -c.rows[6 + i];
        distance = kNearest;
    }
    distance = (std::max)(distance, kNearest);
    const float steep = Soft(std::clamp((std::fabs(to[1]) - 0.80f) / 0.17f, 0.0f, 1.0f));
    float up[3];
    for (int i = 0; i < 3; ++i) {
        p.at[i] = c.eye[i] + to[i] * distance;
        up[i] = (i == 1 ? 1.0f - steep : 0.0f) + c.rows[3 + i] * steep;
    }
    Cross(up, to, p.right);
    if (!Unit(p.right))
        std::memcpy(p.right, c.rows, sizeof(p.right));
    if (Dot(p.right, c.rows) < 0.0f && steep < 1.0f) {  // (either handedness: its right is the eyes' right)
        float mine[3];
        Cross(to, up, mine);
        if (Unit(mine) && Dot(mine, c.rows) > 0.0f)
            std::memcpy(p.right, mine, sizeof(mine));
    }
    Cross(p.right, to, p.up);
    Unit(p.up);
    if (Dot(p.up, up) < 0.0f)
        for (float& v : p.up)
            v = -v;
    p.distance = distance;
    p.unit = UnitAt(distance, size);
    p.aside = std::acos(std::clamp(-Dot(to, c.rows + 6), -1.0f, 1.0f)) / kDegree;
    p.ok = std::isfinite(p.unit) && std::isfinite(p.right[0]) && std::isfinite(p.up[0]);
    return p;
}
// One before the eyes, turning with the head: `metres` off, `down` degrees under the middle. as: seen as large as one that far off (0: its own distance).
inline Placed PlaceAhead(const Camera& c, float metres, float down, float size, float as = 0.0f) {
    Placed p;
    const float s = std::sin(down * kDegree), k = std::cos(down * kDegree);
    for (int i = 0; i < 3; ++i) {
        p.at[i] = c.eye[i] - c.rows[6 + i] * metres * k - c.rows[3 + i] * metres * s;
        p.right[i] = c.rows[i];
        p.up[i] = c.rows[3 + i] * k - c.rows[6 + i] * s;
    }
    p.distance = metres, p.aside = down;
    p.unit = as > 0.0f ? UnitAt(as, size) * metres / as : UnitAt(metres, size);
    p.ok = std::isfinite(p.at[0]) && std::isfinite(p.at[1]) && std::isfinite(p.at[2]);
    return p;
}
// A point of the world in an eye's picture: x and y times w, and w (its distance along the look), as Direct3D's clip space has them.
inline void InEye(const Camera& c, int eye, const float* at, float out[4]) {
    float v[3];
    for (int i = 0; i < 3; ++i)
        v[i] = at[i] - c.eye[i] - c.rows[i] * c.along[eye];
    const float z = -Dot(v, c.rows + 6), h = std::tan(0.5f * c.fov), w = h * c.aspect;
    out[0] = Dot(v, c.rows) / w - 2.0f * c.off[eye][0] * z;
    out[1] = Dot(v, c.rows + 3) / h - 2.0f * c.off[eye][1] * z;
    out[2] = 0.5f * z;
    out[3] = z;
}
// The four corners of a piece of the drawing (left, top, right, bottom in its units, y down) in an eye's picture, a strip's order. False: behind the eye.
inline bool Corners(const Camera& c, int eye, const Placed& p, const float (&box)[4], float (&out)[4][4]) {
    for (int i = 0; i < 4; ++i) {
        const float x = (i & 1 ? box[2] : box[0]) * p.unit, y = -(i & 2 ? box[3] : box[1]) * p.unit;
        const float at[3] = {p.at[0] + p.right[0] * x + p.up[0] * y, p.at[1] + p.right[1] * x + p.up[1] * y, p.at[2] + p.right[2] * x + p.up[2] * y};
        InEye(c, eye, at, out[i]);
        if (!(out[i][3] > 0.02f) || !std::isfinite(out[i][0]) || !std::isfinite(out[i][1]))
            return false;
    }
    return true;
}
// A quick-time event's sign stands before his own hands: kBefore nearer than the nearest of them under it (hand, m; 0 none), never nearer to the eyes than
// kNearest, else kAhead off; as large to the eyes wherever. (The hanging from the train and the metro's fight, 2026-12-22, both eyes: the sign, 0.55 m off, was
// painted on the back of his hand 0.36 m off: in a scene his arms carry no mark that keeps them over it.) Come up there at once; then nearer by kNearerBy and
// back by kFartherBy, m a second: never a leap.
constexpr float kBefore = 0.02f, kNearerBy = 4.0f, kFartherBy = 0.5f;
constexpr double kBeforeGone = 0.25;  // s without a sign: the next one is a new one
struct Before {
    float at = kAhead, least = kAhead;
    double last = -1.0;
    float Step(float hand, double now) {
        const float want = hand > 0.0f && std::isfinite(hand) ? std::clamp(hand - kBefore, kNearest, kAhead) : kAhead;
        const double passed = now - last;
        if (last < 0.0 || !(passed >= 0.0 && passed < kBeforeGone))
            at = least = want;
        else if (want < at)
            at = (std::max)(want, at - kNearerBy * static_cast<float>(passed));
        else
            at = (std::min)(want, at + kFartherBy * static_cast<float>(passed));
        last = now, least = (std::min)(least, at);
        return at;
    }
};
// What of the view an event's sign takes, its ring and its word under it, and half of how far an eye's own picture of a hand is from the middle's (tangents
// off the look: left, bottom, right, top).
inline void EventBox(float size, float (&box)[4]) {
    const float unit = UnitAt(kAheadAs, size) / kAheadAs;
    box[0] = -190.0f * unit - 0.03f, box[1] = -290.0f * unit, box[2] = 190.0f * unit + 0.03f, box[3] = 160.0f * unit;
}
// The game's words beside a prompt show as it is looked at: whole within 16 degrees of the middle, none past 22.
inline float SentenceShare(float aside) { return 1.0f - std::clamp((aside - 16.0f) / 6.0f, 0.0f, 1.0f); }
// The player's own hands and gun are over the icon, never it over them: whatever carries the first person's mark in the eye's stencil (depth3d.cpp's "mask 32")
// and is nearer than the icon, and whatever is nearer than kHands, metres, marked or not. The first person is drawn at its true distance in both sittings' logs of
// 2026-12-22 (z = 1.000003 w - 0.06), not squeezed within 0.25 m of the eye: by the distance alone the icon lay over the sleeve of the hand on the handguard.
constexpr float kHands = 0.25f;
constexpr unsigned kHandsMark = 32u;

}  // namespace gripicon
