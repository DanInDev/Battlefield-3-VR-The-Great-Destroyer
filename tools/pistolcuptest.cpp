// A held sidearm cupped by the off hand (src/pistolcup.h, issue #90) without the game. Each check prints PASS or FAIL; the exit code is the
// number failed.
//   1  taking hold: the off grip squeezed fresh with the wrists 10 cm apart (controllers touching; the rifle's rule wanted the hands more than
//      10 cm apart) takes the cup; 15 cm still; 20 cm, a squeeze begun elsewhere, a magazine in the hand, a half squeeze, or a
//      primary in the other hand never
//   2  keeping and letting go: held while squeezed past the take level and down to 0.4 whatever the hands do (the wrists 40 cm apart in a
//      kick); let go under 0.4, or once the gun isn't a sidearm (put away, switched)
// Usage: pistolcuptest

#include <cstdarg>
#include <cstdio>

#include "../src/pistolcup.h"

namespace {

int g_counted = 0, g_failed = 0;

void Check(bool ok, const char* what, ...) {
    ++g_counted;
    if (!ok)
        ++g_failed;
    char text[300];
    va_list args;
    va_start(args, what);
    std::vsnprintf(text, sizeof(text), what, args);
    va_end(args);
    printf("  %s  %s\n", ok ? "PASS" : "FAIL", text);
}

using pistolcup::In;
using pistolcup::Next;
using pistolcup::Step;

In Cupped(float wrists) {
    In in;
    in.sidearm = true;
    in.squeeze = 0.9f;
    in.fresh = true;
    in.wrists = wrists;
    return in;
}

void Taking() {
    printf("1  taking hold\n");
    Check(Next(false, Cupped(0.10f)) == Step::kTake, "squeezed fresh, the wrists 10 cm apart: the cup taken");
    Check(Next(false, Cupped(0.15f)) == Step::kTake, "15 cm: taken");
    Check(Next(false, Cupped(0.20f)) == Step::kNone, "20 cm: not");
    In in = Cupped(0.10f);
    in.fresh = false;
    Check(Next(false, in) == Step::kNone, "a squeeze begun elsewhere (not fresh): not");
    in = Cupped(0.10f);
    in.carrying = true;
    Check(Next(false, in) == Step::kNone, "a magazine in the off hand: not");
    in = Cupped(0.10f);
    in.squeeze = 0.5f;
    Check(Next(false, in) == Step::kNone, "half a squeeze: not");
    in = Cupped(0.10f);
    in.sidearm = false;
    Check(Next(false, in) == Step::kNone, "a primary in the other hand: not (the handguard's rule is its)");
}

void Keeping() {
    printf("2  keeping and letting go\n");
    In in = Cupped(0.40f);
    Check(Next(true, in) == Step::kKeep, "squeezed, the wrists 40 cm apart (a kick, a stretch): kept");
    in.squeeze = 0.45f;
    Check(Next(true, in) == Step::kKeep, "the grip eased to 0.45: kept");
    in.squeeze = 0.35f;
    Check(Next(true, in) == Step::kLetGo, "the grip under 0.4: let go");
    in = Cupped(0.10f);
    in.sidearm = false;
    Check(Next(true, in) == Step::kLetGo, "the pistol put away or switched: let go");
}

}  // namespace

int main() {
    Taking();
    Keeping();
    printf("%d of %d passed\n", g_counted - g_failed, g_counted);
    return g_failed;
}
