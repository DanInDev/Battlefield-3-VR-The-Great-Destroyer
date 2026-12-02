#pragma once

// A fixed-time check's limit held against how fast this PC runs right now (issue #52), for the tests that time something: a fixed piece of arithmetic
// (the reference) timed just before and just after the check; the check's limit is multiplied by how many times slower the slower of the two ran than it does on this PC idle (never less than once). Load from anything at all (another gate, a build, the game, the bench's
// server) slows the reference with the check, so the check measures the code, not the PC's moment. A check that needs it:
//     const double before = loadscale::Reference();
//     ... the timed work ...
//     const double slower = loadscale::Slower(before, loadscale::Reference());
//     Check(us < 20.0 * slower, "... %.2f us (20 x %.1f)", us, slower);
// Header only, no game.

#include <algorithm>
#include <chrono>

namespace loadscale {

// A piece of the reference on this PC idle, microseconds (measured 2026-12-02, x86 Release, in m320test: see #52's comment). A faster PC simply
// never scales its limits; a slower one scales them by how much slower it is.
constexpr double kIdleMicros = 660.0;

// The reference: 200,000 dependent multiply-adds (nothing to optimise away), thirty times over (some 20 ms, as long as the checks it stands beside: a
// short best-of-three found a quiet slice of a loaded PC and said 1.3 times slower while the check ran 2.8 times slower), its mean a piece, microseconds.
inline double Reference() {
    constexpr int kPieces = 30;
    const auto from = std::chrono::steady_clock::now();
    volatile double x = 1.0;
    for (int piece = 0; piece < kPieces; ++piece)
        for (int i = 0; i < 200000; ++i)
            x = x * 1.0000001 + 1e-9;
    return std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - from).count() / kPieces;
}

// How many times slower than idle the PC ran around the check: the slower of the two references against kIdleMicros, never under 1.
inline double Slower(double before, double after) { return std::max(1.0, std::max(before, after) / kIdleMicros); }

}  // namespace loadscale
