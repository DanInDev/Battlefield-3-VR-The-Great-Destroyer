// The draws near the eyes in a scripted picture (src/drawsnear.h, weapon.txt "drawsnear", as skin.cpp's NearDraw runs it) without the game. Each check prints PASS,
// FAIL or SKIP with its numbers; the exit code is the number failed.
//   n1  the word: off with no line and with 0, 2.5 m with 1, the metres said, too many or none at all; inside another word it isn't one; said when it changes
//   n2  how near: the nearest of a block's bones, entries of nothing passed over, a block of nothing nowhere
//   n3  the lines: each kind once, again when what becomes of it or its eyes change, not otherwise; the counts by eye; five seconds without: all anew
//   n4  no room: the kinds over it counted, never written past the end
//   n5  the wiring in src\skin.cpp (SKIP elsewhere): off, a draw costs a look at the word; as sent only where the draw goes to the card so
// Usage: drawsneartest   (from the worktree's folder)

#include "../src/drawsnear.h"

#include <cstdarg>
#include <cstring>
#include <initializer_list>
#include <memory>
#include <string>
#include <vector>

std::vector<std::string> g_said;
void logx::Write(const char* format, ...) {
    char line[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    g_said.push_back(line);
}

namespace {

int g_failed = 0, g_counted = 0;
void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-4s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted, g_failed += !pass;
}
float ReachAfter(std::initializer_list<const char*> lines) {
    drawsnear::Words w;
    for (const char* line : lines)
        w.Read(line);
    w.Done();
    return drawsnear::Reach();
}
void RowWord() {
    int wrong = 0;
    const auto is = [&](std::initializer_list<const char*> lines, float want) { wrong += ReachAfter(lines) != want; };
    is({}, 0.0f);
    const size_t quiet = g_said.size();
    is({"drawsnear 1"}, 2.5f), is({"drawsnear"}, 2.5f);
    const size_t once = g_said.size();
    is({"drawsnear 0"}, 0.0f), is({"  drawsnear 1 1.5\r"}, 1.5f), is({"drawsnear 1 900"}, 50.0f), is({"drawsnear 1 -3"}, 2.5f), is({"drawsnear 1 nan"}, 2.5f), is({"drawsnear 0 4"}, 0.0f);
    is({"drawsnearly 1", "xdrawsnear 1", "drawscan 60"}, 0.0f);
    is({"drawsnear 1"}, 2.5f), is({}, 0.0f);
    Report("n1", "the word", !wrong && quiet == 0 && once == 1 && !drawsnear::On(), "%d of 12 wrong; said %zu times with nothing, %zu once on", wrong, quiet, once);
}
void RowNearest() {
    float bones[4 * 12] = {};
    const auto put = [&](int k, float x, float y, float z) { bones[12 * k] = bones[12 * k + 5] = bones[12 * k + 10] = 1, bones[12 * k + 3] = x, bones[12 * k + 7] = y, bones[12 * k + 11] = z; };
    const float eye[3] = {1000.0f, 60.0f, -800.0f}, middle[3] = {0, 0, 0};
    const float none = drawsnear::Nearest(bones, 4, middle);
    put(1, 1003.0f, 64.0f, -800.0f), put(2, 1000.0f, 60.5f, -800.0f);
    const float near2 = drawsnear::Nearest(bones, 4, eye), first = drawsnear::Nearest(bones, 2, eye);
    bones[12 * 2 + 3] = NAN;
    const float nan = drawsnear::Nearest(bones, 4, eye);
    Report("n2", "how near a block's bones are", std::isinf(none) && std::fabs(near2 - 0.5f) < 1e-3f && std::fabs(first - 5.0f) < 1e-3f && std::fabs(nan - 5.0f) < 1e-3f, "%.2f, %.2f, %.2f m; with a bone of no numbers %.2f", none, near2, first, nan);
}
void RowLines() {
    auto l = std::make_unique<drawsnear::List>();
    std::vector<std::string> all;
    unsigned long long now = 5000;
    const drawsnear::Draw gun{7032, 0, 0, 34044, 173616, 0, 4320, 2160}, hand{264, 12, 0, 900, 4800, 2, 4320, 2160, true};
    drawsnear::Draw other = gun;
    other.ib = 9;  // the same numbers out of another buffer: another mesh
    const auto run = [&](int seconds, drawsnear::Did left, drawsnear::Did right, bool third) {
        for (int i = 0; i < 72 * seconds; ++i, now += 14) {
            if (drawsnear::Due(*l, now))
                drawsnear::Tell(*l, now, [&](const char* line) { all.push_back(line); });
            drawsnear::Note(*l, gun, 0, left, 0.6f, now), drawsnear::Note(*l, gun, 1, right, 0.5f, now), drawsnear::Note(*l, hand, 0, drawsnear::kPlaced, 0.0f, now);
            if (third)
                drawsnear::Note(*l, other, -1, drawsnear::kAsSent, 1.0f, now);
        }
    };
    run(5, drawsnear::kAsSent, drawsnear::kAsSent, false);
    const bool once = all.size() == 2 && all[0].find("7032 from 0 (base 0), DrawIndexed, stencil 0, view 4320 x 2160, buffers 34044 and 173616 bytes, frames 0.50 m from the eye: left eye 72 as sent, right eye 72 as sent") != std::string::npos &&
                      all[1].find("the player's own: left eye 72 placed on the hands") != std::string::npos;
    run(3, drawsnear::kAsSent, drawsnear::kChanged, false);
    const bool changed = all.size() >= 3 && all.size() <= 4 && all.back().find("right eye 72 not as sent") != std::string::npos;
    size_t had = all.size();
    run(3, drawsnear::kAsSent, drawsnear::kChanged, true);
    const bool third = all.size() == had + 1 && all.back().find("buffers 9 and") != std::string::npos && all.back().find("no eye known") != std::string::npos;
    had = all.size(), now += 4900;
    run(3, drawsnear::kAsSent, drawsnear::kChanged, true);
    const bool still = all.size() <= had + 1;  // (the window's own look may have had fewer)
    had = all.size(), now += 5100;
    run(3, drawsnear::kAsSent, drawsnear::kChanged, true);
    const bool anew = all.size() == had + 3;
    for (const std::string& a : all)
        std::printf("     %s\n", a.c_str());
    Report("n3", "the lines, one for a kind and one for a change", once && changed && third && still && anew, "each kind once %d, a change %d, another mesh with the same numbers %d, 4.9 s without the same list %d, 5.1 s all anew %d",
           once, changed, third, still, anew);
}
void RowRoom() {
    auto l = std::make_unique<drawsnear::List>();
    for (uint32_t i = 0; i < 1000; ++i)
        drawsnear::Note(*l, drawsnear::Draw{i + 1, 0, 0}, static_cast<int>(i % 5) - 2, drawsnear::kAsSent, 1.0f, 100);
    int lines = 0, over = 0;
    drawsnear::Tell(*l, 1200, [&](const char* line) { ++lines, over += std::strstr(line, "808 more draws") != nullptr; });
    Report("n4", "more kinds than there's room for", l->rows == drawsnear::kRows && lines == drawsnear::kRows + 1 && over == 1, "%d kinds kept, %d lines, the rest counted %d", l->rows, lines, over);
}
void RowWiring() {
    std::string skin;
    FILE* f = nullptr;
    if (fopen_s(&f, "src\\skin.cpp", "rb") == 0 && f) {
        char buffer[65536];
        for (size_t n; (n = std::fread(buffer, 1, sizeof(buffer), f)) > 0;)
            skin.append(buffer, n);
        std::fclose(f);
        std::erase(skin, '\r');
    }
    if (skin.find("drawsnear.h") == std::string::npos) {
        std::printf("n5   SKIP  the wiring in src\\skin.cpp | the sources aren't here\n");
        return;
    }
    const auto times = [&](const char* what) {
        int n = 0;
        for (size_t at = skin.find(what); at != std::string::npos; at = skin.find(what, at + 1))
            ++n;
        return n;
    };
    const bool words = times("if (nearWords.Read(line))") == 1 && times("nearWords.Done();") == 1 && times("drawsnear::Words{}.Done();") == 1;
    const bool cheap = times("on(drawsnear::On()), ctx(c)") == 1 && times("NearNow nearNow(ctx, count, start, base);") == 1 && times("if (drawsnear::On())\n        NearDraw(") == 1;
    const bool sent = times("nearNow.sent = ") == 2 && times("nearNow.sent = true;\n    g_origDrawIndexed[which](ctx, count, start, base);\n}") == 1 &&
                      times("nearNow.sent = bodyOut == DimaOut::kNone;\n        if (bodyOut == DimaOut::kNone)\n            g_origDrawIndexed[which](ctx, count, start, base);") == 1;
    Report("n5", "the wiring in src\\skin.cpp", words && cheap && sent, "the word %d, off a look at it %d, as sent where it is %d", words, cheap, sent);
}

}  // namespace

int main() {
    RowWord();
    RowNearest();
    RowLines();
    RowRoom();
    RowWiring();
    std::printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
