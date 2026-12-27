// The scripted scenes' three words (src/maskscene.h, src/unposed.h, src/scenemenu.h, header only, as skin.cpp and input.cpp run them by src/scenefixes.h), without
// the game:
//   m1  the way there eased: none, half, whole, always on, no jerk at either end
//   m2  the mask in both eyes' own main views (352-byte uploads made as the game's, MoveView), the game's camera looking 28.8 degrees down and rolled 8.5 as measured
//       on the film: 10 cm straight before that camera it is over 25 degrees off the middle of the eyes' picture as before, and at its middle, the same to both
//       eyes, with the word; the head turned and moved too; the glove that holds it (the arms' view through viewturn.h's LockBodyPerView and ShiftPerView, as
//       skin.cpp's LockBody runs them, with Bring) on it at every weight, as it was at none; the projection's own parts kept; without the mask nothing changed to the last bit;
//       another view (a shadow's, another place's) left alone
//   m3  going on, picture by picture (the palm from 70 cm to 14 in 0.5 s, then the mask gone): begun at 45 cm, eased over 0.2 s with no step over a tenth, out over 0.2 s;
//       coming off (at the face as it's first drawn): whole in the next picture, and never so for one that was there before; no scripted camera: none at once; a palm that
//       isn't his, and a hand at the face with no mask: nothing; the mask's own place before the palms'
//   m6  the wait for the prompt (2026-12-21's log: the palm to and fro between 49 and 56 cm for five seconds): never begun; from 44 cm on and to and fro to 61: begun once
//       and not over; past 62 at once after it began: kept 0.3 s
//   m7  the mask's depth pass (the main view's view-projection alone): brought to the very place the main view's constants are, to a hair, in both eyes at every weight, its
//       eye read from it alone or beside the view; a shadow's left alone
//   m4  a turn eased: none and whole exact, half its angle at half, a rotation all the way, one of 180 degrees too
//   m5  the word's other numbers: the mask so many mm to the left and down in both eyes
//   m11 the same way there by the clock at 30, 72 and 120 pictures a second: whole in 0.2 s, kept 0.3
//   m12 a mask whose bone reads hundreds of metres off (not its place): the palm's word, as with no bone known; the scene's end says what the bones read
//   m10 the one that goes on further out in front (the word's last number, 60 mm without it): straight before both eyes at that distance, the thumb on it; the one that comes off not
//   u1  a bones' upload: posed, not posed, a scaled first bone, numbers that are none
//   u2  the lift's attacker (every row of kKnown): left out from his first draw, his one-bone draws with him, drawn the picture he's posed
//   u3  a parked car (alike, upright, near): never in play at level 1; at level 2 eight pictures and then drawn while it's in sight; a known mesh at rest thirty
//   u4  anyone as a scene comes: left out near and standing at the floor; not 8 m off, lying, or over the player's head, nor with the eye not known
//   m8  whose mask (scenefixes.h's MaskView on whole constants): Vladimir's, 2.5 m off by its bone, the palm at 37 cm: nothing begun, noted or moved, and so while the player's own is
//       brought; the player's coming off: not drawn in its first picture, whole before the face in the next; not drawn with its middle in the face; the rigid one as before
//   m9  a scene's end: the state gone with it, and by itself after a while with no picture asked: the next scene begins with none of it
//   m13 the ride's mask's glass alone, for one picture and for ten, the palm at the face: no mask, nothing begun; with the mask's body in the same pictures as before
//   m14 the lift's fight (filmed 2026-12-22): the attacker's own mask, 1.8 to 0.32 m from the eye for 200 pictures, the player's palm at 25 cm: every draw of it as the game has it and
//       said once whose it is; the corridor before it, a depth pass's bone near in the arms' space alone: nothing; the player's own by the arms' space, from his face: as by the world's
//   u6  whoever is put near the player as a scene comes (Newcomer): the man at the lift with his bones in some pose, his rifle and the arm after him left out till the camera; who was
//       there before kept, moving too; a man shown in a picture before the arms' space went stays in that one; given up after kComing pictures; in play nothing
//   u7  a whole body not posed for two minutes left out all along by two parts of him; one part alone, a body's too, given up
//   u8  at the lift (kSpots) with nobody drawn before: the man put there 1 to 4 pictures before the arms' space goes left out from the first, his rifle too; elsewhere such a one
//       is play's; a thing of the lift's own there only three pictures; what was walked up to never
//   u11 the lift as filmed on 2026-12-22: the attacker comes into being beside the player, 1 to 4 pictures before the arms' space goes, slides past before him and into the lift: none
//       of his draws shown nor his rifle's, whether he waited there not posed or wasn't drawn at all, and none in the scene's coming if he had stood by for a second before it; his
//       body after the scene drawn at once; after a load the same again; somewhere else a man who was there stays; the log says so if any was drawn
//   u13 the metro's attacker (filmed 2026-12-22, 08:25:55, 08:27:55 and 11:10:28: without his balaclava and scarf for one to five pictures): he was there, so all of him stays, whatever
//       of his hand's and his rifle's comes near his head's place; so with his jacket sent as his head is and the places as far apart as a man's can be; a second man put 3.5 m from
//       him left out all the same
//   u12 at the lift a known man's draw is asked about however late after his bones' upload; one the game sends by DrawIndexedInstanced left out from the arms' space's going till the
//       camera; neither anywhere else, nor once the scene has been
//   u9  scenefixes.h's LeftOut, whole: the attacker not posed for 300 pictures 3 m off, then in some pose the picture before the space goes: his place isn't "there before"; the same man anywhere but
//       at the lift is the game's own business: all of him and his rifle drawn, before and as a scene comes
//   u10 which draws are asked about at all: beside you, the first three after their bones' upload, and later than that one left out in this picture or the last two
//   u15 what the rule took away far and wide (the logs of 47 games, 2026-12-17 to 12-23: 445 times for 0.4 s): things with the attacker's numbers, 8 to 150 m off, another level's or his own: never
//   u17 the scene's camera come in the middle of a picture, between two of his parts: he's in it whole or not at all, and whole in the next
//   u16 one answer a picture: the ways a part was gone from one eye alone (the owner's evening of 2026-12-22): a draw of his that says nothing before the one that tells; the scene's camera come, or
//       the arms' space gone, between the two eyes' draws; his pictures over in the middle of one; the second eye's draws in another order, the fourth after the upload
//   u5  eight and more at once, and what a posed soldier's draw costs
//   n1  B held in a scene (pausemenu.h's own Step): refused as before without the word; with it opened, and closed again; not with a key awaited or a fist fight, nor
//       with a key the grips never press (a launcher in the hand) or a frame not read, nor with anything else that stops it; in play nothing changed; the fist fight's leftover triggers (quickTime alone) no longer stop it
//   w1  the wiring as the sources have it (SKIP elsewhere): the words read before any found std::strstr's way, each hook once and in its order; what's on without a line is only
//       printed, and that README's word on the pause menu must change with scenemenu's
// Usage: scenefixtest   (the exit code is the number of failed checks)

#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <string>
#include <vector>

#include "../src/bonelayout.h"
#include "../src/camera.h"
#include "../src/maskscene.h"
#include "../src/qte.h"
#include "../src/qtewatch.h"
#include "../src/scenefixes.h"
#include "../src/scenemenu.h"
#include "../src/unposed.h"
#include "../src/viewturn.h"

#undef small  // (Windows' own word for char, by d3d11.h)

// (scenefixes.h's lines in the log: the last one kept.)
namespace logx {
std::string g_last, g_all;
void Write(const char* fmt, ...) {
    char line[4096];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(line, sizeof(line), fmt, args);
    va_end(args);
    g_last = line, g_all += g_last + "\n";
}
}  // namespace logx

namespace {

int g_failed = 0, g_counted = 0, g_skipped = 0;

void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[2048];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-4s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted;
    g_failed += !pass;
}

std::string ReadText(const char* path) {
    std::string text;
    FILE* f = nullptr;
    if (fopen_s(&f, path, "rb") != 0 || !f)
        return text;
    char buffer[65536];
    for (size_t n; (n = std::fread(buffer, 1, sizeof(buffer), f)) > 0;)
        text.append(buffer, n);
    std::fclose(f);
    std::string out;
    for (char c : text)
        if (c != '\r')
            out += c;
    return out;
}

constexpr float kDeg = 57.29578f;
// The mask's times in pictures at 72 a second.
const int kInPictures = static_cast<int>(std::lround(maskscene::kIn * 72.0f)), kOutPictures = static_cast<int>(std::lround(maskscene::kOut * 72.0f)),
          kHoldPictures = static_cast<int>(std::lround(maskscene::kHold * 72.0f));

// A camera's rows (right, up, back; the world's axes, y up): yaw, then pitch (down negative), then roll about its own ahead.
void Rows(float yaw, float pitch, float roll, float* out) {
    const float cy = std::cos(yaw / kDeg), sy = std::sin(yaw / kDeg), cp = std::cos(pitch / kDeg), sp = std::sin(pitch / kDeg), cr = std::cos(roll / kDeg),
                sr = std::sin(roll / kDeg);
    const float right[3] = {cy, 0, -sy}, up[3] = {sy * sp, cp, cy * sp}, back[3] = {sy * cp, -sp, cy * cp};
    for (int i = 0; i < 3; ++i) {
        out[i] = right[i] * cr + up[i] * sr;
        out[3 + i] = up[i] * cr - right[i] * sr;
        out[6 + i] = back[i];
    }
}

// The game's per-view constants of a camera (viewturn.h's places), at a field of view's y scale.
void Upload(const float* rows, const double* eye, float scale, float* f) {
    std::memset(f, 0, viewturn::kPerViewBytes);
    float* view = f + viewturn::kViewAt;
    for (int r = 0; r < 3; ++r) {
        for (int i = 0; i < 3; ++i)
            view[4 * r + i] = rows[3 * r + i];
        view[4 * r + 3] = static_cast<float>(-(rows[3 * r] * eye[0] + rows[3 * r + 1] * eye[1] + rows[3 * r + 2] * eye[2]));
    }
    view[15] = 1.0f;
    float* p = f + viewturn::kProjectionAt;
    p[0] = scale, p[5] = scale, p[11] = 0.06f, p[14] = -1.0f;
    viewturn::Mul4(p, view, f + viewturn::kViewProjectionAt);
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 3; ++c)
            f[viewturn::kFromEyeAt + 4 * r + c] = p[4 * r] * view[c] + p[4 * r + 1] * view[4 + c] + p[4 * r + 2] * view[8 + c];
        f[viewturn::kFromEyeAt + 4 * r + 3] = p[4 * r + 3];
    }
    for (int i = 0; i < 3; ++i)
        f[viewturn::kEyeAt + i] = static_cast<float>(eye[i]);
}
// Where a point shows in it: degrees right and up of the picture's middle.
void Shown(const float* f, const double* at, float& right, float& up) {
    double p[3];
    const float* view = f + viewturn::kViewAt;
    for (int r = 0; r < 3; ++r)
        p[r] = view[4 * r] * at[0] + view[4 * r + 1] * at[1] + view[4 * r + 2] * at[2] + view[4 * r + 3];
    right = static_cast<float>(std::atan2(p[0], -p[2])) * kDeg, up = static_cast<float>(std::atan2(p[1], -p[2])) * kDeg;
}
// The same through the view-projection (+176), or the one for points less the eye (+240): each eye's half of the picture taken out of the x row.
void Halved(const double* p, float* out) {
    const double w = p[3], half = p[0] / w;
    const double x = half > 0.0 ? 2.0 * half - 1.0 : 2.0 * half + 1.0;
    out[0] = static_cast<float>(std::atan2(x, 0.755)) * kDeg, out[1] = static_cast<float>(std::atan2(p[1] / w, 0.755)) * kDeg;
}
void ShownBy(const float* f, const double* at, float* out) {
    double p[4];
    const float* m = f + viewturn::kViewProjectionAt;
    for (int r = 0; r < 4; ++r)
        p[r] = m[4 * r] * at[0] + m[4 * r + 1] * at[1] + m[4 * r + 2] * at[2] + m[4 * r + 3];
    Halved(p, out);
}
void ShownLess(const float* f, const double* at, float* out) {
    double p[4];
    const float* m = f + viewturn::kFromEyeAt;
    const float* eye = f + viewturn::kEyeAt;
    for (int r = 0; r < 4; ++r)
        p[r] = m[4 * r] * (at[0] - eye[0]) + m[4 * r + 1] * (at[1] - eye[1]) + m[4 * r + 2] * (at[2] - eye[2]) + m[4 * r + 3];
    Halved(p, out);
}
// A build as views.cpp's: the game's scripted camera, and the headset's level picture turned to the head.
camera::BodyTurn Build(const float* game, const float* shown, const float* move) {
    camera::BodyTurn b;
    float before[12] = {}, after[12] = {};
    for (int r = 0; r < 3; ++r)
        for (int i = 0; i < 3; ++i)
            before[4 * r + i] = game[3 * r + i], after[4 * r + i] = shown[3 * r + i];
    viewturn::OwnFrameTurn(before, after, b.turn);
    std::memcpy(b.before, game, sizeof(b.before));
    std::memcpy(b.after, shown, sizeof(b.after));
    std::memcpy(b.firstPersonMade, game, sizeof(b.firstPersonMade));
    std::memcpy(b.firstPerson, shown, sizeof(b.firstPerson));
    b.place[0] = -231.0f, b.place[1] = 5.6f, b.place[2] = 9.0f;  // (at Comrades' street doors, where the player's own comes off: maskscene::kComesOff)
    std::memcpy(b.move, move, sizeof(b.move));
    return b;
}

