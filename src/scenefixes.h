#pragma once
// The three words for scripted scenes, what skin.cpp and input.cpp call of them, and their log lines:
//   maskscene 0/1   the gas mask going on and off whole and straight before the face (maskscene.h)
//   unposed 0/1/2   a soldier placed but not posed yet left out (unposed.h); "unposed 1 1": what the asking costs, a line every 10 s
//   scenemenu 0/1   the pause menu in a scripted scene too (scenemenu.h)
// Each is off with no line of its own, and then every call here is one read of a flag. The rules are in the pure headers; tools/scenefixtest.cpp runs them.

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>

#include "camera.h"
#include "log.h"
#include "maskscene.h"
#include "scenemenu.h"
#include "scenestart.h"
#include "unposed.h"
#include "viewturn.h"
#include "weaponwords.h"

namespace scenefixes {

inline std::atomic<bool> g_mask{maskscene::kOnByDefault}, g_menu{scenemenu::kOnByDefault};
inline std::atomic<int> g_unposed{unposed::kDefault};
inline std::atomic<float> g_maskRight{0.0f}, g_maskUp{0.0f};  // "maskscene 1 <right> <up> <out>": the eye so far from the game's own at the mask (metres; the word's are mm)
inline std::atomic<float> g_maskOut{maskscene::kFurther};      // ... and the one that goes on so much further out in front

inline std::atomic<bool> g_unposedCost{false};                 // "unposed 1 1"
inline double Seconds() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

// ---- The words (skin.cpp's ReadWeaponSelection: one call a line, one after the last) ----
struct Words {
    bool mask = maskscene::kOnByDefault, menu = scenemenu::kOnByDefault;
    int unposed = unposed::kDefault, cost = 0;
    float right = 0.0f, up = 0.0f, out = maskscene::kFurther * 1000.0f;
    bool Read(const char* line) {
        int on = 1;
        if (const char* w = weaponwords::WordAt(line, "maskscene")) {
            right = up = 0.0f, out = maskscene::kFurther * 1000.0f;
            sscanf_s(w + 9, "%d %f %f %f", &on, &right, &up, &out);
            mask = on != 0;
        } else if (const char* u = weaponwords::WordAt(line, "unposed")) {
            cost = 0;
            sscanf_s(u + 7, "%d %d", &on, &cost);
            unposed = on < 0 ? 0 : on > 2 ? 2 : on;
        } else if (const char* s = weaponwords::WordAt(line, "scenemenu")) {
            sscanf_s(s + 9, "%d", &on);
            menu = on != 0;
        } else {
            return false;
        }
        return true;
    }
    void Done() const {
        const auto metres = [](float mm) { return (mm > 60.0f ? 60.0f : mm > -60.0f ? mm : mm <= -60.0f ? -60.0f : 0.0f) * 0.001f; };
        const float r = metres(right), u = metres(up);
        if ((g_maskRight.exchange(r, std::memory_order_relaxed) != r) | (g_maskUp.exchange(u, std::memory_order_relaxed) != u))
            Log("Mask: at the mask your eyes %+.0f mm to the right and %+.0f up of the game's own (weapon.txt maskscene's other numbers)", r * 1000.0f, u * 1000.0f);
        const float o = out > 0.0f && out <= 300.0f ? out * 0.001f : 0.0f;
        if (std::fabs(g_maskOut.exchange(o, std::memory_order_relaxed) - o) > 1e-5f)
            Log("Mask: the one that goes on %.0f mm further out than the game has it (weapon.txt maskscene's last number; 60 without it)", o * 1000.0f);
        if (g_mask.exchange(mask, std::memory_order_relaxed) != mask)
            Log("Mask: %s", mask ? "the gas mask goes on and off straight before the face, the game's own arms with it, nothing of it cut by the near plane (weapon.txt "
                                   "maskscene 1: maskscene.h)"
                                 : "the scenes' arms as before while the gas mask goes on and off (weapon.txt maskscene 0, the default)");
        g_unposedCost.store(cost != 0, std::memory_order_relaxed);
        if (g_unposed.exchange(unposed, std::memory_order_relaxed) != unposed)
            Log("Unposed: %s", unposed == 0   ? "a soldier not posed yet is drawn as the game draws him (weapon.txt unposed 0, the default)"
                               : unposed == 1 ? "a soldier placed but not posed yet is left out: the lift's attacker, and anyone put near you as a scene begins (weapon.txt unposed 1: unposed.h)"
                                              : "a soldier placed but not posed yet is left out, anyone within 6 m at any time (weapon.txt unposed 2, a search: unposed.h)");
        if (g_menu.exchange(menu, std::memory_order_relaxed) != menu)
            Log("Input: B held for the pause menu %s", menu ? "answers in scripted scenes too, but for a key awaited or a fist fight (weapon.txt scenemenu 1: scenemenu.h)"
                                                            : "does nothing in scripted scenes (weapon.txt scenemenu 0, the default)");
    }
};

// ---- The mask ----
inline bool MaskOn() { return g_mask.load(std::memory_order_relaxed); }
inline std::mutex g_maskMutex;  // (all below but the flag)
inline maskscene::State g_maskState;
inline std::atomic<bool> g_maskNear{false};  // this picture has some of it: the arms and the mask drawn without the near plane's cut
constexpr int kMaskBuilds = 4;
inline camera::BodyTurn g_maskBuilds[kMaskBuilds];  // the frame's view builds as the view builder left them, for the mask's own main view
inline int g_maskBuildCount = 0;
inline double g_maskEye[3] = {};  // the game's own eye in the arms' space, and the picture it was noted in
inline uint32_t g_maskEyeAt = 0;
inline bool g_maskEyeKnown = false;
inline float g_maskSpot[3] = {};  // the mask as it was nearest: to the right, up and ahead in the game's own camera (m)
inline bool g_maskSpotKnown = false;

inline bool g_maskOthersSaid = false;  // another's mask was named in the log in this scene
inline double g_maskSteppedAt = 0.0;   // when the state was last stepped (Seconds)
// What each of the mask's own draws said of its place in this scene, by its bone: said at its end, whatever was made of it.
struct MaskRead {
    uint32_t draws = 0, unbound = 0;                // drawn; with no bones of its own bound
    uint32_t his = 0, others = 0, elsewhere = 0;   // under kReach, from there to kOthers, farther or no number
    float world = 1e9f, arms = 1e9f;                // the nearest to the eye in the world, and in the arms' space (m)
};
inline MaskRead g_maskReads[maskscene::kMaskDraws];
inline bool g_maskReadAny = false;

// (g_maskMutex) The eye's place at the mask beside the game's own: to the right, up and back.
inline void MaskOff(float* off) {
    off[0] = g_maskRight.load(std::memory_order_relaxed), off[1] = g_maskUp.load(std::memory_order_relaxed);
    off[2] = g_maskState.rigid ? g_maskOut.load(std::memory_order_relaxed) : 0.0f;
}

// A frame's view builds as the body lock has just latched them (BeginBodyFrame): the arms' views' turn and move by this picture's weight.
inline void BringMask(camera::BodyTurn* builds, int count, uint32_t picture, double now = Seconds()) {
    if (!MaskOn()) {
        g_maskNear.store(false, std::memory_order_relaxed);
        return;
    }
    std::lock_guard lock(g_maskMutex);
    const maskscene::State was = g_maskState;
    const maskscene::Change change = maskscene::Step(g_maskState, picture, count > 0, static_cast<float>(std::fmin(1.0, std::fmax(0.0, now - g_maskSteppedAt))));
    if (!was.started || was.stepped != picture)
        g_maskSteppedAt = now;
    const maskscene::State& s = g_maskState;
    g_maskNear.store(s.weight > 0.0f, std::memory_order_relaxed);
    if (change == maskscene::Change::kStarted) {
        // How far the level picture is turned from the game's own camera: about what it would have been off the face.
        const float* turn = count > 0 ? builds[0].turn : nullptr;
        Log("Mask: the gas mask %s %.0f cm from the eye: brought before your face over 0.2 s, the arms with it (the game's own camera looks %.0f degrees off where you do; maskscene 1)",
            s.own ? "is" : "in his hands, the nearer palm", s.away * 100.0f, turn ? std::acos(std::fmax(-1.0f, std::fmin(1.0f, turn[8]))) * 57.29578f : 0.0f);
    } else if (change == maskscene::Change::kOver) {
        char spot[120] = "";
        if (g_maskSpotKnown)
            std::snprintf(spot, sizeof(spot), " (its middle %+.0f mm to the right, %+.0f up, %.0f ahead in the game's own camera)", g_maskSpot[0] * 1000.0f, g_maskSpot[1] * 1000.0f,
                          g_maskSpot[2] * 1000.0f);
        g_maskSpotKnown = false;
        // Each of its own draws: how many were brought along (by its main view's constants, by a view-projection alone) and how many weren't.
        std::string draws;
        for (int d = 0; d < maskscene::kMaskDraws; ++d) {
            const maskscene::State::Tally& t = was.draws[d];
            if (!(t.main + t.whole + t.other + t.none + t.out))
                continue;
            char one[240];
            std::snprintf(one, sizeof(one), "; %s (%u from %u): %u by its main view, %u by its view-projection alone, %u left with another view (a shadow's), %u with none known, its place known in %u, %u not drawn (in the face)",
                          maskscene::kMasks[d].what, maskscene::kMasks[d].count, maskscene::kMasks[d].start, t.main, t.whole, t.other, t.none, t.placed, t.out);
            draws += one;
        }
        Log("Mask: done, the arms back on the scene: %u pictures of it, %.0f cm from the eye at the nearest%s%s (maskscene 1)", was.pictures, was.nearest * 100.0f, spot, draws.c_str());
        g_maskState = maskscene::State{};
        g_maskState.started = true, g_maskState.stepped = picture;
    }
    g_maskBuildCount = count < kMaskBuilds ? count : kMaskBuilds;
    float off[3];
    MaskOff(off);
    for (int b = 0; b < count; ++b) {
        if (b < g_maskBuildCount)
            g_maskBuilds[b] = builds[b];
        maskscene::Bring(builds[b].turn, builds[b].move, builds[b].before, s.weight, off);
    }
}
// A picture ended with no scripted camera (Present's thread): what the scene had of the mask is over, said so if it was still brought.
inline void EndMask(uint32_t picture) {
    if (!MaskOn())
        return;
    {
        std::lock_guard lock(g_maskMutex);
        if (g_maskReadAny) {
            std::string reads;
            for (int d = 0; d < maskscene::kMaskDraws; ++d) {
                const MaskRead& r = g_maskReads[d];
                if (!r.draws)
                    continue;
                char one[320], world[16] = "-", arms[16] = "-";
                if (r.world < 1e8f)
                    std::snprintf(world, sizeof(world), "%.2f", r.world);
                if (r.arms < 1e8f)
                    std::snprintf(arms, sizeof(arms), "%.2f", r.arms);
                std::snprintf(one, sizeof(one), "; %s (%u from %u): %u draws, %u with no bone of its own bound, %u under %.1f m, %u from there to %.0f, %u farther; the nearest %s m in the world, %s in the arms' space",
                              maskscene::kMasks[d].what, maskscene::kMasks[d].count, maskscene::kMasks[d].start, r.draws, r.unbound, r.his, maskscene::kReach, r.others, maskscene::kOthers, r.elsewhere,
                              world, arms);
                reads += one;
            }
            Log("Mask: how far from the eye the scene's gas masks were by their own bones%s (maskscene 1)", reads.c_str());
            for (MaskRead& r : g_maskReads)
                r = MaskRead{};
            g_maskReadAny = g_maskOthersSaid = false;
        }
        if (!g_maskState.started || !(g_maskState.any || g_maskState.place || g_maskState.along > 0.0f))
            return;
    }
    BringMask(nullptr, 0, picture);
}
// An arms' view the lock has just turned (LockBody, before it's moved to its eye), by a build as BringMask left it: the game's own eye in the arms' space.
inline void NoteMaskCamera(const double* eye, const camera::BodyTurn& build, uint32_t picture) {
    if (!MaskOn())
        return;
    std::lock_guard lock(g_maskMutex);
    for (int i = 0; i < 3; ++i)
        g_maskEye[i] = eye[i] - build.move[i];
    g_maskEyeAt = picture, g_maskEyeKnown = true;
}
// One of his arms' own draws the game's way in a scripted picture: where his palms are (bones: the draw's, bound for it; how many of them; the entry of each
// palm's, -1 none, and its middle where the mesh is made). True: drawn without the near plane's cut.
inline bool ArmsUncut(const float* bones, int count, const int* entry, const float (*middle)[3], uint32_t picture) {
    if (bones) {
        std::lock_guard lock(g_maskMutex);
        for (int h = 0; h < 2; ++h)
            if (g_maskEyeKnown && picture - g_maskEyeAt <= 1u && entry[h] >= 0 && entry[h] < count)
                maskscene::Palm(g_maskState, maskscene::Away(bones + 12 * entry[h], middle[h], g_maskEye), picture);
    }
    return g_maskNear.load(std::memory_order_relaxed);
}
// One of the mask's own draws in a scripted picture (mask: maskscene::MaskOf's): noted, and where it is by its bones (the draw's, bound for it, count of them;
// null: not known), in the world or the arms' space, whichever has it near;
// and brought along with the arms, whichever of them is bound for it: view (its per-view constants, 352 bytes, a copy; null: not) and whole (a view-projection alone, 80
// bytes, a copy; null: not). beside: that view as it was, bound or not (the same eye's, for whole's own numbers; null: none). What was changed: 1 view, 2 whole;
// 4: not to be drawn, it's in the face; 8: another's, drawn as the game has it.
inline int MaskView(const maskscene::Mask& mask, const float* bones, int count, float* view, float* whole, const float* beside, uint32_t picture) {
    std::lock_guard lock(g_maskMutex);
    maskscene::State::Tally& tally = g_maskState.draws[&mask - maskscene::kMasks];
    MaskRead& read = g_maskReads[&mask - maskscene::kMasks];
    ++read.draws, g_maskReadAny = true;
    // (Another thing's draw with the numbers of its glass or of the ride's depth pass: nothing of it noted, moved or left out. maskscene::SaysMask.)
    const bool says = maskscene::SaysMask(mask), there = says || (g_maskState.any && picture - g_maskState.seen <= 1u);
    bool placed = bones && mask.entry >= 0 && mask.entry < count && g_maskBuildCount > 0;
    const bool here = mask.entry < 0 || (g_maskBuildCount > 0 && maskscene::ComesOff(g_maskBuilds[0].place));  // (where the player's own comes off; the one that goes on: anywhere)
    read.unbound += !placed;
    if (placed) {
        const camera::BodyTurn& t = g_maskBuilds[0];
        const float* bone = bones + 12 * mask.entry;
        const double world[3] = {t.place[0], t.place[1], t.place[2]};
        const double* eye = world;
        const float out = maskscene::Away(bone, maskscene::kMiddle, world);
        float away = out, some = out;  // (some: the nearer of the two spaces' readings, taken or not)
        if (g_maskEyeKnown && picture - g_maskEyeAt <= 1u) {
            const float arms = maskscene::Away(bone, maskscene::kMiddle, g_maskEye);
            read.arms = std::fmin(read.arms, arms), some = std::fmin(out, arms);
            // (The depth pass's isn't what a scene begins by: in the corridor before the lift 25 and 35 of its draws read 0.17 to 1.5 m there, every mask about 3 m off and more.)
            if (!(away < maskscene::kReach) && (&mask != &maskscene::kMasks[2] || g_maskState.atFace))
                eye = g_maskEye, away = arms;
        }
        read.world = std::fmin(read.world, out);
        ++(away < maskscene::kReach ? read.his : out < maskscene::kOthers ? read.others : read.elsewhere);
        placed = here && maskscene::His(g_maskState, away);
        // Somebody else's, or nobody's here. (Farther than kWorldMost in both, or no number: not its place at all. The palm's word then, as with no bone known.)
        if (!placed && (!here || some < maskscene::kWorldMost)) {
            if (there && out < maskscene::kOthers && !g_maskOthersSaid) {
                g_maskOthersSaid = true;
                Log("Mask: another's gas mask, %.1f m from the eye by its bone (%s, %u from %u): left as the game draws it (maskscene 1)", out, mask.what,
                    mask.count, mask.start);
            }
            return 8;
        }
        if (!there)
            return 8;
        if (says)
            maskscene::Seen(g_maskState, picture);
        const float before = g_maskState.nearest;
        const bool own = maskscene::Own(g_maskState, away, picture);
        tally.placed += own;
        if (own && away <= before) {
            g_maskSpotKnown = true;
            for (int r = 0; r < 3; ++r) {
                g_maskSpot[r] = 0.0f;
                for (int i = 0; i < 3; ++i)
                    g_maskSpot[r] += (r == 2 ? -1.0f : 1.0f) * t.before[3 * r + i] *
                                     static_cast<float>(static_cast<double>(bone[4 * i]) * maskscene::kMiddle[0] + static_cast<double>(bone[4 * i + 1]) * maskscene::kMiddle[1] +
                                                        static_cast<double>(bone[4 * i + 2]) * maskscene::kMiddle[2] + bone[4 * i + 3] - eye[i]);
            }
        }
        if (own && maskscene::LeaveOut(g_maskState, picture)) {
            ++tally.out;
            return 4;
        }
    } else if (!there || !here) {
        return 8;
    } else if (says) {
        maskscene::Seen(g_maskState, picture);
    }
    if (g_maskState.weight == 0.0f)  // (never from one to the other while it's brought)
        g_maskState.rigid = mask.entry < 0;
    if (!(g_maskState.weight > 0.0f))
        return 0;
    float off[3];
    MaskOff(off);
    int changed = 0;
    for (int b = 0; view && !changed && b < g_maskBuildCount; ++b) {
        const camera::BodyTurn& t = g_maskBuilds[b];
        if (maskscene::MoveView(view, t.turn, t.before, t.after, t.move, t.place, g_maskState.weight, off))
            changed = 1;
    }
    viewturn::BodyView v;
    if (whole && viewturn::ReadViewProjection(whole, v)) {
        double same[3] = {};
        if (beside)
            maskscene::EyeOf(beside, same);
        if (beside && std::fabs(same[0] - v.eye[0]) < 0.01 && std::fabs(same[1] - v.eye[1]) < 0.01 && std::fabs(same[2] - v.eye[2]) < 0.01)
            std::copy(same, same + 3, v.eye);
        for (int b = 0; b < g_maskBuildCount; ++b) {
            const camera::BodyTurn& t = g_maskBuilds[b];
            if (maskscene::MoveWhole(whole, v.rows, v.eye, t.turn, t.before, t.after, t.move, t.place, g_maskState.weight, off)) {
                changed |= 2;
                break;
            }
        }
    }
    ++(changed & 1 ? tally.main : changed ? tally.whole : view || whole ? tally.other : tally.none);
    return changed;
}

// ---- The unposed ----
inline bool UnposedOn() { return g_unposed.load(std::memory_order_relaxed) != 0; }
inline thread_local unposed::Look t_look;  // this thread's last bones' upload
inline thread_local int t_lookDraws = 0;   // ... and the draws asked about since
constexpr int kLookDraws = 3;              // a draw later than this isn't those bones' (skin.cpp's kSkinnedWithin)
inline std::mutex g_unposedMutex;
inline unposed::State g_unposedState;
inline unposed::Book g_answers;            // (g_unposedMutex) one answer a picture for each draw
// The draws left out in this picture or the last two, by their numbers, and the picture + 1 each was last left out in: read with no lock. Such a one is asked about however late after the bones' upload it comes: the two eyes' draws
// aren't always sent in the same order, and the fourth after an upload isn't asked otherwise (2026-12-22, 18:33: left out of the left eye, drawn in the right).
struct LeftDraw {
    std::atomic<uint32_t> count{0}, start{0}, at{0};
};
inline LeftDraw g_leftDraws[64];
inline void NoteLeftDraw(uint32_t count, uint32_t start, uint32_t picture) {
    LeftDraw& d = g_leftDraws[unposed::SlotOf(count, start) & 63];
    d.count.store(count, std::memory_order_relaxed), d.start.store(start, std::memory_order_relaxed), d.at.store(picture + 1, std::memory_order_relaxed);
}
inline bool LeftLately(uint32_t count, uint32_t start, uint32_t picture) {
    const LeftDraw& d = g_leftDraws[unposed::SlotOf(count, start) & 63];
    const uint32_t at = d.at.load(std::memory_order_relaxed);
    return at && picture + 1 - at <= 2u && d.count.load(std::memory_order_relaxed) == count && d.start.load(std::memory_order_relaxed) == start;
}
// A bones' upload (4096 bytes, the mod's own copy), every one of them: with everyone posed, two matrices compared.
inline std::atomic<float> g_eyeX{0.0f}, g_eyeY{0.0f}, g_eyeZ{0.0f};  // the player's eye in the world as the last picture ended
inline std::atomic<bool> g_eyeKnown{false};
inline unposed::Neighbours g_near;      // (g_unposedMutex, with the next)
inline uint32_t g_outFrom = 0, g_outLast = 0, g_sceneFrom = 0, g_sceneLast = 0;  // pictures: a scene on its way (the arms' space out of play's place), its camera's
inline bool g_outEver = false;
inline uint32_t g_newLeft = 0, g_newFrom = 0, g_newLast = 0;  // newcomers' draws left out, the first picture of them and the last
inline float g_waitAt[3] = {};    // one who waits not posed near you, and the picture he was last drawn or left out in
inline uint32_t g_waitPicture = 0;
inline bool g_waitEver = false;
inline float g_spotAt[3] = {};    // a known man left out where a scene is known to put someone (unposed::kSpots), and the picture
inline uint32_t g_spotPicture = 0;
inline bool g_spotEver = false;
inline int g_newSaid = 0;         // ... and those named in the log
inline bool g_spotSpent = false;  // the scene at one of kSpots has come (its camera, the player there): whoever is there after it is play's, till one waits not posed again or the player is far off (a load)
struct StillDrawn {               // a man dressed like the lift's attacker, near the player at one of kSpots or as a scene comes, and drawn all the same: said with those left out
    uint32_t draws = 0, from = 0, count = 0, start = 0;
    float away = 0.0f;
};
inline StillDrawn g_stillDrawn;
inline std::atomic<bool> g_youAtSpot{false};      // the player at one of kSpots as the last picture ended, its scene not come yet
inline std::atomic<uint32_t> g_spotInstanced{0};  // ... such a man's draws the game sent by DrawIndexedInstanced there (LeftOutInstanced): most of them at the lift (1782 in the film of 2026-12-22 10:31)
inline void NoteOut(uint32_t picture) {
    if (!g_outEver || picture - g_outLast > 2u)
        g_outFrom = picture;
    g_outEver = true, g_outLast = picture;
}
// "unposed 1 1": how many draws were asked about, and how long that took.
inline std::atomic<uint32_t> g_askDraws{0};
inline std::atomic<uint64_t> g_askNs{0};
struct AskTime {
    const bool on = g_unposedCost.load(std::memory_order_relaxed);
    const double from = on ? Seconds() : 0.0;
    ~AskTime() {
        if (on)
            g_askDraws.fetch_add(1, std::memory_order_relaxed), g_askNs.fetch_add(static_cast<uint64_t>((Seconds() - from) * 1e9), std::memory_order_relaxed);
    }
};
constexpr uint32_t kCostPictures = 720;
inline uint32_t g_costFrom = 0;
// A picture ended, before the next one's draws (Present's thread): the eye in the arms' space and in the world (null: not known), the picture to come.
inline void NotePicture(uint32_t next, bool scripted, const float* armsEye, const float* eye) {
    if (!UnposedOn())
        return;
    // (Near the world's own middle the arms' space can't be told from it.)
    const bool known = eye && (std::fabs(eye[0]) > 12.0f || std::fabs(eye[1]) > 12.0f || std::fabs(eye[2]) > 12.0f);
    if (known)
        g_eyeX.store(eye[0], std::memory_order_relaxed), g_eyeY.store(eye[1], std::memory_order_relaxed), g_eyeZ.store(eye[2], std::memory_order_relaxed);
    g_eyeKnown.store(known, std::memory_order_relaxed);
    std::lock_guard lock(g_unposedMutex);
    if (armsEye && scenestart::WhereIs(armsEye) == scenestart::Where::kOut)
        NoteOut(next);
    if (scripted && known && unposed::YouAtSpot(eye))
        g_spotSpent = true;
    else if (!scripted && known && !unposed::YouAtSpot(eye, unposed::kSpotLeft))
        g_spotSpent = false;
    g_youAtSpot.store(!scripted && known && !g_spotSpent && unposed::YouAtSpot(eye), std::memory_order_relaxed);
    const StillDrawn still = next - g_stillDrawn.from <= 72u ? g_stillDrawn : StillDrawn{};
    if ((g_newLeft && (scripted || next - g_newLast > unposed::kComing)) || (scripted && still.draws)) {
        char sign[80] = "no scene on its way seen", yet[160] = "", instanced[80] = "";
        if (g_outEver && next - g_outFrom <= 4 * unposed::kComing)
            std::snprintf(sign, sizeof(sign), "the first %+d pictures from the arms' space's going", static_cast<int>(g_newFrom - g_outFrom));
        if (still.draws)
            std::snprintf(yet, sizeof(yet), "; %u draws of a man like the lift's attacker NOT left out, the first %u pictures before, %.1f m from you (%u indices from %u)", still.draws,
                          next - still.from, still.away, still.count, still.start);
        if (const uint32_t n = g_spotInstanced.exchange(0, std::memory_order_relaxed))
            std::snprintf(instanced, sizeof(instanced), "; %u draws of such a man sent by DrawIndexedInstanced", n);
        Log("Unposed: %u draws of whoever was put near you left out in the %u pictures before %s (%s)%s%s", g_newLeft, g_newLeft ? next - g_newFrom : 0u,
            scripted ? "the scene's camera" : "it was given up", sign, yet, instanced);
        g_newLeft = 0, g_newSaid = 0;
        g_stillDrawn = StillDrawn{};
    }
    if (g_unposedCost.load(std::memory_order_relaxed) && next - g_costFrom >= kCostPictures) {
        const uint32_t asked = g_askDraws.exchange(0, std::memory_order_relaxed);
        const uint64_t ns = g_askNs.exchange(0, std::memory_order_relaxed);
        if (next - g_costFrom < 2 * kCostPictures)
            Log("Unposed: %.1f draws a picture asked about, %.4f ms a picture, over %u pictures (weapon.txt unposed's second number)", static_cast<double>(asked) / (next - g_costFrom),
                static_cast<double>(ns) * 1e-6 / (next - g_costFrom), next - g_costFrom);
        g_costFrom = next;
    }
}
// (Within kNote: noted; left out only within kReach.)
inline bool BesideYou(const float* bone, float* at) {
    if (!g_eyeKnown.load(std::memory_order_relaxed))
        return false;
    const float eye[3] = {g_eyeX.load(std::memory_order_relaxed), g_eyeY.load(std::memory_order_relaxed), g_eyeZ.load(std::memory_order_relaxed)};
    unposed::PlaceOf(bone, at);
    return unposed::Beside(at, eye, unposed::kNote);
}
inline void NoteBones(const uint8_t* bytes) {
    if (UnposedOn())
        t_look = unposed::LookAt(reinterpret_cast<const float*>(bytes)), t_lookDraws = 0;
}
// Whether this draw, with this thread's last bones, could be one to leave out: before anything that costs is asked. Only what's beside you, and only the first few after those bones' upload.
inline bool MayBeUnposed(uint32_t count, uint32_t start, uint32_t picture) {
    if (!UnposedOn() || t_look.alike < 1)
        return false;
    // (At one of kSpots a known man's draw is asked about however late after the upload: with those bones bound for it, it's his.)
    if (t_lookDraws >= kLookDraws && !LeftLately(count, start, picture) && !(g_youAtSpot.load(std::memory_order_relaxed) && unposed::KnownOf(count, start)))
        return false;
    ++t_lookDraws;
    float at[3];
    return BesideYou(t_look.at, at);
}
// The scene's camera comes in the middle of a picture: the shadows and the world's first passes have gone out by then. That whole picture is as its first draw found it; else a man has some of his parts in it
// without the others (the lift's attacker, 2026-12-23 16:59:01.5: his head in its mask with no body under it, for one picture of the film).
struct SceneAsk {
    uint32_t at = 0;  // the picture + 1
    bool scripted = false;
};
inline SceneAsk g_sceneAsk;  // (g_unposedMutex)
inline bool SceneIn(uint32_t picture, bool scripted) {
    if (g_sceneAsk.at != picture + 1)
        g_sceneAsk = SceneAsk{picture + 1, scripted};
    return g_sceneAsk.scripted;
}
// Such a man's draw sent by DrawIndexedInstanced (effects.cpp), the player at one of kSpots: whose bones those are isn't known, so by the scene's sign alone, from the arms' space's going
// till its camera.
inline bool LeftOutInstanced(uint32_t count, uint32_t start, uint32_t picture, bool scripted) {
    if (!UnposedOn() || !g_youAtSpot.load(std::memory_order_relaxed) || !unposed::KnownOf(count, start))
        return false;
    std::lock_guard lock(g_unposedMutex);
    if (SceneIn(picture, scripted))
        return false;
    g_spotInstanced.fetch_add(1, std::memory_order_relaxed);
    return g_outEver && picture - g_outLast <= 2u && picture - g_outFrom < unposed::kComing;
}
// A draw with those bones: left out. scripted: a scripted camera's picture. armsEye: the eye in the arms' space (scenestart.h: out of play's place, a scene is
// on its way). eye: in the world (null: not known). (g_unposedMutex held: LeftOut, below.)
inline bool LeftOutNow(uint32_t count, uint32_t start, uint32_t picture, bool scripted, const float* armsEye, const float* eye) {
    const bool lift = eye && unposed::YouAtSpot(eye, unposed::kSpotLeft);  // (the player near one of kSpots: a known man not posed is its attacker)
    // A scene on its way (at most a second of it) or its camera's first pictures.
    const bool out = armsEye && scenestart::WhereIs(armsEye) == scenestart::Where::kOut;
    if (out)
        NoteOut(picture);
    if (scripted) {
        if (picture - g_sceneLast > 72u)
            g_sceneFrom = picture;
        g_sceneLast = picture;
    }
    if (lift && !scripted && g_spotSpent && unposed::NotPosed(t_look, count, start))
        g_spotSpent = false;
    bool newcomer = false, along = false, watched = false;
    float place[3] = {}, at[3];
    const bool beside = BesideYou(t_look.at, at);
    if (beside) {
        unposed::Coming c;
        const float you[3] = {g_eyeX.load(std::memory_order_relaxed), g_eyeY.load(std::memory_order_relaxed), g_eyeZ.load(std::memory_order_relaxed)};
        const bool reach = unposed::Beside(at, you), known = unposed::KnownOf(count, start) != nullptr;
        // The player at one of kSpots and its scene not come yet: a man dressed as he is whom it puts there, wherever he comes into being, and what's his with him.
        const bool there = !scripted && !g_spotSpent && unposed::YouAtSpot(you);
        const bool with = known || (g_spotEver && picture - g_spotPicture <= 2u && unposed::Within(at, g_spotAt, unposed::kWith));
        c.open = out && !scripted && (reach || (there && known)), c.from = g_outFrom, c.all = there;
        const bool coming = c.open && picture - c.from < unposed::kComing;
        const bool spot = (there && with) || (!scripted && !g_spotSpent && reach && unposed::AtSpot(at));
        watched = known && reach && (there || coming);
        std::memcpy(place, at, sizeof(place));
        bool first = false;
        // One who waits not posed: never "there before", nor what's within kWith of him (his rifle), till a scene comes; at one of kSpots none of it is drawn.
        if (lift && unposed::NotPosed(t_look, count, start)) {
            for (int i = 0; i < 3; ++i)
                g_waitAt[i] = at[i];
            g_waitPicture = picture, g_waitEver = true;
            newcomer = coming, along = spot;
        } else {
            const bool his = g_waitEver && picture - g_waitPicture <= 2u && unposed::Within(at, g_waitAt, unposed::kWith);
            if (his && !coming)
                along = spot;
            else
                newcomer = unposed::Newcomer(g_near, at, picture, c, first, !spot ? 0u : with ? unposed::kComing : unposed::kGlimpse, known);
            if (newcomer && spot && known) {
                for (int i = 0; i < 3; ++i)
                    g_spotAt[i] = at[i];
                g_spotPicture = picture, g_spotEver = true;
            }
        }
        if (newcomer) {
            if (!g_newLeft++)
                g_newFrom = picture;
            g_newLast = picture;
        }
        if (first && g_newSaid++ < 6) {
            const unposed::Known* k = unposed::KnownOf(count, start);
            char when[80] = "where a scene is known to put someone, no sign of it yet";
            if (coming)
                std::snprintf(when, sizeof(when), "%u pictures after the arms' space went", picture - g_outFrom);
            Log("Unposed: %s put %.1f m from you as a scene comes (%u indices from %u, his first %d bones one and the same), %s: left out till the scene's camera, "
                "%u pictures at most (unposed %d)",
                k ? k->what : "someone, or a thing of his,", eye ? std::sqrt((at[0] - eye[0]) * (at[0] - eye[0]) + (at[2] - eye[2]) * (at[2] - eye[2])) : -1.0f, count, start, t_look.alike,
                when, unposed::kComing, g_unposed.load(std::memory_order_relaxed));
        }
    }
    unposed::Draw d;
    d.count = count, d.start = start;
    d.picture = picture;
    d.coming = (out && picture - g_outFrom <= 72u) || (scripted && picture - g_sceneFrom <= 8u);
    d.eye = eye;
    d.level = g_unposed.load(std::memory_order_relaxed);
    d.his = lift && beside;
    const unposed::Out o = unposed::Judge(g_unposedState, t_look, d);
    if (o.began) {
        const unposed::Man& m = *o.began;
        const float side = eye ? std::sqrt((m.at[3] - eye[0]) * (m.at[3] - eye[0]) + (m.at[11] - eye[2]) * (m.at[11] - eye[2])) : -1.0f;
        Log("Unposed: %s not posed yet, %.1f m from you (%u indices from %u, his first %d bones one and the same): left out till he is, for %u pictures at most unless two parts of him are so (unposed %d%s)",
            m.known ? m.known->what : "someone", side, m.count, m.start, m.alike, m.most, d.level, scripted ? "; a scripted camera's picture" : d.coming ? "; a scene on its way" : "");
    }
    if (o.given)
        Log("Unposed: still at rest after %u pictures: drawn again (%u indices from %u: a thing that isn't a soldier, as a rule)", o.given->most, o.given->count, o.given->start);
    const bool left = o.hide || newcomer || along;
    if (watched && !left) {
        if (!g_stillDrawn.draws || picture - g_stillDrawn.from > 72u) {
            g_stillDrawn = StillDrawn{};
            g_stillDrawn.from = picture, g_stillDrawn.count = count, g_stillDrawn.start = start;
            if (eye)
                g_stillDrawn.away = std::sqrt((place[0] - eye[0]) * (place[0] - eye[0]) + (place[2] - eye[2]) * (place[2] - eye[2]));
        }
        ++g_stillDrawn.draws;
    }
    return left;
}
// The same, once a picture for each draw: both eyes and every pass have its first answer.
inline bool LeftOut(uint32_t count, uint32_t start, uint32_t picture, bool scripted, const float* armsEye, const float* eye) {
    std::lock_guard lock(g_unposedMutex);
    bool known = false;
    unposed::Answer& a = unposed::AnswerOf(g_answers, picture, count, start, t_look, known);
    const bool scene = SceneIn(picture, scripted);
    if (!known)
        a.left = LeftOutNow(count, start, picture, scene, armsEye, eye);
    if (a.left)
        NoteLeftDraw(count, start, picture);
    return a.left;
}

// ---- The menu ----
inline bool MenuInScene(pausemenu::In& in, bool awaitedNow, bool fightNow) {
    return scenemenu::Allow(in, g_menu.load(std::memory_order_relaxed), awaitedNow, fightNow);
}

}  // namespace scenefixes
