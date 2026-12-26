// The grip icon without the game (src/gripicon.h the rules, src/gripiconart.h the picture, src/gripicondraw.cpp the drawing itself on Windows' software device):
//   g1  weapon.txt's "gripicon" and "gripiconlog", taken out of the text; no line: on
//   g2  which prompts of the world are the mod's, the grip's or the trigger's, once or held; the quick-time clip's texts, once, hold or tap
//   g3  a prompt comes, stays while the game asks for it, goes when it doesn't; the hold's ring; one at a time: from 2 m on, as it's looked at, the nearest to the
//       middle of the view, none with a quick-time event up; none over a gun on the ground ("gunsign")
//   g4  a quick-time event: there from its first picture and whole within 60 ms; one key after another with no blink and a dark grip between; the flash at its
//       end; a tap's beat 3 to 4 a second, a tap that counts brighter
//   g5  the scripted moments with one key and no clip: up only while awaited there, a repeated one becomes a tap, a trigger left live goes
//   g6  its place and size: faces the eyes, upright, its true distance, never under 2.2 degrees across; before the eyes for a quick-time event
//   g7  each eye's own picture: a point of the world where that eye's camera has it, an off-centre window too
//   g8  the real drawing: both eyes, sharp at 2, 3, 5 and 10 degrees on dark, bright and green, its parts lit and moved as the rules say; its words read on a
//       bright wall as on a dark one (4.5 to 1), the dark ground's picture as it was; a prompt's words its own as long as it is there
//   g9  the player's hands over it (24/8 and 32/8 depth); a depth that can't be read refused
//   g10 the game's own state put back as it was; nothing drawn, not a byte changed, with nothing to show
//   g11 real grip taps through src/qte.h's own step: slow and fast, either hand, both in turn, held: how many the game's count of ten gets
//   g12 the wiring; every call behind its flag
//   g13 the game's table of words where its translator asks it, in both builds (build\bf3_mem.exe, build\bf3_mem_20261210_update.exe; SKIP without)
//   g14 what the drawing costs on this PC's graphics card (said, not judged by itself but against 0.1 ms; SKIP without one)
// Usage: gripicontest [folder of the images]        (from the project folder)
//        gripicontest pictures FOLDER               writes what it draws there as PNG files, to be looked at

#include <windows.h>
#include <d3d11_1.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../src/finale.h"
#include "../src/gripicon.h"
#include "../src/gripiconart.h"
#include "../src/gripicondraw.h"
#include "../src/qte.h"

namespace {

using namespace gripicon;
namespace art = gripiconart;

int g_failed = 0, g_counted = 0, g_skipped = 0;
std::string g_folder;  // for the pictures ("" none)

void Report(const char* id, const char* what, bool ok, const char* fmt, ...) {
    char line[700];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(line, sizeof(line), fmt, args);
    va_end(args);
    std::printf("%-4s%s  %s: %s\n", id, ok ? "ok  " : "FAIL", what, line);
    ++g_counted;
    g_failed += !ok;
}
void Skip(const char* id, const char* what) {
    std::printf("%-4sSKIP  %s\n", id, what);
    ++g_skipped;
}
bool Read(const std::string& path, std::vector<uint8_t>& out) {
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "rb") != 0 || !f)
        return false;
    std::fseek(f, 0, SEEK_END);
    const long size = std::ftell(f);
    std::fseek(f, 0, SEEK_SET);
    out.resize(size > 0 ? static_cast<size_t>(size) : 0);
    const bool ok = !out.empty() && std::fread(out.data(), 1, out.size(), f) == out.size();
    std::fclose(f);
    return ok;
}

// ---- g1 ----
void WordsOfText() {
    const auto taken = [](const char* text, Settings& s) {
        std::string t = text;
        t.push_back(0);
        s = TakeLines(t.data());
        t.pop_back();
        return t;
    };
    Settings s;
    int wrong = 0;
    const struct {
        const char* text;
        int mode;
        float size;
        bool log, guns;
    } rows[] = {{"", kOnByDefault, 1.0f, false},
                {"gunsign 1\r\ngripicon 2", 2, 1.0f, false, true},
                {"gunsign 0", 2, 1.0f, false, false},
                {"gripicon 0", 0, 1.0f, false},
                {"gripicon 1", 1, 1.0f, false},
                {"gripicon 2 1.3\r\nfire 1", 2, 1.3f, false},
                {"gripicon", kOnByDefault, 1.0f, false},
                {"gripicon 2 9", 2, 2.0f, false},
                {"gripicon 2 nan", 2, 1.0f, false},
                {"gripicon 0\ngripicon 2", 2, 1.0f, false},
                {"gripiconlog 1", kOnByDefault, 1.0f, true},
                {"gripicon 0\ngripiconlog 1\ngripiconlog 0", 0, 1.0f, false},
                {"mygripicon 0\ngripicons 0", kOnByDefault, 1.0f, false}};
    for (const auto& r : rows) {
        taken(r.text, s);
        wrong += s.mode != r.mode || s.size != r.size || s.log != r.log || s.guns != r.guns;
    }
    const std::string left = taken("fire 1\ngripicon 2 1.1\r\ngrip 3", s);
    const bool out = left.find("gripicon") == std::string::npos && left.find("fire 1\n") == 0 && left.find("grip 3") != std::string::npos;
    s = TakeLines(nullptr);
    Report("g1", "weapon.txt's words", wrong == 0 && out && s.mode == 2 && kOnByDefault == 2 && !s.guns, "%d of %d wrong, its line %s, with no file it is %s, none over guns", wrong,
           static_cast<int>(std::size(rows)), out ? "taken out, the others left" : "NOT AS IT SHOULD BE", s.mode ? "on" : "OFF");
}

// ---- g2 ----
void Which() {
    namespace gp = gripprompts;
    gp::Answers all;
    all.on = all.quickTime = all.use = all.guns = all.tap = true;
    const uint32_t nothing = 0;
    const auto tag = [](uint32_t icon, int action, int kind = 0, float radius = 2.0f) {
        gp::Tag t;
        t.icon = icon, t.action = action, t.kind = kind, t.radius = radius;
        return t;
    };
    int wrong = 0;
    const auto want = [&](const gp::Tag& t, const gp::Answers& a, bool hold, bool jump, bool take, Button b, Kind k) {
        gp::Tag as = t;
        as.hold = hold;
        const Asked q = OnTag(as, a, hold, jump);
        const bool ok = q.take == take && (!take || (q.button == b && q.kind == k));
        if (!ok)
            std::printf("    kind 0x%02X action %d hold %d: take %d button %d kind %d\n", t.icon, t.action, hold, q.take, static_cast<int>(q.button), static_cast<int>(q.kind));
        wrong += !ok;
    };
    want(tag(0x79, 35), all, false, false, true, Button::kGrip, Kind::kOnce);        // the garage door, a breach
    want(tag(0x79, 15), all, false, false, true, Button::kGrip, Kind::kOnce);        // the AT4
    want(tag(0x79, 7), all, false, false, true, Button::kTrigger, Kind::kOnce);      // the knife's stab, the train's FIRE
    want(tag(0x54, -1), all, true, false, true, Button::kGrip, Kind::kOnce);         // a gun on the ground: the hold is the button's, a hand takes it at the squeeze
    want(tag(0x63, -1), all, true, false, true, Button::kGrip, Kind::kOnce);
    want(tag(0x79, 35), all, true, false, false, Button::kGrip, Kind::kHold);        // a use point's own hold: no grip answers it, the game's own
    want(tag(0x09, -1), all, false, false, true, Button::kGrip, Kind::kOnce);        // a vehicle's way in
    want(tag(0x79, 12), all, false, false, false, Button::kGrip, Kind::kOnce);       // TO CLIMB: the right stick's click, not the grips'
    want(tag(0x79, 12), all, false, true, true, Button::kGrip, Kind::kOnce);         // the window at the train's: the grips answer it ("jumpgrips")
    want(tag(0x79, 41), all, false, false, false, Button::kGrip, Kind::kOnce);       // TO PRONE
    want(tag(0x11, 35), all, false, false, false, Button::kGrip, Kind::kOnce);       // no prompt of these
    want(tag(0x79, 35), gp::Unpack(nothing), false, true, false, Button::kGrip, Kind::kOnce);
    gp::Answers noGuns = all;
    noGuns.guns = false;
    want(tag(0x54, -1), noGuns, true, false, false, Button::kGrip, Kind::kHold);     // guns not by hand: the game's own
    int texts = 0;
    for (const char* key : {"EIAQuicktimeDown", "EIAQuicktimeRight", "EIAQuicktimeRightStick", "EIAQuicktimeRightButton", "EIAQuicktimeRightTrigger", "EIAQuicktimeLeftTrigger"}) {
        const struct {
            const char* state;
            QteState is;
            Kind kind;
        } states[] = {{"start", QteState::kStart, Kind::kOnce}, {"mash", QteState::kMash, Kind::kTap}, {"hold", QteState::kHold, Kind::kHold},
                      {"success", QteState::kSuccess, Kind::kOnce}, {"fail", QteState::kFail, Kind::kOnce}};
        for (const auto& st : states) {
            const std::string text = std::string(key) + ";" + st.state;
            wrong += StateOf(text.c_str()) != st.is || (st.is < QteState::kSuccess && KindOf(st.is) != st.kind) || !gp::OnQte(text.c_str(), all).grip;
            ++texts;
        }
    }
    for (const char* none : {"Reset", "", "EIAQuicktimeDown", "EIAQuicktimeDown;starts"})
        wrong += StateOf(none) != QteState::kNone;
    wrong += StateOf(nullptr) != QteState::kNone;
    wrong += !IsPath("Weapons/M416/M416") || !IsPath("weapons\\ak74m\\u_ak74m") || IsPath("TO PICK UP") || IsPath("M416") || IsPath("OPEN / CLOSE") || IsPath("") || IsPath(nullptr);
    // SPACE with nothing of the grips' awaited is play's own Jump (the jump onto the train): never [GRIP]. Every other key's is a quick-time event's.
    wrong += GripsOwn("EIAQuicktimeDown;start", false) || !GripsOwn("EIAQuicktimeDown;start", true) || !GripsOwn("EIAQuicktimeRight;start", false) ||
             !GripsOwn("EIAQuicktimeRightTrigger;start", false) || !GripsOwn("EIAQuicktimeRightStick;mash", false);
    // The words: each label is one the picture has letters for, and never the game's own HOLD beside it (its tag isn't drawn at all).
    wrong += !OverGun(0x54) || !OverGun(0x63) || OverGun(0x79) || OverGun(0x09);
    wrong += !Laid("ID_P_WNAME_Javelin") || !Laid("ID_P_WNAME_SMAW") || Laid("ID_P_WNAME_RPG7") || Laid("ID_P_WNAME_M416") || Laid("") || Laid(nullptr);
    int letters = 0;
    for (int i = 0; i < kLabels; ++i)
        letters += art::Drawable(LabelText(i));
    Report("g2", "which prompts are the mod's, and their kinds", wrong == 0 && letters == kLabels, "%d wrong of 12 prompts and %d texts; %d of %d labels with letters of their own", wrong, texts,
           letters, kLabels);
}

