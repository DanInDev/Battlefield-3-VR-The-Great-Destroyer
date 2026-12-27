// The hands in both eyes' right place from the first picture after a scene, a load or a seat (src/handview.h, header only, as skin.cpp runs it with weapon.txt
// "handeyes 1"), without the game. A picture here is what the game's is: the left eye's views into the one buffer, each with its draws, other cameras' views
// into the same buffer after them, its picture onto the window, then the right eye's; skin.cpp's FOV fix, its slot for the buffer (ViewByBuffer) and its looks
// at a size of upload (a size without a match for 10 s only every 2 s) as they are, the views read and widened by src/viewturn.h's own functions.
//   v1  ReadView: a per-view upload's view, right- and left-handed, off-centre, widened: the place skin.cpp works out of the view-projection; an orthographic
//       view (a shadow's), one far from the arms' space (the main view's), one not a number: none
//   v2  the eye told: a noted view its slot's, another the pictures gone out; past both or not counted the middle, never the slot's; the word at 0 the slot's
//   v3  whose view it is in play: the arms' at any whole metres from the main camera; never the main view at the world's own origin, a view with no main
//       camera lately, one out of play's place
//   v4  unsettled from the start, after a scene, a seat, 30 pictures without a view; not after a gun switch; settled by a view at the game's field of view, and
//       still so through the game's own zoom
//   r1 to r5  the kept log of 2026-12-17 played again: with the word at 0 each second's "draws placed for the left eye N, the right eye M" to the draw: the
//       ride's end (0/1808, 48/3408, 1728/1728), the level's start (0/2432, 48/3408), the ride's start (456/1088), the load into Thunder Run (112/1892), its
//       start (280/724); with the word at 1 every draw of every picture told its own eye, its hand where that eye has it to a tenth of a millimetre, the arms
//       at the picture's field of view, from the first picture on
//   r5b a pause menu and its checkpoint loaded, the owner's own (2026-12-03 05:20:19 to 05:21:28: 938/938 with the menu up, then 0/108, 990/1170, 1080/1080)
//   r6  the game's own zoom (2026-12-09 12:05:46: 0/3744 the whole of it): told right, the view left as wide as the game has it
//   r7  every way into play (a menu of 12 s closed, a checkpoint's load, a vehicle's exit, a death) at every place of the 2 s between two looks: right from
//       the first picture; with the word at 0 wrong for up to 2 s
//   r8  the pictures not counted (the eyes not side by side, or side by side and none counted): each its own eye by the picture's halves, one picture at the
//       most without; with the word at 0 one eye's place for both, all through
//   r9  the one order of views the logs have view by view ("Eye trace", 2026-12-16 23:19:15): the replays' pictures have it, and each view is told as logged
//   r10 the run's first pictures of play with no view noted yet: placed, and right; with the word at 0 left as the game draws them
//   w1  the hand-over's log line: one for each hand-over, none for a gun switch or a zoom; its numbers, and its words with the word at 0 and at 1
//   w2  its verdict: never "right" with the hands in one eye alone, with more draws in one eye (one picture of either is said, not passed), with nothing
//       measured or read, with the arms too big; the numbers logged on 2026-12-22 (7 and 9 draws in the first picture, a glove standing in one eye) said
//   s1  skin.cpp's wiring (src beside the tool's folder, else SKIP)
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <string>
#include <vector>

#include "../src/eyeorder.h"
#include "../src/handview.h"
#include "../src/viewturn.h"

namespace {
int g_checks = 0, g_failed = 0, g_skipped = 0;
void Check(bool ok, const std::string& what) {
    ++g_checks;
    g_failed += !ok;
    std::printf("%s %s\n", ok ? "ok   " : "FAIL ", what.c_str());
}
template <class... A>
std::string Text(const char* format, A... a) {
    char t[1800];
    std::snprintf(t, sizeof(t), format, a...);
    return t;
}

constexpr float kDegree = 0.01745329f;
float ScaleOf(float degrees) { return 1.0f / std::tan(degrees * kDegree * 0.5f); }
constexpr float kEyes = 0.064f;  // the eyes' distance
constexpr float kOffset[2] = {-0.032f, 0.032f};
const float kHand[3] = {-0.10f, -0.22f, -0.45f};  // a hand from the head's middle

// A camera: its right, up and back, and its eye.
struct Cam {
    float right[3], up[3], back[3], eye[3];
};
Cam At(float yaw, float pitch, float x, float y, float z) {
    const float cy = std::cos(yaw), sy = std::sin(yaw), cp = std::cos(pitch), sp = std::sin(pitch);
    return Cam{{cy, 0, -sy}, {sy * sp, cp, cy * sp}, {sy * cp, -sp, cy * cp}, {x, y, z}};
}
Cam Moved(Cam c, float along) {
    for (int i = 0; i < 3; ++i)
        c.eye[i] += c.right[i] * along;
    return c;
}
// Its 352 bytes as the game makes them. shift: how far off-centre the picture is (offcentre.h); left: a left-handed projection.
void Upload(const Cam& c, float scale, float* f, bool left = false, float shift = 0.0f, bool ortho = false) {
    std::memset(f, 0, 352);
    const float s = left ? -1.0f : 1.0f;
    const float* rows[3] = {c.right, c.up, c.back};
    float* v = f + handview::kView;
    for (int r = 0; r < 3; ++r) {
        const float k = r == 2 ? s : 1.0f;
        for (int i = 0; i < 3; ++i)
            v[4 * r + i] = k * rows[r][i];
        v[4 * r + 3] = -(v[4 * r] * c.eye[0] + v[4 * r + 1] * c.eye[1] + v[4 * r + 2] * c.eye[2]);
    }
    v[15] = 1.0f;
    float* p = f + handview::kProjection;
    p[0] = scale, p[5] = scale, p[2] = -s * shift;
    p[10] = -s * 1.00001f, p[11] = 0.06f;
    if (ortho)
        p[15] = 1.0f;
    else
        p[14] = -s;
    viewturn::Mul4(p, v, f + handview::kViewProjection);
    float turn[16];
    std::memcpy(turn, v, sizeof(turn));
    turn[3] = turn[7] = turn[11] = 0.0f;
    viewturn::Mul4(p, turn, f + viewturn::kFromEyeAt);
}
// skin.cpp NoteFirstPersonView's axes out of a view-projection: the up row less its part along the back row, right = up x back.
void ByProjection(const float* m, float* out) {
    float up[3] = {m[4], m[5], m[6]}, back[3] = {-m[12], -m[13], -m[14]};
    const auto unit = [](float* a) {
        const float n = std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
        for (int i = 0; i < 3; ++i)
            a[i] /= n;
    };
    unit(back);
    const float along = up[0] * back[0] + up[1] * back[1] + up[2] * back[2];
    for (int i = 0; i < 3; ++i)
        up[i] -= along * back[i];
    unit(up);
    const float right[3] = {up[1] * back[2] - up[2] * back[1], up[2] * back[0] - up[0] * back[2], up[0] * back[1] - up[1] * back[0]};
    for (int i = 0; i < 3; ++i)
        out[i * 4] = right[i], out[i * 4 + 1] = up[i], out[i * 4 + 2] = back[i];
}

// ---- The game and skin.cpp ----
constexpr float kPictureFov = 105.88f, kArmsFov = 55.0f;
struct Shot {
    int draws[2] = {24, 24};
    int views[2] = {4, 4};    // the arms' views in each eye's scene
    float source = kArmsFov;  // the game camera's field of view, which the FOV fix looks for
    float arms = kArmsFov;    // the one the arms' views come at
    bool scripted = false;    // a scripted camera's: each eye's views at its own place (skin.cpp LockBody), at the picture's field of view
    bool seated = false;
    bool counted = true;  // the eyes side by side, their pictures counted
    bool unseen = false;  // side by side, but no picture ever counted
};
struct Tally {
    uint32_t told[3] = {};   // as skin.cpp's line counts them: none, left, right
    uint32_t wrong = 0;      // told the other eye
    uint32_t misplaced = 0;  // draws whose hand isn't where its eye has it, to 0.1 mm
    float worst = 0.0f;      // ... by how much at the most (m)
    uint32_t small = 0;      // pictures with the arms not at the picture's field of view
    uint32_t unplaced = 0;   // draws left as the game has them (skin.cpp ToArms false)
    uint32_t pictures = 0;
    Tally& operator+=(const Tally& o) {
        for (int i = 0; i < 3; ++i)
            told[i] += o.told[i];
        wrong += o.wrong, misplaced += o.misplaced, small += o.small, unplaced += o.unplaced, pictures += o.pictures;
        worst = std::max(worst, o.worst);
        return *this;
    }
};
struct Skin {
    bool on = true;
    int frame = 0;
    int nextLook = 0;  // the picture every size is looked at in, then each 144th (2 s)
    int lastMatch = -100000;
    bool matchedLately = false;  // g_sizeMatched for the views' size
    // The slot (ViewByBuffer) and the thread's own copy of the last upload (t_viewConstants).
    float slotView[12] = {1, 0, 0, 0, 0, 1, 0, 1.6f, 0, 0, 1, 0};
    int slotEye = 1;
    bool haveView = false;  // g_haveViewToArms: one has been noted in the run
    float last[88] = {};
    bool lastNoted = false;
    int lastHalf = -1;  // t_viewConstants.half
    handview::Counting counting;
    handview::Halves halves;
    handview::OldLook oldLook;
    std::string order;  // the arms' views of the picture being drawn, each by the eyes' pictures gone out before it ("Eye trace")
    uint32_t armsUploads = 0, armsBefore = 8;
    handview::State state;
    handview::Watch watch;
    handview::Picture picture;
    bool drawn = false, matched = false, seen = false;
    std::vector<handview::Sum> said;
    // The soldier walks and turns a little; the arms' space's origin is whole metres of the world.
    float origin[3] = {-120.0f, 8.0f, 312.0f};
    Cam Middle() const { return At(0.4f + 0.002f * frame, 0.05f * std::sin(0.05f * frame), 0.3f + 0.012f * (frame % 60), 1.62f, 0.4f); }

