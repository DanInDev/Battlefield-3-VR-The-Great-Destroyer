#pragma once
// Solomon's revolver whole (weapons/taurus44, a .44 Magnum; never the player's in the campaign): weapon.txt "revolver 0/1/2" and "revolverlog 0/1".
//
// The owner, 2026-12-22, of the train in the first mission and in The Great Destroyer ("are you alone? Huh?"): "make sure his gun is ACTUALLY a gun rather than
// something with missing pieces". Three filmed runs of it that night (Semper Fidelis, the train's last door): nothing is missing; ONE piece is loose, the same in
// both eyes: his speedloader (a round block with the rounds' holes and a knob), 7 to 10 cm behind the gun over his wrist, touching nothing. It is bone 8 of the
// gun's own mesh (Wep_Mag_Ammo), and the game's own scene has it hang there from its first key to its last (SolomonEncounteronTrain_Solomon_Action); no draw of it
// is one of the mod's, and no word of weapon.txt changes it. In the one other clip of his where it moves (SolomonC4EncounteronTrain_Enemy_Action) it glides in a
// straight line through the closed frame into the closed cylinder: he never loads with it. So it is left out always.
// His other scenes by the game's own clips (not filmed yet): Uprising's opening (EQ2_SolomonAfterQuake_Solomon_Action) and The Great Destroyer's last fight
// (FinalFight_*_Salamon, five of the six; Success1 not read) have every other piece at home and the loader standing in the closed gun (14 cm further on); the car he takes there
// (SolomonHijacksCar_Solomon_Loop) says nothing of the gun's pieces, so that a revolver drawn in it is in pieces: see below. No other level has the gun.
//
//   revolver 1 (the default, with no line): his gun's draws without the loader's triangles, its colour and its depth passes alike (its shadow and its hole in the
//     air would stay otherwise). Its triangles lie together in each draw's indices, never mixed with another bone's: kDraws has the runs that stay, found in the
//     game's own mesh and held to it offline (tools/revolvertest.cpp). Nothing of the bones is asked for that.
//     His other pieces (kParts, Judge, PutBack) too, where a scene has one of them clear off the gun (kOff): all of those apart put back on the frame. Only once the
//     order of this gun's bones in the game's upload has shown itself in this session (OrderShown): it's taken as every other gun's, its mesh's own palette, and
//     no other order has every piece at home, as his gun on the train has them, nor each as far off as the rig itself has it in a clip that says nothing of a gun's
//     pieces (hammer 67 cm, crane 32, trigger 30, cylinder 29: the car's, and hundreds of others). Till then nothing of the bones is moved.
//   revolver 2: any piece more than 3 cm from its place put back, the order taken as known.
//   revolver 0: as the game draws it.
//   revolverlog 1: once a second for each of his gun's draws, everything about it.
//
// And its barrel (2026-12-22, 07:45, the first run with the head a little nearer to the gun than the scene has it): where he holds it in the player's face it comes nearer than
// the world's near plane, 6 cm in front of the eye, and the plane cut the barrel open: half of it gone, a hollow with a ragged end, another part of it missing in each eye.
// THAT is "something with missing pieces": with the head where the scene puts it (the three runs above) the barrel stays just clear of the plane. So none of his gun's
// draws is cut there (skin.cpp's NoNearCut, as the held gun's never are), its small ones too (OthersOf).
//   revolvercut 1: cut as the game does (to compare).
//
// Whose a draw is: its numbers AND the sizes of both its buffers (SizesFit), every draw alike. By numbers alone, of the game's 4125 meshes no other has a draw of
// LOD 0's or 1's, LOD 2's and 3's are shared with up to 17 props (street lamps, signs, a door); but smoke and dust are batches of quads from 0 whose count is any
// multiple of 6 and changes from picture to picture (3600 to 3882 within a second in one log), 3720 and 7032 among them. They come out of one buffer of 8 MB, and
// no other mesh with his numbers has both his sizes. The game binds a mesh's buffers in its file's sizes: so in all 32 draws of guns captured in the running game
// (shaperecipes.h). LOD 4 and the draws of 18, 1404, 114, 504 and 54 have no loader in them.
//
// Pure (no game, no Direct3D): skin.cpp's DrawRevolver runs it.

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <mutex>