// ---- g3 ----
// A camera at a place, turned by yaw, pitch and roll (radians): rows right, up, back.
Camera Eyes(float yaw = 0.0f, float pitch = 0.0f, float roll = 0.0f, float fov = 82.2f) {
    Camera c;
    const float cy = std::cos(yaw), sy = std::sin(yaw), cp = std::cos(pitch), sp = std::sin(pitch), cr = std::cos(roll), sr = std::sin(roll);
    const float right[3] = {cy, 0, sy}, back[3] = {-sy * cp, -sp, cy * cp};
    float up[3];
    Cross(back, right, up);
    for (int i = 0; i < 3; ++i) {
        c.rows[i] = right[i] * cr + up[i] * sr;
        c.rows[3 + i] = up[i] * cr - right[i] * sr;
        c.rows[6 + i] = back[i];
    }
    c.eye[0] = 100.0f, c.eye[1] = 1.7f, c.eye[2] = -40.0f;
    c.fov = fov * kDegree, c.aspect = 1.0f;
    c.along[0] = -0.032f, c.along[1] = 0.032f;
    return c;
}
void Ahead(const Camera& c, float right, float up, float forward, float (&at)[3]) {
    for (int i = 0; i < 3; ++i)
        at[i] = c.eye[i] + c.rows[i] * right + c.rows[3 + i] * up - c.rows[6 + i] * forward;
}
// Which one shows: walked up to, looked away from, two at once, a quick-time event over them.
void OneAtATime() {
    int wrong = 0;
    double t = 10.0;
    uint32_t picture = 1;
    Prompts all;
    const uint32_t door[3] = {0x1000, 1, 0x79}, body[3] = {0x2000, 2, 0x79}, car[3] = {0x3000, 3, 0x09};
    int most = 0;  // shown at the same time, ever
    const auto run = [&](const Camera& c, double seconds, float doorAt, float doorSide, float bodyAt, float bodySide, bool event = false, float carAt = 0.0f) {
        for (const double end = t + seconds; t < end; t += 1.0 / 72, ++picture) {
            if (doorAt > 0.0f) {
                Prompt* p = all.Ask(door, t, picture);
                Ahead(Eyes(), doorSide, -0.5f, doorAt, p->at), p->ranged = true;
            }
            if (bodyAt > 0.0f) {
                Prompt* p = all.Ask(body, t, picture);
                Ahead(Eyes(), bodySide, -0.8f, bodyAt, p->at), p->ranged = true;
            }
            if (carAt > 0.0f)
                Ahead(Eyes(), 0, 0, carAt, all.Ask(car, t, picture)->at);
            all.Step(t, picture);
            all.Settle(c, t, event);
            int now = 0;
            for (const Prompt& p : all.at)
                now += p.used && p.show > 0.0f;
            most = (std::max)(most, now);
        }
    };
    const auto shown = [&](const uint32_t (&key)[3]) {
        for (const Prompt& p : all.at)
            if (p.used && std::memcmp(p.key, key, sizeof(key)) == 0)
                return p.show;
        return -1.0f;
    };
    const Camera ahead = Eyes();
    run(ahead, 1.0, 3.0f, 0, 0, 0);
    const float far_ = shown(door);
    run(ahead, 0.5, 1.9f, 0, 0, 0);
    const float near_ = shown(door);
    run(ahead, 0.5, 2.2f, 0, 0, 0);  // (a step back: it doesn't flicker at the line)
    const float still = shown(door);
    run(ahead, 0.5, 2.5f, 0, 0, 0);
    const float back = shown(door);
    run(ahead, 5.0, 2.5f, 0, 0, 0);  // (he can't get nearer: it shows where it is all the same)
    const float waited = shown(door);
    wrong += far_ != 0.0f || near_ != 1.0f || still != 1.0f || back != 0.0f || waited != 1.0f;
    run(Eyes(1.0f), 0.5, 1.5f, 0, 0, 0);
    const float away = shown(door);
    run(ahead, 0.5, 1.5f, 0, 0, 0);
    const float again = shown(door);
    wrong += away != 0.0f || again != 1.0f;
    run(ahead, 0.5, 1.5f, -0.1f, 1.5f, 0.12f);  // a body to search beside it: the one up stays, though a little further from the middle ...
    wrong += shown(door) != 1.0f || shown(body) != 0.0f;
    run(Eyes(0.42f), 0.6, 1.5f, -0.1f, 1.5f, 0.9f);  // ... till he looks at the other
    wrong += shown(door) != 0.0f || shown(body) != 1.0f;
    run(ahead, 1.0 / 72, 1.5f, 0, 0, 0, true);
    wrong += shown(door) != 0.0f || shown(body) > 0.0f;
    run(ahead, 0.5, 0.55f, 0, 0, 0);  // at the door, looking straight on: its handle 42 degrees under the eyes, its sign still up
    const float handle = shown(door);
    run(ahead, 1.0, 0, 0, 0.75f, 0);  // a body at his feet
    const float feet = shown(body);
    run(Eyes(0.0f, -1.3f), 0.5, 0, 0, 0.75f, 0);  // ... looked down at
    const float down = shown(body);
    run(Eyes(1.6f), 0.5, 0.55f, 0, 0, 0);  // turned a quarter away at arm's length: gone
    wrong += handle != 1.0f || feet != 1.0f || down != 1.0f || shown(door) != 0.0f;
    // The wire's box looked straight at from 0.45 m, its prompt 44 degrees aside: there; from 1.25 m such a turn is a turn away; 60 degrees is one from anywhere.
    const auto turned = [](float yaw, float metres) {
        Prompts q;
        for (int i = 1; i <= 40; ++i) {
            Prompt* p = q.Ask({7, 7, 0x79}, i / 72.0, i);
            Ahead(Eyes(), 0, 0, metres, p->at), p->ranged = true;
            q.Step(i / 72.0, i), q.Settle(Eyes(yaw), i / 72.0, false);
        }
        return q.at[0].show;
    };
    wrong += turned(0.768f, 0.45f) != 1.0f || turned(-0.768f, 0.45f) != 1.0f || turned(0.768f, 1.25f) != 0.0f || turned(1.05f, 0.45f) != 0.0f || turned(0.5f, 1.9f) != 1.0f;
    wrong += std::fabs(FacingAt(1.0f) - 30.0f) > 0.01f || std::fabs(FacingAt(0.3f) - 50.0f) > 0.01f || !(FacingAt(0.7f) > 34.0f) || FacingAt(0.0f) != kFacingNear;
    run(ahead, 0.5, 0, 0, 0, 0, false, 4.0f);  // a vehicle's place may be its middle
    const float jeep = shown(car);
    wrong += jeep != 1.0f;
    Report("g3", "one at a time, near, as it's looked at", wrong == 0 && most == 1, "%d wrong; at 3 m %.0f, at 1.9 m %.0f, back at 2.2 m %.0f, at 2.5 m %.0f, there 5 s %.0f; looked away from %.0f, back %.0f; "
           "a handle under straight eyes %.0f, a body at his feet %.0f, looked down at %.0f; a vehicle's at 4 m %.0f; %d at once at the most", wrong, far_, near_, still, back, waited, away, again,
           handle, feet, down, jeep, most);
}

void Comes() {
    Prompts all;
    const uint32_t door[3] = {0x1000, 1, 0x79}, gun[3] = {0x2000, 2, 0x54};
    double t = 10.0;
    uint32_t picture = 100;
    bool fresh = false;
    float first = -1.0f, atFull = -1.0f;
    double fullAt = -1.0;
    const Camera eyes = Eyes();
    for (int f = 0; f < 72; ++f, ++picture, t += 1.0 / 72) {
        Prompt* p = all.Ask(door, t, picture, &fresh);
        Ahead(eyes, 0.2f, -0.3f, 1.4f, p->at), p->ranged = true;
        all.Settle(eyes, t, false);
        const Look l = LookOf(*p, t, picture);
        if (f == 0)
            first = l.alpha;
        if (fullAt < 0.0 && l.alpha > 0.999f)
            fullAt = t - 10.0, atFull = l.alpha;
        all.Step(t, picture);
    }
    // A hitch: half a second with no picture at all is no going; the game's word lost for 3 pictures neither.
    t += 0.5;
    const float hitch = LookOf(all.at[0], t, picture).alpha;
    all.Ask(door, t, picture);
    // Not asked any more: gone within a third of a second, its place free.
    int pictures = 0;
    const double from = t;
    while (all.Step(t, picture) && pictures < 200)
        all.Settle(eyes, t, false), ++pictures, ++picture, t += 1.0 / 72;
    const double gone = t - from;
    // Two at once, and the hold's ring by the game's own share of it.
    Prompt* a = all.Ask(door, t, picture);
    Prompt* b = all.Ask(gun, t, picture);
    b->kind = Kind::kHold;
    const float none = LookOf(*b, t + 0.5, picture).arc;
    b->progress = 0.4f;
    const float share = LookOf(*b, t + 0.5, picture).arc;
    b->progress = 1.7f;
    const float most = LookOf(*b, t + 0.5, picture).arc;
    const bool two = a && b && a != b && all.Step(t, picture) == 2;
    int slots = 2;
    for (uint32_t i = 0; i < 20; ++i) {
        const uint32_t key[3] = {0x3000 + i, i, 0x79};
        slots += all.Ask(key, t, picture) != nullptr;
    }
    // Its gentle pulse, once a second, never dark.
    float least = 1.0f, best = 0.0f;
    for (int i = 0; i < 100; ++i) {
        Look l;
        Pace(Kind::kOnce, i * 0.01, l);
        least = (std::min)(least, l.lit), best = (std::max)(best, l.lit);
    }
    Report("g3", "a prompt comes and goes with the game's asking", first >= 0.0f && first < 0.1f && fullAt > 0.15 && fullAt < 0.25 && atFull > 0.999f && hitch > 0.999f && gone > 0.1 && gone < 0.45 &&
               two && slots == kMostPrompts && none < 0.0f && std::fabs(share - 0.4f) < 1e-4f && most == 1.0f && least > 0.55f && best > 0.99f,
           "whole after %.2f s, over a hitch %.2f, gone %.2f s after the last asking, two at once %s, %d at the most, the hold's ring %.2f of it, the grip's pulse %.2f to %.2f", fullAt,
           hitch, gone, two ? "yes" : "NO", slots, share, least, best);
}

