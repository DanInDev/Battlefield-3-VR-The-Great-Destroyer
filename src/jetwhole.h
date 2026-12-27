#pragma once
// The pilot's whole body in the player's own pictures in the jet's back seat (Going Hunting; the owner, 2026-12-23): her legs, hips, chest and harness where she sits, and the
// arms on the player's hands coming from her shoulders. Before, there were two sleeves and nothing else (seathands.h folds the body away). docs/research/jet-hands.md, chapter 10.
//
// Where she sits is her own clip's (jetwholepose.h), in the jet's frame; the room's axes are the jet's and jetgripsrun.h knows where the room stands in it, so the body goes the same way as
// a hand on a grab handle: fixed to the jet, whatever the head's turn, the jet's bank or the draws' origin.
//
// The head isn't hers, though. The mod's neck point (pouch.cpp's: 7.5 cm under the eyes and 8 behind, turning with the head) says how far his own is from where hers would be; her trunk leans from
// the hips so that her neck comes along, shorter where he sits lower than she does (seen from above that shortening lies along the look), and past a body's range it goes down into the seat.
// Then her outside (pilotbody.h's rings) is held against both eyes and she goes down till none of it is nearer than kClear: it is one plain function of where the head is, nothing kept
// from the frame before, so nothing can blink. The legs stay.
//
// The gloves and forearms aren't touched here. The upper arm keeps its elbow and is turned about that to point at her shoulder, never longer than it is; what is missing (the player's arm isn't
// hers) her shoulder gives, the collar's bone going along with the arm's end.
//
// Pure; tools/jetwholetest.cpp. The game's side: src/jethands.cpp.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "armik.h"
#include "jetwholelids.h"
#include "jetwholepose.h"
#include "pilotbody.h"
#include "seathands.h"
#include "weaponwords.h"

namespace jetwhole {

inline constexpr bool kDefault = true;  // weapon.txt "jetwhole" without its line

// This feature's line of weapon.txt's whole text: read (the last one stands) and blanked out. No text: the default.
inline bool TakeLine(char* text) {
    bool on = kDefault;
    for (char* line = text; line && *line;) {
        char* end = std::strchr(line, '\n');
        const size_t n = end ? static_cast<size_t>(end - line) : std::strlen(line);
        const char kept = line[n];
        line[n] = 0;
        if (const char* at = weaponwords::WordAt(line, "jetwhole")) {
            int v = 1;
            std::sscanf(at + 8, "%d", &v);
            on = v != 0;
            std::memset(line, ' ', n);
        }
        line[n] = kept;
        line = end ? end + 1 : nullptr;
    }
    return on;
}

constexpr int kSeats = static_cast<int>(sizeof(kSeated) / sizeof(kSeated[0]));
constexpr int kLeftCollar = 44, kRightCollar = 117;
inline int SeatOf(int bone) {
    for (int i = 0; i < kSeats; ++i)
        if (kSeated[i].bone == bone)
            return i;
    return -1;
}
// The trunk's bones lean; the legs' stay.
constexpr bool Trunk(int bone) { return (bone >= 6 && bone <= 9) || bone == 80 || bone == 81 || bone == kLeftCollar || bone == kRightCollar; }

constexpr float kNeckAt[3] = {0.0f, -0.075f, 0.08f};  // (pouch.cpp's kNeck: from the eyes, x right, y up, z back in the head)
constexpr float kDeg = 3.14159265f / 180.0f;
inline void Inverse(const float* m, float* out) {  // (turned and moved only; not in place)
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            out[4 * i + j] = m[4 * j + i];
        out[4 * i + 3] = -(m[i] * m[3] + m[4 + i] * m[7] + m[8 + i] * m[11]);
    }
}
// How far she leans: ahead, back (the seat's behind her), to a side; how short and how long her trunk gets (short rather than sunk: sunk 20 cm into her hips the straps round her thighs folded over
// themselves).
constexpr float kAhead = 45.0f * kDeg, kBack = 14.0f * kDeg, kSide = 26.0f * kDeg, kShortest = 0.50f, kLongest = 1.0f;
constexpr float kClear = 0.125f;   // metres from an eye to her outside at the least
constexpr float kMostSunk = 0.60f; // ... and how far down she goes for it
constexpr float kTooNear = 0.075f; // an eye nearer to her than this after all of that: her body not drawn