#include "handleruns.h"
#include "log.h"
#include "weaponwords.h"

namespace revolver {

// What weapon.txt without a "revolver" line gives.
constexpr int kDefault = 1;

// ---- Its draws ----
constexpr int kMostRuns = 3, kMostBones = 8;
constexpr uint8_t kFrame = 1, kLoader = 8, kRounds = 7;  // the mesh's bones: Wep_Root, Wep_Mag_Ammo, Wep_Mag (the rounds in the cylinder)
struct Draw {
    uint32_t count, start;
    int lod;
    bool depth;
    uint32_t ib, vb;  // its buffers' sizes in bytes (the game's file)
    handleruns::Run keep[kMostRuns];  // the runs of its indices that stay (start, count), in order, their starts the buffer's
    int runs;
    uint8_t bone[kMostBones];  // its palette: entry k of the bones bound for it is this bone's
    int bones;
};
inline constexpr Draw kDraws[] = {
    {7032, 0, 0, false, 34044, 173616, {{0, 4992}, {5445, 1266}}, 2, {3, 2, 9, 22, 8, 4, 1}, 7},
    {8454, 8568, 0, true, 34044, 173616, {{8568, 4386}, {13104, 2964}, {16692, 330}}, 3, {3, 2, 9, 22, 8, 4, 1, 7}, 8},
    {3720, 0, 1, false, 17004, 97696, {{0, 2649}, {2967, 753}}, 2, {3, 2, 9, 8, 4, 1}, 6},
    {4224, 4278, 1, true, 17004, 97696, {{4278, 2526}, {6930, 1182}, {8304, 198}}, 3, {3, 2, 9, 8, 4, 1, 7}, 7},
    {816, 0, 2, false, 3264, 20496, {{6, 3}, {123, 693}}, 2, {2, 1, 4, 8}, 4},
    {816, 816, 2, true, 3264, 20496, {{840, 612}, {1548, 84}}, 2, {2, 1, 4, 8}, 4},
    {435, 0, 3, false, 1740, 12192, {{81, 354}}, 1, {2, 1, 4, 8}, 4},
    {435, 435, 3, true, 1740, 12192, {{435, 12}, {456, 342}}, 2, {2, 1, 4, 8}, 4},
};
constexpr int kDrawCount = static_cast<int>(sizeof(kDraws) / sizeof(kDraws[0]));

// Which of them a draw is by its numbers, -1 none (nearly every draw there is: one switch).
constexpr int DrawOf(uint32_t count, uint32_t start) {
    switch (count) {
    case 7032: return start == 0 ? 0 : -1;
    case 8454: return start == 8568 ? 1 : -1;
    case 3720: return start == 0 ? 2 : -1;
    case 4224: return start == 4278 ? 3 : -1;
    case 816: return start == 0 ? 4 : start == 816 ? 5 : -1;
    case 435: return start == 0 ? 6 : start == 435 ? 7 : -1;
    default: return -1;
    }
}
// The rounds' own colour draws (bone 7 alone, no loader in them: moved only with the pieces put back): the draw above in the same buffers, -1 none.
constexpr int RoundsOf(uint32_t count, uint32_t start) {
    return count == 1404 && start == 7050 ? 0 : count == 504 && start == 3720 ? 2 : -1;
}
// Its small colour draws (the barrel's mouth, the front sight's red): no loader in them, no piece moved, only not cut at the near plane. The draw above in the same buffers, -1 none.
constexpr int OthersOf(uint32_t count, uint32_t start) {
    return (count == 18 && start == 7032) || (count == 114 && start == 8454) ? 0 : count == 54 && start == 4224 ? 2 : -1;
}
// ... and by the sizes of the buffers bound.
constexpr bool SizesFit(int draw, uint32_t ib, uint32_t vb) {
    return draw >= 0 && draw < kDrawCount && ib == kDraws[draw].ib && vb == kDraws[draw].vb;
}

// ---- Its words ----
inline std::atomic<int> g_mode{kDefault}, g_log{0};
inline std::atomic<bool> g_cut{false};  // "revolvercut 1"
inline bool Uncut() { return !g_cut.load(std::memory_order_relaxed); }
inline int Mode() { return g_mode.load(std::memory_order_relaxed); }
inline bool Logs() { return g_log.load(std::memory_order_relaxed) != 0; }
struct Words {  // skin.cpp's ReadWeaponSelection: one call a line, one after the last; Words{}.Done() with no file
    int mode = kDefault, log = 0;
    bool cut = false;
    bool Read(const char* line) {
        int n = 1;
        if (const char* l = weaponwords::WordAt(line, "revolverlog")) {
            sscanf_s(l + 11, "%d", &n);
            log = n != 0;
        } else if (const char* c = weaponwords::WordAt(line, "revolvercut")) {
            sscanf_s(c + 11, "%d", &n);
            cut = n != 0;
        } else if (const char* r = weaponwords::WordAt(line, "revolver")) {
            sscanf_s(r + 8, "%d", &n);
            mode = n < 0 ? 0 : n > 2 ? 2 : n;
        } else {
            return false;
        }
        return true;
    }
    void Done() const {
        if (g_mode.exchange(mode, std::memory_order_relaxed) != mode)
            Log("Revolver: Solomon's .44 %s (weapon.txt revolver %d%s)",
                mode == 0   ? "drawn as the game sends it, the loose speedloader behind it too"
                : mode == 1 ? "drawn without the speedloader that hangs loose behind it, and a piece clear off the gun put back once its bones' order has shown itself"
                            : "drawn without its loose speedloader, and any other piece of it more than 3 cm from its place put back",
                mode, mode == kDefault ? ", the default" : "");
        if (g_cut.exchange(cut, std::memory_order_relaxed) != cut)
            Log("Revolver: Solomon's .44 nearer than 6 cm %s", cut ? "cut off as the game does (weapon.txt revolvercut 1)" : "whole again");
        if (g_log.exchange(log, std::memory_order_relaxed) != log)
            Log("Revolver: everything about his gun's draws %s (weapon.txt revolverlog %d)", log ? "said once a second for each" : "no longer said", log);
    }
};

// ---- Where its pieces are ----
// Each bone's matrix in the upload is the bone as posed after its place in the mesh taken back. rest: that place (no bone of it is turned there); closed: where the
// matrix has the piece on the frame with the gun closed (never turned either): the same in his clips on the train. A piece is where its own middle (rest) lands: a
// hammer cocked or a cylinder turned stays at home by it, though its matrix's last column moves by 8 to 18 cm.
// rig: how far from there the rig has it in a clip that says nothing of a gun's pieces (m).
struct Part {
    uint8_t bone;
    const char* name;
    float rest[3], closed[3], rig;
};
inline constexpr Part kParts[] = {
    {2, "hammer", {0.0f, 0.14631f, 0.19084f}, {0.0f, -0.14686f, -0.16912f}, 0.665f},
    {3, "trigger", {0.0f, -0.05931f, 0.17166f}, {0.0f, 0.03584f, -0.09978f}, 0.302f},
    {4, "cylinder", {0.0f, 0.0769f, 0.40297f}, {0.00013f, -0.06978f, -0.31920f}, 0.293f},
    {kRounds, "rounds", {0.0f, -0.09261f, 0.10651f}, {0.00013f, 0.09973f, -0.04714f}, 0.385f},
    {9, "crane", {0.0f, 0.1135f, 0.01963f}, {0.00322f, -0.13338f, 0.10018f}, 0.318f},
    {22, "rod", {0.0f, 0.14631f, 0.22944f}, {0.0f, -0.13876f, -0.12258f}, 0.286f},
};
constexpr int kPartCount = static_cast<int>(sizeof(kParts) / sizeof(kParts[0]));
constexpr int PartOf(uint8_t bone) {  // -1: the frame, the loader, none
    for (int i = 0; i < kPartCount; ++i)
        if (kParts[i].bone == bone)
            return i;
    return -1;
}
constexpr float kApart = 0.03f;  // m from its place: apart
constexpr float kOff = 0.12f;    // ... clear off the gun: no cylinder swung out, no hammer cocked is that far

// A bone of the upload (three rows, turn | place) that can be the gun's frame: every number one, its axes one long within 2 percent and square to each other.
inline bool FrameFit(const float* m) {
    for (int i = 0; i < 12; ++i)
        if (!std::isfinite(m[i]))
            return false;
    for (int a = 0; a < 3; ++a)
        for (int b = a; b < 3; ++b) {
            const float dot = m[a] * m[b] + m[4 + a] * m[4 + b] + m[8 + a] * m[8 + b];
            if (!(std::fabs(dot - (a == b ? 1.0f : 0.0f)) < (a == b ? 0.04f : 0.02f)))
                return false;
        }
    return true;
}
// How far a part's middle is from its place on the frame (m; not a number: no place at all).
inline float Away(const Part& part, const float* frame, const float* bone) {
    double at[3], d = 0;
    for (int r = 0; r < 3; ++r)
        at[r] = static_cast<double>(bone[4 * r]) * part.rest[0] + static_cast<double>(bone[4 * r + 1]) * part.rest[1] + static_cast<double>(bone[4 * r + 2]) * part.rest[2] +
                bone[4 * r + 3] - static_cast<double>(frame[4 * r + 3]);
    for (int c = 0; c < 3; ++c) {
        const double on = frame[c] * at[0] + frame[4 + c] * at[1] + frame[8 + c] * at[2] - (static_cast<double>(part.rest[c]) + part.closed[c]);
        d += on * on;
    }
    return static_cast<float>(std::sqrt(d));
}
// The frame moved to a part's place: the matrix a piece at home has.
inline void Home(const Part& part, const float* frame, float* bone) {
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c)
            bone[4 * r + c] = frame[4 * r + c];
        bone[4 * r + 3] = frame[4 * r] * part.closed[0] + frame[4 * r + 1] * part.closed[1] + frame[4 * r + 2] * part.closed[2] + frame[4 * r + 3];
    }
}
struct Judged {
    bool known = false;                // its frame's bone is one
    uint32_t apart = 0;                // bit i: kParts[i] is apart
    float away[kPartCount] = {};       // m from home, -1: not in this draw
};
inline int FrameEntry(const Draw& d) {
    for (int k = 0; k < d.bones; ++k)
        if (d.bone[k] == kFrame)
            return k;
    return -1;
}
// A draw's pieces by the bones bound for it (its d.bones matrices).
inline Judged Judge(const Draw& d, const float* palette) {
    Judged j;
    for (float& a : j.away)
        a = -1.0f;
    const int f = FrameEntry(d);
    if (f < 0 || !FrameFit(palette + 12 * f))
        return j;
    j.known = true;
    for (int k = 0; k < d.bones; ++k)
        if (const int p = PartOf(d.bone[k]); p >= 0) {
            j.away[p] = Away(kParts[p], palette + 12 * f, palette + 12 * k);
            if (!(j.away[p] <= kApart))
                j.apart |= 1u << p;
        }
    return j;
}
// Whether the bones are in the order taken for them: every piece of the draw at home, or each of them as far off as the rig alone has it (within 1 cm). No two
// bones can change places and leave it so (tools/revolvertest.cpp t12).
inline bool OrderShown(const Judged& j) {
    int pieces = 0, home = 0, rig = 0;
    for (int p = 0; p < kPartCount; ++p)
        if (!(j.away[p] < 0.0f)) {
            ++pieces;
            home += j.away[p] <= kApart;
            rig += std::fabs(j.away[p] - kParts[p].rig) <= 0.01f;
        }
    return j.known && pieces >= 2 && (home == pieces || rig == pieces);
}
inline std::atomic<bool> g_order{false};  // it has, in this session ...
inline std::atomic<uint32_t> g_orderIn{0};  // ... in this picture: used from the next one on, both eyes' and every pass alike
inline bool Order(uint32_t picture) { return g_order.load(std::memory_order_acquire) && g_orderIn.load(std::memory_order_relaxed) != picture; }
// Whether the pieces found apart in a draw are put back: with "revolver 2" always; else once the order has shown itself, with one of them clear off the gun (the
// rounds aside: his own hands may take those out).
inline bool PutsBack(int mode, bool order, const Judged& j) {
    if (!j.known || !j.apart || mode < 1)
        return false;
    bool off = mode >= 2;
    for (int p = 0; p < kPartCount && order && !off; ++p)
        off = kParts[p].bone != kRounds && (j.apart >> p & 1u) && !(j.away[p] <= kOff);
    return off;
}
// The pieces Judge found apart put back on the frame, in a copy of the bones; every other bone as sent.
inline void PutBack(const Draw& d, const Judged& j, float* palette) {
    const int f = FrameEntry(d);
    for (int k = 0; j.known && k < d.bones; ++k)
        if (const int p = PartOf(d.bone[k]); p >= 0 && (j.apart >> p & 1u))
            Home(kParts[p], palette + 12 * f, palette + 12 * k);
}

