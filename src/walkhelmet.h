#pragma once
// Going Hunting (Levels/SP_Jet): the pilot's helmet in her right arm on the way to her jet, through the ship's corridor, up the stairs and along the catwalk
// (weapon.txt "walkhelmet 0/1", on without a line; docs/research/walk-helmet.md). In the game her arm is bent all the way as if she carried it and nothing is in
// it: the level's one helmet of hers stays hidden till a mark in her own animation, the moment before she puts it on. Its own walk leaves no room for one
// either (6 cm between her arm and her vest; the helmet is 24 wide). So on that walk her right arm is held as the game holds it when it does show the helmet,
// a little further out, with the helmet's own mesh in the hand, its mask and visor as the comrade ahead carries his. The first draw of the game's own helmet is only
// the sign (it comes before her hand has moved at all, 2026-12-23): her arm and the mod's helmet go over to where the game has them in half a second, the game's own
// left out for just those pictures, then the game's alone.
// And her throat ("hercollar 0/1", on without a line): the open ring at her neck, seen into from above in every scene of the game's with these arms, closed
// with the seat's own lid for it (jetwholelids.h).
// Rules only: no Direct3D, no game (tools/walkhelmettest.cpp runs it); walkhelmetdraw.inl is skin.cpp's side.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#include "jetwholelids.h"
#include "ownmag.h"
#include "pilotarms.h"
#include "walkhelmettables.h"
#include "weaponwords.h"