struct Pose {
    float trunk[12] = {};        // the trunk's move from her clip's place, in the jet
    float shoulder[2][3] = {};   // her upper arms' joints, in the jet
    float neck[3] = {};
    float ahead = 0.0f, side = 0.0f, longer = 1.0f, sunk = 0.0f;  // radians, radians, of her trunk's length, metres
    float clear = 0.0f;          // from the nearer eye to her outside, metres
    bool fits = false;
};

// Her outside against a point (both in the jet): the least distance. trunk: as Pose's.
inline float Clearance(const float* trunk, const float eyes[2][3]) {
    float least = 1e9f;
    const auto note = [&](const float* m, float x, float y, float z) {
        const float p[3] = {x, y, z};
        float q[3];
        seathands::At(m, p, q);
        for (int e = 0; e < 2; ++e) {
            const float d[3] = {q[0] - eyes[e][0], q[1] - eyes[e][1], q[2] - eyes[e][2]};
            least = std::min(least, d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        }
    };
    static const struct Circle {
        float c[pilotbody::kAround], s[pilotbody::kAround];
        Circle() {
            for (int a = 0; a < pilotbody::kAround; ++a) {
                const float t = 6.2831853f * static_cast<float>(a) / pilotbody::kAround, x = std::cos(t), z = std::sin(t);
                c[a] = std::copysign(std::pow(std::fabs(x), 0.75f), x), s[a] = std::copysign(std::pow(std::fabs(z), 0.75f), z);
            }
        }
    } kCircle;
    for (int k = 0; k < pilotbody::kRingCount; ++k) {
        const pilotbody::Ring& g = pilotbody::kRings[k];
        const int seat = SeatOf(g.bone);
        float m[12];
        if (Trunk(g.bone))
            seathands::Compose(trunk, kSeated[seat].at, m);
        else
            std::memcpy(m, kSeated[seat].at, sizeof(m));
        const float mid = 0.5f * (g.back + g.front), deep = 0.5f * (g.front - g.back);
        for (int a = 0; a < pilotbody::kAround; ++a)
            note(m, g.x + g.half * kCircle.c[a], g.y, mid + deep * kCircle.s[a]);
    }
    for (int side = 0; side < 2; ++side) {
        float m[12];
        seathands::Compose(trunk, kSeated[SeatOf(side == 0 ? kLeftCollar : kRightCollar)].at, m);
        for (const auto& p : pilotbody::kTops)
            note(m, side == 0 ? p[0] : -p[0], p[1], p[2]);
    }
    return std::sqrt(least);
}

// Her body for a head: the head's space (x right, y up, z back, from the middle between the eyes) into the jet's frame. share: how much of the head's own way she goes (1 all; less while a
// shot of the game's has just been over: from her own place there).
inline Pose Sit(const float* seatFromHead, float share = 1.0f) {
    using armik::detail::Cross;
    using armik::detail::Dot;
    using armik::detail::Normalize;
    Pose p;
    float neckNow[3], eyes[2][3];
    seathands::At(seatFromHead, kNeckAt, neckNow);
    for (int e = 0; e < 2; ++e) {
        const float at[3] = {e == 0 ? -pilotbody::kEyes : pilotbody::kEyes, 0.0f, 0.0f};
        seathands::At(seatFromHead, at, eyes[e]);
    }
    const float neckHers[3] = {kHerEye[0] - kNeckAt[0], kHerEye[1] + kNeckAt[1], kHerEye[2] - kNeckAt[2]};
    // The spine, from the hips to the neck, as it is and as it's wanted.
    float was[3], is[3];
    for (int i = 0; i < 3; ++i)
        was[i] = kHerNeck[i] - kHerHips[i], is[i] = was[i] + (neckNow[i] - neckHers[i]) * share;
    const float length = std::sqrt(Dot(was, was)), wasAhead = std::atan2(was[2], was[1]);
    const float up = std::max(is[1], 0.15f);
    p.ahead = std::clamp(std::atan2(is[2], std::sqrt(up * up + is[0] * is[0])) - wasAhead, -kBack, kAhead);
    p.side = std::clamp(std::atan2(is[0], up), -kSide, kSide);
    // Turned ahead about her left, then to the side about the nose.
    const float ca = std::cos(p.ahead), sa = std::sin(p.ahead), cs = std::cos(p.side), ss = std::sin(p.side);
    const float turn[9] = {cs, ss * ca, -ss * sa, -ss, cs * ca, -cs * sa, 0.0f, sa, ca};
    float along[3];
    for (int i = 0; i < 3; ++i)
        along[i] = (turn[3 * i] * was[0] + turn[3 * i + 1] * was[1] + turn[3 * i + 2] * was[2]) / length;
    const float reach = Dot(is, along) / length;
    p.longer = std::clamp(reach, kShortest, kLongest);
    p.sunk = std::max(p.longer - reach, 0.0f) * length * std::max(along[1], 0.0f);
    // (shorter along the spine as it was, about the hips, then turned)
    float axis[3] = {was[0] / length, was[1] / length, was[2] / length};
    float shape[9];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            shape[3 * i + j] = (i == j ? 1.0f : 0.0f) + (p.longer - 1.0f) * axis[i] * axis[j];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            p.trunk[4 * i + j] = turn[3 * i] * shape[j] + turn[3 * i + 1] * shape[3 + j] + turn[3 * i + 2] * shape[6 + j];
        p.trunk[4 * i + 3] = kHerHips[i] - (p.trunk[4 * i] * kHerHips[0] + p.trunk[4 * i + 1] * kHerHips[1] + p.trunk[4 * i + 2] * kHerHips[2]);
    }
    p.trunk[7] -= p.sunk;
    // Clear of the eyes: straight down till she is.
    p.clear = Clearance(p.trunk, eyes);
    for (int round = 0; round < 12 && p.clear < kClear && p.sunk < kMostSunk; ++round) {
        const float step = std::max(kClear - p.clear, 0.002f);
        p.sunk += step, p.trunk[7] -= step;
        p.clear = Clearance(p.trunk, eyes);
    }
    p.fits = std::isfinite(p.clear) && p.clear >= kTooNear;
    seathands::At(p.trunk, kHerNeck, p.neck);
    for (int s = 0; s < 2; ++s)
        seathands::At(p.trunk, kHerShoulder[s], p.shoulder[s]);
    return p;
}