    void Note(const float* f, int pictures) {
        handview::ReadView(f, slotView);  // (as NoteFirstPersonView has it: v1)
        slotEye = eyeorder::Eye(pictures, armsUploads++, armsBefore);
        lastNoted = haveView = true;
    }
    // skin.cpp HandleUpload: the FOV fix (RescaleProjections), then HandEyesView.
    void View(const float* made, const Shot& shot, int pictures) {
        const float wide = ScaleOf(kPictureFov), game = ScaleOf(shot.source);
        std::memcpy(last, made, sizeof(last));
        lastNoted = false;
        float any[12];
        const bool ours = handview::ReadView(last, any);
        lastHalf = on && ours ? halves.Next() : -1;
        if (ours)
            order += pictures < 0 ? '-' : static_cast<char>('0' + pictures);
        const bool looks = matchedLately || frame == nextLook || on;
        float from = 0.0f;
        if (looks && viewturn::BodyFovOf(last + handview::kProjection, wide, game, from) == viewturn::kFovGame) {
            Note(last, pictures);
            for (int at : {viewturn::kProjectionAt, viewturn::kViewProjectionAt, viewturn::kFromEyeAt})
                viewturn::WidenRows(last + at, wide / game);
            picture.missed += oldLook.Missed(matchedLately, frame == nextLook);
            matchedLately = true, lastMatch = frame;
            matched = true, ++picture.matched;
            return;
        }
        if (!on || shot.scripted || shot.seated)
            return;
        float view[12];
        if (!handview::ReadView(last, view))
            return;
        const float eye[3] = {view[3], view[7], view[11]};
        float world[1][3];
        for (int i = 0; i < 3; ++i)
            world[0][i] = Middle().eye[i] + origin[i];
        if (!handview::OursInPlay(eye, world, 1))
            return;
        seen = true;
        if (!state.unsettled)
            return;
        const viewturn::BodyFov fov = viewturn::BodyFovOf(last + handview::kProjection, wide, game, from);
        picture.wide += fov == viewturn::kFovPicture;
        if (fov != viewturn::kFovWidened || !handview::Widens(from, wide))
            return;
        Note(last, pictures);
        viewturn::WidenPerView(last, wide, game, from);
        picture.from[0] = picture.widened ? std::min(picture.from[0], from) : from;
        picture.from[1] = picture.widened ? std::max(picture.from[1], from) : from;
        ++picture.widened;
    }
    // skin.cpp ToArms, for one draw of the eye whose scene is being drawn; side: the eyes side by side.
    void Draw(int eye, int pictures, bool side, Tally& t) {
        float v[12], first[12];
        if (!haveView && !(on && !lastNoted && handview::ReadView(last, first))) {
            ++t.unplaced;
            return;
        }
        std::memcpy(v, slotView, sizeof(v));
        const int told = handview::Tell(on, true, lastNoted, slotEye, pictures, lastHalf);
        if (float own[12]; on && !lastNoted && handview::ReadView(last, own))
            std::memcpy(v, own, sizeof(v));
        const float off = told >= 0 ? kOffset[told] : 0.0f;
        float at[3], real[12], sees[3];
        for (int i = 0; i < 3; ++i)
            at[i] = v[i * 4] * kHand[0] + v[i * 4 + 1] * kHand[1] + v[i * 4 + 2] * kHand[2] + v[i * 4 + 3] - v[i * 4] * off;
        handview::ReadView(last, real);
        handview::SeenBy(real, at, sees);
        const float d[3] = {sees[0] - (kHand[0] - kOffset[eye]), sees[1] - kHand[1], sees[2] - kHand[2]};
        const float wrong = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        ++t.told[told + 1];
        t.wrong += told >= 0 && told != eye;
        t.misplaced += wrong > 1e-4f;
        t.worst = std::max(t.worst, wrong);
        drawn = true;
        if (!watch.Armed() || !side)
            return;
        if (pictures < 0) {
            ++picture.noEye;
            return;
        }
        ++picture.draws[pictures][told + 1];  // (the eye as the watch has it: by the count)
        if (handview::Narrow(last, ScaleOf(kPictureFov)))
            ++(state.unsettled ? picture.narrow : picture.zoom);
        picture.ownRead += on && !lastNoted;
        const float by[3] = {v[3] - real[3], v[7] - real[7], v[11] - real[11]};
        picture.place = std::max(picture.place, std::sqrt(by[0] * by[0] + by[1] * by[1] + by[2] * by[2]));
        if (!picture.have[pictures]) {
            picture.have[pictures] = true;
            std::memcpy(picture.hand[pictures], sees, sizeof(sees));
        }
    }
    Tally Frame(const Shot& shot) {
        Tally t;
        t.pictures = 1;
        const Cam middle = Middle();
        order.clear();
        for (int eye = 0; eye < 2; ++eye) {
            const int gone = !shot.counted ? -1 : shot.unseen ? 0 : eye;
            const int pictures = on ? handview::Telling(gone, counting.none) : gone;  // (handviewrun::Counted)
            float f[88];
            for (int k = 0; k < shot.views[eye]; ++k) {
                Upload(shot.scripted ? Moved(middle, kOffset[eye]) : middle, ScaleOf(shot.scripted ? kPictureFov : shot.arms), f);
                View(f, shot, pictures);
                if (shot.draws[eye] && std::fabs(viewturn::RowLength(last + handview::kProjection + 4) - ScaleOf(kPictureFov)) > 0.002f)
                    t.small = 1;
                for (int n = shot.draws[eye] * k / shot.views[eye]; n < shot.draws[eye] * (k + 1) / shot.views[eye]; ++n)
                    Draw(eye, pictures, shot.counted, t);
            }
            // Other cameras' views into the same buffer: the main view of this eye (the world's), a shadow's.
            Cam main = Moved(middle, kOffset[eye]);
            for (int i = 0; i < 3; ++i)
                main.eye[i] += origin[i];
            Upload(main, ScaleOf(kPictureFov), f);
            View(f, shot, pictures);
            Upload(main, 0.02f, f, false, 0.0f, true);
            View(f, shot, pictures);
        }
        // skin.cpp Probe and Update, at the picture's end.
        if (frame == nextLook)
            nextLook += 144;
        if (frame % 72 == 0 && matchedLately && frame - lastMatch > 720)
            matchedLately = false;
        if (armsUploads)
            armsBefore = armsUploads;
        armsUploads = 0;
        halves.End();
        if (shot.counted)
            handview::Step(counting, drawn, shot.unseen ? 0 : 2);
        handview::Step(state, shot.scripted, shot.seated, matched, seen);
        handview::Sum sum;
        if (handview::Step(watch, picture, drawn, shot.scripted, shot.seated, shot.counted ? kEyes : 0.0f, frame * 1000.0 / 72.0, sum))
            said.push_back(sum);
        picture = handview::Picture{};
        drawn = matched = seen = false;
        ++frame;
        return t;
    }
    Tally Run(int frames, const Shot& shot) {
        Tally t;
        for (int i = 0; i < frames; ++i)
            t += Frame(shot);
        return t;
    }
    // Pictures with nothing of the arms in them (a load, a menu, a scene without them).
    void Away(int frames, bool scripted = false, bool seated = false) {
        Shot none;
        none.draws[0] = none.draws[1] = none.views[0] = none.views[1] = 0;
        none.scripted = scripted, none.seated = seated;
        Run(frames, none);
    }
};
Shot Play(int each, int views, float source = kArmsFov) {
    Shot s;
    s.draws[0] = s.draws[1] = each;
    s.views[0] = s.views[1] = views / 2;
    s.source = source;
    return s;
}
Shot Scene(int each, int views) {
    Shot s = Play(each, views, 49.5f);
    s.scripted = true;
    return s;
}
bool AllRight(const Tally& t) {
    return t.wrong == 0 && t.told[0] == 0 && t.misplaced == 0 && t.small == 0 && t.told[1] == t.told[2];
}
std::string Is(const Tally& t) {
    return Text("left %u, right %u, neither %u; %u told the other eye, %u misplaced (%.1f mm at the worst), %u of %u pictures with the arms at the game's 55 degrees", t.told[1],
                t.told[2], t.told[0], t.wrong, t.misplaced, t.worst * 1000.0, t.small, t.pictures);
}

std::string Source(const char* name) {
    for (const char* dir : {"src/", "../src/", "../../src/", "../../../src/"})
        if (std::ifstream f(std::string(dir) + name, std::ios::binary); f) {
            std::string out;
            for (std::istreambuf_iterator<char> c(f), end; c != end; ++c)
                if (*c != '\r')
                    out += *c;
            return out;
        }
    return {};
}
int Times(const std::string& in, const char* what) {
    int n = 0;
    for (size_t at = in.find(what); at != std::string::npos; at = in.find(what, at + 1))
        ++n;
    return n;
}
// The text of a function from its head to the first line that is only a closing brace.
std::string Body(const std::string& in, const char* head) {
    const size_t from = in.find(head);
    return from == std::string::npos ? std::string() : in.substr(from, in.find("\n}\n", from) - from);
}
bool InOrder(const std::string& in, std::initializer_list<const char*> what) {
    size_t at = 0;
    for (const char* w : what) {
        at = in.find(w, at);
        if (at == std::string::npos) {
            std::printf("      not found, or not in its order: %s\n", w);
            return false;
        }
        ++at;
    }
    return true;
}

void Views() {
    {
        float worst = 0.0f;
        bool read = true;
        for (int i = 0; i < 400; ++i) {
            const Cam c = At(0.7f * i, std::sin(1.3f * i) * 1.2f, std::sin(0.31f * i) * 1.4f, 1.6f + std::cos(0.7f * i), std::cos(0.17f * i) * 1.4f);
            for (int kind = 0; kind < 6; ++kind) {
                float f[88], v[12], p[12] = {};
                Upload(c, ScaleOf(kArmsFov), f, kind % 2 == 1, kind / 2 == 1 ? 0.21f : 0.0f);
                if (kind / 2 == 2) {
                    float from = 0.0f;
                    viewturn::WidenPerView(f, ScaleOf(kPictureFov), 0.0f, from);
                }
                read = handview::ReadView(f, v) && read;
                ByProjection(f + handview::kViewProjection, p);
                for (int r = 0; r < 3; ++r) {
                    for (int k = 0; k < 3; ++k)
                        worst = std::max(worst, std::fabs(v[r * 4 + k] - p[r * 4 + k]));
                    worst = std::max({worst, std::fabs(v[r * 4 + 3] - c.eye[r]), std::fabs(v[r * 4] - c.right[r]), std::fabs(v[r * 4 + 2] - c.back[r])});
                }
            }
        }
        float ortho[88], world[88], bad[88], v[12];
        Upload(At(0.4f, 0.1f, 0.2f, 1.6f, 0.3f), 0.02f, ortho, false, 0.0f, true);
        Upload(At(0.4f, 0.1f, -120.0f, 8.0f, 312.0f), 0.75f, world);
        Upload(At(0.4f, 0.1f, 0.2f, 1.6f, 0.3f), 1.9f, bad);
        bad[handview::kView + 7] = std::numeric_limits<float>::quiet_NaN();
        Check(read && worst < 2e-5f && !handview::ReadView(ortho, v) && !handview::ReadView(world, v) && !handview::ReadView(bad, v),
              Text("v1 a per-view upload's own view, both hands, off-centre and widened: as skin.cpp has it out of the view-projection, %.6f off at the most of 2400; none of a "
                   "shadow's, the main view's or one not a number",
                   worst));
    }
    {
        using handview::Tell;
        const bool noted = Tell(true, true, true, 1, 0) == 1 && Tell(true, true, true, 0, 1) == 0 && Tell(true, false, false, 1, 0) == 1;
        const bool other = Tell(true, true, false, 1, 0) == 0 && Tell(true, true, false, 1, 1) == 1 && Tell(true, true, false, 0, 1) == 1;
        const bool none = Tell(true, true, false, 1, 2) == -1 && Tell(true, true, false, 1, -1) == -1;
        const bool before = Tell(false, true, false, 1, 0) == 1 && Tell(false, true, false, 1, -1) == 1;
        const bool halved = Tell(true, true, false, 1, -1, 0) == 0 && Tell(true, true, false, 0, -1, 1) == 1 && Tell(true, true, false, 1, 0, 1) == 0 &&
                            Tell(true, true, false, 1, 2, 1) == -1 && Tell(true, true, true, 1, -1, 0) == 1;
        handview::Counting c;
        const bool start = handview::Telling(0, c.none) == 0 && handview::Telling(1, c.none) == 1 && handview::Telling(-1, c.none) == -1;
        handview::Step(c, false, 0);  // (a loading screen's frame: no hands in it)
        const bool film = !c.none;
        handview::Step(c, true, 0);
        const bool uncounted = c.none && handview::Telling(0, true) == -1 && handview::Telling(1, true) == 1;
        handview::Step(c, false, 2);
        const bool kept = c.none;
        handview::Step(c, true, 1);
        Check(noted && other && none && before && halved && start && film && uncounted && kept && !c.none,
              "v2 the eye told: a noted view's own; another's by the pictures gone out; past both the middle; where none is counted while the hands are drawn, by the picture's "
              "halves, or the middle with nothing to halve; the word at 0 the slot's, as before");
    }
    {
        int taken = 0, asked = 0, mainTaken = 0;
        for (int i = 0; i < 300; ++i) {
            const float eye[3] = {std::sin(0.3f * i) * 1.2f, 1.6f + 0.9f * std::sin(0.11f * i), std::cos(0.21f * i) * 1.2f};
            const float whole[3] = {std::round(std::sin(0.7f * i) * (i % 3 ? 400.0f : 3.0f)), std::round(std::sin(0.4f * i) * 6.0f), std::round(std::cos(0.9f * i) * 300.0f)};
            float cameras[2][3];
            for (int k = 0; k < 3; ++k)
                cameras[0][k] = eye[k] + whole[k] + 0.03f, cameras[1][k] = eye[k] + whole[k] - 0.03f;  // (each picture's walk off the build before)
            if (std::fabs(whole[0]) + std::fabs(whole[1]) + std::fabs(whole[2]) >= 1.0f)
                ++asked, taken += handview::OursInPlay(eye, cameras, 2);
            // The main view itself, the player near the world's own origin: in play's place there, but no whole metre off the main camera.
            const float world[1][3] = {{eye[0] + 0.032f, eye[1], eye[2]}};
            mainTaken += handview::OursInPlay(eye, world, 1);
        }
        const float eye[3] = {0.3f, 1.6f, 0.4f}, out[3] = {0.3f, 5.4f, 0.4f}, cameras[1][3] = {{-119.7f, 9.6f, 312.4f}}, close[1][3] = {{3.8f, 2.1f, 0.9f}};
        const float wide = ScaleOf(kPictureFov);
        Check(taken == asked && asked > 250 && mainTaken == 0 && !handview::OursInPlay(eye, cameras, 0) && !handview::OursInPlay(out, cameras, 1) &&
                  !handview::OursInPlay(eye, close, 1) && handview::Widens(ScaleOf(55.0f), wide) && !handview::Widens(ScaleOf(105.0f), wide) &&
                  !handview::Widens(ScaleOf(12.0f), wide) && !handview::Widens(ScaleOf(55.0f), 0.0f),
              Text("v3 the arms' view in play told at %d of %d places of the soldier; the main view at the world's own origin never (%d of 300); none with no main camera "
                   "lately, out of play's place, or parts of a metre off a near one",
                   taken, asked, mainTaken));
    }
    {
        handview::State s;
        const bool start = s.unsettled;
        handview::Step(s, false, false, false, true);
        const bool stays = s.unsettled;
        handview::Step(s, false, false, true, true);
        bool settled = !s.unsettled;
        for (int i = 0; i < 2000; ++i)
            handview::Step(s, false, false, false, true), settled = settled && !s.unsettled;  // the game's own zoom
        for (int i = 0; i < handview::kQuiet - 1; ++i)
            handview::Step(s, false, false, false, false), settled = settled && !s.unsettled;  // a gun switch
        handview::Step(s, false, false, false, false);
        const bool away = s.unsettled;
        handview::Step(s, false, false, true, false);
        const bool back = !s.unsettled;
        handview::Step(s, true, false, true, false);
        const bool scene = s.unsettled;
        handview::Step(s, false, false, true, false);
        handview::Step(s, false, true, true, false);
        const bool seat = s.unsettled;
        int last = 0;  // (a gunner's seat the mod doesn't know, the arms never at the game's field of view)
        while (last < 1000 && s.unsettled)
            handview::Step(s, false, false, false, true), ++last;
        Check(start && stays && settled && away && back && scene && seat && last == handview::kUnsettledMost,
              Text("v4 unsettled from the start, by a scene, a seat or 30 pictures without a view, till one at the game's field of view, %d pictures of play at the most; a zoom "
                   "and a gun switch leave it settled",
                   last));
    }
}

// Play with the views found, so the slot has the right eye's last.
void Played(Skin& s, int each, int views, int pictures = 200) {
    s.nextLook = 1;
    s.Run(pictures, Play(each, views));
}

struct Second {
    uint32_t left, right;  // as logged
    std::function<Tally(Skin&)> play;
};
void Replay(const char* id, const char* what, const std::function<void(Skin&)>& before, const std::vector<Second>& seconds, uint32_t wrongLeast) {
    Skin old, now;
    old.on = false;
    before(old), before(now);
    bool asLogged = true, right = true;
    std::string was, is, log;
    Tally oldAll, nowAll;
    for (const Second& s : seconds) {
        const Tally o = s.play(old), n = s.play(now);
        oldAll += o, nowAll += n;
        asLogged = asLogged && o.told[1] == s.left && o.told[2] == s.right;
        right = right && AllRight(n);
        log += Text("%s%u/%u", log.empty() ? "" : ", ", s.left, s.right);
        was += Text("%s%u/%u", was.empty() ? "" : ", ", o.told[1], o.told[2]);
        is += Text("%s%u/%u", is.empty() ? "" : ", ", n.told[1], n.told[2]);
    }
    Check(asLogged && oldAll.wrong >= wrongLeast && oldAll.worst > 0.06f,
          Text("%s %s: the log %s; the word at 0 %s: %s", id, what, log.c_str(), was.c_str(), Is(oldAll).c_str()));
    Check(right, Text("%s ... the word at 1 %s, right from the first picture on: %s", id, is.c_str(), Is(nowAll).c_str()));
}

void Replays() {
    const auto ramp = [](int i) { return i < 70 ? 52.8f + 2.0f * static_cast<float>(i) / 70.0f : 55.0f; };  // (52.8, 54.3 at 0.5 s, 55.0 at 0.97 s)
    Replay("r1", "the ride's end (08:40:41.843)",
           [&](Skin& s) {
               Played(s, 24, 8);
               s.Run(14, Scene(24, 8));
               s.Away(1500, true);
               s.nextLook = s.frame + 108;  // (the look after the ramp: 08:40:42.8)
           },
           {{0, 1808,
             [&](Skin& s) {
                 Tally t = s.Frame(Play(16, 8, ramp(0)));
                 for (int i = 1; i < 38; ++i)
                     t += s.Frame(Play(24, 8, ramp(i)));
                 return t;
             }},
            {48, 3408,
             [&](Skin& s) {
                 Tally t;
                 for (int i = 38; i < 110; ++i)
                     t += s.Frame(Play(24, 8, ramp(i)));
                 return t;
             }},
            {1728, 1728, [](Skin& s) { return s.Run(72, Play(24, 8)); }}},
           2500);
    Replay("r2", "the level's start (08:38:53.845)",
           [](Skin& s) {
               Played(s, 24, 6);
               s.Away(1500);
               s.nextLook = s.frame + 121;
           },
           {{0, 2432,
             [](Skin& s) {
                 Tally t = s.Frame(Play(16, 6));
                 return t += s.Run(50, Play(24, 6));
             }},
            {48, 3408, [](Skin& s) { return s.Run(72, Play(24, 8)); }}},
           2800);
    Replay("r3", "the ride's start (08:39:01.854)", [](Skin& s) { Played(s, 24, 8); },
           {{456, 1088,
             [](Skin& s) {
                 Tally t = s.Run(19, Play(24, 8));
                 t += s.Run(13, Scene(24, 8));
                 return t += s.Frame(Scene(4, 8));
             }}},
           300);
    Replay("r4", "the load into Thunder Run (09:01:38.941)",
           [](Skin& s) {
               Played(s, 14, 6);
               s.Away(1500);
               s.nextLook = s.frame + 64;
           },
           {{112, 1892,
             [](Skin& s) {
                 Tally t = s.Frame(Play(8, 6));
                 return t += s.Run(71, Play(14, 6));
             }},
            {1008, 1008, [](Skin& s) { return s.Run(72, Play(14, 6)); }}},
           880);
    Replay("r5", "Thunder Run's start (09:01:48.941)", [](Skin& s) { Played(s, 14, 6); },
           {{280, 724,
             [](Skin& s) {
                 Tally t = s.Run(20, Play(14, 6));
                 t += s.Run(15, Scene(14, 6));
                 return t += s.Frame(Scene(12, 6));
             }}},
           210);
    // (bf3vr_1203owner_vanmortar_0525.log: B held at 05:20:19.603, the hands drawn on behind the menu; the level's end at :25.4, a new life, 60 s without them)
    Replay("r5b", "the pause menu's checkpoint (2026-12-03 05:21:26.614)", [](Skin& s) { Played(s, 14, 6); },
           {{938, 938, [](Skin& s) { return s.Run(67, Play(14, 6)); }},
            {0, 108,
             [](Skin& s) {
                 s.Away(60 * 72);
                 s.nextLook = s.frame + 10;
                 Tally t = s.Frame(Play(9, 6));
                 return t += s.Run(3, Play(15, 6));
             }},
            {990, 1170, [](Skin& s) { return s.Run(72, Play(15, 6)); }},
            {1080, 1080, [](Skin& s) { return s.Run(72, Play(15, 6)); }}},
           140);
    {
        Skin old, now;
        old.on = false;
        Played(old, 26, 8), Played(now, 26, 8);
        Shot zoom = Play(26, 8, 20.0f);  // (the game's camera at 20 degrees, the arms' at their zoom's own)
        zoom.arms = 40.0f;
        const Tally o = old.Run(72, zoom), n = now.Run(72, zoom);
        Check(o.told[1] == 0 && o.told[2] == 3744 && n.wrong == 0 && n.told[0] == 0 && n.told[1] == 1872 && n.told[2] == 1872 && n.misplaced == 0 && n.small == 72 && o.small == 72 &&
                  !now.state.unsettled,
              Text("r6 a second of the game's own zoom (2026-12-09 12:05:46, the log 0/3744): the word at 0 %u/%u; at 1 %u/%u, each hand in its place, the view as wide as the "
                   "game has it in both",
                   o.told[1], o.told[2], n.told[1], n.told[2]));
    }
    struct Way {
        const char* name;
        std::function<void(Skin&)> away;
        float ramp;
    };
    const Way ways[] = {
        {"a menu of 12 s closed", [](Skin& s) { s.Away(870); }, 55.0f},
        {"a checkpoint's load", [](Skin& s) { s.Away(1000); }, 55.0f},
        {"a death and its load", [](Skin& s) { s.Run(40, Scene(24, 8)), s.Away(300, true), s.Away(700); }, 55.0f},
        {"a vehicle's exit", [](Skin& s) { s.Away(900, false, true), s.Away(100, true); }, 53.0f},
        {"a scene at the game's own field of view", [](Skin& s) { s.Away(900, true); }, 55.0f},
        {"a scene of 2 s", [](Skin& s) { s.Away(144, true); }, 50.0f},
    };
    for (const Way& w : ways) {
        int notRight = 0, worstOld = 0, notSaid = 0, notCounted = 0;
        for (int phase = 0; phase < 144; phase += 6) {
            Skin old, now;
            old.on = false;
            for (Skin* s : {&old, &now}) {
                Played(*s, 24, 8, 40);
                w.away(*s);
                s->nextLook = s->frame + phase;
            }
            now.said.clear();
            int oldPictures = 0;
            for (int i = 0; i < 260; ++i) {
                const Shot shot = Play(24, 8, i < 65 ? w.ramp + (55.0f - w.ramp) * static_cast<float>(i) / 65.0f : 55.0f);
                oldPictures += old.Frame(shot).wrong > 0;
                notRight += !AllRight(now.Frame(shot));
            }
            worstOld = std::max(worstOld, oldPictures);
            notSaid += now.said.size() != 1 || !handview::Right(now.said[0]);
            // The line's count of the views "handeyes 0" wouldn't have found: those of the very pictures it has wrong (all of them, where the angle isn't ramped).
            if (w.ramp == kArmsFov)
                notCounted += now.said.size() != 1 || now.said[0].total.missed != static_cast<uint32_t>(oldPictures * 8);
        }
        // (A scene of 2 s at another field of view leaves the size looked at: wrong through the ramp alone, 63 pictures.)
        Check(notRight == 0 && notSaid == 0 && notCounted == 0 && worstOld >= 60,
              Text("r7 %s: at every place of the 2 s between two looks right in both eyes from the first picture (%d pictures not, %d log lines not saying so); the word at 0 "
                   "wrong for up to %d pictures%s",
                   w.name, notRight, notSaid, worstOld, w.ramp == kArmsFov ? ", the views of just those counted in the line of the word at 1" : ""));
    }
    {
        Skin now;
        Played(now, 24, 8);
        Shot shot = Play(24, 8, 53.0f);
        shot.counted = false;
        shot.arms = 40.0f;
        const Tally t = now.Run(30, shot);  // (settled play, so the arms' 40 degrees are the game's own zoom, left as wide as they are)
        Check(t.wrong == 0 && t.told[0] == 0 && t.told[1] == 720 && t.told[2] == 720 && t.misplaced == 0,
              Text("r8 the eyes not side by side, no picture counted: each its own eye by the picture's halves from the first picture: %s", Is(t).c_str()));
        // Side by side and none counted, from a scene's end on: the first picture is told by the count that isn't there, the next ones by the halves.
        for (const float arms : {40.0f, 55.0f, kPictureFov}) {
            Skin old, own;
            old.on = false;
            Shot lost = Play(24, 8, 53.0f);
            lost.unseen = true, lost.arms = arms;
            std::string line;
            for (Skin* s : {&old, &own})
                Played(*s, 24, 8), s->Away(900, true), s->said.clear();
            const Tally o = old.Run(30, lost), one = own.Frame(lost), rest = own.Run(300, lost);
            const handview::Sum m = own.said.size() == 1 ? own.said[0] : handview::Sum{};
            char said[1600] = "";
            handview::Say(m, true, said, sizeof(said));
            const Shot back = Play(24, 8);
            own.Frame(back);  // (a count again: known when the picture is over)
            const Tally counted = own.Run(30, back);
            Check(o.wrong == 30 * 24 && one.wrong <= 24 && AllRight(rest) && AllRight(counted) && !handview::Right(m) &&
                      std::string(said).find("NOT MEASURED") != std::string::npos,
                  Text("r8 side by side and none counted, the arms at %.0f degrees: one picture told the left eye for both (%u draws), then each its own by the halves (%s); the word at 0 "
                       "one eye's place for both in all 30; the line never says right (%u draws in no eye's scene); counted again, by the count",
                       arms, one.wrong, Is(rest).c_str(), m.total.noEye));
        }
    }
    {
        // bf3vr_1216_2354_films_eyebypicture.log, 23:19:15.536 to .945, frames 2317 to 2321: each of the eight uploads "(N pictures out so far" and "-> eye N".
        const char* const logged[5] = {"00001111", "00001111", "00001111", "00001111", "00001111"};
        Skin s;
        Played(s, 24, 8);
        bool same = true, told = true, halved = true;
        handview::Halves halves;
        for (int i = 0; i < 8; ++i)
            halves.Next();
        halves.End();
        for (const char* picture : logged) {
            s.Frame(Play(24, 8));
            same = same && s.order == picture;
            for (int k = 0; k < 8; ++k) {
                const int gone = picture[k] - '0', eye = gone;  // (the log's eye the same as its count in all 40)
                const int half = halves.Next();
                told = told && eyeorder::Eye(gone, k, 8) == eye && handview::Tell(true, true, false, 1, gone, half) == eye;
                halved = halved && half == eye && handview::Tell(true, true, false, 1, -1, half) == eye;
            }
            halves.End();
        }
        Check(same && told && halved, Text("r9 the views' order as traced on 2026-12-16 23:19:15 (%s, five pictures): the replays' pictures have it; each view told as logged by the count, "
                                           "and by the halves without one", s.order.c_str()));
    }
    {
        // The run's first level begins with a scripted camera whose end ramps, no view ever noted: the 105.9 degrees the log has the arms at in a scene.
        Skin old, now;
        old.on = false;
        Tally o, n;
        for (Skin* s : {&old, &now}) {
            s->Away(900, true), s->nextLook = s->frame + 100;
            Shot shot = Play(24, 8, 53.0f);
            shot.arms = kPictureFov;
            (s == &old ? o : n) = s->Run(70, shot);
        }
        const Tally later = now.Run(30, Play(24, 8));
        Check(o.unplaced == 70 * 48 && n.unplaced == 0 && AllRight(n) && n.told[1] == 70 * 24 && AllRight(later),
              Text("r10 no view noted yet in the run: with the word at 0 %u of 3360 draws left as the game has them; at 1 %u, %s", o.unplaced, n.unplaced, Is(n).c_str()));
    }
}

void HandOver(bool on, const std::function<void(Skin&)>& away, handview::Why why, bool right, const char* what) {
    char line[1600] = "";
    Skin s;
    s.on = on;
    Played(s, 24, 8);
    s.Run(300, Play(24, 8));  // (the run's own start said)
    s.said.clear();
    away(s);
    s.nextLook = s.frame + 80;
    s.Run(300, Play(24, 8));
    const bool one = s.said.size() == 1;
    const handview::Sum m = one ? s.said[0] : handview::Sum{};
    const int length = one ? handview::Say(m, on, line, sizeof(line)) : 0;
    const std::string t = line;
    const bool words = t.find(right ? ": right in both eyes. The first 3.0 s, " : ": NOT right in both eyes. The first 3.0 s, ") != std::string::npos &&
                       t.find(on ? "handeyes 1" : "handeyes 0") != std::string::npos && length > 0 && length < 1500;
    const bool numbers = m.why == why && m.pictures >= 216 && m.pictures <= 218 && m.total.Drawn(0) == m.total.Drawn(1) && m.oneEye == 0 && m.measured == m.pictures &&
                         std::fabs(m.firstApart - (right ? kEyes : 0.0f)) < 1e-4f && (m.apartWrong > 0) == !right &&
                         (m.placeWrong > 0) == !right && (right ? m.total.place < 1e-5f : m.total.place > 0.1f) && (on || m.total.missed == 0) &&
                         t.find("not found with handeyes 0") == (on ? t.find(Text("(%u of them", m.total.missed)) + Text("(%u of them ", m.total.missed).size() : std::string::npos);
    Check(one && words && numbers && handview::Right(m) == right, Text("w1 %s, the word at %d: %s", what, on ? 1 : 0, one ? line : Text("%zu lines", s.said.size()).c_str()));
}

void Lines() {
    using handview::Why;
    const auto scene = [](Skin& s) { s.Run(13, Scene(24, 8)), s.Away(2000, true); };
    const auto load = [](Skin& s) { s.Away(1500); };
    const auto seat = [](Skin& s) { s.Away(1500, false, true); };
    HandOver(false, load, Why::kAway, false, "a load");
    HandOver(true, load, Why::kAway, true, "a load");
    HandOver(true, seat, Why::kSeat, true, "a seat");
    HandOver(false, scene, Why::kScene, false, "a scene");
    HandOver(true, scene, Why::kScene, true, "a scene");
    // The arms at the picture's field of view through the ramp, should they come so: left as they are, told and put by their own constants.
    {
        Skin s;
        Played(s, 24, 8), s.Away(1500, true), s.said.clear();
        Tally t;
        Shot wide = Play(24, 8, 53.0f);
        wide.arms = kPictureFov;
        t += s.Run(70, wide), t += s.Run(200, Play(24, 8));
        const handview::Sum m = s.said.size() == 1 ? s.said[0] : handview::Sum{};
        Check(AllRight(t) && s.said.size() == 1 && handview::Right(m) && m.total.wide == 70 * 8 && m.total.ownRead == 70 * 48 && m.total.widened == 0,
              Text("w1 the arms' views at the picture's field of view through the ramp: right from the first picture, %u views left as they are, %u draws put by them", m.total.wide,
                   m.total.ownRead));
        Skin r;
        Played(r, 24, 8), r.Away(1500, true), r.said.clear();
        for (int i = 0; i < 260; ++i)
            r.Frame(Play(24, 8, i < 70 ? 52.8f + 2.0f * static_cast<float>(i) / 70.0f : 55.0f));
        const handview::Sum n = r.said.size() == 1 ? r.said[0] : handview::Sum{};
        Check(handview::Right(n) && n.total.widened == 70 * 8 && std::fabs(handview::Degrees(n.total.from[0]) - 55.0) < 0.01 && n.total.ownRead == 0,
              Text("w1 the ride's ramp: %u views widened from another field of view, %.1f degrees", n.total.widened, handview::Degrees(n.total.from[0])));
    }
    // The hands' first draw a picture before the scene's end (the ride's, both times it was logged), and hands drawn all through one.
    HandOver(true, [](Skin& s) { s.Away(2000, true), s.Frame(Scene(16, 8)); }, Why::kScene, true, "the gun first drawn in the scene's last picture");
    HandOver(true, [](Skin& s) { s.Run(200, Scene(24, 8)); }, Why::kScene, true, "a scene with the hands in it all through");
    Skin s;
    Played(s, 24, 8), s.Run(300, Play(24, 8));
    const size_t start = s.said.size();
    s.Run(4, Play(0, 4)), s.Run(100, Play(24, 8));
    s.Away(29), s.Run(100, Play(24, 8));
    Shot zoom = Play(24, 8, 20.0f);
    zoom.arms = 40.0f;
    s.Run(300, zoom), s.Run(100, Play(24, 8));
    s.Run(13, Scene(24, 8)), s.Away(500, true);
    const size_t none = s.said.size();
    s.Run(50, Play(24, 8)), s.Away(400);
    const bool gone = s.said.size() == none + 1 && s.said.back().gone && s.said.back().pictures == 50;
    Check(start == 1 && none == start && gone,
          Text("w1 none for a gun switch, a zoom or a scene's start (%zu after the run's own first); the hands gone again within the 3 s: said then", none - start));
}

// The verdict (handview::Judge) on 3 s of play after a load, each picture as change makes it.
handview::Sum Watched(const std::function<void(handview::Picture&, int)>& change, int pictures = 230) {
    handview::Watch w;
    handview::Sum out;
    for (int i = 0; i < pictures; ++i) {
        handview::Picture p;
        for (int e = 0; e < 2; ++e) {
            p.draws[e][e + 1] = 24;
            p.have[e] = true;
            p.hand[e][0] = kHand[0] - kOffset[e], p.hand[e][1] = kHand[1], p.hand[e][2] = kHand[2];
        }
        p.matched = 8;
        change(p, i);
        if (handview::Step(w, p, true, false, false, kEyes, i * 1000.0 / 72.0, out))
            return out;
    }
    return out;
}
void Verdicts() {
    using handview::Picture;
    using handview::Verdict;
    const auto none = [](Picture& p, int e) {
        for (uint32_t& n : p.draws[e])
            n = 0;
        p.have[e] = false;
    };
    const struct {
        const char* what;
        std::function<void(Picture&, int)> change;
        Verdict verdict;
        const char* words;
    } cases[] = {
        {"all as it should be", [](Picture&, int) {}, Verdict::kRight, ": right in both eyes. "},
        {"no hand in the left eye for the 3 s", [&](Picture& p, int) { none(p, 0); }, Verdict::kWrong, ": NOT right in both eyes. "},
        {"no hand in the right eye for the 3 s", [&](Picture& p, int) { none(p, 1); }, Verdict::kWrong, ": NOT right in both eyes. "},
        {"the first picture's hands in the right eye alone", [&](Picture& p, int i) { i ? void() : none(p, 0); }, Verdict::kOnePicture, " but for ONE picture"},
        {"two pictures' hands in the right eye alone", [&](Picture& p, int i) { i > 1 ? void() : none(p, 0); }, Verdict::kWrong, ": NOT right in both eyes. "},
        // (2026-12-22 00:45:37, 00:53:05, 00:56:55, 00:57:53, 00:59:26, 01:00:11, 01:01:16: "the first picture 7 and 9", a black arm in the left eye alone in the film)
        {"7 and 9 draws in the first picture, as logged on 2026-12-22", [](Picture& p, int i) { i ? void() : void((p.draws[0][1] = 7, p.draws[1][2] = 9)); }, Verdict::kOnePicture,
         " but for ONE picture"},
        {"more draws in the right eye all through", [](Picture& p, int) { p.draws[1][2] = 26; }, Verdict::kWrong, ": NOT right in both eyes. "},
        {"nothing measured", [](Picture& p, int) { p.have[0] = p.have[1] = false; }, Verdict::kNotMeasured, ": NOT MEASURED in both eyes"},
        {"a picture not measured", [](Picture& p, int i) { p.have[1] = i != 40; }, Verdict::kNotMeasured, ": NOT MEASURED in both eyes"},
        {"a draw whose view couldn't be read", [](Picture& p, int i) { p.unread = i == 9; }, Verdict::kNotMeasured, ": NOT MEASURED in both eyes"},
        {"no draw in an eye's scene, no picture counted", [&](Picture& p, int) { none(p, 0), none(p, 1), p.noEye = 48; }, Verdict::kNotMeasured, ": NOT MEASURED in both eyes"},
        {"draws after both pictures besides", [](Picture& p, int) { p.noEye = 6; }, Verdict::kRight, ": right in both eyes. "},
        {"a draw told neither eye", [](Picture& p, int i) { p.draws[0][0] = i == 5, p.draws[0][1] -= i == 5; }, Verdict::kWrong, ": NOT right in both eyes. "},
        {"the arms too big for a second", [](Picture& p, int i) { p.narrow = i < 72 ? 48 : 0; }, Verdict::kWrong, ": NOT right in both eyes. "},
        {"the game's own zoom held", [](Picture& p, int i) { p.zoom = i > 72 ? 48 : 0; }, Verdict::kRight, ": right in both eyes. "},
    };
    for (const auto& c : cases) {
        const handview::Sum s = Watched(c.change);
        char line[1600] = "";
        handview::Say(s, true, line, sizeof(line));
        Check(handview::Judge(s) == c.verdict && handview::Right(s) == (c.verdict == Verdict::kRight) && s.endMs > 2900.0 && std::strstr(line, c.words),
              Text("w2 %s: \"%.*s\"", c.what, static_cast<int>(std::strcspn(std::strstr(line, "handeyes 1: ") ? std::strstr(line, "handeyes 1: ") + 12 : line, ".")),
                   std::strstr(line, "handeyes 1: ") ? std::strstr(line, "handeyes 1: ") + 12 : line));
    }
    // The left eye's draws missing in the game's own order, by the replay: not a count set by hand.
    Skin s;
    Played(s, 24, 8), s.Away(1500), s.said.clear();
    Shot lone = Play(24, 8);
    lone.draws[0] = 0;
    s.Run(260, lone);
    const handview::Sum m = s.said.size() == 1 ? s.said[0] : handview::Sum{};
    Check(handview::Judge(m) == Verdict::kWrong && m.total.Drawn(0) == 0 && m.oneEye == m.pictures && m.measured == 0,
          Text("w2 a load, then no draw in the left eye: not right (%u pictures, %u with one eye's alone)", m.pictures, m.oneEye));
}

void Wiring() {
    const std::string skin = Source("skin.cpp"), run = Source("handviewrun.h");
    if (skin.empty() || run.empty()) {
        ++g_skipped;
        std::printf("SKIP  s1 the wiring: run from the project's folder\n");
        return;
    }
    const std::string arms = Body(skin, "\nbool ToArms(skin::HandTargets& t"), fix = Body(skin, "\nvoid RescaleProjections("), view = Body(skin, "\nbool HandEyesView("),
                      draw = Body(skin, "\nbool ViewOfDraw(ID3D11DeviceContext* ctx, float* vp, int& eye, float* viewToArms) {"),
                      own = Body(skin, "\nbool OwnView(ID3D11Buffer* const* bound, int& eye, float* viewToArms, float* vp) {"),
                      upload = Body(skin, "\nvoid HandleUpload(const PendingMap& p) {"), update = Body(skin, "\nvoid Update() {"), words = Body(skin, "\nvoid ReadWeaponSelection() {");
    Check(InOrder(arms, {"if (!g_haveViewToArms && !OwnView(bound, viewEye, v, nullptr)) {", "return false;", "viewEye = view.eye;", "OwnView(bound, viewEye, v, nullptr);", "WorldViewLocked(v, seenFrom", "v[i * 4 + 3] -= v[i * 4] * offset;",
                         "NoteHandDraw(t, views::Active() ? viewEye : -1);\n    return true;"}) &&
              InOrder(draw, {"eye = view.eye;", "found = OwnView(bound, eye, viewToArms, vp) || found;", "b->Release();"}),
          "s1 skin.cpp's ToArms and ViewOfDraw ask OwnView after the slots, before the view is used; ToArms' last word is the test line's");
    Check(InOrder(own, {"scopeview::Drawing()", "bound[i] == t_viewConstants.resource", "t_viewConstants.noted || !handviewrun::On()",
                        "handview::Tell(true, true, false, eye, handviewrun::Pictures(), t_viewConstants.half)", "handview::ReadView(f, view)", "scenestart::WhereIs(at)"}) &&
              InOrder(upload, {"viewturn::ReadPerView(", "LockBody(data, p.size);", "SeatBody(data, p.size);", "const uint32_t notedBefore = g_viewUploads",
                               "const bool kept = p.size == viewturn::kPerViewBytes && g_sizeMatched[SizeBucket(p.size)]",
                               "RescaleProjections(data, p.size, kSmall);", "HandEyesView(data, notedBefore, kept)", "t_uploadResource = nullptr;", "t_viewConstants.noted = noted;",
                               "std::memcpy(t_viewConstants.bytes, data, p.size);"}),
          "s1 the view kept as it went to the card with whether it was noted, after the body lock, the seat and the FOV fix; OwnView reads that copy alone");
    Check(InOrder(fix, {"!g_sizeMatched[bucket]", "size == viewturn::kPerViewBytes && handviewrun::On()", "return;"}) &&
              InOrder(view, {"t_viewConstants.half = handviewrun::ByHalves(", "handviewrun::NoteMatched(kept, g_scanAll.load(std::memory_order_relaxed));", "!handviewrun::On() || camera::BodyTurnWanted() || mountseat::InVehicle() || mountseat::Seated()",
                             "handview::OursInPlay(eye, cameras, count)", "!handviewrun::Unsettled()", "fov != viewturn::kFovWidened", "NoteFirstPersonView(f + handview::kViewProjection",
                             "viewturn::WidenPerView(f, wide, game, from);"}),
          "s1 the views' size always looked at; another field of view noted before it's widened, on foot, in play, unsettled alone");
    Check(InOrder(update, {"++g_frameSerial;", "handviewrun::OnFrame(camera::BodyTurnWanted(), mountseat::InVehicle() || mountseat::Seated());"}) &&
              InOrder(words, {"handviewrun::ReadWords(\"\");", "return;", "handviewrun::ReadWords(text);", "for (char* line = text;"}) && handview::kOnByDefault &&
              InOrder(run, {"int Counted(int pictures) { return On() ? handview::Telling(pictures, g_uncounted.load(std::memory_order_relaxed)) : pictures; }",
                            "int Pictures() { return Counted(views::RightEyeAtLeft() ? overlay::EyePicturesSoFar() : -1); }", "int on = handview::kOnByDefault;",
                            "WordAt(text, \"handeyes\")", "handview::Step(g_counting, drawn, overlay::LastFramePictures());", "g_halves.End();"}) &&
              Times(skin, "eyeorder::Eye(handviewrun::Counted(pictures), k, n)") == 1,
          "s1 stepped once a picture, with what was counted in it; the noted views' eyes by the same count; the word read with and without weapon.txt, on with no line");
    Check(Times(skin, "handviewrun::OnFrame(") == 1 && handview::kView == viewturn::kViewAt && handview::kProjection == viewturn::kProjectionAt &&
              handview::kViewProjection == viewturn::kViewProjectionAt && handview::kPerViewSize == viewturn::kPerViewBytes,
          "s1 the places in the upload as viewturn.h has them");
}
}  // namespace

int main() {
    Views();
    Replays();
    Lines();
    Verdicts();
    Wiring();
    std::printf("%d checks, %d failed, %d skipped\n", g_checks, g_failed, g_skipped);
    return g_failed;
}
