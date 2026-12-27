// The train's M9 as a held gun (src/trainpistol.h, weapon.txt "trainpistol 1", off by default), without the game: its rows, its word, its magazine and slide
// by either hand through the very module hands.cpp runs (src/handmag.cpp), the fingers that bring a fresh magazine home (src/maghome.h), the hands on its
// grip against the bare hands' own mesh and the gun's, and the places in the sources that carry it (docs/research/floor-guns.md). Each check prints PASS or FAIL, or SKIP
// with the command that makes what it reads; then the totals. The exit code is the number failed. Reads only.
//   t1  every fitted table rigid (its magazine's and slide's holds, its ways' rows), the slide's hold its palm's inverse
//   t2  its rows: the block's own words (a button and nothing else lets the magazine out, no knock, a bolt catch, dry its slide on its stop), its ways from seat to
//       mouth and back along one straight line, its box, port, sights, eye and rear in order; its scatter's row, speed, shape's name, opt-in number
//   t3  the word: "trainpistol 1", "0", alone; never "pistoltest 1"; said once a change; off with no line (kOnByDefault)
//   c1  its count with nothing left (SeeBare): run dry with no spare rounds shown empty, rounds given to an empty one kept; anything else left alone
//   c2  the car ride (a script that gives 15 to a pistol it sees empty) through the very rules ammo.cpp and hands.cpp run: every gift comes, all 15 fire; and
//       without SeeBare it's dry for good after the first; with spare rounds nothing of it runs
//   c3  the hand-over (grasp.h's handgripsApart): the trigger hand lets go with the other round the grip: the pistol glides to that hand from where it was, no
//       jump, nothing fires on the way, held and firing there; without the word (the Javelin) at once, as before
//   t4  the slide drawn on its stop while dry, never further forward; the pull that chambers: only dry, with the magazine in and rounds in it; its clips
//   b1  either hand: a squeeze on the seated magazine takes nothing and claims nothing (the grip's)
//   b2  either hand: a fresh one from the belly brought under the grip: caught, home straight up its line; the hand over from the carry's hold to the push's by the
//       mouth, no jump in the magazine or the glove, the fingers with it
//   b3  either hand: the slide taken by the trigger over its back, drawn its whole travel and let go: chambered; under half: not; run dry, taken where it stands on
//       its stop, and let go there: home, chambered, its take silent
//   b4  another gun's magazine as before: no hand over on its way in (Result::home 0), its slide's take no further back for a dry frame
//   h1  the bare hands on its grip (build\mesh_18108_16053_*, survey\M9_partial_gloves.bin, m9_solid.bin): no finger more than 1.5 mm in it, right, and left mirrored
//   h2  the carry's hand clear of the gun by the mouth's end of the way, the push's all the way in, by those meshes
//   s1  the sources: every place that carries it asks the word or its row
// Usage: trainpistoltest [build folder [src folder]]
//        trainpistoltest --fit [build folder]     (finds the grip's shift and opening on those meshes: trainpistol.h's numbers)

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../src/barehold.h"
#include "../src/gunbodies.h"
#include "../src/gunprofile.h"
#include "../src/grasp.h"
#include "../src/gunshape.h"
#include "../src/handmag.h"
#include "../src/handpose.h"
#include "../src/maghome.h"
#include "../src/mp7rows.h"
#include "../src/pickrules.h"
#include "../src/recoilguns.h"
#include "../src/shaperecipes.h"
#include "../src/swayown.h"
#include "../src/trainpistol.h"
#include "barehands.h"
#include "streetrec.h"

namespace {

using namespace streetrec;
using namespace trainpistol;

constexpr float kDt = 1.0f / 72.0f;
constexpr float kDeepest = 0.0015f;  // no finger further into what it holds
constexpr float kHandInGlove[2][3] = {{0.5363f, 1.0976f, 0.2092f}, {-0.5363f, 1.0976f, 0.2092f}};  // handmag.cpp's
const float kGunPose[12] = {0.9848f, 0.0f, 0.1736f, 0.05f, 0.0f, 1.0f, 0.0f, -0.2f, -0.1736f, 0.0f, 0.9848f, -0.6f};
const char* const kSide[2] = {"left", "right"};

bool RigidTable(const float* m) { return std::fabs(Determinant(m) - 1.0f) < 0.001f && OffTurn(m) < 0.002f; }

// A bone from one place to another by a share, about a point (hands.cpp's BlendAbout, its turns only: these tables are turns).
void BlendAbout(const float* a, const float* b, float s, const float* p, float* out) {
    float m[9];
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c)
            m[r * 3 + c] = a[r * 4 + c] + (b[r * 4 + c] - a[r * 4 + c]) * s;
    for (int k = 0; k < 12; ++k) {  // (made a turn again: Newton's step towards the nearest one)
        const float d = m[0] * (m[4] * m[8] - m[5] * m[7]) - m[1] * (m[3] * m[8] - m[5] * m[6]) + m[2] * (m[3] * m[7] - m[4] * m[6]);
        const float it[9] = {(m[4] * m[8] - m[5] * m[7]) / d, (m[5] * m[6] - m[3] * m[8]) / d, (m[3] * m[7] - m[4] * m[6]) / d,
                             (m[2] * m[7] - m[1] * m[8]) / d, (m[0] * m[8] - m[2] * m[6]) / d, (m[1] * m[6] - m[0] * m[7]) / d,
                             (m[1] * m[5] - m[2] * m[4]) / d, (m[2] * m[3] - m[0] * m[5]) / d, (m[0] * m[4] - m[1] * m[3]) / d};
        for (int i = 0; i < 9; ++i)
            m[i] = 0.5f * (m[i] + it[i]);
    }
    float pa[3], pb[3];
    Apply(a, p, pa), Apply(b, p, pb);
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c)
            out[r * 4 + c] = m[r * 3 + c];
        out[r * 4 + 3] = pa[r] + (pb[r] - pa[r]) * s - (m[r * 3] * p[0] + m[r * 3 + 1] * p[1] + m[r * 3 + 2] * p[2]);
    }
}

void T1() {
    bool tables = RigidTable(pistolposes::kOnPalmG2) && RigidTable(pistolposes::kOnPalmSeated) && RigidTable(pistolposes::kSlidePalm) && RigidTable(kSlideHold.m) &&
                  RigidTable(kMagRest);
    for (const auto& row : kWayOff)
        tables = tables && RigidTable(row + 1);
    for (const auto& row : kWayOn)
        tables = tables && RigidTable(row + 1);
    float same[12], worst = 0.0f;
    Compose(kSlideHold.m, pistolposes::kSlidePalm, same);
    for (int i = 0; i < 12; ++i)
        worst = std::max(worst, std::fabs(same[i] - (i % 5 == 0 ? 1.0f : 0.0f)));
    char what[200];
    std::snprintf(what, sizeof(what), "its holds and its ways' rows rigid %d; the slide's hold times its palm the identity to %.6f", tables, worst);
    Check(tables && worst < 1e-3f, "t1", what);
}

