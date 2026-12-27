// The hands on the magazines redone on 2026-12-23 (src/fits1223.h, weapon.txt "fits1223"), without the game:
//   W1  the word: on without its line and with no file (the owner's yes of 2026-12-23), the M416's magazine's hand with it; on with "fits1223 1" or the word alone, off
//       with 0; its line taken out of the text and no other
//   W2  off: every row is the very one asked of (the pointer), the M416's magazine pouch.cpp's own
//   W3  on: a row of the list has its new hand whichever way "fits1221" is, nothing else of the row changed; the same copy each time, its own row told again (RowOf
//       through both words: hands.cpp keeps a gun's chamber by it); a gun with none of them, itself; the MP7's keep their own hand and get a carrying one
//   T1  each table a turn and a move, each bone a turn and in its joint (stretch.h); the MP7's carrying hands their own but for the thumb and the index
//   T2  each table's own header: nothing past 1.5 mm on any hand it was measured on
//   T3  the hand where its gun lets it be taken: a hand closing where its glove is drawn on the seated magazine, or 3 cm from there any way (the M416's 2), takes it, by
//       either hand (src/holdtake.h, through handmag.cpp and pouch.cpp themselves), and has its claim against the pistol grip from how far off it is; a palm turned up as on
//       the handguard doesn't, nor a hand by the front grip
//   C1  the MP7's fingers by the magazine's way (magclose.h) through handmag.cpp itself: a fresh one brought to the grip by either hand has them on its sides till it's
//       carryShut from its seat and stood off within carryOpen; the seated one pulled out the other way; the same by where it is whatever the frame's length
//   C3  the gun or the hand out of sight for a moment: the fingers stay as they were, and catch up in steps; the gun in neither hand: over to the carrying ones
//   C4  a magazine held by its base has the base grip's fingers, not these
//   C2  ... and no bone leaps from frame to frame; the hand that has let go eases from what was drawn last
//   S1  the wiring in skin.cpp, hands.cpp, handmag.cpp and pouch.cpp
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "../src/fits1223.h"
#include "../src/holdtake.h"
#include "../src/magclose.h"
#include "../src/magposes.h"
#include "../src/pouch.h"
#include "../src/stretch.h"
#include "holdsweep/mix.h"

// (log.cpp's, not wanted here: what was said is kept.)
static std::string g_said;
void Log(const char* format, ...) {
    va_list list;
    va_start(list, format);
    char text[1024];
    std::vsnprintf(text, sizeof(text), format, list);
    va_end(list);
    g_said += text, g_said += '\n';
}

namespace {

int g_checks = 0, g_failed = 0;
void Check(bool ok, const char* what) {
    ++g_checks;
    if (!ok)
        ++g_failed;
    std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
}
bool Has(const std::string& text, const char* what) { return text.find(what) != std::string::npos; }
bool Turn(const float* m) {
    for (int i = 0; i < 3; ++i)
        for (int j = i; j < 3; ++j) {
            const float d = m[i * 4] * m[j * 4] + m[i * 4 + 1] * m[j * 4 + 1] + m[i * 4 + 2] * m[j * 4 + 2];
            if (!(std::fabs(d - (i == j ? 1.0f : 0.0f)) < 1e-3f))
                return false;
        }
    const float det = m[0] * (m[5] * m[10] - m[6] * m[9]) - m[1] * (m[4] * m[10] - m[6] * m[8]) + m[2] * (m[4] * m[9] - m[5] * m[8]);
    return std::fabs(det - 1.0f) < 2e-3f && std::isfinite(m[3]) && std::isfinite(m[7]) && std::isfinite(m[11]);
}
bool Say(const char* line) {  // weapon.txt with these lines read: whether every other line is left as it was
    std::string text = std::string("vanknock 1\n") + line + "\nscarh 1\n";
    std::vector<char> buffer(text.begin(), text.end());
    buffer.push_back(0);
    fits1223::Read(buffer.data());
    const std::string after = buffer.data();
    return Has(after, "vanknock 1\n") && Has(after, "\nscarh 1\n") && !Has(after, "fits1223");
}
// The hand's middle on the gun, the magazine seated (handmag.cpp's kHandInGlove).
void Middle(const float* h, float* out) {
    const float m[3] = {0.537f - h[3], 1.098f - h[7], 0.207f - h[11]};
    for (int i = 0; i < 3; ++i)
        out[i] = h[i] * m[0] + h[4 + i] * m[1] + h[8 + i] * m[2];
}
float Apart(const float* a, const float* b) { return std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2])); }

