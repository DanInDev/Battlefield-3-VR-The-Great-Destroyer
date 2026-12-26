// leftouttest: what the mod leaves out of the game's draws, told apart by eye (src/leftout.h). Pure: no game, no graphics card.
#include <cstdio>
#include <cstring>
#include <memory>

#include "../src/leftout.h"

namespace {
int g_checks = 0, g_failed = 0;
void Check(const char* name, bool ok, const char* what) {
    ++g_checks;
    g_failed += !ok;
    std::printf("%s %s %s\n", ok ? "ok  " : "FAIL", name, what);
}
}  // namespace

int main() {
    using namespace leftout;
    Check("w1", !Asked("") && !Asked("scopeglare 1\r\n") && Asked("scopeglare 1\r\nleftout 1\r\n") && !Asked("leftout 1\nleftout 0\n") && Asked("leftout 0\nleftout 1"), "the word: off without its line, the last line wins");
    Check("w2", !Asked("leftouts 1\n") && !Asked("myleftout 1\n") && !Taken("leftoutlog 1") && Taken("leftout"), "never another word's");
    auto book = std::make_unique<Book>();
    Event e[4];
    // The smoke of 2026-12-22: a draw of 6 laid back in the left eye and left out in the right, in one picture of nine.
    int said = 0, alone = 0;
    for (uint32_t p = 1; p <= 90; ++p) {
        const bool gap = p % 9 == 0;
        for (int eye = 0; eye < 2; ++eye) {
            const bool out = gap && eye == 1;
            if (out || book->Known(6, 0))
                book->Note('i', 6, 0, 0xff4e399fb9af0057ull, eye, out, "the unposed");
        }
        const int n = book->Picture(p, e, 4);
        said += n;
        if (n == 1 && !e[0].left && e[0].kind.ps == 0xff4e399fb9af0057ull && !std::strcmp(e[0].kind.at, "the unposed"))
            ++alone;
    }
    Kind k;
    Check("a1", book->Count() == 1 && book->Get(0, k) && k.outAll[kRight] == 10 && k.outAll[kLeft] == 0, "every gap counted, in its own eye");
    // (The first gap's left eye was drawn before the kind was known: asked for once in the right alone, so that picture isn't told as one eye alone; the nine after it are.)
    Check("a2", k.alone == 9 && k.aloneLast == 90 && said == kAloneSaid && alone == kAloneSaid, "... told as one eye alone, the first four in lines, all counted");
    // His arms after a scene: left out in both eyes, never one eye alone.
    for (uint32_t p = 100; p < 110; ++p) {
        for (int eye = 0; eye < 2; ++eye)
            book->Note('i', 17676, 4242, 7, eye, true, "his arms");
        Check("b1", book->Picture(p, e, 4) == 0, "left out in both eyes: no line");
    }
    // A shadow's pass, asked for once a picture before the left eye's: never taken for one eye alone.
    book->Note('i', 17676, 4242, 0, kLeft, true, "his arms");
    Check("b2", book->Picture(110, e, 4) == 0, "asked for in one eye's time alone (a shadow's pass): no line");
    // The window's draws: their own place.
    book->Note('i', 54, 0, 9, 7, true, "the HUD");
    Check("b3", book->Get(book->Count() - 1, k) && k.outAll[kAfter] == 1 && book->Picture(111, e, 4) == 0, "a piece of the HUD on the window: neither eye's");
    int fresh = 0;
    while (book->NextNew(k))
        ++fresh;
    Check("c1", fresh == book->Count() && fresh == 4 && !book->NextNew(k), "each kind told once");
    Check("c2", book->Note('d', 6, 0, 1, 0, false, nullptr) && book->Count() == 4, "another draw of the same indexes that was drawn: not in the book");
    bool full = true;
    for (uint32_t i = 0; i < kMost + 5; ++i)
        full = book->Note('I', 1000 + i, i, i, 0, true, "many");
    Check("c3", !full && book->Count() == kMost, "full: no more, and said");
    book->Clear();
    Check("c4", book->Count() == 0 && !book->Known(6, 0) && !book->Known(17676, 4242), "cleared");
    Sent(), Sent();
    At("here");
    Check("d1", t_sent == 2 && !std::strcmp(t_at, "here"), "a draw's own count and place, on its thread");
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed;
}
