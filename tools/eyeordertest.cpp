// Which eye each first-person view upload is for (src/eyeorder.h, header only, as skin.cpp's NoteFirstPersonView runs it), without the game. A frame here is
// what the game's is: the first eye's uploads, its picture onto the window, the second eye's uploads, its picture; nothing in an upload tells its eye (both
// eyes' first-person views stand in one place in play: an earlier rule of 2026-12-16 that went by their places told all of them the left's, and its test,
// which gave them two places, passed).
//   e1  steady frames of eight, four an eye: every upload its own eye, from the first frame on
//   e2  the number changing from a frame to the next (a gun switch, a throw: eight, four, six, two ...), and more in one eye's scene than in the other's:
//       every upload its own eye in every frame; the old way (the last frame's halves) gives some the other eye or none, so the case is a real one
//   e3  frames with one eye's uploads alone, or none, between whole ones: right
//   e4  an upload after both pictures: no eye's
//   e5  the pictures not counted: the last frame's halves, as before; nothing to halve, none
//   s1  skin.cpp's wiring (src beside the tool's folder, else SKIP)
//   s2  overlay.cpp counts each eye's picture as it goes onto the window, whenever the right eye's view is placed at the window's left edge, and NewFrame
//       takes the count to 0
//   s3  xr_runtime.cpp: the count is at 0 before the frame's number steps (NewFrame, then skin::Update, in one Present)
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

#include "../src/eyeorder.h"

namespace {
int g_checks = 0, g_failed = 0, g_skipped = 0;
void Check(bool ok, const char* what) {
    ++g_checks;
    g_failed += !ok;
    std::printf("%s %s\n", ok ? "ok   " : "FAIL ", what);
}

// The frames, one after another, as the game draws them: this many uploads in the left eye's scene, its picture, this many in the right's, its picture.
struct Run {
    uint32_t last = 0;  // how many the frame before had
    int uploads = 0, wrong = 0, none = 0, halvesWrong = 0;
    void Frame(int left, int right, bool counted = true) {
        int pictures = 0;
        uint32_t k = 0;
        for (int eye = 0; eye < 2; ++eye) {
            for (int i = 0; i < (eye == 0 ? left : right); ++i, ++k) {
                const int told = eyeorder::Eye(counted ? pictures : -1, k, last);
                ++uploads;
                wrong += told >= 0 && told != eye;
                none += told < 0;
                halvesWrong += eyeorder::ByHalves(k, last) != eye;
            }
            ++pictures;
        }
        last = k;
    }
    bool Right() const { return uploads > 0 && wrong == 0 && none == 0; }
};
std::string Source(const char* name) {
    for (const char* dir : {"src/", "../src/", "../../src/", "../../../src/"})
        if (std::ifstream f(std::string(dir) + name, std::ios::binary); f)
            return std::string(std::istreambuf_iterator<char>(f), {});
    return {};
}
int Times(const std::string& in, const char* what) {
    int n = 0;
    for (size_t at = in.find(what); at != std::string::npos; at = in.find(what, at + 1))
        ++n;
    return n;
}
}  // namespace

int main() {
    char line[256];
    {
        Run a;
        for (int i = 0; i < 10; ++i)
            a.Frame(4, 4);
        Check(a.Right(), "e1 ten frames of eight, four an eye: every upload its own eye, from the first frame on");
    }
    {
        Run a;
        const std::pair<int, int> frames[] = {{4, 4}, {4, 4}, {2, 2}, {2, 2}, {4, 4}, {3, 3}, {4, 4}, {1, 1}, {2, 2}, {4, 4}, {5, 4}, {4, 4}, {2, 4}, {3, 3}, {6, 2}, {4, 4}};
        for (const auto& f : frames)
            a.Frame(f.first, f.second);
        std::snprintf(line, sizeof(line), "e2 the number changing from a frame to the next, more in one eye's scene than the other's: %d uploads, every one its own eye (%d wrong, "
                                          "%d none; by the last frame's halves %d of them wrong or none)",
                      a.uploads, a.wrong, a.none, a.halvesWrong);
        Check(a.Right() && a.halvesWrong > 20, line);
    }
    {
        Run a;
        a.Frame(4, 4), a.Frame(2, 0), a.Frame(4, 4), a.Frame(0, 3), a.Frame(0, 0), a.Frame(4, 4), a.Frame(1, 0), a.Frame(3, 3);
        Check(a.Right(), "e3 frames with one eye's uploads alone, or none, between whole ones: right");
    }
    Check(eyeorder::Eye(2, 8, 8) == -1 && eyeorder::Eye(3, 9, 8) == -1, "e4 an upload after both pictures: no eye's");
    {
        Run a;
        a.Frame(4, 4, false);  // (the first: nothing to halve)
        const bool first = a.none == 8 && a.wrong == 0;
        a.none = 0;
        for (int i = 0; i < 5; ++i)
            a.Frame(4, 4, false);
        const bool steady = a.Right();
        Check(first && steady && eyeorder::ByHalves(0, 0) == -1 && eyeorder::ByHalves(0, 1) == -1 && eyeorder::ByHalves(2, 7) == -1,
              "e5 the pictures not counted: the last frame's halves, as before; nothing to halve: none");
    }
    const std::string skin = Source("skin.cpp"), over = Source("overlay.cpp"), xr = Source("xr_runtime.cpp");
    if (skin.empty() || over.empty() || xr.empty()) {
        ++g_skipped;
        std::printf("SKIP  s1 to s3 the wiring: run from the project's folder\n");
    } else {
        Check(Times(skin, "const int pictures = views::RightEyeAtLeft() ? overlay::EyePicturesSoFar() : -1;") == 1 &&
                  Times(skin, "const int eye = views::Active() ? eyeorder::Eye(handviewrun::Counted(pictures), k, n) : -1;") == 1 && Times(skin, "slot->eye = eye;") == 1,
              "s1 skin.cpp's NoteFirstPersonView tells each upload's eye by the pictures gone out so far (eyeorder.h)");
        const size_t placed = over.find("!views::RightEyeAtLeft() || scopeview::Drawing())"), count = over.find("const int picture = g_eyePictures.fetch_add(1, std::memory_order_relaxed);"),
                     right = over.find("const bool done = IntoRightHalf(ctx, draw);");
        const size_t soFar = over.find("int EyePicturesSoFar() {"), newFrame = over.find("void NewFrame() {");
        const bool counts = placed != std::string::npos && count != std::string::npos && right != std::string::npos && placed < count && count < right;
        const bool told = soFar != std::string::npos && over.find("return g_eyePictures.load(std::memory_order_relaxed);", soFar) == over.find("return", soFar);
        const bool reset = newFrame != std::string::npos && over.find("g_eyePictures.exchange(0,", newFrame) < newFrame + 200;
        Check(counts && told && reset, "s2 overlay.cpp counts each eye's picture as it goes onto the window (the right's into its half by that count); NewFrame takes it to 0");
        const size_t next = xr.find("    overlay::NewFrame();"), update = xr.find("    skin::Update();");
        Check(next != std::string::npos && update != std::string::npos && next < update && Times(xr, "overlay::NewFrame();") == 1 && Times(xr, "skin::Update();") == 1,
              "s3 xr_runtime.cpp: the count back at 0 before the frame's number steps");
    }
    std::printf("%d checks, %d failed, %d skipped\n", g_checks, g_failed, g_skipped);
    return g_failed;
}