// The rounds' colour draws have no bone but their own: the frame of a draw of the same gun found apart, this picture's or the one before's.
struct FrameNote {
    float m[12] = {};
    uint32_t picture = 0;
    bool known = false;
};
inline void NoteFrame(FrameNote& n, const Draw& d, const Judged& j, const float* palette, uint32_t picture) {
    if (!j.known || !j.apart)
        return;
    const float* f = palette + 12 * FrameEntry(d);
    for (int i = 0; i < 12; ++i)
        n.m[i] = f[i];
    n.picture = picture, n.known = true;
}
inline bool PutRoundsBack(const FrameNote& n, uint32_t picture, float* bone) {  // false: as sent
    if (!n.known || picture - n.picture > 1u)
        return false;
    const Part& rounds = kParts[PartOf(kRounds)];
    if (Away(rounds, n.m, bone) <= kApart)
        return false;
    Home(rounds, n.m, bone);
    return true;
}

// ---- While he is about ----
// How much of a bones' upload is kept (skin.cpp's HandleUpload): the first six as ever, his gun's eight while it has been drawn in the last 72 pictures.
constexpr uint32_t kAbout = 72;
inline std::atomic<uint32_t> g_seenIn{0x80000000u};  // the picture it was last drawn in
constexpr uint32_t Kept(uint32_t picture, uint32_t seenIn, uint32_t asEver) {
    constexpr uint32_t kHis = kMostBones * 48;
    return picture - seenIn <= kAbout && kHis > asEver ? kHis : asEver;
}
inline uint32_t Kept(uint32_t picture, uint32_t asEver) { return Kept(picture, g_seenIn.load(std::memory_order_relaxed), asEver); }