// ---- C: the MP7's, by handmag.cpp ----
constexpr float kGunAt[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
struct Way {
    bool began = false, ended = false, fingers = true;
    float least = 2.0f, most = -1.0f;            // the share's
    float shutOff = 1.0f, openOff = 1.0f;        // the least at carryShut or further, the most within carryOpen (as 1 - share)
    float leap = 0.0f;                           // a finger's tip bone's most in a frame (m), the hand itself left out
    std::vector<std::pair<float, float>> at;     // {how far off, the share}
};
void Note(const handmag::Gun& gun, const handmag::Result& r, Way& w, float (*last)[12], bool& have) {
    if (!r.mag || !r.holding)
        return;
    const float off = magclose::Off(gun, kGunAt, r.magPose);
    w.least = std::min(w.least, r.carry), w.most = std::max(w.most, r.carry);
    if (off >= gun.carryShut)
        w.shutOff = std::min(w.shutOff, r.carry);
    if (off <= gun.carryOpen)
        w.openOff = std::min(w.openOff, 1.0f - r.carry);
    w.at.push_back({off, r.carry});
    const float(*t)[12] = magclose::Fingers(gun, r, BlendAbout);
    for (int b = 0; b < handpose::kBones; ++b) {
        w.fingers = w.fingers && Turn(t[b]);
        if (have) {
            float pivot[3], a[3], c[3];
            handpose::Pivot(b, pivot);
            for (int i = 0; i < 3; ++i) {
                a[i] = t[b][i * 4 + 3], c[i] = last[b][i * 4 + 3];
                for (int k = 0; k < 3; ++k)
                    a[i] += t[b][i * 4 + k] * pivot[k], c[i] += last[b][i * 4 + k] * pivot[k];
            }
            w.leap = std::max(w.leap, Apart(a, c));
        }
        std::memcpy(last[b], t[b], sizeof(last[b]));
    }
    have = true;
}
handmag::Frame Fresh(const handmag::Gun& gun, int side, float dt) {
    handmag::Clear();
    handmag::Frame f{};
    f.gun = &gun, f.side = side, f.dt = dt;
    std::memcpy(f.gunPose, kGunAt, sizeof(kGunAt)), std::memcpy(f.glove, kGunAt, sizeof(kGunAt));
    f.gunTracked = f.left = f.spare = f.handFree = true;
    f.frontGrip[1] = 5.0f;
    f.glove[7] = -3.0f;
    f.squeeze = f.trigger = 0.0f;
    handmag::Update(f);
    return f;
}
// That side's glove holding the magazine that far down the grip's own way.
void GloveDown(const handmag::Gun& gun, int side, float down, float* glove) {
    const float at[12] = {1, 0, 0, 0, 0, 1, 0, -down, 0, 0, 1, 0};
    handmag::GloveFor(gun, at, glove, side);
}
Way In(const handmag::Gun& gun, int side, float dt, float speed) {  // a fresh one from the belly, up to the grip and home
    handmag::Frame f = Fresh(gun, side, dt);
    f.wellEmpty = true;
    GloveDown(gun, side, 0.35f, f.glove);
    handmag::Update(f);
    f.squeeze = 1.0f, f.shoulder = true;
    Way w;
    float last[handpose::kBones][12];
    bool have = false;
    handmag::Result r = handmag::Update(f);
    w.began = r.took;
    Note(gun, r, w, last, have);
    f.shoulder = false;
    for (int i = 0; i < 4000 && !w.ended; ++i) {
        GloveDown(gun, side, std::max(0.35f - speed * dt * static_cast<float>(i), 0.02f), f.glove);
        r = handmag::Update(f);
        w.ended = r.seated;
        Note(gun, r, w, last, have);
    }
    return w;
}
Way Out(const handmag::Gun& gun, int side, float dt, float speed) {  // the seated one taken by the hand and drawn out
    handmag::Frame f = Fresh(gun, side, dt);
    GloveDown(gun, side, 0.0f, f.glove);
    handmag::Update(f);
    f.squeeze = 1.0f;
    Way w;
    float last[handpose::kBones][12];
    bool have = false;
    handmag::Result r = handmag::Update(f);
    w.began = r.grabbed;
    Note(gun, r, w, last, have);
    for (int i = 0; i < 4000; ++i) {
        const float down = speed * dt * static_cast<float>(i);
        if (down > 0.25f)
            break;
        GloveDown(gun, side, down, f.glove);
        r = handmag::Update(f);
        w.ended = w.ended || r.pulledOut;
        f.wellEmpty = f.wellEmpty || r.pulledOut;
        Note(gun, r, w, last, have);
    }
    return w;
}
std::string Read(const char* path) {
    std::ifstream f(path, std::ios::binary);
    std::string s{std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    return s;
}

}  // namespace

int main() {
    using namespace fits1223;
    char what[600];
    Say("fits1221 0");
    Check(On() && State().load() == kAll && kOnByDefault && pouchfit::Fingers() && Has(g_said, "fits1223 1, the default"),
          "W1 on without its line, every gun of the lists and the M416's magazine's hand, said once");
    Say("fits1223 0");
    fits1223::Read(nullptr);
    Check(On() && State().load() == kAll && pouchfit::Fingers(), "W1 on with no file at all as well");
    Say("fits1223 0");
    const bool one = Say("fits1223 1") && On() && Has(g_said, "fits1223 1");
    Say("fits1223 0");
    const bool alone = Say("fits1223") && On();
    const size_t said = g_said.size();
    Say("fits1223 1");
    const bool once = g_said.size() == said;
    const bool zero = Say("fits1223 0") && !On();
    Say("fits12234 0");
    const bool other = On();
    Say("fits1223 0");
    {
        const auto asked = [](const char* line) {
            Say(line);
            return State().load();
        };
        const uint32_t g3 = BitOf("G3A3", 4), kh = BitOf("KH2002", 6), aek = BitOf("AEK-971", 7), mp7 = BitOf("mp7", 3);
        bool named = g3 && kh && aek && mp7 && !BitOf("g3", 2);
        for (const Swap& s : kSwaps)
            named = named && BitOf(s.gun, std::strlen(s.gun));
        for (const Carry& c : kCarries)
            named = named && BitOf(c.gun, std::strlen(c.gun));
        named = named && asked("fits1223 1") == kAll && asked("fits1223 1 -g3a3 -kh2002") == (kAll & ~(g3 | kh)) && Has(g_said, " saiga12k mp7 (weapon.txt") && asked("fits1223 1 aek971, mp7") == (aek | mp7) &&
                asked("fits1223 mp7") == mp7 && !pouchfit::Fingers() && asked("fits1223 0 mp7") == 0;
        static handmag::Gun g3Row{}, m4Row{};
        g3Row.hold = magposes::kG3a3Hold, m4Row.hold = magposes::kM4a1Hold;
        Say("fits1223 1 -g3a3");
        named = named && fits1223::Of(&g3Row) == &g3Row && fits1223::Of(&m4Row) != &m4Row;
        Say("fits1223 1");
        named = named && fits1223::Of(&g3Row) != &g3Row && fits1223::Of(&g3Row)->takeByHold && pouchfit::Fingers();
        Say("fits1223 0");
        Check(named, "W1 gun by gun: every gun of the lists by its name, all but those with a dash, or those alone; the others' hands as before");
    }
    Check(one && alone && once && zero && other && !On(), "W1 on with 1 or the word alone, off with 0; 0 in another word isn't it; said as it changes, once; its line alone taken out");

    static handmag::Gun rows[2][64], plain{};
    static const float kOther[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    bool off = true, on = true, tables = true;
    size_t n = 0;
    for (const Swap& s : kSwaps) {
        for (size_t j = 0; j < n; ++j)
            on = on && kSwaps[j].was != s.was;
        for (int k = 0; k < 2; ++k) {
            handmag::Gun& g = rows[k][n];
            g = handmag::Gun{};
            g.hold = k ? s.was1221 : s.was, g.leverHold = kOther, g.leverTravel = 0.123f, g.grab[1] = -0.1f;
            if (g.hold)
                off = off && fits1223::Of(&g) == &g;
        }
        tables = tables && s.hold && s.fingers && Turn(s.hold) && !stretch::CheckTable(nullptr, s.fingers).bad;
        for (int b = 0; b < handpose::kBones; ++b)
            tables = tables && Turn(s.fingers[b]);
        ++n;
    }
    off = off && fits1223::Of(&mp7rows::kMag) == &mp7rows::kMag && !pouchfit::Fingers() && !pouchfit::Hold(0) && !pouchfit::Hold(1);
    Check(off, "W2 off: every row is the very one asked of, and the M416's magazine's hand pouch.cpp's own");
    float pouchWas[12], pouchNow[12];
    float seated[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    pouch::GloveFor(seated, pouchWas, 0);
    Say("fits1223 1");
    for (size_t i = 0; i < n; ++i)
        for (int k = 0; k < 2; ++k) {
            const handmag::Gun& g = rows[k][i];
            if (!g.hold)
                continue;
            const handmag::Gun* a = fits1223::Of(&g);
            on = on && a != &g && a == fits1223::Of(&g) && fits1223::RowOf(a) == &g && a->hold == kSwaps[i].hold && a->fingers == kSwaps[i].fingers && a->leverHold == kOther && a->leverTravel == 0.123f &&
                 a->grab[1] == -0.1f && (a->carryFingers != nullptr) == !std::strcmp(kSwaps[i].gun, "KH2002");
        }
    // (Both words at once: a copy of a copy, its own row told through both.)
    fits1221::Read("fits1221 1\n");
    static handmag::Gun real{};
    real.hold = magposes::kM4a1Hold, real.fingers = magposes::kM4a1Fingers;
    const handmag::Gun* both = fits1223::Of(fits1221::Of(&real));
    on = on && both != &real && fits1221::RowOf(fits1223::RowOf(both)) == &real && both->hold == fits1223::Of(&real)->hold;
    fits1221::Read("");
    on = on && fits1223::Of(&plain) == &plain && fits1223::Of(nullptr) == nullptr && fits1223::RowOf(nullptr) == nullptr && fits1223::RowOf(&plain) == &plain;
    std::snprintf(what, sizeof(what), "W3 on: each of the list's %d hands on its magazine whichever way fits1221 is, nothing else of the row changed, its own row told again; a gun with none, itself", static_cast<int>(n));
    Check(on && n > 0, what);
    bool carries = std::size(kCarries) == 3;
    static handmag::Gun kh{};
    kh.hold = magposes::kKh2002Hold, kh.fingers = magposes::kKh2002Fingers;
    for (const handmag::Gun* g : {&mp7rows::kMag, &mp7xrows::kMag, static_cast<const handmag::Gun*>(&kh)}) {
        const handmag::Gun* a = fits1223::Of(g);
        carries = carries && a != g && (g == &kh || (a->hold == g->hold && a->fingers == g->fingers)) && a->carryFingers && a->carryOpen >= 0.0f && a->carryShut > a->carryOpen && a->way == g->way && !g->carryFingers;
        if (!a->carryFingers)
            continue;
        tables = tables && !stretch::CheckTable(nullptr, a->carryFingers).bad;
        for (int b = 0; b < handpose::kBones; ++b) {
            float d = 0.0f;
            for (int i = 0; i < 12; ++i)
                d = std::max(d, std::fabs(a->carryFingers[b][i] - a->fingers[b][i]));
            const int finger = handpose::FingerOf(b);
            tables = tables && Turn(a->carryFingers[b]) && (finger == 0 || finger == 1 || d < 2e-4f);
        }
    }
    Check(carries, "W3 on: the MP7's two magazines keep their hand and get a carrying one beside it, the KH2002's its new hand's");
    pouch::GloveFor(seated, pouchNow, 0);
    const bool pouchOn = pouchfit::Fingers() == kPouchFingers && std::memcmp(pouchWas, pouchNow, sizeof(pouchWas)) != 0;
    float pouchHold[12], pouchRight[12], mirrored[12];
    pouch::GloveFor(seated, pouchRight, 1);
    std::memcpy(mirrored, pouchNow, sizeof(mirrored));
    for (int i : {1, 2, 3, 4, 8})
        mirrored[i] = -mirrored[i];
    float mirrorOff = 0.0f;
    for (int i = 0; i < 12; ++i)
        mirrorOff = std::max(mirrorOff, std::fabs(mirrored[i] - pouchRight[i]));
    pouch::GetHold(pouchHold);
    Say("fits1223 0");
    pouch::GloveFor(seated, pouchNow, 0);
    Check(pouchOn && mirrorOff < 1e-4f && !std::memcmp(pouchWas, pouchNow, sizeof(pouchWas)) && std::memcmp(pouchHold, kPouchHold, sizeof(pouchHold)) != 0,
          "W3 the M416's magazine: its fitted hand with the word, the right's its mirror image, pouch.cpp's own again without; the hold the guns with none of their own start from untouched");
    tables = tables && Turn(kPouchHold) && !stretch::CheckTable(nullptr, kPouchFingers).bad;
    Check(tables, "T1 each table a turn and a move, each bone a turn and in its joint; the MP7's carrying hands their own hand's but for the thumb and the index");

    // T2: the headers' own words.
    {
        const std::string list = ::Read("src/fits1223_tables.h");
        int headers = 0, past = 0;
        std::string bad;
        for (size_t at = list.find("#include \"magposes/f1223/"); at != std::string::npos; at = list.find("#include \"magposes/f1223/", at + 1)) {
            const std::string name = list.substr(at + 10, list.find('"', at + 10) - at - 10), whole = ::Read(("src/" + name).c_str());
            ++headers;
            const size_t most = whole.find("the deepest anywhere ");
            const float mm = most == std::string::npos ? 99.0f : std::strtof(whole.c_str() + most + 21, nullptr);
            if (!(mm <= 1.5f))
                ++past, bad += " " + name;
        }
        std::snprintf(what, sizeof(what), "T2 each of the %d headers says its deepest on every hand it was measured on, none past 1.5 mm%s", headers, bad.c_str());
        if (list.empty())
            std::printf("SKIP  T2 (run from the project folder)\n");
        else
            Check(headers > 0 && !past, what);
    }

    // C: the MP7's two hands on their way, both magazines.
    Say("fits1223 1");
    for (const handmag::Gun* row : {&mp7rows::kMag, &mp7xrows::kMag})
        for (int side = 0; side < 2; ++side) {
            const handmag::Gun& gun = *fits1223::Of(row);
            const Way in = In(gun, side, 1.0f / 72.0f, 0.5f), out = Out(gun, side, 1.0f / 72.0f, 0.5f), slow = Out(gun, side, 1.0f / 90.0f, 0.1f);
            const bool opens = gun.carryShut > 0.001f;
            // (By where it is alone: each frame's share the one its distance gives, in, out and slow.)
            float by = 0.0f;
            for (const Way* w : {&in, &out, &slow})
                for (const auto& a : w->at)
                    by = std::max(by, std::fabs(a.second - magclose::Share(gun, a.first)));
            std::snprintf(what, sizeof(what),
                          "C1 the MP7's %s magazine, the %s hand: brought in (%d %d): on its sides from %.1f cm off (%.2f), stood off within %.1f cm (%.2f left); drawn out (%d %d): %.2f and %.2f; at every frame by "
                          "where it is alone (%.4f)",
                          row == &mp7rows::kMag ? "regular" : "extended", side ? "right" : "left", in.began, in.ended, gun.carryShut * 100.0f, in.shutOff, gun.carryOpen * 100.0f, 1.0f - in.openOff, out.began, out.ended,
                          out.shutOff, 1.0f - out.openOff, by);
            Check(opens && in.began && in.ended && out.began && out.ended && in.shutOff > 0.999f && out.shutOff > 0.999f && (gun.carryOpen <= 0.0f || (in.openOff > 0.999f && out.openOff > 0.999f)) && by < 1e-4f && in.most > 0.999f &&
                      out.most > 0.999f,
                  what);
            std::snprintf(what, sizeof(what), "C2 ... and its fingers whole all the way, a joint's most in a frame %.1f mm brought in at 0.5 m/s, %.1f drawn out at that, %.1f at 0.1", in.leap * 1000.0f, out.leap * 1000.0f, slow.leap * 1000.0f);
            Check(in.fingers && out.fingers && slow.fingers && in.leap < 0.02f && out.leap < 0.008f && slow.leap < 0.002f, what);
            // (Let go of: hands.cpp eases from the table as it was drawn last.)
            handmag::Result r{};
            r.side = side, r.holding = true, r.carry = 0.4f;
            float was[12];
            std::memcpy(was, magclose::Fingers(gun, r, BlendAbout)[17], sizeof(was));
            handmag::Result gone{};
            gone.side = side;
            Check(!std::memcmp(magclose::Fingers(gun, gone, BlendAbout)[17], was, sizeof(was)), "C2 let go of, its fingers stay where they were drawn last for the hand easing off them");
        }
    // C3: 3 cm out of the grip (none of the carrying hand there), a frame without the gun, then one without the hand; then the magazine carried on, the gun in neither hand.
    for (int side = 0; side < 2; ++side) {
        const handmag::Gun& gun = *fits1223::Of(&mp7rows::kMag);
        handmag::Frame f = Fresh(gun, side, 1.0f / 72.0f);
        GloveDown(gun, side, 0.0f, f.glove);
        handmag::Update(f);
        f.squeeze = 1.0f;
        handmag::Result r = handmag::Update(f);
        const auto go = [&](float from, float to) {
            float most = 0.0f, last = r.carry;
            for (int i = 1; i <= 40; ++i) {
                GloveDown(gun, side, from + (to - from) * static_cast<float>(i) / 40.0f, f.glove);
                r = handmag::Update(f);
                f.wellEmpty = f.wellEmpty || r.pulledOut;
                most = std::max(most, std::fabs(r.carry - last)), last = r.carry;
            }
            return most;
        };
        go(0.0f, 0.03f);
        const float before = r.carry;
        f.gunTracked = false;
        r = handmag::Update(f);
        const float gunGone = r.carry;
        const bool held = r.holding && !r.mag;
        f.gunTracked = true, f.left = false;
        r = handmag::Update(f);
        const float handGone = r.carry;
        f.left = true;
        r = handmag::Update(f);
        const float back = r.carry;
        // (Out of sight while it's drawn clear: seen again there, over in steps.)
        f.gunTracked = false;
        const float hidden = go(0.03f, 0.20f), kept = r.carry;
        f.gunTracked = true;
        const float seen = go(0.20f, 0.20f), after = r.carry;
        // (Back by the grip, where it's stood off, then the gun out of both hands before it's seen clear.)
        magclose::Now(gun, f, [&] {
            handmag::Result low = r;
            low.grabbed = true, low.mag = true;
            std::memcpy(low.magPose, kGunAt, sizeof(kGunAt));
            return low;
        }());
        r.carry = 0.0f, f.gunTracked = false, f.carried = true;
        const float carriedStep = go(0.20f, 0.20f), carried = r.carry;
        const float step = 1.0f / 72.0f / magclose::kCatchUp + 1e-4f;
        std::snprintf(what, sizeof(what),
                      "C3 the MP7's fingers, the %s hand, 3 cm out %.2f; the gun lost for a frame (held %d) %.2f, the hand %.2f, back %.2f; drawn clear unseen %.2f, seen again %.2f in steps of %.3f; "
                      "the gun out of both hands by the grip %.2f in steps of %.3f",
                      side ? "right" : "left", before, held, gunGone, handGone, back, kept, after, seen, carried, carriedStep);
        Check(held && before == 0.0f && gunGone == 0.0f && handGone == 0.0f && back == 0.0f && hidden == 0.0f && kept == 0.0f && after == 1.0f && seen <= step  && carried == 1.0f && carriedStep <= step, what);
    }
    {
        handmag::Gun based = *fits1223::Of(&kh);
        handmag::Result r{};
        r.holding = true;
        const bool side = magclose::Goes(based, r);
        based.baseFingers = magposes::kKh2002Fingers, r.byBase = true;
        const bool base = magclose::Goes(based, r);
        r.byBase = false;
        Check(side && !base && magclose::Goes(based, r) && !magclose::Goes(mp7rows::kMag, r), "C4 held by its base it has the base grip's fingers, by its side these; a gun with none, its own");
    }
    // T3: each gun's seated magazine taken where its hand is drawn on it, by handmag.cpp and pouch.cpp themselves.
    {
        bool taken = true, claims = true, not_ = true, old = false;
        std::string text;
        static handmag::Gun rowsBy[std::size(kSwaps)];
        for (size_t i = 0; i < std::size(kSwaps); ++i) {
            handmag::Gun& row = rowsBy[i];
            row.hold = kSwaps[i].was, row.fingers = kSwaps[i].fingers;
            std::memcpy(row.grab, kSwaps[i].grab, sizeof(row.grab));
            row.top[1] = 0.02f, row.top[2] = row.grab[2], row.lever[1] = 5.0f, row.mouth = -0.05f;
            const handmag::Gun& gun = *fits1223::Of(&row);
            int got = 0, all = 0;
            float far_ = 0.0f;
            for (int side = 0; side < 2; ++side)
                for (int k = 0; k < 7; ++k) {
                    handmag::Frame f = Fresh(gun, side, 1.0f / 72.0f);
                    handmag::GloveFor(gun, kGunAt, f.glove, side);
                    if (k)
                        f.glove[(k - 1) / 2 * 4 + 3] += k % 2 ? 0.03f : -0.03f;
                    handmag::Update(f);
                    float apart = -1.0f;
                    claims = claims && handmag::Claims(gun, f.gunPose, f.glove, nullptr, side, &apart) && apart <= (k ? 0.0301f : 0.001f);
                    far_ = std::max(far_, apart);
                    f.squeeze = 1.0f;
                    ++all, got += handmag::Update(f).grabbed;
                }
            taken = taken && got == all && all == 14;
            std::snprintf(what, sizeof(what), " %s %d/%d", kSwaps[i].gun, got, all), text += what;
            // The same row as it was, its new hand's place: the reason for it (some of them, at least, weren't taken there).
            handmag::Gun without = gun;
            without.takeByHold = false;
            for (int k = 0; k < 7; ++k) {
                handmag::Frame f = Fresh(without, 0, 1.0f / 72.0f);
                handmag::GloveFor(gun, kGunAt, f.glove, 0);
                if (k)
                    f.glove[(k - 1) / 2 * 4 + 3] += k % 2 ? 0.03f : -0.03f;
                handmag::Update(f);
                f.squeeze = 1.0f;
                old = old || !handmag::Update(f).grabbed;
            }
            // Not from 6 cm off its place ahead of it, nor by a front grip nearer than it is.
            handmag::Frame f = Fresh(gun, 0, 1.0f / 72.0f);
            handmag::GloveFor(gun, kGunAt, f.glove, 0);
            float at[3];
            Middle(gun.hold, at);
            const float ahead = 0.051f + std::max(0.0f, kGunAt[11] + gun.grab[2] + 0.046f - at[2] - 0.051f);
            f.glove[11] += ahead;
            handmag::Update(f);
            f.squeeze = 1.0f;
            not_ = not_ && !handmag::Update(f).grabbed;
        }
        int pouchGot = 0;
        for (int side = 0; side < 2; ++side)
            for (int k = 0; k < 7; ++k) {
                float glove[12];
                pouch::GloveFor(kGunAt, glove, side);
                if (k)
                    glove[(k - 1) / 2 * 4 + 3] += k % 2 ? 0.02f : -0.02f;
                pouchGot += pouch::OnSeated(kGunAt, glove, side);
            }
        const float palmUp = holdtake::Off(kSwaps[0].hold, kSwaps[0].hold, kSwaps[0].hold, 0.6f, 0.5f, 1.0f);
        std::snprintf(what, sizeof(what), "T3 squeezed where its glove is drawn, or 3 cm from there any way, by either hand, the seated magazine is taken:%s M416 %d/14 (2 cm); its claim how far off it is %d; 5 cm ahead of it not %d",
                      text.c_str(), pouchGot, claims, not_);
        Check(taken && claims && not_ && old && pouchGot == 14 && palmUp == holdtake::kNever, what);
    }
    Say("fits1223 0");

    const std::string skin = ::Read("src/skin.cpp"), hands = ::Read("src/hands.cpp"), handmagText = ::Read("src/handmag.cpp"), pouchText = ::Read("src/pouch.cpp");
    if (skin.empty() || hands.empty())
        std::printf("SKIP  S1 (run from the project folder)\n");
    else {
        Check(Has(skin, "fits1223::Read(text);") && Has(skin, "fits1223::Read(nullptr);") && Has(skin, "return fits1223::Of(fits1221::Of(mag->gun));") && Has(skin, "return fits1223::Of(TogetherAlt(mag->altGun));"),
              "S1 skin.cpp reads the word with the file and without one, and gives the rows through it");
        Check(Has(hands, "magclose::Goes(*magGun, heldMag) ? magclose::Fingers(*magGun, heldMag, BlendAbout)") && Has(hands, "heldFlap.fingers ? heldFlap.fingers : pouchfit::On(magazine, 0)") &&
                  Has(hands, "pouchfit::AtOnce(s_held, magazine, 0);") && Has(hands, "heldTable, pouchfit::On(magazine, 1));") && Has(hands, "pouchfit::AtOnce(s_heldRight, magazine, 1);") &&
                  Has(hands, "magazine.side == 0 && !pouchOwn") && Has(hands, "dryRow = magGun ? fits1221::RowOf(fits1223::RowOf(magGun)) : nullptr;") && Has(hands, "dryRow != s_dryGun") && Has(handmagText, "r.carry = magclose::Now(") &&
                  Has(pouchText, "pouchfit::Hold(side)"),
              "S1 hands.cpp draws them, handmag.cpp says how far over, pouch.cpp holds the M416's");
    }
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