// ---- g4 ----
void Events() {
    int wrong = 0;
    Event e;
    double t = 5.0;
    e.Ask(Kind::kOnce, 1, t);
    const float first = e.LookNow(t).alpha, whole = e.LookNow(t + 0.06).alpha;
    wrong += !(first >= 0.45f) || !(whole >= 0.999f) || e.LookNow(t).lit < 0.9f;
    wrong += e.Ask(Kind::kOnce, 1, t + 0.1);  // (the same said again: nothing)
    // Done, then the next key 0.2 s on: never off, and its grip dark, then lit.
    e.Done(t + 1.0);
    e.Leave(t + 1.02);
    float least = 1.0f;
    for (double s = 0.0; s < 0.2; s += 0.005)
        least = (std::min)(least, e.LookNow(t + 1.0 + s).alpha);
    e.Ask(Kind::kOnce, 2, t + 1.2);
    for (double s = 0.0; s < 0.5; s += 0.005)
        least = (std::min)(least, e.LookNow(t + 1.2 + s).alpha);
    const float dark = e.LookNow(t + 1.25).lit, lit = e.LookNow(t + 1.2 + kDark + 0.01).lit;
    wrong += least < 0.999f || dark > 0.01f || lit < 0.95f || !e.again || e.prompts != 2;
    // Its clip taken away with no end said (a fight's gap), the next 0.24 s later: no blink either.
    e.Leave(t + 2.0);
    least = 1.0f;
    for (double s = 0.0; s < 0.24; s += 0.005)
        least = (std::min)(least, e.LookNow(t + 2.0 + s).alpha);
    const float between = e.LookNow(t + 2.1).lit;
    e.Ask(Kind::kTap, 3, t + 2.24);
    wrong += least < 0.999f || between > 0.01f || !e.again;
    // The tap's beat: its lit moments counted over 4 s; and a tap that counts.
    int beats = 0;
    float was = 0.0f;
    const double from = t + 3.0;
    for (double s = 0.0; s < 4.0; s += 0.002) {
        const Look l = e.LookNow(from + s);
        beats += was < 0.5f && l.lit >= 0.5f;
        was = l.lit;
        wrong += l.tap < 0.0f || l.tap > 1.0f;
    }
    const double pace = beats / 4.0;
    e.Counted(from + 4.0);
    const float jump = e.LookNow(from + 4.001).bright, after = e.LookNow(from + 4.2).bright;
    wrong += pace < 3.0 || pace > 4.0 || jump < 0.9f || after != 0.0f || e.presses != 1;
    // Its end: a ring of light, then away; missed: dim, then away; long after: a new one starts whole new.
    e.Done(from + 5.0);
    const Look flash = e.LookNow(from + 5.05);
    wrong += flash.end < 0.0f || flash.bright < 0.5f || e.Shown(from + 5.0 + kFlash + 0.01);
    e.Ask(Kind::kHold, 4, from + 7.0);
    wrong += e.again || e.LookNow(from + 7.0).lit < 0.9f || e.kind != Kind::kHold;
    e.Missed(from + 8.0);
    const Look missed = e.LookNow(from + 8.05);
    wrong += missed.lit != 0.0f || missed.alpha > 0.6f || e.Shown(from + 8.0 + kFailed + 0.01);
    wrong += Event{}.Shown(1.0) || Event{}.LookNow(1.0).alpha != 0.0f;
    // The level gone from under it: a picture or two without the eyes or the soldier is nothing, half a second is; the first look at it is no end; a scene with
    // no soldier from its first picture to its last isn't one.
    LevelGone gone;
    wrong += gone.Step(false, true, 900.0) || gone.Step(true, true, 900.1) || gone.Step(false, true, 900.2) || gone.Step(true, false, 900.5) || gone.Step(true, true, 900.55) ||
             gone.Step(false, true, 901.0) || !gone.Step(false, true, 901.1) || gone.Step(true, true, 905.0) || gone.Step(true, false, 905.4) || !gone.Step(true, false, 905.6);
    LevelGone scene;
    for (double s = 0.0; s < 8.0; s += 0.02)
        wrong += scene.Step(true, false, 920.0 + s);
    Report("g4", "a quick-time event's icon", wrong == 0, "%d wrong; its first picture at %.2f, whole after 60 ms %.2f; between two keys 0.2 s apart never under %.3f, the grip dark %.2f then lit %.2f; "
           "a tap's beat %.2f a second", wrong, first, whole, least, dark, lit, pace);
}

// ---- g5 ----
void Singles() {
    int wrong = 0;
    const double frame = 1.0 / 72;
    const auto run = [&](Single& s, Event& e, double& t, double seconds, SingleIn in) {
        for (const double end = t + seconds; t < end; t += frame) {
            s.Step(in, t, e);
            in.counted = false;
        }
    };
    {   // The rappel: awaited in a scripted moment, answered once, gone.
        Single s;
        Event e;
        double t = 1.0;
        SingleIn in;
        in.awaited = 16, in.fits = true;
        run(s, e, t, 0.02, in);
        const bool early = e.Shown(t);
        run(s, e, t, 0.5, in);
        const bool up = e.at == Event::At::kUp && e.kind == Kind::kOnce;
        in.counted = true;
        run(s, e, t, 0.05, in);
        run(s, e, t, 0.2, SingleIn{});
        wrong += early || !up || e.at != Event::At::kDone;
    }
    {   // The blocked door and the van (E): taps from the first picture.
        Single s;
        Event e;
        double t = 1.0;
        SingleIn in;
        in.awaited = qte::kKeyE, in.fits = true;
        run(s, e, t, 0.06, in);
        wrong += e.kind != Kind::kTap || e.at != Event::At::kUp || kDragKey != qte::kKeyE;
    }
    {   // The train's dangling (Space): a press seen and the same still awaited: again and again; the game's own "REPEAT" row says so at once.
        Single s;
        Event e;
        double t = 1.0;
        SingleIn in;
        in.awaited = 16, in.fits = true;
        run(s, e, t, 0.3, in);
        wrong += e.kind != Kind::kOnce;
        in.counted = true;
        run(s, e, t, 0.02, in);
        in.counted = false;
        run(s, e, t, 1.0, in);
        wrong += e.kind != Kind::kTap || e.at != Event::At::kUp;
        Single s2;
        Event e2;
        in.repeat = true;
        run(s2, e2, t, 0.2, in);
        wrong += e2.kind != Kind::kTap;
        in.repeat = false, in.hold = 16;
        Single s3;
        Event e3;
        run(s3, e3, t, 0.2, in);
        wrong += e3.kind != Kind::kHold;
    }
    {   // Not in play for good, not beside a prompt of another kind; a trigger left live and never answered goes after 20 s and stays gone.
        Single s;
        Event e;
        double t = 1.0;
        SingleIn in;
        in.awaited = 1, in.fits = false;
        run(s, e, t, 5.0, in);
        wrong += e.Shown(t);
        in.fits = true;
        run(s, e, t, 19.0, in);
        wrong += !e.Shown(t);
        run(s, e, t, 60.0, in);
        wrong += e.Shown(t);
        // A clip of the game's comes while one is up: the clip's icon is left alone as the single ends.
        Single s2;
        Event e2;
        run(s2, e2, t, 0.3, in);
        e2.Ask(Kind::kTap, 7, t);
        in.fits = false;
        run(s2, e2, t, 0.3, in);
        wrong += e2.at != Event::At::kUp || e2.kind != Kind::kTap;
    }
    Report("g5", "the scripted moments with one key and no clip", wrong == 0, "%d wrong", wrong);
}

// ---- g6, g7 ----
// An event's sign before his own hands: nearer than the nearest under it, never a leap, back when they have gone; a new one there at once.
void BeforeHands() {
    Before b;
    double now = 10.0;
    const float flat = b.Step(0.0f, now);
    float most = 0.0f, was = flat, in = 0.0f, out = 0.0f;
    int nearerIn = 0, backIn = 0;
    for (int i = 0; i < 40; ++i) {
        in = b.Step(0.36f, now += 1.0 / 72.0);
        most = (std::max)(most, was - in), was = in;
        nearerIn += in > 0.345f;
    }
    const float close = [&] { float v = 0.0f; for (int i = 0; i < 20; ++i) v = b.Step(0.12f, now += 1.0 / 72.0); return v; }();
    was = close;
    for (int i = 0; i < 72; ++i) {
        out = b.Step(0.0f, now += 1.0 / 72.0);
        most = (std::max)(most, out - was), was = out;
        backIn += out < kAhead - 0.001f;
    }
    const float fresh = b.Step(0.40f, now += 3.0), wild = b.Step(std::nanf(""), now += 5.0);
    float box[4];
    EventBox(1.0f, box);
    const bool shape = box[0] < -0.08f && box[0] > -0.12f && box[2] == -box[0] && box[1] < -0.08f && box[1] > -0.12f && box[3] > 0.045f && box[3] < 0.07f;
    // (as large to the eyes wherever it stands)
    const Camera c = Eyes(0.3f, 0.1f, 0.0f);
    const Placed far_ = PlaceAhead(c, kAhead, 0.0f, 1.0f, kAheadAs), near_ = PlaceAhead(c, kNearest, 0.0f, 1.0f, kAheadAs);
    const bool alike = std::fabs(far_.unit / far_.distance - near_.unit / near_.distance) < 1e-7f;
    Report("g7b", "an event's sign before his own hands", flat == kAhead && std::fabs(in - 0.34f) < 1e-4f && nearerIn < 6 && close == kNearest && out == kAhead && backIn > 20 && backIn < 45 && most < 0.057f &&
               std::fabs(fresh - 0.38f) < 1e-5f && wild == kAhead && shape && alike,
           "with none %.2f m; a hand at 0.36 m: %.2f m after %d pictures; at 0.12 m %.2f m; gone: back after %d pictures; at most %.3f m a picture; a new one at once %.2f m; as large to the eyes %d, its box %d", flat, in, nearerIn, close, backIn,
           most, fresh, alike, shape);
}

// The picture enlarged, the jet's targeting camera at 24 and at 5 degrees and the tank's own zoom: a sign before the head as large and as far as in any other, a thing of the world under
// the place the picture has it at.
void Zoomed() {
    const float usual = 1.834f;  // 105 degrees
    float same = 0.0f, off = 0.0f, grown = 0.0f;
    int wrong = 0;
    for (float times : {1.0f, 3.0f, 6.2f, 30.3f}) {
        Camera shown = Eyes(0.4f, -0.2f, 0.1f);
        shown.fov = usual;
        Camera drawn = shown;
        drawn.fov = 2.0f * std::atan(std::tan(0.5f * usual) / times);
        for (float& along : drawn.along)
            along /= times;
        const float told = TimesOf(drawn.fov, usual);
        wrong += std::fabs(told - times) > 0.001f * times;
        // As it was: the drawn camera asked for a sign before the head.
        const Placed p = PlaceAhead(shown, kAhead, 0.0f, 1.0f, kAheadAs);
        float now[4][4], before[4][4];
        wrong += !Corners(shown, 0, p, {-1, -1, 1, 1}, now) || !Corners(drawn, 0, p, {-1, -1, 1, 1}, before);
        const float wide = now[1][0] / now[1][3] - now[0][0] / now[0][3], was = before[1][0] / before[1][3] - before[0][0] / before[0][3];
        same = (std::max)(same, times == 1.0f ? 0.0f : std::fabs(wide - was) / was);
        grown = (std::max)(grown, was / wide);
        // A thing of the world: where the drawn camera has it, there the sign's camera has the place it is given, for both eyes.
        for (float side : {-0.4f, 0.0f, 0.7f})
            for (float metres : {2.0f, 30.0f, 900.0f}) {
                float at[3], placed[3], a[4], b[4];
                for (int i = 0; i < 3; ++i)
                    at[i] = shown.eye[i] - shown.rows[6 + i] * metres + shown.rows[i] * side * metres / times + shown.rows[3 + i] * 0.3f * metres / times;
                OnEnlarged(shown, told, at, placed);
                for (int eye = 0; eye < 2; ++eye) {
                    InEye(drawn, eye, at, a), InEye(shown, eye, placed, b);
                    off = (std::max)(off, (std::max)(std::fabs(a[0] / a[3] - b[0] / b[3]), std::fabs(a[1] / a[3] - b[1] / b[3])));
                }
            }
    }
    wrong += TimesOf(1.8f, 0.0f) != 1.0f || TimesOf(0.0f, 1.8f) != 1.0f || TimesOf(1.8f, 1.8f) != 1.0f;
    Report("g8z", "in an enlarged picture", !wrong && off < 2e-3f && grown > 25.0f && same > 0.9f,
           "a sign before the head as large as ever (by the enlarged picture's own camera %.0f times as large at the last step); a thing of the world at most %.5f of the picture beside its place; %d wrong", grown, off, wrong);
}

