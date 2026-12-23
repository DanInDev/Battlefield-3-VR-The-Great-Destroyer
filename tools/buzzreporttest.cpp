// When the launch report says the controllers won't vibrate (src/buzzreport.h, #17). Each check prints PASS or FAIL; the exit code is the number failed.
//   1  a pulse taken, and one with nobody in the headset (a success of its own kind), say nothing
//   2  a pulse refused says so
//   3  the session or the runtime gone says nothing here
//   4  the words: one %s, each runtime's own way out
// Usage: buzzreporttest

#include <cstdio>
#include <cstring>

#include "../src/buzzreport.h"

static int g_failed = 0;
static void Check(bool ok, const char* name) {
    if (!ok)
        ++g_failed;
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", name);
}

int main() {
    using buzzreport::WontBuzz;
    Check(!WontBuzz(XR_SUCCESS) && !WontBuzz(XR_SESSION_NOT_FOCUSED) && !WontBuzz(XR_SESSION_LOSS_PENDING), "1: a pulse taken, or not focused: nothing said");
    Check(WontBuzz(XR_ERROR_RUNTIME_FAILURE) && WontBuzz(XR_ERROR_ACTIONSET_NOT_ATTACHED) && WontBuzz(XR_ERROR_ACTION_TYPE_MISMATCH) &&
              WontBuzz(XR_ERROR_HANDLE_INVALID),
          "2: a pulse refused: said");
    Check(!WontBuzz(XR_ERROR_SESSION_LOST) && !WontBuzz(XR_ERROR_INSTANCE_LOST) && !WontBuzz(XR_ERROR_SESSION_NOT_RUNNING), "3: the session or the runtime gone: not here");
    bool words = true;
    for (int i = 0; i < 2; ++i) {
        const bool vdxr = i == 1;
        const char* const w = buzzreport::Words(vdxr);
        const char* const first = std::strchr(w, '%');
        words = words && first && first[1] == 's' && !std::strchr(first + 1, '%') && (std::strstr(w, "VDXR") != nullptr) == vdxr;
    }
    Check(words, "4: the words: one name in each, Virtual Desktop's only on its own runtime");
    std::printf("buzzreporttest: %d failed\n", g_failed);
    return g_failed;
}
