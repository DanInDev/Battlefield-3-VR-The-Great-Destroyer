#pragma once
// A soldier the game has put in his place but not posed yet, left out of the picture (weapon.txt "unposed 0/1/2", 1 with no line).
//
// What was seen (Comrades' lift, the owner, 2026-12-17, and the films of 2026-12-16): just before the fight the attacker stands for two pictures of a 30-a-second
// clip right in front of the player, arms spread, balaclava on and no mask; then he's gone, and a quarter of a second later the scene's camera comes with him in it
// as he should be.
//
// Why. The game makes the scene's actor some 0.25 s before its own camera (the arms' space leaves play's place 0.22 s before it: scenestart.h) and draws him where he
// was made till the scene's first pose reaches him. In the flat game he's there too, for those pictures; nothing of the mod's camera is late: the game's own
// isn't there yet. So he's left out instead.
//
// How he's told. A skinned draw's bones are uploaded as matrices from the mesh's rest pose to the world: posed, no two of them alike; not posed, every one the
// same matrix, the soldier's own place, upright (Look). No posed soldier's are ever so. Level 1:
//   A draw of one of the meshes the lift's attacker can be made of (kKnown, by index count and first index, from the game's files), beside the player and the player within kSpotLeft of
//   one of kSpots; and while a scene is coming or has just begun (the arms' space out of play's place, or its camera's first pictures), any upright one of kMany bones or more, its feet
//   at the floor and within kReach of the player.
// Level 2: the second kind at any time (for finding who else does it: he's named in the log by his draw).
// His other draws of the picture go with him (the same place to a hair), those with a bone or two too, which say nothing by themselves.
// With two parts of him drawn at that place (upper body, lower body, head, scarf: PartOf; one of them a body), every bone of each one and the same, he is left out till
// he's posed, however long: the lift's attacker waits behind its closed door for two minutes (the game, 2026-12-21). One draw alone is never enough for that: some of
// the numbers are small, and other things in other missions have them too. Else only for kMost pictures from the first he's seen in (0.4 s; the unknown ones kMostUnknown, 0.11 s): a parked car or a prop at rest, whose bones are alike too, is
// drawn again after that whatever this thinks, and stays so while it's in sight.
//
// And whoever is put near the player as a scene comes (Newcomer). At the lift the man who stands there for a picture or more has his bones in some pose of the
// animation's own, not one and the same (filmed 2026-12-21 with the word at 1: nothing was left out), so what he's told by is that he wasn't there: from the arms' space
// going out of play's place till the scene's camera, kComing pictures at most, every skinned draw within kReach of the player's eye is left out unless something was drawn
// within kStep of there before. His rifle too, which hangs from him. A draw already shown in a picture stays in it, so both eyes have the same.
// Two things that rule alone would miss: he may stand there a few pictures before the arms' space goes, so at the places where a scene is known to put someone (kSpots:
// the lift) one of the known men who is new is left out from his first draw, no sign awaited, and what's his with him (everywhere that would take an enemy who comes round
// a corner from the player for 0.4 s; what isn't known to be a man's only for kGlimpse pictures there, till it's seen whether he comes with it);
// and at the lift he has waited at that very place, not posed, since the level was loaded: that isn't "there before" (scenefixes.h: nothing is noted of such a one,
// nor of what is within kWith of him).
//
// Header only and pure: tools/scenefixtest.cpp runs it.

#include <cmath>
#include <cstdint>
#include <cstring>