void T2() {
    const handmag::Gun& g = kMag;
    const bool words = g.button && g.buttonOnly && g.noKnock && g.boltCatch && g.homeHold == g_push.hold && g.homeFingers == g_push.bones &&
                       g.hold == pistolposes::kOnPalmG2 && g.fingers == pistolposes::kCarryG2 && g.slideLock == kSlideLock && g.leverTravel == kSlideTravel &&
                       kSlideLock < kSlideTravel && kSlideLock > 0.5f * kSlideTravel && !g.belt && !g.wide && !g.baseHold;
    Check(words, "t2a", "its block: its button alone lets the magazine out, no knock, a catch, the carry and the push that brings it home, its slide's stop past half its travel");
    // Its ways: one straight line down the grip, home the identity, out just clear of the lip.
    const float down = std::sqrt(kLineY * kLineY + kLineZ * kLineZ), rake = std::atan2(kLineZ, kLineY) / kDegree;
    const float* out = kWayOff[1] + 1;
    const float* in = kWayOn[0] + 1;
    const bool ends = PlaceApart(out, in) < 1e-6f && PlaceApart(kWayOff[0] + 1, kWayOn[1] + 1) < 1e-6f && kWayOff[0][8] == 0.0f && kWayOff[1][0] == kMouth && kWayOn[1][0] == kMouth;
    // (The magazine's own box, seated: its top on the block's top, its plate on the grab; moved out its top is under the grip's lip, y -0.086 at the back.)
    float seatedTop[3], plate[3];
    const float top[3] = {0.0f, kBoxMax[1], 0.5f * (kBoxMin[2] + kBoxMax[2])}, bottom[3] = {0.0f, kBoxMin[1], top[2]};
    Apply(kMagRest, top, seatedTop), Apply(kMagRest, bottom, plate);
    char what[500];
    std::snprintf(what, sizeof(what), "its ways one line (%.4f long, raked %.2f degrees), their ends each other's %d; the seated magazine's top %.1f mm from the block's, its plate %.1f mm from the grab",
                  down, rake, ends, Distance(seatedTop, kTop) * 1000.0f, Distance(plate, kPlate) * 1000.0f);
    Check(Near(down, 1.0f, 0.001f) && Near(rake, 15.98f, 0.05f) && ends && Distance(seatedTop, kTop) < 0.012f && Distance(plate, kPlate) < 0.012f, "t2b", what);
    const bool places = kSights[1] > kMuzzle[1] && kSights[2] == kMuzzle[2] && kPort[0] < 0.0f && kPort[2] < kMuzzle[2] && kEyeZ < kRearZ && kRearZ < kSights[2] && kSlide[1] < kSights[1] &&
                        kRightPalm[0] < 0.0f && kLeftPalm[0] > 0.0f && kButton[0] > 0.0f && kSlideStop[0] > 0.0f;
    Check(places, "t2c", "its places in order: the sights over the muzzle, the port right and behind it, the eye behind the rear ears, the slide's hold under the sights, a palm a side, "
                         "the button and the stop on the left");
    const recoilguns::Row *body = recoilguns::ByBody(kBody), *shape = recoilguns::ByShape(kShape), *train = recoilguns::ByBody(1);
    const char* twin = nullptr;
    for (const swayown::Twin& t : swayown::kTwins)
        if (t.gun == kSpreadRow)
            twin = t.other;
    const shaperecipes::Recipe* recipe = shaperecipes::Find(kShape);
    const gunbodies::Body* fallen = gunbodies::For(kShape);
    const bool tablesOk = body && body == shape && body == train && std::strcmp(body->name, kName) == 0 && body->speed == kSpeed && body->magazine == 16 &&
                          std::strcmp(gunprofile::NameOf(kShape), kName) == 0 && twin && recipe && recipe->draws[0].count == kBody && recipe->draws[0].ibBytes == kIndexBytes &&
                          recipe->draws[0].vbBytes == kVertexBytes && fallen && fallen->spec->capacity == 15;
    std::snprintf(what, sizeof(what), "the tables: its recoil row by its body, its shape and the train rig's id one %d (%s, %.0f m/s, %d), its name, its scatter's twin (%s), its shape's recipe %d, its "
                                      "body let go of %d",
                  body && body == shape && body == train, body ? body->name : "none", body ? body->speed : 0.0f, body ? body->magazine : 0, twin ? twin : "none", recipe != nullptr, fallen != nullptr);
    Check(tablesOk, "t2d", what);
}

void T3() {
    std::string said;
    int times = 0;
    const auto say = [&](const char* s) { said = s, ++times; };
    const bool before = On() == kOnByDefault;
    Words none, on, off, alone, other;
    const bool took = on.Take("trainpistol 1") && off.Take("trainpistol 0") && alone.Take("  trainpistol"), left = !other.Take("pistoltest 1") && !other.Take("pistolfingers 25 25 25");
    on.Apply(say), on.Apply(say);
    const bool turned = On() && times == 1 && Has(said, "trainpistol 1") && OwnDepth(kDepth, kDepthStart) && !OwnDepth(kBody, kBodyStart);
    none.Apply(say);
    const bool back = On() == kOnByDefault && times == (kOnByDefault ? 1 : 2) && (kOnByDefault || (Has(said, "the default") && !OwnDepth(kDepth, kDepthStart)));
    char what[300];
    std::snprintf(what, sizeof(what), "the word: at start the default %d; taken %d, others left %d; on, said once %d; no line: the default again %d (%s); \"0\" off %d, alone on %d", before, took, left,
                  turned, back, kOnByDefault ? "on" : "off", !off.on, alone.on);
    Check(before && took && left && turned && back && !off.on && alone.on, "t3", what);
}

void T4() {
    const handmag::Gun* other = &mp7rows::kMag;
    const bool back = SlideBack(&kMag, true, 0.0f) == kSlideLock && SlideBack(&kMag, true, 0.040f) == 0.040f && SlideBack(&kMag, false, 0.0f) == 0.0f && SlideBack(other, true, 0.0f) == 0.0f &&
                      SlideBack(nullptr, true, 0.01f) == 0.01f;
    const bool pull = PullChambers(&kMag, true, false, 15) && !PullChambers(&kMag, false, false, 15) && !PullChambers(&kMag, true, true, 15) && !PullChambers(&kMag, true, false, 0) &&
                      !PullChambers(&kMag, true, false, 1) && !PullChambers(other, true, false, 15);
    const auto is = [](const char* kind, const char* want) { return Clip(kShape, kind) && std::strcmp(Clip(kShape, kind), want) == 0; };
    const bool clips = is("mag_out", "pistol_mag_out") && is("mag_in", "pistol_mag_in") && is("bolt", "pistol_slide") && is("lever", "pistol_slide_back") && !Clip(kShape, "belt") && !Clip("mp7", "bolt") && !Clip(nullptr, "bolt");
    char what[200];
    std::snprintf(what, sizeof(what), "its slide on its stop while dry %d; the pull that chambers %d; its own clips, no other gun's %d", back, pull, clips);
    Check(back && pull && clips, "t4", what);
}

// ---------------------------------------------------------------- by hand