void Places() {
    int wrong = 0;
    float leastSeen = 1e9f, mostSeen = 0.0f, worstFace = 0.0f, worstUp = 0.0f, worstPlace = 0.0f;
    for (float yaw : {0.0f, 1.1f, -2.4f})
        for (float pitch : {0.0f, 0.5f, -0.6f})
            for (float roll : {0.0f, 0.35f})
                for (float distance : {0.45f, 1.0f, 1.6f, 3.0f, 12.0f, 90.0f})
                    for (float side : {-0.6f, 0.0f, 0.5f}) {
                        const Camera c = Eyes(yaw, pitch, roll);
                        float at[3];
                        Ahead(c, side * distance, 0.1f * distance, distance, at);
                        const Placed p = PlaceAt(c, at, 1.0f);
                        float to[3] = {at[0] - c.eye[0], at[1] - c.eye[1], at[2] - c.eye[2]};
                        const float far_ = std::sqrt(Dot(to, to));
                        Unit(to);
                        const float across = 2.0f * std::atan(p.unit * kRingUnits / far_) / kDegree;
                        leastSeen = (std::min)(leastSeen, across), mostSeen = (std::max)(mostSeen, across);
                        worstFace = (std::max)({worstFace, std::fabs(Dot(p.right, to)), std::fabs(Dot(p.up, to)), std::fabs(Dot(p.right, p.up))});
                        if (std::fabs(to[1]) < 0.79f)
                            worstUp = (std::max)(worstUp, std::fabs(p.right[1]));  // (upright by the world whatever the head's tilt)
                        for (int i = 0; i < 3; ++i)
                            worstPlace = (std::max)(worstPlace, std::fabs(p.at[i] - at[i]) / far_);
                        wrong += !p.ok || Dot(p.right, c.rows) <= 0.0f || std::fabs(p.distance - far_) > 1e-3f * far_;
                    }
    // Its true size at arm's length and a little past it.
    const Camera c = Eyes();
    float at[3];
    Ahead(c, 0, 0, 1.2f, at);
    const Placed true_ = PlaceAt(c, at, 1.0f);
    wrong += std::fabs(true_.unit * kRingUnits - kMetres) > 1e-4f;
    // Right overhead and underfoot, in the eyes, and no number at all.
    for (float up : {3.0f, -1.6f}) {
        const float over[3] = {c.eye[0], c.eye[1] + up, c.eye[2]};
        const Placed p = PlaceAt(c, over, 1.0f);
        wrong += !p.ok || std::fabs(Dot(p.right, p.up)) > 1e-3f;
    }
    wrong += !PlaceAt(c, c.eye, 1.0f).ok || PlaceAt(c, c.eye, 1.0f).distance < kNearest;
    const float none[3] = {std::nanf(""), 0, 0}, away[3] = {5000, 0, 0};
    wrong += PlaceAt(c, none, 1.0f).ok || PlaceAt(c, away, 1.0f).ok;
    // A quick-time event's: before the eyes, nearer than a man at arm's length, the middle of the picture, turning with the head, as large as one 1.2 m off.
    const Camera turned = Eyes(0.7f, -0.2f, 0.4f);
    const Placed e = PlaceAhead(turned, kAhead, 0.0f, 1.0f, kAheadAs);
    wrong += kAhead > 0.60f || kAhead < 0.45f || std::fabs(e.unit / kAhead - UnitAt(kAheadAs, 1.0f) / kAheadAs) > 1e-6f;
    float mid[4];
    Camera one = turned;
    one.along[0] = 0.0f;
    InEye(one, 0, e.at, mid);
    wrong += std::fabs(mid[0]) > 1e-3f || std::fabs(mid[1]) > 1e-3f || std::fabs(mid[3] - kAhead) > 1e-3f || Dot(e.right, turned.rows) < 0.9999f;
    for (float size : {0.7f, 1.0f, 2.0f})
        for (float d : {0.3f, 2.0f, 300.0f})
            wrong += 2.0f * std::atan(UnitAt(d, size) * kRingUnits / d) / kDegree < kFloorDegrees;
    Report("g6", "its place and size", wrong == 0 && leastSeen >= 3.39f && mostSeen <= 7.01f && worstFace < 2e-3f && worstUp < 1e-3f && worstPlace < 1e-4f,
           "%d wrong; the ring %.2f to %.2f degrees across from 0.45 to 90 m, off facing the eyes by %.5f, off upright by %.5f, off its place by %.6f of its distance", wrong, leastSeen,
           mostSeen, worstFace, worstUp, worstPlace);

    // Each eye: nearer things further apart between them, by their true distance; an off-centre window moves the picture as the game's does.
    float gapNear = 0.0f, gapFar = 0.0f;
    for (float d : {1.0f, 10.0f}) {
        Ahead(c, 0, 0, d, at);
        float l[4], r[4];
        InEye(c, 0, at, l), InEye(c, 1, at, r);
        (d < 5.0f ? gapNear : gapFar) = l[0] / l[3] - r[0] / r[3];
    }
    const float want = 0.064f / std::tan(0.5f * c.fov);
    Camera moved = c;
    moved.off[0][0] = -0.05f, moved.off[1][0] = 0.05f, moved.off[0][1] = moved.off[1][1] = -0.04f;
    Ahead(c, 0.3f, 0.2f, 2.0f, at);
    float plain[4], shifted[4];
    InEye(c, 0, at, plain), InEye(moved, 0, at, shifted);
    // (views.cpp WindowAngles: that eye's picture reaches w(1 - 2 off) to the left of its forward: forward stands at -2 off of the half width.)
    const bool off = std::fabs(shifted[0] / shifted[3] - plain[0] / plain[3] - 0.10f) < 1e-4f && std::fabs(shifted[1] / shifted[3] - plain[1] / plain[3] - 0.08f) < 1e-4f;
    Report("g7", "each eye's own picture", std::fabs(gapNear - want) < 1e-4f && std::fabs(gapFar - want / 10.0f) < 1e-4f && off,
           "at 1 m the eyes' pictures of it %.4f apart (%.4f by their distance), at 10 m %.4f; an off-centre window %s", gapNear, want, gapFar, off ? "followed" : "NOT FOLLOWED");
}

// ---- The software device ----
template <typename T>
void Let(T*& p) {
    if (p)
        p->Release();
    p = nullptr;
}
struct Screen {
    static constexpr int kSide = 2000;  // an eye's side: 20 pixels a degree in its middle at 82.2 degrees
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    ID3D11Texture2D *window = nullptr, *staging = nullptr;
    ID3D11RenderTargetView* target = nullptr;
    bool Start(D3D_DRIVER_TYPE type) {
        const D3D_FEATURE_LEVEL level = D3D_FEATURE_LEVEL_11_0;
        if (FAILED(D3D11CreateDevice(nullptr, type, nullptr, 0, &level, 1, D3D11_SDK_VERSION, &device, nullptr, &ctx)))
            return false;
        D3D11_TEXTURE2D_DESC d{};
        d.Width = 2 * kSide, d.Height = kSide, d.MipLevels = d.ArraySize = 1, d.Format = DXGI_FORMAT_R8G8B8A8_UNORM, d.SampleDesc.Count = 1;
        d.BindFlags = D3D11_BIND_RENDER_TARGET;
        if (FAILED(device->CreateTexture2D(&d, nullptr, &window)) || FAILED(device->CreateRenderTargetView(window, nullptr, &target)))
            return false;
        d.BindFlags = 0, d.Usage = D3D11_USAGE_STAGING, d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        return SUCCEEDED(device->CreateTexture2D(&d, nullptr, &staging));
    }
    void Stop() { Let(target), Let(staging), Let(window), Let(ctx), Let(device); }
    void Paint(const float (&colour)[4]) { ctx->ClearRenderTargetView(target, colour); }
    std::vector<uint8_t> Back() {
        std::vector<uint8_t> all(static_cast<size_t>(kSide) * kSide * 8);
        ctx->CopyResource(staging, window);
        D3D11_MAPPED_SUBRESOURCE m{};
        if (SUCCEEDED(ctx->Map(staging, 0, D3D11_MAP_READ, 0, &m))) {
            for (int y = 0; y < kSide; ++y)
                std::memcpy(&all[static_cast<size_t>(y) * kSide * 8], static_cast<const uint8_t*>(m.pData) + static_cast<size_t>(y) * m.RowPitch, kSide * 8);
            ctx->Unmap(staging, 0);
        }
        return all;
    }
};

// PNG with its pixels stored as they are.
void WritePng(const std::string& path, int w, int h, const std::vector<uint8_t>& rgb) {
    static uint32_t table[256];
    if (!table[1])
        for (uint32_t i = 0; i < 256; ++i) {
            uint32_t c = i;
            for (int k = 0; k < 8; ++k)
                c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            table[i] = c;
        }
    std::vector<uint8_t> out = {0x89, 'P', 'N', 'G', 13, 10, 26, 10};
    const auto big = [](std::vector<uint8_t>& v, uint32_t n) {
        for (int s = 24; s >= 0; s -= 8)
            v.push_back(static_cast<uint8_t>(n >> s));
    };
    const auto piece = [&](const char* name, const std::vector<uint8_t>& data) {
        big(out, static_cast<uint32_t>(data.size()));
        const size_t from = out.size();
        out.insert(out.end(), name, name + 4);
        out.insert(out.end(), data.begin(), data.end());
        uint32_t c = 0xFFFFFFFFu;
        for (size_t i = from; i < out.size(); ++i)
            c = table[(c ^ out[i]) & 255] ^ (c >> 8);
        big(out, ~c);
    };
    std::vector<uint8_t> head;
    big(head, w), big(head, h);
    head.insert(head.end(), {8, 2, 0, 0, 0});
    piece("IHDR", head);
    std::vector<uint8_t> raw;
    for (int y = 0; y < h; ++y) {
        raw.push_back(0);
        raw.insert(raw.end(), rgb.begin() + static_cast<size_t>(y) * w * 3, rgb.begin() + static_cast<size_t>(y + 1) * w * 3);
    }
    std::vector<uint8_t> z = {0x78, 0x01};
    uint32_t a = 1, b = 0;
    for (size_t at = 0; at < raw.size(); at += 65535) {
        const uint32_t n = static_cast<uint32_t>((std::min)(raw.size() - at, static_cast<size_t>(65535)));
        z.push_back(at + n == raw.size());
        z.insert(z.end(), {static_cast<uint8_t>(n), static_cast<uint8_t>(n >> 8), static_cast<uint8_t>(~n), static_cast<uint8_t>(~n >> 8)});
        z.insert(z.end(), raw.begin() + at, raw.begin() + at + n);
        for (uint32_t i = 0; i < n; ++i)
            a = (a + raw[at + i]) % 65521, b = (b + a) % 65521;
    }
    big(z, (b << 16) | a);
    piece("IDAT", z);
    piece("IEND", {});
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "wb") == 0 && f) {
        std::fwrite(out.data(), 1, out.size(), f);
        std::fclose(f);
    }
}
// A piece of the window's picture; bigger: each pixel that many across.
std::vector<uint8_t> Cut(const std::vector<uint8_t>& all, int x0, int y0, int w, int h, int bigger = 1) {
    std::vector<uint8_t> rgb;
    for (int y = 0; y < h * bigger; ++y)
        for (int x = 0; x < w * bigger; ++x) {
            const uint8_t* p = &all[(static_cast<size_t>(y0 + y / bigger) * Screen::kSide * 2 + x0 + x / bigger) * 4];
            rgb.insert(rgb.end(), p, p + 3);
        }
    return rgb;
}