void RowWanted() {
    bool rises = true;
    float most = 0.0f;
    for (int i = 1; i <= kInPictures; ++i) {
        const float step = maskscene::Eased(static_cast<float>(i) / kInPictures) - maskscene::Eased(static_cast<float>(i - 1) / kInPictures);
        rises = rises && step > 0.0f, most = std::fmax(most, step);
    }
    Report("m1", "the way there eased", rises && most < 0.101f && maskscene::Eased(0.0f) == 0.0f && maskscene::Eased(1.0f) == 1.0f && maskscene::Eased(0.5f) == 0.5f && maskscene::Eased(2.0f) == 1.0f,
           "%d pictures, the biggest step %.3f, the first %.3f", kInPictures, most, maskscene::Eased(1.0f / kInPictures));
    // By the clock: the pictures a second, how long till it's whole, and how long it's kept once past the far edge.
    float whole[3] = {}, held[3] = {};
    bool same = true;
    const float rates[3] = {30.0f, 72.0f, 120.0f};
    for (int r = 0; r < 3; ++r) {
        const float dt = 1.0f / rates[r];
        maskscene::State s, k;
        for (int i = 0; i < 200; ++i) {
            const uint32_t p = 100 + i;
            maskscene::Step(s, p, true, dt), maskscene::Step(k, p, true, dt);
            whole[r] += (s.weight > 0.0f && s.weight < 1.0f) * dt, held[r] += k.brought * dt;
            maskscene::Seen(s, p), maskscene::Palm(s, i < 5 ? 0.5f : 0.4f, p);
            maskscene::Seen(k, p), maskscene::Palm(k, i < 5 ? 0.5f : i < 6 ? 0.4f : 0.7f, p);
        }
        same = same && s.weight == 1.0f && k.weight == 0.0f && whole[r] > 0.15f && whole[r] < 0.24f && held[r] > 0.28f && held[r] < 0.36f;
    }
    maskscene::State slow;  // (a picture half a second long: no more of the way than 50 ms' worth)
    maskscene::Step(slow, 1, true), maskscene::Seen(slow, 1), maskscene::Palm(slow, 0.4f, 1);
    maskscene::Step(slow, 2, true, 0.5f);
    Report("m11", "the way there by the clock", same && slow.along > 0.0f && slow.along < 0.25f, "at 30, 72 and 120 pictures a second under way %.2f, %.2f and %.2f s, kept %.2f, %.2f and %.2f s; one of half a second: %.2f of the way",
           whole[0], whole[1], whole[2], held[0], held[1], held[2], slow.along);
}

struct Case {
    float yaw, pitch, roll;              // the game's camera
    float headYaw, headPitch, headRoll;  // the head in the level picture
    float move[3];
};
const Case kCases[] = {{-73.1f, -28.8f, 8.5f, 0, 0, 0, {0, 0, 0}},
                       {-73.1f, -25.1f, 7.0f, 20, -10, 5, {0.03f, -0.02f, 0.05f}},
                       {-82.8f, -0.3f, -0.4f, 0, 0, 0, {0, 0, 0}},
                       {40.0f, 35.0f, -12.0f, -15, 8, 0, {0.0f, 0.04f, 0.0f}}};
// The mask's middle (10 cm before the game's own camera) and the thumb on it (3 cm off) as both eyes show them, at a weight: the mask by its main view, the thumb by
// the arms' view. mask, thumb: degrees right and up in each eye; wasThumb: where the main view would show the thumb.
struct Pictured {
    float mask[2][2], thumb[2][2], byMain[2][2];
    bool told = true, brought = true, kept = true;
};
Pictured Picture(const Case& c, float weight, const float* off, bool thumbByMask = false) {
    Pictured p;
    const double place[3] = {-231.31, 5.72, 9.24}, eyeArms[3] = {0.31, -3.63, -0.24};
    float game[9], shown[9];
    Rows(c.yaw, c.pitch, c.roll, game);
    Rows(c.yaw + c.headYaw, c.headPitch, c.headRoll, shown);
    camera::BodyTurn made[4], builds[4];
    for (int b = 0; b < 4; ++b) {
        made[b] = Build(game, shown, c.move);
        for (int i = 0; i < 3; ++i)
            made[b].place[i] = static_cast<float>(place[i]);
        builds[b] = made[b];
        maskscene::Bring(builds[b].turn, builds[b].move, builds[b].before, weight, off);
        if (weight == 0.0f)
            p.kept = p.kept && std::memcmp(&made[b], &builds[b], sizeof(made[b])) == 0;
    }
    double mask[3], thumbWorld[3], thumbArms[3];
    for (int i = 0; i < 3; ++i) {
        const double ahead = -0.10 * game[6 + i], thumb = ahead + 0.02 * game[i] - 0.02 * game[3 + i];
        mask[i] = made[0].place[i] + ahead, thumbWorld[i] = made[0].place[i] + thumb, thumbArms[i] = eyeArms[i] + thumb;
    }
    for (int e = 0; e < 2; ++e) {
        const double along = e ? 0.032 : -0.032;
        // The main view: the picture's field of view, each eye half the picture (its x row has a part of the w row), the eye to its side.
        double eye[3];
        for (int i = 0; i < 3; ++i)
            eye[i] = static_cast<double>(made[0].place[i]) + c.move[i] + shown[i] * along;
        float f[viewturn::kPerViewBytes / 4], was[viewturn::kPerViewBytes / 4];
        Upload(shown, eye, 0.755f, f);
        for (const int at : {viewturn::kViewProjectionAt, viewturn::kFromEyeAt})
            for (int k = 0; k < 4; ++k)
                f[at + k] = 0.5f * f[at + k] + (e ? 0.5f : -0.5f) * f[at + 12 + k];
        std::memcpy(was, f, sizeof(f));
        ShownBy(f, thumbWorld, p.byMain[e]);
        if (weight > 0.0f) {
            p.brought = p.brought && maskscene::MoveView(f, made[0].turn, made[0].before, made[0].after, made[0].move, made[0].place, weight, off);
            // (The projection's own parts: the depth's and the half's.)
            for (const int at : {viewturn::kViewProjectionAt, viewturn::kFromEyeAt})
                for (int r = 0; r < 4; ++r) {
                    const auto n = [&](const float* m) { return std::sqrt(m[at + 4 * r] * m[at + 4 * r] + m[at + 4 * r + 1] * m[at + 4 * r + 1] + m[at + 4 * r + 2] * m[at + 4 * r + 2]); };
                    p.kept = p.kept && std::fabs(n(f) - n(was)) < 1e-5f && (at != viewturn::kFromEyeAt || f[at + 4 * r + 3] == was[at + 4 * r + 3]);
                }
            p.kept = p.kept && std::memcmp(f + viewturn::kProjectionAt, was + viewturn::kProjectionAt, 64) == 0;
        }
        ShownBy(f, thumbByMask ? thumbWorld : mask, p.mask[e]);
        // By the constants for points less the eye the same.
        float less[2];
        ShownLess(f, thumbByMask ? thumbWorld : mask, less);
        p.brought = p.brought && std::fabs(less[0] - p.mask[e][0]) < 0.05f && std::fabs(less[1] - p.mask[e][1]) < 0.05f;
        // The arms' own, from the game's camera, the same place in the arms' space for both eyes.
        Upload(game, eyeArms, 1.0f / std::tan(27.5f / kDeg), f);
        viewturn::BodyPick pick;
        pick.guess = 0;
        viewturn::BodyView v;
        viewturn::PerViewFault fault;
        p.told = p.told && viewturn::LockBodyPerView(f, builds, 4, pick, v, fault, 0.755f) == viewturn::kBodyTurned;
        viewturn::ShiftPerView(f, v, along);
        Shown(f, thumbArms, p.thumb[e][0], p.thumb[e][1]);
    }
    return p;
}

void RowView() {
    float before = 0.0f, worst = 0.0f, uneven = 0.0f, apart = 0.0f;
    bool told = true, brought = true, kept = true;
    const float none[3] = {};
    for (const Case& c : kCases)
        for (const float w : {0.0f, 0.3f, 0.7f, 1.0f}) {
            const Pictured p = Picture(c, w, none);
            told = told && p.told, brought = brought && p.brought, kept = kept && p.kept;
            const float x = 0.5f * (p.mask[0][0] + p.mask[1][0]), y = 0.5f * (p.mask[0][1] + p.mask[1][1]);
            if (w == 0.0f && &c == &kCases[0])
                before = std::sqrt(x * x + y * y);
            if (w == 1.0f)
                worst = std::fmax(worst, std::sqrt(x * x + y * y)), uneven = std::fmax(uneven, std::fabs(p.mask[0][0] + p.mask[1][0]) + std::fabs(p.mask[0][1] - p.mask[1][1]));
            // The thumb on the mask: with the arms' view as the mask's own view shows it (at the start the same as the main view's).
            if (w == 0.0f)
                for (int e = 0; e < 2; ++e)
                    apart = std::fmax(apart, std::fabs(p.thumb[e][0] - p.byMain[e][0]) + std::fabs(p.thumb[e][1] - p.byMain[e][1]));
        }
    // The mask and the thumb together at every weight: the same point through both.
    for (const Case& c : kCases)
        for (const float w : {0.3f, 0.7f, 1.0f}) {
            Pictured p = Picture(c, w, none), q = Picture(c, w, none, true);
            for (int e = 0; e < 2; ++e)
                apart = std::fmax(apart, std::fabs(p.thumb[e][0] - q.mask[e][0]) + std::fabs(p.thumb[e][1] - q.mask[e][1]));
        }
    // Another view: a shadow's (other rows), and one with the same rows far off.
    float game[9], shown[9], f[viewturn::kPerViewBytes / 4], was[viewturn::kPerViewBytes / 4];
    Rows(-73.1f, -28.8f, 8.5f, game), Rows(-73.1f, 0, 0, shown);
    const float still[3] = {};
    const camera::BodyTurn b = Build(game, shown, still);
    const double here[3] = {b.place[0], b.place[1], b.place[2]}, off3[3] = {b.place[0] + 3.0, b.place[1], b.place[2]};
    bool other = true;
    for (int k = 0; k < 2; ++k) {
        Upload(k ? shown : game, k ? off3 : here, 0.755f, f);
        std::memcpy(was, f, sizeof(f));
        other = other && !maskscene::MoveView(f, b.turn, b.before, b.after, b.move, b.place, 1.0f, none) && std::memcmp(f, was, sizeof(f)) == 0;
    }
    Report("m2", "the mask in the eyes' own pictures: off the face as before, in the middle of both with the word, the hand on it",
           before > 25.0f && worst < 0.3f && uneven < 0.3f && apart < 0.4f && told && brought && kept && other,
           "as before %.1f degrees off the middle; with the word %.2f at most, the two eyes %.2f from even; the thumb %.2f off its place on the mask at most; told as the arms' %d, brought %d, the "
           "rest kept %d, another view left %d",
           before, worst, uneven, apart, told, brought, kept, other);
}

void RowOff() {
    const float off[3] = {0.017f, 0.005f, 0.0f}, none[3] = {}, out[3] = {0.0f, 0.0f, maskscene::kFurther};
    float worst = 0.0f, one = 0.0f, further = 0.0f, together = 0.0f;
    for (const Case& c : kCases) {
        const Pictured a = Picture(c, 1.0f, none), b = Picture(c, 1.0f, off);
        for (int e = 0; e < 2; ++e) {
            const float side = e ? -0.032f : 0.032f, right = std::atan2(side - 0.017f, 0.1f) * kDeg, up = std::atan2(-0.005f, 0.1f) * kDeg;
            worst = std::fmax(worst, std::fabs(b.mask[e][0] - right) + std::fabs(b.mask[e][1] - up));
            one = b.mask[e][0] - a.mask[e][0];
        }
        // Further out: 10 cm before the camera and the word's 6 more, still straight before both eyes, the thumb on it as well.
        const Pictured o = Picture(c, 1.0f, out), t = Picture(c, 1.0f, out, true);
        for (int e = 0; e < 2; ++e) {
            further = std::fmax(further, std::fabs(o.mask[e][0] - std::atan2(e ? -0.032f : 0.032f, 0.1f + maskscene::kFurther) * kDeg) + std::fabs(o.mask[e][1]));
            together = std::fmax(together, std::fabs(o.thumb[e][0] - t.mask[e][0]) + std::fabs(o.thumb[e][1] - t.mask[e][1]));
        }
    }
    Report("m5", "the word's other numbers", worst < 0.3f, "17 mm to the right and 5 up: %.2f degrees off where that puts it, the last eye's moved %+.1f", worst, one);
    Report("m10", "the one that goes on, further out", further < 0.3f && together < 0.4f,
           "%.0f mm: %.2f degrees at most off straight before both eyes at %.0f cm, the thumb %.2f off its place on it", maskscene::kFurther * 1000.0f, further, (0.1f + maskscene::kFurther) * 100.0f, together);
}