// Her body in the head's space, as the hands are (seathands::Hands): each seated bone's, her shoulders.
struct Body {
    bool have = false;
    float bone[kSeats][12] = {};
    float shoulder[2][3] = {};
};
inline void Place(const Pose& p, const float* headFromSeat, Body& b) {
    b.have = p.fits;
    float trunk[12];
    seathands::Compose(headFromSeat, p.trunk, trunk);
    for (int i = 0; i < kSeats; ++i)
        seathands::Compose(Trunk(kSeated[i].bone) ? trunk : headFromSeat, kSeated[i].at, b.bone[i]);
    for (int s = 0; s < 2; ++s)
        seathands::At(headFromSeat, p.shoulder[s], b.shoulder[s]);
    b.have = b.have && seathands::Finite(&b.bone[0][0], kSeats * 12) && seathands::Finite(&b.shoulder[0][0], 6);
}

// One arm of the player's to her shoulder: the upper arm turned about its elbow to point at it and never longer than it is. The elbow is where the player's own arm was solved to have it, from a
// body that turns with his head (pouch.cpp), and hers doesn't: looking 90 degrees aside it can be 4 cm from her joint. Her shoulder gives kGive at the most, and where the elbow is nearer than an arm's
// length the arm is as much shorter (seen along itself from above; a whole one stood out behind the vest as a stump). Only an elbow farther than an arm from her takes the arm's end away from her,
// the collar with it. gives: how far that end is from her joint; longer: of the arm's length.
constexpr float kGive = 0.06f, kArmLeast = 0.10f;
struct Arm {
    bool have = false;
    float upper[12] = {}, collar[12] = {};
    float gives = 0.0f, longer = 1.0f;
};
inline Arm ToShoulder(const seathands::Hands& h, const Body& b, int side) {
    using armik::detail::Cross;
    using armik::detail::Dot;
    using armik::detail::Normalize;
    Arm a;
    if (!b.have || !h.seen[side] || !h.arm[side])
        return a;
    const float sx = side == 0 ? 1.0f : -1.0f;
    const float elbowBind[3] = {armik::kElbow[0] * sx, armik::kElbow[1], armik::kElbow[2]}, shoulderBind[3] = {armik::kShoulder[0] * sx, armik::kShoulder[1], armik::kShoulder[2]};
    std::memcpy(a.upper, h.forearm[side][3], sizeof(a.upper));
    float elbow[3], end[3], from[3], to[3], axis[3], off[3];
    seathands::At(a.upper, elbowBind, elbow);
    seathands::At(a.upper, shoulderBind, end);
    // (what her shoulder gives first: turned less far, the sleeve isn't pinched at a sharply bent elbow)
    for (int i = 0; i < 3; ++i)
        off[i] = end[i] - b.shoulder[side][i];
    const float give = std::min(kGive / std::max(std::sqrt(Dot(off, off)), 1e-3f), 0.5f);
    for (int i = 0; i < 3; ++i)
        from[i] = end[i] - elbow[i], to[i] = b.shoulder[side][i] + off[i] * give - elbow[i];
    const float apart = Normalize(to);
    if (!(Normalize(from) > 1e-3f))
        return a;
    if (!(apart > 1e-3f))
        std::memcpy(to, from, sizeof(to));
    a.longer = std::clamp(apart / armik::kUpper, kArmLeast, 1.0f);
    Cross(from, to, axis);
    const float s = Normalize(axis);
    if (s > 1e-6f)
        armik::detail::TurnPlacement(a.upper, axis, std::atan2(s, Dot(from, to)), elbow);
    if (a.longer < 1.0f) {  // (along itself alone, about the elbow)
        for (int j = 0; j < 4; ++j) {
            const float along = to[0] * (a.upper[j] - (j == 3 ? elbow[0] : 0.0f)) + to[1] * (a.upper[4 + j] - (j == 3 ? elbow[1] : 0.0f)) + to[2] * (a.upper[8 + j] - (j == 3 ? elbow[2] : 0.0f));
            for (int i = 0; i < 3; ++i)
                a.upper[4 * i + j] += to[i] * along * (a.longer - 1.0f);
        }
    }
    seathands::At(a.upper, shoulderBind, end);
    std::memcpy(a.collar, b.bone[SeatOf(side == 0 ? kLeftCollar : kRightCollar)], sizeof(a.collar));
    for (int i = 0; i < 3; ++i)
        off[i] = end[i] - b.shoulder[side][i], a.collar[4 * i + 3] += off[i];
    a.gives = std::sqrt(Dot(off, off));
    a.have = seathands::Finite(a.upper, 12) && seathands::Finite(a.collar, 12);
    return a;
}