struct Shown {
    Look look;
    Button button = Button::kGrip;
    Kind kind = Kind::kOnce;
    int sentence = -1;
};
Look Full(Kind k) {
    Look l;
    l.alpha = 1.0f;
    if (k == Kind::kTap)
        l.tap = 0.0f;
    if (k == Kind::kHold)
        l.arc = 0.683f;  // (the drawing's)
    return l;
}
// One icon with its middle there in both eyes (unit: metres a unit; 0 by the rules).
gripicondraw::Item ItemAt(const Camera& c, const float (&at)[3], const Shown& s, float unit = 0.0f) {
    gripicondraw::Item item;
    item.look = s.look, item.button = s.button, item.kind = s.kind, item.sentence = s.sentence, item.sentenceShare = s.sentence >= 0 ? 1.0f : 0.0f;
    Placed p = PlaceAt(c, at, 1.0f);
    if (unit > 0.0f)
        p.unit = unit;
    for (int eye = 0; eye < 2; ++eye)
        item.in[eye] = p.ok && Corners(c, eye, p, gripicondraw::kBox, item.corners[eye]);
    return item;
}
constexpr float kDark4[4] = {0.043f, 0.063f, 0.078f, 1.0f}, kBright4[4] = {0.86f, 0.85f, 0.80f, 1.0f}, kGreen4[4] = {0.235f, 0.290f, 0.172f, 1.0f};
// Bright walls, for the words.
const struct Ground {
    const char* name;
    float paint[4];
} kGrounds[] = {{"white", {1.0f, 1.0f, 1.0f, 1.0f}}, {"beige", {0.863f, 0.855f, 0.804f, 1.0f}}, {"sky", {0.53f, 0.81f, 0.92f, 1.0f}}, {"sand", {0.76f, 0.70f, 0.50f, 1.0f}},
                {"snow", {0.93f, 0.95f, 0.98f, 1.0f}}};
// Metres a unit so the ring is this many degrees across at a distance.
float UnitFor(float degrees, float distance) { return distance * std::tan(0.5f * degrees * kDegree) / kRingUnits; }

double Seconds() {
    LARGE_INTEGER f, t;
    QueryPerformanceFrequency(&f), QueryPerformanceCounter(&t);
    return static_cast<double>(t.QuadPart) / static_cast<double>(f.QuadPart);
}
bool WaitReady(ID3D11Device* device, const char** why) {
    gripicondraw::Start();
    for (const double end = Seconds() + 60.0; Seconds() < end; Sleep(5))
        if (gripicondraw::Ready(device, why))
            return true;
        else if (*why)
            return false;
    *why = "not made within a minute";
    return false;
}

void Pictures(Screen& s, const std::string& folder) {
    const Camera c = Eyes();
    const int breach = gripicondraw::Sentence(L"BREACH");
    Sleep(400);
    const auto show = [&](const float (&paint)[4], const std::vector<gripicondraw::Item>& items) {
        s.Paint(paint);
        gripicondraw::Draw(s.ctx, s.window, items.data(), static_cast<int>(items.size()));
        return s.Back();
    };
    const auto save = [&](const char* name, const std::vector<uint8_t>& all, int x, int y, int w, int h, int bigger) {
        WritePng(folder + "\\" + name, w * bigger, h * bigger, Cut(all, x, y, w, h, bigger));
    };
    // The drawing's own size (a unit a pixel), to lay beside it: the three kinds, the trigger.
    const float perPixel = 1.0f / (Screen::kSide / (2.0f * std::tan(0.5f * c.fov)));  // (metres a pixel at 1 m)
    Camera one = c;
    one.along[0] = one.along[1] = 0.0f;
    const struct {
        const char* name;
        Shown shown;
    } kinds[] = {{"large_once.png", {Full(Kind::kOnce)}}, {"large_hold.png", {Full(Kind::kHold), Button::kGrip, Kind::kHold}}, {"large_tap.png", {Full(Kind::kTap), Button::kGrip, Kind::kTap}},
                 {"large_trigger.png", {Full(Kind::kOnce), Button::kTrigger}}};
    float at[3];
    Ahead(one, 0, 0, 1.0f, at);
    for (const auto& k : kinds)
        save(k.name, show(kDark4, {ItemAt(one, at, k.shown, perPixel)}), 1000 - 245, 1000 - 245, 490, 540, 1);
    // As the headset has it: 2, 3, 5 and 10 degrees across at 20 pixels a degree, on dark, bright and green, three times the size to look at.
    const struct {
        const char* name;
        const float (&paint)[4];
    } grounds[] = {{"dark", kDark4}, {"bright", kBright4}, {"green", kGreen4}, {kGrounds[0].name, kGrounds[0].paint}, {kGrounds[2].name, kGrounds[2].paint},
                   {kGrounds[3].name, kGrounds[3].paint}, {kGrounds[4].name, kGrounds[4].paint}};
    for (const auto& g : grounds)
        for (float degrees : {2.0f, 2.2f, 3.0f, 3.4f, 5.0f, 10.0f}) {
            std::vector<gripicondraw::Item> items;
            int n = 0;
            const float step = degrees * 2.8f * kDegree;
            for (const auto& k : kinds) {
                Ahead(one, std::tan(step * (n - 1.5f)) * 1.6f, 0.0f, 1.6f, at);
                Shown shown = k.shown;
                shown.sentence = n == 0 ? breach : -1;
                items.push_back(ItemAt(one, at, shown, UnitFor(degrees, 1.6f)));
                ++n;
            }
            char name[64];
            std::snprintf(name, sizeof(name), "seen_%s_%04.1f.png", g.name, degrees);
            const int w = static_cast<int>(degrees * 20 * 2.8f * 4.4f), h = static_cast<int>(degrees * 20 * 2.6f);
            const std::vector<uint8_t> all = show(g.paint, items);
            save(name, all, 1000 - (std::min)(w, 1980) / 2, 1000 - static_cast<int>(degrees * 20 * 1.0f), (std::min)(w, 1980), h, degrees < 4.0f ? 3 : 1);
        }
    // Its moments: a tap's beat, the hold filling, dark between two, the flash.
    std::vector<gripicondraw::Item> strip;
    for (int i = 0; i < 6; ++i) {
        Shown shown{Full(i < 3 ? Kind::kTap : Kind::kOnce), Button::kGrip, i < 3 ? Kind::kTap : Kind::kOnce};
        if (i < 3) {
            Pace(Kind::kTap, kBeat * i * 0.33, shown.look);
        } else if (i == 3) {
            shown.look.lit = 0.0f;
        } else if (i == 4) {
            shown.look.end = 0.35f, shown.look.bright = 0.65f;
        } else {
            shown.look.bright = 1.0f;
        }
        Ahead(one, (i % 3 - 1) * 0.40f, i < 3 ? 0.2f : -0.2f, 1.0f, at);
        strip.push_back(ItemAt(one, at, shown, perPixel * 0.8f));
    }
    save("moments.png", show(kDark4, strip), 100, 440, 1800, 1200, 1);
}

