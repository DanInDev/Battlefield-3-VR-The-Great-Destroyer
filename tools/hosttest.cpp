// Hosting a gun that lies (src/hostrules.h, src/gunhost.cpp), without the game.
//   h1-h13, the pure rules: a draw's bones on the gun's frame and placed again (moved whole with the frame, zeros kept, bit for bit with an exact
//   pose), the gun's frame in a draw's space with the origins' whole metres, what becomes of a lying gun at a change of gun (flow (b)'s keep, the
//   spent AT4's junk, as before otherwise), the constant buffers' rules, the relaxed depth test (and its reversed depth), a pass and once in it, the
//   hosted list against loose's own results (an origin's metre jump, gone, broken numbers), the rehost after a new life, loose's SetKeep (a gun
//   made junk goes after its time as a magazine does, seen or not; a magazine kept lies on); h14-h16 (the review of d43b6df): where a view slot is bound
//   from (a pixel shader's from the vertex shader's, else as kept), a depth draw only after its colour draws in that eye, a draw noted lately.
//   w1-w14, the graphics part on a software graphics card (WARP), the game's way of drawing a first-person gun mimicked (a skinned mesh, its bones
//   in a 4096-byte per-draw block, its 352-byte view constants, its material's constants, a texture, a depth pass then a colour pass into three
//   targets testing its depth EQUAL, stencil 32): a lying gun's draws kept as the mod draws them (gunhost::Begin, Note, End), then drawn by Host
//   right after another gun's draws in each pass: the same pixels as the game's own draws of it (an exact pose: bit for bit), moved with its body,
//   drawn with the host pass's own view, its material's constants and mesh as kept though the game's changed, on a deferred context too; every
//   state Host touches put back; nothing drawn into another kind of pass, nor without view constants of their size; its colour without its depth
//   pass hosted (relaxed: drawn; exact: not); the notes' overflow and cancel; Sweep and Clear.
//   w15-w20, the review of d43b6df: a stale view in a pixel shader's slot gone in the host pass (its colour drawn with the vertex shader's view, no
//   depth-only pixels), a pixel shader's view of a size the pass hasn't (drawn with the kept one), its depth draws only after its colour draws in
//   that eye (never a silhouette), a part the game stopped drawing left out then let go of (none churned at a new time it lies), the game's
//   vertex buffer put in another's place (its copies stay two), the Mk11's nine draws of the mod's for one kept (more than twelve: refused, said).
//   h17-h18, w21-w24, a place on the body (#61, for #55's sling and hip): its frame in the room (bodyzones' yaw, BodyPoint, SlotModelPoint) and in a draw
//   through the head (carried with the head and body, turned against a head turned alone); the kept gun hosted there in both eyes, where the test's
//   own vectors put it and as the game's own draws of it there, every state put back, a part not noted lately left out, its depth only after its colour.
//   h25-h27, the grenade in the hand (src/grenadedraw.h): the palette of bones given in the draw's space (the first n as given, every other zero, the
//   block's tail kept), the kinds pinned for the run (never let go by the idle rule nor the cap), a made state taken only while the game's isn't kept,
//   the runs of a draw's indices a part of the mesh takes (hostrules::Cut).
//   w25-w28, on WARP: the game's own draw kept as the game drew it (gunhost::KeepAsDrawn: one sub-draw, its mesh copied), drawn by HostBones at bones
//   given (the same pixels as the game's own draws there, its depth after its colour in that eye), its second bone folded away (n 1: the pin and ring
//   apart from the body), pinned through Sweep's idle rule, let go by Clear. w25: drawn in two parts by runs of its indices (the grenade without its pin,
//   its pin and ring alone): together the same pixels as the whole, each alone its own part only.
// Prints PASS or FAIL per check; the exit code is the failures. WARP not there: the w checks are skipped (said).

#include <atomic>
#include <memory>
#include <thread>
#include <windows.h>

#include <d3d11.h>
#include <d3dcompiler.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

#include "../src/bodyzones.h"
#include "../src/gunbody.h"
#include "../src/gunhost.h"
#include "../src/gunhostdisk.h"
#include "../src/shadercode.h"
#include "../src/hostrules.h"
#include "../src/loose.h"

namespace {

int g_failures = 0, g_checks = 0;
void Check(bool ok, const char* what) {
    ++g_checks;
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok)
        ++g_failures;
}
template <typename... Args>
void CheckF(bool ok, const char* format, Args... args) {
    char what[600];
    std::snprintf(what, sizeof(what), format, args...);
    Check(ok, what);
}

constexpr float kPi = 3.14159265f;