// Her body and both arms to it: what goes with a picture's hands (jethands.h).
struct Worn {
    Body body;
    Arm arm[2];
};
// (A hand seen with no arm solved from it (arms.txt "off", a number not finite): no body with that picture. Its sleeve ends at the forearm then, and from her shoulder to there it would be a torn sheet.)
inline bool Join(const seathands::Hands& h, Worn& w) {
    for (int s = 0; s < 2; ++s)
        w.arm[s] = ToShoulder(h, w.body, s);
    return w.body.have = w.body.have && (!h.seen[0] || w.arm[0].have) && (!h.seen[1] || w.arm[1].have);
}

// ---- In the game's own shots ----
// There the room's place in the jet isn't known, but the draw says where the game has her: the seat's frame, in the draws' space, by her hips in that very picture (her body's depth draw, which has
// every bone of her). In every clip of hers in this seat the hips carry the trunk and the thighs' joints, and but for the two in which she leans to the pod's camera and back, and the ejection, hips,
// legs, chest and collars are where CockpitTakeoff1p has them (read from the game's files, 2026-12-23). Turned and moved only.
inline bool SeatOfShot(const float* palette, const uint8_t* bones, int count, float* drawFromSeat) {
    const int k = pilotbody::EntryOf(bones, count, 6);
    if (k < 0)
        return false;
    float back[12];
    Inverse(kSeated[SeatOf(6)].at, back);
    seathands::Compose(palette + 12 * k, back, drawFromSeat);
    return seathands::Finite(drawFromSeat, 12);
}
// So her trunk goes with the head there as in the player's own pictures: nothing of it moves as a shot begins or ends, and it's never left out. A camera of the game's that isn't at her eyes at all
// (none known) leaves her as the game has her: from kHers metres off her own eye on less and less of the way, from kNotHers none.
constexpr float kHers = 0.60f, kNotHers = 0.90f;
// toView: the head's space of the view the picture is drawn with into the draws' (seathands::ToDraw, no correction).
inline Pose SitInShot(const float* drawFromSeat, const float* toView) {
    float seatFromDraw[12], seatFromHead[12];
    Inverse(drawFromSeat, seatFromDraw);
    seathands::Compose(seatFromDraw, toView, seatFromHead);
    const float off[3] = {seatFromHead[3] - kHerEye[0], seatFromHead[7] - kHerEye[1], seatFromHead[11] - kHerEye[2]};
    const float t = std::clamp((std::sqrt(off[0] * off[0] + off[1] * off[1] + off[2] * off[2]) - kHers) / (kNotHers - kHers), 0.0f, 1.0f);
    return Sit(seatFromHead, 1.0f - t * t * (3.0f - 2.0f * t));
}