namespace unposed {

constexpr int kDefault = 1;  // (filmed 2026-12-22 10:31, build 52: the lift's attacker in no picture of the second before his scene, whole in it; 0.01 to 0.11 ms a picture)

constexpr int kPalette = 85;        // matrices in a bones' upload (4096 bytes)
constexpr int kFew = 6, kMany = 24; // alike from the first on: a known mesh's (or all it has, with fewer), and any other's
constexpr float kReach = 6.0f;      // metres to the side of the player's eye
constexpr float kFeetLeast = 0.6f, kFeetMost = 2.8f;  // the eye over his feet
constexpr uint32_t kMost = 30, kMostUnknown = 8;      // pictures left out from the first
constexpr int kBody = 12;           // bones of a known body's draw
constexpr uint32_t kComing = 30;    // pictures a newcomer is left out for at the most
constexpr float kStep = 1.0f;       // metres: the same one still
constexpr float kNote = 9.0f;       // ... what's drawn within this of the eye is noted: only walked up to, it's there already by kReach
constexpr uint32_t kGlimpse = 3;    // pictures
constexpr float kWith = 1.5f;       // ... of one who waits not posed: what's his
constexpr float kParts = 2.5f;      // ... of one who's there and shown: another part of him, or where his hand's or his rifle's draw took his place (each a metre up in its own mesh)
constexpr uint32_t kForget = 72;    // not drawn for this many: another time
// (Known by his numbers alone, he was looked for anywhere at first. Other things have those numbers: from 12-17 to 12-23 the logs of 47 games had some, 445 times in all, 133 of them in the owner's own two
// evenings (each line counted once), a vehicle's or a man's far LOD 40 to 150 m off with 9, 21 or 60 bones alike, each gone from the picture for 0.4 s as it came into view. None was he.)

struct Known {
    uint32_t count, start;
    int bones;
    const char* what;
};
// What the level's enemies without a gas mask are dressed in, as the attacker by the lift is (characters/soldiers/customizations/terr_smg_nogasmask, in the game's
// files): one of three upper bodies, one of two lower ones, the balaclava and a scarf; and the balaclava with the mask, the others' (terr_smg). Every LOD's
// draws of two bones or more, the depth passes' too.
inline constexpr Known kKnown[] = {
    {6783, 0, 32, "upper body 1"}, {6870, 6783, 44, "upper body 1"}, {1209, 13653, 9, "upper body 1"}, {11754, 14862, 53, "upper body 1"}, {3108, 26616, 20, "upper body 1"},
    {5451, 0, 53, "upper body 1"}, {1476, 5451, 20, "upper body 1"}, {5451, 6927, 53, "upper body 1"}, {1476, 12378, 20, "upper body 1"},
    {2259, 0, 53, "upper body 1"}, {798, 2259, 21, "upper body 1"}, {2259, 3057, 53, "upper body 1"}, {798, 5316, 21, "upper body 1"},
    {528, 0, 36, "upper body 1"}, {528, 528, 36, "upper body 1"},
    {5817, 0, 17, "lower body 1"}, {5817, 5817, 17, "lower body 1"},
    {2895, 0, 14, "lower body 1"}, {2895, 2895, 14, "lower body 1"},
    {1449, 0, 14, "lower body 1"}, {1449, 1449, 14, "lower body 1"},
    {324, 0, 12, "lower body 1"}, {324, 324, 12, "lower body 1"},
    {6636, 0, 54, "upper body 2"}, {3702, 6636, 41, "upper body 2"}, {6636, 10338, 54, "upper body 2"}, {3702, 16974, 41, "upper body 2"},
    {4143, 0, 56, "upper body 2"}, {915, 4143, 38, "upper body 2"}, {4143, 5058, 56, "upper body 2"}, {915, 9201, 38, "upper body 2"},
    {3219, 0, 55, "upper body 2"}, {864, 3219, 40, "upper body 2"}, {3219, 4083, 55, "upper body 2"}, {864, 7302, 40, "upper body 2"},
    {918, 0, 43, "upper body 2"}, {918, 918, 43, "upper body 2"},
    {4854, 0, 21, "upper body 3"}, {7152, 4854, 57, "upper body 3"}, {2016, 12006, 10, "upper body 3"}, {9753, 14022, 53, "upper body 3"}, {4269, 23775, 44, "upper body 3"},
    {852, 0, 10, "upper body 3"}, {3288, 852, 56, "upper body 3"}, {2529, 4140, 19, "upper body 3"}, {4818, 6669, 52, "upper body 3"}, {1851, 11487, 43, "upper body 3"},
    {30, 0, 6, "upper body 3"}, {42, 30, 17, "upper body 3"}, {348, 72, 10, "upper body 3"}, {1992, 420, 57, "upper body 3"}, {960, 2412, 19, "upper body 3"}, {2295, 3372, 53, "upper body 3"}, {1077, 5667, 40, "upper body 3"},
    {132, 0, 10, "upper body 3"}, {264, 132, 44, "upper body 3"}, {276, 396, 20, "upper body 3"}, {672, 672, 53, "upper body 3"},
    {6636, 6636, 17, "lower body 2"},
    {3639, 0, 17, "lower body 2"}, {3639, 3639, 17, "lower body 2"},
    {2055, 0, 17, "lower body 2"}, {2055, 2055, 17, "lower body 2"},
    {366, 0, 17, "lower body 2"}, {366, 366, 17, "lower body 2"},
    {4428, 0, 8, "balaclava"}, {5868, 5868, 8, "balaclava"},
    {1482, 486, 8, "balaclava"}, {1968, 1968, 8, "balaclava"},
    {675, 0, 8, "balaclava"}, {675, 675, 8, "balaclava"},
    {252, 0, 8, "balaclava"}, {252, 252, 8, "balaclava"},
    {5292, 0, 8, "balaclava and mask"}, {10548, 10668, 8, "balaclava and mask"},
    {1494, 201, 8, "balaclava and mask"}, {3147, 3348, 8, "balaclava and mask"},
    {1518, 1518, 8, "balaclava and mask"},
    {555, 555, 8, "balaclava and mask"},
    {1110, 0, 6, "scarf"}, {1110, 1110, 6, "scarf"},
    {507, 0, 6, "scarf"}, {507, 507, 6, "scarf"},
    {333, 0, 4, "scarf"}, {333, 333, 4, "scarf"},
    {174, 0, 4, "scarf"}, {174, 174, 4, "scarf"},
};

inline const Known* KnownOf(uint32_t count, uint32_t start) {
    for (const Known& k : kKnown)
        if (k.count == count && k.start == start)
            return &k;
    return nullptr;
}

// A bones' upload as it came: its first matrix, and how many from the first on are the same one (0: the first isn't a plain place and turn).
struct Look {
    int alike = 0;
    float at[12] = {};
};
inline bool Same(const float* a, const float* b) {
    for (int i = 0; i < 12; ++i)
        if (!(std::fabs(a[i] - b[i]) <= (i % 4 == 3 ? 2e-3f : 2e-4f)))
            return false;
    return true;
}
inline Look LookAt(const float* palette, int matrices = kPalette) {
    Look l;
    for (int r = 0; r < 3; ++r) {
        const float* m = palette + 4 * r;
        const float n = m[0] * m[0] + m[1] * m[1] + m[2] * m[2];
        if (!(std::fabs(n - 1.0f) < 4e-3f) || !(std::fabs(m[3]) < 1e6f))
            return l;
    }
    l.alike = 1;
    while (l.alike < matrices && Same(palette, palette + 12 * l.alike))
        ++l.alike;
    std::memcpy(l.at, palette, sizeof(l.at));
    return l;
}
// Standing up: the mesh's own up (its y) is the world's.
inline bool Upright(const float* m) { return m[5] > 0.999f; }
// The part of a man a known draw is: 0 upper body, 1 lower body, 2 the head's, 3 the scarf.
inline int PartOf(const Known& k) { return k.what[0] == 'u' ? 0 : k.what[0] == 'l' ? 1 : k.what[0] == 'b' ? 2 : 3; }
// A known mesh's draw with the bones of one not posed, standing.
inline const Known* NotPosed(const Look& look, uint32_t count, uint32_t start) {
    if (look.alike < 2 || !Upright(look.at))
        return nullptr;
    const Known* k = KnownOf(count, start);
    return k && k->bones >= 2 && look.alike >= (k->bones < kFew ? k->bones : kFew) ? k : nullptr;  // (one bone: always alike)
}
inline bool Near(const float* m, const float* eye) {
    const float x = m[3] - eye[0], z = m[11] - eye[2], up = eye[1] - m[7];
    return x * x + z * z < kReach * kReach && up > kFeetLeast && up < kFeetMost;
}

struct Man {
    bool on = false;
    float at[12] = {};
    uint32_t first = 0, last = 0;
    uint32_t most = 0;
    uint32_t count = 0, start = 0;  // the draw he was told by
    int alike = 0;
    const Known* known = nullptr;
    bool part[4] = {};              // a known part's draw (PartOf) had every bone the same ...
    uint32_t partAt[4] = {};        // ... last in this picture
    bool given = false;             // kMost over: drawn
    uint32_t toldAt = 0;            // the picture + 1 in which it was told whether he's drawn, once for all his draws of it: both eyes alike
    bool drawn = false;
};
constexpr int kMen = 8;
struct State {
    Man men[kMen];
};

struct Draw {
    uint32_t count = 0, start = 0;
    uint32_t picture = 0;
    bool coming = false;           // a scene on its way or just begun
    const float* eye = nullptr;    // the player's eye in the world (null: not known)
    int level = 1;
    bool his = true;               // where the lift's attacker can be: else his numbers say nothing
};
struct Out {
    bool hide = false;
    const Man* man = nullptr;      // whose draw it is
    const Man* began = nullptr;    // a man first left out by this draw
    const Man* given = nullptr;    // ... drawn again from this one, too long at rest
};

inline bool Lately(const Man& m, uint32_t picture) { return m.on && picture - m.last <= kForget; }
// Anyone being told now: else a draw whose bones say nothing by themselves needs no asking.
inline bool Any(const State& s, uint32_t picture) {
    for (const Man& m : s.men)
        if (Lately(m, picture))
            return true;
    return false;
}

inline Out Judge(State& s, const Look& look, const Draw& d) {
    Out o;
    if (look.alike < 1)
        return o;
    Man* m = nullptr;
    for (Man& one : s.men)
        if (Lately(one, d.picture) && Same(one.at, look.at))
            m = &one;
    if (!m) {
        const Known* known = d.his ? NotPosed(look, d.count, d.start) : nullptr;
        const bool his = known != nullptr;
        const bool someone = !his && (d.coming || d.level >= 2) && look.alike >= kMany && d.eye && Upright(look.at) && Near(look.at, d.eye);
        if (!his && !someone)
            return o;
        // The place used longest ago.
        for (Man& one : s.men)
            if (!m || !Lately(one, d.picture) || (Lately(*m, d.picture) && d.picture - one.last > d.picture - m->last)) {
                m = &one;
                if (!Lately(one, d.picture))
                    break;
            }
        *m = Man{};
        m->on = true;
        std::memcpy(m->at, look.at, sizeof(m->at));
        m->first = d.picture;
        m->most = his ? kMost : kMostUnknown;
        m->count = d.count, m->start = d.start, m->alike = look.alike, m->known = his ? known : nullptr;
        o.began = m;
    }
    m->last = d.picture;
    o.man = m;
    if (const Known* k = NotPosed(look, d.count, d.start); k && look.alike >= k->bones && (PartOf(*k) >= 2 || k->bones >= kBody))
        m->part[PartOf(*k)] = true, m->partAt[PartOf(*k)] = d.picture;
    bool has[4];
    for (int i = 0; i < 4; ++i)
        has[i] = m->part[i] && d.picture - m->partAt[i] <= 3u;
    const bool whole = (has[0] || has[1]) && has[0] + has[1] + has[2] + has[3] >= 2;
    if (m->toldAt != d.picture + 1) {
        m->toldAt = d.picture + 1;
        m->drawn = d.picture - m->first >= m->most && !whole;
        if (m->drawn && !m->given)
            o.given = m;
        m->given = m->given || m->drawn;
    }
    o.hide = !m->drawn;
    return o;
}

// ---- One answer a picture ----
// Each eye draws a part once a pass, and what its answer hangs on can change on the way: a scene's camera comes, a later draw of him tells who he is, his pictures are over. A part was gone from one
// eye alone then (the owner's evening of 2026-12-22: 22 pictures in two hours). So a picture's first answer for a draw holds for it in all of that picture.
struct Answer {
    uint32_t at = 0;             // the picture + 1
    uint32_t count = 0, start = 0;
    float place[3] = {};         // its first bone's
    bool left = false;
};
constexpr int kAnswers = 256;    // (a power of two; some 20 to 60 draws a picture are asked about)
struct Book {
    Answer answers[kAnswers];
};
inline uint32_t SlotOf(uint32_t count, uint32_t start) {
    const uint32_t h = (count * 2654435761u) ^ (start * 2246822519u);
    return h ^ (h >> 15);
}
// known: answered already in this picture (its answer stands); else the place to write it into.
inline Answer& AnswerOf(Book& b, uint32_t picture, uint32_t count, uint32_t start, const Look& look, bool& known) {
    known = false;
    const uint32_t slot = SlotOf(count, start);
    Answer* a = nullptr;
    for (uint32_t i = 0; i < 16; ++i) {
        a = &b.answers[(slot + i) & (kAnswers - 1)];
        if (a->at != picture + 1)
            break;
        if (a->count == count && a->start == start && std::fabs(a->place[0] - look.at[3]) < 0.01f && std::fabs(a->place[1] - look.at[7]) < 0.01f && std::fabs(a->place[2] - look.at[11]) < 0.01f) {
            known = true;
            return *a;
        }
    }
    a->at = picture + 1, a->count = count, a->start = start, a->left = false;
    a->place[0] = look.at[3], a->place[1] = look.at[7], a->place[2] = look.at[11];
    return *a;
}

// ---- Whoever is put near the player as a scene comes ----
// Where a draw is, by its first bone: that bone's place for a point a metre up in the mesh, in a soldier wherever his pose has it.
inline void PlaceOf(const float* bone, float* at) {
    for (int i = 0; i < 3; ++i)
        at[i] = bone[4 * i + 1] + bone[4 * i + 3];
}
inline bool Beside(const float* at, const float* eye, float reach = kReach) {
    const float x = at[0] - eye[0], y = at[1] - eye[1], z = at[2] - eye[2];
    return x * x + z * z < reach * reach && y > -3.0f && y < 1.5f;
}
inline bool Within(const float* a, const float* b, float reach) {
    float d = 0.0f;
    for (int i = 0; i < 3; ++i)
        d += (a[i] - b[i]) * (a[i] - b[i]);
    return d < reach * reach;
}
// The places where a scene is known to put someone before the player (the world's: his feet), and how far from there he may be. Comrades' lift, whose attacker waits in
// it at (-176.6 5.8 30.7); the scene's camera comes at (-179.7 7.4 30.8) (the game, 2026-12-21).
inline constexpr float kSpots[][3] = {{-176.6f, 5.8f, 30.7f}};
constexpr float kSpotReach = 3.0f;
inline bool AtSpot(const float* at) {
    for (const float* s : kSpots) {
        const float x = at[0] - s[0], y = at[1] - (s[1] + 1.0f), z = at[2] - s[2];
        if (x * x + z * z < kSpotReach * kSpotReach && std::fabs(y) < 2.0f)
            return true;
    }
    return false;
}
// The player himself at one of those places, his eye within kSpotYou of it. What the scene makes there isn't made at the place itself: Comrades' attacker comes into being
// beside the player (0.6 m to his left), slides past before him (1.4 m ahead, arms spread, 0.3 to 0.45 m a picture) and into the lift, from a picture or three before the arms'
// space goes to ten before the camera (filmed 2026-12-22, 08:08:08.6, with the rule by his own place at work: whole in both eyes for an eighth of a second, his hand at the
// right edge till the camera). By his own place he was somebody who had been there. So with the player at such a place one of the known men who is new within kNote is left out
// from his first draw wherever that is, and from the arms' space's going till the camera every known man is, there before or not (Coming::all).
constexpr float kSpotYou = 6.0f, kSpotLeft = 30.0f;  // (farther than kSpotLeft: he has gone on, or it's another load)
inline bool YouAtSpot(const float* eye, float within = kSpotYou) {
    for (const float* s : kSpots) {
        const float x = eye[0] - s[0], up = eye[1] - s[1], z = eye[2] - s[2];
        if (x * x + z * z < within * within && (within > kSpotYou || (up > 0.3f && up < 3.0f)))
            return true;
    }
    return false;
}
struct Place {
    bool on = false;
    float at[3] = {};
    uint32_t born = 0, last = 0;  // pictures first and last drawn in
    uint32_t shown = 0;           // ... last drawn and not left out
    bool everShown = false;
    bool known = false;           // a known man's (KnownOf)
};
constexpr int kPlaces = 64;
struct Neighbours {
    Place places[kPlaces];
};
struct Coming {
    bool open = false;    // the arms' space out of play's place, no scripted camera yet
    uint32_t from = 0;    // ... from this picture
    bool all = false;     // ... the player at one of kSpots: a known man's draw, whether he was there before or not
};
// A skinned draw at that place (PlaceOf, Beside the eye) in this picture. first: a newcomer left out for the first time. unasked: a newcomer is left out
// for so many pictures with no scene on its way (kSpots). known: a known man's draw: nothing else that was there before him is taken for him. True: left out.
inline bool Newcomer(Neighbours& n, const float* at, uint32_t picture, const Coming& c, bool& first, uint32_t unasked = 0, bool known = false) {
    first = false;
    const bool open = c.open && picture - c.from < kComing;
    Place* p = nullptr;
    Place* spare = &n.places[0];
    float best = kStep * kStep;
    for (Place& one : n.places) {
        const bool here = one.on && picture - one.last <= kForget;
        if (!here || (spare->on && picture - spare->last <= kForget && picture - one.last > picture - spare->last))
            spare = &one;
        if (!here || (known && !one.known))
            continue;
        float d = 0.0f;
        for (int i = 0; i < 3; ++i)
            d += (one.at[i] - at[i]) * (one.at[i] - at[i]);
        // (The oldest of those as near: what was there before the scene stays there whoever comes beside it.)
        if (d < kStep * kStep && (!p || one.born < p->born || (one.born == p->born && d < best)))
            p = &one, best = d;
    }
    if (!p) {
        // One of a known man's draws, and a known man is there already and shown, within kParts of it: as old as he is. Each draw has a first bone of its own, and what comes near his
        // place takes it along (his hand's draw, his rifle's): the metro's attacker stood without his balaclava and scarf for one to five pictures as his fight began (three films of
        // 2026-12-22). Not at one of kSpots: there every known man is left out.
        uint32_t born = picture;
        if (known && !c.all && !unasked)
            for (const Place& one : n.places)
                if (one.on && one.known && one.everShown && picture - one.shown <= 2u && static_cast<int32_t>(one.born - born) < 0 && Within(one.at, at, kParts))
                    born = one.born;
        p = spare;
        *p = Place{};
        p->on = true;
        p->born = born;
        p->known = known;
        first = born == picture && (open || unasked);
    }
    for (int i = 0; i < 3; ++i)
        p->at[i] = at[i];
    p->last = picture;
    // (Born a picture before the arms' space went at the most: the world is drawn before the arms are.)
    if (open && ((known && c.all) || static_cast<int32_t>(p->born - c.from) >= -1) && !(p->everShown && p->shown == picture))
        return true;
    if (!p->everShown && picture - p->born < unasked)
        return true;
    p->everShown = true, p->shown = picture;
    first = false;
    return false;
}

}  // namespace unposed