namespace walkhelmet {

// ---------------------------------------------------------------- the word

inline constexpr bool kDefault = true;
// "walkhelmet 0/1" (or "hercollar 0/1"), its lines taken out of the text (null: no text, the default).
inline bool TakeLines(char* text, const char* word = "walkhelmet") {
    bool on = kDefault;
    for (char* line = text; line && *line;) {
        char* end = std::strchr(line, '\n');
        const size_t n = end ? static_cast<size_t>(end - line) : std::strlen(line);
        const char kept = line[n];
        line[n] = 0;
        const char* at = weaponwords::WordAt(line, word);
        if (at) {
            int v = 1;
            std::sscanf(at + std::strlen(word), "%d", &v);
            on = v != 0;
            std::memset(line, ' ', n);
        }
        line[n] = kept;
        line = end ? end + 1 : nullptr;
    }
    return on;
}

// ---------------------------------------------------------------- the draws known by their own meshes

// The game's own helmet of hers (ownmag::kPilotHelmet's mesh, its buffers' sizes): its visor, its shell, its depth pass.
inline bool GamesOwn(uint32_t count, uint32_t start) {
    for (const ownmag::Section& s : ownmag::kPilotHelmet.section)
        if (s.count == count && s.start == start)
            return true;
    return false;
}
// (The game's index buffers are the indices' own bytes, or its files' up to the next 16: her arms' 88302 are 176604 bytes, the gear's 43740 are 87480 (the game, 2026-12-23).)
inline bool IndexBytes(uint32_t ib, uint32_t bytes) { return ib >= bytes && ib <= ((bytes + 15u) & ~15u); }
inline bool GamesOwnSizes(uint32_t ib, uint32_t vb) { return IndexBytes(ib, ownmag::kPilotHelmet.indexBytes) && vb == ownmag::kPilotHelmet.vertexBytes; }

// The pilots' gear another man wears there, by the same two materials (the same shaders and the pictures in them) as her helmet: where the mod's gets its look.
struct Look {
    uint32_t count, start, ib, vb;
    int section;    // the helmet's section of that material: ownmag::kRounds its visor, kMagazine its shell
    bool swapped;   // its vertices have their last fields in another order than the helmet's (Laid)
};
inline constexpr Look kLooks[] = {
    {21282, 0, 87480, 313280, ownmag::kMagazine, true},   // characters/upperbody/sp_pilot_gear/sp_pilot_gear_riggedhelmet_mesh: the helmet carried
    {588, 21282, 87480, 313280, ownmag::kRounds, true},
    {20676, 0, 84984, 306320, ownmag::kMagazine, false},  // .../sp_pilot_gear_mesh: on the head
    {570, 20676, 84984, 306320, ownmag::kRounds, false},
};
inline bool Sizes(const Look& l, uint32_t ib, uint32_t vb) { return IndexBytes(ib, l.ib) && vb == l.vb; }
inline const Look* LookOf(uint32_t count, uint32_t start) {
    for (const Look& l : kLooks)
        if (l.count == count && l.start == start)
            return &l;
    return nullptr;
}

// ---------------------------------------------------------------- 3x4s

inline float Dot(const float* a, const float* b, int n) {
    float s = 0.0f;
    for (int i = 0; i < n; ++i)
        s += a[i] * b[i];
    return s;
}
// A turn and a place, nothing scaled (2 %).
inline bool Rigid(const float* m) {
    for (int i = 0; i < 3; ++i) {
        const float own = Dot(m + i * 4, m + i * 4, 3), next = Dot(m + i * 4, m + ((i + 1) % 3) * 4, 3);
        if (!(std::fabs(own - 1.0f) < 0.04f) || !(std::fabs(next) < 0.02f) || !std::isfinite(m[i * 4 + 3]))
            return false;
    }
    return true;
}
inline void Inverse(const float* m, float* out) {
    float r[12];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            r[i * 4 + j] = m[j * 4 + i];
        r[i * 4 + 3] = -(m[i] * m[3] + m[4 + i] * m[7] + m[8 + i] * m[11]);
    }
    std::memcpy(out, r, sizeof(r));
}
inline float Degrees(const float* a, const float* b) {  // between two turns
    const float trace = Dot(a, b, 3) + Dot(a + 4, b + 4, 3) + Dot(a + 8, b + 8, 3);
    return std::acos(std::fmin(1.0f, std::fmax(-1.0f, (trace - 1.0f) * 0.5f))) * 57.29578f;
}
inline float Away(const float* a, const float* b) {
    const float d[3] = {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
    return std::sqrt(Dot(d, d, 3));
}
// From a to b by w (0 to 1): the turn between the two the short way, the joint's place straight.
inline void Between(const float* a, const float* b, const float* joint, float w, float* out) {
    float pa[3], pb[3];
    ownmag::Apply(a, joint, pa), ownmag::Apply(b, joint, pb);
    // The turn from a's to b's: d = b * transposed a; its axis and angle, w of it before a's.
    float d[12] = {};
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            d[i * 4 + j] = Dot(b + i * 4, a + j * 4, 3);
    const float axis[3] = {d[9] - d[6], d[2] - d[8], d[4] - d[1]};
    const float size = std::sqrt(Dot(axis, axis, 3)), angle = Degrees(a, b) / 57.29578f;
    float part[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0}, got[12];
    if (size > 1e-6f) {
        const float v[3] = {axis[0] / size * angle * w, axis[1] / size * angle * w, axis[2] / size * angle * w};
        ownmag::Turn(v, part);
        part[3] = part[7] = part[11] = 0.0f;
    }
    float turn[12];
    std::memcpy(turn, a, sizeof(turn));
    turn[3] = turn[7] = turn[11] = 0.0f;
    ownmag::Compose(part, turn, got);
    for (int i = 0; i < 3; ++i)
        got[i * 4 + 3] = pa[i] + (pb[i] - pa[i]) * w - Dot(got + i * 4, joint, 3);
    std::memcpy(out, got, sizeof(got));
}

// ---------------------------------------------------------------- when

// Her hand on her chest in every picture of the walk is within these of its middle (0.156 m, 28 degrees), and never in another clip of hers with these arms (putting it
// on, climbing in, the canopy, the takeoff: 63 degrees and more off, or 19 cm: docs/research/walk-helmet.md).
inline constexpr float kWalkWithin = 0.18f, kWalkTurn = 38.0f;
// ... and 43 degrees or more from her hand's in the first picture of putting it on: nearer, she's on her way there.
inline constexpr float kPutFar = 40.0f, kPutWithin = 0.05f;
// ... her hand is there and stands (its clip moves it by 2.5 cm and 2.5 degrees in the first 1.6 s, never faster than 4 degrees a second; one clip going over into the other turns it by 150 a second
// and more): the game's own helmet is where the clips have it from her hand, so nothing leaps as it takes over.
inline constexpr float kPutNear = 4.0f, kPutThere = 0.035f, kStands = 20.0f;
inline constexpr float kOverSeconds = 0.5f;  // from the mod's hold to the game's (her hand stands at hers 1.6 s)
inline constexpr uint64_t kLostMs = 1000, kPutMs = 3000, kAgainMs = 1000, kGamesMs = 100, kWaitMs = 700;
inline constexpr uint64_t kGapMs = 2000;     // her arms not drawn this long: a load lies between, or a menu

inline float Eased(float t) {
    t = std::fmin(1.0f, std::fmax(0.0f, t));
    return t * t * (3.0f - 2.0f * t);
}

enum class Phase : int { kWaiting, kCarried, kOver };
enum class Event : int { kNone, kBegins, kGives, kThere, kGames, kLost, kNever };
struct Walk {
    Phase phase = Phase::kWaiting;
    float way = 0.0f;                                        // the time gone of kOverSeconds, 0 to 1
    double at = 0.0;                                         // the last picture's clock, in seconds
    bool arrived = false;                                    // her hand is where she puts it on and stands, or was waited for kWaitMs
    float was[12] = {};                                      // her hand in the last picture
    uint64_t last = 0, seen = 0, first = 0, there = 0;       // the last picture, the last of the walk, the first of the walk on end, the first at the game's hold
    uint64_t games = 0;                                      // the game's own helmet last drawn (GamesDrawn)

    bool Shown() const { return phase == Phase::kCarried; }
    float Over() const { return Eased(way); }                // 0 the mod's hold, 1 the game's
    bool Done() const { return way >= 1.0f && arrived; }
    void GamesDrawn(uint64_t now) { games = now; }
    bool GamesNow(uint64_t now) const { return games && now - games <= kGamesMs; }
    // The game's own helmet left out of a draw. fresh: a picture not stepped yet, which will be the game's if the last one was at its hold.
    bool Hides(bool fresh) const { return Shown() && !(fresh && Done()); }
    // Once a picture: hand from chest (both skins' moves) as the game has them. ready: the mod can draw the helmet. now: GetTickCount64; clock: a fine one, in seconds (the other
    // goes by 15.6 ms: some pictures of the change would stand still and others go two steps).
    Event Step(uint64_t now, const float* hand, bool ready, double clock) {
        float spot[3], put[3];
        ownmag::Apply(hand, kArmJoint[kHand - kFirst], spot);
        ownmag::Apply(kPutHand, kArmJoint[kHand - kFirst], put);
        const bool walks = Away(spot, kWalkSpot) < kWalkWithin && Degrees(kWalkHand, hand) < kWalkTurn, own = GamesNow(now);
        const float turn = Degrees(kPutHand, hand), turned = Degrees(was, hand);
        std::memcpy(was, hand, sizeof(was));
        const float dt = last ? static_cast<float>(std::fmin(0.05, std::fmax(0.0, clock - at))) : 0.0f;
        const bool gap = last && now - last > kGapMs;
        last = now, at = clock;
        const auto to = [&](Phase p, Event e) {
            phase = p, first = 0, there = 0;
            return e;
        };
        if (walks)
            seen = now;
        first = !walks || own ? 0 : first ? first : now;
        switch (phase) {
        case Phase::kOver:  // (once in a mission; loaded or begun again, from its first picture; with no load seen between, her walk a whole second on end)
            if (!gap && (!first || now - first < kAgainMs))
                return Event::kNone;
            phase = Phase::kWaiting;  // (its look and its draws are to be had anew)
            [[fallthrough]];
        case Phase::kWaiting:
            way = 0.0f, arrived = false;
            return walks && ready && !own ? to(Phase::kCarried, Event::kBegins) : Event::kNone;
        case Phase::kCarried: {
            if (way >= 1.0f) {
                if (own && Done())  // (as Hides told it of a draw before this step: by the picture before)
                    return to(Phase::kOver, Event::kGames);
                there = there ? there : now;
                if (!own && (now - there > kPutMs || Away(spot, put) > kPutWithin * 2.0f))
                    return to(Phase::kOver, Event::kNever);
            }
            const float before = way;
            if (own || turn < kPutFar)
                way = std::fmin(1.0f, way + dt / kOverSeconds);
            else if (walks)
                way = std::fmax(0.0f, way - dt / kOverSeconds);  // (its own gone again, her hand on the walk: carried on)
            else if (now - seen > kLostMs)
                return to(Phase::kWaiting, Event::kLost);
            arrived = way >= 1.0f && (arrived || (Away(spot, put) < kPutThere && turn < kPutNear && turned < kStands * dt) || (there && now - there > kWaitMs));
            if (before <= 0.0f && way > 0.0f)
                return Event::kGives;
            return before < 1.0f && way >= 1.0f ? Event::kThere : Event::kNone;
        }
        }
        return Event::kNone;
    }
};

// ---------------------------------------------------------------- where

// Each draw's list of bones in the game's mesh: which of the helmet's 16 each number in a vertex is.
inline constexpr uint8_t kVisorBones[] = {5};
inline constexpr uint8_t kShellBones[] = {3, 5, 7, 6, 4, 10, 9, 8, 11, 14, 13, 12, 15};
inline constexpr int kFirstOfHelmet = 3;  // (its root: the three before it carry nothing of it)
// Her throat's own part of the seat's lids: the first triangles of the suit's and of her body's depth (jetwhole::LidOf(0), (3)), of the first points.
inline constexpr int kThroat = 36, kThroatPoints = 14;
static_assert(jetwhole::kLidRing[0].count == kThroatPoints && 3 * (kThroatPoints - 2) == kThroat);
// ... those points for the colour (jetwholefill.h), their places on her suit's picture (two half floats) in a black spot of it: what the artists painted at the throat's rim. The seat's lid has the vest's
// outer cloth there, 87 of 255 where the rim is 0: a pale plate in the dark of her vest (the game, 2026-12-23). Round (0.5005, 0.064) the picture is black for 14 of its 2048 points each way.
inline constexpr float kThroatDark[2] = {0.5005f, 0.064f};
inline constexpr uint32_t kThroatDarkAt = 0x2C193801u;  // (them as half floats: walkhelmettest v4)

// The entry of a bone in one of her draws' palettes, -1 none.
inline int EntryOf(const pilotarms::Draw& d, int bone) {
    for (int i = 0; i < d.boneCount; ++i)
        if (d.bones[i] == bone)
            return i;
    return -1;
}
// Her hand from her chest in a draw's palette with both. False: it hasn't, or one is no turn and place.
inline bool HandOf(const pilotarms::Draw& d, const float* palette, float* hand) {
    const int chest = EntryOf(d, kChest), at = EntryOf(d, kHand);
    if (chest < 0 || at < 0 || !Rigid(palette + chest * 12) || !Rigid(palette + at * 12))
        return false;
    float home[12];
    Inverse(palette + chest * 12, home);
    ownmag::Compose(home, palette + at * 12, hand);
    return true;
}
// Her right arm's bones in a draw's palette put as the mod holds it (over: Walk's). hand: HandOf's of this picture, for a draw with no chest in it (its hand's bone
// is there). drawnHand: her hand as put. False: nothing changed.
inline bool HoldArm(const pilotarms::Draw& d, float* palette, const float* hand, float over, float* drawnHand = nullptr) {
    float chest[12], home[12];
    if (const int at = EntryOf(d, kChest); at >= 0) {
        if (!Rigid(palette + at * 12))
            return false;
        std::memcpy(chest, palette + at * 12, sizeof(chest));
    } else if (const int from = EntryOf(d, kHand); from >= 0 && Rigid(palette + from * 12)) {
        float back[12];
        Inverse(hand, back);
        ownmag::Compose(palette + from * 12, back, chest);
    } else {
        return false;
    }
    Inverse(chest, home);
    const auto held = [&](int k, const float* game, float* out) {
        float own[12], put[12];
        if (over <= 0.0f) {
            ownmag::Compose(chest, kArmCarry[k], out);
            return;
        }
        ownmag::Compose(home, game, own);
        Between(kArmCarry[k], own, kArmJoint[k], over, put);
        ownmag::Compose(chest, put, out);
    };
    bool any = false;
    for (int i = 0; i < d.boneCount; ++i) {
        const int k = d.bones[i] - kFirst;
        if (k < 0 || k >= kArm || pilotarms::Empty(d, i))
            continue;
        float* const m = palette + i * 12;
        if (over < 1.0f && (over <= 0.0f || Rigid(m)))
            held(k, m, m);
        if (drawnHand && k == kHand - kFirst)
            std::memcpy(drawnHand, m, sizeof(float) * 12);
        any = true;
    }
    return any;
}
// The helmet's 16 bones in her hand as drawn.
inline void HelmetBones(const float* drawnHand, float over, float* bones) {
    for (int b = 0; b < kHelmet; ++b) {
        float in[12];
        Between(kHelmetCarry[b], kHelmetPut[b], kHelmetJoint[b], over, in);
        ownmag::Compose(drawnHand, in, bones + b * 12);
    }
}
// ... in the order of its shell's and its depth draw's own list, in place of the first bones of a block of hers.
inline void ShellPalette(const float* bones, float* palette) {
    for (size_t i = 0; i < sizeof(kShellBones); ++i)
        std::memcpy(palette + i * 12, bones + kShellBones[i] * 12, sizeof(float) * 12);
}

// ---------------------------------------------------------------- its vertices

// The two colour draws' vertices with the skeleton's own numbers, so one palette does for both, and laid as the gear's whose look they go by (swapped: the fields
// after the weights in the other order, the numbers the same).
inline std::vector<uint8_t> Laid(const std::vector<uint8_t>& game, bool swapped) {
    std::vector<uint8_t> out = game;
    for (int s : {static_cast<int>(ownmag::kRounds), static_cast<int>(ownmag::kMagazine)}) {
        const ownmag::Section& section = ownmag::kPilotHelmet.section[s];
        for (uint32_t v = 0; v < section.vertices; ++v) {
            const size_t at = section.vertexOffset + static_cast<size_t>(v) * section.stride;
            for (int i = 8; i < 12; ++i)
                out[at + i] = s == ownmag::kRounds ? kVisorBones[0] : kShellBones[game[at + i] < sizeof(kShellBones) ? game[at + i] : 0];
            if (swapped) {
                // (the helmet's: 16 four numbers of 8 bits, 20 and 28 half4s, 36 half2; the carried one's: 16 and 24 the half4s, 32 the half2, 36 the four)
                std::memcpy(&out[at + 16], &game[at + 20], 16);
                std::memcpy(&out[at + 32], &game[at + 36], 4);
                std::memcpy(&out[at + 36], &game[at + 16], 4);
            }
        }
    }
    return out;
}

}  // namespace walkhelmet