handmag::Frame Base(const handmag::Gun& gun, int side) {
    handmag::Frame f;
    f.dt = kDt;
    f.gun = &gun;
    f.gunTracked = true;
    std::memcpy(f.gunPose, kGunPose, sizeof(f.gunPose));
    const float* palm = side == 1 ? kRightPalm : kLeftPalm;
    f.frontGrip[0] = palm[0], f.frontGrip[1] = palm[1], f.frontGrip[2] = palm[2];
    f.side = side;
    f.left = true;
    f.spare = true;
    return f;
}
handmag::Frame Fresh(const handmag::Gun& gun, int side) {
    handmag::Clear();
    handmag::Frame f = Base(gun, side);
    f.gun = nullptr;
    handmag::Update(f);
    f = Base(gun, side);
    handmag::Update(f);
    return f;
}
void ToGun(const float* inView, float* onGun) {
    const float d[3] = {inView[0] - kGunPose[3], inView[1] - kGunPose[7], inView[2] - kGunPose[11]};
    for (int a = 0; a < 3; ++a)
        onGun[a] = kGunPose[a] * d[0] + kGunPose[4 + a] * d[1] + kGunPose[8 + a] * d[2];
}
// That side's glove holding the magazine this far down its line, off it by dx dy dz.
void GloveDown(const handmag::Gun& gun, int side, float down, float dx, float dy, float dz, float* glove) {
    const float at[12] = {1, 0, 0, dx, 0, 1, 0, dy - down * kLineY, 0, 0, 1, dz - down * kLineZ};
    float inView[12];
    Compose(kGunPose, at, inView);
    handmag::GloveFor(gun, inView, glove, side);
}
void GloveAt(int side, const float* place, float* glove) {
    const float sx = side == 1 ? -1.0f : 1.0f;
    float inGun[12] = {0.0f, 0.0f, sx, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f}, at[3];
    for (int i = 0; i < 3; ++i)
        at[i] = inGun[i * 4] * kHandInGlove[side][0] + inGun[i * 4 + 1] * kHandInGlove[side][1] + inGun[i * 4 + 2] * kHandInGlove[side][2];
    for (int i = 0; i < 3; ++i)
        inGun[i * 4 + 3] = place[i] - at[i];
    Compose(kGunPose, inGun, glove);
}

void B1(int side) {
    handmag::Frame f = Fresh(kMag, side);
    const float under[3] = {kPlate[0], kPlate[1] - 0.035f, kPlate[2]};  // (below where a palm-up hand is the grip's: handmag.cpp's kGrabLow)
    GloveAt(side, under, f.glove);
    handmag::Update(f);
    const bool claims = handmag::Claims(kMag, f.gunPose, f.glove, nullptr, side);
    f.squeeze = 1.0f;
    const handmag::Result r = handmag::Update(f);
    // (The same without the block's word, or this proves nothing.)
    handmag::Gun plain = kMag;
    plain.buttonOnly = false;
    handmag::Frame p = Fresh(plain, side);
    GloveAt(side, under, p.glove);
    handmag::Update(p);
    p.squeeze = 1.0f;
    const bool plainTakes = handmag::Update(p).grabbed;
    char what[250];
    std::snprintf(what, sizeof(what), "the %s hand's squeeze right on the seated magazine: taken %d, the squeeze used %d, claimed %d (without buttonOnly it would be taken: %d)", kSide[side], r.grabbed,
                  r.spentSqueeze, claims, plainTakes);
    Check(!r.grabbed && !r.spentSqueeze && !r.holding && !claims && plainTakes, "b1", what);
}

void B2(int side) {
    handmag::Frame f = Fresh(kMag, side);
    f.wellEmpty = true;
    GloveDown(kMag, side, 0.30f, 0.0f, 0.0f, 0.0f, f.glove);
    handmag::Update(f);
    f.squeeze = 1.0f;
    f.shoulder = true;
    const bool took = handmag::Update(f).took;
    f.shoulder = false;
    for (int i = 0; i < 12; ++i)
        handmag::Update(f);
    bool caught = false, seated = false, fingers = true, rises = true;
    float home = 0.0f, magJump = 0.0f, gloveJump = 0.0f, turn = 0.0f, last[12] = {}, lastGlove[12] = {}, off = 0.0f, endGlove[12] = {}, atMouth = -1.0f;
    bool have = false;
    for (int i = 0; i < 240 && !seated; ++i) {
        const float down = std::max(0.30f - 0.004f * i, 0.105f);
        GloveDown(kMag, side, down, 0.004f, 0.0f, -0.003f, f.glove);  // (a few mm off its line)
        const handmag::Result r = handmag::Update(f);
        caught = caught || r.caught;
        seated = seated || r.seated;  // (the frame it's home: the gun's own from there, no magazine in the hand)
        if (!r.mag)
            continue;
        rises = rises && r.home >= home - 1e-5f;
        home = std::max(home, r.home);
        float on[3], top[3];
        Apply(r.magPose, kTop, top);
        ToGun(top, on);
        const float along = -((on[1] - kTop[1]) * kLineY + (on[2] - kTop[2]) * kLineZ);
        if (caught && along < kMouth - 0.002f) {
            if (atMouth < 0.0f)
                atMouth = r.home;
            off = std::max(off, std::hypot(on[0] - kTop[0], (on[1] - kTop[1]) + along * kLineY, (on[2] - kTop[2]) + along * kLineZ));
        }
        const float* const drawn = r.gloveBlend > 0.0f ? r.glove : f.glove;
        if (have && caught) {
            // (The hand by its own middle: the glove's origin is 1.2 m from it. Not drawn on the magazine, it's the hand's own.)
            float now[3], was[3];
            Apply(drawn, kHandInGlove[side], now), Apply(lastGlove, kHandInGlove[side], was);
            magJump = std::max(magJump, PlaceApart(r.magPose, last)), gloveJump = std::max(gloveJump, Distance(now, was)), turn = std::max(turn, TurnBetween(drawn, lastGlove));
        }
        std::memcpy(last, r.magPose, sizeof(last)), std::memcpy(lastGlove, drawn, sizeof(lastGlove));
        std::memcpy(endGlove, drawn, sizeof(endGlove));
        have = true;
        if (maghome::Goes(kMag, r)) {  // (the fingers: at its ends the tables' own, between them turns)
            const float(*t)[12] = maghome::Fingers(kMag, r, BlendAbout);
            for (int b = 0; b < handpose::kBones; ++b)
                fingers = fingers && RigidTable(t[b]);
            if (r.home >= 1.0f)
                for (int b = 0; b < handpose::kBones; ++b)
                    fingers = fingers && PlaceApart(t[b], g_push.bones[b]) < 0.002f && TurnBetween(t[b], g_push.bones[b]) < 0.5f;
        }
    }
    // The last glove: the push's own hold on the magazine where it was drawn last.
    handmag::Gun push = kMag;
    push.hold = g_push.hold, push.homeHold = nullptr;
    float want[12];
    handmag::GloveFor(push, last, want, side);
    const float end = TurnBetween(endGlove, want), endAt = Distance(std::vector<float>{endGlove[3], endGlove[7], endGlove[11]}.data(), std::vector<float>{want[3], want[7], want[11]}.data());
    char what[600];
    std::snprintf(what, sizeof(what), "a fresh one (%s hand) from the belly: taken %d, caught %d, home %d; the hand over to the push's %.2f (%.2f as its top went into the grip), never back %d; its top at most %.1f mm "
                                      "off its line in the grip; a frame's most: the magazine %.0f mm, the hand %.0f mm and %.0f degrees; the last glove the push's own to %.2f degrees and %.1f mm; its fingers whole, "
                                      "the push's at the end %d",
                  kSide[side], took, caught, seated, home, atMouth, rises, off * 1000.0f, magJump * 1000.0f, gloveJump * 1000.0f, turn, end, endAt * 1000.0f, fingers);
    Check(took && caught && seated && home >= 0.999f && atMouth > 0.9f && rises && off < 0.003f && magJump < 0.035f && gloveJump < 0.045f && turn < 45.0f && end < 1.0f && endAt < 0.004f && fingers, "b2", what);
}