// ... with the player's own hands in it (the takeoff's, takeoff.h): her body and his arms to it, as in his own pictures. Kept for every draw of that picture, taken at the first (her body's depth).
// toDraw: the space of the hands handed over into the draws'.
struct Shot {
    uint32_t frame = 0;
    bool have = false, decided = false;
    Worn worn;
    void Step(int section, uint32_t now, const float* palette, const uint8_t* bones, int count, const float* toView, const float* toDraw, const seathands::Hands& h) {
        if (section != pilotbody::kBodyDepth || (decided && frame == now))  // (once, for both eyes)
            return;
        frame = now, decided = true, have = false;
        float seat[12], back[12], headFromSeat[12];
        if (!SeatOfShot(palette, bones, count, seat))
            return;
        Inverse(toDraw, back);
        seathands::Compose(back, seat, headFromSeat);
        Place(SitInShot(seat, toView), headFromSeat, worn.body);
        have = Join(h, worn);
    }
    const Worn* Of(uint32_t now) const { return have && frame == now ? &worn : nullptr; }
};

// ... and with her own arms as the game moves them: her hands, her forearms and her legs aren't touched, her trunk goes with the head (before, it was folded away with an eye within 8.5 cm of it:
// blinked away in the middle of a dogfight and was back a second later, 2026-12-23 20:34), and each upper arm turns about its elbow to her shoulder as the player's does.
struct Scene {
    uint32_t frame = 0;
    bool have = false, decided = false;
    Pose pose;
    float gives[2] = {};                             // each arm's end from her shoulder, metres
    float trunk[12] = {}, upper[2][12] = {}, collar[2][12] = {};  // what each part of her is moved by, in the draws' space
    // ends: her upper arms' bones, the left's and the right's (46, 119).
    bool Take(const float* palette, const uint8_t* bones, int count, const float* toView) {
        float seat[12], back[12], by[12];
        if (!SeatOfShot(palette, bones, count, seat))
            return false;
        pose = SitInShot(seat, toView);
        if (!pose.fits)
            return false;
        Inverse(seat, back);
        seathands::Compose(pose.trunk, back, by);
        seathands::Compose(seat, by, trunk);
        seathands::Hands h;
        Body b;
        b.have = true;
        for (int s = 0; s < 2; ++s) {
            const int arm = pilotbody::EntryOf(bones, count, s == 0 ? 46 : 119), of = pilotbody::EntryOf(bones, count, s == 0 ? kLeftCollar : kRightCollar);
            if (arm < 0 || of < 0)
                return false;
            const float joint[3] = {s == 0 ? armik::kShoulder[0] : -armik::kShoulder[0], armik::kShoulder[1], armik::kShoulder[2]};
            h.seen[s] = h.arm[s] = true;
            std::memcpy(h.forearm[s][3], palette + 12 * arm, sizeof(h.forearm[s][3]));
            float was[3];
            seathands::At(palette + 12 * arm, joint, was);  // (her shoulder as the game has it in this picture, carried by her trunk)
            seathands::At(trunk, was, b.shoulder[s]);
            seathands::Compose(trunk, palette + 12 * of, b.bone[SeatOf(s == 0 ? kLeftCollar : kRightCollar)]);
            const Arm to = ToShoulder(h, b, s);
            if (!to.have)
                return false;
            Inverse(palette + 12 * arm, back);
            seathands::Compose(to.upper, back, upper[s]);
            std::memcpy(collar[s], trunk, sizeof(collar[s]));
            for (int i = 0; i < 3; ++i)
                collar[s][4 * i + 3] += to.collar[4 * i + 3] - b.bone[SeatOf(s == 0 ? kLeftCollar : kRightCollar)][4 * i + 3];
            gives[s] = to.gives;
        }
        return seathands::Finite(trunk, 12) && seathands::Finite(&upper[0][0], 24) && seathands::Finite(&collar[0][0], 24);
    }
    void Step(int section, uint32_t now, const float* palette, const uint8_t* bones, int count, const float* toView) {
        if (section != pilotbody::kBodyDepth || (decided && frame == now))  // (once, for both eyes)
            return;
        frame = now, decided = true;
        have = Take(palette, bones, count, toView);
    }
    bool Of(uint32_t now) const { return have && frame == now; }
    // A draw's palette as the game sent it, with that in it.
    void Dress(const uint8_t* bones, int count, float* palette) const {
        for (int k = 0; k < count; ++k) {
            const int bone = bones[k];
            const float* by = bone == kLeftCollar ? collar[0] : bone == kRightCollar ? collar[1] : bone == 45 || bone == 46 ? upper[0] : bone == 118 || bone == 119 ? upper[1] : Trunk(bone) ? trunk : nullptr;
            if (!by)
                continue;
            float to[12];
            seathands::Compose(by, palette + 12 * k, to);
            std::memcpy(palette + 12 * k, to, sizeof(to));
        }
    }
};