// ---- g8: the words on any wall ----
double Light(const uint8_t* p) { return 0.2126 * art::ToLinear(p[0] / 255.0f) + 0.7152 * art::ToLinear(p[1] / 255.0f) + 0.0722 * art::ToLinear(p[2] / 255.0f); }
// The strokes of a piece of the picture (told on the dark ground: over `bright`) against what is right round them, 3 to 8 pixels off, the contrast as WCAG has it.
double Contrast(const std::vector<uint8_t>& dark, const std::vector<uint8_t>& on, int x0, int y0, int x1, int y1, double bright) {
    const auto at = [](const std::vector<uint8_t>& a, int x, int y) { return Light(&a[(static_cast<size_t>(y) * Screen::kSide * 2 + x) * 4]); };
    std::vector<uint8_t> core(static_cast<size_t>(x1 - x0) * (y1 - y0));
    for (int y = y0; y < y1; ++y)
        for (int x = x0; x < x1; ++x)
            core[static_cast<size_t>(y - y0) * (x1 - x0) + x - x0] = at(dark, x, y) > bright;
    double in = 0.0, round = 0.0;
    int n = 0, m = 0;
    for (int y = y0 + 8; y < y1 - 8; ++y)
        for (int x = x0 + 8; x < x1 - 8; ++x) {
            if (core[static_cast<size_t>(y - y0) * (x1 - x0) + x - x0]) {
                in += at(on, x, y), ++n;
                continue;
            }
            int least = 1000;
            for (int j = -8; j <= 8; ++j)
                for (int i = -8; i <= 8; ++i)
                    if (core[static_cast<size_t>(y + j - y0) * (x1 - x0) + x + i - x0])
                        least = (std::min)(least, i * i + j * j);
            if (least >= 9 && least <= 64)
                round += at(on, x, y), ++m;
        }
    return n > 50 && m > 50 ? (in / n + 0.05) / (round / m + 0.05) : 0.0;
}
// Till a prompt's own words can be drawn (made on the drawing's thread: some ms, seconds on a PC with everything else at work): the item drawn with and without
// them, a minute at most.
bool WordsThere(Screen& s, gripicondraw::Item item) {
    gripicondraw::Item none = item;
    none.sentence = -1, none.sentenceShare = 0.0f;
    s.Paint(kDark4);
    gripicondraw::Draw(s.ctx, s.window, &none, 1);
    const std::vector<uint8_t> without = s.Back();
    for (const double end = Seconds() + 60.0; Seconds() < end; Sleep(50)) {
        s.Paint(kDark4);
        gripicondraw::Draw(s.ctx, s.window, &item, 1);
        const std::vector<uint8_t> with = s.Back();
        int moved = 0;
        for (size_t i = 0; i < with.size(); i += 4)
            moved += std::abs(with[i + 1] - without[i + 1]) > 60;
        if (moved > 100)
            return true;
    }
    return false;
}
void Readable(Screen& s) {
    Camera c = Eyes();
    c.along[0] = c.along[1] = 0.0f;
    const float perPixel = 1.0f / (Screen::kSide / (2.0f * std::tan(0.5f * c.fov)));
    float at[3];
    Ahead(c, 0, 0, 1.0f, at);
    const int sentence = gripicondraw::Sentence(L"BREACH");
    WordsThere(s, ItemAt(c, at, {Full(Kind::kOnce), Button::kGrip, Kind::kOnce, sentence}, perPixel));
    const auto draw = [&](const float (&paint)[4], Kind kind, float shade) {
        const gripicondraw::Item item = ItemAt(c, at, {Full(kind), Button::kGrip, kind, sentence}, perPixel);
        gripicondraw::g_shade = shade;
        s.Paint(paint);
        gripicondraw::Draw(s.ctx, s.window, &item, 1);
        gripicondraw::g_shade = 1.0f;
        return s.Back();
    };
    char said[600];
    int used = 0;
    double least = 1e9, was = 1e9;
    int moved = 0, wrong = 0;
    for (Kind kind : {Kind::kOnce, Kind::kTap}) {
        const std::vector<uint8_t> dark = draw(kDark4, kind, 1.0f), before = draw(kDark4, kind, 0.0f);
        for (size_t i = 0; i < dark.size(); ++i)
            moved = (std::max)(moved, std::abs(dark[i] - before[i]));
        const int down = 1000 + static_cast<int>(LabelDown(kind));
        const struct {
            int x0, y0, x1, y1;
            double bright;
        } parts[] = {{800, down - 48, 1200, down + 48, 0.80}, {800, down + 48, 1200, down + 100, 0.80}, {kind == Kind::kTap ? 905 : 927, 996, 963, 1058, 0.40}};  // the word, the game's words, the arrow
        for (const Ground& g : kGrounds) {
            const std::vector<uint8_t> on = draw(g.paint, kind, 1.0f), bare = draw(g.paint, kind, 0.0f);
            double c3[3], c0[3];
            for (int i = 0; i < 3; ++i) {
                c3[i] = Contrast(dark, on, parts[i].x0, parts[i].y0, parts[i].x1, parts[i].y1, parts[i].bright);
                c0[i] = Contrast(dark, bare, parts[i].x0, parts[i].y0, parts[i].x1, parts[i].y1, parts[i].bright);
                least = (std::min)(least, c3[i]), was = (std::min)(was, c0[i]);
                wrong += c3[i] < 4.5;
            }
            if (used < 480)
                used += std::snprintf(said + used, sizeof(said) - used, "%s%s %.1f %.1f %.1f", used ? ", " : "", g.name, c3[0], c3[1], c3[2]);
        }
        const double d[3] = {Contrast(dark, dark, parts[0].x0, parts[0].y0, parts[0].x1, parts[0].y1, parts[0].bright), Contrast(dark, dark, parts[1].x0, parts[1].y0, parts[1].x1, parts[1].y1, parts[1].bright),
                             Contrast(dark, dark, parts[2].x0, parts[2].y0, parts[2].x1, parts[2].y1, parts[2].bright)};
        used += std::snprintf(said + used, sizeof(said) - used, " (on dark %.1f %.1f %.1f)", d[0], d[1], d[2]);
    }
    wrong += moved > 6;
    Report("g8", "the words on a bright wall", wrong == 0, "%d wrong; the word, the game's words and the arrow against what is right round them, once then tap: %s; the least %.1f to 1 (%.1f without its dark); "
           "the dark ground's picture moved by %d of 255 at most", wrong, said, least, was, moved);

    // A prompt's words are its own as long as it is there, looked at or not: another's never take their number.
    const unsigned long long now = GetTickCount64();
    const int kept = gripicondraw::Sentence(L"OPEN"), left = gripicondraw::Sentence(L"SEARCH");
    WordsThere(s, ItemAt(c, at, {Full(Kind::kOnce), Button::kGrip, Kind::kOnce, kept}, perPixel));
    gripicondraw::Keep(kept, now + 59000);
    gripicondraw::Tidy(now + 90000);
    const int next = gripicondraw::Sentence(L"CUT WIRE"), again = gripicondraw::Sentence(L"OPEN");
    gripicondraw::Item item = ItemAt(c, at, {Full(Kind::kOnce), Button::kGrip, Kind::kOnce, kept}, perPixel), none = item;
    none.sentence = -1, none.sentenceShare = 0.0f;
    s.Paint(kDark4);
    gripicondraw::Draw(s.ctx, s.window, &item, 1);
    const std::vector<uint8_t> with = s.Back();
    s.Paint(kDark4);
    gripicondraw::Draw(s.ctx, s.window, &none, 1);
    const std::vector<uint8_t> without = s.Back();
    int words = 0;
    for (int y = 1255; y < 1315; ++y)
        for (int x = 800; x < 1200; ++x)
            words += Light(&with[(static_cast<size_t>(y) * Screen::kSide * 2 + x) * 4]) > Light(&without[(static_cast<size_t>(y) * Screen::kSide * 2 + x) * 4]) + 0.4;
    Report("g8", "a prompt's own words kept while it is there, drawn or not", kept >= 0 && again == kept && left != kept && next != kept && words > 200,
           "its number %d, a minute and a half on %d; the next prompt's %d; %d pixels of its words drawn", kept, again, next, words);
}

// How a picture's pixel stands from the paint under it: the sum of its three colours' distances.
int Apart(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b, int x, int y) {
    const uint8_t *p = &a[(static_cast<size_t>(y) * Screen::kSide * 2 + x) * 4], *q = &b[(static_cast<size_t>(y) * Screen::kSide * 2 + x) * 4];
    return std::abs(p[0] - q[0]) + std::abs(p[1] - q[1]) + std::abs(p[2] - q[2]);
}
const uint8_t* At(const std::vector<uint8_t>& a, int x, int y) { return &a[(static_cast<size_t>(y) * Screen::kSide * 2 + x) * 4]; }