struct Slide {
    bool taken = false, silent = true, let = false, charged = false;
    float first = 0.0f, most = 0.0f;
};
Slide Draw(const handmag::Gun& gun, int side, bool dry, int frames) {
    handmag::Frame f = Fresh(gun, side);
    f.dry = dry;
    const float back = dry ? gun.slideLock : 0.0f;
    const float at[3] = {gun.lever[0], gun.lever[1] + 0.03f, gun.lever[2] - back};
    GloveAt(side, at, f.glove);
    handmag::Update(f);
    f.trigger = 1.0f;
    Slide s;
    handmag::Result r = handmag::Update(f);
    s.taken = r.leverTaken;
    for (int i = 0; i < frames + 3; ++i) {
        const float to[3] = {at[0], at[1], at[2] - 0.004f * std::min(i, frames)};
        GloveAt(side, to, f.glove);
        r = handmag::Update(f);
        if (i == 0)
            s.first = r.leverBack;
        s.most = std::max(s.most, r.leverBack);
        s.silent = s.silent && !r.leverMoving;
    }
    f.trigger = 0.0f;
    r = handmag::Update(f);
    s.let = r.leverLet, s.charged = r.charged;
    return s;
}
void B3(int side) {
    const Slide all = Draw(kMag, side, false, 14), half = Draw(kMag, side, false, 4), dry = Draw(kMag, side, true, 0), dryAll = Draw(kMag, side, true, 6);
    char what[500];
    std::snprintf(what, sizeof(what), "the %s hand's trigger over the slide: taken %d, drawn %.1f mm (%.1f), chambered %d; drawn %.0f mm: chambered %d; run dry: taken %d where it stands (%.1f mm), silent %d, let go "
                                      "there: chambered %d; drawn on %.1f mm: %d",
                  kSide[side], all.taken, all.most * 1000.0f, kSlideTravel * 1000.0f, all.charged, half.most * 1000.0f, half.charged, dry.taken, dry.first * 1000.0f, dry.silent, dry.charged,
                  dryAll.most * 1000.0f, dryAll.charged);
    Check(all.taken && Near(all.most, kSlideTravel, 0.001f) && !all.silent && all.let && all.charged && half.taken && half.let && !half.charged && dry.taken && Near(dry.first, kSlideLock, 0.002f) && dry.silent &&
              dry.let && dry.charged && Near(dryAll.most, kSlideTravel, 0.001f) && dryAll.charged,
          "b3", what);
}

void B4() {
    // The MP7 (a button too, no homeHold, no slideLock): a dry frame and the new words change nothing of it.
    const handmag::Gun& g = mp7rows::kMag;
    const Slide plain = Draw(g, 0, false, 4), dry = Draw(g, 0, true, 4);
    const bool none = !g.buttonOnly && !g.homeHold && !g.homeFingers && g.slideLock == 0.0f;
    handmag::Result r;
    r.home = 1.0f;
    char what[200];
    std::snprintf(what, sizeof(what), "the MP7: none of the new words %d; its handle dry or not alike %d (%.1f and %.1f mm); its fingers never on their way over %d", none,
                  plain.taken == dry.taken && plain.most == dry.most && plain.charged == dry.charged, plain.most * 1000.0f, dry.most * 1000.0f, !maghome::Goes(g, r));
    Check(none && plain.taken && plain.taken == dry.taken && plain.first == dry.first && plain.most == dry.most && plain.charged == dry.charged && !maghome::Goes(g, r), "b4", what);
}

// ---------------------------------------------------------------- its count with nothing left; the hand-over

void C1() {
    // last, raw, spare, hidden, magazine out, asked
    const bool empty = SeeBare(3, 2, 0, 1, false, false) == Bare::kEmpty && SeeBare(2, 2, 0, 1, false, false) == Bare::kEmpty && SeeBare(9, 0, 0, 1, true, false) == Bare::kEmpty;
    const bool given = SeeBare(0, 15, 0, 0, false, false) == Bare::kGiven && SeeBare(0, 15, 0, 0, true, false) == Bare::kGiven;
    const bool none = SeeBare(4, 3, 0, 1, false, false) == Bare::kNone && SeeBare(3, 2, 45, 1, false, false) == Bare::kNone && SeeBare(0, 15, 30, 0, false, false) == Bare::kNone &&
                      SeeBare(2, 2, 0, 1, true, false) == Bare::kNone && SeeBare(0, 0, 0, 0, false, false) == Bare::kNone && SeeBare(-1, 15, 0, 0, false, false) == Bare::kNone &&
                      SeeBare(0, 15, 0, 0, false, true) == Bare::kNone && SeeBare(16, 16, 0, 0, false, false) == Bare::kNone;
    char what[200];
    std::snprintf(what, sizeof(what), "nothing left: shown empty %d; rounds given to it kept %d; rounds left, spare ones, its magazine out, a new gun, X held: nothing %d", empty, given, none);
    Check(empty && given && none, "c1", what);
}

// The ride for `frames` at the trigger every 10th: its rounds as ammo.cpp's Update keeps them, its chamber as hands.cpp's SeeDry has it, the script's look last.
struct Ride {
    int gifts = 0, shots = 0, lost = 0;
    bool dry = false;
};
Ride RideFor(int frames, bool bare, int spare) {
    Ride r;
    int raw = 0, last = -1, hidden = 0, was = -1;
    for (int i = 0; i < frames; ++i) {
        pickrules::CountIn in;
        in.last = last, in.raw = raw, in.spare = spare, in.hidden = hidden, in.byHand = true;
        const Bare b = bare ? SeeBare(last, raw, spare, hidden, false, false) : Bare::kNone;
        if (b != Bare::kNone)
            raw = b == Bare::kGiven ? raw + kHiddenAndKept : 0, hidden = b == Bare::kGiven, in.last = in.raw = raw, in.hidden = hidden;
        const pickrules::CountOut o = pickrules::SeeCount(in);
        if (o.what == pickrules::CountSeen::kUndone || o.what == pickrules::CountSeen::kPutBack)
            raw = o.loaded, spare = o.spare;
        if (!hidden && (raw >= 1 || spare > 0))
            hidden = 1, ++raw;
        last = raw;
        pickrules::DryIn d;
        d.was = was, d.firingWas = d.firing = 1, d.now = std::max(0, raw - hidden);
        const pickrules::DryOut out = pickrules::SeeDry(d);
        r.dry = was < 0 ? d.now <= 1 : out.what == pickrules::DrySeen::kRunDry ? true : out.what == pickrules::DrySeen::kReloaded ? false : r.dry;
        was = out.was;
        if (i % 10 == 9 && !r.dry && raw > 0)
            --raw, ++r.shots;
        if (i % 30 == 29 && raw == 0)
            raw = 15, ++r.gifts;
    }
    return r;
}
void C2() {
    const Ride with = RideFor(3000, true, 0), without = RideFor(3000, false, 0), spares = RideFor(3000, true, 30), same = RideFor(3000, false, 30);
    char what[300];
    std::snprintf(what, sizeof(what), "the car ride, 42 s of it: %d gifts of 15, %d shots; without the rule %d gift(s), %d shots, dry for good %d; with spare rounds the same with it and without %d", with.gifts,
                  with.shots, without.gifts, without.shots, without.dry, spares.gifts == same.gifts && spares.shots == same.shots && spares.dry == same.dry);
    Check(with.gifts >= 10 && with.shots >= (with.gifts - 1) * 15 && with.shots <= with.gifts * 15 && without.shots < 30 && without.dry && spares.gifts == same.gifts && spares.shots == same.shots &&
              spares.dry == same.dry,
          "c2", what);
}