void RowPictures() {
    // On: the mask drawn from the first, the palm from 70 cm in to 14 over 36 pictures, then the mask gone.
    maskscene::State s;
    float most = 0.0f, last = 0.0f, began = 0.0f, d = 0.70f;
    int started = 0, over = 0, out = 0;
    uint32_t p = 1000;
    for (int i = 0; i < 100; ++i, ++p) {
        const maskscene::Change c = maskscene::Step(s, p, true);
        if (c == maskscene::Change::kStarted)
            ++started, began = d;
        over += c == maskscene::Change::kOver;
        most = std::fmax(most, std::fabs(s.weight - last));
        last = s.weight;
        if (i < 60)
            maskscene::Seen(s, p);
        else
            out += s.weight > 0.0f;
        d = std::fmax(0.14f, 0.70f - 0.56f * i / 35.0f);
        maskscene::Palm(s, 0.9f, p), maskscene::Palm(s, d, p), maskscene::Palm(s, 0.8f, p);  // (the nearer of the two)
        if (i == 59)
            began = s.weight == 1.0f ? began : 0.0f;
    }
    const bool on = started == 1 && over == 1 && most < 0.101f && began <= maskscene::kEnter && began > 0.42f && out >= kOutPictures - 1 && out <= kOutPictures + maskscene::kGone + 2;
    // Off: the hand at the face, no mask yet; then the mask.
    maskscene::State o;
    bool bare = true;
    for (uint32_t k = 2; k <= 5; ++k)
        maskscene::Step(o, k, true), maskscene::Palm(o, 0.12f, k), bare = bare && o.weight == 0.0f;
    maskscene::Seen(o, 5);
    maskscene::Step(o, 6, true);
    bool off = o.weight == 1.0f;
    {
        maskscene::State there;  // (in his hand for a while, then at the face within a picture: eased, no jump)
        for (uint32_t k = 2; k <= 20; ++k)
            maskscene::Step(there, k, true), maskscene::Seen(there, k), maskscene::Palm(there, k < 20 ? 0.7f : 0.2f, k);
        maskscene::Step(there, 21, true);
        off = off && there.weight > 0.0f && there.weight < 0.1f;
    }
    const bool again = maskscene::Step(o, 6, true) == maskscene::Change::kNone && o.pictures == 1;  // (once a picture)
    const bool play = maskscene::Step(o, 7, false) == maskscene::Change::kOver && o.weight == 0.0f && !o.any && !o.place;
    maskscene::Seen(o, 7), maskscene::Palm(o, 30.0f, 7);
    maskscene::Step(o, 8, true);
    const bool other = o.weight == 0.0f && !o.place && !maskscene::Own(o, 30.0f, 8) && maskscene::Own(o, 0.1f, 8) && (maskscene::Palm(o, 0.5f, 8), o.away == 0.1f);
    Report("m3", "picture by picture: on, off, no scene, no mask, another's palm", on && off && bare && again && play && other,
           "on: %.3f a picture at most, begun at %.0f cm, %d pictures out after it's gone, started %d over %d; off: whole at once, eased for one there before %d; a hand at the face alone nothing "
           "%d; no scripted camera: none %d; another's palm not taken %d",
           most, began * 100.0f, out, started, over, off, bare, play, other);
}

void RowWait() {
    const auto run = [](float from, float middle, float swing, int pictures, int& started, int& over) {
        maskscene::State s;
        started = over = 0;
        for (int i = 0; i < pictures; ++i) {
            const maskscene::Change c = maskscene::Step(s, 100 + i, true);
            started += c == maskscene::Change::kStarted, over += c == maskscene::Change::kOver;
            maskscene::Seen(s, 100 + i);
            maskscene::Palm(s, i < 5 ? from : middle + swing * std::sin(0.9f * i), 100 + i);
        }
        return s.weight;
    };
    int s1, o1, s2, o2, s3, o3;
    const float wait = run(0.55f, 0.525f, 0.035f, 360, s1, o1), held = run(0.44f, 0.53f, 0.08f, 360, s2, o2);
    run(0.44f, 0.70f, 0.0f, 24, s3, o3);  // (begun in the 2nd picture: past the far edge from the 6th, kept till the 24th)
    maskscene::State k;
    int kept = 0;
    for (int i = 0; i < 80; ++i) {
        maskscene::Step(k, 100 + i, true);
        kept += k.brought;
        maskscene::Seen(k, 100 + i), maskscene::Palm(k, i < 2 ? 0.44f : 0.70f, 100 + i);
    }
    Report("m6", "the wait for the prompt, the mask in his hand", wait == 0.0f && s1 == 0 && held == 1.0f && s2 == 1 && o2 == 0 && s3 == 1 && o3 == 0 && kept == kHoldPictures && k.weight == 0.0f,
           "49 to 56 cm for 5 s: begun %d times; from 44, then 45 to 61: begun %d, over %d, at %.2f; past 62 at once: kept %d pictures, then %.2f", s1, s2, o2, held, kept, k.weight);
}

// The view-projection alone, as the depth passes have it, against the main view's own after both were brought.
void RowDepth() {
    const float off[3] = {0.004f, -0.002f, 0.03f};
    float apart = 0.0f, read = 0.0f;
    bool brought = true, left = true;
    for (const Case& c : kCases)
        for (const float w : {0.2f, 0.6f, 1.0f})
            for (int e = 0; e < 2; ++e) {
                float game[9], shown[9], f[viewturn::kPerViewBytes / 4], other[viewturn::kPerViewBytes / 4];
                Rows(c.yaw, c.pitch, c.roll, game), Rows(c.yaw + c.headYaw, c.headPitch, c.headRoll, shown);
                const camera::BodyTurn b = Build(game, shown, c.move);
                double eye[3], at[3];
                for (int i = 0; i < 3; ++i) {
                    eye[i] = static_cast<double>(b.place[i]) + c.move[i] + shown[i] * (e ? 0.032 : -0.032);
                    at[i] = b.place[i] - 0.10 * game[6 + i] + 0.03 * game[i];
                }
                Upload(shown, eye, 0.755f, f);
                for (int k = 0; k < 4; ++k)
                    f[viewturn::kViewProjectionAt + k] = 0.5f * f[viewturn::kViewProjectionAt + k] + (e ? 0.5f : -0.5f) * f[viewturn::kViewProjectionAt + 12 + k];
                Upload(game, eye, 0.755f, other);
                for (float* m : {f, other})  // (a depth from the view's z row, as the game's has it: ReadViewProjection's own rule)
                    for (int k = 0; k < 4; ++k)
                        m[viewturn::kViewProjectionAt + 8 + k] -= 1.0002f * m[viewturn::kViewAt + 8 + k];
                float whole[20] = {}, bare[20] = {}, shade[20] = {}, was[20];
                std::memcpy(whole, f + viewturn::kViewProjectionAt, 64), std::memcpy(bare, whole, 64), std::memcpy(shade, other + viewturn::kViewProjectionAt, 64), std::memcpy(was, shade, sizeof(was));
                viewturn::BodyView v, shadow;
                double own[3];
                maskscene::EyeOf(f, own);
                brought = brought && viewturn::ReadViewProjection(whole, v) && viewturn::ReadViewProjection(shade, shadow);
                for (int i = 0; i < 3; ++i)
                    read = std::fmax(read, static_cast<float>(std::fabs(own[i] - v.eye[i])));
                brought = brought && maskscene::MoveWhole(whole, v.rows, own, b.turn, b.before, b.after, b.move, b.place, w, off) &&
                          maskscene::MoveWhole(bare, v.rows, v.eye, b.turn, b.before, b.after, b.move, b.place, w, off) && maskscene::MoveView(f, b.turn, b.before, b.after, b.move, b.place, w, off);
                left = left && (&c == &kCases[2] || !maskscene::MoveWhole(shade, shadow.rows, shadow.eye, b.turn, b.before, b.after, b.move, b.place, w, off)) &&
                       (&c == &kCases[2] || std::memcmp(shade, was, sizeof(was)) == 0);
                for (const float* m : {whole, bare}) {
                    double a[4], d[4];
                    for (int r = 0; r < 4; ++r) {
                        const float* by = f + viewturn::kViewProjectionAt;
                        a[r] = m[4 * r] * at[0] + m[4 * r + 1] * at[1] + m[4 * r + 2] * at[2] + m[4 * r + 3];
                        d[r] = by[4 * r] * at[0] + by[4 * r + 1] * at[1] + by[4 * r + 2] * at[2] + by[4 * r + 3];
                    }
                    apart = std::fmax(apart, static_cast<float>(std::fabs(a[0] / a[3] - d[0] / d[3]) + std::fabs(a[1] / a[3] - d[1] / d[3])));
                }
            }
    Report("m7", "the mask's depth pass", brought && left && apart < 0.002f, "against the main view's: %.6f of the picture at most; its eye read %.2f mm off; brought %d, a shadow's left alone %d", apart,
           read * 1000.0f, brought, left);
}

// The mask at a place, turned as the camera is: a draw's bones, its fourth the mask's body (kMasks' entry).
void MaskBones(const float* rows, const double* middle, float* bones) {
    std::memset(bones, 0, 6 * 48);
    for (int b = 0; b < 6; ++b)
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j)
                bones[12 * b + 4 * i + j] = rows[3 * j + i];
            double at = middle[i];
            for (int j = 0; j < 3; ++j)
                at -= bones[12 * b + 4 * i + j] * maskscene::kMiddle[j];
            bones[12 * b + 4 * i + 3] = static_cast<float>(at);
        }
}

