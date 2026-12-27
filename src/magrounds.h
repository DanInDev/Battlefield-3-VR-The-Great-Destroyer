#pragma once
// Magazines keep their own rounds (weapon.txt "magrounds 1"; the owner's list, mechanic 18: "a half magazine stays half"). Pure, header only
// (tools/gundetailtest.cpp); ammo.cpp has one Belt a gun and the one magazine out of it, and hands.cpp tells it what a hand did.
//
// The game's own two numbers stay the truth: the rounds loaded and the spare ones (ammo.cpp's head). A magazine out of the gun has its rounds in the
// game's SPARE count, exactly as before this word, so a save, a death, a checkpoint, a swap or a crash with one in the hand loses nothing and adds
// nothing, and the HUD needs nothing. What is kept here is only how that spare count is made up: which of it is in the hand's magazine, and which in
// part-used ones put back at the belly. So the only writes are the two there always were (a magazine out: its rounds to the spare ones; one in: rounds
// from the spare ones), and loaded + spare is the same before and after each.
//   - Out by hand: that magazine is in the hand with the rounds it had. Pushed back in, those same rounds: a half magazine stays half.
//   - From the belly: a full one while the rounds not in part-used ones make one; else the fullest there is (a part-used one, or what's left over).
//   - Put back at the belly: a part-used one is kept as it is (8 at most; a ninth's rounds go loose). An empty one, or a full one, needs no keeping.
//   - Let go of, knocked out, dropped by the button: its rounds are loose at the belly again, as before this word. (That a dropped one's rounds lie with it
//     and are lost is the owner's to decide: docs/research/gun-details.md.)
//   - The game's own reload, a new life, a swap, spare rounds given (a crate, a script, god mode): the part-used ones forgotten, their rounds loose: the
//     belly has as many full magazines as its count makes, as the game has it.
// The round the gun keeps with its magazine out (pickrules::StaysAtEject) is the gun's, never the magazine's.

#include <algorithm>
#include <cstdint>

namespace magrounds {

constexpr bool kOnByDefault = false;  // off till it has been tried in the headset
constexpr int kMostPartials = 8;

// One gun's part-used magazines at the belly. Their rounds are all in the gun's spare count.
struct Belt {
    int partial[kMostPartials] = {};
    int partials = 0;
    int spareSeen = -1;  // the spare count as last left (-1: not yet): one changed since is the game's doing
};

inline int InPartials(const Belt& b) {
    int sum = 0;
    for (int i = 0; i < b.partials; ++i)
        sum += b.partial[i];
    return sum;
}

inline void Forget(Belt& b) {
    b.partials = 0;
}

inline void RemoveAt(Belt& b, int i) {
    for (int k = i; k + 1 < b.partials; ++k)
        b.partial[k] = b.partial[k + 1];
    --b.partials;
}

// The spare count this frame. More of it than was left: rounds given, the part-used ones forgotten. Less, and fewer than they and the
// hand's magazine (inHand) hold: the emptiest of them go till the rest fit.
enum class Seen : int { kNone = 0, kGiven = 1, kFewer = 2 };
inline Seen See(Belt& b, int spare, int inHand = 0) {
    const int was = b.spareSeen;
    b.spareSeen = spare;
    if (!b.partials)
        return Seen::kNone;
    if (was >= 0 && spare > was) {
        Forget(b);
        return Seen::kGiven;
    }
    Seen seen = Seen::kNone;
    while (b.partials && InPartials(b) + inHand > spare) {
        RemoveAt(b, static_cast<int>(std::min_element(b.partial, b.partial + b.partials) - b.partial));
        seen = Seen::kFewer;
    }
    return seen;
}

// A magazine taken at the belly: how many rounds are in it (0: no spare rounds).
struct Taken {
    int rounds = 0;
    bool partUsed = false;  // one put back before, as it was
};
inline Taken Take(Belt& b, int spare, int capacity) {
    Taken t;
    if (spare <= 0 || capacity <= 0)
        return t;
    const int loose = std::max(0, spare - InPartials(b));
    if (loose >= capacity) {
        t.rounds = capacity;
        return t;
    }
    const int best = b.partials ? static_cast<int>(std::max_element(b.partial, b.partial + b.partials) - b.partial) : -1;
    if (best >= 0 && b.partial[best] >= loose) {
        t.rounds = std::min(b.partial[best], spare);
        t.partUsed = true;
        RemoveAt(b, best);
    } else {
        t.rounds = loose;
    }
    return t;
}

// A magazine put back at the belly: kept as it is if it's part used. False: nothing to keep (empty, full), or no room (its rounds are loose).
inline bool PutBack(Belt& b, int spare, int capacity, int rounds) {
    rounds = std::min(rounds, spare - InPartials(b));
    if (rounds <= 0 || rounds >= capacity || b.partials >= kMostPartials)
        return false;
    b.partial[b.partials++] = rounds;
    return true;
}

// The one magazine out of its gun and in a hand (one well, one magazine at a time): of which gun (its firing state), and its rounds. -1: none known.
struct InHand {
    uint64_t gun = 0;
    int rounds = -1;
};
inline int RoundsOf(const InHand& h, uint64_t gun) {
    return h.gun == gun && gun ? h.rounds : -1;
}

// A let-go one caught in the air (tosscatch.h): the rounds it had, no more than are loose at the belly now (let go of, they went there).
inline int Caught(const Belt& b, int spare, int rounds) {
    return std::min(std::max(0, rounds), std::max(0, spare - InPartials(b)));
}

// A magazine pushed home: the rounds that go from the spare count into the gun. The hand's own, whatever they are (never more than the spare count has);
// none known (a script's, the word just switched on): one from the belly now.
inline int Seat(Belt& b, InHand& h, uint64_t gun, int spare, int capacity) {
    const int own = RoundsOf(h, gun);
    h = InHand{};
    if (own >= 0)
        return std::min(own, std::max(0, spare));
    return Take(b, spare, capacity).rounds;
}

}  // namespace magrounds