void C3(int from) {
    const int to = 1 - from;
    const auto run = [&](bool apart, float& start, int& glides, int& early, bool& ends) {
        grasp::State s;
        grasp::Frame f;
        f.dt = kDt, f.enabled = f.haveGun = f.handgrips = true, f.handgripsApart = apart;
        std::memcpy(f.gunRoom, kGunPose, sizeof(f.gunRoom));
        for (int k = 0; k < 3; ++k)
            f.gripPoint[1][k] = kRightPalm[k], f.gripPoint[0][k] = kRightPalm[k] * (k == 0 ? -1.0f : 1.0f), f.boxMin[k] = -0.1f, f.boxMax[k] = 0.25f;
        for (grasp::HandIn& h : f.hand)
            h.tracked = h.own = h.read = true, h.squeeze = 0.9f, std::memcpy(h.pose, kGunPose, sizeof(h.pose));
        s.trigger = from;
        f.hand[to].onSupport = true;
        for (int i = 0; i < 30; ++i)
            grasp::Update(f, s);
        f.hand[from].squeeze = 0.0f;
        grasp::Result r;
        int over = -1;
        for (int i = 0; i < 10 && over < 0; ++i)
            r = grasp::Update(f, s), over = r.handedOver;
        start = r.glide, glides = early = 0;
        f.hand[to].onSupport = false;
        for (; r.holder == grasp::Holder::kGlide && glides < 100; ++glides)
            early += r.fireHand >= 0, r = grasp::Update(f, s);
        ends = over == to && r.holder == grasp::Holder::kHeld && r.trigger == to && r.fireHand == to && r.armed[to];
    };
    float start[2];
    int glides[2], early[2];
    bool ends[2];
    run(true, start[0], glides[0], early[0], ends[0]), run(false, start[1], glides[1], early[1], ends[1]);
    char what[300];
    std::snprintf(what, sizeof(what), "the %s hand lets go, the %s round the grip: on its way from where it was (%.2f of it in the first frame), %d frames, fired in %d of them, then held and fired by that hand %d; the "
                                      "Javelin's: %d frames, %d",
                  kSide[from], kSide[to], start[0], glides[0], early[0], ends[0], glides[1], ends[1]);
    Check(start[0] == 0.0f && glides[0] >= 7 && glides[0] <= 10 && early[0] == 0 && ends[0] && glides[1] == 0 && ends[1], "c3", what);
}

// ---------------------------------------------------------------- the bare hands on it, by the meshes

// The game's own hands on it: its idle clip on the gloves' bones, on the gun's frame (survey\M9_partial_gloves.bin's first frame: the gun's draw and the gloves').
bool GamesHold(const std::string& build, float gloves[45][12]) {
    std::vector<Frame> frames;
    if (!Load(build + "\\survey\\M9_partial_gloves.bin", frames))
        return false;
    for (const Frame& f : frames) {
        const Record *gun = Find(f, kBody, kBodyStart, 5), *hands = Find(f, 13755, 15051, 45);
        if (!gun || !hands)
            continue;
        for (int b = 0; b < 45; ++b)
            Relative(Entry(*gun, kFrameBone), Entry(*hands, b), gloves[b]);
        return true;
    }
    return false;
}
const char* const kFingerName[5] = {"thumb", "index", "middle", "ring", "little"};
std::string Deep(const barehands::Depth& d) {
    char text[240];
    std::snprintf(text, sizeof(text), "thumb %.1f index %.1f middle %.1f ring %.1f little %.1f, palm %.1f mm", d.finger[0] * 1000.0f, d.finger[1] * 1000.0f, d.finger[2] * 1000.0f, d.finger[3] * 1000.0f,
                  d.finger[4] * 1000.0f, d.palm * 1000.0f);
    return text;
}
bool Clear(const barehands::Depth& d, float most) {
    bool ok = d.palm >= -most;
    for (float f : d.finger)
        ok = ok && f >= -most;
    return ok;
}
// A hand with the magazine moved down its line, on the gun: the hold's glove times each finger's own.
void HandWith(const float* hold, const float (*fingers)[12], float down, float table[handpose::kBones][12]) {
    const float at[12] = {1, 0, 0, 0, 0, 1, 0, -down * kLineY, 0, 0, 1, -down * kLineZ};
    float inverse[12], glove[12];
    Invert(hold, inverse);
    Compose(at, inverse, glove);
    for (int b = 0; b < handpose::kBones; ++b)
        Compose(glove, fingers[b], table[b]);
}

struct Meshes {
    barehands::Hand hands[2];
    float gloves[45][12];
    std::wstring solid;
    std::string why;
};
bool LoadMeshes(const std::string& build, Meshes& m) {
    if (!barehands::Load(build, m.hands))
        return m.why = "the bare hands' mesh isn't in " + build + " (mesh_18108_16053_*: the main checkout's build, weapon.txt \"dump 18108 16053\")", false;
    if (!GamesHold(build, m.gloves))
        return m.why = "the game's hold isn't in " + build + "\\survey (M9_partial_gloves.bin: build\\handover\\army_1221\\antclips)", false;
    const std::string path = build + "\\guns\\m9_solid.bin";
    m.solid.assign(path.begin(), path.end());
    if (!gunshape::Load(m.solid.c_str()))
        return m.why = "the M9 with its magazine in isn't there: build\\gunshape.exe " + build + " " + path + " 0.0015 11970 3 1", false;
    return true;
}