// ---- Its lines ----
// A showing: his gun drawn with no 5 s without it. Said: that it's drawn, once for each LOD; after a second of it where its other pieces are (over the draws since
// the line before), and again whenever that changes, once a second at most.
enum class Pieces { kNone, kHome, kApart, kUnknown };
struct Showing {
    unsigned long long last = 0, window = 0;
    uint32_t lods = 0;
    Pieces said = Pieces::kNone;
    uint32_t known = 0, apart = 0, unknown = 0, parts = 0, put = 0;  // the draws since `window`
    float worst[kPartCount] = {};
};
constexpr unsigned long long kGone = 5000, kWindow = 1000;
// One of his draws drawn: true with its line, if it's one to say.
inline bool Seen(Showing& s, int draw, unsigned long long now, char* line, size_t size) {
    if (!s.last || now - s.last > kGone)
        s = Showing{}, s.window = now;
    s.last = now;
    const int lod = kDraws[draw].lod;
    const bool first = !s.lods;
    if (s.lods >> lod & 1u)
        return false;
    s.lods |= 1u << lod;
    std::snprintf(line, size, "Revolver: Solomon's .44 drawn %s(LOD %d): its speedloader left out%s (weapon.txt revolver %d)", first ? "" : "in another detail too ", lod,
                  first ? ", hanging behind the gun in the game's own scene" : " there as well", Mode());
    return true;
}
// ... and its pieces as Judge found them (null: its bones weren't bound for it, or weren't kept), and whether they're put back. True with the line, if it's one
// to say.
inline bool Noted(Showing& s, const Judged* j, bool put, unsigned long long now, char* line, size_t size) {
    if (j && j->known) {
        ++s.known;
        s.put += put;
        s.apart += j->apart != 0;
        s.parts |= j->apart;
        for (int p = 0; p < kPartCount; ++p)
            if (!(j->away[p] <= s.worst[p]))
                s.worst[p] = j->away[p];
    } else {
        ++s.unknown;
    }
    if (now - s.window < kWindow)
        return false;
    const Pieces is = !s.known ? Pieces::kUnknown : s.apart ? Pieces::kApart : Pieces::kHome;
    const bool say = is != s.said;
    if (say && is == Pieces::kUnknown) {
        std::snprintf(line, size, "Revolver: its pieces' places not known: its bones weren't there for any of its last %u draws (the speedloader is left out all the same)", s.unknown);
    } else if (say && is == Pieces::kHome) {
        int w = 0;
        for (int p = 1; p < kPartCount; ++p)
            w = s.worst[p] > s.worst[w] ? p : w;
        std::snprintf(line, size, "Revolver: every other piece at home (worst: %s %.1f cm; %u draws, %u more with no bones known)", kParts[w].name, s.worst[w] * 100.0f, s.known, s.unknown);
    } else if (say) {
        int at = std::snprintf(line, size, "Revolver: pieces APART in %u of %u draws:", s.apart, s.known);
        for (int p = 0; p < kPartCount && at > 0 && static_cast<size_t>(at) < size; ++p)
            if (s.parts >> p & 1u)
                at += std::snprintf(line + at, size - at, " %s %.0f cm,", kParts[p].name, s.worst[p] * 100.0f);
        if (at > 0 && static_cast<size_t>(at) < size)
            std::snprintf(line + at - 1, size - at + 1, ": put back on the frame in %u of them%s", s.put,
                          s.put ? "" : g_order.load(std::memory_order_relaxed) ? " (none clear off the gun)" : " (its bones' order hasn't shown itself yet; weapon.txt revolver 2 doesn't wait for it)");
    }
    if (say)
        s.said = is;
    s.window = now, s.known = s.apart = s.unknown = s.parts = s.put = 0;
    for (float& w : s.worst)
        w = 0.0f;
    return say;
}

inline std::mutex g_mutex;  // (the draws come on more than one thread; his gun's alone take it)
inline Showing g_showing;
inline FrameNote g_frame;
inline unsigned long long g_detailAt[kDrawCount + 1] = {};  // "revolverlog 1": when each draw was last told, and a refusal by the sizes
inline uint32_t g_detailDraws[kDrawCount + 1] = {};
// "revolverlog 1": whether this draw is to be told now (once a second for each), and how many of it there were since.
inline bool DetailDue(int which, unsigned long long now, uint32_t& draws) {
    std::lock_guard lock(g_mutex);
    ++g_detailDraws[which];
    if (now - g_detailAt[which] < 1000)
        return false;
    g_detailAt[which] = now, draws = g_detailDraws[which], g_detailDraws[which] = 0;
    return true;
}

}  // namespace revolver