void Drawing(Screen& s) {
    const Camera c = Eyes();
    float at[3];
    Ahead(c, 0, 0, 1.6f, at);
    const float perUnit = Screen::kSide / (2.0f * std::tan(0.5f * c.fov));
    int wrong = 0;
    // The ring's top, its light outside, the lit grip, the word, in both eyes at their own places.
    s.Paint(kDark4);
    const std::vector<uint8_t> bare = s.Back();
    const gripicondraw::Item once = ItemAt(c, at, {Full(Kind::kOnce)});
    gripicondraw::Draw(s.ctx, s.window, &once, 1);
    const std::vector<uint8_t> drawn = s.Back();
    const float unit = UnitAt(1.6f, 1.0f), px = unit / 1.6f * perUnit;  // (pixels a unit)
    int places[2] = {};
    for (int eye = 0; eye < 2; ++eye) {
        const float mid = eye * Screen::kSide + 0.5f * Screen::kSide - c.along[eye] / 1.6f * perUnit;
        places[eye] = static_cast<int>(mid);
        const auto pixel = [&](float x, float y) { return At(drawn, static_cast<int>(mid + x * px), static_cast<int>(0.5f * Screen::kSide + y * px)); };
        const uint8_t *ring = pixel(0, -138), *grip = pixel(-19, 34), *far_ = pixel(-138 * 1.7f, 0), *stem = pixel(-65.3f + 34.9f + 3 + 7.7f, 212);
        wrong += !(ring[2] > 200 && ring[2] > ring[0] + 80);
        wrong += !(grip[0] > 180 && grip[1] > 200 && grip[2] > 230);
        wrong += !(std::abs(far_[0] - 11) <= 1 && std::abs(far_[2] - 20) <= 1);
        wrong += !(stem[0] > 170 && stem[2] > 200);
    }
    // Lit, dark, a tap's rings, the arc and the flash each change what they are to, and nothing else.
    const auto picture = [&](const Shown& shown) {
        s.Paint(kDark4);
        const gripicondraw::Item item = ItemAt(c, at, shown);
        gripicondraw::Draw(s.ctx, s.window, &item, 1);
        return s.Back();
    };
    const auto spot = [&](const std::vector<uint8_t>& p, float x, float y) { return At(p, static_cast<int>(places[0] + x * px), static_cast<int>(1000 + y * px)); };
    Shown shown{Full(Kind::kOnce)};
    shown.look.lit = 0.0f;
    const std::vector<uint8_t> dark = picture(shown);
    wrong += spot(dark, -19, 34)[0] > 110 || spot(dark, 0, -138)[2] != spot(drawn, 0, -138)[2];
    Shown hold{Full(Kind::kHold), Button::kGrip, Kind::kHold};
    hold.look.arc = 0.5f;
    const std::vector<uint8_t> half = picture(hold);
    wrong += !(spot(half, 138, 0)[0] > 200) || spot(half, -138, 0)[0] > 170;  // (filled on the right side, not on the left: clockwise from the top)
    hold.look.arc = -1.0f;
    const std::vector<uint8_t> empty = picture(hold);
    wrong += spot(empty, 138, 0)[0] > 170;
    const std::vector<uint8_t> tap = picture({Full(Kind::kTap), Button::kGrip, Kind::kTap});
    wrong += spot(tap, -166, 0)[2] < spot(drawn, -166, 0)[2] + 10 || spot(tap, -194, 0)[2] < spot(drawn, -194, 0)[2] + 8;
    const std::vector<uint8_t> trigger = picture({Full(Kind::kOnce), Button::kTrigger});
    wrong += spot(trigger, -19, 34)[0] > 110;  // (its grip dark)
    // Half there: half as far from the paint, in every pixel.
    shown = {Full(Kind::kOnce)};
    shown.look.alpha = 0.5f;
    const std::vector<uint8_t> faint = picture(shown);
    double full = 0.0, part = 0.0;
    int bright = 0;
    for (int y = 800; y < 1300; ++y)
        for (int x = 700; x < 1300; ++x) {
            full += Apart(drawn, bare, x, y), part += Apart(faint, bare, x, y);
            bright += At(drawn, x, y)[0] > 200;
        }
    const double share = full > 0.0 ? part / full : 0.0;
    wrong += share < 0.48 || share > 0.52 || bright < 200;
    Report("g8", "drawn on Windows' software device, both eyes", wrong == 0, "%d wrong; the ring %.1f pixels across at 1.6 m, its left eye's %d pixels from the right's place; half there is %.3f of it", wrong,
           2 * 138 * px, places[0] - (places[1] - Screen::kSide), share);

    // ---- g9: the hands ----
    int masks = 0;
    wrong = 0;
    const float nearPlane = 0.06f, farPlane = 5000.0f, k = farPlane / (farPlane - nearPlane), n = nearPlane * k;
    for (const DXGI_FORMAT format : {DXGI_FORMAT_R24G8_TYPELESS, DXGI_FORMAT_R32G8X24_TYPELESS}) {
        D3D11_TEXTURE2D_DESC d{};
        d.Width = d.Height = Screen::kSide, d.MipLevels = d.ArraySize = 1, d.Format = format, d.SampleDesc.Count = 1;
        d.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
        ID3D11Texture2D *near_ = nullptr, *far_ = nullptr;
        s.device->CreateTexture2D(&d, nullptr, &near_), s.device->CreateTexture2D(&d, nullptr, &far_);
        D3D11_DEPTH_STENCIL_VIEW_DESC v{};
        v.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
        v.Format = format == DXGI_FORMAT_R24G8_TYPELESS ? DXGI_FORMAT_D24_UNORM_S8_UINT : DXGI_FORMAT_D32_FLOAT_S8X24_UINT;
        for (ID3D11Texture2D* t : {near_, far_}) {
            ID3D11DepthStencilView* view = nullptr;
            s.device->CreateDepthStencilView(t, &v, &view);
            s.ctx->ClearDepthStencilView(view, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, k - n / (t == near_ ? 0.2f : 1.0f), 0);
            Let(view);
        }
        // The left eye's all hand (0.2 m), the right eye's a wall at 1 m, nearer than the icon: it shows over the wall, not over the hand.
        s.Paint(kDark4);
        const bool made = gripicondraw::Mask(s.ctx, 0, &once, 1, near_, n, k, kHands) && gripicondraw::Mask(s.ctx, 1, &once, 1, far_, n, k, kHands);
        masks += gripicondraw::Masks();
        gripicondraw::Draw(s.ctx, s.window, &once, 1);
        const std::vector<uint8_t> over = s.Back();
        int left = 0, right = 0;
        for (int y = 700; y < 1400; ++y)
            for (int x = 600; x < 1400; ++x) {
                left += Apart(over, bare, x, y) != 0;
                right += Apart(over, drawn, x + Screen::kSide, y) > 3;
            }
        wrong += !made || left != 0 || right != 0 || gripicondraw::Masks() != 0;
        // No mask in the next picture unless it's made again.
        s.Paint(kDark4);
        gripicondraw::Draw(s.ctx, s.window, &once, 1);
        wrong += Apart(s.Back(), drawn, places[0], 1000 - static_cast<int>(138 * px)) != 0;
        // The first person's things at their true distance, by their mark: 0.6 m off hides it, marked and beyond it (3 m) doesn't, nor what isn't marked.
        const struct {
            float metres;
            UINT8 mark;
            bool hides;
        } marked[] = {{0.6f, 32, true}, {0.6f, 34, true}, {3.0f, 32, false}, {0.6f, 2, false}, {0.6f, 0, false}};
        for (const auto& m : marked) {
            ID3D11Texture2D* depth = nullptr;
            ID3D11DepthStencilView* view = nullptr;
            s.device->CreateTexture2D(&d, nullptr, &depth);
            s.device->CreateDepthStencilView(depth, &v, &view);
            s.ctx->ClearDepthStencilView(view, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, k - n / m.metres, m.mark);
            Let(view);
            s.Paint(kDark4);
            const bool both = gripicondraw::Mask(s.ctx, 0, &once, 1, depth, n, k, kHands) && gripicondraw::Mask(s.ctx, 1, &once, 1, depth, n, k, kHands);
            gripicondraw::Draw(s.ctx, s.window, &once, 1);
            const std::vector<uint8_t> now = s.Back();
            int icon = 0;
            for (int y = 700; y < 1400; ++y)
                for (int x = 600; x < 1400; ++x)
                    icon += Apart(now, bare, x, y) > 3;
            wrong += !both || (icon == 0) != m.hides;
            Let(depth);
        }
        Let(near_), Let(far_);
    }
    {
        D3D11_TEXTURE2D_DESC d{};
        d.Width = d.Height = Screen::kSide, d.MipLevels = d.ArraySize = 1, d.Format = DXGI_FORMAT_D24_UNORM_S8_UINT, d.SampleDesc.Count = 1, d.BindFlags = D3D11_BIND_DEPTH_STENCIL;
        ID3D11Texture2D* blind = nullptr;
        s.device->CreateTexture2D(&d, nullptr, &blind);
        wrong += gripicondraw::Mask(s.ctx, 0, &once, 1, blind, n, k, kHands) || gripicondraw::Mask(s.ctx, 0, &once, 1, nullptr, n, k, kHands);
        Let(blind);
    }
    Report("g9", "the player's hands over it", wrong == 0 && masks == 4, "%d wrong; 24/8 and 32/8 depth: hidden behind what is 0.2 m off, and behind the first person's own (the stencil's 32) at 0.6 m, not one at 3 m; whole over a wall at 1 m; "
           "a depth that can't be read refused", wrong);

    // ---- g10: the game's state ----
    wrong = 0;
    {
        ID3D11Buffer* buffer = nullptr;
        D3D11_BUFFER_DESC b{};
        b.ByteWidth = 256, b.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        s.device->CreateBuffer(&b, nullptr, &buffer);
        ID3D11RasterizerState* raster = nullptr;
        D3D11_RASTERIZER_DESC r{};
        r.FillMode = D3D11_FILL_WIREFRAME, r.CullMode = D3D11_CULL_BACK, r.ScissorEnable = TRUE;
        s.device->CreateRasterizerState(&r, &raster);
        const D3D11_VIEWPORT ports[2] = {{1, 2, 30, 40, 0.1f, 0.9f}, {5, 6, 70, 80, 0, 1}};
        const D3D11_RECT cut{3, 4, 50, 60};
        s.ctx->ClearState();
        s.ctx->VSSetConstantBuffers(0, 1, &buffer), s.ctx->PSSetConstantBuffers(0, 1, &buffer);
        s.ctx->RSSetState(raster), s.ctx->RSSetViewports(2, ports), s.ctx->RSSetScissorRects(1, &cut);
        s.ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);
        s.ctx->OMSetRenderTargets(1, &s.target, nullptr);
        s.Paint(kDark4);
        gripicondraw::Draw(s.ctx, s.window, &once, 1);
        ID3D11Buffer *vb = nullptr, *pb = nullptr;
        ID3D11RasterizerState* rs = nullptr;
        ID3D11RenderTargetView* rtv = nullptr;
        ID3D11ShaderResourceView* views[4] = {};
        ID3D11VertexShader* vs = nullptr;
        UINT count = 4, cuts = 4;
        D3D11_VIEWPORT is[16] = {};
        D3D11_RECT rect[16] = {};
        D3D11_PRIMITIVE_TOPOLOGY topology{};
        s.ctx->VSGetConstantBuffers(0, 1, &vb), s.ctx->PSGetConstantBuffers(0, 1, &pb), s.ctx->RSGetState(&rs), s.ctx->RSGetViewports(&count, is), s.ctx->RSGetScissorRects(&cuts, rect);
        s.ctx->OMGetRenderTargets(1, &rtv, nullptr), s.ctx->PSGetShaderResources(0, 4, views), s.ctx->VSGetShader(&vs, nullptr, nullptr), s.ctx->IAGetPrimitiveTopology(&topology);
        wrong += vb != buffer || pb != buffer || rs != raster || rtv != s.target || count != 2 || std::memcmp(is, ports, sizeof(ports)) != 0 || cuts != 1 || std::memcmp(rect, &cut, sizeof(cut)) != 0;
        wrong += views[0] || views[1] || views[2] || views[3] || vs || topology != D3D11_PRIMITIVE_TOPOLOGY_LINELIST;
        // (And the scissor and wire of the game's own didn't touch the icon.)
        const std::vector<uint8_t> same = s.Back();
        wrong += std::memcmp(same.data(), drawn.data(), same.size()) != 0;
        Let(vb), Let(pb), Let(rs), Let(rtv), Let(buffer), Let(raster);
        s.ctx->ClearState();
    }
    s.Paint(kDark4);
    gripicondraw::Draw(s.ctx, s.window, &once, 0);
    gripicondraw::Item gone = once;
    gone.look.alpha = 0.0f;
    gripicondraw::Draw(s.ctx, s.window, &gone, 1);
    const std::vector<uint8_t> untouched = s.Back();
    const bool same = std::memcmp(untouched.data(), bare.data(), bare.size()) == 0;
    Report("g10", "the game's own state put back, and not a byte changed with nothing to show", wrong == 0 && same, "%d of its states wrong; the picture %s", wrong, same ? "as it was" : "CHANGED");
}

// ---- g11: the grips' real taps, as input.cpp's QteStep steps them ----
struct TapRun {
    int counted = 0;    // the key gone down, as the game's own input ticks (30 a second) see it
    double done = -1.0; // s till the tenth
    int van = 0;        // releases within 0.2 s of their press (Uprising's van)
    int hanging = 0;    // counted in the first 4.7 s (Semper Fidelis' hanging from the train, won with 25 and 31, 2026-12-22)
    int start = 0;      // ... in the first 1.2 s (lost there with 3)
    double gap = 0.0;   // the longest wait between two that count in that time
};
TapRun Tapped(double every, double share, int hands, bool fight, bool carry, bool single = false) {
    qte::State2 state;
    finale::Carry carried;
    finale::SingleCarry first;
    double knownAt = -1.0;  // the single known for one to be tapped, kStillWanted after its first press that counted (gripicon.h Single)
    TapRun r;
    unsigned held = 0, seen = 0;
    double pressedAt = 0.0;
    unsigned long long seenAt = 0;
    bool was = false;
    for (unsigned long long ms = 1000; ms < 9000; ms += 14) {
        qte::In in;
        in.nowMs = ms, in.front = true, in.cutscene = !fight, in.read[0] = in.read[1] = true;
        in.empty[0] = in.empty[1] = true;
        in.await = qte::kKeyE, in.quick = fight ? 0u : static_cast<unsigned>(qte::kKeyE);
        in.prompt = fight, in.gates = fight ? static_cast<unsigned>(qte::kKeyE) : 0u;
        qte::TapRule(true, fight, fight, in.mash, in.once);
        in.seenRead = true, in.seen = seen;
        const double t = (ms - 1000) / 1000.0 - 0.3;
        if (t >= 0.0 && every > 0.0) {
            const int n = static_cast<int>(t / every);
            const bool down = t - n * every < every * share;
            const int hand = hands == 2 ? n & 1 : hands;
            in.squeeze[hand] = down ? 1.0f : 0.0f;
        } else if (t >= 0.0) {
            in.squeeze[hands & 1] = 1.0f;  // (held)
        }
        if (carry) {
            const bool tapped = finale::SingleTap(single && knownAt >= 0.0 && t > knownAt, fight, false, in.await);
            if (single)
                finale::StepSingle(first, carried, true, tapped, false, ms, in.read, in.squeeze);
            finale::StepCarry(carried, fight || tapped, false, ms, in.read, in.squeeze);
        }
        held = qte::Step2(state, in).keys;
        if (ms - seenAt >= 33) {  // (the game's tick)
            seenAt = ms;
            seen = held;
            const bool now = (held & qte::kKeyE) != 0;
            if (now && !was) {
                if (knownAt < 0.0)
                    knownAt = t + kStillWanted;
                r.start += t < 1.2;
                if (t < 4.7) {
                    if (r.hanging++)
                        r.gap = (std::max)(r.gap, ms / 1000.0 - pressedAt);
                }
                ++r.counted;
                pressedAt = ms / 1000.0;
                if (r.counted == 10 && r.done < 0.0)
                    r.done = t;
            }
            if (!now && was && ms / 1000.0 - pressedAt <= 0.2)
                ++r.van;
            was = now;
        }
    }
    return r;
}
void Taps() {
    int wrong = 0;
    char said[512];
    int used = 0;
    double slowest = 0.0;
    for (int hands : {0, 1, 2})
        for (double rate : {1.5, 2.0, 3.0, 4.0, 6.0, 8.0}) {
            const TapRun r = Tapped(1.0 / rate, 0.5, hands, true, true);
            if (r.done < 0.0 || r.done > 10.0 / rate + 0.4)
                ++wrong;
            slowest = (std::max)(slowest, r.done);
            if (hands == 0)
                used += std::snprintf(said + used, sizeof(said) - used, "%s%.1f a second: %.1f s", used ? ", " : "", rate, r.done);
        }
    const TapRun held = Tapped(0.0, 1.0, 1, true, true), plain = Tapped(1.0 / 3.0, 0.5, 0, true, false);
    wrong += held.done < 0.0 || held.done > 2.0 || plain.done < 0.0;
    // Uprising's van: each release close after its press counts: five of them.
    int vans = 100;
    for (int hands : {0, 1, 2})
        for (double rate : {1.0, 2.0, 3.0, 4.0})
            vans = (std::min)(vans, Tapped(1.0 / rate, 0.5, hands, false, false).van);
    wrong += vans < 5;
    // The hanging (one event's Space, tapped): squeezed as slowly as once a second it's as good as held; without the carry two a second were too few (7 tries of 7).
    int least = 100, begins = 100;
    double longest = 0.0;
    for (int hands : {0, 1, 2})
        for (double rate : {1.0, 1.5, 2.0, 3.3})
            for (double share : {0.15, 0.3, 0.5}) {
                const TapRun r = Tapped(1.0 / rate, share, hands, false, true, true);
                least = (std::min)(least, r.hanging), longest = (std::max)(longest, r.gap), begins = (std::min)(begins, r.start);
                vans = (std::min)(vans, r.van);
            }
    const TapRun before = Tapped(0.5, 0.3, 0, false, false, true), other = Tapped(0.5, 0.3, 0, false, true, false);
    wrong += least < 25 || longest > 0.5 || begins < 6 || before.start > 5 || before.hanging > 22 || other.hanging != before.hanging || vans < 5;
    Report("g11", "real taps of the grip through the grips' own step", wrong == 0, "%d wrong; a fight's ten by the left grip at %s; the slowest of all hands %.1f s; held %.1f s; without the carry at 3 a second %.1f s; "
           "the van's releases that count in 8 s: %d or more; the hanging's presses in 4.7 s, squeezed once to 3.3 times a second: %d or more, %d or more of them in the first 1.2 s, never more than %.2f s apart (two a second without the carry: %d, %d)",
           wrong, said, slowest, held.done, plain.done, vans, least, begins, longest, before.hanging, before.start);
}