void RowWhose() {
    using namespace scenefixes;
    g_mask.store(true);
    float game[9], shown[9];
    Rows(-73.1f, -28.8f, 8.5f, game), Rows(-73.1f, 0, 0, shown);
    const float still[3] = {};
    const camera::BodyTurn made = Build(game, shown, still);
    const maskscene::Mask &body = maskscene::kMasks[1], &rigid = maskscene::kMasks[3];
    const double eye[3] = {made.place[0], made.place[1], made.place[2]};
    // One picture: the frame's builds, the palm so far, and the mask's own draw so far ahead of the game's camera (0: none).
    uint32_t p = 5000;
    float turned = 0.0f;  // (the arms' build after BringMask: how far from the level picture's)
    const auto frame = [&] {
        camera::BodyTurn b = made;
        BringMask(&b, 1, p, p / 72.0);
        turned = 0.0f;
        for (int i = 0; i < 9; ++i)
            turned += std::fabs(b.turn[i] - made.turn[i]);
        return b;
    };
    const auto palm = [&](float away) {
        std::lock_guard lock(g_maskMutex);
        maskscene::Palm(g_maskState, away, p);
    };
    const auto draw = [&](const maskscene::Mask& m, float ahead, bool& changed) {
        float bones[6 * 12], f[viewturn::kPerViewBytes / 4], was[viewturn::kPerViewBytes / 4];
        double middle[3];
        for (int i = 0; i < 3; ++i)
            middle[i] = eye[i] - ahead * game[6 + i];
        MaskBones(game, middle, bones);
        Upload(shown, eye, 0.755f, f);
        std::memcpy(was, f, sizeof(f));
        const int r = MaskView(m, m.entry >= 0 ? bones : nullptr, 6, f, nullptr, f, p);
        changed = std::memcmp(f, was, sizeof(f)) != 0;
        return r;
    };
    bool c = false;
    // Vladimir's, for 60 pictures.
    bool his = true;
    for (int i = 0; i < 60; ++i, ++p) {
        frame(), palm(0.37f);
        his = his && draw(body, 2.5f, c) == 8 && !c && turned == 0.0f && !g_maskNear.load() && !g_maskState.any;
    }
    // The player's own as it comes off, Vladimir's still in the picture.
    frame(), palm(0.15f);
    const bool first = draw(body, 0.16f, c) == 4 && !c && draw(body, 2.5f, c) == 8;
    ++p, frame(), palm(0.15f);
    const bool next = turned > 0.1f && !g_maskState.rigid && draw(body, 0.16f, c) == 1 && c && draw(body, 2.5f, c) == 8 && !c;
    ++p, frame();
    const bool face = draw(body, 0.07f, c) == 4 && !c && draw(body, 0.3f, c) == 1;
    // The scene's end: said, gone, and nothing of it in the next.
    logx::g_last.clear();
    EndMask(++p);
    const bool said = logx::g_last.find("Mask: done") == 0 && logx::g_last.find("not drawn") != std::string::npos;
    logx::g_last.clear();
    EndMask(++p);
    const bool once = logx::g_last.empty();
    p += 200, frame();
    const bool clean = turned == 0.0f && !g_maskNear.load();
    // The rigid one, going on: by the palm, as before.
    for (int i = 0; i < 20; ++i, ++p)
        frame(), palm(0.40f), draw(rigid, 0.3f, c);
    float place[3];
    MaskOff(place);
    const bool on = turned > 0.1f && c && g_maskState.weight == 1.0f && g_maskState.rigid && place[2] == maskscene::kFurther;
    // Its bone hundreds of metres off, some other space's: the palm's word, and the scene's end says what was read.
    EndMask(++p), logx::g_all.clear();
    bool strange = true;
    p += 200;
    for (int i = 0; i < 20; ++i, ++p)
        frame(), palm(0.37f), strange = strange && draw(body, 300.0f, c) != 8;
    strange = strange && turned > 0.1f && c && g_maskState.weight == 1.0f;
    frame(), draw(body, 2.5f, c);
    EndMask(++p);
    const bool told = logx::g_all.find("the mask (12018 from 1422): 21 draws, 0 with no bone of its own bound, 0 under 1.5 m, 1 from there to 10, 20 farther; the nearest 2.50 m") != std::string::npos;
    logx::g_all.clear(), EndMask(++p);
    Report("m12", "a mask whose bone isn't its place", strange && told && logx::g_all.empty(), "by the palm %d, what the bones read told %d, once %d", strange, told, logx::g_all.empty());
    // A draw of the glass's own count and place with no mask about (the dying scene's), once and ten times; then the mask itself, its glass with it.
    // The same of the other mask's glass with a bone bound, 17 m off as in the metro's fight and 0.3 m off as 14 of its 2266 draws read, and of the ride's depth pass (the deck's two dying scenes).
    const maskscene::Mask& glass = maskscene::kMasks[4];
    bool alone = true;
    logx::g_all.clear();
    for (const auto& [m, ahead] : {std::pair{&maskscene::kMasks[4], 0.3f}, {&maskscene::kMasks[0], 17.0f}, {&maskscene::kMasks[0], 2.5f}, {&maskscene::kMasks[0], 0.3f}, {&maskscene::kMasks[0], 0.07f},
                                   {&maskscene::kMasks[5], 0.3f}, {&maskscene::kMasks[1], 92.0f}, {&maskscene::kMasks[1], 30.0f}, {&maskscene::kMasks[2], 92.0f}, {&maskscene::kMasks[2], 30.0f}})
        for (const int many : {1, 10, 35}) {
            p += 400;
            for (int i = 0; i < 40; ++i, ++p) {
                frame(), palm(0.25f);
                if (i >= 5 && i < 5 + many)
                    alone = alone && draw(*m, ahead, c) == 8 && !c;
                alone = alone && turned == 0.0f && !g_maskNear.load() && g_maskState.weight == 0.0f && !g_maskState.any;
            }
            EndMask(++p);
        }
    alone = alone && logx::g_all.find("in his hands") == std::string::npos && logx::g_all.find("another's gas mask") == std::string::npos;
    // Masks somewhere in the level drawn on and on, and then his own comes off his face: begun from there, the others as they are all along.
    p += 400;
    for (int i = 0; i < 30; ++i, ++p) {
        frame(), palm(0.25f);
        alone = alone && draw(maskscene::kMasks[1], 30.0f, c) == 8 && !c && (i > 10 || turned == 0.0f);
        if (i >= 10)
            draw(maskscene::kMasks[2], 0.16f, c);
    }
    alone = alone && turned > 0.1f && g_maskState.weight == 1.0f;
    EndMask(++p);
    // Each real one as the game draws it: its depth pass first, then its body, its glass last. The one that comes off, its glass left out with it as it's first drawn in the face.
    p += 400;
    bool order = true;
    for (int i = 0; i < 20; ++i, ++p) {
        frame(), palm(0.16f);
        const int deep = draw(maskscene::kMasks[2], 0.16f, c), whole_ = draw(maskscene::kMasks[1], 0.16f, c), clear = draw(maskscene::kMasks[0], 0.16f, c);
        order = order && (i == 0 ? deep == 4 && whole_ == 4 && clear == 4 && turned == 0.0f : deep == 1 && whole_ == 1 && clear == 1 && turned > 0.1f);
    }
    EndMask(++p);
    p += 400;
    for (int i = 0; i < 20; ++i, ++p) {
        frame(), palm(0.40f);
        const int deep = draw(maskscene::kMasks[5], 0.3f, c), whole_ = draw(rigid, 0.3f, c), clear = draw(glass, 0.3f, c);
        order = order && (i == 0 ? deep == 8 && whole_ == 0 && clear == 0 : deep == 1 && whole_ == 1 && clear == 1 && turned > 0.0f);
    }
    EndMask(++p);
    p += 400;
    for (int i = 0; i < 20; ++i, ++p)
        frame(), palm(0.40f), draw(rigid, 0.3f, c), draw(glass, 0.3f, c);
    const bool both = turned > 0.1f && c && g_maskState.weight == 1.0f && g_maskState.rigid;
    EndMask(++p);
    Report("m13", "its glass alone, or the ride's depth pass", alone && both && order, "nothing begun by one draw, ten or 35 %d; with the mask's body brought, the glass with it %d; each mask in the game's order %d", alone, both, order);
    // The lift's fight: his own mask on the attacker's face, as near as he comes.
    p += 400;
    logx::g_all.clear();
    bool fight = true;
    for (int i = 0; i < 200; ++i, ++p) {
        const float off = i < 10 ? 1.8f - 0.136f * i : i < 60 ? 0.44f - 0.0024f * (i - 10) : i < 120 ? 0.32f + 0.005f * (i - 60) : 0.62f + 0.011f * (i - 120);
        frame(), palm(0.25f);
        for (const int m : {2, 1, 0})
            fight = fight && draw(maskscene::kMasks[m], off, c) == 8 && !c;
        fight = fight && turned == 0.0f && !g_maskNear.load() && g_maskState.weight == 0.0f && !g_maskState.any;
    }
    const size_t whose = logx::g_all.find("another's gas mask, 1.8 m from the eye");
    fight = fight && whose != std::string::npos && logx::g_all.find("another's gas mask", whose + 1) == std::string::npos;
    EndMask(++p);
    // By the arms' space (its origin near the player, the world's own a hundred metres off): a depth pass's bone there with nothing else begins nothing; the player's own from his face does.
    const double small[3] = {0.30, 3.88, 0.46};
    const auto drawThere = [&](const maskscene::Mask& m, float ahead) {
        float bones[6 * 12], f[viewturn::kPerViewBytes / 4];
        double middle[3];
        for (int i = 0; i < 3; ++i)
            middle[i] = small[i] - ahead * game[6 + i];
        MaskBones(game, middle, bones);
        Upload(shown, eye, 0.755f, f);
        return MaskView(m, bones, 6, f, nullptr, f, p);
    };
    bool corridor = true, there = true;
    for (int i = 0; i < 40; ++i, ++p) {
        NoteMaskCamera(small, made, p), frame(), palm(0.25f);
        corridor = corridor && drawThere(maskscene::kMasks[2], 0.17f + 0.02f * i) == 8 && draw(maskscene::kMasks[1], 30.0f, c) == 8 && turned == 0.0f && !g_maskState.any;
    }
    EndMask(++p);
    p += 400;
    for (int i = 0; i < 20; ++i, ++p) {
        NoteMaskCamera(small, made, p), frame(), palm(0.16f);
        const int deep = drawThere(maskscene::kMasks[2], 0.16f), whole_ = drawThere(maskscene::kMasks[1], 0.16f), clear = drawThere(maskscene::kMasks[0], 0.16f);
        there = there && (i == 0 ? deep == 8 && whole_ == 4 && clear == 4 && turned == 0.0f : deep == 1 && whole_ == 1 && clear == 1 && turned > 0.1f);
    }
    EndMask(++p);
    Report("m14", "another's mask as near as a face comes", fight && corridor && there, "the attacker's in the lift his own %d; a depth pass alone in the arms' space nothing %d; the player's own from his face there %d", fight, corridor, there);
    // The lift's fight as build 54 had it (2026-12-22 11:59:18): at the lift, one of the attacker's draws 0.25 m off in the arms' space, his own mask 0.45 m and nearer after it, and once with no bones
    // known at all: nothing begun, and nothing of his moved, however near. The one that goes on there all the same.
    p += 400;
    logx::g_all.clear();
    bool lift = true;
    {
        const float doors[3] = {made.place[0], made.place[1], made.place[2]}, at[3] = {-179.43f, 7.43f, 30.90f};
        const auto there54 = [&](const maskscene::Mask& m, float ahead, bool arms, bool none) {
            float bones[6 * 12], f[viewturn::kPerViewBytes / 4], was[viewturn::kPerViewBytes / 4];
            double middle[3], eyeThere[3];
            for (int i = 0; i < 3; ++i)
                eyeThere[i] = at[i], middle[i] = (arms ? small[i] : static_cast<double>(at[i])) - ahead * game[6 + i];
            MaskBones(game, middle, bones);
            Upload(shown, eyeThere, 0.755f, f);
            std::memcpy(was, f, sizeof(f));
            const int r = MaskView(m, none || m.entry < 0 ? nullptr : bones, 6, f, nullptr, f, p);
            c = std::memcmp(f, was, sizeof(f)) != 0;
            return r;
        };
        const auto frameThere = [&] {
            camera::BodyTurn b = made;
            for (int i = 0; i < 3; ++i)
                b.place[i] = at[i];
            BringMask(&b, 1, p, p / 72.0);
            turned = 0.0f;
            for (int i = 0; i < 9; ++i)
                turned += std::fabs(b.turn[i] - made.turn[i]);
        };
        for (int i = 0; i < 120; ++i, ++p) {
            NoteMaskCamera(small, made, p), frameThere(), palm(0.25f);
            for (const int m : {2, 1, 0})
                for (int e = 0; e < 2; ++e)
                    lift = lift && there54(maskscene::kMasks[m], i == 4 ? 0.25f : 0.45f - 0.002f * (i % 65), i == 4 && m == 1 && !e, i == 50) == 8 && !c;
            lift = lift && turned == 0.0f && !g_maskNear.load() && g_maskState.weight == 0.0f && !g_maskState.any;
        }
        EndMask(++p);
        p += 400;
        for (int i = 0; i < 20; ++i, ++p)
            frameThere(), palm(0.40f), there54(rigid, 0.3f, false, false);
        lift = lift && turned > 0.1f && c && g_maskState.weight == 1.0f && maskscene::ComesOff(doors) && !maskscene::ComesOff(at);
        EndMask(++p);
    }
    Report("m15", "the lift's fight, one draw's numbers 25 cm off in the arms' space", lift, "nothing begun and nothing of the attacker's moved at the lift, the one that goes on brought there all the same %d", lift);
    // No end told: the next scene's first picture begins from none all the same.
    p += 400, frame();
    const bool idle = turned == 0.0f && g_maskState.weight == 0.0f && !g_maskState.any;
    EndMask(++p);
    g_mask.store(false);
    Report("m8", "whose mask it is, and the first picture of the player's own", his && first && next && face && on,
           "Vladimir's 2.5 m off, the palm at 37 cm: left alone %d; the player's coming off: not drawn in its first picture %d, brought in the next %d, not drawn in the face %d; the rigid one going on %d", his, first,
           next, face, on);
    Report("m9", "a scene's end", said && once && clean && idle, "said %d, once %d, the next scene from none %d, with no end told too %d", said, once, clean, idle);
}

void RowEase() {
    float worst = 0.0f, square = 0.0f;
    bool ends = true;
    for (const float angle : {0.0f, 5.0f, 29.0f, 90.0f, 179.0f, 180.0f}) {
        for (int axis = 0; axis < 4; ++axis) {
            float n[3] = {axis == 0 || axis == 3 ? 1.0f : 0.0f, axis == 1 || axis == 3 ? 0.7f : 0.0f, axis == 2 || axis == 3 ? -0.4f : 0.0f};
            const float l = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
            for (float& v : n)
                v /= l;
            const float c = std::cos(angle / kDeg), si = std::sin(angle / kDeg), t = 1 - c;
            const float m[9] = {c + n[0] * n[0] * t,        n[0] * n[1] * t - n[2] * si, n[0] * n[2] * t + n[1] * si, n[1] * n[0] * t + n[2] * si, c + n[1] * n[1] * t,
                                n[1] * n[2] * t - n[0] * si, n[2] * n[0] * t - n[1] * si, n[2] * n[1] * t + n[0] * si, c + n[2] * n[2] * t};
            for (const float w : {0.0f, 0.25f, 0.5f, 0.75f, 1.0f}) {
                float e[9];
                std::memcpy(e, m, sizeof(e));
                maskscene::Ease(e, w);
                if (w == 0.0f)
                    ends = ends && std::memcmp(e, m, sizeof(e)) == 0;
                const float trace = std::fmin(3.0f, std::fmax(-1.0f, e[0] + e[4] + e[8]));
                const float got = std::acos((trace - 1.0f) * 0.5f) * kDeg;
                worst = std::fmax(worst, std::fabs(got - angle * (1.0f - w)));
                for (int a = 0; a < 3; ++a)
                    for (int b = 0; b < 3; ++b)
                        square = std::fmax(square, std::fabs(e[3 * a] * e[3 * b] + e[3 * a + 1] * e[3 * b + 1] + e[3 * a + 2] * e[3 * b + 2] - (a == b ? 1.0f : 0.0f)));
            }
        }
    }
    float bad[9];
    for (float& v : bad)
        v = std::nanf("");
    maskscene::Ease(bad, 0.5f);
    Report("m4", "a turn eased", worst < 0.15f && square < 1e-3f && ends, "its angle %.3f degrees off at most, its rows %.5f from square, none leaves it to the bit %s", worst, square,
           ends ? "yes" : "NO");
}

