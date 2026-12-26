#pragma once
// Between the game's thread, which asks whether anything is drawn where a ray met something (src/ground.cpp, by seenplaces.h's rule), and the drawing thread, which looks
// (src/seenplacesrun.cpp): what's asked, what's back, what's to be said. Neither waits for the other: a lock not free is let go by, the next frame's soon enough.
// No game calls and no Direct3D: ground.cpp's own test takes it as it is.

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <mutex>

#include "seenplaces.h"

namespace seenplaces {

struct Asked {
    Patch patch[kPatches];
    int n = 0;
    uint32_t serial = 0;
};
struct Looked {  // an eye's answer
    Asked asked;
    Count count[kPatches][kPatch * kPatch];
    int world = 0, any = 0;  // of kWorldOf places all over the picture: where something's drawn near; where anything is
};
struct Said {
    uint32_t serial = 0;  // each plane let through (or held for what's behind it) for the first time
    char name[96] = {};
    int material = -1;
    float at[3] = {}, normal[3] = {}, behind = 0.0f;
    bool group = false, lowered = false;  // lowered: a floor, taken as low as what's drawn
};

struct Desk {
    std::atomic<bool> on{kOnByDefault}, log{false};
    std::atomic<bool> walls{true};  // weapon.txt "unseenwalls" (ground.cpp): 0 takes this rule off with it
    std::atomic<unsigned long long> askedAt{0};  // when the game's thread last asked (ms): a while without, and nothing's looked at
    std::atomic<bool> forget{false};
    std::mutex mutex;
    Asked asked;                // the newest
    static constexpr int kBacks = 4;
    Looked back[kBacks];
    int backs = 0;
    Open open[kOpens];          // where rays are let through
    int opens = 0;
    uint32_t lost = 0;          // answers with no room
    Said said, held;
    Told told;
    bool On() const { return on.load(std::memory_order_relaxed) && walls.load(std::memory_order_relaxed); }
};
inline Desk& TheDesk() {
    static Desk s_desk;
    return s_desk;
}

// Whether rays are let through within `radius` of a place, nothing being drawn there. One thread's (hands::Update's).
inline bool OpenNear(const float* x, float radius) {
    static Open s_open[kOpens];
    static int s_opens = 0;
    Desk& d = TheDesk();
    if (!d.On())
        return false;
    if (std::unique_lock lock(d.mutex, std::try_to_lock); lock)
        s_opens = d.opens, std::copy_n(d.open, d.opens, s_open);
    for (int i = 0; i < s_opens; ++i)
        if (NearOpen(s_open[i], x, radius))
            return true;
    return false;
}

// The game's thread's side.
class Side {
public:
    // A ray's hit on a mesh of the level: whether it may go on, nothing being drawn there (then Passed or Held). name(char(&)[96]): the thing's own name, "" not known;
    // false: it couldn't be asked now.
    template <class Name>
    bool Passes(uint32_t entity, bool group, int material, int sort, const float* point, const float* normal, const float* way, unsigned long long now, const Name& name, float& behind,
                bool* sure = nullptr) {
        behind = FLT_MAX;
        if (!TheDesk().On() || SeeThrough(material, sort) || !(Dot(normal, way) < 0.0f))
            return false;
        if (!board_.Passes(entity, point, normal, now, [&] {
                char(&text)[96] = names_[board_.Last()];
                text[0] = 0;
                return !name(text) ? 0 : Kept(text, material) ? -1 : 1;
            }, behind, sure))
            return false;
        met_.material = material, met_.group = group, met_.behind = behind;
        std::memcpy(met_.at, point, sizeof(met_.at)), std::memcpy(met_.normal, normal, sizeof(met_.normal));
        return true;
    }
    bool Open(uint32_t entity, const float* point, const float* normal, float& behind, bool& sure) const { return TheDesk().On() && board_.Open(entity, point, normal, behind, sure); }  // (only read)
    void Passed() {
        if (board_.Passed())
            Note(TheDesk().said, false);
    }
    void Held(bool lowered = false) {
        if (board_.Held())
            Note(TheDesk().held, lowered);
    }
    // The fan's cast: what came back is taken in, what it met asked for.
    void Done(unsigned long long now) {
        Desk& d = TheDesk();
        if (d.forget.exchange(false, std::memory_order_relaxed))
            board_.Forget(), passed_ = ~0u;
        if (!d.On())
            return;
        std::unique_lock lock(d.mutex, std::try_to_lock);
        if (!lock)
            return;
        for (int i = 0; i < d.backs; ++i)
            for (int k = 0; k < d.back[i].asked.n; ++k)
                board_.Back(d.back[i].asked.patch[k], d.back[i].count[k], d.back[i].world, d.back[i].any, now);
        const bool looked = d.backs || board_.Tell().passed != passed_;
        d.backs = 0, passed_ = board_.Tell().passed;
        if (looked)
            d.opens = board_.Opens(d.open);
        d.asked.n = board_.Ask(d.asked.patch, now);
        ++d.asked.serial;
        d.told = board_.Tell();
        d.askedAt.store(now, std::memory_order_relaxed);
    }

private:
    void Note(Said& to, bool lowered) {
        std::unique_lock lock(TheDesk().mutex, std::try_to_lock);
        if (!lock)
            return;
        const uint32_t serial = to.serial + 1;
        to = met_;
        to.serial = serial, to.lowered = lowered;
        std::memcpy(to.name, names_[board_.Last()], sizeof(to.name));
    }

    Board board_;
    uint32_t passed_ = 0;
    char names_[kPlanes][96] = {};
    Said met_;
};

}  // namespace seenplaces