// ---- g12 ----
void Wiring() {
    const auto text = [](const char* path) {
        std::vector<uint8_t> b;
        std::string s;
        if (Read(path, b))
            for (uint8_t c : b)
                if (c != '\r')
                    s.push_back(static_cast<char>(c));
        return s;
    };
    const std::string skin = text("src\\skin.cpp"), grip = text("src\\gripprompts.cpp"), run = text("src\\gripicon_run.cpp"), depth = text("src\\depth3d.cpp"), over = text("src\\overlay.cpp"),
                      xr = text("src\\xr_runtime.cpp"), input = text("src\\input.cpp");
    if (skin.empty() || grip.empty() || run.empty()) {
        Skip("g12", "no src here");
        return;
    }
    const auto has = [](const std::string& where, const char* what) { return where.find(what) != std::string::npos; };
    const size_t no = std::string::npos, fn = skin.find("void ReadWeaponSelection() {"), none = skin.find("gripicon::ReadText(nullptr);", fn), all = skin.find("gripicon::ReadText(text);", fn),
                 loop = skin.find("for (char* line = text; line && *line;)", fn);
    const struct {
        const char* what;
        bool ok;
    } checks[] = {
        {"the word read before the lines", fn != no && none != no && all != no && loop != no && none < all && all < loop},
        {"the tag's hook asks after the hold's word and before the game's own", grip.find("gripicon::TakeTag(") > grip.find("controlwords::TagHold(t, w10") &&
                                                                                    grip.find("gripicon::TakeTag(") < grip.find("g_tagThread.store(GetCurrentThreadId()")},
        {"the clip's text", has(grip, "if (gripicon::TakeEvent(given, g_icon.load(std::memory_order_relaxed))) {\n            text = \"Reset\";")},
        {"off, the hooks pass straight through", has(run, "    if (!On())\n        return false;\n    // Over a gun on the ground first") && has(run, "    if (!On())\n        return false;\n    const QteState state")},
        {"a gun's sign asked in one place, before what answers it", has(run, "if (OverGun(t.icon) && !SignOverGun() &&") && run.find("g_guns.load") == run.rfind("g_guns.load") &&
                                                                       run.find("if (OverGun(t.icon) && !SignOverGun() &&") < run.find("const Asked asked = OnTag(t,")},
        {"the uploads, the clears and the eyes' pictures only while one is up",
         has(skin, "if (isView && gripicon::Watching())\n") && has(over, "if (picture < 2 && gripicon::Watching()) {\n") &&
             depth.find("if (gripicon::Watching())\n        gripicon::NoteClear(v, f);") != depth.rfind("if (gripicon::Watching())\n        gripicon::NoteClear(v, f);")},
        {"the mod's own draws at the Present, and the masks', left alone by its Draw hook",
         has(over, "void FinishFrame(IDXGISwapChain* swap) {\n    t_reissuing = true;") && has(over, "void NewFrame() {\n    t_reissuing = false;") &&
             has(over, "            t_reissuing = true;\n            gripicon::EyePicture(ctx, picture);")},
        {"\"gripprompts 0\" as written, the icon's answers its own", has(grip, "gripicon::TakeTag(t, icon, self, w0, w1, w2, t.icon == kIconUse ? w4 : w3, w5, w9,") && has(grip, "gripicon::TakeEvent(given, g_icon.load(") &&
                                                                         has(grip, "(gripicon::Words() && !g_keys.load(")},
        {"the Present, after the HUD", xr.find("gripicon::Present(swap);") > xr.find("overlay::FinishFrame(swap);") && xr.find("gripicon::Present(swap);") < xr.find("overlay::NewFrame();")},
        {"the grips' step", has(input, "gripicon::NoteStep(awaited, in, o, jumpPrompt);")},
    };
    int wrong = 0;
    for (const auto& c : checks)
        if (!c.ok)
            std::printf("    not as it should be: %s\n", c.what), ++wrong;
    Report("g12", "the wiring", wrong == 0, "%d of %d wrong", wrong, static_cast<int>(std::size(checks)));
}

// ---- g13 ----
void Table(const std::string& folder) {
    const struct {
        gamebuild::Build build;
        const char* file;
        uint32_t to, flag;
    } builds[] = {{gamebuild::kOriginal, "bf3_mem.exe", 0x0175FCD0, 0x02236210}, {gamebuild::kUpdate1210, "bf3_mem_20261210_update.exe", 0x01807EF0, 0x0223CB80}};
    for (const auto& b : builds) {
        std::vector<uint8_t> image;
        if (!Read(folder + "\\" + b.file, image)) {
            Skip("g13", (std::string("no ") + folder + "\\" + b.file).c_str());
            continue;
        }
        const uint32_t at = gripprompts::At(b.build, kWordsAsked.old, kWordsAsked.now);
        uint8_t code[15] = {};
        if (at - gamebuild::kImageBase + 15 <= image.size())
            std::memcpy(code, &image[at - gamebuild::kImageBase], 15);
        uint32_t to = 0, flag = 0;
        const bool ok = WordsAskedAsRead(code, at, to, flag) && to == b.to && flag == b.flag;
        int passed = 0;
        for (int i : {0, 1, 2, 7, 8, 9, 10}) {
            uint8_t changed[15];
            std::memcpy(changed, code, 15);
            changed[i] ^= 1;
            uint32_t x = 0, y = 0;
            passed += WordsAskedAsRead(changed, at, x, y);
        }
        Report("g13", b.file, ok && passed == 0, "the table asked at %08X: %08X with the flag at %08X; %d changed bytes let through", at, to, flag, passed);
    }
}

// ---- g14 ----
void Cost() {
    Screen s;
    const char* why = nullptr;
    if (!s.Start(D3D_DRIVER_TYPE_HARDWARE) || !WaitReady(s.device, &why)) {
        Skip("g14", "no graphics card here");
        s.Stop();
        return;
    }
    const Camera c = Eyes();
    float at[3];
    Ahead(c, 0, 0, 0.9f, at);  // (as big as it gets: 7 degrees)
    const gripicondraw::Item item = ItemAt(c, at, {Full(Kind::kTap), Button::kGrip, Kind::kTap});
    D3D11_TEXTURE2D_DESC d{};
    d.Width = d.Height = Screen::kSide, d.MipLevels = d.ArraySize = 1, d.Format = DXGI_FORMAT_R24G8_TYPELESS, d.SampleDesc.Count = 1, d.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
    ID3D11Texture2D* depth = nullptr;
    s.device->CreateTexture2D(&d, nullptr, &depth);
    D3D11_QUERY_DESC q{D3D11_QUERY_TIMESTAMP_DISJOINT, 0};
    ID3D11Query *clock = nullptr, *from = nullptr, *till = nullptr;
    s.device->CreateQuery(&q, &clock);
    q.Query = D3D11_QUERY_TIMESTAMP;
    s.device->CreateQuery(&q, &from), s.device->CreateQuery(&q, &till);
    std::vector<double> card, cpu;
    for (int i = 0; i < 60; ++i) {
        s.Paint(kDark4);
        s.ctx->Begin(clock);
        s.ctx->End(from);
        const double t = Seconds();
        gripicondraw::Mask(s.ctx, 0, &item, 1, depth, 0.06f, 1.00001f, kHands);
        gripicondraw::Mask(s.ctx, 1, &item, 1, depth, 0.06f, 1.00001f, kHands);
        gripicondraw::Draw(s.ctx, s.window, &item, 1);
        cpu.push_back((Seconds() - t) * 1000.0);
        s.ctx->End(till);
        s.ctx->End(clock);
        s.ctx->Flush();
        D3D11_QUERY_DATA_TIMESTAMP_DISJOINT dj{};
        UINT64 a = 0, b = 0;
        while (s.ctx->GetData(clock, &dj, sizeof(dj), 0) == S_FALSE)
            Sleep(0);
        while (s.ctx->GetData(from, &a, sizeof(a), 0) == S_FALSE || s.ctx->GetData(till, &b, sizeof(b), 0) == S_FALSE)
            Sleep(0);
        if (!dj.Disjoint && dj.Frequency && i >= 10)
            card.push_back(static_cast<double>(b - a) * 1000.0 / static_cast<double>(dj.Frequency));
    }
    std::sort(card.begin(), card.end()), std::sort(cpu.begin(), cpu.end());
    const double gpu = card.empty() ? -1.0 : card[card.size() / 2], own = cpu[cpu.size() / 2];
    // (Said, and only a miss by ten times fails: another program may have the card busy.)
    Report("g14", "what it costs, both eyes, as big as it gets, its rings going out", gpu >= 0.0 && gpu < 1.0 && own < 1.0, "the graphics card %.3f ms (%s 0.1), the processor %.3f ms", gpu,
           gpu < 0.1 ? "under" : "OVER", own);
    Let(clock), Let(from), Let(till), Let(depth);
    gripicondraw::Release();
    s.Stop();
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 2 && std::strcmp(argv[1], "pictures") == 0)
        g_folder = argv[2];
    if (g_folder.empty()) {
        WordsOfText();
        Which();
        Comes();
        OneAtATime();
        Events();
        Singles();
        Zoomed();
    Places();
        BeforeHands();
    }
    {
        Screen s;
        const char* why = nullptr;
        if (!s.Start(D3D_DRIVER_TYPE_WARP)) {
            Skip("g8", "no software graphics card (WARP) here");
        } else if (const double from = Seconds(); !WaitReady(s.device, &why)) {
            Report("g8", "its shaders and textures", false, "%s", why);
        } else if (!g_folder.empty()) {
            Pictures(s, g_folder);
        } else {
            Report("g8", "its shaders and textures made by code", true, "%.0f ms on a thread of its own", (Seconds() - from) * 1000.0);
            Drawing(s);
            Readable(s);
        }
        gripicondraw::Release();
        s.Stop();
    }
    if (!g_folder.empty())
        return 0;
    Taps();
    Wiring();
    Table(argc > 1 ? argv[1] : "build");
    Cost();
    std::printf("gripicontest: %d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed;
}
