#pragma once
// The thrown knife against the men, at run time: part of stabkillrun.cpp (knifethrown.inl), called from hands.cpp (knifefreerun.inl).
#include <cstdint>

#include "knifethrown.h"

namespace stabkillrun {

struct ThrownHit {
    enum What { kNothing, kIn, kKnock } what = kNothing;
    float share = 1.0f;
    knifethrown::Met met;
};
// The frame's thread; places in the world. The knife's way this frame (was -> pose) against the men about it. kIn: it's in an enemy (out: where it stays) and his kill is asked for. from: where it was let
// go of; wall: what's known to be on its way. The men about are listed each 60 ms, the near ones' joints read each frame.
ThrownHit ThrownStep(const float* was, const float* pose, float dt, const float* from, const knifefree::Face& wall, uint64_t now, float* out);
// In a man: where it is now (null), or why it falls out of him.
const char* ThrownHeld(uint64_t now, float* pose);
// Let go of there (the world) with its blade in the man stabbed a moment ago: it's in him from now on, ThrownHeld says where. False: it's in nobody.
bool ThrownLeft(uint64_t now, const float* pose);
void ThrownOver();                 // taken out of him, or back in its sheath
void ThrownPending(uint64_t now);  // whoever is dying of it still, with the knife elsewhere
// The nearest man within so many metres, the middle of his chest (knifefreetest 2).
bool ThrownNearest(const float* from, float metres, float* at);

}  // namespace stabkillrun
