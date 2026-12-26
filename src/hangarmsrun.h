#pragma once
// weapon.txt "scenearms" in the game: what skin.cpp calls of src/hangarms.h (which says what it's for), its word, its notes of a scene's pictures and its log
// lines. In play (no scripted camera) a draw costs one flag's read; in a scene a draw of his own is copied from the mod's own copy of its palette.

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <iterator>
#include <mutex>

#include "barehold.h"
#include "barestate.h"
#include "dimaarms.h"
#include "hangarms.h"
#include "log.h"
#include "sceneholdrun.h"
#include "weaponwords.h"

namespace hangarmsrun {

// ---- The word ----
inline std::atomic<int> g_mode{static_cast<int>(hangarms::kDefault)};
inline hangarms::Mode ModeNow() { return static_cast<hangarms::Mode>(g_mode.load(std::memory_order_relaxed)); }
// From the whole of weapon.txt, right after "sceneends" (null: no file), sceneEnds what that says: its line blanked, so no other word sees it.
inline void ReadWord(char* text, bool sceneEnds) {
    int mode = static_cast<int>(sceneEnds ? hangarms::kDefault : hangarms::Mode::kOff);
    constexpr char kWord[] = "scenearms";
    if (text)
        for (char* at = text; (at = const_cast<char*>(weaponwords::WordAt(at, kWord))) != nullptr;) {
            const char* p = at + sizeof(kWord) - 1;
            while (*p == ' ' || *p == '\t')
                ++p;
            mode = *p == '0' ? 0 : *p == '3' ? 3 : 1;
            while (at != text && at[-1] != '\n')
                --at;
            for (; *at && *at != '\n'; ++at)
                *at = ' ';
        }
    static int s_said = -1;
    g_mode.store(mode, std::memory_order_relaxed);
    if (s_said == mode)
        return;
    s_said = mode;
    Log("Scene arms: %s", mode == 1   ? "in a scripted moment his arms are left out while nothing moves them: at rest, closed round a gun the game isn't drawing, or off the flat "
                                        "game's screen (weapon.txt scenearms 1, the default: hangarms.h)"
                          : mode == 3 ? "a scripted moment's arms judged and said, nothing left out (weapon.txt scenearms 3)"
                                      : "a scripted moment's arms as the game sends them (weapon.txt scenearms 0, or sceneends 0)");
}

// ---- A scene's pictures ----
inline std::atomic<bool> g_scene{false};      // the last picture was a scripted camera's, with the word on: his draws noted
inline std::atomic<bool> g_watching{false};   // ... and his hands in one of the poses: his other first-person draws noted too
inline std::atomic<uint32_t> g_outFor{0};     // the picture his arms are left out of (its serial + 1; 0 none)
inline std::atomic<bool> g_whole{false};      // ... with all of him (at rest); else his arms alone
inline std::atomic<bool> g_moves{false};      // that picture's first draw of his arms showed them moved after all: drawn
inline std::atomic<bool> g_thing{false};      // another first-person thing of his drawn in the picture
inline std::atomic<uint32_t> g_left{0};       // draws left out since they went
inline std::mutex g_mutex;                    // those below
inline hangarms::Hands g_hands;
inline bool g_arms = false, g_pair = false, g_atRest = false;
inline hangarms::Forearms g_forearms;
inline scenehold::Collars g_collars;
inline hangarms::Camera g_camera;             // the scene's own, as made, in the arms' space (this picture's first)
inline double g_eye[3] = {};                  // ... and the player's eyes in it, his head's place put on
inline float g_drawn[9] = {};                 // ... and those eyes' right, up and back as his arms are drawn: with the head's turn, less what a gas mask at the face takes of it
inline hangarms::Joints g_joints;             // his hands and forearms from those eyes, the last picture's; none out of a scene
inline float g_jointRows[9] = {};             // ... and that picture's g_drawn
inline std::atomic<uint32_t> g_someLeft{0};   // the picture a draw of his has been left out of (its serial + 1): the rest of them too, whatever comes

inline bool Scene() { return g_scene.load(std::memory_order_relaxed); }

// Blackburn's bare arms' palette by the skeleton's bones (barehold.h's map onto the gloves', dimaarms.h's list of those): 0 where it's none of a glove's.
struct BareList {
    uint8_t bones[barehold::kBareBones] = {};
    constexpr BareList() {
        for (int k = 0; k < barehold::kBareBones; ++k)
            bones[k] = barehold::kBareGlove[k] >= 0 ? dimaarms::kMarineGloves[barehold::kBareGlove[k]] : uint8_t{0};
    }
};
inline constexpr BareList kBareList;
// ... and the body drawn with them (barestate.h's draws; every recording with them has each of their bones another draw's to the bit, and both collars carry
// the same shoulder as the upper arms do, to 0.1 mm): for hangarms::Fold alone, which asks a bone's side and the two collars. Of an arm's bones any one, of
// the body's any one.
inline constexpr uint8_t kArmL = 46, kArmR = 119, kBodyBone = 6, kCollarL = hangarms::kCollars[0], kCollarR = hangarms::kCollars[1];
inline constexpr uint8_t kBareTorso[] = {kArmL, kArmL, kBodyBone, kCollarL, kArmL, kBodyBone, kBodyBone, kBodyBone, kCollarR, kArmR, kArmR, kBodyBone, kArmR};
inline constexpr uint8_t kBareStrip[] = {kArmL, kArmL, kBodyBone, kCollarL, kCollarR, kArmR, kArmR};
struct BareDepth {
    uint8_t bones[57] = {};
    constexpr BareDepth() {
        for (int k = 0; k < 57; ++k)
            bones[k] = k < 16 ? kBodyBone : k == 16 ? kCollarL : k < 43 ? kArmL : k == 43 ? kCollarR : kArmR;
    }
};
inline constexpr BareDepth kBareDepth;
inline constexpr uint8_t kAllArm[] = {kArmR}, kNoArm[] = {kBodyBone};  // the arms, the cuff, one hand's depth copy, the chain on the cuff; the legs

// The palette's list of the skeleton's bones for a draw of his own arms or body; none for the pieces without one that's asked for.
struct List {
    bool his = false;  // one of his arms' or body's draws
    const uint8_t* bones = nullptr;
    int count = 0;
    const uint8_t* fold = nullptr;  // what his arms are left out of it by, where that's another list than bones (the bare arms' levels')
    int folds = 0;
};
// Of the bare arms' levels' draws, his arms and all that hangs on them apart from his body and legs.
inline List BareListOf(barestate::Kind kind, barestate::Part part) {
    const auto by = [](const auto& list) { return List{true, nullptr, 0, list, static_cast<int>(std::size(list))}; };
    if (kind == barestate::kArms)
        return {true, kBareList.bones, barehold::kBareBones, kAllArm, 1};
    if (kind == barestate::kCuff)
        return by(kAllArm);
    switch (part) {
    case barestate::kTorso: return by(kBareTorso);
    case barestate::kStripPart: return by(kBareStrip);
    case barestate::kBodyDepth: return by(kBareDepth.bones);
    case barestate::kLegs: return by(kNoArm);
    default: return by(kAllArm);
    }
}
// row: which of the Marines' rows it is (dimaarms::kMarineRows' order), dima: which of Dima's draws, -1 neither.
inline List ListOf(int row, int dima, uint32_t count, uint32_t start, int32_t base) {
    if (row >= 0 && row < dimaarms::kRowCount)
        return {true, dimaarms::kMarineRows[row].bones, dimaarms::kMarineRows[row].count};
    if (dima >= 0)
        return {true, dimaarms::kDraws[dima].bones, dimaarms::kDraws[dima].boneCount};
    const barestate::Kind bare = barestate::KindOf(count, start, base);
    if (bare == barestate::kNone || (count == 11970 && start == 11970))
        return {};  // (the train's pistol: a thing in his hand, not his arm)
    return BareListOf(bare, barestate::PartOf(count, start, base));
}

// A draw of his own (the player's own whole palette, bones: the game's, as it sent them), before any way of the mod's: read. In a scene alone.
inline void Take(const List& list, const float* palette, uint32_t serial) {
    std::lock_guard lock(g_mutex);
    const bool first = !g_arms;
    g_arms = true;
    if (!list.bones)
        return;
    hangarms::Take(g_hands, list.bones, list.count, palette);
    hangarms::Take(g_forearms, list.bones, list.count, palette);
    scenehold::Take(g_collars, list.bones, list.count, palette);
    const hangarms::Pair pair = hangarms::PairOf(list.bones, list.count);
    if (pair.left < 0 || pair.right < 0)
        return;
    const bool rest = hangarms::AtRest(palette + pair.left * 12, palette + pair.right * 12);
    g_atRest = g_pair ? g_atRest && rest : rest;
    g_pair = true;
    // (The body's depth pass comes first in every picture and has both arms: hands at rest in the last picture and moved in this one are drawn in this one.)
    static bool s_rested = false;
    if (first && s_rested && !rest && g_outFor.load(std::memory_order_relaxed) == serial + 1u)
        g_moves.store(true, std::memory_order_relaxed);
    if (first)
        s_rested = rest;
}
// Something else of the first person drawn: his gun's part, a thing in his hand. Come before any draw of his arms in a picture they were to be left out of, they're
// drawn round it.
inline void NoteThing(uint32_t serial) {
    g_thing.store(true, std::memory_order_relaxed);
    if (g_outFor.load(std::memory_order_relaxed) == serial + 1u && g_someLeft.load(std::memory_order_relaxed) != serial + 1u)
        g_moves.store(true, std::memory_order_relaxed);
}
// The scene's own camera in the arms' space (skin.cpp LockBody, beside the mask's): eye less the head's place put on it, its right, up and back; turn: what the lock
// has just turned them by.
inline void NoteCamera(const double* eye, const float* move, const float* rows, const float* turn) {
    if (!Scene())
        return;
    std::lock_guard lock(g_mutex);
    if (g_camera.known)
        return;
    for (int i = 0; i < 3; ++i)
        g_camera.eye[i] = eye[i] - move[i], g_eye[i] = eye[i];
    for (int i = 0; i < 9; ++i)
        g_camera.rows[i] = rows[i];
    hangarms::Turned(turn, rows, g_drawn);
    g_camera.known = true;
}
// How near his hands and forearms are under a sign straight before his eyes (hangarms::Under; the last picture's, by the view they were drawn with: a gas mask at the face holds
// them before it wherever the head looks): 0 none there, or no scene.
inline float Under(const float (&box)[4]) {
    if (!Scene())
        return 0.0f;
    std::lock_guard lock(g_mutex);
    return hangarms::Under(g_joints, g_jointRows, box);
}
// A draw of his in such a picture without his arms, palette the game's as sent (made over): nothing but arms: not drawn; none of them in it (his legs): as the
// game sends it.
inline hangarms::Folded Armless(const List& list, float* palette) {
    return list.fold ? hangarms::Fold(list.fold, list.folds, palette) : hangarms::Fold(list.bones, list.count, palette);
}
// Whether this picture's draws of his arms and body that would go as the game sent them are left out.
inline bool LeftOut(uint32_t serial) {
    return g_outFor.load(std::memory_order_relaxed) == serial + 1u && !g_moves.load(std::memory_order_relaxed);
}
inline void NoteLeft(uint32_t serial) {
    g_someLeft.store(serial + 1u, std::memory_order_relaxed);
    g_left.fetch_add(1, std::memory_order_relaxed);
}

// Once a picture, before the next one's draws (skin.cpp NoteScriptedRun): run, how many in a row from a scripted camera; next, the coming one's serial.
struct In {
    int run = 0;
    uint32_t next = 0;
    bool gun = false, key = false, fight = false;
    uint64_t now = 0;
    float dt = 1.0f / 72.0f;     // seconds since the last
    const float* eye = nullptr;  // the coming picture's camera in the world
    bool also = false;           // another word asks for a scene's draws (sceneneck, scenefocus, scenestab): noted with this one off too
};
inline void Step(const In& in) {
    static hangarms::State s_state;
    static struct Run {  // what the line at a scene's end says
        uint64_t from = 0;
        int pictures = 0, arms = 0, gun = 0, thing = 0, rest = 0, read = 0, left = 0, wouldBe = 0, back = 0, bins[41] = {}, nearest = -1, stretch = 0, longest = 0;
        float least = 999.0f, low[3] = {}, high[3] = {};
        int off = 0, offLeft = 0;  // off the flat game's screen, and left out for that alone
    } s_run;
    static bool s_said = false;
    const hangarms::Mode mode = ModeNow();
    const int run = mode == hangarms::Mode::kOff ? 0 : in.run;
    const bool scene = run > 0 || (in.also && in.run > 0);
    if (!scene && !g_scene.load(std::memory_order_relaxed))
        return;
    static hangarms::Points s_last;  // the last picture's, for the way they move
    hangarms::Hands hands;
    scenehold::Collars collars;
    hangarms::Points points;
    hangarms::Picture p;
    p.run = run, p.gun = in.gun, p.key = in.key, p.fight = in.fight;
    p.thing = g_thing.exchange(false, std::memory_order_relaxed);
    {
        std::lock_guard lock(g_mutex);
        hands = g_hands, collars = g_collars;
        p.arms = g_arms, p.atRest = g_pair && g_atRest;
        points = hangarms::PointsOf(g_hands, g_forearms, g_camera);
        sceneholdrun::NotePalms(scene ? in.run : 0, g_hands, g_camera.known ? g_camera.eye : nullptr, in.eye);
        g_joints = run > 0 && g_camera.known ? hangarms::JointsOf(g_hands, g_forearms, g_eye) : hangarms::Joints{};
        for (int i = 0; i < 9; ++i)
            g_jointRows[i] = g_drawn[i];
        g_hands = hangarms::Hands{};
        g_forearms = hangarms::Forearms{};
        g_collars = scenehold::Collars{};
        g_camera.known = false;
        g_arms = g_pair = g_atRest = false;
    }
    hangarms::Near closest;
    if (run > 0 && !p.atRest && hands.Whole()) {
        closest = hangarms::Nearest(hangarms::ShapeOf(hands));
        p.score = closest.score;
    }
    p.off = hangarms::OffScreen(points, &s_last);
    s_last = points;
    bool held = false;
    p.busy = sceneholdrun::Step(run, hands, collars, p.off > hangarms::kOffIn, in.dt, held);
    p.thing = p.thing || held;
    const bool was = s_state.out, wasPosed = s_state.posed, moved = g_moves.exchange(false, std::memory_order_relaxed);
    const int backWas = s_state.back + s_state.offBack;
    hangarms::Step(s_state, p);
    g_scene.store(scene, std::memory_order_relaxed);
    g_whole.store(p.atRest, std::memory_order_relaxed);
    g_watching.store(run > 0 && (s_state.held > 0 || s_state.offHeld > 0), std::memory_order_relaxed);
    g_outFor.store(s_state.out && mode == hangarms::Mode::kOn ? in.next + 1u : 0u, std::memory_order_relaxed);
    if (run > 0) {
        Run& r = s_run;
        if (!r.pictures)
            r.from = in.now;
        ++r.pictures;
        r.arms += p.arms, r.gun += p.gun, r.thing += p.thing, r.rest += p.atRest, r.left += was && !moved, r.back += s_state.back + s_state.offBack > backWas;
        r.off += p.off > hangarms::kOffIn, r.offLeft += was && !moved && !wasPosed;
        r.stretch = was && !moved ? r.stretch + 1 : 0;
        r.longest = std::max(r.longest, r.stretch);
        if (p.score < 999.0f) {
            ++r.read;
            ++r.bins[std::min(static_cast<int>(p.score), 40)];
            if (p.score < r.least)
                r.least = p.score, r.nearest = closest.rest;
            float palm[3];
            hangarms::Moved(hands.m[hangarms::kRightPalm], hangarms::kBind[hangarms::kRightPalm], palm);
            for (int i = 0; i < 3; ++i) {
                r.low[i] = r.read == 1 ? palm[i] : std::min(r.low[i], palm[i]);
                r.high[i] = r.read == 1 ? palm[i] : std::max(r.high[i], palm[i]);
            }
        }
        if (s_state.out && !was && !s_said) {
            s_said = true;  // (once a scene: the line at its end has the rest)
            Log("Scene arms: %s%s, %d pictures now, no gun drawn, no key awaited: %s from the scene's picture %d (scenearms %d)",
                !s_state.posed ? "his arms off the flat game's screen, where nobody was to see them"
                : p.atRest     ? "his arms at rest, nothing moving them"
                               : "his hands closed round a gun nobody draws: as they hold the ",
                !s_state.posed || p.atRest || closest.rest < 0 ? "" : hangarms::kRests[closest.rest].name, s_state.posed ? s_state.held : s_state.offHeld,
                mode == hangarms::Mode::kOn ? p.atRest ? "nothing of him drawn" : "drawn without them" : "would be left out", run + 1, static_cast<int>(mode));
        }
        return;
    }
    const Run r = s_run;
    s_run = Run{};
    s_said = false;
    const uint32_t left = g_left.exchange(0, std::memory_order_relaxed);
    if (r.pictures < 30)
        return;
    int middle = 0;
    for (int sum = 0; middle < 40 && (sum += r.bins[middle]) * 2 < r.read; ++middle) {
    }
    char hold[160] = "his hands never read whole";
    if (r.read)
        snprintf(hold, sizeof(hold), "nearest a gun's hold %.1f times its limit (%s), %d%s at the middle, his right palm over %.2f m", r.least,
                 r.nearest >= 0 ? hangarms::kRests[r.nearest].name : "?", middle, middle == 40 ? " or more" : "",
                 std::max({r.high[0] - r.low[0], r.high[1] - r.low[1], r.high[2] - r.low[2]}));
    Log("Scene arms: a scene of %.1f s, %d pictures: his arms sent in %d, a gun drawn in %d, something in his hands in %d, at rest in %d, off the "
        "flat game's screen in %d; %s; %s %d pictures (%u draws; %d for the screen alone), the longest %d in a row, back %d times (scenearms %d)",
        (in.now - r.from) / 1000.0, r.pictures, r.arms, r.gun, r.thing, r.rest, r.off, hold, mode == hangarms::Mode::kOn ? "left out of" : "would be left out of", r.left, left, r.offLeft, r.longest,
        r.back, static_cast<int>(mode));
}

}  // namespace hangarmsrun