// A bones' upload: a soldier at a place, turned about the upright, posed or not; bones of his own, then another draw's leftovers.
struct Bones {
    float m[unposed::kPalette * 12];
};
Bones Soldier(float x, float y, float z, float yaw, int bones, bool posed, float tilt = 0.0f) {
    Bones b;
    const float c = std::cos(yaw / kDeg), s = std::sin(yaw / kDeg), ct = std::cos(tilt / kDeg), st = std::sin(tilt / kDeg);
    for (int k = 0; k < unposed::kPalette; ++k) {
        const bool his = k < bones;
        const float a = his ? 0.0f : 0.1f * static_cast<float>(k), bend = (his && posed) ? 0.05f * static_cast<float>(k + 1) : a;
        const float cb = std::cos(bend), sb = std::sin(bend);
        // yaw * tilt about x * bend about x
        const float ch = ct * cb - st * sb, sh = st * cb + ct * sb;
        const float r[9] = {c, s * sh, s * ch, 0, ch, -sh, -s, c * sh, c * ch};
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j)
                b.m[12 * k + 4 * i + j] = r[3 * i + j];
            b.m[12 * k + 4 * i + 3] = (i == 0 ? x : i == 1 ? y : z) + (his && !posed ? 0.0f : 0.01f * static_cast<float>(k));
        }
    }
    return b;
}

void RowLook() {
    const Bones posed = Soldier(100, 5, -30, 40, 40, true), still = Soldier(100, 5, -30, 40, 40, false);
    Bones scaled = still, none = still;
    scaled.m[0] *= 1.2f, scaled.m[1] *= 1.2f, scaled.m[2] *= 1.2f;
    none.m[5] = std::nanf("");
    const int a = unposed::LookAt(posed.m).alike, b = unposed::LookAt(still.m).alike, c = unposed::LookAt(scaled.m).alike, d = unposed::LookAt(none.m).alike;
    Report("u1", "a bones' upload read", a == 1 && b == 40 && c == 0 && d == 0, "posed %d alike, not posed %d, scaled %d, no number %d", a, b, c, d);
}

unposed::Draw DrawOf(uint32_t count, uint32_t start, uint32_t picture, const float* eye, bool coming = false, int level = 1) {
    unposed::Draw d;
    d.count = count, d.start = start, d.picture = picture, d.eye = eye, d.coming = coming, d.level = level;
    return d;
}

void RowKnown() {
    const float eye[3] = {100.4f, 6.7f, -31.0f};
    int rows = 0, bad = 0;
    for (const unposed::Known& k : unposed::kKnown) {
        if (!k.count || k.bones < 2)
            continue;
        ++rows;
        unposed::State s;
        const Bones still = Soldier(100, 5, -30, 40, k.bones, false), one = Soldier(100, 5, -30, 40, 1, false), posed = Soldier(100, 5, -30, 40, k.bones, true);
        uint32_t p = 700;
        bool good = !unposed::Judge(s, unposed::LookAt(one.m), DrawOf(999, 3, p, eye)).hide;  // (a one-bone draw before him says nothing)
        for (; p < 703; ++p) {
            const unposed::Out o = unposed::Judge(s, unposed::LookAt(still.m), DrawOf(k.count, k.start, p, eye));
            good = good && o.hide && (o.began != nullptr) == (p == 700) && (!o.began || o.began->known == &k);
            good = good && unposed::Judge(s, unposed::LookAt(one.m), DrawOf(999, 3, p, eye)).hide;
        }
        good = good && !unposed::Judge(s, unposed::LookAt(posed.m), DrawOf(k.count, k.start, p, eye)).hide;
        const Bones lying = Soldier(100, 5, -30, 40, k.bones, false, 80.0f);
        unposed::State t;
        good = good && !unposed::Judge(t, unposed::LookAt(lying.m), DrawOf(k.count, k.start, p, eye)).hide;
        bad += !good;
    }
    Report("u2", "the lift's attacker: left out from his first draw till he's posed, his one-bone draws with him", rows > 0 && bad == 0, "%d meshes' draws, %d wrong", rows, bad);
}

void RowCar() {
    const float eye[3] = {100.4f, 6.7f, -31.0f};
    const Bones car = Soldier(103, 5, -30, 10, 34, false);
    unposed::State one, two, own;
    int hidden1 = 0, hidden2 = 0, hiddenOwn = 0, last2 = -1, given = 0;
    const unposed::Known* k = nullptr;
    for (const unposed::Known& row : unposed::kKnown)
        if (row.count && row.bones >= 2)
            k = &row;
    for (int i = 0; i < 2000; ++i) {
        const unposed::Look l = unposed::LookAt(car.m);
        hidden1 += unposed::Judge(one, l, DrawOf(5000, 0, 100 + i, eye)).hide;
        const unposed::Out o = unposed::Judge(two, l, DrawOf(5000, 0, 100 + i, eye, false, 2));
        given += o.given != nullptr;
        if (o.hide)
            ++hidden2, last2 = i;
        if (k)
            hiddenOwn += unposed::Judge(own, unposed::LookAt(Soldier(103, 5, -30, 10, k->bones, false).m), DrawOf(k->count, k->start, 100 + i, eye)).hide;
    }
    Report("u3", "what stands at rest", hidden1 == 0 && hidden2 == static_cast<int>(unposed::kMostUnknown) && last2 == hidden2 - 1 && given == 1 && (!k || hiddenOwn == static_cast<int>(unposed::kMost)),
           "a parked car of 2000 pictures: left out of %d in play, %d at level 2 (said drawn again %d times); a known mesh at rest %d", hidden1, hidden2, given, hiddenOwn);
}

void RowWaits() {
    // The lift's attacker behind his door: his whole body one and the same for two minutes, the balaclava drawn before it; then posed.
    const float eye[3] = {100.4f, 6.7f, -31.0f};
    const unposed::Known *body = unposed::KnownOf(4143, 0), *head = unposed::KnownOf(1968, 1968);
    unposed::State s, alone;
    unposed::State trunk;
    int shown = 0, given = 0, headAlone = 0, trunkAlone = 0;
    for (int i = 0; body && head && i < 8640; ++i) {
        const Bones his = Soldier(143, 5, -30, 40, body->bones, false), top = Soldier(143, 5, -30, 40, head->bones, false);
        const unposed::Out a = unposed::Judge(s, unposed::LookAt(top.m), DrawOf(1968, 1968, 100 + i, eye)), b = unposed::Judge(s, unposed::LookAt(his.m), DrawOf(4143, 0, 100 + i, eye));
        shown += !a.hide + !b.hide, given += a.given || b.given;
        trunkAlone += unposed::Judge(trunk, unposed::LookAt(his.m), DrawOf(4143, 0, 100 + i, eye)).hide;
        headAlone += unposed::Judge(alone, unposed::LookAt(top.m), DrawOf(1968, 1968, 100 + i, eye)).hide;
    }
    const bool posed = !unposed::Judge(s, unposed::LookAt(Soldier(143, 5, -30, 40, 56, true).m), DrawOf(4143, 0, 8740, eye)).hide;
    Report("u7", "a whole body not posed for two minutes", body && head && !shown && !given && posed && headAlone == static_cast<int>(unposed::kMost) && trunkAlone == headAlone,
           "8640 pictures: %d of his draws shown, given up %d times; posed, drawn %d; a balaclava alone left out of %d, an upper body alone of %d", shown, given, posed, headAlone, trunkAlone);
}

// The things of the logs: numbers of the attacker's draws, how many of their first bones were alike, how far off.
void RowElsewhere() {
    using namespace scenefixes;
    struct Thing {
        uint32_t count, start;
        int alike;
        float off;
    };
    const Thing things[] = {{324, 324, 21, 83.0f}, {324, 0, 21, 89.0f}, {366, 0, 9, 149.0f}, {366, 366, 9, 154.0f}, {30, 0, 13, 7.8f}, {30, 0, 15, 44.0f}, {174, 0, 4, 8.6f}, {174, 0, 14, 2.2f},
                            {1110, 0, 30, 22.6f}, {4428, 0, 22, 5.3f}, {852, 0, 17, 8.6f}, {528, 0, 15, 68.0f}, {1968, 1968, 8, 40.0f}, {6636, 0, 54, 84.0f}};
    const float play[3] = {0.4f, 1.7f, 0.3f}, eyes[2][3] = {{-987.0f, 41.6f, 1563.0f}, {-130.0f, 7.45f, 60.0f}};  // (Thunder Run's desert; Comrades' garage, 55 m from the lift)
    g_unposed.store(1);
    uint32_t p = 120000;
    int gone = 0, before = 0, asked = 0;
    for (const float* eye : eyes)
        for (const Thing& t : things) {
            p += 200;
            unposed::State old;
            const Bones b = Soldier(eye[0] + 0.8f * t.off, eye[1] - 1.65f, eye[2] - 0.6f * t.off, 50, t.alike, false);
            for (int i = 0; i < 100; ++i, ++p) {
                NotePicture(p, false, play, eye);
                for (int e = 0; e < 2; ++e) {
                    NoteBones(reinterpret_cast<const uint8_t*>(b.m));
                    const bool may = MayBeUnposed(t.count, t.start, p);
                    asked += may && t.off > 9.5f;
                    gone += may && LeftOut(t.count, t.start, p, false, play, eye);
                }
                before += unposed::Judge(old, unposed::LookAt(b.m), DrawOf(t.count, t.start, p, eye)).hide;
            }
        }
    g_unposed.store(0);
    Report("u15", "things with the attacker's numbers, elsewhere: never left out", gone == 0 && asked == 0 && before >= 30 * 2 * static_cast<int>(std::size(things)) - 60,
           "%d things in two places, 100 pictures each: gone from %d, those farther than 9 m not even asked about (%d); by the numbers alone, as before, from %d", static_cast<int>(std::size(things)), gone, asked, before);
}

void RowOneAnswer() {
    using namespace scenefixes;
    const float play[3] = {0.4f, 1.7f, 0.3f}, out[3] = {0.6f, 7.4f, 0.9f}, eye[3] = {-179.6f, 7.45f, 31.0f};
    const Bones him = Soldier(-176.6f, 5.8f, 30.7f, 40, 56, false), small = Soldier(-176.6f, 5.8f, 30.7f, 40, 1, false), other = Soldier(-178.4f, 5.8f, 29.0f, 10, 40, true), late = Soldier(-177.2f, 5.8f, 32.0f, 10, 40, true);
    uint32_t p = 130000;
    int apart = 0, pictures = 0, hidden = 0;
    const auto fresh = [&] {
        p += 300;
        g_near = unposed::Neighbours{}, g_unposedState = unposed::State{};
        g_spotSpent = false, g_outEver = false, g_waitEver = g_spotEver = false;
    };
    struct Part {
        const Bones* bones;
        uint32_t count, start;
    };
    // One picture: every part in each of two passes for each eye. before: draws of others sent after a part's upload and before it, by eye. What the scene's sign is, by eye.
    const auto picture = [&](const std::vector<Part>& parts, const float* arms0, const float* arms1, bool scripted0, bool scripted1, int before0, int before1, bool seen = true) {
        NotePicture(p, false, play, seen ? eye : nullptr);
        std::vector<int> left(parts.size() * 2, 0);
        for (int e = 0; e < 2; ++e)
            for (int pass = 0; pass < 2; ++pass)
                for (size_t i = 0; i < parts.size(); ++i) {
                    NoteBones(reinterpret_cast<const uint8_t*>(parts[i].bones->m));
                    for (int k = 0; k < (e ? before1 : before0); ++k)
                        (void)(MayBeUnposed(4000 + k, 1, p) && LeftOut(4000 + k, 1, p, e ? scripted1 : scripted0, e ? arms1 : arms0, eye));
                    left[i * 2 + e] += MayBeUnposed(parts[i].count, parts[i].start, p) && LeftOut(parts[i].count, parts[i].start, p, e ? scripted1 : scripted0, e ? arms1 : arms0, eye);
                }
        for (size_t i = 0; i < parts.size(); ++i)
            apart += left[i * 2] != left[i * 2 + 1] || left[i * 2] == 1, hidden += left[i * 2] == 2;
        ++pictures, ++p;
    };
    const std::vector<Part> man = {{&small, 2142, 2142}, {&him, 1968, 1968}, {&him, 4143, 0}}, head = {{&small, 2142, 2142}, {&him, 1968, 1968}};
    g_unposed.store(1);
    int by[5] = {};
    // (a) his part that says nothing drawn before the one that tells.
    fresh();
    for (int i = 0; i < 5; ++i)
        picture(man, play, play, false, false, 0, 0);
    by[0] = apart, apart = 0;
    // (b) one part of him alone: its pictures over (kMost); and a second part come in the middle of that picture and later.
    fresh();
    for (int i = 0; i < 45; ++i)
        picture(i < 30 || i == 33 ? head : i == 30 ? std::vector<Part>{head[0], head[1], man[2]} : head, play, play, false, false, 0, 0);
    by[1] = apart, apart = 0;
    // (c) the arms' space gone, then the scene's camera come, between the two eyes' draws; a man and a thing put beside you in that very picture, one there before.
    fresh();
    const std::vector<Part> men = {{&other, 21522, 0}, {&other, 912, 21594}}, both = {{&other, 21522, 0}, {&other, 912, 21594}, {&late, 15093, 0}, {&late, 2025, 15093}};
    for (int i = 0; i < 20; ++i)
        picture(men, play, play, false, false, 0, 0);
    picture(both, play, out, false, false, 0, 0);
    for (int i = 0; i < 6; ++i)
        picture(both, out, out, false, false, 0, 0);
    picture(both, out, out, false, true, 0, 0);
    picture(both, out, out, true, true, 0, 0);
    by[2] = apart, apart = 0;
    // (d) the second eye's draws in another order: his the fourth after the upload there; and the first eye's, from the second picture on.
    fresh();
    g_youAtSpot.store(false);
    for (int i = 0; i < 6; ++i)
        picture(man, play, play, false, false, 0, 3);
    by[3] = apart, apart = 0;
    for (int i = 0; i < 6; ++i)
        picture(man, play, play, false, false, 3, 0);
    by[4] = apart;
    g_unposed.store(0);
    Report("u16", "one answer a picture: no part of a man in one eye alone", by[0] + by[1] + by[2] + by[3] + by[4] == 0 && hidden > 60,
           "%d pictures of two eyes and two passes, %d parts left out whole; in one eye alone or in half of one: told late %d, his pictures over %d, the scene come between the eyes %d, asked late in the second eye %d, in the first %d", pictures,
           hidden, by[0], by[1], by[2], by[3], by[4]);
    // The scene's camera known only after some of his draws of a picture were asked about (the shadows'), at every place among them: never some of him without the rest.
    g_unposed.store(1);
    int halves = 0, whole = 0, none = 0, later = 0;
    const std::vector<Part> newcomer = {{&late, 21522, 0}, {&late, 912, 21594}, {&late, 15093, 0}, {&late, 2025, 15093}};
    for (size_t at = 0; at <= newcomer.size(); ++at) {
        fresh();
        for (int i = 0; i < 20; ++i)
            picture({}, play, play, false, false, 0, 0);
        for (int i = 0; i < 6; ++i)
            picture(newcomer, out, out, false, false, 0, 0);
        NotePicture(p, false, play, eye);
        size_t gone = 0;
        for (size_t i = 0; i < newcomer.size(); ++i) {
            NoteBones(reinterpret_cast<const uint8_t*>(newcomer[i].bones->m));
            gone += MayBeUnposed(newcomer[i].count, newcomer[i].start, p) && LeftOut(newcomer[i].count, newcomer[i].start, p, i >= at, out, eye);
        }
        ++p;
        halves += gone && gone != newcomer.size(), none += gone == newcomer.size(), whole += !gone;
        NotePicture(p, true, play, eye);
        for (const Part& part : newcomer) {
            NoteBones(reinterpret_cast<const uint8_t*>(part.bones->m));
            later += MayBeUnposed(part.count, part.start, p) && LeftOut(part.count, part.start, p, true, out, eye);
        }
        ++p;
    }
    g_unposed.store(0);
    Report("u17", "the scene's camera come in the middle of a picture: he's in it whole or not at all, whole in the next", halves == 0 && none == 4 && whole == 1 && later == 0,
           "of 5 pictures %d with some of him, %d without him, %d whole; %d parts missing in the picture after", halves, none, whole, later);
}