// A draw's palette as seathands::Palette made it (or anything, with neither hand seen), with her body in it: her trunk, her legs, each upper arm and collar; a hand not seen is gone from her
// shoulder on. The gloves' and forearms' entries aren't written. toDraw: the head's space into the draw's.
inline bool Dress(const Body& b, const Arm arm[2], const bool seen[2], const float* toDraw, const uint8_t* bones, int count, float* palette) {
    if (!b.have || count <= 0 || count > dimaarms::kPaletteBones)
        return false;
    float joint[2][3];
    for (int s = 0; s < 2; ++s)
        seathands::At(toDraw, b.shoulder[s], joint[s]);
    for (int k = 0; k < count; ++k) {
        float* m = palette + 12 * k;
        const seathands::Part part = seathands::PartOf(bones[k]);
        const int seat = SeatOf(bones[k]);
        if (part.kind == seathands::Kind::kBody || part.side < 0)
            seathands::Compose(toDraw, b.bone[seat >= 0 ? seat : 0], m);
        else if (bones[k] == kLeftCollar || bones[k] == kRightCollar)
            seathands::Compose(toDraw, seen[part.side] && arm[part.side].have ? arm[part.side].collar : b.bone[seat], m);
        else if (!seen[part.side])
            seathands::Collapse(m, joint[part.side]);
        else if (part.part == 3 && arm[part.side].have)
            seathands::Compose(toDraw, arm[part.side].upper, m);
    }
    return true;
}

// ---- The open rings closed ----
// Drawn after one of her draws with the same bones (jetwholerun.h): the suit's throat and armholes, the sleeves' tops, and all of them in the body's depth draw, so each colour has its depth. The
// colour draws' are of kLidPoint, the depth's of that draw's own points. A point of kLidPoint is one of its draw's own vertices, taken out of the game's buffer by the card (jetwholefill.h) with a
// LidOver laid over it at kOverAt: no point of her mesh is in the mod.
struct Lid {
    const uint16_t* index = nullptr;
    int count = 0;
    bool own = false;  // of kLidPoint
};
constexpr Lid LidOf(int section) {
    return section == 0   ? Lid{kLidSuit, static_cast<int>(sizeof(kLidSuit) / sizeof(kLidSuit[0])), true}
           : section == 1 ? Lid{kLidSleeves, static_cast<int>(sizeof(kLidSleeves) / sizeof(kLidSleeves[0])), true}
           : section == 3 ? Lid{kLidDepth, static_cast<int>(sizeof(kLidDepth) / sizeof(kLidDepth[0])), false}
                          : Lid{};
}
static_assert(sizeof(kLidSuit) + sizeof(kLidSleeves) == sizeof(kLidDepth));
constexpr int kLidPoints = static_cast<int>(sizeof(kLidPoint) / sizeof(kLidPoint[0]));
constexpr uint32_t kPointStride = 48, kOverAt = 16;  // a vertex of her cloth, and where in it its light and its place on the texture are
struct LidOver {
    uint16_t light[8], cloth[2];
};
static_assert(sizeof(LidOver) == 20);
constexpr const LidRing& RingOf(int point) {
    int k = 0;
    while (point >= kLidRing[k].first + kLidRing[k].count)
        ++k;
    return kLidRing[k];
}
// What's laid over a point's vertex. cloth: another place on the texture than its own (two half floats).
inline LidOver OverOf(int point, const uint32_t* cloth = nullptr) {
    LidOver o;
    std::memcpy(o.light, RingOf(point).light, sizeof(o.light));
    std::memcpy(o.cloth, cloth ? static_cast<const void*>(cloth) : kLidPoint[point].cloth, sizeof(o.cloth));
    return o;
}

}  // namespace jetwhole