void Hands(const std::string& build) {
    Meshes m;
    if (!LoadMeshes(build, m)) {
        Skip("h1", m.why);
        Skip("h2", m.why);
        return;
    }
    barehands::Depth was[2], now[2];
    float left[handpose::kBones][12];
    was[1] = barehands::Measure(m.hands[1], 1, &m.gloves[handpose::kRightFirst]);
    was[0] = barehands::Measure(m.hands[0], 0, m.gloves);
    OpenGrip(m.gloves);
    now[1] = barehands::Measure(m.hands[1], 1, &m.gloves[handpose::kRightFirst]);
    handpose::RightToLeft(&m.gloves[handpose::kRightFirst], left);
    now[0] = barehands::Measure(m.hands[0], 0, left);
    const barehands::Depth round = barehands::Measure(m.hands[0], 0, m.gloves);
    std::string what = "its grip: the game's right hand (" + Deep(was[1]) + "), opened (" + Deep(now[1]) + "); its mirror, the left (" + Deep(now[0]) + ")";
    Check(Clear(now[1], kDeepest) && Clear(now[0], kDeepest), "h1a", what.c_str());
    what = "the left hand round the right: the game's (" + Deep(was[0]) + "), as drawn (" + Deep(round) + ")";
    Check(Clear(round, kDeepest), "h1b", what.c_str());
    barehands::Solid other;
    other.Make(m.hands[1], 1, &m.gloves[handpose::kRightFirst]);
    float skin[5], most = 0.0f;
    for (int f = 0; f < 5; ++f)
        skin[f] = barehands::DepthIn(other, m.hands[0], 0, m.gloves, f), most = std::min(most, skin[f]);
    char into[160];
    std::snprintf(into, sizeof(into), "the left's fingers in the right hand's: thumb %.2f index %.2f middle %.2f ring %.2f little %.2f mm", skin[0] * 1000.0f, skin[1] * 1000.0f, skin[2] * 1000.0f, skin[3] * 1000.0f,
                  skin[4] * 1000.0f);
    Check(most >= -kDeepest, "h1d", into);
    // (skin.cpp's own points of the palms: the right's root, the left's palm.)
    const float points[2][3] = {{0.537f, 1.098f, 0.207f}, {-0.505f, 1.129f, 0.150f}};
    float palms[2][3];
    Apply(m.gloves[1], points[0], palms[0]), Apply(m.gloves[37], points[1], palms[1]);
    char said[200];
    std::snprintf(said, sizeof(said), "the row's palms where the hands then rest: the right's %.1f mm off (%.4f %.4f %.4f), the left's %.1f mm (%.4f %.4f %.4f)", Distance(palms[1], kRightPalm) * 1000.0f,
                  palms[1][0], palms[1][1], palms[1][2], Distance(palms[0], kLeftPalm) * 1000.0f, palms[0][0], palms[0][1], palms[0][2]);
    Check(Distance(palms[1], kRightPalm) < 0.004f && Distance(palms[0], kLeftPalm) < 0.004f, "h1c", said);
    // The magazine's hands: the carry at the mouth and further out, the push from the mouth to home.
    float table[handpose::kBones][12];
    std::string carry, push;
    bool ok = true;
    char at[40];
    for (const float down : {kMouth, kMouth + 0.05f}) {
        HandWith(pistolposes::kOnPalmG2, pistolposes::kCarryG2, down, table);
        const barehands::Depth d = barehands::Measure(m.hands[0], 0, table);
        std::snprintf(at, sizeof(at), " [%.0f mm down: ", down * 1000.0f);
        carry += at + Deep(d) + "]";
        ok = ok && Clear(d, kDeepest);
    }
    for (const float down : {kMouth, 0.07f, 0.03f, 0.0f}) {
        HandWith(g_push.hold, g_push.bones, down, table);
        const barehands::Depth d = barehands::Measure(m.hands[0], 0, table);
        std::snprintf(at, sizeof(at), " [%.0f mm down: ", down * 1000.0f);
        push += at + Deep(d) + "]";
        ok = ok && Clear(d, kDeepest);
    }
    what = "a fresh magazine's hands against the gun: the carry" + carry + "; the push" + push;
    Check(ok, "h2a", what.c_str());
    // The hand over the slide, on it closed (the shape's slide home).
    float palm[12];
    for (int b = 0; b < handpose::kBones; ++b) {
        std::memcpy(palm, pistolposes::kSlidePalm, sizeof(palm));
        Compose(palm, pistolposes::kSlide[b], table[b]);
    }
    const barehands::Depth slide = barehands::Measure(m.hands[0], 0, table);
    what = "the hand over the slide, home: " + Deep(slide);
    Check(Clear(slide, kDeepest), "h2b", what.c_str());
}