void RowSpot() {
    using unposed::Newcomer;
    struct At {
        float p[3];
        operator const float*() const { return p; }
    };
    const At man{{-177.0f, 6.8f, 31.6f}}, prop{{-176.0f, 6.8f, 30.0f}};
    int late = 0, prop3 = 0;
    bool first = false;
    // Born 1 to 4 pictures before the space goes, the camera 16 after that.
    for (int before = 1; before <= 4; ++before) {
        unposed::Neighbours n;
        for (int i = 0; i < before + 16; ++i) {
            unposed::Coming c;
            c.open = i >= before, c.from = 500 + before;
            late += !Newcomer(n, man, 500 + i, c, first, unposed::kComing, true);
        }
    }
    // Something of the lift's own, first looked at: three pictures; and it doesn't hide him who comes beside it.
    unposed::Neighbours n;
    const unposed::Coming none;
    for (uint32_t p = 0; p < 50; ++p)
        prop3 += Newcomer(n, prop, 900 + p, none, first, unposed::kGlimpse);
    const At close{{-176.4f, 6.8f, 30.2f}};
    const bool beside = Newcomer(n, close, 950, none, first, unposed::kComing, true) && first;
    // Elsewhere, and once he has been seen: play's.
    unposed::Neighbours m;
    const bool play = !Newcomer(m, man, 100, none, first, 0, true) && !Newcomer(m, man, 101, none, first, unposed::kComing, true);
    const bool spot = unposed::AtSpot(man) && unposed::AtSpot(prop) && !unposed::AtSpot(At{{-176.6f, 6.8f, 36.0f}}) && !unposed::AtSpot(At{{-176.6f, 11.0f, 30.7f}});
    Report("u8", "put at the lift before any sign of the scene", !late && prop3 == static_cast<int>(unposed::kGlimpse) && beside && play && spot,
           "1 to 4 pictures before: shown in %d; a thing of the lift's %d pictures, he beside it left out %d; elsewhere play's %d; the place %d", late, prop3, beside, play, spot);
}

// scenefixes.h's own, as skin.cpp calls it: a picture's draws after one another, each with its bones.
void RowWhole() {
    using namespace scenefixes;
    const float play[3] = {0.4f, 1.7f, 0.3f}, gone[3] = {0.6f, 7.4f, 0.9f};
    g_unposed.store(1);
    const auto run = [&](float x, float y, float z, bool waits, int early, int& shown, int& rifleShown, int& mate) {
        const float eye[3] = {x - 3.0f, y + 1.65f, z};
        g_near = unposed::Neighbours{}, g_unposedState = unposed::State{};
        g_spotSpent = false;
        static uint32_t p = 40000;
        p += 500;
        shown = rifleShown = mate = 0;
        const auto draw = [&](const Bones& b, uint32_t count, uint32_t start, bool scripted, const float* arms) {
            NoteBones(reinterpret_cast<const uint8_t*>(b.m));
            return !(MayBeUnposed(count, start, p) && LeftOut(count, start, p, scripted, arms, eye));
        };
        const Bones still = Soldier(x, y, z, 40, 56, false), stood = Soldier(x, y, z, 40, 56, true), gun = Soldier(x + 0.4f, y + 0.3f, z, 10, 20, true), friendly = Soldier(x - 4.5f, y, z + 1.0f, 0, 40, true);
        constexpr int kWait = 300;
        for (int i = 0; i < kWait + early + 16; ++i, ++p) {
            const bool posed = i >= kWait;
            const float* arms = i >= kWait + early ? gone : play;
            NotePicture(p, false, i > kWait + early ? gone : play, eye);
            mate += !draw(friendly, 7777, 0, false, arms);
            if (!posed && !waits)
                continue;
            const Bones& b = posed ? stood : still;
            const int seen = draw(b, 4143, 0, false, arms) + draw(b, 2055, 0, false, arms) + draw(b, 1968, 1968, false, arms);
            shown += seen, rifleShown += posed && draw(gun, 5151, 0, false, arms);
        }
        NotePicture(p, true, gone, eye);
        const bool scene = draw(stood, 4143, 0, true, gone);
        return scene;
    };
    int a = 0, ar = 0, am = 0, b = 0, br = 0, bm = 0, c = 0, cr = 0, cm = 0;
    logx::g_all.clear();
    // Waiting elsewhere, posed in the picture the space goes; waiting at the lift, posed 3 pictures before; at the lift, nobody drawn till 3 before.
    const bool s1 = run(300.0f, 5.0f, -40.0f, true, 0, a, ar, am);  // (nothing of him left out: 300 pictures and 16, three draws each)
    a -= 3 * 316, ar -= 16;
    const bool s2 = run(-176.6f, 5.8f, 30.7f, true, 3, b, br, bm), said = logx::g_all.find("before the scene's camera (the first ") != std::string::npos;
    const bool s3 = run(-176.6f, 5.8f, 30.7f, false, 3, c, cr, cm);
    // Which draws are asked about: a posed man 40 m off, before and after someone is left out; a fourth draw after an upload; the same place's.
    const float eye[3] = {-179.6f, 7.45f, 30.7f};
    NotePicture(90000, false, play, eye);
    const Bones far1 = Soldier(-135.0f, 5.8f, 30.7f, 0, 40, true), farStill = Soldier(-140.0f, 5.8f, 30.7f, 0, 56, false), one = Soldier(-140.0f, 5.8f, 30.7f, 0, 1, false), by = Soldier(-178.0f, 5.8f, 30.7f, 0, 40, true),
                nearStill = Soldier(-176.6f, 5.8f, 30.7f, 0, 56, false);
    const auto asked = [&](const Bones& x, uint32_t count, uint32_t start) {
        NoteBones(reinterpret_cast<const uint8_t*>(x.m));
        return MayBeUnposed(count, start, 90000);
    };
    const bool before = asked(far1, 4143, 0), beforeOne = asked(one, 999, 3), farOne = asked(farStill, 4143, 0), still = asked(nearStill, 4321, 5) && LeftOut(4143, 0, 90000, false, play, eye);
    const bool after = asked(far1, 4143, 0), near1 = asked(by, 999, 3);
    MayBeUnposed(999, 3, 90000), MayBeUnposed(999, 3, 90000);
    const bool fourth = MayBeUnposed(999, 3, 90000);
    g_youAtSpot.store(false);  // (a known man's isn't asked late for the place's sake then)
    const bool late = MayBeUnposed(4143, 0, 90000), lateNext = MayBeUnposed(4143, 0, 90001), lateGone = MayBeUnposed(4143, 0, 90003);
    g_unposed.store(0);
    const bool off = asked(nearStill, 4143, 0);
    Report("u9", "the lift's attacker, all of it as skin.cpp asks", !a && !ar && !am && !b && !br && !bm && !c && !cr && !cm && s1 && s2 && s3 && said,
           "waiting elsewhere, posed as the space goes: %d of his draws left out, %d of his rifle's, %d of a comrade's; at the lift, posed 3 pictures before: %d, %d, %d; not drawn till then: %d, %d, %d; in the scene %d %d %d; told %d",
           a, ar, am, b, br, bm, c, cr, cm, s1, s2, s3, said);
    Report("u10", "which draws are asked about", !before && !beforeOne && !farOne && still && !after && near1 && !fourth && late && lateNext && !lateGone && !off,
           "45 and 40 m off, posed or not, %d %d %d %d; one not posed beside you %d, anyone %d, the fourth after the upload %d; one left out in this picture late %d, in the last %d, three before %d; the word off %d", before, beforeOne,
           farOne, after, still, near1, fourth, late, lateNext, lateGone, off);
}

// The lift's scene as the film of 2026-12-22 has it (k17day2rest_lift, f2915 to f2921), through scenefixes.h as skin.cpp calls it.
void RowSlide() {
    using namespace scenefixes;
    const float play[3] = {0.4f, 1.7f, 0.3f}, gone[3] = {0.6f, 7.4f, 0.9f};
    g_unposed.store(1);
    static uint32_t p = 60000;
    struct Seen {
        int man = 0, gun = 0, mate = 0, before = 0;
        bool scene = false, after = false;
    };
    // x, y, z: the lift's place (the player 3 m from it). waits: not posed in it till then. stands: posed 4 m before the player for so many pictures before he slides.
    const auto run = [&](float x, float y, float z, bool waits, int early, int stands, bool load) {
        const float eye[3] = {x - 3.0f, y + 1.65f, z + 0.3f};
        if (load)
            g_near = unposed::Neighbours{}, g_unposedState = unposed::State{};
        p += 500;
        Seen s;
        const float start[3] = {eye[0] - 80.0f, eye[1], eye[2]};  // (a load: he begins far from it)
        NotePicture(p, false, play, start);
        const auto draw = [&](const Bones& b, uint32_t count, uint32_t start, bool scripted, const float* arms) {
            NoteBones(reinterpret_cast<const uint8_t*>(b.m));
            return !(MayBeUnposed(count, start, p) && LeftOut(count, start, p, scripted, arms, eye));
        };
        const auto man = [&](const Bones& b, bool scripted, const float* arms) {
            return draw(b, 4143, 0, scripted, arms) + draw(b, 915, 4143, scripted, arms) + draw(b, 2055, 0, scripted, arms) + draw(b, 4428, 0, scripted, arms) + draw(b, 507, 0, scripted, arms);
        };
        const Bones still = Soldier(x, y, z, 40, 56, false), mate = Soldier(x - 6.5f, y, z + 1.0f, 0, 40, true);
        const int slide = 14, camera = 20;  // pictures from his coming into being to the lift, and to the camera
        for (int i = -120 - stands; i < camera; ++i, ++p) {
            const float* arms = i >= early ? gone : play;
            NotePicture(p, false, i > early ? gone : play, eye);
            s.mate += !draw(mate, 7777, 0, false, arms);
            if (i < 0) {
                if (waits)
                    s.man += man(still, false, arms);
                if (i >= -stands)
                    s.before += man(Soldier(eye[0] - 0.4f, y, eye[2] - 4.0f, 90, 56, true), false, arms);
                continue;
            }
            // 0.6 m to his left, 1.4 m ahead, 1.6 m ahead and to the right, the lift: along the corridor (-z), the lift to the right (+x).
            const float t = i >= slide ? 1.0f : static_cast<float>(i) / slide, half = t < 0.4f ? t / 0.4f : 1.0f, rest = t < 0.4f ? 0.0f : (t - 0.4f) / 0.6f;
            const float mx = (eye[0] - 0.45f + 0.35f * half) + (x - (eye[0] - 0.1f)) * rest, mz = (eye[2] - 0.4f - 1.0f * half) + (z - (eye[2] - 1.4f)) * rest;
            const Bones b = Soldier(mx, y, mz, 90.0f + 2.0f * i, 56, true);
            for (int e = 0; e < 2; ++e) {
                s.man += man(b, false, arms);
                if (i >= 4)
                    s.gun += draw(Soldier(mx + 0.3f, y + 0.4f, mz, 10, 20, true), 19314, 234, false, arms);
            }
        }
        NotePicture(p, true, gone, eye);
        const Bones scene = Soldier(x, y, z, 118, 56, true);
        s.scene = man(scene, true, gone) == 5;
        ++p;
        for (int i = 0; i < 200; ++i, ++p)
            NotePicture(p, true, gone, eye), man(scene, true, gone);
        // Play again, he lies there.
        NotePicture(p, false, play, eye);
        s.after = man(Soldier(x - 0.6f, y, z, 200, 56, true, 80), false, play) == 5;
        ++p;
        return s;
    };
    int man = 0, gun = 0, mate = 0, scenes = 0, afters = 0, runs = 0;
    logx::g_all.clear();
    for (int early = 1; early <= 4; ++early)
        for (int waits = 0; waits < 2; ++waits) {  // (each after a load; the second and later with the scene once come)
            const Seen s = run(-176.6f, 5.8f, 30.7f, waits != 0, early, 0, true);
            man += s.man, gun += s.gun, mate += s.mate, scenes += s.scene, afters += s.after, ++runs;
        }
    const bool quiet = logx::g_all.find("NOT left out") == std::string::npos;
    // Somebody dressed like him stood by for 200 pictures before: seen in play but for his first kComing pictures, none of him as the scene comes.
    const Seen by = run(-176.6f, 5.8f, 30.7f, true, 3, 200, true);
    // Elsewhere: he was there, he stays, and the log says so.
    logx::g_all.clear();
    const Seen other = run(300.0f, 5.0f, -40.0f, false, 3, 200, true);
    const bool told = logx::g_all.find("NOT left out") != std::string::npos;
    g_unposed.store(0);
    Report("u11", "the lift as filmed: he comes into being beside the player", !man && !gun && !mate && scenes == runs && afters == runs && quiet && !by.man && !by.gun && by.before == 5 * (200 - static_cast<int>(unposed::kComing)) && other.man > 0 && other.before == 5 * 200 && told,
           "%d runs: %d of his draws shown, %d of his rifle's, %d of a comrade's left out; in the scene %d, his body after it at once %d; the log quiet %d; one who had stood by: %d shown in play, %d as the scene came; elsewhere %d and %d, told %d",
           runs, man, gun, mate, scenes, afters, quiet, by.before, by.man, other.before, other.man, told);
}

