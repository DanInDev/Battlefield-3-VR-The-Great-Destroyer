#pragma once
// Lying down, the game's own limit on how fast and how far a soldier turns told from a scripted turn; the player's own stick never one; the walk by the
// game's own facing meanwhile (weapon.txt "pronelimit 0/1", 1 the default and with no line; 0: all as before).
//
// The owner in Night Shift, 2026-12-22 22:35:26: "my analog just went a little wonky there. It was not moving where I wanted it to move after proning."
// The game turns a lying soldier's view freely for some 30 to 40 degrees and his body after it at about 120 degrees a second; the stick turns 248 (3.45
// degrees a picture). Turned further, each tick of the game's puts the look yaw back to where his body lets it be: 15 to 35 degrees behind the yaw written,
// 2 degrees more each picture. aimrules.h's JudgeJump took four such pictures for a scripted moment (22:35:26.277, 34.8 degrees): no look written, no hands,
// no aim, no sprint, the view gone over to the game's camera. And with no look written the stick turns by the game's mouse, so each turn of his own made
// the moment's 1.5 s of quiet begin anew: 8.8 s, long after he had got up. All three such moments of his two logs of that day (17:51:37, 22:32:54, 22:35:26)
// were lying ones, and "it never had the look meanwhile, by the weapon's own word" in all three; all 19 others stood or crouched, the game's scenes.
//
// 1. Limit. Lying (the game's pose, kGetUp after it too) and the game not having the look by the weapon's own word (aimback.h's +0x390), a yaw put back is
//    the body's limit: no jump for JudgeJump, the look written on, the picture on the look written, hands and aim his. With that word not read (a search's
//    look) only a yaw put back the way he came from. The body comes after the look by itself, the game asked for it at every tick.
// 2. The stick's turn waits for the body as it falls behind (Allow): full speed to kFree behind, none past kMost, so the look never runs half a turn ahead of
//    him, where the game would take the short way round the other side. Where his body doesn't turn at all (something beside him), what the stick turned
//    past it is given back within a third of a second, or the gun and the picture would point up to 40 degrees off where the rounds go for as long as he
//    lies there. The hand's own turn is never touched: the world doesn't move for it.
// 3. The walk goes by where the game faces (Faces: what its last tick left, and the body's step on to the next), not by the yaw written (walkturn.h).
// 4. In a scripted moment a move of the look that the player's own stick makes (through the game's mouse there) isn't the game's: OwnTurn.
//
// Header only, no call of the game's: aim.cpp runs it, input.cpp notes the pose and the stick, xr_runtime.cpp measures the walk (Walked);
// tools/pronelimittest.cpp plays the owner's log through it.

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace pronelimit {

inline constexpr bool kOnByDefault = true;
constexpr float kTwoPi = 6.28318530717958647692f, kDeg = kTwoPi / 360.0f;
constexpr float kLeast = 0.5f * kDeg;      // put back by less is nothing
constexpr float kSaid = 10.0f * kDeg;      // ... by this much (JudgeJump's own number) it's said
constexpr uint64_t kTickMost = 70;         // ms: the game puts a yaw back at each of its ticks (33 ms), or it has caught up
constexpr uint64_t kGetUp = 600;           // ms after the pose is no more lying the limit may still be the lying body's
constexpr uint64_t kHeldBefore = 500;      // ms since the game last had the look: a scene's end, not the limit
constexpr uint64_t kLost = 200;            // ms without a frame of it: begun anew
constexpr uint64_t kStuck = 1500;          // ms behind and not coming nearer: said once
constexpr float kFree = 10.0f * kDeg, kMost = 40.0f * kDeg;  // the stick's turn: whole to this far ahead of the body, none past that
constexpr int kStill = 2;                  // ticks on end his body doesn't turn at all (in the log it turns from the first): held by something beside him
constexpr float kKeep = 2.0f * kDeg;       // ... what's left of the stick's turn while the stick is held that way: asks him on, should there be room again
constexpr float kBack = 80.0f;             // ... ms: the rest given back by this much of what's left (90% in 0.18 s)
constexpr float kSame = 1.0f * kDeg;       // ... and facing within this of where he was held the last time, he's held there again at once
constexpr uint64_t kStickNew = 100;        // ms: the stick's turn before a limit begins is its own for this long (up to three ticks) ...
constexpr float kStickFade = 150.0f;       // ... then fading by this
constexpr float kSnapMost = 100.0f * kDeg;  // a snap's turn: whole to this far ahead, or not at all
constexpr float kStepMost = 12.0f * kDeg;  // the body's step from one tick to the next, at most
constexpr float kStepFirst = 4.0f * kDeg;  // ... taken for it at a limit's first tick (the 118 to 127 degrees a second of the owner's log, a tick's worth)
constexpr uint64_t kStickTail = 250;       // ms the game's mouse still turns after the stick is let go of
constexpr float kOwnMost = 20.0f * kDeg;   // a frame's move the stick could make at the most (12.1 seen)
constexpr uint64_t kLetGo = 100;           // ms after the game last held the look by the weapon's own word (three ticks): every move till then is the game's

inline float Gap(float to, float from) {
    return std::remainder(to - from, kTwoPi);
}

// ---- weapon.txt "pronelimit 0/1": the reader's one call at each read, before its lines are split (null: no file); its line taken out. The word before. ----
inline std::atomic<int> g_word{kOnByDefault ? 1 : 0};
inline bool On() {
    return g_word.load(std::memory_order_relaxed) != 0;
}
inline int ReadWord(char* text) {
    constexpr size_t kLetters = 10;  // pronelimit
    const auto word = [](char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'; };
    int value = kOnByDefault ? 1 : 0;
    for (char* at = text; at && (at = std::strstr(at, "pronelimit")) != nullptr;) {
        if ((at != text && word(at[-1])) || word(at[kLetters])) {
            at += kLetters;
            continue;
        }
        const char* p = at + kLetters;
        while (*p == ' ' || *p == '\t')
            ++p;
        if ((*p == '0' || *p == '1') && !word(p[1]))
            value = *p - '0';
        else if (*p == '\r' || *p == '\n' || !*p)
            value = 1;
        while (at != text && at[-1] != '\n')
            --at;
        for (; *at && *at != '\n'; ++at)
            *at = ' ';
    }
    return g_word.exchange(value);
}

// ---- What input.cpp notes each frame ----
inline std::atomic<bool> g_prone{false};               // the game's pose: lying, or going to or from it
inline std::atomic<float> g_stickX{0.0f}, g_stickY{0.0f};  // the left stick as the player holds it (right, forward), unturned
inline std::atomic<int> g_mouseTurn{0};                // the way the right stick last turned the game by its mouse (1 right, -1 left) ...
inline std::atomic<uint64_t> g_mouseTurnAt{0};         // ... and when (0: never)
inline void NoteMouseTurn(float x, uint64_t now) {     // x: the stick past its dead zone, 0 in it or taken directly
    if (x == 0.0f)
        return;
    g_mouseTurn.store(x > 0.0f ? 1 : -1, std::memory_order_relaxed);
    g_mouseTurnAt.store(now ? now : 1, std::memory_order_relaxed);
}

// Whether every move of the look in a scripted moment is the game's: it holds it by the weapon's own word (aimback.h's Follow: taken, forced, forcedAt) or did up to
// kLetGo ago, or a fist fight runs (turns with moments between them). Once it has let go the stick is the player's again, or a scene's end waited for as
// long as he looked round.
inline bool GameTurns(bool taken, bool forced, uint64_t forcedAt, bool fight, uint64_t now) {
    return fight || (taken && (forced || (forcedAt && now - forcedAt < kLetGo)));
}

// A frame's move of the look yaw in a scripted moment (moved, growing turning right): the player's own stick's, by the game's mouse? gameHas: GameTurns.
inline bool OwnTurn(float moved, bool gameHas, int way, uint64_t at, uint64_t now) {
    return On() && !gameHas && way && at && now >= at && now - at <= kStickTail && std::isfinite(moved) && moved * static_cast<float>(way) > 0.0f &&
           std::fabs(moved) <= kOwnMost;
}

// ---- The limit ----
struct Frame {
    uint64_t now = 0;
    float read = 0.0f;     // the look yaw as found before this frame's write (the game's sense, growing turning right)
    float written = 0.0f;  // ... as last written
    bool lying = false;
    int held = -1;         // the game has the look by the weapon's own word: 1 yes, 0 no, -1 not read
    bool barred = false;   // a hand-over of the aim, a new soldier's first moments: not judged here
};
enum class Say : uint8_t { kNothing, kBehind, kStuck, kCaughtUp, kGivenUp };

struct Limit {
    bool on = false;
    float gap = 0.0f;     // how far the look written was ahead of the body at the game's last tick (radians, right positive)
    float smooth = 0.0f;  // ... without the ticks' steps, for the stick
    float faces = 0.0f;   // where the game faced then
    float step = 0.0f;    // ... and how far it turned from the tick before
    float most = 0.0f;
    uint64_t began = 0, tickAt = 0, frameAt = 0, lyingAt = 0, heldAt = 0, nearerAt = 0, stickAt = 0;
    int still = 0;        // the last ticks his body didn't turn in, on end (kept at a limit's end: held there again, it's known at once)
    float nearest = 0.0f;
    bool haveLast = false, said = false, stuckSaid = false;
    float last = 0.0f, came = 0.0f;  // the yaw written the frame before; the turns lately, fading
    float stick = 0.0f, ms = 14.0f;  // the stick's part of being ahead (the game's sense: all since the limit began, before it fading); this frame's time
    Say say = Say::kNothing;         // this frame's line (most, gap, began tell it)

    void End(Say why) {
        say = on && said ? why : Say::kNothing;
        on = said = stuckSaid = false;
        gap = smooth = step = 0.0f;
        if (why == Say::kNothing)
            stick = 0.0f;  // (the look begun anew)
    }
    bool Still() const {  // held by something beside him
        return still >= kStill;
    }
    // Each frame a look was written before, ahead of JudgeJump. True: the yaw put back is the lying body's limit, no jump.
    bool Step(const Frame& f) {
        say = Say::kNothing;
        if (!On() || !std::isfinite(f.read) || !std::isfinite(f.written)) {
            End(Say::kGivenUp);
            haveLast = false;
            return false;
        }
        if (frameAt && f.now - frameAt > kLost)
            *this = Limit{};
        const float dt = frameAt ? static_cast<float>(f.now - frameAt) : 14.0f;
        came = came * std::exp(-dt / 300.0f) + (haveLast ? Gap(f.written, last) : 0.0f);
        last = f.written, haveLast = true, frameAt = f.now, ms = dt;
        if (!on && f.now - stickAt > kStickNew)
            stick *= std::exp(-dt / kStickFade);
        if (f.lying)
            lyingAt = f.now;
        if (f.held == 1)
            heldAt = f.now;
        const bool lying = lyingAt && f.now - lyingAt <= kGetUp;
        const bool game = f.held == 1 || (heldAt && f.now - heldAt < kHeldBefore);
        const float ahead = Gap(f.written, f.read);
        const bool back = std::fabs(ahead) >= kLeast;
        if (!lying || game || f.barred || (back && f.held < 0 && !on && !(ahead * came > 0.0f && std::fabs(ahead) <= std::fabs(came) + kSaid))) {
            End(Say::kGivenUp);
            return false;
        }
        if (back) {
            const bool next = on && f.now - tickAt <= kTickMost;
            const bool again = !on && Still() && std::fabs(Gap(f.read, faces)) < kSame;
            step = next ? std::clamp(Gap(f.read, faces), -kStepMost, kStepMost) : again ? 0.0f : std::copysign(kStepFirst, ahead);
            faces = f.read, gap = ahead, tickAt = f.now;
            if (!on)
                on = true, began = nearerAt = f.now, most = 0.0f, nearest = 1e9f, still = again ? still : 0;
            most = std::max(most, std::fabs(gap));
            if (std::fabs(gap) < nearest - 0.5f * kDeg)
                nearest = std::fabs(gap), nearerAt = f.now;
            if (next && std::fabs(step) > 0.2f * kDeg)
                nearerAt = f.now, still = 0;  // (the body turning: on its way)
            else if (next)
                ++still;
            if (!said && std::fabs(gap) >= kSaid)
                said = true, say = Say::kBehind;
            else if (said && !stuckSaid && f.now - nearerAt >= kStuck)
                stuckSaid = true, say = Say::kStuck;
        } else if (on && f.now - tickAt > kTickMost) {
            End(Say::kCaughtUp);
            return false;
        }
        smooth += (gap - smooth) * std::min(1.0f, dt / 60.0f);
        return on;
    }
    // The stick's turn this frame (radians, the hand's sense; sign takes it to the game's yaw; snap: VR SETTINGS turns by snaps): all of it, or as much as the
    // body's being behind allows; where the body is held, none that way and what the stick turned past it given back.
    float Allow(float turn, float sign, bool snap = false) {
        float allowed = turn;
        const float ahead = on ? Gap(last, faces) : 0.0f;  // (the look written the frame before: a tick's gap goes stale as the look turns on)
        const bool past = ahead * gap > 0.0f, that = past && turn * sign > 0.0f == ahead > 0.0f && turn != 0.0f;  // (not past: turned back over where he faces, a tick ago)
        if (on)
            stick = std::clamp(stick, std::fmin(ahead, 0.0f), std::fmax(ahead, 0.0f));  // (no more of it the stick's than there is: the rest was his body's to follow)
        if (that && Still())
            allowed = 0.0f;
        else if (that && snap)
            allowed = std::fabs(ahead) + std::fabs(turn) <= kSnapMost ? turn : 0.0f;
        else if (that)
            allowed = turn * std::clamp((kMost - std::fabs(smooth)) / (kMost - kFree), 0.0f, 1.0f);
        if (past && Still() && stick * ahead > 0.0f && (that || turn == 0.0f)) {
            const float over = std::fmin(std::fabs(stick), std::fabs(ahead) - (that ? kKeep : 0.0f));
            if (over > 0.0f)
                allowed -= std::copysign(over * (1.0f - std::exp(-ms / kBack)), ahead) * sign;
        }
        stick += allowed * sign;
        if (turn != 0.0f)
            stickAt = frameAt;
        return allowed;
    }
    // Where the game faces as it takes this frame's stick, the look now written at written: what its last tick left and the body's step on, never past the look.
    float Faces(float written) const {
        const float left = Gap(written, faces);
        if (left * gap <= 0.0f)
            return written;  // (turned back past where he faces: he can follow that at once)
        return left * step <= 0.0f ? faces : faces + (std::fabs(step) < std::fabs(left) ? step : left);
    }
};

// ---- The walk measured, for the log: where he really went against where the head looks and the stick points, from a limit's or a scripted moment's begin to kAfter
// past its end ----
constexpr uint64_t kAfter = 4000;
constexpr float kPiece = 0.3f, kPieceMost = 1.5f, kWalkedLeast = 0.6f;  // metres: one piece of his way; more in a picture is a load's; less in all isn't said
struct Walked {
    bool open = false, from = false;
    uint64_t until = 0;
    float at[3] = {}, sinSum = 0.0f, cosSum = 0.0f;  // this piece's begin, its asked ways summed
    float metres = 0.0f, along = 0.0f, across = 0.0f, worst = 0.0f;
    float Off() const { return std::atan2(across, along); }
    // moment: a limit or a scripted moment on foot now; head: the way the head looks (the game's yaw); stick right, forward; eye: his eye in the world. True: said now.
    bool Step(bool moment, float head, float right, float forward, bool haveEye, const float* eye, uint64_t now) {
        if (moment) {
            if (!open)
                *this = Walked{}, open = true;
            until = now + kAfter;
        }
        if (!open)
            return false;
        if (now > until) {
            open = false;
            return metres >= kWalkedLeast;
        }
        if (!haveEye || right * right + forward * forward < 0.25f || !std::isfinite(head) || !std::isfinite(eye[0]) || !std::isfinite(eye[2])) {
            from = false;
            return false;
        }
        if (!from) {
            from = true, sinSum = cosSum = 0.0f;
            std::memcpy(at, eye, sizeof(at));
        }
        const float asked = head + std::atan2(right, forward);
        sinSum += std::sin(asked), cosSum += std::cos(asked);
        const float dx = eye[0] - at[0], dz = eye[2] - at[2], far2 = dx * dx + dz * dz;
        if (far2 < kPiece * kPiece)
            return false;
        from = false;
        if (far2 > kPieceMost * kPieceMost)
            return false;
        const float off = Gap(std::atan2(-dx, dz), std::atan2(sinSum, cosSum)), m = std::sqrt(far2);  // (the game's yaw 0 looks along +z, a quarter right along -x)
        metres += m, along += m * std::cos(off), across += m * std::sin(off);
        worst = std::fabs(off) > std::fabs(worst) ? off : worst;
        return false;
    }
};

}  // namespace pronelimit