// --fit: the shift and the opening that lay the game's right hand on the grip (trainpistol.h's kGripShift and kOpen).
int Fit(const std::string& build) {
    Meshes m;
    if (!LoadMeshes(build, m)) {
        std::printf("%s\n", m.why.c_str());
        return 1;
    }
    const float(*right)[12] = &m.gloves[handpose::kRightFirst];
    const auto print = [](const char* who, const barehands::Depth& d) {
        std::printf("%s\n", who);
        for (int f = 0; f < 5; ++f)
            std::printf("  %-6s %6.1f | root %6.1f, %6.1f %6.1f %6.1f at (%.3f %.3f %.3f)\n", kFingerName[f], d.finger[f] * 1000, d.part[f][0] * 1000, d.part[f][1] * 1000, d.part[f][2] * 1000,
                        d.part[f][3] * 1000, d.at[f][0], d.at[f][1], d.at[f][2]);
        std::printf("  palm   %6.1f at (%.3f %.3f %.3f)\n", d.palm * 1000, d.at[5][0], d.at[5][1], d.at[5][2]);
    };
    print("the game's right", barehands::Measure(m.hands[1], 1, right));
    print("the game's left", barehands::Measure(m.hands[0], 0, m.gloves));
    float table[handpose::kBones][12];
    HandWith(pistolposes::kOnPalmG2, pistolposes::kCarryG2, kMouth, table);
    print("the carry at the mouth", barehands::Measure(m.hands[0], 0, table));
    HandWith(pistolposes::kOnPalmSeated, pistolposes::kSeated, 0.0f, table);
    print("the push, home", barehands::Measure(m.hands[0], 0, table));
    HandWith(pistolposes::kOnPalmSeated, pistolposes::kSeated, 0.05f, table);
    print("the push, 5 cm down", barehands::Measure(m.hands[0], 0, table));
    for (int b = 0; b < handpose::kBones; ++b)
        Compose(pistolposes::kSlidePalm, pistolposes::kSlide[b], table[b]);
    print("the slide's hand", barehands::Measure(m.hands[0], 0, table));
    // Each hand's shift off the game's place, then each finger's opening: the right's, with its mirror's on the left hand looked at beside it; the left's round
    // it, by the gun and by the right hand as it then stands.
    float whole[45][12];
    std::memcpy(whole, m.gloves, sizeof(whole));
    barehands::Solid other;
    const auto in = [](float v) { return std::max(0.0f, -0.0008f - v) * 1000.0f; };
    for (int side = 1; side >= 0; --side) {
        const int first = side == 1 ? handpose::kRightFirst : 0, bones = side == 1 ? handpose::kRightBones : handpose::kBones;
        if (side == 0)
            other.Make(m.hands[1], 1, &whole[handpose::kRightFirst]);
        const auto measure = [&](const float (*t)[12], int only) {
            barehands::Depth d = barehands::Measure(m.hands[side], side, &t[first], only);
            if (side == 1) {
                float left[handpose::kBones][12];
                handpose::RightToLeft(&t[handpose::kRightFirst], left);
                const barehands::Depth l = barehands::Measure(m.hands[0], 0, left, only);
                for (int f = 0; f < 5; ++f) {
                    d.finger[f] = std::min(d.finger[f], l.finger[f]);
                    for (int k = 0; k < 4; ++k)
                        d.part[f][k] = std::min(d.part[f][k], l.part[f][k]);
                }
                d.palm = std::min(d.palm, l.palm);
            }
            return d;
        };
        // Its place: moved and turned about its palm, the right's thumb opened as it goes: found by small steps from many starts (v: the move in metres, the
        // turn, the thumb's two joints and the index's in degrees). The palm and the roots out of the gun; the right's thumb over its left side, where a pistol's
        // thumb goes, its index in the guard, on the trigger.
        const float points[2][3] = {{0.537f, 1.098f, 0.207f}, {-0.505f, 1.129f, 0.150f}};
        float pivot[3];
        Apply(whole[side == 1 ? 37 : 1], points[side], pivot);
        const auto place = [&](const float (&v)[10], float (*t)[12], float* move) {
            const float a = std::sqrt(v[3] * v[3] + v[4] * v[4] + v[5] * v[5]), r = a * 0.01745329f, c = std::cos(r), n = std::sin(r), o = 1.0f - c;
            const float x = a > 0.0f ? v[3] / a : 1.0f, y = a > 0.0f ? v[4] / a : 0.0f, z = a > 0.0f ? v[5] / a : 0.0f;
            const float turn[9] = {c + x * x * o, x * y * o - z * n, x * z * o + y * n, y * x * o + z * n, c + y * y * o, y * z * o - x * n, z * x * o - y * n, z * y * o + x * n, c + z * z * o};
            for (int k = 0; k < 3; ++k) {
                for (int q = 0; q < 3; ++q)
                    move[k * 4 + q] = turn[k * 3 + q];
                move[k * 4 + 3] = pivot[k] + v[k] - turn[k * 3] * pivot[0] - turn[k * 3 + 1] * pivot[1] - turn[k * 3 + 2] * pivot[2];
            }
            std::memcpy(t, whole, sizeof(float) * 45 * 12);
            for (int b = first; b < first + bones; ++b)
                Compose(move, whole[b], t[b]);
        };
        const auto wrongSide = [&](const barehands::Depth& d) { return side == 1 ? std::max(0.0f, 0.015f - d.tip[0][0]) * 1000.0f : 0.0f; };
        const auto offTrigger = [&](const barehands::Depth& d) {
            const float trigger[3] = {-0.004f, 0.000f, 0.108f};  // (the fingertip's middle, before the trigger's face)
            return side == 1 ? std::max(0.0f, Distance(d.tip[1], trigger) * 1000.0f - 4.0f) : 0.0f;
        };
        const auto score = [&](const float (&v)[10]) {
            float t[45][12], move[12];
            place(v, t, move);
            const float thumb[3] = {v[6], v[7], 0.0f}, index[3] = {v[8], v[9], 0.5f * v[9]};
            if (side == 1)
                handpose::BendRightJoints(t, 0, thumb), handpose::BendRightJoints(t, 1, index);
            const barehands::Depth d = measure(t, -1);
            float s = 3.0f * in(d.palm) * in(d.palm);
            if (side == 1)
                s += 0.15f * offTrigger(d) * offTrigger(d) + 0.5f * in(d.finger[1]) * in(d.finger[1]);
            if (side == 1)
                for (int k = 1; k < 4; ++k)
                    s += 1.5f * in(d.part[0][k]) * in(d.part[0][k]) + 0.3f * std::max(0.0f, d.part[0][k] * 1000.0f - 1.0f);
            else
                s += 2.0f * in(d.part[0][1]) * in(d.part[0][1]);
            for (int f = 1; f < 5; ++f)
                s += 0.15f * in(d.part[f][1]) * in(d.part[f][1]);
            if (side == 0) {
                const float o = std::max(0.0f, -0.003f - barehands::DepthIn(other, m.hands[0], 0, t, -1)) * 1000.0f;
                s += 0.2f * o * o;
            }
            const float gap = std::max(0.0f, d.palm) * 1000.0f;  // (never stood off it either)
            return s + 0.3f * wrongSide(d) * wrongSide(d) + 0.1f * gap * gap + 0.04f * 1e6f * (v[0] * v[0] + v[1] * v[1] + v[2] * v[2]) +
                   0.03f * (v[3] * v[3] + v[4] * v[4] + v[5] * v[5]) + 0.002f * (v[6] * v[6] + v[7] * v[7] + v[8] * v[8] + v[9] * v[9]);
        };
        unsigned seed = 12345;
        const auto dice = [&seed] {
            seed = seed * 1664525u + 1013904223u;
            return static_cast<float>(seed >> 8) / 8388608.0f - 1.0f;
        };
        float best = 1e9f, v[10] = {};
        for (int start = 0; start < 20; ++start) {
            float at[10] = {}, now = 0.0f;
            if (start)
                for (int k = 0; k < (side == 1 ? 10 : 6); ++k)
                    at[k] = dice() * (k < 3 ? 0.018f : k < 6 ? 14.0f : 30.0f);
            now = score(at);
            float step = 1.0f;
            for (int go = 0; go < 520; ++go, step *= 0.9925f) {
                float to[10];
                for (int k = 0; k < 10; ++k)
                    to[k] = at[k] + (side == 0 && k > 5 ? 0.0f : dice() * step * (k < 3 ? 0.006f : k < 6 ? 6.0f : 14.0f) * (go % 3 == 0 || (go + k) % 3 == 1 ? 1.0f : 0.0f));
                if (const float s = score(to); s < now)
                    now = s, std::memcpy(at, to, sizeof(at));
            }
            if (now < best)
                best = now, std::memcpy(v, at, sizeof(v));
        }
        float placed[45][12], move[12], palm[12], inverse[12], half[12], local[12];
        place(v, placed, move);
        std::memcpy(palm, whole[side == 1 ? 32 : 1], sizeof(palm));
        Invert(palm, inverse);
        Compose(move, palm, half), Compose(inverse, half, local);
        std::memcpy(whole, placed, sizeof(whole));
        std::printf("%s: moved on the gun (%.4f %.4f %.4f), turned (%.1f %.1f %.1f) degrees, thumb %.1f %.1f, score %.2f; on its own palm's bone\n  {", kSide[side], v[0], v[1], v[2], v[3], v[4], v[5], v[6],
                    v[7], best);
        for (int k = 0; k < 12; ++k)
            std::printf("%.5ff%s", local[k], k < 11 ? ", " : "}\n");
        float on[3];
        Apply(whole[side == 1 ? 37 : 1], points[side], on);
        std::printf("  its palm on the gun {%.4ff, %.4ff, %.4ff}\n", on[0], on[1], on[2]);
        print(" shifted", measure(whole, -1));
        for (int f = 0; f < 5; ++f) {
            float open[3] = {}, least = 1e9f;
            const auto tryIt = [&](float a, float b, float c) {
                float u[45][12];
                std::memcpy(u, whole, sizeof(u));
                const float deg[3] = {a, b, c};
                if (side == 1)
                    handpose::BendRightJoints(u, f, deg);
                else
                    handpose::BendFingerJoints(u, f, deg);
                const barehands::Depth d = measure(u, f);
                float s = 40.0f * in(d.finger[f]) * in(d.finger[f]) + 0.0012f * (a * a + b * b + c * c) + 0.01f * (b - c) * (b - c) * (b * c < 0.0f ? 1.0f : 0.0f);
                for (int k = 1; k < 4; ++k)
                    s += std::min(12.0f, std::fabs(d.part[f][k] * 1000.0f + 0.3f)) * (k == 3 ? 1.0f : 0.5f);
                if (f == 0)
                    s += wrongSide(d) * wrongSide(d);
                if (f == 1)
                    s += 0.5f * offTrigger(d) * offTrigger(d);
                if (side == 0 && s < least) {
                    const float to = barehands::DepthIn(other, m.hands[0], 0, u, f), o = std::max(0.0f, -0.0015f - to) * 1000.0f;
                    s += 1.5f * o * o + 1.5f * std::max(0.0f, std::min(to, d.finger[f]) * 1000.0f - 0.5f);  // (and lying on one of the two)
                }
                if (s < least)
                    least = s, open[0] = a, open[1] = b, open[2] = c;
            };
            tryIt(0, 0, 0);
            for (float a = -60; a <= 20; a += 10)
                for (float b = -60; b <= 20; b += 10)
                    for (float c = -40; c <= 30; c += 10)
                        tryIt(a, b, c);
            for (float step : {4.0f, 1.5f, 0.5f})
                for (int go = 0; go < 4; ++go) {
                    const float o[3] = {open[0], open[1], open[2]};
                    for (int x = -1; x <= 1; ++x)
                        for (int y = -1; y <= 1; ++y)
                            for (int z = -1; z <= 1; ++z)
                                tryIt(o[0] + x * step, o[1] + y * step, o[2] + z * step);
                }
            std::printf("  %-6s opened {%.1ff, %.1ff, %.1ff}, score %.2f\n", kFingerName[f], open[0], open[1], open[2], least);
            if (side == 1)
                handpose::BendRightJoints(whole, f, open);
            else
                handpose::BendFingerJoints(whole, f, open);
        }
        print(side == 1 ? " opened (the worse of it and its mirror on the left)" : " opened", measure(whole, -1));
        if (side == 0)
            for (int f = -1; f < 5; ++f)
                std::printf("  in the right hand, %s: %.1f mm\n", f < 0 ? "all" : kFingerName[f], barehands::DepthIn(other, m.hands[0], 0, whole, f) * 1000.0f);
    }
    // The flat push: moved off the grip on the gun, its thumb opened, as little as clears it with the magazine home.
    float least = 1e9f, open = 0.0f, off[3] = {};
    const auto push = [&](float a, float x, float y, float z, bool say) {
        float fingers[handpose::kBones][12], placed[handpose::kBones][12];
        std::memcpy(fingers, pistolposes::kSeated, sizeof(fingers));
        const float deg[3] = {a, 0.0f, 0.0f};
        handpose::BendFingerJoints(fingers, 0, deg);
        HandWith(pistolposes::kOnPalmSeated, fingers, 0.0f, placed);
        for (auto& b : placed)
            b[3] += x, b[7] += y, b[11] += z;
        const barehands::Depth d = barehands::Measure(m.hands[0], 0, placed);
        if (say)
            print(" the push, moved", d);
        const float s = 40.0f * in(d.finger[0]) * in(d.finger[0]) + 40.0f * in(d.palm) * in(d.palm) + 0.01f * a * a + 0.15f * 1e6f * (x * x + y * y + z * z);
        if (s < least)
            least = s, open = a, off[0] = x, off[1] = y, off[2] = z;
    };
    for (float a = -60; a <= 30; a += 10)
        for (float x = -0.016f; x <= 0.0161f; x += 0.004f)
            for (float y = -0.016f; y <= 0.0001f; y += 0.004f)
                for (float z = -0.016f; z <= 0.0161f; z += 0.004f)
                    push(a, x, y, z, false);
    for (float step : {0.002f, 0.001f, 0.0005f}) {
        const float o[4] = {open, off[0], off[1], off[2]};
        for (int a = -2; a <= 2; ++a)
            for (int x = -1; x <= 1; ++x)
                for (int y = -1; y <= 1; ++y)
                    for (int z = -1; z <= 1; ++z)
                        push(o[0] + a * 2.0f, o[1] + x * step, o[2] + y * step, o[3] + z * step, false);
    }
    std::printf("the push: moved on the gun {%.4ff, %.4ff, %.4ff}, its thumb opened %.1f, score %.2f\n", off[0], off[1], off[2], open, least);
    push(open, off[0], off[1], off[2], true);
    return 0;
}