// The metro's fight as filmed on 2026-12-22 (k24metrohands_metro, f2936 and f2937, and two films of build 47): a man dressed like the lift's attacker, seen in play for seconds, seizes
// the player as the scene comes. There his balaclava and scarf alone come by DrawIndexed, 16 draws an eye (the log: 432 of them drawn and 144 left out in the 18 pictures before the
// scene's camera), his jacket and trousers by DrawIndexedInstanced, never asked about there; his hand and his rifle are nobody's the rule knows.
void RowSeizes() {
    using namespace scenefixes;
    const float play[3] = {0.4f, 1.7f, 0.3f}, gone[3] = {0.6f, 7.4f, 0.9f}, eye[3] = {-60.2f, 4.45f, -168.9f};
    g_unposed.store(1);
    uint32_t p = 120000;
    int body = 0, head = 0, second = 0;
    float apart = 0.0f;
    bool said = false;
    // His head upright; his hand's first bone turned so many degrees away from it and his rifle's twice as many, over 60 in the 13th picture after the arms' space went. jacket: his
    // jacket sent as his head is, turned the other way, and the second eye's draws in another order.
    const auto run = [&](float hand, bool jacket) {
        g_near = unposed::Neighbours{}, g_unposedState = unposed::State{};
        g_spotSpent = false;
        p += 500;
        NotePicture(p - 1, false, play, eye);
        logx::g_all.clear();
        body = head = second = 0, apart = 0.0f;
        const auto draw = [&](const Bones& b, uint32_t count, uint32_t start, const float* arms) {
            NoteBones(reinterpret_cast<const uint8_t*>(b.m));
            return !(MayBeUnposed(count, start, p) && LeftOut(count, start, p, false, arms, eye));
        };
        for (int i = -200; i < 18; ++i, ++p) {
            const float* arms = i >= 0 ? gone : play;
            NotePicture(p, false, i > 0 ? gone : play, eye);
            const float t = i < -17 ? 0.0f : static_cast<float>(i + 17) / 34.0f, x = eye[0] - 0.8f, y = eye[1] - 1.65f, z = eye[2] - 0.3f;
            const Bones top = Soldier(x, y, z, 90, 8, true), arm = Soldier(x, y, z, 90, 30, true, hand * t), gun = Soldier(x, y, z, 90, 4, true, 2.0f * hand * t),
                        coat = Soldier(x, y, z, 90, 57, true, -2.0f * hand * t);
            float a[3], b[3];
            unposed::PlaceOf((jacket ? coat : top).m, a), unposed::PlaceOf(gun.m, b);
            apart = std::fmax(apart, std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2])));
            for (int e = 0; e < 2; ++e) {
                const auto his = [&] {
                    for (int k = 0; k < 8; ++k)
                        head += !draw(top, 4428, 0, arms) + !draw(top, 1110, 0, arms);
                };
                if (jacket && e)
                    draw(gun, 19314, 234, arms), body += !draw(coat, 4143, 0, arms), his(), draw(arm, 444, 0, arms);
                else
                    his(), body += jacket && !draw(coat, 4143, 0, arms), draw(arm, 444, 0, arms), draw(gun, 19314, 234, arms);
                body += LeftOutInstanced(4143, 0, p, false) + LeftOutInstanced(2055, 0, p, false);
                if (i >= 13)
                    second += !draw(Soldier(x, y, z - 3.5f, 40, 56, true), 4143, 0, arms);
            }
        }
        said = logx::g_all.find("balaclava put") != std::string::npos;
        NotePicture(p, true, gone, eye);  // (the scene's camera: the log's count)
        return !body && !head && !said && second == 10;
    };
    const bool filmed = run(34.0f, false);
    const int body1 = body, head1 = head, second1 = second, said1 = said;
    const float apart1 = apart;
    const size_t line = logx::g_all.rfind("NOT left out");
    const std::string count = line == std::string::npos ? std::string("none") : logx::g_all.substr(logx::g_all.rfind(';', line) + 2, line + 12 - logx::g_all.rfind(';', line) - 2);
    const bool widest = run(45.0f, true);
    g_unposed.store(0);
    Report("u13", "the metro's attacker, there before, seizes the player: all of him stays", filmed && widest && apart1 > 1.05f && apart1 < 1.3f && apart > 1.9f,
           "his head's place and his rifle's %.2f m apart at the most: left out %d draws of his body, %d of his head and scarf (named in the log %d; %s), %d of 10 of one put 3.5 m from him; "
           "with his jacket and %.2f m: %d, %d (%d), %d", apart1, body1, head1, said1, count.c_str(), second1, apart, body, head, said, second);
}

int Times(const std::string& text, const char* what);

// What's drawn right after a man who isn't posed yet, his bones still bound: his only if it's a mesh on bones (the layouts: the M67's own two, as learnt from the game; a
// picture's, a particle's, a fixed mesh's sent many at once with a whole number each).
void RowAfterHim() {
    const auto element = [](UINT index, DXGI_FORMAT format, UINT at, D3D11_INPUT_CLASSIFICATION by = D3D11_INPUT_PER_VERTEX_DATA) {
        return D3D11_INPUT_ELEMENT_DESC{"TEXCOORD", index, format, by == D3D11_INPUT_PER_VERTEX_DATA ? 0u : 1u, at, by, by == D3D11_INPUT_PER_VERTEX_DATA ? 0u : 1u};
    };
    const D3D11_INPUT_ELEMENT_DESC whole[] = {element(0, DXGI_FORMAT_R16G16B16A16_FLOAT, 0), element(1, DXGI_FORMAT_R8G8B8A8_UINT, 8), element(2, DXGI_FORMAT_R8G8B8A8_UNORM, 12),
                                              element(3, DXGI_FORMAT_R16G16B16A16_FLOAT, 16), element(4, DXGI_FORMAT_R16G16B16A16_FLOAT, 24), element(5, DXGI_FORMAT_R16G16_FLOAT, 32)};
    const D3D11_INPUT_ELEMENT_DESC picture[] = {element(0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0), element(1, DXGI_FORMAT_R32G32_FLOAT, 16)};
    const D3D11_INPUT_ELEMENT_DESC particle[] = {element(0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0), element(1, DXGI_FORMAT_R8G8B8A8_UNORM, 16), element(2, DXGI_FORMAT_R32G32B32A32_FLOAT, 20)};
    const D3D11_INPUT_ELEMENT_DESC many[] = {element(0, DXGI_FORMAT_R16G16B16A16_FLOAT, 0), element(1, DXGI_FORMAT_R16G16_FLOAT, 8),
                                             element(2, DXGI_FORMAT_R8G8B8A8_UINT, 0, D3D11_INPUT_PER_INSTANCE_DATA)};
    const bool bones = bonelayout::OnBones(whole, 6) && bonelayout::OnBones(whole, 3) && !bonelayout::OnBones(picture, 2) && !bonelayout::OnBones(particle, 3) && !bonelayout::OnBones(many, 3) &&
                       !bonelayout::OnBones(nullptr, 3);
    // His visor's glass, his rifle, a small part of him: his; a picture's six, a particle's hundreds: not; a layout the mod never saw made: by the number alone.
    const bool his = !bonelayout::Else(1422, 1) && !bonelayout::Else(19314, 1) && !bonelayout::Else(30, 1) && !bonelayout::Else(42, -1);
    const bool others = bonelayout::Else(6, 0) && bonelayout::Else(6, -1) && bonelayout::Else(3, 1) && bonelayout::Else(600, 0);
    // The rule itself takes whatever it's asked about with those bones: the smoke's six right after him, too (why it's asked no more).
    using namespace scenefixes;
    const float play[3] = {0.4f, 1.7f, 0.3f}, at[3] = {-182.0f, 7.45f, 36.0f};
    g_unposed.store(1);
    uint32_t p = 97000;
    int body = 0, smoke = 0;
    for (int i = 0; i < 20; ++i, ++p) {
        NotePicture(p, false, play, at);
        const Bones man = Soldier(-176.6f, 5.8f, 30.7f, 60, 56, false);
        NoteBones(reinterpret_cast<const uint8_t*>(man.m));
        body += MayBeUnposed(4143, 0, p) && LeftOut(4143, 0, p, false, play, at);
        smoke += MayBeUnposed(6, 0, p) && LeftOut(6, 0, p, false, play, at);
    }
    g_unposed.store(0);
    const std::string skin = ReadText("src\\skin.cpp"), made = ReadText("src\\shaders.cpp");
    const bool here = skin.empty() || made.empty() || (Times(skin, "if (!unposed::KnownOf(count, start) && bonelayout::Else(count, bonelayout::Bound(ctx)))\n        return false;") == 1 &&
                                                       Times(made, "bonelayout::Mark(*out, elements, count);") == 1);
    Report("u14", "what's drawn right after a man not posed yet isn't his: the smoke laid over the picture stays", bones && his && others && body == 20 && smoke > 0 && here,
           "layouts told apart %d, his own kept his %d, others' never his %d; the waiting man left out in %d of 20 pictures, the six indexes after him would be in %d; asked of the layout %d", bones, his, others, body, smoke, here);
}

void RowLate() {
    using namespace scenefixes;
    const float play[3] = {0.4f, 1.7f, 0.3f}, gone[3] = {0.6f, 7.4f, 0.9f}, at[3] = {-179.6f, 7.45f, 31.0f}, off[3] = {-150.0f, 7.45f, 80.0f};
    g_unposed.store(1);
    uint32_t p = 95000;
    const auto look = [&](const float* eye, const float* arms, bool scripted) {
        NotePicture(p, scripted, arms, eye);
        const Bones man = Soldier(eye[0] + 0.4f, 5.8f, eye[2] - 1.4f, 60, 56, true);
        NoteBones(reinterpret_cast<const uint8_t*>(man.m));
        int late = 0;
        for (int i = 0; i < 9; ++i)
            late += MayBeUnposed(4143, 0, p) && i >= 3;
        const bool other = MayBeUnposed(999, 3, p), sent = LeftOutInstanced(4143, 0, p, scripted), thing = LeftOutInstanced(999, 3, p, scripted);
        ++p;
        return (late == 6 ? 1 : late ? 100 : 0) + (sent ? 10 : 0) + (other || thing ? 1000 : 0);
    };
    NotePicture(p++, false, play, off);
    const int away = look(off, play, false), awayGone = look(off, gone, false);
    p += 200;
    const int before = look(at, play, false), going = look(at, gone, false), camera = look(at, gone, true), after = look(at, play, false);
    p += 200;
    NotePicture(p++, false, play, off);
    const int again = look(at, gone, false);
    g_unposed.store(0);
    Report("u12", "at the lift: his late draws asked about, his instanced ones left out as the scene comes", away == 0 && awayGone == 0 && before == 1 && going == 11 && camera == 0 && after == 0 && again == 11,
           "elsewhere %d, %d; at the lift %d, the arms' space gone %d, the camera's %d, after it %d; another load %d (1 asked late, 10 the instanced left out)", away, awayGone, before, going, camera, after, again);
}