void Identity(float* m) {
    const float id[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    std::memcpy(m, id, sizeof(id));
}
// A turn of angle about the unit axis a, then a move (row-major 3x4).
void Pose(float* m, const float* a, float angle, float x, float y, float z) {
    const float c = std::cos(angle), s = std::sin(angle), u = 1.0f - c;
    const float r[12] = {u * a[0] * a[0] + c,        u * a[0] * a[1] - s * a[2], u * a[0] * a[2] + s * a[1], x,
                         u * a[0] * a[1] + s * a[2], u * a[1] * a[1] + c,        u * a[1] * a[2] - s * a[0], y,
                         u * a[0] * a[2] - s * a[1], u * a[1] * a[2] + s * a[0], u * a[2] * a[2] + c,        z};
    std::memcpy(m, r, sizeof(r));
}
float MaxDiff(const float* a, const float* b, int n) {
    float d = 0.0f;
    for (int i = 0; i < n; ++i)
        d = std::max(d, std::fabs(a[i] - b[i]));
    return d;
}
void Transform(const float* m, const float* p, float* out) {
    for (int i = 0; i < 3; ++i)
        out[i] = m[i * 4] * p[0] + m[i * 4 + 1] * p[1] + m[i * 4 + 2] * p[2] + m[i * 4 + 3];
}

// ---------------------------------------------------------------- loose's ground for h12, h13
int Flat(void*, const float*, loose::Plane* planes, int most) {
    if (most < 1)
        return 0;
    planes[0] = loose::Plane{};
    planes[0].normal[1] = 1.0f;
    planes[0].firm = true;
    return 1;
}
loose::Frame LooseFrame(const float* look) {
    loose::Frame f;
    f.dt = 1.0f / 72.0f;
    Identity(f.roomToArms);
    f.floor = &Flat;
    f.eye[0] = 0.0f, f.eye[1] = 1.6f, f.eye[2] = 0.0f;
    f.look[0] = look[0], f.look[1] = look[1], f.look[2] = look[2];
    return f;
}

void PureChecks() {
    const float axis[3] = {0.267261f, 0.534522f, 0.801784f};  // (1 2 3) made unit
    // ---- h1: bones on the gun's frame and placed again ----
    {
        float pose[12], bones[hostrules::kBones * 12], rel[hostrules::kBones * 12], back[hostrules::kBones * 12];
        Pose(pose, axis, 0.7f, -0.41f, 0.92f, 1.3f);
        for (int k = 0; k < hostrules::kBones; ++k) {
            float local[12];
            Pose(local, axis, 0.01f * static_cast<float>(k), 0.01f * k, -0.02f * k, 0.03f);
            hostrules::Compose(pose, local, bones + k * 12);
        }
        std::memset(bones + 7 * 12, 0, 48);  // a part folded onto one point
        float hidden[12] = {1e-4f, 0, 0, 0.2f, 0, 1e-4f, 0, 0.1f, 0, 0, 1e-4f, 0.3f};  // the game's own "hidden": a scale of 1e-4
        hostrules::Compose(pose, hidden, bones + 9 * 12);
        const bool ok = hostrules::Rel(pose, bones, hostrules::kBones, rel);
        hostrules::Place(pose, rel, hostrules::kBones, back);
        float worst = 0.0f;
        for (int k = 0; k < hostrules::kBones; ++k)
            if (k != 7)
                worst = std::max(worst, MaxDiff(bones + k * 12, back + k * 12, 12));
        CheckF(ok && worst < 2e-6f, "h1 a palette's bones on the gun's frame and placed again by the same pose: back within %.1e (2e-6)", worst);
        CheckF(hostrules::AllZero(rel + 7 * 12) && hostrules::AllZero(back + 7 * 12), "h1 ... a bone all zeros (a part folded onto one point) stays all zeros");
        CheckF(MaxDiff(rel + 9 * 12, hidden, 12) < 1e-6f, "h1 ... the game's hidden part (a scale of 1e-4) kept as it was on the frame (%.1e off)", MaxDiff(rel + 9 * 12, hidden, 12));
        // One bone with a place of its own (#97: the defibrillator's other paddle in the other hand): that bone alone, never one folded away or out of range.
        float other[12];
        Pose(other, axis, -0.6f, 3.0f, -1.0f, 2.0f);
        std::vector<float> was(back, back + hostrules::kBones * 12);
        hostrules::PlacePart(other, 1, rel, hostrules::kBones, back);
        const bool own = std::memcmp(back + 12, other, sizeof(other)) == 0;
        std::memcpy(back + 12, was.data() + 12, sizeof(other));
        const bool alone = std::memcmp(back, was.data(), was.size() * sizeof(float)) == 0;
        hostrules::PlacePart(other, 7, rel, hostrules::kBones, back);
        hostrules::PlacePart(other, -1, rel, hostrules::kBones, back);
        hostrules::PlacePart(other, hostrules::kBones, rel, hostrules::kBones, back);
        hostrules::PlacePart(nullptr, 1, rel, hostrules::kBones, back);
        CheckF(own && alone && std::memcmp(back, was.data(), was.size() * sizeof(float)) == 0,
               "h1 ... one bone put somewhere of its own: it alone; a folded one, none, one past the palette and no pose change nothing");
        float flat[12] = {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0};
        CheckF(!hostrules::Rel(flat, bones, 1, rel), "h1 ... a pose that can't be inverted (flat): nothing");
        float broken[12];
        std::memcpy(broken, pose, sizeof(broken));
        broken[3] = std::nanf("");
        CheckF(!hostrules::Rel(broken, bones, 1, rel), "h1 ... a pose with a number not finite: nothing");
        // An exact pose (a quarter turn, moves of whole halves and quarters): bit for bit.
        float exact[12] = {0, -1, 0, -0.25f, 1, 0, 0, 0.5f, 0, 0, 1, 0.125f}, ebones[24], erel[24], eback[24];
        float a[12] = {1, 0, 0, 0.5f, 0, 1, 0, 0.25f, 0, 0, 1, 0}, b[12] = {0, 0, 1, 0, 0, 1, 0, 0.125f, -1, 0, 0, 0.5f};
        hostrules::Compose(exact, a, ebones);
        hostrules::Compose(exact, b, ebones + 12);
        hostrules::Rel(exact, ebones, 2, erel);
        hostrules::Place(exact, erel, 2, eback);
        CheckF(std::memcmp(ebones, eback, sizeof(ebones)) == 0, "h1 ... with an exact pose (a quarter turn, moves of halves and quarters): bit for bit");
    }
    // ---- h2: moved whole with the frame ----
    {
        float p1[12], p2[12], bone[12], rel[12], moved[12], local[12];
        Pose(p1, axis, 0.3f, 0.1f, 0.2f, 0.3f);
        Pose(p2, axis, -1.1f, 2.5f, -0.4f, 7.0f);
        Pose(local, axis, 0.2f, 0.05f, 0.1f, 0.6f);
        hostrules::Compose(p1, local, bone);
        hostrules::Rel(p1, bone, 1, rel);
        hostrules::Place(p2, rel, 1, moved);
        float want[12];
        hostrules::Compose(p2, local, want);
        CheckF(MaxDiff(moved, want, 12) < 4e-6f, "h2 a bone kept at one pose and placed at another moves whole with the gun's frame (%.1e off)", MaxDiff(moved, want, 12));
        const float point[3] = {0.01f, 0.02f, 0.7f};
        float onFrame[3], world1[3], world2[3];
        Transform(local, point, onFrame);
        Transform(p2, onFrame, world1);
        Transform(moved, point, world2);
        CheckF(MaxDiff(world1, world2, 3) < 4e-6f, "h2 ... a vertex of it lands where the frame's move puts it (%.1e m)", MaxDiff(world1, world2, 3));
    }
    // ---- h3: the gun's frame in a draw's space, the origins' metres ----
    {
        float drawn[12], bone[12], out[12], want[12];
        Identity(drawn);
        Pose(bone, axis, 0.4f, 0.3f, -0.2f, 0.1f);
        const int origin[3] = {-1450, 94, -2014};
        const float seen[3] = {-1451.0f, 94.0f, -2013.0f};
        hostrules::FrameInDraw(drawn, bone, origin, seen, out);
        std::memcpy(want, bone, sizeof(want));
        want[3] += 1.0f, want[11] -= 1.0f;
        CheckF(MaxDiff(out, want, 12) < 1e-6f, "h3 loose's pose with its origin (-1450 94 -2014) in a draw whose origin is (-1451 94 -2013): moved by (1 0 -1) m");
        float turn[12];
        Pose(turn, axis, 1.2f, 0.5f, 0.6f, 0.7f);
        hostrules::FrameInDraw(turn, bone, origin, seen, out);
        hostrules::Compose(turn, want, want);
        CheckF(MaxDiff(out, want, 12) < 1e-6f, "h3 ... then through that draw's way from the world (skin.cpp ToArms's lying launcher's): %.1e off", MaxDiff(out, want, 12));
    }
    // ---- h4: the same inputs, the same bits (a depth draw's and a colour draw's bones of one bone, placed in one pass of one eye) ----
    {
        float pose[12], host[12], bone[12], rel[12], a[12], b[12];
        Pose(pose, axis, 0.9f, -0.31f, 0.27f, 0.6f);
        Pose(host, axis, -0.2f, 0.8f, 0.3f, -1.2f);
        Pose(bone, axis, 0.33f, 0.2f, 0.1f, 0.4f);
        hostrules::Compose(pose, bone, bone);
        hostrules::Rel(pose, bone, 1, rel);
        hostrules::Place(host, rel, 1, a);
        float rel2[12];
        hostrules::Rel(pose, bone, 1, rel2);
        hostrules::Place(host, rel2, 1, b);
        CheckF(std::memcmp(a, b, sizeof(a)) == 0, "h4 a bone kept from the same draw and placed by the same pose twice: bit for bit (a depth draw's and a colour draw's of one eye alike)");
    }
    // ---- h5: what becomes of a lying gun at a change of gun ----
    {
        using hostrules::Fate;
        hostrules::FateIn base;
        base.on = true, base.lies = true, base.ready = true, base.slotsRead = 4, base.inSlots = true;
        hostrules::FateIn in = base;
        in.taken = true;
        CheckF(hostrules::AtChange(in) == Fate::kKeep, "h5 flow (b): a scene's gift took its slot: kept lying, drawn by the mod till the game gives it back");
        in = base, in.inSlots = false;
        CheckF(hostrules::AtChange(in) == Fate::kJunk, "h5 the spent AT4 thrown, the kit's M4A1 back: its gun in none of the slots: junk (its time as a magazine's, then gone)");
        in = base;
        CheckF(hostrules::AtChange(in) == Fate::kAsBefore, "h5 a dropped gun of another slot (the Mk11 while the D-pad brings the M4A1): in its slot still: as before");
        in = base, in.inSlots = false, in.slotsRead = 0;
        CheckF(hostrules::AtChange(in) == Fate::kAsBefore, "h5 ... no slot read (no soldier, the read failing): never junk, as before");
        in = base, in.taken = true, in.on = false;
        CheckF(hostrules::AtChange(in) == Fate::kAsBefore, "h5 lyinghost 0: flow (b) as before (nothing drawn meanwhile)");
        in = base, in.taken = true, in.ready = false;
        CheckF(hostrules::AtChange(in) == Fate::kAsBefore, "h5 its draws not kept (none lying lately, not a held gun's): as before");
        in = base, in.taken = true, in.lies = false;
        CheckF(hostrules::AtChange(in) == Fate::kAsBefore, "h5 nothing lying: as before");
        in = base, in.inSlots = false, in.retired = true;
        CheckF(hostrules::AtChange(in) == Fate::kAsBefore, "h5 in a pickup the game swapped it into (the game draws it there): as before");
    }
    // ---- h6: the constant buffers' rules ----
    {
        using hostrules::Cb;
        CheckF(hostrules::RuleOf(true, 4096, false, true, false) == Cb::kPalette && hostrules::RuleOf(true, 4096, true, true, false) == Cb::kPalette,
               "h6 the game's per-draw block bound for the draw: the mod's bones (whatever else it looks like)");
        CheckF(hostrules::RuleOf(true, 352, false, false, false) == Cb::kView && hostrules::RuleOf(true, 80, true, false, false) == Cb::kView,
               "h6 the 352-byte view constants, or a buffer the first-person views went into: the pass's own");
        CheckF(hostrules::RuleOf(true, 64, false, false, true) == Cb::kOriginal, "h6 an immutable one: the game's own (it can't change)");
        CheckF(hostrules::RuleOf(true, 64, false, false, false) == Cb::kCopy && hostrules::RuleOf(true, 4096, false, false, false) == Cb::kCopy,
               "h6 any other (a material's, another 4096-byte block): copied on the card as it was for that draw");
        CheckF(hostrules::RuleOf(false, 352, true, true, true) == Cb::kNone, "h6 nothing bound: nothing");
    }
    // ---- h7: the relaxed depth test ----
    {
        hostrules::Depth equal;
        equal.enable = true, equal.writes = false, equal.func = hostrules::kEqual;
        const hostrules::Depth r = hostrules::Relaxed(equal, false, hostrules::kLess);
        CheckF(r.func == hostrules::kLessEqual && r.writes && r.enable, "h7 a colour draw testing EQUAL against its depth pass: LESS_EQUAL, its depth written");
        const hostrules::Depth rr = hostrules::Relaxed(equal, false, hostrules::kGreaterEqual);
        CheckF(rr.func == hostrules::kGreaterEqual && rr.writes, "h7 ... with a reversed depth (its depth draws test GREATER_EQUAL): GREATER_EQUAL");
        const hostrules::Depth u = hostrules::Relaxed(equal, false, 0);
        CheckF(u.func == hostrules::kLessEqual, "h7 ... the depth's way not seen yet: LESS_EQUAL");
        const hostrules::Depth e = hostrules::Relaxed(equal, true, hostrules::kLess);
        CheckF(e.func == hostrules::kEqual && !e.writes, "h7 lyinghostexact 1: EQUAL, no depth written, as the game draws it");
        hostrules::Depth less;
        less.func = hostrules::kLess, less.writes = true;
        const hostrules::Depth l = hostrules::Relaxed(less, false, hostrules::kLess);
        CheckF(l.func == hostrules::kLess && l.writes, "h7 any other test (LESS, writing): as it was");
        hostrules::Depth off;
        off.enable = false, off.func = hostrules::kEqual;
        CheckF(hostrules::Relaxed(off, false, hostrules::kLess).func == hostrules::kEqual, "h7 depth not tested at all: as it was");
    }
    // ---- h8: a pass ----
    {
        hostrules::Pass gb;
        gb.targets = 3, gb.format[0] = 28, gb.format[1] = 24, gb.format[2] = 10;
        gb.depth = true, gb.depthFormat = 45, gb.width = 4320, gb.height = 2160, gb.samples = 1, gb.colour = true;
        hostrules::Pass same = gb, depthPass = gb, other = gb, smallPass = gb;
        depthPass.colour = false;
        other.format[2] = 28;
        smallPass.width = 2160;
        CheckF(hostrules::SamePass(gb, same) && hostrules::PassHash(gb) == hostrules::PassHash(same), "h8 the same targets and depth: the same pass, the same hash");
        CheckF(!hostrules::SamePass(gb, depthPass) && hostrules::PassHash(gb) != hostrules::PassHash(depthPass),
               "h8 the same targets bound with no colour written (a depth pass's): another pass");
        CheckF(!hostrules::SamePass(gb, other) && !hostrules::SamePass(gb, smallPass), "h8 a target of another format, a depth of another size: another pass");
    }
    // ---- h9: once a pass ----
    {
        hostrules::Once once;
        hostrules::PassKey k{100, 0x1234, 77};
        const bool first = once.First(k), again = once.First(k);
        hostrules::PassKey eye = k, pass = k, frame = k;
        eye.view = 0x5678, pass.pass = 78, frame.frame = 101;
        CheckF(first && !again, "h9 the gun the game draws drawn twice in one pass of one view: hosted once");
        CheckF(once.First(eye) && once.First(pass) && once.First(frame), "h9 ... the other eye's view, another pass, the next frame: each its own");
        for (uint32_t f = 200; f < 220; ++f)
            once.First(hostrules::PassKey{f, 1, 1});
        CheckF(once.First(k), "h9 ... and a pass remembered no longer than 16 passes back (a frame's are a handful)");
        // A gun given up for another: the game draws it lying till picture 9 and another gun from 14 on; asked at the arms' draws, as skin.cpp's HostGrabbed does.
        const uint32_t given = 19314, taken = 16398, elsewhere = 7000;
        int none[3] = {}, last = -9;
        uint32_t held = 0;
        for (int f = 0; f < 20; ++f) {
            const uint32_t draws = f < 10 ? given : f >= 14 ? taken : 0;  // (its draws come after the arms': not known yet)
            const uint32_t known = f - last <= 1 ? held : 0;
            none[0] += !hostrules::DrawnBeside(true, true, given, known) && draws != given;
            none[1] += !hostrules::DrawnBeside(true, false, given, known) && draws != given;
            none[2] += !hostrules::DrawnBeside(false, false, elsewhere, known);
            if (draws)
                last = f, held = draws;
        }
        CheckF(none[0] == 0 && none[1] == 1, "h9 ... a gun given up for another is drawn in every picture, that of the game's last draw's end too (%d without; one kept for its give-back %d)",
               none[0], none[1]);
        CheckF(none[2] == 0, "h9 ... and any other gun lying, over a switch (%d without)", none[2]);
    }
    // ---- h10, h11: the hosted list against loose's results ----
    {
        hostrules::List l;
        hostrules::Hosted a, b, z;
        a.looseId = 3, a.kind = 22194, a.keep = true, a.name = "M4A1";
        b.looseId = 5, b.kind = 15987, b.keep = false, b.name = "AT4";
        z.looseId = 0, z.kind = 1;
        CheckF(hostrules::Add(l, a) && hostrules::Add(l, b) && !hostrules::Add(l, a) && !hostrules::Add(l, z), "h10 two hosted; the same body twice, or none, refused");
        hostrules::Hosted more[3];
        for (int i = 0; i < 3; ++i)
            more[i].looseId = 10 + i, more[i].kind = 1;
        const bool third = hostrules::Add(l, more[0]), fourth = hostrules::Add(l, more[1]), fifth = hostrules::Add(l, more[2]);
        CheckF(third && fourth && !fifth && l.n == hostrules::kMostHosted, "h10 ... room for %d at once, no more", hostrules::kMostHosted);
        hostrules::Drop(l, 10), hostrules::Drop(l, 11);
        static loose::Result r;
        r = loose::Result{};
        r.poses = 2;
        r.pose[0].id = 3, Identity(r.pose[0].bone), r.pose[0].bone[3] = 0.25f;
        r.pose[1].id = 99;
        const int origin[3] = {7, 0, -3};
        int dropped[hostrules::kMostHosted] = {};
        int gone = hostrules::Refresh(l, r, origin, dropped);
        CheckF(gone == 1 && dropped[0] == 5 && l.n == 1 && l.h[0].looseId == 3 && l.h[0].have && l.h[0].bone[3] == 0.25f && l.h[0].origin[0] == 7 && l.h[0].origin[2] == -3,
               "h10 after loose's Step: the one among its poses takes its pose and that Step's origin; the one not among them (a new life's Clear) dropped, said");
        r.gone = 1, r.goneId[0] = 3;
        gone = hostrules::Refresh(l, r, origin, dropped);
        CheckF(gone == 1 && dropped[0] == 3 && l.n == 0, "h10 ... one told gone (no ground under it 5 s, a junk one's time lain) dropped though posed");
        hostrules::Add(l, a);
        r = loose::Result{};
        r.poses = 1, r.pose[0].id = 3, Identity(r.pose[0].bone), r.pose[0].bone[7] = std::nanf("");
        gone = hostrules::Refresh(l, r, origin, dropped);
        CheckF(gone == 1 && l.n == 0, "h10 ... a pose with a number not finite: dropped, never drawn torn");
        hostrules::RehostIn in;
        in.on = in.record = in.ready = in.body = in.placed = true, in.kind = 22194, in.drawn = 15987;
        const bool yes = hostrules::Rehost(in);
        in.drawn = 22194;
        const bool drawn = hostrules::Rehost(in);
        in.drawn = 15987, in.hosted = true;
        const bool hosted = hostrules::Rehost(in);
        in.hosted = false, in.ready = false;
        const bool unready = hostrules::Rehost(in);
        CheckF(yes && !drawn && !hosted && !unready, "h11 after a new life on its level (the RPG checkpoint): put down again while the game draws the AT4; not when the game "
               "draws the M4A1 itself, nor with a body hosted already, nor with nothing kept to draw it with");
    }
    // ---- h12: loose's SetKeep (a gun made junk) ----
    {
        loose::Clear();
        loose::SetLie(30.0f);
        const float lookAway[3] = {0.0f, 0.0f, -1.0f}, lookAt[3] = {0.0f, -0.8f, 0.6f};
        loose::Frame f = LooseFrame(lookAway);
        float bone[12];
        Identity(bone);
        bone[3] = 0.0f, bone[7] = 0.3f, bone[11] = 1.0f;  // (dropped 30 cm up, 1 m off along +z: away from a look along -z)
        const int gun = loose::Place(gunbody::kM416, 5, bone, 30, f);
        const loose::Spec* mag = loose::SpecFor("m4a1");
        float magBone[12];
        Identity(magBone);
        magBone[3] = 0.4f, magBone[7] = 0.3f, magBone[11] = 1.0f;
        const int kept = mag ? loose::Place(*mag, 1, magBone, 0, f) : 0;
        CheckF(gun && kept && !loose::SetKeep(12345, false), "h12 a gun and a magazine on the floor; an unknown body's keep: no such thing");
        auto run = [&](float seconds, const float* look) {
            loose::Frame step = LooseFrame(look);
            for (int i = 0; i < static_cast<int>(seconds * 72.0f); ++i)
                loose::Step(step);
        };
        run(5.0f, lookAway);
        loose::SetKeep(gun, false);  // (the kit took its gun back: junk)
        loose::SetKeep(kept, true);  // (a magazine made one that lies till it's taken)
        run(20.0f, lookAway);
        const bool gunAt25 = loose::Has(gun);
        run(10.0f, lookAt);  // (35 s: its 30 s from its rest are past: it goes, looked at too, into the ground: loosetest)
        const bool gunGone = !loose::Has(gun);
        CheckF(gunAt25 && gunGone, "h12 a gun made junk lies its 30 s from its rest (there at 25 s: looselie 30), then goes, looked at too (gone by 35 s)");
        run(7.0f, lookAway);
        CheckF(loose::Has(kept), "h12 ... a magazine made one that's kept lies on past its 30 s, unseen (42 s)");
        loose::SetLie(loose::kLieSeconds);
        loose::Clear();
    }
    // ---- h13: a hosted gun stays put in the world as the arms' space's origin jumps a metre ----
    {
        loose::Clear();
        const float look[3] = {0.0f, 0.0f, -1.0f};
        loose::Frame f = LooseFrame(look);
        float bone[12];
        Identity(bone);
        bone[7] = 0.3f, bone[11] = 1.0f;
        const int id = loose::Place(gunbody::kM416, 5, bone, 30, f);
        hostrules::List l;
        hostrules::Hosted h;
        h.looseId = id, h.kind = 12768, h.keep = true;
        hostrules::Add(l, h);
        for (int i = 0; i < 144; ++i)
            hostrules::Refresh(l, loose::Step(f), f.origin, nullptr);
        float before[12], after[12];
        const float drawn[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
        const float seen0[3] = {0.0f, 0.0f, 0.0f};
        hostrules::FrameInDraw(drawn, l.h[0].bone, l.h[0].origin, seen0, before);
        f.origin[0] = 1, f.origin[2] = -1;  // (the player walked across a metre line: the arms' space's origin jumps)
        hostrules::Refresh(l, loose::Step(f), f.origin, nullptr);
        const float seen1[3] = {1.0f, 0.0f, -1.0f};
        hostrules::FrameInDraw(drawn, l.h[0].bone, l.h[0].origin, seen1, after);
        float worldBefore[3] = {before[3], before[7], before[11]}, worldAfter[3] = {after[3] + 1.0f, after[7], after[11] - 1.0f};
        CheckF(l.n == 1 && MaxDiff(worldBefore, worldAfter, 3) < 1e-4f, "h13 the hosted gun where it lies in the world as the origin jumps a metre: %.2f mm apart",
               MaxDiff(worldBefore, worldAfter, 3) * 1000.0f);
        loose::Clear();
    }
    // ---- h14: where a kept draw's view slot is bound from in a host pass (the review of d43b6df) ----
    {
        using hostrules::ViewFrom;
        CheckF(hostrules::PickView(false, true, true, false) == ViewFrom::kSlot && hostrules::PickView(true, true, true, true) == ViewFrom::kSlot,
               "h14 a view of its size in its own slot: that one (either shader)");
        CheckF(hostrules::PickView(false, false, true, false) == ViewFrom::kStage && hostrules::PickView(true, false, true, true) == ViewFrom::kStage,
               "h14 ... else another slot of the same shader's that holds one");
        CheckF(hostrules::PickView(false, false, false, false) == ViewFrom::kNone, "h14 a vertex shader's with none of its size in its slots: not drawn (its place is its view)");
        CheckF(hostrules::PickView(true, false, false, true) == ViewFrom::kVertex,
               "h14 a pixel shader's with none in its slots (a stale view left bound, gone): the vertex shader's view of its size (the same pass and eye)");
        CheckF(hostrules::PickView(true, false, false, false) == ViewFrom::kKept, "h14 ... none there either: the one it was kept with (its colour drawn all the same)");
    }
    // ---- h15: its depth draws only after its colour draws in that eye ----
    {
        hostrules::ColourSeen none, failed, drawn;
        failed.have = true, failed.all = false, failed.frame = 10;
        drawn.have = true, drawn.all = true, drawn.frame = 10;
        CheckF(!hostrules::DepthAfterColour(none, 10) && !hostrules::DepthAfterColour(none, 11), "h15 no colour pass of it hosted in that eye yet: its depth held back");
        CheckF(!hostrules::DepthAfterColour(failed, 11), "h15 ... its colour draws not all drawn there (one left out: no view, no palette): held back");
        CheckF(hostrules::DepthAfterColour(drawn, 10) && hostrules::DepthAfterColour(drawn, 11) && hostrules::DepthAfterColour(drawn, 12) &&
                   !hostrules::DepthAfterColour(drawn, 13),
               "h15 ... all drawn: its depth this frame and the %u after, not later", hostrules::kColourFrames);
        hostrules::ColourSeen wrap = drawn;
        wrap.frame = 0xFFFFFFFFu;
        CheckF(hostrules::DepthAfterColour(wrap, 1) && !hostrules::DepthAfterColour(wrap, 2), "h15 ... across the frame count's wrap");
        CheckF(hostrules::EyeIndex(-1) == 0 && hostrules::EyeIndex(0) == 1 && hostrules::EyeIndex(1) == 2 && hostrules::EyeIndex(7) == 2 && hostrules::EyeIndex(-9) == 0,
               "h15 the eyes' own records (not known, left, right)");
    }
    // ---- h16: a draw noted lately ----
    {
        CheckF(hostrules::NotedLately(1000, 3000) && !hostrules::NotedLately(999, 3000), "h16 a draw noted within %llu ms of its kind's newest note: hosted; one before: not",
               hostrules::kNotedWithinMs);
        CheckF(hostrules::NotedLately(3005, 3000), "h16 ... one noted after it (another thread's note): hosted");
    }
    // ---- h17: a place on the body in the room (#61): bodyzones' yaw, its places, its move ahead ----
    {
        const float point[3] = {0.4f, 1.1f, -0.3f}, ident[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
        float at0[12], at90[12];
        hostrules::BodyRoom(point, 0.0f, ident, at0);
        const float want0[12] = {1, 0, 0, 0.4f, 0, 1, 0, 1.1f, 0, 0, 1, -0.3f};
        CheckF(MaxDiff(at0, want0, 12) == 0.0f, "h17 a body facing -z, nothing hung: the place's frame the room's axes at the place, exactly");
        hostrules::BodyRoom(point, 1.5707964f, ident, at90);
        // Turned a quarter left: its right (x) is the room's -z, its back (z) the room's +x (bodyzones: right (cos, 0, -sin), forward (-sin, 0, -cos)).
        const float right[3] = {at90[0], at90[4], at90[8]}, back[3] = {at90[2], at90[6], at90[10]};
        CheckF(std::fabs(right[2] + 1.0f) < 1e-6f && std::fabs(back[0] - 1.0f) < 1e-6f && std::fabs(at90[5] - 1.0f) < 1e-6f,
               "h17 turned a quarter left: its gun side along the room's -z (%.3f), its back along +x (%.3f), up kept", right[2], back[0]);
        // hang's translation is in the body's frame: as bodyzones lays out a place (BodyPoint) and moves an item ahead off the chest (SlotModelPoint).
        const bodyzones::V3 head{0.2f, 1.62f, 0.5f};
        const float yaw = 0.7f;
        const bodyzones::V3 sling = bodyzones::BodyPoint(head, yaw, bodyzones::kSling, false);
        const float at[3] = {head.x, head.y, head.z};
        const float offset[12] = {1, 0, 0, bodyzones::kSling.x, 0, 1, 0, bodyzones::kSling.y, 0, 0, 1, bodyzones::kSling.z};
        float viaHang[12];
        hostrules::BodyRoom(at, yaw, offset, viaHang);
        const float d1 = std::max({std::fabs(viaHang[3] - sling.x), std::fabs(viaHang[7] - sling.y), std::fabs(viaHang[11] - sling.z)});
        const float place[3] = {sling.x, sling.y, sling.z}, ahead[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, -0.08f};
        float aheadRoom[12];
        hostrules::BodyRoom(place, yaw, ahead, aheadRoom);
        const bodyzones::V3 model = bodyzones::SlotModelPoint(sling, yaw, 0.08f);
        const float d2 = std::max({std::fabs(aheadRoom[3] - model.x), std::fabs(aheadRoom[7] - model.y), std::fabs(aheadRoom[11] - model.z)});
        CheckF(d1 < 1e-6f && d2 < 1e-6f, "h17 the sling's offset as hang from the eyes: bodyzones' BodyPoint (%.1g m off); 8 cm ahead: its SlotModelPoint (%.1g m)", d1,
               d2);
    }
    // ---- h18: the place in a draw's space, through the head ----
    {
        const float yAxis[3] = {0, 1, 0}, hang[12] = {0, 1, 0, 0, -1, 0, 0, 0, 0, 0, 1, -0.125f};
        float draw[12];
        Pose(draw, yAxis, 0.0f, 0.03f, -1.2f, 0.0f);  // (the head into a draw: an eye 3 cm to the side, the arms' space 1.2 m down)
        const bodyzones::V3 off{0.125f, -0.375f, 0.0f};
        float out[2][12];
        bool ok = true;
        const float yaws[2] = {0.0f, 1.1f};
        const float heads[2][3] = {{0.25f, 1.5f, 0.5f}, {-0.4f, 1.6f, 0.9f}};
        for (int k = 0; k < 2; ++k) {
            float headRoom[12], placeRoom[12];
            Pose(headRoom, yAxis, yaws[k], heads[k][0], heads[k][1], heads[k][2]);
            const bodyzones::V3 p = bodyzones::BodyPoint({heads[k][0], heads[k][1], heads[k][2]}, yaws[k], off, false);
            const float point[3] = {p.x, p.y, p.z};
            hostrules::BodyRoom(point, yaws[k], hang, placeRoom);
            ok = hostrules::BodyInDraw(draw, headRoom, placeRoom, out[k]) && ok;
        }
        CheckF(ok && MaxDiff(out[0], out[1], 12) < 1e-5f, "h18 the head and the body turned 1.1 rad and moved together: the place where it was in the draw (%.1g off)",
               MaxDiff(out[0], out[1], 12));
        // The head alone turned 0.3 rad left, the body not: the place turns 0.3 rad right about the head in the draw.
        float headRoom[12], placeRoom[12], turned[12], still[12], right[12], want[12];
        Pose(headRoom, yAxis, 0.3f, 0.25f, 1.5f, 0.5f);
        const bodyzones::V3 p = bodyzones::BodyPoint({0.25f, 1.5f, 0.5f}, 0.0f, off, false);
        const float point[3] = {p.x, p.y, p.z};
        hostrules::BodyRoom(point, 0.0f, hang, placeRoom);
        hostrules::BodyInDraw(draw, headRoom, placeRoom, turned);
        float drawInv[12], inHead[12];
        hostrules::Invert(draw, drawInv);
        hostrules::Compose(drawInv, out[0], inHead);
        Pose(right, yAxis, -0.3f, 0, 0, 0);
        hostrules::Compose(right, inHead, still);
        hostrules::Compose(draw, still, want);
        CheckF(MaxDiff(turned, want, 12) < 1e-5f, "h18 the head alone turned 0.3 rad left: the place turned 0.3 rad right about the head (%.1g off)",
               MaxDiff(turned, want, 12));
        float flat[12] = {}, nan[12];
        std::memcpy(nan, placeRoom, sizeof(nan));
        nan[3] = std::nanf("");
        float untouched[12] = {7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7};
        const bool flatOk = hostrules::BodyInDraw(draw, flat, placeRoom, untouched), nanOk = hostrules::BodyInDraw(draw, headRoom, nan, untouched);
        CheckF(!flatOk && !nanOk && untouched[0] == 7.0f, "h18 a head that can't be inverted, a place not finite: no frame (nothing hosted), the output untouched");
    }
    // The primary on the sling (#55, SlingHang: BF4-VR's arm_pose.cpp publish_sling_primary). The M249's measured right palm on its frame.
    {
        const float palm[3] = {-0.023f, -0.115f, 0.196f};
        float hang[12];
        hostrules::SlingHang(palm, hang);
        float at[3];
        Transform(hang, palm, at);
        CheckF(std::fabs(at[0]) + std::fabs(at[1]) + std::fabs(at[2]) < 1e-5f, "h19 the slung gun's right palm at the sling point (%.5f %.5f %.5f)", at[0], at[1], at[2]);
        // Its barrel (the gun's z, the hang's third column) 75 degrees below level, ahead of the body (-z); its top (y) facing ahead, a little up.
        const float barrel[3] = {hang[2], hang[6], hang[10]}, top[3] = {hang[1], hang[5], hang[9]};
        const float down = std::asin(-barrel[1]) * 180.0f / kPi;
        CheckF(std::fabs(down - 75.0f) < 0.01f && barrel[2] < 0.0f && std::fabs(barrel[0]) < 1e-6f, "h20 its barrel %.2f degrees down, ahead of the body (z %.3f)", down,
               barrel[2]);
        CheckF(top[2] < -0.9f && top[1] > 0.0f, "h21 its top facing where the body faces (%.3f %.3f %.3f)", top[0], top[1], top[2]);
        // A proper turn (no mirror): det +1, its columns unit and square to each other.
        const float det = hang[0] * (hang[5] * hang[10] - hang[6] * hang[9]) - hang[1] * (hang[4] * hang[10] - hang[6] * hang[8]) +
                          hang[2] * (hang[4] * hang[9] - hang[5] * hang[8]);
        CheckF(std::fabs(det - 1.0f) < 1e-5f, "h22 the hang a turn, never a mirror (det %.6f)", det);
        // In the room at a turned body: the palm still at the place; the barrel turned with the body.
        const float point[3] = {0.3f, 1.1f, -0.2f};
        float room[12];
        hostrules::BodyRoom(point, 1.0f, hang, room);
        Transform(room, palm, at);
        const float ahead[3] = {-std::sin(1.0f), 0.0f, -std::cos(1.0f)};
        const float flat = room[2] * ahead[0] + room[10] * ahead[2];
        CheckF(MaxDiff(at, point, 3) < 1e-5f && flat > 0.25f && flat < 0.27f, "h23 a body turned 1 rad: the palm at the place, the barrel ahead of that body by cos 75 (%.3f)",
               flat);
    }
    // The body's yaw following the head lazily (FollowYaw, bodyzones::Zones' rule).
    {
        const float slack = 0.6f;
        const bool still = hostrules::FollowYaw(0.0f, 0.5f, slack) == 0.0f;
        const float past = hostrules::FollowYaw(0.0f, 1.0f, slack), back = hostrules::FollowYaw(0.0f, -1.0f, slack);
        // Across the wrap: body at 3.0, head at -3.0 (0.28 rad apart the short way): it stays.
        const float wrapStill = hostrules::FollowYaw(3.0f, -3.0f, slack);
        const float wrapPast = hostrules::FollowYaw(3.0f, -2.0f, slack);  // 2 pi - 5 apart (1.28): turned by 0.68, to -2.6 across the wrap
        CheckF(still && std::fabs(past - 0.4f) < 1e-5f && std::fabs(back + 0.4f) < 1e-5f && wrapStill == 3.0f && std::fabs(wrapPast + 2.6f) < 1e-4f,
               "h24 the body's yaw: still within the slack, turned by what's past it, across the wrap too (%.3f %.3f %.3f %.4f)", past, back, wrapStill, wrapPast);
    }
    // ---- h25: the grenade's palette: bones given in the draw's space, the rest zero, the tail kept ----
    {
        float bones[24];
        Pose(bones, axis, 0.4f, 0.1f, -0.2f, 0.3f);
        Pose(bones + 12, axis, -0.2f, 0.12f, -0.18f, 0.33f);
        uint8_t tail[hostrules::kPaletteBytes - hostrules::kBones * 48];
        for (size_t i = 0; i < sizeof(tail); ++i)
            tail[i] = static_cast<uint8_t>(i * 7 + 3);
        std::vector<uint8_t> out(hostrules::kPaletteBytes, 0xCD);
        hostrules::BonesPalette(bones, 2, tail, out.data());
        bool zeros = true;
        for (int k = 2; k < hostrules::kBones; ++k)
            zeros = zeros && hostrules::AllZero(reinterpret_cast<const float*>(out.data()) + k * 12);
        CheckF(std::memcmp(out.data(), bones, sizeof(bones)) == 0 && zeros && std::memcmp(out.data() + hostrules::kBones * 48, tail, sizeof(tail)) == 0,
               "h25 the grenade's palette: its two bones as given, the other %d all zeros, the block's tail (%u bytes) as kept", hostrules::kBones - 2,
               static_cast<unsigned>(sizeof(tail)));
        hostrules::BonesPalette(bones, 1, nullptr, out.data());
        CheckF(std::memcmp(out.data(), bones, 48) == 0 && hostrules::AllZero(reinterpret_cast<const float*>(out.data()) + 12) &&
                   out[hostrules::kPaletteBytes - 1] == 0,
               "h25 ... one bone (the body, its pin and ring drawn apart): its second zero; no tail kept: zeros");
        hostrules::BonesPalette(bones, 99, tail, out.data());
        CheckF(std::memcmp(out.data() + hostrules::kBones * 48, tail, sizeof(tail)) == 0, "h25 ... more bones asked than a block holds: the block's %d, its tail kept",
               hostrules::kBones);
    }
    // ---- h26: kinds pinned for the run ----
    {
        hostrules::Pins pins;
        const bool added = pins.Add(7065) && pins.Add(7065) && pins.n == 1;
        CheckF(added && pins.Has(7065) && !pins.Has(22194) && !pins.Add(0), "h26 a kind pinned once (twice is once), another not, none for 0");
        for (uint32_t k = 1; k < hostrules::Pins::kMost; ++k)
            pins.Add(100 + k);
        CheckF(pins.n == hostrules::Pins::kMost && !pins.Add(999) && !pins.Has(999), "h26 ... %d at most: one more refused", hostrules::Pins::kMost);
        CheckF(!hostrules::SweepLetsGo(true, false, 10 * hostrules::kIdleMs) && hostrules::SweepLetsGo(false, false, hostrules::kIdleMs + 1) &&
                   !hostrules::SweepLetsGo(false, true, 10 * hostrules::kIdleMs) && !hostrules::SweepLetsGo(false, false, hostrules::kIdleMs),
               "h26 Sweep's idle rule: never a pinned kind; an unpinned one idle past %llu ms, not hosted: let go", hostrules::kIdleMs);
        CheckF(!hostrules::CapMayEvict(true, 1000000) && hostrules::CapMayEvict(false, 5001) && !hostrules::CapMayEvict(false, 5000),
               "h26 the cap on kinds: never a pinned one, an unpinned one only unused past 5 s");
        pins.Clear();
        CheckF(!pins.Has(7065) && pins.n == 0, "h26 Clear (lyinghost 0, a device's change): none pinned");
    }
    // ---- h27: a state made by the mod taken only while the game's own isn't kept ----
    {
        CheckF(hostrules::AdoptTakes(false) && !hostrules::AdoptTakes(true), "h27 a made state (the run's first take) taken with none of the game's kept; the game's own wins");
    }
    // ---- h20: the runs of a draw's indices drawn (the grenade without its pin, its pin and ring alone) ----
    {
        using hostrules::Span;
        Span out[4];
        const bool whole = hostrules::Cut(100, 60, nullptr, 0, out, 4) == 1 && out[0].start == 100 && out[0].count == 60;
        const Span two[3] = {{0, 112}, {130, 12}, {150, 100}};
        const bool cut = hostrules::Cut(100, 60, two, 3, out, 4) == 3 && out[0].start == 100 && out[0].count == 12 && out[1].start == 130 && out[1].count == 12 &&
                         out[2].start == 150 && out[2].count == 10;
        const Span away[2] = {{0, 100}, {160, 30}};
        const bool none = hostrules::Cut(100, 60, away, 2, out, 4) == 0 && hostrules::Cut(100, 0, nullptr, 0, out, 4) == 0;
        const bool most = hostrules::Cut(100, 60, two, 3, out, 2) == 2;
        CheckF(whole && cut && none && most, "h20 a draw's own run cut to the runs asked for: none asked, the whole; three, each within it; none of it, nothing; never more than there's room for");
    }
}

// ---------------------------------------------------------------- the graphics part on WARP

template <typename T>
void SafeRelease(T*& p) {
    if (p) {
        p->Release();
        p = nullptr;
    }
}

constexpr char kShader[] = R"(
cbuffer View : register(b0) { float4 viewPad[11]; row_major float4x4 vp; float4 viewPad2[7]; };
cbuffer Bones : register(b1) { float4 bones[256]; };
cbuffer Material : register(b2) { float4 tint; };
struct VsIn { float3 pos : POSITION; float2 uv : TEXCOORD0; uint bone : BLENDINDICES0; };
struct VsOut { float4 pos : SV_Position; float2 uv : TEXCOORD0; float4 tint : COLOR0; };
VsOut Vs(VsIn i) {
    VsOut o;
    float4 p = float4(i.pos, 1);
    float3 w = float3(dot(bones[i.bone * 3 + 0], p), dot(bones[i.bone * 3 + 1], p), dot(bones[i.bone * 3 + 2], p));
    o.pos = mul(vp, float4(w, 1));
    o.uv = i.uv;
    o.tint = tint;
    return o;
}
Texture2D tex : register(t0);
SamplerState smp : register(s0);
struct PsOut { float4 a : SV_Target0; float4 b : SV_Target1; float4 c : SV_Target2; };
PsOut Ps(VsOut i) {
    PsOut o;
    o.a = i.tint;
    o.b = tex.Sample(smp, i.uv);
    o.c = float4(i.uv, 0.5, 1);
    return o;
}
)";

struct Vertex {
    float pos[3];
    float uv[2];
    uint32_t bone;
};
// A box (8 corners, 12 triangles) about c, half sizes h, on a bone; its indices from base.
void Box(std::vector<Vertex>& v, std::vector<uint16_t>& ix, const float* c, const float* h, uint32_t bone) {
    const uint16_t first = static_cast<uint16_t>(v.size());
    for (int k = 0; k < 8; ++k) {
        Vertex x{};
        x.pos[0] = c[0] + ((k & 1) ? h[0] : -h[0]);
        x.pos[1] = c[1] + ((k & 2) ? h[1] : -h[1]);
        x.pos[2] = c[2] + ((k & 4) ? h[2] : -h[2]);
        x.uv[0] = (k & 1) ? 1.0f : 0.0f;
        x.uv[1] = (k & 2) ? 1.0f : 0.0f;
        x.bone = bone;
        v.push_back(x);
    }
    const uint16_t faces[36] = {0, 1, 3, 0, 3, 2, 4, 6, 7, 4, 7, 5, 0, 4, 5, 0, 5, 1, 2, 3, 7, 2, 7, 6, 0, 2, 6, 0, 6, 4, 1, 5, 7, 1, 7, 3};
    for (uint16_t f : faces)
        ix.push_back(static_cast<uint16_t>(first + f));
}

void STDMETHODCALLTYPE TestDraw(ID3D11DeviceContext* c, UINT n, UINT s, INT b) {
    c->DrawIndexed(n, s, b);
}
HRESULT STDMETHODCALLTYPE TestMap(ID3D11DeviceContext* c, ID3D11Resource* r, UINT sub, D3D11_MAP t, UINT f, D3D11_MAPPED_SUBRESOURCE* m) {
    return c->Map(r, sub, t, f, m);
}
void STDMETHODCALLTYPE TestUnmap(ID3D11DeviceContext* c, ID3D11Resource* r, UINT sub) {
    c->Unmap(r, sub);
}

constexpr UINT kSize = 64;
constexpr uint32_t kGun = 22194;     // the lying gun's kind (as the M4A1's)
constexpr UINT kColourCount = 72, kColourStart = 0, kDepthCount = 72, kDepthStart = 72;  // its two draws, as the game's two passes'
constexpr UINT kHostCount = 36;      // the gun the game draws (as the AT4)

std::vector<uint8_t> g_vsCode, g_psCode;  // the test shaders' bytecode, as shaders.cpp's hook would have it

struct Gpu {
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* imm = nullptr;
    ID3D11VertexShader* vs = nullptr;
    ID3D11PixelShader* ps = nullptr;
    ID3D11InputLayout* layout = nullptr;
    ID3D11Buffer* view = nullptr;      // 352 bytes, dynamic: the per-view constants
    ID3D11Buffer* palette = nullptr;   // 4096 bytes, dynamic: the game's per-draw block
    ID3D11Buffer* mod = nullptr;       // 4096 bytes, dynamic: the mod's own (DrawWithPalette's)
    ID3D11Buffer* material = nullptr;  // 16 bytes, dynamic: the tint
    ID3D11Buffer* little = nullptr;     // 64 bytes: no view of the views' size
    ID3D11Buffer* view80 = nullptr;     // 80 bytes: a view by its buffer (TestViewKind), not by its size (w16)
    ID3D11Buffer* gunVb = nullptr;
    ID3D11Buffer* gunIb = nullptr;
    ID3D11Buffer* hostVb = nullptr;
    ID3D11Buffer* hostIb = nullptr;
    ID3D11Texture2D* rt[3] = {};
    ID3D11RenderTargetView* rtv[3] = {};
    ID3D11Texture2D* depthTex = nullptr;
    ID3D11DepthStencilView* dsv = nullptr;
    ID3D11Texture2D* tex = nullptr;
    ID3D11ShaderResourceView* srv = nullptr;
    ID3D11SamplerState* sampler = nullptr;
    ID3D11DepthStencilState* depthWrite = nullptr;
    ID3D11DepthStencilState* depthEqual = nullptr;
    ID3D11RasterizerState* rs = nullptr;
    ID3D11Texture2D* staging = nullptr;
    std::vector<uint16_t> gunIndices;
    std::vector<Vertex> gunVertices;
    void Release() {
        SafeRelease(vs);
        SafeRelease(ps), SafeRelease(layout), SafeRelease(view), SafeRelease(palette), SafeRelease(mod), SafeRelease(material), SafeRelease(little);
        SafeRelease(view80);
        SafeRelease(gunVb), SafeRelease(gunIb), SafeRelease(hostVb), SafeRelease(hostIb);
        for (int i = 0; i < 3; ++i)
            SafeRelease(rtv[i]), SafeRelease(rt[i]);
        SafeRelease(dsv), SafeRelease(depthTex), SafeRelease(srv), SafeRelease(tex), SafeRelease(sampler);
        SafeRelease(depthWrite), SafeRelease(depthEqual), SafeRelease(rs), SafeRelease(staging);
        SafeRelease(imm), SafeRelease(device);
    }
};

ID3D11Buffer* MakeBuffer(ID3D11Device* d, UINT size, D3D11_USAGE usage, UINT bind, const void* data) {
    D3D11_BUFFER_DESC desc{size, usage, bind, usage == D3D11_USAGE_DYNAMIC ? D3D11_CPU_ACCESS_WRITE : 0u, 0, 0};
    D3D11_SUBRESOURCE_DATA init{data, 0, 0};
    ID3D11Buffer* b = nullptr;
    if (FAILED(d->CreateBuffer(&desc, data ? &init : nullptr, &b)))
        return nullptr;
    return b;
}

void Write(ID3D11DeviceContext* c, ID3D11Buffer* b, const void* data, UINT size) {
    D3D11_MAPPED_SUBRESOURCE m{};
    if (SUCCEEDED(c->Map(b, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
        std::memcpy(m.pData, data, size);
        c->Unmap(b, 0);
    }
}

// An orthographic view (x, y as they are; z from -5..5 into 0..1), moved by dx in the picture.
void ViewBytes(float dx, uint8_t* out) {
    std::memset(out, 0, 352);
    const float vp[16] = {1.0f, 0, 0, dx, 0, 1.0f, 0, 0, 0, 0, 0.1f, 0.5f, 0, 0, 0, 1};
    std::memcpy(out + 176, vp, sizeof(vp));
}

bool Setup(Gpu& g) {
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &g.device, nullptr, &g.imm)))
        return false;
    ID3DBlob* vsb = nullptr;
    ID3DBlob* psb = nullptr;
    ID3DBlob* err = nullptr;
    if (FAILED(D3DCompile(kShader, sizeof(kShader) - 1, "host", nullptr, nullptr, "Vs", "vs_4_0", 0, 0, &vsb, &err)) ||
        FAILED(D3DCompile(kShader, sizeof(kShader) - 1, "host", nullptr, nullptr, "Ps", "ps_4_0", 0, 0, &psb, &err))) {
        if (err)
            std::printf("shader: %s\n", static_cast<const char*>(err->GetBufferPointer())), err->Release();
        SafeRelease(vsb), SafeRelease(psb);
        return false;
    }
    g.device->CreateVertexShader(vsb->GetBufferPointer(), vsb->GetBufferSize(), nullptr, &g.vs);
    g.device->CreatePixelShader(psb->GetBufferPointer(), psb->GetBufferSize(), nullptr, &g.ps);
    const D3D11_INPUT_ELEMENT_DESC elements[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"BLENDINDICES", 0, DXGI_FORMAT_R32_UINT, 0, 20, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    g.device->CreateInputLayout(elements, 3, vsb->GetBufferPointer(), vsb->GetBufferSize(), &g.layout);
    shadercode::MarkLayout(g.layout, elements, 3);  // (as the game's are, shaders.cpp's hook)
    const auto bytes = [](ID3DBlob* b) { return std::vector<uint8_t>(static_cast<uint8_t*>(b->GetBufferPointer()), static_cast<uint8_t*>(b->GetBufferPointer()) + b->GetBufferSize()); };
    g_vsCode = bytes(vsb), g_psCode = bytes(psb);
    vsb->Release(), psb->Release();
    g.view = MakeBuffer(g.device, 352, D3D11_USAGE_DYNAMIC, D3D11_BIND_CONSTANT_BUFFER, nullptr);
    g.palette = MakeBuffer(g.device, 4096, D3D11_USAGE_DYNAMIC, D3D11_BIND_CONSTANT_BUFFER, nullptr);
    g.mod = MakeBuffer(g.device, 4096, D3D11_USAGE_DYNAMIC, D3D11_BIND_CONSTANT_BUFFER, nullptr);
    g.material = MakeBuffer(g.device, 16, D3D11_USAGE_DYNAMIC, D3D11_BIND_CONSTANT_BUFFER, nullptr);
    g.little = MakeBuffer(g.device, 64, D3D11_USAGE_DYNAMIC, D3D11_BIND_CONSTANT_BUFFER, nullptr);
    g.view80 = MakeBuffer(g.device, 80, D3D11_USAGE_DYNAMIC, D3D11_BIND_CONSTANT_BUFFER, nullptr);
    // The lying gun: a body on bone 0 and a sight on bone 1; its colour draw's indices, then its depth pass's (the same triangles, as the game's two passes).
    {
        const float c0[3] = {0, 0, 0}, h0[3] = {0.5f, 0.125f, 0.125f}, c1[3] = {0.125f, 0.25f, 0}, h1[3] = {0.0625f, 0.0625f, 0.0625f};
        Box(g.gunVertices, g.gunIndices, c0, h0, 0);
        Box(g.gunVertices, g.gunIndices, c1, h1, 1);
        const std::vector<uint16_t> colour = g.gunIndices;
        g.gunIndices.insert(g.gunIndices.end(), colour.begin(), colour.end());
        g.gunVb = MakeBuffer(g.device, static_cast<UINT>(g.gunVertices.size() * sizeof(Vertex)), D3D11_USAGE_DEFAULT, D3D11_BIND_VERTEX_BUFFER, g.gunVertices.data());
        g.gunIb = MakeBuffer(g.device, static_cast<UINT>(g.gunIndices.size() * 2), D3D11_USAGE_DEFAULT, D3D11_BIND_INDEX_BUFFER, g.gunIndices.data());
    }
    {
        std::vector<Vertex> v;
        std::vector<uint16_t> ix;
        const float c[3] = {0, 0, 0}, h[3] = {0.1f, 0.1f, 0.1f};
        Box(v, ix, c, h, 0);
        g.hostVb = MakeBuffer(g.device, static_cast<UINT>(v.size() * sizeof(Vertex)), D3D11_USAGE_IMMUTABLE, D3D11_BIND_VERTEX_BUFFER, v.data());
        g.hostIb = MakeBuffer(g.device, static_cast<UINT>(ix.size() * 2), D3D11_USAGE_IMMUTABLE, D3D11_BIND_INDEX_BUFFER, ix.data());
    }
    for (int i = 0; i < 3; ++i) {
        D3D11_TEXTURE2D_DESC t{kSize, kSize, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, D3D11_USAGE_DEFAULT, D3D11_BIND_RENDER_TARGET, 0, 0};
        g.device->CreateTexture2D(&t, nullptr, &g.rt[i]);
        g.device->CreateRenderTargetView(g.rt[i], nullptr, &g.rtv[i]);
    }
    {
        D3D11_TEXTURE2D_DESC t{kSize, kSize, 1, 1, DXGI_FORMAT_D24_UNORM_S8_UINT, {1, 0}, D3D11_USAGE_DEFAULT, D3D11_BIND_DEPTH_STENCIL, 0, 0};
        g.device->CreateTexture2D(&t, nullptr, &g.depthTex);
        g.device->CreateDepthStencilView(g.depthTex, nullptr, &g.dsv);
        D3D11_TEXTURE2D_DESC s{kSize, kSize, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, D3D11_USAGE_STAGING, 0, D3D11_CPU_ACCESS_READ, 0};
        g.device->CreateTexture2D(&s, nullptr, &g.staging);
    }
    {
        uint32_t texels[16];
        for (int i = 0; i < 16; ++i)
            texels[i] = 0xFF000000u | (static_cast<uint32_t>(i * 16) << 16) | (static_cast<uint32_t>(255 - i * 16) << 8) | static_cast<uint32_t>((i * 37) & 0xFF);
        D3D11_TEXTURE2D_DESC t{4, 4, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, D3D11_USAGE_IMMUTABLE, D3D11_BIND_SHADER_RESOURCE, 0, 0};
        D3D11_SUBRESOURCE_DATA init{texels, 16, 0};
        g.device->CreateTexture2D(&t, &init, &g.tex);
        g.device->CreateShaderResourceView(g.tex, nullptr, &g.srv);
        D3D11_SAMPLER_DESC sd{};
        sd.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
        sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        sd.MaxLOD = D3D11_FLOAT32_MAX;
        g.device->CreateSamplerState(&sd, &g.sampler);
    }
    {
        D3D11_DEPTH_STENCIL_DESC d{};
        d.DepthEnable = TRUE;
        d.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
        d.DepthFunc = D3D11_COMPARISON_LESS;
        d.StencilEnable = TRUE;
        d.StencilReadMask = d.StencilWriteMask = 0xFF;
        d.FrontFace = d.BackFace = {D3D11_STENCIL_OP_KEEP, D3D11_STENCIL_OP_KEEP, D3D11_STENCIL_OP_REPLACE, D3D11_COMPARISON_ALWAYS};
        g.device->CreateDepthStencilState(&d, &g.depthWrite);
        d.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
        d.DepthFunc = D3D11_COMPARISON_EQUAL;
        g.device->CreateDepthStencilState(&d, &g.depthEqual);
        D3D11_RASTERIZER_DESC r{};
        r.FillMode = D3D11_FILL_SOLID;
        r.CullMode = D3D11_CULL_NONE;
        r.DepthClipEnable = TRUE;
        g.device->CreateRasterizerState(&r, &g.rs);
    }
    return g.vs && g.ps && g.layout && g.view && g.palette && g.mod && g.material && g.little && g.view80 && g.gunVb && g.gunIb && g.hostVb && g.hostIb &&
           g.rtv[2] && g.dsv && g.srv && g.sampler && g.depthWrite && g.depthEqual && g.rs && g.staging;
}

// A buffer the first-person views went into (skin.cpp's ViewBufferKind) whatever its size: only this one (w16); none otherwise, the 352-byte size alone.
ID3D11Resource* g_markedView = nullptr;
int TestViewKind(ID3D11Resource* r) {
    return r && r == g_markedView ? 1 : 0;
}

gunhost::Fns TestFns() {
    gunhost::Fns f;
    f.draw = &TestDraw;
    f.map = &TestMap;
    f.unmap = &TestUnmap;
    f.viewKind = &TestViewKind;  // (by the 352-byte size alone, as skin.cpp's ViewBufferKind would have it for a view uploaded; and g_markedView)
    return f;
}

// The lying gun's palette: its body (bone 0) at pose, its sight (bone 1) raised 3.125 cm on it, as the mod draws it lying; the rest zeros.
void GunPalette(const float* pose, uint8_t* out) {
    std::memset(out, 0, 4096);
    float sight[12] = {1, 0, 0, 0, 0, 1, 0, 0.03125f, 0, 0, 1, 0}, b1[12];
    hostrules::Compose(pose, sight, b1);
    std::memcpy(out, pose, 48);
    std::memcpy(out + 48, b1, 48);
}
// The gun the game draws (as the AT4): its body at a corner of the picture.
void HostPalette(uint8_t* out) {
    std::memset(out, 0, 4096);
    const float at[12] = {1, 0, 0, 0.75f, 0, 1, 0, -0.75f, 0, 0, 1, 0.5f};
    std::memcpy(out, at, sizeof(at));
}

struct Frame {
    float viewDx = 0.0f;
    float tint[4] = {0.9f, 0.2f, 0.1f, 1.0f};
    float hostTint[4] = {0.1f, 0.3f, 0.9f, 1.0f};
};

void Clear(ID3D11DeviceContext* c, Gpu& g) {
    const float zero[4] = {};
    for (auto* v : g.rtv)
        c->ClearRenderTargetView(v, zero);
    c->ClearDepthStencilView(g.dsv, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
}
// The state common to the game's draws of a pass (its view, its shaders' resources).
void Common(ID3D11DeviceContext* c, Gpu& g, const Frame& fr) {
    uint8_t view[352];
    ViewBytes(fr.viewDx, view);
    Write(c, g.view, view, sizeof(view));
    c->IASetInputLayout(g.layout);
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    c->VSSetShader(g.vs, nullptr, 0);
    ID3D11Buffer* cbs[3] = {g.view, g.palette, g.material};
    c->VSSetConstantBuffers(0, 3, cbs);
    c->PSSetConstantBuffers(0, 3, cbs);
    c->PSSetShaderResources(0, 1, &g.srv);
    c->PSSetSamplers(0, 1, &g.sampler);
    c->RSSetState(g.rs);
    D3D11_VIEWPORT vp{0, 0, static_cast<float>(kSize), static_cast<float>(kSize), 0, 1};
    c->RSSetViewports(1, &vp);
}
void DepthPass(ID3D11DeviceContext* c, Gpu& g) {
    c->OMSetRenderTargets(0, nullptr, g.dsv);
    c->PSSetShader(nullptr, nullptr, 0);
    c->OMSetDepthStencilState(g.depthWrite, 32);
}
void ColourPass(ID3D11DeviceContext* c, Gpu& g) {
    c->OMSetRenderTargets(3, g.rtv, g.dsv);
    c->PSSetShader(g.ps, nullptr, 0);
    c->OMSetDepthStencilState(g.depthEqual, 32);
}
// One of the game's draws: its per-draw block uploaded, its mesh, its material.
void GameDraw(ID3D11DeviceContext* c, Gpu& g, ID3D11Buffer* vb, ID3D11Buffer* ib, const uint8_t* palette, const float* tint, UINT count, UINT start) {
    Write(c, g.palette, palette, 4096);
    Write(c, g.material, tint, 16);
    const UINT stride = sizeof(Vertex), offset = 0;
    c->IASetVertexBuffers(0, 1, &vb, &stride, &offset);
    c->IASetIndexBuffer(ib, DXGI_FORMAT_R16_UINT, 0);
    c->DrawIndexed(count, start, 0);
}
// The game draws the lying gun as the mod places it (DrawHeldPart: the game's block uploaded, the mod's bound in its place for the draw, noted, then
// the game's back), and the mod keeps it (End).
void LyingDraw(ID3D11DeviceContext* c, Gpu& g, const float* pose, const float* tint, UINT count, UINT start, bool keep, unsigned long long now) {
    uint8_t game[4096], placed[4096];
    float held[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};  // (the game's own bones for it: at its hold, anywhere)
    GunPalette(held, game);
    GunPalette(pose, placed);
    Write(c, g.palette, game, 4096);
    Write(c, g.material, tint, 16);
    const UINT stride = sizeof(Vertex), offset = 0;
    c->IASetVertexBuffers(0, 1, &g.gunVb, &stride, &offset);
    c->IASetIndexBuffer(g.gunIb, DXGI_FORMAT_R16_UINT, 0);
    if (keep)
        gunhost::Begin();
    Write(c, g.mod, placed, 4096);
    c->VSSetConstantBuffers(1, 1, &g.mod);
    if (keep)
        gunhost::Note(c, count, start, 0, placed, 4096);
    c->DrawIndexed(count, start, 0);
    c->VSSetConstantBuffers(1, 1, &g.palette);
    if (keep)
        gunhost::End(c, TestFns(), kGun, count, start, 0, pose, g.palette, now);
}

using Image = std::vector<uint32_t>;
void ReadBack(Gpu& g, Image (&out)[3]) {
    for (int i = 0; i < 3; ++i) {
        g.imm->CopyResource(g.staging, g.rt[i]);
        D3D11_MAPPED_SUBRESOURCE m{};
        out[i].assign(kSize * kSize, 0);
        if (SUCCEEDED(g.imm->Map(g.staging, 0, D3D11_MAP_READ, 0, &m))) {
            for (UINT y = 0; y < kSize; ++y)
                std::memcpy(out[i].data() + y * kSize, static_cast<const uint8_t*>(m.pData) + y * m.RowPitch, kSize * 4);
            g.imm->Unmap(g.staging, 0);
        }
    }
}
int Differ(const Image (&a)[3], const Image (&b)[3]) {
    int n = 0;
    for (int i = 0; i < 3; ++i)
        for (size_t p = 0; p < a[i].size(); ++p)
            n += a[i][p] != b[i][p];
    return n;
}
int Covered(const Image& a) {
    int n = 0;
    for (uint32_t p : a)
        n += p != 0;
    return n;
}
// Pixels with a first-person gun's depth and stencil 32 but nothing in the G-buffer's first target: a silhouette (the review's P3).
int DepthOnly(const std::vector<uint32_t>& depth, const Image (&g)[3]) {
    int n = 0;
    for (size_t p = 0; p < depth.size() && p < g[0].size(); ++p)
        n += (depth[p] >> 24) == 32 && (depth[p] & 0xFFFFFFu) < 0xFFFFFFu && g[0][p] == 0;
    return n;
}

// The game draws both guns itself: the reference.
void GameFrame(ID3D11DeviceContext* c, Gpu& g, const Frame& fr, const float* gunPose, Image (&out)[3]) {
    Clear(c, g);
    Common(c, g, fr);
    uint8_t gun[4096], host[4096];
    GunPalette(gunPose, gun);
    HostPalette(host);
    DepthPass(c, g);
    GameDraw(c, g, g.gunVb, g.gunIb, gun, fr.tint, kDepthCount, kDepthStart);
    GameDraw(c, g, g.hostVb, g.hostIb, host, fr.hostTint, kHostCount, 0);
    ColourPass(c, g);
    GameDraw(c, g, g.gunVb, g.gunIb, gun, fr.tint, kColourCount, kColourStart);
    GameDraw(c, g, g.hostVb, g.hostIb, host, fr.hostTint, kHostCount, 0);
    ReadBack(g, out);
}
// The game draws the lying gun (the mod placing it, keeping it): one frame.
void KeepFrame(ID3D11DeviceContext* c, Gpu& g, const Frame& fr, const float* gunPose, unsigned long long now) {
    Clear(c, g);
    Common(c, g, fr);
    DepthPass(c, g);
    LyingDraw(c, g, gunPose, fr.tint, kDepthCount, kDepthStart, true, now);
    ColourPass(c, g);
    LyingDraw(c, g, gunPose, fr.tint, kColourCount, kColourStart, true, now);
}
// The game draws only the other gun; the mod hosts the lying one after its draw in each pass (as skin.cpp's HostLying), in one eye's view of one
// frame (serial: skin.cpp's g_frameSerial). beforeColour: something the other gun's colour draw left bound, done right before the colour pass's host.
struct HostedFrame {
    int depthDraws = 0, colourDraws = 0;
    const char* depthWhy = "";
    const char* colourWhy = "";
};
using Hook = void (*)(ID3D11DeviceContext*, Gpu&);
HostedFrame HostFrame(ID3D11DeviceContext* c, Gpu& g, const Frame& fr, const float* frame, unsigned long long now, uint32_t serial, bool depthToo = true,
                      int eye = 0, Hook beforeColour = nullptr) {
    HostedFrame out;
    Clear(c, g);
    Common(c, g, fr);
    uint8_t host[4096];
    HostPalette(host);
    const gunhost::Fns fns = TestFns();
    DepthPass(c, g);
    GameDraw(c, g, g.hostVb, g.hostIb, host, fr.hostTint, kHostCount, 0);
    if (depthToo) {
        const gunhost::HostOut o = gunhost::Host(c, fns, kGun, frame, now, eye, serial);
        out.depthDraws = o.draws, out.depthWhy = o.why;
    }
    ColourPass(c, g);
    GameDraw(c, g, g.hostVb, g.hostIb, host, fr.hostTint, kHostCount, 0);
    if (beforeColour)
        beforeColour(c, g);
    const gunhost::HostOut o = gunhost::Host(c, fns, kGun, frame, now, eye, serial);
    out.colourDraws = o.draws, out.colourWhy = o.why;
    return out;
}
// The other gun's pixel shader left a 64-byte buffer in slot 0, where the lying gun's draws had a 352-byte one bound (never read by its shader): the
// review's P3.
void StaleViewGone(ID3D11DeviceContext* c, Gpu& g) {
    c->PSSetConstantBuffers(0, 1, &g.little);
}
// No view constants of any size in the vertex shader's slots: its colour draw can't be placed (left out).
void NoVertexView(ID3D11DeviceContext* c, Gpu& g) {
    c->VSSetConstantBuffers(0, 1, &g.little);
}
// Nothing in the pixel shader's slot 3 (w16's 80-byte view is in no slot of the pass).
void NoPsSlot3(ID3D11DeviceContext* c, Gpu&) {
    ID3D11Buffer* none = nullptr;
    c->PSSetConstantBuffers(3, 1, &none);
}

// The depth target's depth and stencil (D24S8, raw), through a staging copy (the test's own check, offline).
std::vector<uint32_t> ReadDepth(Gpu& g) {
    std::vector<uint32_t> out(kSize * kSize, 0);
    D3D11_TEXTURE2D_DESC s{kSize, kSize, 1, 1, DXGI_FORMAT_D24_UNORM_S8_UINT, {1, 0}, D3D11_USAGE_STAGING, 0, D3D11_CPU_ACCESS_READ, 0};
    ID3D11Texture2D* staging = nullptr;
    if (FAILED(g.device->CreateTexture2D(&s, nullptr, &staging)) || !staging)
        return out;
    g.imm->CopyResource(staging, g.depthTex);
    D3D11_MAPPED_SUBRESOURCE m{};
    if (SUCCEEDED(g.imm->Map(staging, 0, D3D11_MAP_READ, 0, &m))) {
        for (UINT y = 0; y < kSize; ++y)
            std::memcpy(out.data() + y * kSize, static_cast<const uint8_t*>(m.pData) + y * m.RowPitch, kSize * 4);
        g.imm->Unmap(staging, 0);
    }
    staging->Release();
    return out;
}

// Everything Host touches, as bound: compared before and after.
struct Bound {
    ID3D11InputLayout* layout = nullptr;
    D3D11_PRIMITIVE_TOPOLOGY topology{};
    ID3D11Buffer* ib = nullptr;
    DXGI_FORMAT ibFormat{};
    UINT ibOffset = 0;
    ID3D11Buffer* vb[8] = {};
    UINT stride[8] = {}, offset[8] = {};
    ID3D11VertexShader* vs = nullptr;
    ID3D11PixelShader* ps = nullptr;
    ID3D11Buffer* vsCb[14] = {};
    ID3D11Buffer* psCb[14] = {};
    ID3D11ShaderResourceView* psSrv[32] = {};
    ID3D11SamplerState* psSampler[16] = {};
    ID3D11RasterizerState* rs = nullptr;
    ID3D11BlendState* blend = nullptr;
    FLOAT factor[4] = {};
    UINT mask = 0;
    ID3D11DepthStencilState* depth = nullptr;
    UINT ref = 0;
    ID3D11RenderTargetView* rtv[8] = {};
    ID3D11DepthStencilView* dsv = nullptr;
    void Take(ID3D11DeviceContext* c) {
        c->IAGetInputLayout(&layout);
        c->IAGetPrimitiveTopology(&topology);
        c->IAGetIndexBuffer(&ib, &ibFormat, &ibOffset);
        c->IAGetVertexBuffers(0, 8, vb, stride, offset);
        c->VSGetShader(&vs, nullptr, nullptr);
        c->PSGetShader(&ps, nullptr, nullptr);
        c->VSGetConstantBuffers(0, 14, vsCb);
        c->PSGetConstantBuffers(0, 14, psCb);
        c->PSGetShaderResources(0, 32, psSrv);
        c->PSGetSamplers(0, 16, psSampler);
        c->RSGetState(&rs);
        c->OMGetBlendState(&blend, factor, &mask);
        c->OMGetDepthStencilState(&depth, &ref);
        c->OMGetRenderTargets(8, rtv, &dsv);
    }
    bool Same(const Bound& o) const {
        bool same = layout == o.layout && topology == o.topology && ib == o.ib && ibFormat == o.ibFormat && ibOffset == o.ibOffset && vs == o.vs && ps == o.ps &&
                    rs == o.rs && blend == o.blend && mask == o.mask && depth == o.depth && ref == o.ref && dsv == o.dsv && std::memcmp(factor, o.factor, sizeof(factor)) == 0;
        for (int i = 0; i < 8; ++i)
            same = same && vb[i] == o.vb[i] && stride[i] == o.stride[i] && offset[i] == o.offset[i] && rtv[i] == o.rtv[i];
        for (int i = 0; i < 14; ++i)
            same = same && vsCb[i] == o.vsCb[i] && psCb[i] == o.psCb[i];
        for (int i = 0; i < 32; ++i)
            same = same && psSrv[i] == o.psSrv[i];
        for (int i = 0; i < 16; ++i)
            same = same && psSampler[i] == o.psSampler[i];
        return same;
    }
    void Release() {
        SafeRelease(layout), SafeRelease(ib), SafeRelease(vs), SafeRelease(ps), SafeRelease(rs), SafeRelease(blend), SafeRelease(depth), SafeRelease(dsv);
        for (auto*& p : vb)
            SafeRelease(p);
        for (auto*& p : vsCb)
            SafeRelease(p);
        for (auto*& p : psCb)
            SafeRelease(p);
        for (auto*& p : psSrv)
            SafeRelease(p);
        for (auto*& p : psSampler)
            SafeRelease(p);
        for (auto*& p : rtv)
            SafeRelease(p);
    }
};

// ---------------------------------------------------------------- w21-w24: hosted at a place on the body (#61)

// The test's own way to where the gun's two boxes fall in the picture, apart from hostrules' matrices: each box corner through plain vectors (the hang,
// the body's yaw about the place, back to the head and its yaw, the draw's move), the box's least and most x, y, then each pixel's centre in or out.
// The body at bodyYaw with its eyes at head, the place offset off (bodyzones' body frame, the reference body), the head at headYaw; hang as in
// hostrules::BodyRoom; the draw from the head a move by drawAt (no turn); the picture as ViewBytes's (x, y kept, moved by dx).
struct BodyCase {
    float head[3] = {};
    float headYaw = 0.0f, bodyYaw = 0.0f;
    float off[3] = {};
    float hang[12] = {};
    float drawAt[3] = {};
};
void TurnY(float yaw, const float* v, float* out) {
    const float s = std::sin(yaw), c = std::cos(yaw);
    const float x = c * v[0] + s * v[2], z = -s * v[0] + c * v[2];
    out[0] = x, out[1] = v[1], out[2] = z;
}
void CornerInDraw(const BodyCase& b, const float* gunPoint, float* out) {
    float hung[3], body[3], room[3], rel[3], head[3];
    for (int i = 0; i < 3; ++i)
        hung[i] = b.hang[i * 4] * gunPoint[0] + b.hang[i * 4 + 1] * gunPoint[1] + b.hang[i * 4 + 2] * gunPoint[2] + b.hang[i * 4 + 3] + b.off[i];
    TurnY(b.bodyYaw, hung, body);
    for (int i = 0; i < 3; ++i)
        room[i] = b.head[i] + body[i], rel[i] = room[i] - b.head[i];
    TurnY(-b.headYaw, rel, head);
    for (int i = 0; i < 3; ++i)
        out[i] = head[i] + b.drawAt[i];
}
struct Rect {
    float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
    bool In(float x, float y) const { return x > x0 && x < x1 && y > y0 && y < y1; }
};
// A box (centre c, half sizes h, on the gun's frame) in the picture.
Rect BoxRect(const BodyCase& b, const float* c, const float* h, float dx) {
    Rect r;
    for (int k = 0; k < 8; ++k) {
        const float p[3] = {c[0] + ((k & 1) ? h[0] : -h[0]), c[1] + ((k & 2) ? h[1] : -h[1]), c[2] + ((k & 4) ? h[2] : -h[2])};
        float d[3];
        CornerInDraw(b, p, d);
        r.x0 = std::min(r.x0, d[0] + dx), r.x1 = std::max(r.x1, d[0] + dx), r.y0 = std::min(r.y0, d[1]), r.y1 = std::max(r.y1, d[1]);
    }
    return r;
}
// Pixels of the first target whose cover (anything drawn) isn't the boxes' expected one: the gun's body, its sight (bone 1, raised 3.125 cm on its
// frame: GunPalette), and the other gun at its corner (HostPalette). gunPixels: those expected of the hosted gun.
int CoverMismatch(const BodyCase& b, float dx, const Image& target, int* gunPixels) {
    const float c0[3] = {0, 0, 0}, h0[3] = {0.5f, 0.125f, 0.125f}, c1[3] = {0.125f, 0.25f + 0.03125f, 0}, h1[3] = {0.0625f, 0.0625f, 0.0625f};
    const Rect body = BoxRect(b, c0, h0, dx), sight = BoxRect(b, c1, h1, dx);
    Rect other;
    other.x0 = 0.65f + dx, other.x1 = 0.85f + dx, other.y0 = -0.85f, other.y1 = -0.65f;
    int wrong = 0, gun = 0;
    for (UINT j = 0; j < kSize; ++j)
        for (UINT i = 0; i < kSize; ++i) {
            const float x = -1.0f + (i + 0.5f) * 2.0f / kSize, y = 1.0f - (j + 0.5f) * 2.0f / kSize;
            const bool isGun = body.In(x, y) || sight.In(x, y);
            gun += isGun;
            wrong += (isGun || other.In(x, y)) != (target[j * kSize + i] != 0);
        }
    if (gunPixels)
        *gunPixels = gun;
    return wrong;
}
// The case's frame in the draw by hostrules (the place from bodyzones).
bool BodyFrameOf(const BodyCase& b, float* out) {
    const float yAxis[3] = {0, 1, 0};
    float headRoom[12], draw[12], placeRoom[12];
    Pose(headRoom, yAxis, b.headYaw, b.head[0], b.head[1], b.head[2]);
    Pose(draw, yAxis, 0.0f, b.drawAt[0], b.drawAt[1], b.drawAt[2]);
    const bodyzones::V3 p = bodyzones::BodyPoint({b.head[0], b.head[1], b.head[2]}, b.bodyYaw, {b.off[0], b.off[1], b.off[2]}, false);
    const float point[3] = {p.x, p.y, p.z};
    hostrules::BodyRoom(point, b.bodyYaw, b.hang, placeRoom);
    return hostrules::BodyInDraw(draw, headRoom, placeRoom, out);
}

void BodyChecks(Gpu& g, unsigned long long t0) {
    // The gun hung down a place 12.5 cm to the gun side and 37.5 cm below the eyes, 12.5 cm ahead (as a slung rifle hangs, BF4-VR's sling turned
    // down): exact numbers (quarters, eighths, a quarter turn), so with the body and the head facing -z the frame is exact and the host bit for bit.
    BodyCase a;
    a.head[0] = 0.25f, a.head[1] = 1.5f, a.head[2] = 0.5f;
    a.off[0] = 0.125f, a.off[1] = -0.375f, a.off[2] = 0.0f;
    const float hang[12] = {0, 1, 0, 0, -1, 0, 0, 0, 0, 0, 1, -0.125f};
    std::memcpy(a.hang, hang, sizeof(hang));
    BodyCase b = a;  // the head and the body turned 1.1 rad together, elsewhere in the room
    b.head[0] = -0.4f, b.head[1] = 1.6f, b.head[2] = 0.9f;
    b.headYaw = b.bodyYaw = 1.1f;
    BodyCase c = a;  // the body a quarter left of the head (bodyzones' lazy yaw): the gun's side towards the eyes
    c.bodyYaw = 1.5707964f;
    const float dx[2] = {-0.0625f, 0.0625f};  // the two eyes' views
    float fa[12], fb[12], fc[12];
    const bool frames = BodyFrameOf(a, fa) && BodyFrameOf(b, fb) && BodyFrameOf(c, fc);
    Check(frames, "w21 the three places' frames in the draw (hostrules::BodyRoom, BodyInDraw)");
    if (!frames)
        return;

    // ---- w21: hosted at the body's place, in each eye: where the test's own vectors put it, and as the game's own draws of it there ----
    {
        gunhost::Clear();
        Frame fr;
        // Kept where the game drew it before (anywhere: here the w-cases' exact pose), hosted at the body's place after.
        const float lay[12] = {0, -1, 0, -0.25f, 1, 0, 0, -0.125f, 0, 0, 1, 0.25f};
        KeepFrame(g.imm, g, fr, lay, t0);
        const BodyCase* cases[3] = {&a, &b, &c};
        const float* frame[3] = {fa, fb, fc};
        const char* name[3] = {"facing -z", "turned 1.1 rad with the head", "a quarter left of the head"};
        Image eyes[3][2][3];
        uint32_t serial = 700;
        for (int k = 0; k < 3; ++k) {
            HostedFrame h[2][2];
            for (int round = 0; round < 2; ++round, ++serial)
                for (int eye = 0; eye < 2; ++eye) {
                    Frame view = fr;
                    view.viewDx = dx[eye];
                    h[round][eye] = HostFrame(g.imm, g, view, frame[k], t0 + 100 + serial, serial, true, eye);
                    if (round == 1)
                        ReadBack(g, eyes[k][eye]);
                }
            for (int eye = 0; eye < 2; ++eye) {
                int gun = 0;
                const int wrong = CoverMismatch(*cases[k], dx[eye], eyes[k][eye][0], &gun);
                Frame view = fr;
                view.viewDx = dx[eye];
                Image ref[3];
                GameFrame(g.imm, g, view, frame[k], ref);
                const int differ = Differ(ref, eyes[k][eye]);
                CheckF(h[1][eye].depthDraws == 1 && h[1][eye].colourDraws == 1 && gun > 150 && wrong == 0 && differ <= (k == 0 ? 0 : 6),
                       "w21 %s, the %s eye: drawn (%d depth, %d colour) where the test's own vectors put it (%d pixels of the gun, %d not as expected) and "
                       "as the game's own draws of it there (%d of %d differ%s)", name[k], eye ? "right" : "left", h[1][eye].depthDraws,
                       h[1][eye].colourDraws, gun, wrong, differ, 3 * static_cast<int>(kSize * kSize), k == 0 ? ": exact" : ", 6 at most: a last bit at an edge");
            }
        }
        // The two eyes see it apart by their views alone (the same frame): each eye's picture is the other's moved by the eyes' 4 pixels.
        int moved = 0;
        for (UINT j = 0; j < kSize; ++j)
            for (UINT i = 0; i + 4 < kSize; ++i)
                moved += eyes[0][0][1][j * kSize + i] != eyes[0][1][1][j * kSize + i + 4];
        CheckF(moved == 0 && Differ(eyes[0][0], eyes[0][1]) > 0, "w21 ... the left and right eye's pictures 4 pixels apart, nothing else (%d pixels otherwise)", moved);
        CheckF(Differ(eyes[0][0], eyes[1][0]) <= 6, "w21 ... the head and the body turned together: the same picture as facing -z (%d differ)",
               Differ(eyes[0][0], eyes[1][0]));
    }
    // ---- w22: every state Host touches put back, hosting at the body's place ----
    {
        Frame fr;
        uint8_t host[4096];
        HostPalette(host);
        bool same = true;
        int drawn = 0;
        for (int depth = 0; depth < 2; ++depth) {
            Clear(g.imm, g);
            Common(g.imm, g, fr);
            depth ? DepthPass(g.imm, g) : ColourPass(g.imm, g);
            GameDraw(g.imm, g, g.hostVb, g.hostIb, host, fr.hostTint, kHostCount, 0);
            Bound before, after;
            before.Take(g.imm);
            drawn += gunhost::Host(g.imm, TestFns(), kGun, fc, t0 + 900, 0, 720).draws;  // (serial 720: its colour in the left eye just before)
            after.Take(g.imm);
            same = same && before.Same(after);
            before.Release(), after.Release();
        }
        CheckF(same && drawn == 2, "w22 hosted at the body's place in a colour and a depth pass (%d drawn): the input stage, both shaders and all they had "
               "bound, the rasterizer, blend and depth states, the targets as they were", drawn);
    }
    // ---- w23: a kept draw not noted for hostrules::kNotedWithinMs not drawn at the body's place ----
    {
        gunhost::Clear();
        const unsigned long long t = t0 + 20000;
        Frame fr;
        const float lay[12] = {0, -1, 0, -0.25f, 1, 0, 0, -0.125f, 0, 0, 1, 0.25f};
        Clear(g.imm, g);
        Common(g.imm, g, fr);
        DepthPass(g.imm, g);
        LyingDraw(g.imm, g, lay, fr.tint, kDepthCount, kDepthStart, true, t);
        ColourPass(g.imm, g);
        LyingDraw(g.imm, g, lay, fr.tint, kColourCount, kColourStart, true, t);
        LyingDraw(g.imm, g, lay, fr.tint, 36, 36, true, t);  // (a part drawn on its own: its sight)
        const HostedFrame now = HostFrame(g.imm, g, fr, fa, t + 100, 800);
        KeepFrame(g.imm, g, fr, lay, t + 1000 + hostrules::kNotedWithinMs);  // (the part not drawn since)
        const HostedFrame later = HostFrame(g.imm, g, fr, fa, t + 1100 + hostrules::kNotedWithinMs, 801);
        CheckF(now.colourDraws == 2 && later.colourDraws == 1,
               "w23 a part noted with the gun: hosted at the body's place (%d colour draws); not noted for %llu ms while the gun was: left out (%d)", now.colourDraws,
               1000 + hostrules::kNotedWithinMs, later.colourDraws);
    }
    // ---- w24: its depth at the body's place only after its colour, in each eye ----
    {
        gunhost::Clear();
        Frame fr;
        const float lay[12] = {0, -1, 0, -0.25f, 1, 0, 0, -0.125f, 0, 0, 1, 0.25f};
        KeepFrame(g.imm, g, fr, lay, t0 + 30000);
        gunhost::TakeStats();
        HostedFrame first[2], next[2];
        int alone[2] = {};
        for (int eye = 0; eye < 2; ++eye) {
            Frame view = fr;
            view.viewDx = dx[eye];
            first[eye] = HostFrame(g.imm, g, view, fa, t0 + 30100, 900, true, eye);
            Image got[3];
            ReadBack(g, got);
            alone[eye] = DepthOnly(ReadDepth(g), got);
        }
        for (int eye = 0; eye < 2; ++eye) {
            Frame view = fr;
            view.viewDx = dx[eye];
            next[eye] = HostFrame(g.imm, g, view, fa, t0 + 30110, 901, true, eye);
        }
        const gunhost::Stats s = gunhost::TakeStats();
        CheckF(first[0].depthDraws == 0 && first[1].depthDraws == 0 && first[0].colourDraws == 1 && first[1].colourDraws == 1 && alone[0] == 0 && alone[1] == 0 &&
                   s.depthHeld == 2,
               "w24 its first frame at the body's place: its depth held back in each eye (%u held), its colour drawn, no pixel of its depth alone (%d, %d)",
               s.depthHeld, alone[0], alone[1]);
        CheckF(next[0].depthDraws == 1 && next[1].depthDraws == 1 && next[0].colourDraws == 1 && next[1].colourDraws == 1,
               "w24 ... the next frame: its depth and colour in both eyes");
    }
}

// ---- w29-w35: a kind's kept draws to a file and back (gunhostdisk.h), on a second device as a later run's ----
bool SaveNow(Gpu& g, const wchar_t* path, gunhost::Mark& mark, const char*& why, int& steps) {
    gunhost::Codes codes;
    codes.vs = [](ID3D11VertexShader*, std::vector<uint8_t>& out) { out = g_vsCode; return true; };
    codes.ps = [](ID3D11PixelShader*, std::vector<uint8_t>& out) { out = g_psCode; return true; };
    gunhost::Tag tag;
    strcpy_s(tag.name, "Weapons/Test");
    tag.place = 3;
    tag.palm[1] = -0.25f;
    std::shared_ptr<gunhost::Save> save = gunhost::BeginSave(kGun, codes, tag, why);
    if (!save)
        return false;
    mark = gunhost::MarkOf(*save);
    const std::atomic<bool> stop{false};
    bool ok = false;
    std::atomic<bool> over{false};
    std::thread writer([&] {
        ok = gunhost::WriteSave(*save, path, stop, why);
        over = true;
    });
    // (The present's thread: a step a frame, for as long as there's something to do or the writer to wait for.)
    for (steps = 0; steps < 5000; ++steps) {
        const bool more = gunhost::StepSave(g.imm, *save);
        if (!more && over)
            break;
        g.imm->Flush();
        Sleep(1);
    }
    writer.join();
    return ok;
}
std::vector<uint8_t> Slurp(const wchar_t* path) {
    std::vector<uint8_t> out;
    FILE* f = nullptr;
    if (_wfopen_s(&f, path, L"rb") == 0 && f) {
        uint8_t block[4096];
        for (size_t n; (n = fread(block, 1, sizeof(block), f)) > 0;)
            out.insert(out.end(), block, block + n);
        fclose(f);
    }
    return out;
}
void Spill(const wchar_t* path, const std::vector<uint8_t>& data, size_t n) {
    FILE* f = nullptr;
    if (_wfopen_s(&f, path, L"wb") == 0 && f) {
        fwrite(data.data(), 1, n, f);
        fclose(f);
    }
}
void DiskChecks(Gpu& g, unsigned long long t) {
    wchar_t folder[MAX_PATH], path[MAX_PATH], bad[MAX_PATH];
    GetTempPathW(MAX_PATH, folder);
    swprintf_s(path, L"%sbf3vr-hosttest-%lu.item", folder, GetCurrentProcessId());
    swprintf_s(bad, L"%sbf3vr-hosttest-%lu-bad.item", folder, GetCurrentProcessId());
    Frame fr;
    const float lay[12] = {1, 0, 0, -0.25f, 0, 1, 0, 0.25f, 0, 0, 1, 0.25f}, place[12] = {0, -1, 0, 0.125f, 1, 0, 0, -0.125f, 0, 0, 1, 0.5f};
    gunhost::Clear();
    KeepFrame(g.imm, g, fr, lay, t);
    gunhost::Mark mark, again;
    const char* why = "";
    int steps = 0;
    const bool saved = SaveNow(g, path, mark, why, steps);
    CheckF(saved && mark.textures == 64 && Slurp(path).size() > 1000, "w29 a kind's draws written to a file over %d frames, its 4x4 texture's 64 bytes in it (%llu) %s", steps,
           static_cast<unsigned long long>(mark.textures), why);
    KeepFrame(g.imm, g, fr, lay, t + 3000);
    int steps2 = 0;
    const bool same = SaveNow(g, bad, again, why, steps2) && again.draws == mark.draws && !gunhost::Better(mark, again);
    gunhost::Mark grown = mark, shrunk = mark;
    grown.draws ^= 1, grown.textures += 1;
    shrunk.draws ^= 1, shrunk.textures -= 1;
    Check(same && gunhost::Better(mark, grown) && !gunhost::Better(mark, shrunk),
          "w30 the same item kept again isn't worth writing again; with bigger textures it is, with smaller ones not");
    // The same with a picture the game draws into in the slot its shader reads: that draw is live, and with no other colour draw nothing is saved.
    {
        gunhost::Clear();
        ID3D11Texture2D* live = nullptr;
        ID3D11ShaderResourceView* liveView = nullptr;
        const D3D11_TEXTURE2D_DESC d{4, 4, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, D3D11_USAGE_DEFAULT, D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, 0, 0};
        g.device->CreateTexture2D(&d, nullptr, &live);
        g.device->CreateShaderResourceView(live, nullptr, &liveView);
        std::swap(g.srv, liveView);
        KeepFrame(g.imm, g, fr, lay, t + 6000);
        std::swap(g.srv, liveView);
        int steps3 = 0;
        const bool made = SaveNow(g, bad, again, why, steps3);
        CheckF(!made && std::strcmp(why, "no colour draw kept of it") == 0, "w30 a draw that reads a picture the game draws into is left out (%s)", why);
        SafeRelease(liveView), SafeRelease(live);
    }
    gunhost::Clear();

    // The later run: another device, nothing of the first's left but the file.
    Gpu h;
    if (!Setup(h)) {
        Check(false, "w31 a second software device");
        return;
    }
    gunhost::Loaded loaded;
    const bool made = gunhost::Load(h.device, path, t + 10000, loaded, why);
    const bool ready = gunhost::Ready(kGun, t + 10001);
    Image ref[3], got[3];
    GameFrame(h.imm, h, fr, place, ref);
    Frame other = fr;  // (the material's constants are the file's: another tint bound now changes nothing)
    HostFrame(h.imm, h, other, place, t + 10010, 900);
    const HostedFrame f = HostFrame(h.imm, h, other, place, t + 10020, 901);
    ReadBack(h, got);
    CheckF(made && ready && loaded.kind == kGun && loaded.tag.place == 3 && loaded.tag.palm[1] == -0.25f && std::strcmp(loaded.tag.name, "Weapons/Test") == 0 &&
               f.depthDraws == 1 && f.colourDraws == 1 && Covered(got[0]) > 50 && Differ(ref, got) == 0,
           "w31 made again on another device from the file alone, ready and drawn in both passes: the same pixels as the game's own draw there (%d differ of %d) %s",
           Differ(ref, got), Covered(got[0]), why);

    // The game draws it at last: its own state in the file's place, drawn the same.
    const float turned[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    Frame blue = fr;
    blue.tint[0] = 0.2f, blue.tint[2] = 0.8f;
    KeepFrame(h.imm, h, blue, turned, t + 20000);
    GameFrame(h.imm, h, blue, place, ref);
    HostFrame(h.imm, h, blue, place, t + 20010, 910);
    HostFrame(h.imm, h, blue, place, t + 20020, 911);
    ReadBack(h, got);
    gunhost::KindInfo info;
    gunhost::Info(kGun, info);
    CheckF(Differ(ref, got) == 0 && info.colour == 1 && info.depth == 1 && info.meshCopied == 2,
           "w32 the game's own draw of it takes the file's place: its new colour drawn (%d pixels differ), %d colour and %d depth draws, no doubles", Differ(ref, got),
           info.colour, info.depth);
    const bool kept = gunhost::Load(h.device, path, t + 20030, loaded, why);
    HostFrame(h.imm, h, blue, place, t + 20040, 920);
    HostFrame(h.imm, h, blue, place, t + 20050, 921);
    ReadBack(h, got);
    CheckF(kept && Differ(ref, got) == 0, "w33 the file read once the game's own is kept changes nothing (%d pixels differ)", Differ(ref, got));

    // Another picture size: the saved passes are another run's, taken as this one's by their targets.
    hostrules::Pass a, b;
    a.targets = b.targets = 3, a.depth = b.depth = true, a.colour = b.colour = true, a.width = 2048, b.width = 1024;
    hostrules::Pass c = b;
    c.format[1] = 7;
    Check(!hostrules::SamePass(a, b) && hostrules::SamePassKind(a, b) && !hostrules::SamePassKind(a, c),
          "w34 a pass of another picture size is the same kind of pass; one with another target isn't");

    // A damaged file: every cut, and a byte changed at places through it, refused with nothing kept.
    const std::vector<uint8_t> whole = Slurp(path);
    int refused = 0, tried = 0;
    for (size_t n = 0; n < whole.size(); n += whole.size() / 40 + 1) {
        gunhost::Clear();
        Spill(bad, whole, n);
        ++tried;
        refused += !gunhost::Load(h.device, bad, t + 30000, loaded, why) && !gunhost::Ready(kGun, t + 30001);
        std::vector<uint8_t> changed = whole;
        changed[n] ^= 0x41;
        Spill(bad, changed, changed.size());
        ++tried;
        refused += !gunhost::Load(h.device, bad, t + 30000, loaded, why) && !gunhost::Ready(kGun, t + 30001);
    }
    CheckF(!whole.empty() && refused == tried, "w35 a file cut short or with a byte changed is refused, nothing kept of it (%d of %d)", refused, tried);
    gunhost::Clear();
    h.Release();
    DeleteFileW(path);
    DeleteFileW(bad);
}

void GpuChecks() {
    Gpu g;
    if (!Setup(g)) {
        std::printf("SKIP w1-w14: no software graphics card (WARP) or its shader compiler here\n");
        g.Release();
        return;
    }
    gunhost::Clear();
    gunhost::SetExact(false);
    const unsigned long long t0 = 1000000;
    Frame fr;
    // An exact lying pose (a quarter turn about the view's z, moves of quarters and eighths): its bones kept and placed again bit for bit.
    const float exact[12] = {0, -1, 0, -0.25f, 1, 0, 0, -0.125f, 0, 0, 1, 0.25f};
    Image ref[3], got[3];
    GameFrame(g.imm, g, fr, exact, ref);
    const int gunPixels = Covered(ref[0]);
    CheckF(gunPixels > 300, "w1 the game draws both guns (the lying one in both its passes, the other at a corner): %d pixels covered", gunPixels);

    // ---- w2: kept, and Ready ----
    CheckF(!gunhost::Ready(kGun, t0), "w2 nothing kept before the gun lies: not ready");
    KeepFrame(g.imm, g, fr, exact, t0);
    gunhost::KindInfo info;
    const bool have = gunhost::Info(kGun, info);
    CheckF(have && info.colour == 1 && info.depth == 1 && info.subs == 2 && gunhost::Ready(kGun, t0 + 10),
           "w2 its two draws kept as the mod drew them lying (%d colour, %d depth, %d of the mod's draws): %s", info.colour, info.depth, info.subs, info.draws);
    CheckF(info.meshCopied == 2 && info.meshHeld == 0, "w2 ... its mesh (vertices and indices) copied on the graphics card (%d copied, %d held)", info.meshCopied, info.meshHeld);
    CheckF(std::strstr(info.cbs, "0:352 view") && std::strstr(info.cbs, "1:4096 palette") && std::strstr(info.cbs, "2:16 copy"),
           "w2 ... its constant buffers:%s (the view the pass's, the per-draw block the mod's bones, the material copied)", info.cbs);

    // ---- w3: hosted, the same pixels as the game's own ----
    // (The game's buffers changed after the keep, as the next draws would change them: its material another tint, its mesh's vertices garbage.)
    {
        const float other[4] = {0.0f, 1.0f, 0.0f, 1.0f};
        Write(g.imm, g.material, other, 16);
        std::vector<Vertex> junk(g.gunVertices.size());
        for (Vertex& v : junk)
            v.pos[0] = v.pos[1] = v.pos[2] = 9.0f;
        g.imm->UpdateSubresource(g.gunVb, 0, nullptr, junk.data(), 0, 0);
    }
    const HostedFrame first = HostFrame(g.imm, g, fr, exact, t0 + 20, 1);
    HostedFrame h = HostFrame(g.imm, g, fr, exact, t0 + 21, 2);
    ReadBack(g, got);
    CheckF(first.depthDraws == 0 && first.colourDraws == 1 && std::strstr(first.depthWhy, "colour") != nullptr,
           "w3 its first frame hosted: its depth held back (%s), its colour drawn (%d): never its depth before its colour in that eye", first.depthWhy,
           first.colourDraws);
    CheckF(h.depthDraws == 1 && h.colourDraws == 1, "w3 the next frame: hosted after the other gun's depth draw (%d drawn: %s) and its colour draw (%d drawn: %s)",
           h.depthDraws, h.depthWhy, h.colourDraws, h.colourWhy);
    CheckF(Differ(ref, got) == 0, "w3 ... the same pixels in all three targets as the game's own draws of it there (%d differ; the material's tint and the mesh as kept, "
           "though the game's changed since)", Differ(ref, got));
    // Put the game's mesh back for the references below.
    g.imm->UpdateSubresource(g.gunVb, 0, nullptr, g.gunVertices.data(), 0, 0);

    // ---- w4: moved with its body ----
    {
        const float a[3] = {0.0f, 0.0f, 1.0f};
        float moved[12];
        Pose(moved, a, 0.6f, 0.31f, 0.17f, -0.4f);
        GameFrame(g.imm, g, fr, moved, ref);
        const HostedFrame m = HostFrame(g.imm, g, fr, moved, t0 + 30, 3);
        ReadBack(g, got);
        const int differ = Differ(ref, got);
        CheckF(differ <= 6 && m.depthDraws == 1 && m.colourDraws == 1,
               "w4 placed where loose has it now (another pose): as the game's own draws of it there, %d of %d pixels differing (6: a last bit at an edge)",
               differ, 3 * static_cast<int>(kSize * kSize));
    }
    // ---- w5: the host pass's own view ----
    {
        Frame other = fr;
        other.viewDx = -0.125f;
        GameFrame(g.imm, g, other, exact, ref);
        HostFrame(g.imm, g, other, exact, t0 + 40, 4);
        ReadBack(g, got);
        CheckF(Differ(ref, got) == 0, "w5 drawn with the host pass's own view constants (the view moved a sixteenth of the picture): as the game's own (%d differ)", Differ(ref, got));
    }
    // ---- w6: every state Host touches put back ----
    {
        Clear(g.imm, g);
        Common(g.imm, g, fr);
        ColourPass(g.imm, g);
        uint8_t host[4096];
        HostPalette(host);
        GameDraw(g.imm, g, g.hostVb, g.hostIb, host, fr.hostTint, kHostCount, 0);
        Bound before, after;
        before.Take(g.imm);
        const gunhost::HostOut o = gunhost::Host(g.imm, TestFns(), kGun, exact, t0 + 50, 0, 5);
        after.Take(g.imm);
        CheckF(o.draws == 1 && before.Same(after), "w6 after a host (%d drawn): the input stage, both shaders and all they had bound, the rasterizer, blend and depth "
               "states, the targets as they were", o.draws);
        before.Release(), after.Release();
        // ... and after a depth pass's host too (its colour drawn in that eye just before: its depth drawn).
        Clear(g.imm, g);
        Common(g.imm, g, fr);
        DepthPass(g.imm, g);
        GameDraw(g.imm, g, g.hostVb, g.hostIb, host, fr.hostTint, kHostCount, 0);
        Bound beforeDepth, afterDepth;
        beforeDepth.Take(g.imm);
        const gunhost::HostOut od = gunhost::Host(g.imm, TestFns(), kGun, exact, t0 + 51, 0, 6);
        afterDepth.Take(g.imm);
        CheckF(od.draws == 1 && beforeDepth.Same(afterDepth), "w6 ... and after a depth pass's host (%d drawn: %s): everything as it was", od.draws, od.why);
        beforeDepth.Release(), afterDepth.Release();
    }
    // ---- w7: on a deferred context (the game records on several) ----
    {
        ID3D11DeviceContext* deferred = nullptr;
        if (SUCCEEDED(g.device->CreateDeferredContext(0, &deferred)) && deferred) {
            GameFrame(g.imm, g, fr, exact, ref);
            gunhost::Clear();
            KeepFrame(deferred, g, fr, exact, t0 + 60);  // (kept on the deferred context: its copies made there)
            ID3D11CommandList* list = nullptr;
            deferred->FinishCommandList(FALSE, &list);
            if (list)
                g.imm->ExecuteCommandList(list, FALSE), list->Release();
            const HostedFrame d1 = HostFrame(deferred, g, fr, exact, t0 + 70, 7);
            deferred->FinishCommandList(FALSE, &list);
            if (list)
                g.imm->ExecuteCommandList(list, FALSE), list->Release();
            ReadBack(g, got);
            const int alone = Differ(ref, got);  // (its first frame: its colour alone, relaxed)
            const HostedFrame d2 = HostFrame(deferred, g, fr, exact, t0 + 71, 8);
            deferred->FinishCommandList(FALSE, &list);
            if (list)
                g.imm->ExecuteCommandList(list, FALSE), list->Release();
            ReadBack(g, got);
            CheckF(alone == 0 && Differ(ref, got) == 0 && d1.depthDraws == 0 && d1.colourDraws == 1 && d2.depthDraws == 1 && d2.colourDraws == 1,
                   "w7 kept and hosted on a deferred context, its command lists run on the immediate one: as the game's own, its first frame's colour alone "
                   "(%d differ) and the next with its depth (%d differ)", alone, Differ(ref, got));
            deferred->Release();
        } else {
            Check(false, "w7 a deferred context made");
        }
    }
    // ---- w8: nothing into another kind of pass ----
    {
        Clear(g.imm, g);
        Common(g.imm, g, fr);
        g.imm->OMSetRenderTargets(2, g.rtv, g.dsv);  // (two targets: no pass of its draws')
        g.imm->PSSetShader(g.ps, nullptr, 0);
        const gunhost::HostOut o = gunhost::Host(g.imm, TestFns(), kGun, exact, t0 + 80, 0, 9);
        CheckF(o.draws == 0 && std::strstr(o.why, "pass") != nullptr, "w8 a pass of another kind (two targets): nothing drawn (%s)", o.why);
        g.imm->OMSetRenderTargets(0, nullptr, nullptr);
        const gunhost::HostOut none = gunhost::Host(g.imm, TestFns(), kGun, exact, t0 + 80, 0, 9);
        CheckF(none.draws == 0, "w8 ... no depth target bound: nothing (%s)", none.why);
    }
    // ---- w9: no view constants of their size ----
    {
        Clear(g.imm, g);
        Common(g.imm, g, fr);
        ColourPass(g.imm, g);
        g.imm->VSSetConstantBuffers(0, 1, &g.little);
        g.imm->PSSetConstantBuffers(0, 1, &g.little);
        gunhost::TakeStats();
        Bound before, after;
        before.Take(g.imm);
        const gunhost::HostOut o = gunhost::Host(g.imm, TestFns(), kGun, exact, t0 + 90, 0, 10);
        after.Take(g.imm);
        const gunhost::Stats s = gunhost::TakeStats();
        CheckF(o.draws == 0 && s.noView == 1 && before.Same(after),
               "w9 no view constants of the kept draw's size in its vertex shader's slots: nothing drawn (counted %u), everything as it was", s.noView);
        before.Release(), after.Release();
    }
    // ---- w10: its colour without its depth pass hosted ----
    {
        HostFrame(g.imm, g, fr, exact, t0 + 100, 20, false);
        ReadBack(g, got);
        const int relaxed = Covered(got[0]);
        gunhost::SetExact(true);
        HostFrame(g.imm, g, fr, exact, t0 + 110, 21, false);
        ReadBack(g, got);
        const int exactly = Covered(got[0]);
        gunhost::SetExact(false);
        Image hostOnly[3];
        {
            Clear(g.imm, g);
            Common(g.imm, g, fr);
            uint8_t host[4096];
            HostPalette(host);
            DepthPass(g.imm, g);
            GameDraw(g.imm, g, g.hostVb, g.hostIb, host, fr.hostTint, kHostCount, 0);
            ColourPass(g.imm, g);
            GameDraw(g.imm, g, g.hostVb, g.hostIb, host, fr.hostTint, kHostCount, 0);
            ReadBack(g, hostOnly);
        }
        const int other = Covered(hostOnly[0]);
        CheckF(relaxed == gunPixels && exactly == other, "w10 its depth pass not hosted in that eye's frame: drawn all the same, relaxed (%d pixels, the game's both guns %d); "
               "lyinghostexact 1 draws none of it (%d, the other gun's alone %d)", relaxed, gunPixels, exactly, other);
    }
    // ---- w11: the notes ----
    {
        ID3D11RasterizerState* rs = g.rs;
        g.imm->RSSetState(rs);
        rs->AddRef();
        const ULONG before = rs->Release();
        gunhost::Begin();
        uint8_t bytes[4096] = {};
        for (int i = 0; i < 3; ++i)
            gunhost::Note(g.imm, 36, 0, 0, bytes, 4096);
        gunhost::Cancel();
        rs->AddRef();
        const ULONG afterCancel = rs->Release();
        CheckF(before == afterCancel && !gunhost::Noting(), "w11 notes cancelled (a way out of the draw between): their rasterizer states let go of (%lu, %lu)", before, afterCancel);
        gunhost::KindInfo was;
        gunhost::Info(kGun, was);
        gunhost::TakeStats();
        gunhost::Begin();
        for (int i = 0; i < gunhost::kMostSubs + 1; ++i)
            gunhost::Note(g.imm, 36, 0, 0, bytes, 4096);
        float id[12];
        Identity(id);
        gunhost::End(g.imm, TestFns(), kGun, 36, 0, 0, id, g.palette, t0 + 120);
        const gunhost::Stats over = gunhost::TakeStats();
        gunhost::KindInfo now;
        gunhost::Info(kGun, now);
        CheckF(now.colour + now.depth == was.colour + was.depth && std::strstr(now.draws, "36/0") == nullptr && over.refused == 1 &&
                   std::strstr(over.refusal, "more than 12") != nullptr,
               "w11 more of the mod's draws for one draw than kept (%d): nothing kept of it, said (%s)", gunhost::kMostSubs + 1, over.refusal);
        gunhost::End(g.imm, TestFns(), kGun, 36, 0, 0, id, g.palette, t0 + 120);  // (no Begin: nothing)
        gunhost::Info(kGun, now);
        CheckF(std::strstr(now.draws, "36/0") == nullptr, "w11 ... and an End with no notes keeps nothing");
    }
    // ---- w12: a draw whose per-draw block isn't bound: its state refused, said ----
    {
        gunhost::TakeStats();
        Clear(g.imm, g);
        Common(g.imm, g, fr);
        ColourPass(g.imm, g);
        gunhost::Begin();
        uint8_t bytes[4096] = {};
        gunhost::Note(g.imm, 36, 0, 0, bytes, 4096);
        float id[12];
        Identity(id);
        gunhost::End(g.imm, TestFns(), 4242, 36, 0, 0, id, g.mod, t0 + 130);  // (the mod's own buffer named, not the one bound)
        const gunhost::Stats s = gunhost::TakeStats();
        CheckF(s.refused == 1 && std::strstr(s.refusal, "per-draw block") != nullptr && !gunhost::Ready(4242, t0 + 130),
               "w12 a draw whose per-draw block isn't bound in its vertex shader: not kept (%s)", s.refusal);
    }
    // ---- w13: Sweep ----
    {
        gunhost::SetLong(true);
        gunhost::Sweep(t0 + 200 + hostrules::kIdleMs + 1000, nullptr, 0);
        gunhost::KindInfo info;
        const bool stays = gunhost::Info(kGun, info) && gunhost::Ready(kGun, t0 + 200 + hostrules::kIdleMs + 1000) &&
                           !gunhost::Ready(kGun, t0 + 200 + hostrules::kIdleLongMs + 1000);
        gunhost::SetLong(false);
        CheckF(stays && !gunhost::Ready(kGun, t0 + 200 + hostrules::kIdleMs + 1000), "w13 kept long: past %llu s idle, not past %llu s; off again as before",
               hostrules::kIdleMs / 1000, hostrules::kIdleLongMs / 1000);
        // (A kind named as hosted is kept Ready all along (its idle clock starts again at each Sweep that names it: a death's wait with the chest items, #55),
        // and let go of kIdleMs after the last Sweep that named it.)
        const uint32_t hosted[1] = {kGun};
        const unsigned long long named = t0 + 200 + hostrules::kIdleMs + 1000;
        gunhost::Sweep(named, hosted, 1);
        const bool kept = gunhost::Ready(kGun, t0 + 200) && gunhost::Ready(kGun, named + 1000);
        gunhost::Sweep(named + 1000, nullptr, 0);
        const bool notYet = gunhost::Info(kGun, info);
        gunhost::Sweep(named + hostrules::kIdleMs + 1000, nullptr, 0);
        const bool gone = !gunhost::Info(kGun, info);
        CheckF(kept && notYet && gone, "w13 a kind idle %llu s: kept (and Ready) while hosted, let go of that long after it last was", hostrules::kIdleMs / 1000);
    }
    // ---- w14: Clear ----
    {
        KeepFrame(g.imm, g, fr, exact, t0 + 300);
        const bool ready = gunhost::Ready(kGun, t0 + 300);
        gunhost::Clear();
        CheckF(ready && !gunhost::Ready(kGun, t0 + 300), "w14 lyinghost 0: everything kept let go of (Clear)");
        HostedFrame after = HostFrame(g.imm, g, fr, exact, t0 + 310, 30);
        CheckF(after.colourDraws == 0 && after.depthDraws == 0, "w14 ... nothing drawn by Host after (%s)", after.colourWhy);
    }

    // ---- w15: a stale view left bound in a pixel shader's slot at the keep, gone in the host pass (the review of d43b6df, its P3) ----
    // (The lying gun's pixel shader reads no view, but slot 0 held the 352-byte one from an earlier draw as it was kept; the other gun's colour draw left
    // a 64-byte buffer there. Before: its colour draw left out, its depth drawn: 272 pixels of depth and stencil 32 with nothing in the G-buffer.)
    {
        gunhost::Clear();
        GameFrame(g.imm, g, fr, exact, ref);
        KeepFrame(g.imm, g, fr, exact, t0 + 400);
        gunhost::TakeStats();
        const HostedFrame a = HostFrame(g.imm, g, fr, exact, t0 + 410, 300, true, 0, &StaleViewGone);
        const HostedFrame b = HostFrame(g.imm, g, fr, exact, t0 + 411, 301, true, 0, &StaleViewGone);
        ReadBack(g, got);
        const int alone = DepthOnly(ReadDepth(g), got);
        const gunhost::Stats s = gunhost::TakeStats();
        CheckF(a.colourDraws == 1 && b.colourDraws == 1 && b.depthDraws == 1 && s.noView == 0,
               "w15 its colour draw drawn though its pixel shader's view slot holds another buffer now (%d, %d drawn: %s; its depth %d the frame after)",
               a.colourDraws, b.colourDraws, b.colourWhy, b.depthDraws);
        CheckF(Differ(ref, got) == 0 && alone == 0 && s.viewStandIns >= 1,
               "w15 ... with the vertex shader's view in that slot (%u slots so bound): as the game's own (%d differ), %d pixels of its depth alone", s.viewStandIns,
               Differ(ref, got), alone);
    }
    // ---- w16: a pixel shader's view of a size the host pass has nowhere: drawn with the one it was kept with ----
    {
        gunhost::Clear();
        g_markedView = g.view80;  // (an 80-byte buffer the first-person views went into: a view by its buffer)
        Clear(g.imm, g);
        Common(g.imm, g, fr);
        g.imm->PSSetConstantBuffers(3, 1, &g.view80);
        DepthPass(g.imm, g);
        LyingDraw(g.imm, g, exact, fr.tint, kDepthCount, kDepthStart, true, t0 + 500);
        ColourPass(g.imm, g);
        LyingDraw(g.imm, g, exact, fr.tint, kColourCount, kColourStart, true, t0 + 500);
        gunhost::KindInfo info;
        gunhost::Info(kGun, info);
        gunhost::TakeStats();
        const HostedFrame a = HostFrame(g.imm, g, fr, exact, t0 + 510, 310, true, 0, &NoPsSlot3);
        NoPsSlot3(g.imm, g);  // (the depth pass's host too: slot 3 empty from the start)
        const HostedFrame b = HostFrame(g.imm, g, fr, exact, t0 + 511, 311, true, 0, &NoPsSlot3);
        ReadBack(g, got);
        const gunhost::Stats s = gunhost::TakeStats();
        CheckF(std::strstr(info.cbs, "ps") && std::strstr(info.cbs, "3:80 view") && a.colourDraws == 1 && b.colourDraws == 1 && b.depthDraws == 1 &&
                   Differ(ref, got) == 0 && s.viewStandIns >= 2,
               "w16 kept with an 80-byte view in its pixel shader's slot 3 (%s), none of that size in the host pass: drawn with the kept one (%d, %d; %u slots so "
               "bound), as the game's own (%d differ)", info.cbs, a.colourDraws, b.colourDraws, s.viewStandIns, Differ(ref, got));
        g_markedView = nullptr;
        NoPsSlot3(g.imm, g);
    }
    // ---- w17: its depth draws in an eye only right after its colour draws were all drawn there ----
    {
        gunhost::Clear();
        KeepFrame(g.imm, g, fr, exact, t0 + 600);
        gunhost::TakeStats();
        const HostedFrame a0 = HostFrame(g.imm, g, fr, exact, t0 + 610, 400, true, 0);
        const HostedFrame a1 = HostFrame(g.imm, g, fr, exact, t0 + 611, 400, true, 1, &NoVertexView);  // (the right eye's colour draw left out)
        const HostedFrame b0 = HostFrame(g.imm, g, fr, exact, t0 + 620, 401, true, 0);
        const HostedFrame b1 = HostFrame(g.imm, g, fr, exact, t0 + 621, 401, true, 1, &NoVertexView);
        ReadBack(g, got);
        const int alone = DepthOnly(ReadDepth(g), got);
        const gunhost::Stats s = gunhost::TakeStats();
        CheckF(a0.depthDraws == 0 && a0.colourDraws == 1 && b0.depthDraws == 1 && b0.colourDraws == 1,
               "w17 the left eye: its depth held back in its first frame (its colour first), both the next");
        CheckF(a1.colourDraws == 0 && b1.depthDraws == 0 && b1.colourDraws == 0 && alone == 0 && s.depthHeld == 3,
               "w17 the right eye, its colour draw left out (no view in its vertex shader's slots): its depth never drawn either (%d pixels of its depth alone; "
               "%u depth passes held back: the left eye's first, the right eye's two)", alone, s.depthHeld);
        const HostedFrame c1 = HostFrame(g.imm, g, fr, exact, t0 + 630, 402, true, 1);
        const HostedFrame d1 = HostFrame(g.imm, g, fr, exact, t0 + 640, 403, true, 1);
        const HostedFrame e1 = HostFrame(g.imm, g, fr, exact, t0 + 650, 406, true, 1);
        CheckF(c1.depthDraws == 0 && c1.colourDraws == 1 && d1.depthDraws == 1 && d1.colourDraws == 1 && e1.depthDraws == 0 && e1.colourDraws == 1,
               "w17 ... its colour drawn there again: its depth back the frame after; its colour last drawn %d frames before: held back again (%u at most)",
               406 - 403, hostrules::kColourFrames);
    }
    // ---- w18: a part the game stopped drawing: left out, then let go of; its draws from before not churned at a new time it lies ----
    {
        gunhost::Clear();
        gunhost::TakeStats();
        const unsigned long long t = t0 + 10000;
        Clear(g.imm, g);
        Common(g.imm, g, fr);
        DepthPass(g.imm, g);
        LyingDraw(g.imm, g, exact, fr.tint, kDepthCount, kDepthStart, true, t);
        ColourPass(g.imm, g);
        LyingDraw(g.imm, g, exact, fr.tint, kColourCount, kColourStart, true, t);
        LyingDraw(g.imm, g, exact, fr.tint, 36, 36, true, t);  // (a part drawn on its own: its sight, 36 indices from 36)
        gunhost::KindInfo first;
        gunhost::Info(kGun, first);
        // It lies again 3 s later without the part (a new time it lies, the part no longer drawn).
        KeepFrame(g.imm, g, fr, exact, t + 3000);
        gunhost::KindInfo again;
        gunhost::Info(kGun, again);
        const gunhost::Stats s1 = gunhost::TakeStats();
        const HostedFrame h1 = HostFrame(g.imm, g, fr, exact, t + 3100, 500);
        CheckF(first.colour == 2 && first.depth == 1 && again.colour == 2 && s1.letGo == 0 && h1.colourDraws == 1,
               "w18 a part noted when it lay before, not now: kept a while (%d colour draws kept; %u let go of: none churned at a new time it lies) but "
               "left out of the host (%d colour draw drawn)", again.colour, s1.letGo, h1.colourDraws);
        KeepFrame(g.imm, g, fr, exact, t + 4500);
        KeepFrame(g.imm, g, fr, exact, t + 5500);  // (noted 2.5 s this time: a draw not noted since is the game's no more)
        gunhost::KindInfo later;
        gunhost::Info(kGun, later);
        const gunhost::Stats s2 = gunhost::TakeStats();
        const HostedFrame h2 = HostFrame(g.imm, g, fr, exact, t + 5600, 510);
        CheckF(later.colour == 1 && later.depth == 1 && s2.letGo == 1 && h2.colourDraws == 1,
               "w18 ... noted 2.5 s this time without it: let go of (%u; %d colour, %d depth draws kept), the host its body alone (%d)", s2.letGo, later.colour,
               later.depth, h2.colourDraws);
    }
    // ---- w19: the game's vertex buffer put in another's place at each keep: its copies stay its two ----
    {
        gunhost::Clear();
        int copied[4] = {}, held[4] = {};
        ID3D11Buffer* const own = g.gunVb;
        for (int round = 0; round < 4; ++round) {
            ID3D11Buffer* vb = MakeBuffer(g.device, static_cast<UINT>(g.gunVertices.size() * sizeof(Vertex)), D3D11_USAGE_DEFAULT, D3D11_BIND_VERTEX_BUFFER,
                                          g.gunVertices.data());
            g.gunVb = vb;
            KeepFrame(g.imm, g, fr, exact, t0 + 20000 + 2500ull * round);  // (2.5 s on: its states kept again, from the new buffer)
            g.gunVb = own;
            if (vb)
                vb->Release();  // (the game lets its old one go)
            gunhost::KindInfo info;
            gunhost::Info(kGun, info);
            copied[round] = info.meshCopied, held[round] = info.meshHeld;
        }
        GameFrame(g.imm, g, fr, exact, ref);
        HostFrame(g.imm, g, fr, exact, t0 + 30000, 600);
        HostFrame(g.imm, g, fr, exact, t0 + 30001, 601);
        ReadBack(g, got);
        CheckF(copied[0] == 2 && copied[1] == 2 && copied[2] == 2 && copied[3] == 2 && held[3] == 0 && Differ(ref, got) == 0,
               "w19 the game's vertex buffer another at each of 4 keeps: its mesh copies %d %d %d %d (vertices and indices: the one before let go of), hosted "
               "from the newest as the game's own (%d differ)", copied[0], copied[1], copied[2], copied[3], Differ(ref, got));
    }
    // ---- w20: the Mk11's depth body: nine of the mod's draws for one of the game's, kept ----
    {
        gunhost::Clear();
        gunhost::TakeStats();
        constexpr uint32_t kMk11 = 7777;
        uint8_t placed[4096];
        GunPalette(exact, placed);
        auto noteDraw = [&](int subs, unsigned long long now) {
            Clear(g.imm, g);
            Common(g.imm, g, fr);
            DepthPass(g.imm, g);
            const UINT stride = sizeof(Vertex), offset = 0;
            g.imm->IASetVertexBuffers(0, 1, &g.gunVb, &stride, &offset);
            g.imm->IASetIndexBuffer(g.gunIb, DXGI_FORMAT_R16_UINT, 0);
            gunhost::Begin();
            Write(g.imm, g.mod, placed, 4096);
            g.imm->VSSetConstantBuffers(1, 1, &g.mod);
            for (int i = 0; i < subs; ++i)
                gunhost::Note(g.imm, 6, kDepthStart + 6 * static_cast<UINT>(i % 12), 0, placed, 4096);  // (3 pieces, 2 handle runs, 4 shaft faces)
            g.imm->VSSetConstantBuffers(1, 1, &g.palette);
            gunhost::End(g.imm, TestFns(), kMk11, kDepthCount, kDepthStart, 0, exact, g.palette, now);
        };
        noteDraw(9, t0 + 40000);
        gunhost::KindInfo nine;
        const bool have = gunhost::Info(kMk11, nine);
        const gunhost::Stats s9 = gunhost::TakeStats();
        noteDraw(13, t0 + 40100);
        gunhost::KindInfo after;
        gunhost::Info(kMk11, after);
        const gunhost::Stats s13 = gunhost::TakeStats();
        CheckF(have && nine.depth == 1 && nine.subs == 9 && s9.refused == 0, "w20 the Mk11's depth body, 9 of the mod's draws (its handle and shaft out): kept (%d)",
               nine.subs);
        CheckF(after.subs == 9 && s13.refused == 1 && std::strstr(s13.refusal, "more than 12") != nullptr,
               "w20 ... 13 of them: not kept, the ones before as they were (%d), said (%s)", after.subs, s13.refusal);
    }
    BodyChecks(g, t0 + 100000);
    // ---- w25-w28: the grenade in the hand: the game's own draw kept as drawn, drawn at bones given (gunhost::KeepAsDrawn, HostBones) ----
    {
        gunhost::Clear();
        gunhost::TakeStats();
        constexpr uint32_t kM67 = 0x80000000u | 7065u;  // (skin.cpp's kind for it: never a gun's)
        const unsigned long long t = t0 + 200000;
        // The game draws "its grenade" (the test's gun mesh) in its own arm, both passes, its own bones; the mod keeps each draw as it's made.
        auto keepAsDrawn = [&](const float* heldPose, unsigned long long now) {
            uint8_t game[4096];
            GunPalette(heldPose, game);
            Clear(g.imm, g);
            Common(g.imm, g, fr);
            const UINT stride = sizeof(Vertex), offset = 0;
            for (int pass = 0; pass < 2; ++pass) {
                if (pass == 0)
                    DepthPass(g.imm, g);
                else
                    ColourPass(g.imm, g);
                const UINT count = pass == 0 ? kDepthCount : kColourCount, start = pass == 0 ? kDepthStart : kColourStart;
                Write(g.imm, g.palette, game, 4096);
                Write(g.imm, g.material, fr.tint, 16);
                g.imm->IASetVertexBuffers(0, 1, &g.gunVb, &stride, &offset);
                g.imm->IASetIndexBuffer(g.gunIb, DXGI_FORMAT_R16_UINT, 0);
                gunhost::KeepAsDrawn(g.imm, TestFns(), kM67, count, start, 0, g.palette, game, 4096, now);
                g.imm->DrawIndexed(count, start, 0);
            }
        };
        const float held[12] = {1, 0, 0, 0.5f, 0, 1, 0, -0.5f, 0, 0, 1, 0.25f};
        keepAsDrawn(held, t);
        gunhost::KindInfo info;
        bool madeOnly = true;
        const bool have = gunhost::Info(kM67, info) && gunhost::KeptAsDrawn(kM67, &madeOnly);
        CheckF(have && !madeOnly && info.colour == 1 && info.depth == 1 && info.subs == 2 && info.meshCopied == 2,
               "w25 the game's own draws kept as it drew them, both passes (%d colour, %d depth, %d sub-draws, its mesh copied %d): %s", info.colour,
               info.depth, info.subs, info.meshCopied, info.draws);
        // Drawn at the hand: the bones given (the body at the exact pose, its second bone on it as the game's own), after the other gun's draws.
        float bones[24], sight[12] = {1, 0, 0, 0, 0, 1, 0, 0.03125f, 0, 0, 1, 0};
        std::memcpy(bones, exact, 48);
        hostrules::Compose(exact, sight, bones + 12);
        auto hostBones = [&](int n, unsigned long long now, uint32_t serial, gunhost::HostOut* depthOut, gunhost::HostOut* colourOut) {
            Clear(g.imm, g);
            Common(g.imm, g, fr);
            uint8_t host[4096];
            HostPalette(host);
            const gunhost::Fns fns = TestFns();
            DepthPass(g.imm, g);
            GameDraw(g.imm, g, g.hostVb, g.hostIb, host, fr.hostTint, kHostCount, 0);
            const gunhost::HostOut d = gunhost::HostBones(g.imm, fns, kM67, bones, n, true, now, 0, serial);
            ColourPass(g.imm, g);
            GameDraw(g.imm, g, g.hostVb, g.hostIb, host, fr.hostTint, kHostCount, 0);
            const gunhost::HostOut c = gunhost::HostBones(g.imm, fns, kM67, bones, n, true, now, 0, serial);
            if (depthOut)
                *depthOut = d;
            if (colourOut)
                *colourOut = c;
        };
        GameFrame(g.imm, g, fr, exact, ref);
        gunhost::HostOut d1, c1, d2, c2;
        hostBones(2, t + 10, 700, &d1, &c1);
        hostBones(2, t + 20, 701, &d2, &c2);
        ReadBack(g, got);
        CheckF(d1.draws == 0 && c1.draws == 1 && d2.draws == 1 && c2.draws == 1 && Differ(ref, got) == 0,
               "w26 drawn by HostBones at the bones given (its first frame's depth held back: %s): the same pixels as the game's own draws there (%d differ)",
               d1.why, Differ(ref, got));
        // Its second bone folded away (the body alone, its pin and ring drawn apart): fewer pixels, none outside the whole one's.
        hostBones(1, t + 30, 702, nullptr, nullptr);
        Image one[3];
        ReadBack(g, one);
        int outside = 0;
        for (size_t px = 0; px < one[0].size(); ++px)
            outside += one[0][px] != 0 && got[0][px] == 0;
        CheckF(Covered(one[0]) < Covered(got[0]) && Covered(one[0]) > Covered(got[0]) / 4 && outside == 0,
               "w27 its second bone zero (n 1): %d pixels covered of the whole one's %d, none outside it (the part on bone 1 folded onto a point)",
               Covered(one[0]), Covered(got[0]));
        // In two parts, as the grenade once its ring pulls: each draw's first half (the body, bone 0's) and its second (bone 1's) by runs of the mesh's
        // indices, at the same bones: the same pixels as the whole; the first alone as folding the second away; the second alone none of the first's.
        {
            const hostrules::Span first[2] = {{kColourStart, kColourCount / 2}, {kDepthStart, kDepthCount / 2}},
                                  second[2] = {{kColourStart + kColourCount / 2, kColourCount / 2}, {kDepthStart + kDepthCount / 2, kDepthCount / 2}};
            auto hostParts = [&](bool a, bool b, unsigned long long now, uint32_t serial) {
                Clear(g.imm, g);
                Common(g.imm, g, fr);
                uint8_t host[4096];
                HostPalette(host);
                int draws = 0;
                for (int pass = 0; pass < 2; ++pass) {
                    if (pass == 0)
                        DepthPass(g.imm, g);
                    else
                        ColourPass(g.imm, g);
                    GameDraw(g.imm, g, g.hostVb, g.hostIb, host, fr.hostTint, kHostCount, 0);
                    if (a)
                        draws += gunhost::HostBones(g.imm, TestFns(), kM67, bones, 2, true, now, 0, serial, first, 2).draws;
                    if (b)
                        draws += gunhost::HostBones(g.imm, TestFns(), kM67, bones, 2, true, now, 0, serial, second, 2).draws;
                }
                return draws;
            };
            Image both[3], body[3], rest[3];
            const int nBoth = hostParts(true, true, t + 40, 703);
            ReadBack(g, both);
            const int nBody = hostParts(true, false, t + 50, 704);
            ReadBack(g, body);
            const int nRest = hostParts(false, true, t + 60, 705);
            ReadBack(g, rest);
            CheckF(nBoth == 4 && nBody == 2 && nRest == 2 && Differ(ref, both) == 0 && Differ(one, body) == 0 && Covered(rest[0]) > 0 &&
                       Covered(rest[0]) < Covered(got[0]),
                   "w25 in two parts by runs of its indices (the grenade without its pin, and its pin and ring alone): together the same pixels as the whole (%d "
                   "differ); the first alone as with its second bone folded away (%d differ); the second alone %d pixels of the whole one's %d",
                   Differ(ref, both), Differ(one, body), Covered(rest[0]), Covered(got[0]));
        }
        // Unpinned: let go by Sweep's idle rule (past kIdleMs idle, nothing hosted); kept again and pinned: kept through it, drawn again; let go by Clear.
        const unsigned long long idle = hostrules::kIdleMs + 60000;
        gunhost::Sweep(t + 30 + idle, nullptr, 0);
        const bool unpinnedGone = !gunhost::KeptAsDrawn(kM67);
        const unsigned long long t2 = t + 30 + idle + 1000;
        keepAsDrawn(held, t2);
        gunhost::Pin(kM67);
        gunhost::Sweep(t2 + idle, nullptr, 0);
        const bool keptPinned = gunhost::KeptAsDrawn(kM67) && gunhost::Pinned(kM67);
        gunhost::HostOut d3, c3;
        hostBones(2, t2 + idle + 10, 710, &d3, &c3);
        gunhost::Clear();
        const bool goneAfterClear = !gunhost::KeptAsDrawn(kM67) && !gunhost::Pinned(kM67);
        CheckF(unpinnedGone && keptPinned && c3.draws == 1 && goneAfterClear,
               "w28 unpinned: let go by Sweep's idle rule (%llu s idle); kept again and pinned: kept through it (drawn again: %d), let go by Clear (lyinghost 0)",
               idle / 1000, c3.draws);
    }
    DiskChecks(g, t0 + 900000);
    // ---- w26: a thing of the world's in a hand (gunhost::Fns::depthOfColour): its colour draw alone kept, its depth in a depth pass by that draw, by the pass's own state ----
    {
        gunhost::Clear();
        constexpr uint32_t kToy = 0x544F0000u;
        const unsigned long long t = t0 + 90000;
        const UINT stride = sizeof(Vertex), offset = 0;
        uint8_t game[4096], host[4096];
        GunPalette(exact, game);
        HostPalette(host);
        Clear(g.imm, g);
        Common(g.imm, g, fr);
        ColourPass(g.imm, g);
        Write(g.imm, g.palette, game, 4096);
        Write(g.imm, g.material, fr.tint, 16);
        g.imm->IASetVertexBuffers(0, 1, &g.gunVb, &stride, &offset);
        g.imm->IASetIndexBuffer(g.gunIb, DXGI_FORMAT_R16_UINT, 0);
        gunhost::KeepAsDrawn(g.imm, TestFns(), kToy, kColourCount, kColourStart, 0, g.palette, game, 4096, t);
        float bones[24], sight[12] = {1, 0, 0, 0, 0, 1, 0, 0.03125f, 0, 0, 1, 0};
        std::memcpy(bones, exact, 48);
        hostrules::Compose(exact, sight, bones + 12);
        gunhost::Fns fns = TestFns();
        fns.stencilRef = 32;
        // (What's laid in the depth pass is what the game's own colour draw, testing EQUAL, then finds: all of it with the flag, none without.)
        const auto depthThenOwn = [&](bool flag, uint32_t serial, gunhost::HostOut& d) {
            fns.depthOfColour = flag;
            ColourPass(g.imm, g);
            GameDraw(g.imm, g, g.hostVb, g.hostIb, host, fr.hostTint, kHostCount, 0);
            gunhost::HostBones(g.imm, fns, kToy, bones, 2, true, t, 0, serial);  // (the frame before's colour: DepthAfterColour)
            Clear(g.imm, g);
            Common(g.imm, g, fr);
            DepthPass(g.imm, g);
            GameDraw(g.imm, g, g.hostVb, g.hostIb, host, fr.hostTint, kHostCount, 0);
            d = gunhost::HostBones(g.imm, fns, kToy, bones, 2, true, t, 0, serial + 1);
            ColourPass(g.imm, g);
            GameDraw(g.imm, g, g.gunVb, g.gunIb, game, fr.tint, kColourCount, kColourStart);
            GameDraw(g.imm, g, g.hostVb, g.hostIb, host, fr.hostTint, kHostCount, 0);
        };
        gunhost::HostOut with, without;
        GameFrame(g.imm, g, fr, exact, ref);
        depthThenOwn(true, 800, with);
        ReadBack(g, got);
        const int differ = Differ(ref, got);
        depthThenOwn(false, 810, without);
        Image none[3];
        ReadBack(g, none);
        CheckF(with.draws == 1 && differ == 0 && without.draws == 0 && Covered(none[0]) < Covered(ref[0]),
               "w26 a colour draw's depth in the depth pass (depthOfColour): %d drawn, the same pixels as the game's own (%d differ); without the flag %d drawn (%s), %d pixels of %d", with.draws, differ,
               without.draws, without.why, Covered(none[0]), Covered(ref[0]));
        hostrules::Pass colour, shadow;
        colour.colour = colour.depth = shadow.depth = true, colour.width = 4320, colour.height = 2160, shadow.width = shadow.height = 2048;
        hostrules::Pass last = colour;
        last.colour = false, last.samples = 1;
        CheckF(hostrules::DepthOfColour(colour, last) && !hostrules::DepthOfColour(colour, shadow) && !hostrules::DepthOfColour(colour, colour), "w26 ... in the picture's own depth passes alone, never a shadow map's");
    }
    gunhost::Clear();
    g.Release();
}

}  // namespace

int main() {
    PureChecks();
    GpuChecks();
    std::printf("%d of %d checks failed\n", g_failures, g_checks);
    return g_failures;
}