void S1(const std::string& src) {
    const std::string skin = ReadText(src + "\\skin.cpp"), hands = ReadText(src + "\\hands.cpp"), ammo = ReadText(src + "\\ammo.cpp");
    if (skin.empty() || hands.empty() || ammo.empty()) {
        Skip("s1", "the sources aren't in " + src);
        return;
    }
    struct Line {
        const std::string* in;
        const char* what;
    } const lines[] = {
        {&skin, "trainPistol.Take(line)"},
        {&skin, "trainPistol.Apply("},
        {&skin, "trainpistol::Words{}.Apply("},
        {&skin, "case trainpistol::kOptIn:"},
        {&skin, "barestate::TrainPistol(count, start, base, togetherpolicy::Current() == togetherpolicy::Mode::kTogether) && !trainpistol::On()"},
        {&skin, "bare == barestate::kBody && !trainpistol::OwnDepth(count, start)"},
        {&skin, "v == trainpistol::kSpeed && trainpistol::On()"},
        {&skin, "{trainpistol::kBody, trainpistol::kEyeZ, trainpistol::kRearZ}"},
        {&skin, "trainpistol::OpenGrip("},
        {&skin, "? trainpistol::kMouth"},
        {&hands, "    if (skin::HeldPistol())\n        f.handgrips = f.handgripsApart = true;"},
        {&hands, "std::memcpy(g_glideFrom, g_lastGunRoom, sizeof(g_glideFrom));\n            g_glideAimFrom = g_aimNow;"},
        {&hands, "    if (trainpistol::On()) {"},
        {&hands, "trainpistol::g_left.store(finalerun::RidePistol()"},
        {&hands, "    if (!steering)\n        return;\n    if (skin::HeldPistol())\n        return;"},
        {&skin, "bool FrontGripFitted() {\n    if (HeldPistol())\n        return true;"},
        {&hands, "hf.dry = g_heldDry && !g_heldHomeEmpty;"},  // (gone home on nothing, "racklive", it isn't on its stop)
        {&hands, "trainpistol::PullChambers(magGun, g_heldDry && !g_heldHomeEmpty, skin::MagazineOut(), loadedNow)"},
        {&hands, "trainpistol::SlideBack(magGun, g_heldDry && !g_heldHomeEmpty, t.heldLeverBack)"},
        {&hands, "trainpistol::Clip(shape, home ? \"bolt\" : \"lever\")"},
        {&hands, "maghome::Fingers(*magGun, heldMag, BlendAbout)"},
        {&hands, "trainpistol::Clip(shape, kind)"},
        {&ammo, "n.row->body == trainpistol::kBody"},
        {&ammo, "g_pistolByHand = on && !trainpistol::On();"},  // (switched to with the rig counting the pistol: UpdatePistol gives it back)
        {&ammo, "if (trainpistol::On()) {"},
        {&ammo, "BareM9(firing, seen, gun);"},
    };
    std::string missing;
    for (const Line& l : lines)
        if (!Has(*l.in, l.what))
            missing += std::string(missing.empty() ? "" : "; ") + l.what;
    Check(missing.empty(), "s1", missing.empty() ? "every place in the sources that carries it asks its word or its row" : ("missing: " + missing).c_str());
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 1 && std::strcmp(argv[1], "--fit") == 0)
        return Fit(argc > 2 ? argv[2] : "build");
    const std::string build = argc > 1 ? argv[1] : "build";
    std::string src = argc > 2 ? argv[2] : "src";
    T1();
    T2();
    T3();
    T4();
    for (int side = 0; side < 2; ++side) {
        B1(side);
        B2(side);
        B3(side);
    }
    B4();
    C1();
    C2();
    C3(1);
    C3(0);
    Hands(build);
    S1(src);
    return Totals("trainpistoltest");
}