void RowNewcomer() {
    using unposed::Newcomer;
    unposed::Neighbours n;
    unposed::Coming none, out;
    bool first = false;
    struct At {
        float p[3];
        operator const float*() const { return p; }
    };
    const auto at = [](float x, float z) { return At{{x, 1.0f, z}}; };
    int wrong = 0, left = 0, firsts = 0;
    uint32_t p = 1000;
    // Play: a comrade walking by, 2 cm a picture, and a chair.
    float x = 2.0f;
    for (; p < 1100; ++p, x += 0.02f)
        wrong += Newcomer(n, at(x, 1.0f), p, none, first) + Newcomer(n, at(-2.0f, 2.0f), p, none, first);
    // The arms' space goes; the man, his rifle a metre and more off, both eyes; the next picture he's gone, an arm at the other side for six.
    out.open = true, out.from = p;
    for (int i = 0; i < 7; ++i, ++p, x += 0.02f) {
        for (int e = 0; e < 2; ++e) {
            wrong += Newcomer(n, at(x, 1.0f), p, out, first) + Newcomer(n, at(-2.0f, 2.0f), p, out, first);
            if (i == 0) {
                left += Newcomer(n, at(0.0f, -3.0f), p, out, first), firsts += first;
                left += Newcomer(n, at(0.3f, -4.2f), p, out, first), firsts += first;
            } else {
                left += Newcomer(n, at(4.0f, -0.5f), p, out, first), firsts += first;
            }
        }
    }
    const bool all = left == 16 && firsts == 3;
    // The camera's there: the scene's own man drawn.
    out.open = false;
    wrong += Newcomer(n, at(4.0f, -0.5f), p, out, first);
    // Another time: he's drawn in the picture before the space goes, and in the very one for the first eye: that picture is left whole, the next without him.
    unposed::Neighbours m;
    const int before = wrong;
    wrong += Newcomer(m, at(0.0f, -3.0f), 2000, none, first);
    wrong += Newcomer(m, at(0.0f, -3.0f), 2001, none, first);
    out.open = true, out.from = 2001;
    wrong += Newcomer(m, at(0.0f, -3.0f), 2001, out, first);
    const bool then = Newcomer(m, at(0.0f, -3.0f), 2002, out, first);
    // Never longer than kComing.
    int kept = 0;
    for (uint32_t q = 2003; q < 2100; ++q)
        kept += Newcomer(m, at(0.0f, -3.0f), q, out, first);
    const float eye[3] = {-180.0f, 6.7f, 30.0f};
    const Bones b = Soldier(-178.0f, 5, 28, 40, 40, true), off = Soldier(-170.0f, 5, 28, 40, 40, true);
    float place[3], other[3];
    unposed::PlaceOf(b.m, place), unposed::PlaceOf(off.m, other);
    const bool beside = unposed::Beside(place, eye) && !unposed::Beside(other, eye);
    Report("u6", "whoever is put near the player as a scene comes", !wrong && all && then && kept == static_cast<int>(unposed::kComing) - 2 && beside,
           "the man, his rifle and the arm left out %d of 16 draws, %d told; others wrongly %d (%d after); one already shown in the picture stays in it, gone in the next %d; given up after %d more", left, firsts, wrong, wrong - before, then, kept);
}

void RowComing() {
    const float eye[3] = {100.4f, 6.7f, -31.0f};
    const auto hides = [&](const Bones& b, const float* e, bool coming, int level = 1) {
        unposed::State s;
        return unposed::Judge(s, unposed::LookAt(b.m), DrawOf(4321, 0, 50, e, coming, level)).hide;
    };
    const Bones there = Soldier(100, 5, -30, 40, 40, false);
    const bool yes = hides(there, eye, true), play = hides(there, eye, false), blind = hides(there, nullptr, true), away = hides(Soldier(109, 5, -30, 40, 40, false), eye, true),
               over = hides(Soldier(100, 8, -30, 40, 40, false), eye, true), under = hides(Soldier(100, 1, -30, 40, 40, false), eye, true),
               lying = hides(Soldier(100, 5, -30, 40, 40, false, 80), eye, true), few = hides(Soldier(100, 5, -30, 40, 12, false), eye, true),
               posed = hides(Soldier(100, 5, -30, 40, 40, true), eye, true);
    Report("u4", "anyone as a scene comes", yes && !play && !blind && !away && !over && !under && !lying && !few && !posed,
           "standing near %d; in play %d, the eye not known %d, 9 m off %d, over the head %d, a floor under %d, lying %d, 12 bones %d, posed %d", yes, play, blind, away, over, under, lying, few, posed);
}

void RowMany() {
    const float eye[3] = {0, 1.7f, 0};
    unposed::State s;
    int wrong = 0;
    for (uint32_t p = 1; p <= 5; ++p)
        for (int i = 0; i < unposed::kMen; ++i)
            wrong += !unposed::Judge(s, unposed::LookAt(Soldier(0.5f * i, 0, 1, 10.0f * i, 30, false).m), DrawOf(77 + i, 0, p, eye, true)).hide;
    for (int i = 0; i < 40; ++i)  // (more than it keeps: no harm, the one longest ago forgotten)
        unposed::Judge(s, unposed::LookAt(Soldier(0.1f * i, 0, 2, 5.0f * i, 30, false).m), DrawOf(77, 0, 6, eye, true));
    const Bones posed = Soldier(100, 5, -30, 40, 40, true);
    int alike = 0;
    const auto from = std::chrono::steady_clock::now();
    constexpr int kTimes = 200000;
    for (int i = 0; i < kTimes; ++i)
        alike += unposed::LookAt(posed.m).alike;
    const double ns = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - from).count() / kTimes;
    Report("u5", "eight at once, and what a posed one costs", wrong == 0 && alike == kTimes && ns < 1000.0, "%d wrong; %.0f ns an upload (600 a picture: %.3f ms)", wrong, ns, ns * 600 * 1e-6);
}

void RowMenu() {
    // B held 1.7 s at 72 pictures a second, let go for a while: what the hold did.
    struct Hold {
        int presses = 0, releases = 0;
        pausemenu::Why why = pausemenu::Why::kNone;
    };
    const auto hold = [](bool word, bool scene, bool live, bool awaited, bool fight, bool front = true, bool modifier = false, bool prompt = false, int holds = 1) {
        pausemenu::State s;
        Hold h;
        unsigned long long now = 1000;
        for (int k = 0; k < holds; ++k)
            for (int i = 0; i < 180; ++i, now += 14) {
                pausemenu::In in;
                in.nowMs = now;
                in.b = i < 122;
                in.front = front, in.scene = scene, in.modifier = modifier, in.prompt = prompt;
                in.quickTime = live || awaited || fight;
                scenemenu::Allow(in, word, awaited, fight);
                const pausemenu::Out o = pausemenu::Step(s, in);
                h.presses += o.press, h.releases += o.release;
                if (o.refused != pausemenu::Why::kNone)
                    h.why = o.refused;
            }
        return h;
    };
    using pausemenu::Why;
    const bool before = hold(false, true, false, false, false).why == Why::kScene && hold(false, true, true, false, false).why == Why::kQuickTime;
    const Hold open = hold(true, true, false, false, false, true, false, false, 2), left = hold(true, true, true, false, false);
    const bool opens = open.presses == 2 && open.releases == 2 && left.presses == 1;
    const bool kept = hold(true, true, false, true, false).why == Why::kQuickTime && hold(true, true, false, false, true).why == Why::kQuickTime &&
                      hold(true, true, false, false, false, false).why == Why::kBehind && hold(true, true, false, false, false, true, true).why == Why::kModifier &&
                      hold(true, true, false, false, false, true, false, true).why == Why::kPrompt;
    // A key the grips never press, and a frame not read (qtewatch.h's own frame): awaited all the same.
    qtewatch::Frame launcher, unread, quiet;
    launcher.await = qte::kKeyLeftMouse;
    qtewatch::Bar(launcher, qte::kKeyLeftMouse);
    unread.unknown = true;
    quiet.live = 6;  // (Comrades' corridor: six left live, nothing awaited)
    const bool barred = launcher.await == 0 && scenemenu::Awaited(launcher, qte::kKeysV2) && scenemenu::Awaited(unread, qte::kKeysV2) && !scenemenu::Awaited(quiet, qte::kKeysV2) &&
                        hold(true, true, true, scenemenu::Awaited(launcher, qte::kKeysV2), false).why == Why::kQuickTime;
    bool play = true;
    for (int m = 0; m < 8; ++m) {
        const Hold a = hold(false, false, m & 1, m & 2, m & 4), b = hold(true, false, m & 1, m & 2, m & 4);
        play = play && a.presses == b.presses && a.why == b.why && a.presses == (m ? 0 : 1);
    }
    Report("n1", "B held in a scripted scene", before && opens && kept && barred && play, "without the word refused as before %s; with it opened and closed again %s; refused for a key awaited, a fight, the window behind, Ctrl, a prompt %s, for a key the grips never press and a frame not read %s; in play the same %s",
           before ? "yes" : "NO", opens ? "yes" : "NO", kept ? "yes" : "NO", barred ? "yes" : "NO", play ? "yes" : "NO");
}

int Times(const std::string& text, const char* what) {
    int n = 0;
    for (size_t at = text.find(what); at != std::string::npos; at = text.find(what, at + 1))
        ++n;
    return n;
}

void RowWiring() {
    const char* what = "the wiring in src\\skin.cpp, src\\effects.cpp and src\\input.cpp";
    const std::string skin = ReadText("src\\skin.cpp"), input = ReadText("src\\input.cpp"), effects = ReadText("src\\effects.cpp");
    if (skin.empty() || input.empty() || skin.find("scenefixes.h") == std::string::npos) {
        std::printf("%-4s %-5s %s | %s\n", "w1", "SKIP", what, "the sources aren't here, or are without it (run from the project's folder or a lane's)");
        ++g_skipped;
        return;
    }
    // (Only this lane's own hooks and what they must come before or after, by the calls' names: never a neighbour's whole line.)
    const size_t reader = skin.find("void ReadWeaponSelection() {"), words = skin.find("if (sceneWords.Read(line))", reader), trace = skin.find("\"bodytrace\"", reader),
                 hold = skin.find("\"xhold\"", reader);
    const bool first = reader != std::string::npos && words != std::string::npos && words < trace && words < hold;
    const size_t latched = skin.find("camera::BodyTurns(l.builds"), bring = skin.find("scenefixes::BringMask(l.builds, l.count, frame);"), note = skin.find("scenefixes::NoteMaskCamera("),
                 shift = skin.find("viewturn::ShiftPerView(", note);
    const bool mask = latched != std::string::npos && bring != std::string::npos && bring > latched && note != std::string::npos && shift != std::string::npos && Times(skin, "NoNearCut nearMask(ctx, MaskArmsUncut(ctx, dimaDraw));") == 1 && Times(skin, "maskscene::IsMask(count, start) && skin::DrawMask(which, ctx") == 1 &&
                      Times(effects, "maskscene::IsMask(count, start) &&") == 2 && Times(effects, "skin::DrawMask(0, c") == 1 && Times(effects, "skin::DrawMask(1, c") == 1;
    const size_t bones = skin.find("scenefixes::NoteBones(data);"), out = skin.find("UnposedLeftOut(ctx, count, start))\n        return;"), draws = skin.find("effects::NoteDrawIndexed(ctx");
    const size_t run = skin.find("void NoteScriptedRun(int run) {"), ended = skin.find("scenefixes::EndMask(", run), picture = skin.find("scenefixes::NotePicture(", run), gate = skin.find("return;", run);
    const bool ends = run != std::string::npos && ended < gate && picture < gate && skin.find("if (brought & 4)") != std::string::npos && skin.find("if ((brought & 8) ||") != std::string::npos;
    const bool man = ends && bones != std::string::npos && out != std::string::npos && out < draws && Times(effects, "tankrun::Hide(c, count, start) || skin::UnposedInstanced(count, start))") == 2;
    const size_t scene = input.find("in.scene = g_qteCutscene"), allow = input.find("scenefixes::MenuInScene(in, g_sceneKeyNow"), step = input.find("pausemenu::Step(g_pause, in)");
    const bool menu = scene != std::string::npos && scene < allow && allow < step && Times(input, "g_sceneKeyNow = scenemenu::Awaited(awaited, qte::kKeysV2);") == 1;
    const std::string readme = ReadText("README.md");
    if (scenemenu::kOnByDefault && readme.find("a prompt or a cutscene") != std::string::npos)
        std::printf("NOTE README.md still says B held does nothing in a cutscene, and scenemenu is on without a line: change it\n");
    Report("w1", what, first && mask && man && menu && Times(skin, "sceneWords.Done();") == 1,
           "the words before any other %d; the mask %d, the unposed %d, the menu %d; without a line maskscene %d, unposed %d, scenemenu %d", first, mask, man, menu, maskscene::kOnByDefault, unposed::kDefault,
           scenemenu::kOnByDefault);
}

}  // namespace

int main() {
    RowWanted();
    RowView();
    RowPictures();
    RowWait();
    RowDepth();
    RowWhose();
    RowEase();
    RowOff();
    RowLook();
    RowKnown();
    RowCar();
    RowWaits();
    RowNewcomer();
    RowSpot();
    RowSlide();
    RowSeizes();
    RowLate();
    RowAfterHim();
    RowWhole();
    RowElsewhere();
    RowOneAnswer();
    RowComing();
    RowMany();
    RowMenu();
    RowWiring();
    std::printf("%d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed;
}
