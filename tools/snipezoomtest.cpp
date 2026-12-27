// Night Shift's sniper zoom (src/snipezoom.h) and the level's two words of weapon.txt (src/nightwords.h), without the game. PASS or FAIL; the exit code
// is the number failed.
//   Z1  the M40A5 not one of the mod's own guns: zoomed exactly while the other hand's trigger is pulled; the eye asks nothing; no other gun, not with
//       the word off
//   Z2  ... one of the mod's own: zoomed exactly while the signal asks for it (In::eye); the trigger asks nothing
//   Z3  let go for a reload, a scene, a seat, the pause menu, a trigger with something else to do, whichever way it was asked (every one of them alone)
//   Z4  an eye at the eyepiece: behind it, near its line; taken nearer than it's let go of; never from the side, from ahead or from a NaN
//   Z5  the reload's wait: from X down till the rounds are in and 0.3 s more; a full magazine none; the bolt's own shots none; shot dry its own; never for ever
//   Z6  the pause menu's: from the Escape till a new asking; the same pull carried through never zooms
//   Z7  the whole of a fight: zoomed, a shot, the bolt, X, the reload, zoomed again by the trigger still held
//   Z8  the eyes' note: this gun's body alone, forgotten 0.2 s after it was last held
//   G5-G7  the lamps he shoots out beside the light, the light watched before the level asks for it, the search's chunks
//   G1-G4  the infrared signal through the mod's own scope: its check known, the scope on it, the zoom after all, when it's looked for (signalscope.h)
//   R1-R3  the M40A5's row against the other tables that have it, and its word (m40a5rows.h)
//   W3  "snipezoom 2", a test's eye
//   W1  the words: on with no line, off with a 0, never taken from another line ("zoom 1", "mp7 1", "mp7mag 0"); each change said once
//   S1  the level's own switch to the MP7 with every gun put away: into a hand (scriptgun.h); S2 which one
//   W2  skin.cpp: read before "zoom"; input.cpp: hooked once at the zoom's mapping, after the free hands' own rule and before the seat's; hands.cpp's note

#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <limits>
#include <sstream>
#include <string>

#include "../src/gunprofile.h"
#include "../src/irnvsight.h"
#include "../src/m40a5rows.h"
#include "../src/nightwords.h"
#include "../src/recoilguns.h"
#include "../src/shaperecipes.h"
#include "../src/signalscope.h"
#include "../src/stockhold.h"
#include "../src/turnbolts.h"

namespace {
using namespace snipezoom;
int g_failed = 0, g_counted = 0;
void Check(bool ok, const char* id, const char* what) {
    ++g_counted, g_failed += !ok;
    std::printf("%s %s %s\n", ok ? "PASS" : "FAIL", id, what);
}
std::string Read(const char* path) {
    std::ifstream f(path, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    std::string out;
    for (char c : s.str())
        if (c != '\r')
            out += c;
    return out;
}
In Asked(bool held) {
    In in;
    in.gun = true, in.held = held, in.eye = held, in.pull = !held;
    return in;
}
}  // namespace

int main() {
    char line[240];
    {
        int wrong = 0;
        for (int bits = 0; bits < 32; ++bits) {
            In in;
            in.on = bits & 1, in.gun = bits & 2, in.held = false, in.eye = bits & 8, in.pull = bits & 16;
            wrong += (Decide(in) == Why::kZoom) != ((bits & 1) && (bits & 2) && (bits & 16));
        }
        Check(wrong == 0, "Z1", "the game's own M40A5: zoomed exactly with the word on, this gun in hand and the other hand's trigger pulled, whatever an eye does");
        wrong = 0;
        for (int bits = 0; bits < 32; ++bits) {
            In in;
            in.on = bits & 1, in.gun = bits & 2, in.held = true, in.eye = bits & 8, in.pull = bits & 16;
            wrong += (Decide(in) == Why::kZoom) != ((bits & 1) && (bits & 2) && (bits & 8));
        }
        Check(wrong == 0, "Z2", "the mod's own M40A5: the game's zoom exactly while the infrared signal asks for it, whatever the trigger does");
    }
    {
        bool ok = true;
        for (bool held : {false, true}) {
            struct { bool In::*what; Why why; } const stops[] = {{&In::busy, Why::kBusy}, {&In::reload, Why::kReload}, {&In::scene, Why::kScene}, {&In::seat, Why::kSeat}, {&In::menu, Why::kMenu}};
            for (const auto& s : stops) {
                In in = Asked(held);
                ok = ok && Decide(in) == Why::kZoom;
                in.*s.what = true;
                ok = ok && Decide(in) == s.why && *Name(s.why);
            }
        }
        Check(ok, "Z3", "let go for a reload, a scene, a seat, the pause menu and a hand with something else to do, each alone, both ways of asking");
    }
    {
        const auto at = [](float x, float y, float behind, bool was) {
            const float p[3] = {kEyepiece[0] + x, kEyepiece[1] + y, kEyepiece[2] - behind};
            return AtGlass(p, was);
        };
        const float nan = std::numeric_limits<float>::quiet_NaN();
        const float bad[3] = {nan, 0.1035f, 0.35f}, badZ[3] = {0.0f, 0.1035f, nan};
        const bool takes = at(0, 0, 0.05f, false) && at(0.02f, -0.02f, 0.05f, false) && at(0, 0, 0.0f, false) && at(0, 0, 0.14f, false) && at(0, 0, -0.01f, false);
        const bool keeps = at(0.04f, 0, 0.05f, true) && !at(0.04f, 0, 0.05f, false) && at(0, 0, 0.19f, true) && !at(0, 0, 0.19f, false);
        const bool never = !at(0.05f, 0, 0.05f, true) && !at(0, 0, 0.25f, true) && !at(0, 0, -0.05f, true) && !at(0, 0.065f, 0.05f, false) && !AtGlass(bad, true) && !AtGlass(badZ, true);
        Check(takes && keeps && never, "Z4", "an eye at the eyepiece: within 3 cm of its line and 15 behind it taken, 4.5 and 20 let go of; the other eye 6.5 cm beside it never");
    }
    {
        Reload r;
        bool ok = !Reloading(r, false, 7, 11, 1000) && Reloading(r, true, 7, 11, 1100) && Reloading(r, false, 7, 11, 2000) && Reloading(r, false, 7, 11, 4000);
        ok = ok && Reloading(r, false, 11, 11, 4100) && Reloading(r, false, 11, 11, 4390) && !Reloading(r, false, 11, 11, 4401);
        Reload full, shot, dry, lost, unread;
        const bool none = !Reloading(full, false, 11, 11, 0) && !Reloading(full, true, 11, 11, 10) && !Reloading(full, true, 11, 11, 20);
        const bool bolt = !Reloading(shot, false, 5, 11, 0) && !Reloading(shot, false, 4, 11, 500) && !Reloading(shot, false, 3, 11, 900);
        const bool empty = !Reloading(dry, false, 1, 11, 0) && Reloading(dry, false, 0, 11, 100) && Reloading(dry, false, 0, 11, 5000) && Reloading(dry, false, 10, 11, 5500) &&
                           !Reloading(dry, false, 10, 11, 5900);
        const bool ends = Reloading(lost, true, 3, 11, 0) && Reloading(lost, true, 3, 11, 4500) && !Reloading(lost, true, 3, 11, 4700) && !Reloading(lost, false, 3, 11, 4800) &&
                          Reloading(unread, true, -1, 11, 0) && !Reloading(unread, false, -1, 11, 4700);
        Check(ok && none && bolt && empty && ends, "Z5", "a reload: from X down till its rounds are in and 0.3 s more; none on a full magazine or a shot; shot dry, the game's own; at most 4.6 s (6 dry)");
    }
    {
        Menu m;
        const bool ok = !InMenu(m, false, true) && InMenu(m, true, true) && InMenu(m, false, true) && InMenu(m, false, true) && !InMenu(m, false, false) && !InMenu(m, false, true);
        Menu quiet;
        const bool wasUp = !InMenu(quiet, false, false) && InMenu(quiet, true, false) && !InMenu(quiet, false, false);
        Check(ok && wasUp, "Z6", "the pause menu: from the Escape on the pull held through it zooms nothing, a new one does");
    }
    {
        Reload r;
        In in = Asked(false);
        const auto step = [&](bool x, int loaded, unsigned long long now) {
            in.reload = Reloading(r, x, loaded, 11, now);
            return Decide(in);
        };
        const bool ok = step(false, 10, 0) == Why::kZoom && step(false, 9, 500) == Why::kZoom && step(false, 9, 1500) == Why::kZoom && step(true, 9, 2000) == Why::kReload &&
                        step(false, 9, 3000) == Why::kReload && step(false, 11, 4500) == Why::kReload && step(false, 11, 4900) == Why::kZoom;
        Check(ok, "Z7", "zoomed, a shot and the bolt zoomed still, X: let go till the rounds are in, zoomed again with the trigger held throughout");
    }
    {
        const float eyes[2][3] = {{0.065f, 0.1035f, 0.34f}, {0.0f, 0.1035f, 0.34f}}, far[2][3] = {{0.03f, 0.3f, 0.1f}, {-0.03f, 0.3f, 0.1f}};
        bool ok = !HeldNow(5000);
        NoteEyes(12768, true, eyes, 5000);
        ok = ok && !HeldNow(5000);
        NoteEyes(kBody, true, eyes, 5000);
        ok = ok && HeldNow(5000) && HeldNow(5200) && !HeldNow(5201) && g_eye.load();
        NoteEyes(kBody, false, eyes, 5300);
        ok = ok && HeldNow(5300) && !g_eye.load();
        NoteEyes(kBody, true, far, 5400);
        ok = ok && !g_eye.load();
        Check(ok, "Z8", "the eyes' note: only the M40A5's body (14127), either eye, only in a hand, forgotten in 0.2 s");
    }
    {
        nightwords::Words w;
        bool ok = On() && nightwords::Mp7x() && !w.Take("zoom 1") && !w.Take("mp7 1") && !w.Take("mp7mag 0") && !w.Take("snipezoomed 0") && !w.Take("sound mag_mp7x 0") && w.snipeZoom && w.mp7x;
        int said = 0;
        const auto say = [&](const char*) { ++said; };
        w.Apply(say);
        ok = ok && said == 0 && w.Take("snipezoom 0") && w.Take("  mp7x\t0\r") && !w.snipeZoom && !w.mp7x;
        w.Apply(say), w.Apply(say);
        ok = ok && said == 2 && !On() && !nightwords::Mp7x();
        nightwords::Words on;
        ok = ok && on.Take("snipezoom") && on.Take("mp7x 1") && on.snipeZoom && on.mp7x;
        nightwords::Words{}.Apply(say);
        ok = ok && said == 4 && On() && nightwords::Mp7x();
        Check(ok, "W1", "\"snipezoom\" and \"mp7x\": on with no line or a 1 or alone, off with a 0, no other word's line; each change said once");
    }
    {
        // S1: the level's own MP7 with every gun put away (scriptgun.h).
        holster::ArriveOut at;
        at.arrival = holster::Arrival::kAtPlace, at.event.what = holster::What::kCameAway, at.event.why = holster::Why::kNone;
        holster::ArriveIn in;
        in.stowed = true;
        const bool mine = scriptgun::IntoHand(at, in, "MP7", true);
        bool never = !scriptgun::IntoHand(at, in, "MP7", false) && !scriptgun::IntoHand(at, in, "M40A5", true) && !scriptgun::IntoHand(at, in, nullptr, true);
        for (int k = 0; k < 6; ++k) {
            holster::ArriveOut o = at;
            holster::ArriveIn i = in;
            if (k == 0) i.stowed = false;
            if (k == 1) i.take = true;
            if (k == 2) i.newLife = true;
            if (k == 3) i.lying = true;
            if (k == 4) o.arrival = holster::Arrival::kHand;  // (a pick, a draw)
            if (k == 5) o.event.why = holster::Why::kOpened;  // (a draw whose hand opened)
            never = never && !scriptgun::IntoHand(o, i, "MP7", true);
        }
        nightwords::Words w;
        w.Take("scriptgun 0");
        int said = 0;
        w.Apply([&](const char*) { ++said; });
        const bool off = !scriptgun::IntoHand(at, in, "MP7", true) && said == 1;
        nightwords::Words{}.Apply([](const char*) {});
        const std::string hands = Read("src/hands.cpp");
        const bool hooked = hands.empty() || hands.find("if (!knifeSwitch && scriptgun::IntoHand(out, in,") != std::string::npos;
        // S2: whose hand.
        const auto side = [](int heldBy, bool mirror, bool leftSeen, bool rightSeen, bool leftEmpty, bool rightEmpty) {
            holster::Settings set;
            holster::ArriveIn i;
            holster::State st;
            set.mirror = mirror, st.heldBy = heldBy, i.placed[0] = leftSeen, i.placed[1] = rightSeen, st.handEmpty[0] = leftEmpty, st.handEmpty[1] = rightEmpty;
            return scriptgun::Side(set, i, st);
        };
        const bool his = side(1, false, true, true, true, true) == 1 && side(0, false, true, true, true, true) == 0 && side(-1, false, true, true, true, true) == 1 &&
                         side(-1, true, true, true, true, true) == 0;
        const bool other = side(1, false, true, false, true, true) == 0 && side(1, false, true, true, true, false) == 0 && side(0, false, false, true, true, true) == 1 &&
                           side(1, false, false, false, true, true) == 1;
        const bool sided = hands.empty() || hands.find("out.side = scriptgun::Side(g_holsterSet, in, g_holster)") != std::string::npos;
        Check(his && other && sided, "S2", "... into the hand he last held a gun with, left or right (none yet: his mirrored body's); the other if that one is unseen or full; neither seen: the right");
        Check(mine && never && off && hooked && scriptgun::IntoHand(at, in, "MP7", true), "S1",
              "Night Shift's MP7, selected by the level with every gun put away: into a hand; no other gun, kit, pick, draw, take or new life; \"scriptgun 0\": at its holster");
    }
    {
        // G1-G4: the infrared signal through the mod's own scope (signalscope.h).
        namespace ss = signalscope;
        float f[ss::kFloats] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, ss::kLight[0], ss::kLight[1], ss::kLight[2], 0};
        const auto word = [&](size_t at, uint32_t v) { std::memcpy(&f[at], &v, sizeof(v)); };
        // Its data as the file has it from its transform on: Enabled, its components, their count, Delay, RunOnce, FOV, Weapon, ZoomLevel, the two distances, the flags.
        word(16, 0), word(17, 0x12345670), word(18, 0), word(19, 0), word(20, 0), f[21] = 5.0f, word(22, 0x23456780), word(23, 1), word(24, 0), word(25, 0), word(26, 1);
        bool ok = ss::ZoomAt(f) == 23;
        word(23, 0);
        ok = ok && ss::ZoomAt(f) == -1 && ss::ZoomAt(f, true) == 23;  // (ours, written)
        word(23, 1);
        const struct { size_t at; uint32_t v; } wrong[] = {{23, 2}, {22, 0}, {22, 0x23456781}, {24, 1}, {26, 0}, {26, 0x101}, {21, 0}, {12, 0}, {0, 0}};
        for (const auto& w : wrong) {
            uint32_t was;
            std::memcpy(&was, &f[w.at], 4);
            word(w.at, w.v);
            ok = ok && ss::ZoomAt(f, true) == -1;
            word(w.at, was);
        }
        word(26, 0xCDCD0001);  // (what's in the two bytes after the flags doesn't count)
        Check(ok && ss::ZoomAt(f) == 23, "G1", "the light's check known by its place, angle, weapon, no distances and flags, its ZoomLevel found; any one of them another: left alone");

        const float eye[3] = {-190.7f, 106.5f, 190.5f}, away[3] = {-268.0f, 66.0f, 120.0f};
        const float dx = ss::kLight[0] - eye[0], dy = ss::kLight[1] - eye[1], dz = ss::kLight[2] - eye[2];
        const float yaw = std::atan2(-dx, dz), pitch = std::atan2(dy, std::sqrt(dx * dx + dz * dz)), deg = 3.14159265f / 180.0f;
        const float nan3[3] = {std::numeric_limits<float>::quiet_NaN(), 0, 0};
        Check(ss::AtNest(eye) && !ss::AtNest(away) && !ss::AtNest(nan3) && ss::OnLight(eye, yaw, pitch, 4) && ss::OnLight(eye, yaw + 6.2831853f, pitch, 4) &&
                  ss::OnLight(eye, yaw, pitch + 3.9f * deg, 4) && !ss::OnLight(eye, yaw, pitch + 4.1f * deg, 4) && !ss::OnLight(eye, yaw + 8 * deg, pitch, 4) &&
                  !ss::OnLight(eye, yaw + 3.14159f, pitch, 4) && !ss::OnLight(eye, -yaw, pitch, 4),
              "G2", "the scope on the light: from the nest alone, within 4 degrees any way (the check's own 5)");

        ss::Pulse p;
        int pressed = 0, begun = 0;
        bool was = false, early = false;
        for (unsigned long long t = 100; t < 60100; t += 10) {
            // The eye on the light throughout, but for while the zoom takes the gun away.
            const bool z = p.Zoom(!was, true, t);
            early = early || (z && t < 4100);
            pressed += z, begun += z && !was, was = z;
        }
        ss::Pulse q;
        bool quick = !q.Zoom(true, false, 1000) && !q.Zoom(true, false, 2490) && q.Zoom(true, false, 2500) && q.Now(2600) && q.Zoom(false, false, 3190) && !q.Zoom(false, false, 3200);
        quick = quick && !q.Zoom(true, false, 3300) && !q.Zoom(false, false, 4700) && !q.Zoom(true, false, 4710) && !q.Zoom(true, false, 6200) && q.Zoom(true, false, 6210);
        ss::Pulse off;
        bool never = false;
        for (unsigned long long t = 0; t < 30000; t += 10)
            never = never || off.Zoom(false, false, t);
        ss::Pulse again = p;
        again.Zoom(false, true, 60200);
        const bool forgets = !again.Zoom(true, true, 75000) && again.Zoom(true, true, 79000);
        std::snprintf(line, sizeof(line), "the game's zoom after all: %d times 0.7 s in a minute on the light (%d ms), none in its first 4 s, 1.5 with no check found, never off the light", begun,
                      pressed * 10);
        Check(!early && begun == 6 && pressed == 6 * 70 && quick && !never && forgets, "G3", line);  // (three soon, by 13.5 s, then one each 12.7 s)

        // G5: the scope on the lamp 2 degrees from the light, a round at it every 4 s, then only looked at.
        const auto look = [&](const float at[3], float& y, float& pi) {
            const float ex = at[0] - eye[0], ey = at[1] - eye[1], ez = at[2] - eye[2];
            y = std::atan2(-ex, ez), pi = std::atan2(ey, std::sqrt(ex * ex + ez * ez));
        };
        float ly = 0, lp = 0, my = 0, mp = 0;
        look(ss::kLamps[0], ly, lp), look(ss::kLamps[1], my, mp);
        const bool lamps = ss::OnLight(eye, ly, lp, 4) && ss::AtLamp(eye, ly, lp) && ss::AtLamp(eye, my, mp) && !ss::AtLamp(eye, yaw, pitch) &&
                           !ss::AtLamp(eye, yaw + 0.5f * deg, pitch + 0.5f * deg) && !ss::AtLamp(eye, yaw - 0.5f * deg, pitch - 0.5f * deg);
        bool shooting = false, sooner = false, later = false;
        for (bool found : {true, false}) {
            ss::Pulse shoot, watch, after;
            int last = -1;
            for (unsigned long long t = 1000; t < 41000; t += 10)
                shooting = shooting || shoot.Zoom(true, found, t, true, ss::Shot(last, 11 - static_cast<int>((t - 1000) / 4000)));
            for (unsigned long long t = 1000; t < 14000; t += 10) {
                const bool z = watch.Zoom(true, found, t, true);
                (t < 13000 ? sooner : later) |= z;
            }
            // On the light itself, a round fired at 1.5 s: none within 5 s of it.
            for (unsigned long long t = 1000; t < 7400; t += 10)
                shooting = shooting || after.Zoom(true, found, t, false, t == 2500);
        }
        int last = 5;
        const bool shots = !ss::Shot(last, -1) && last == 5 && ss::Shot(last, 4) && !ss::Shot(last, 4) && !ss::Shot(last, 11) && last == 11;
        Check(lamps && !shooting && !sooner && later && shots, "G5",
              "the lamps beside the light: never zoomed while he shoots them, nor on the light within 5 s of a shot; on a lamp only watched, after 12 s");

        // G6: the light watched from long before the level asks for it: whenever it does, a press is at most 12 s and the pulse away, the eye taken off and back on by each.
        unsigned long long longest = 0, before = 0;
        for (bool found : {true, false}) {
            ss::Pulse w;
            bool on = false;
            before = 1000;
            for (unsigned long long t = 1000; t < 601000; t += 10) {
                const bool z = w.Zoom(!on, found, t);
                if (z && !on)
                    longest = t - before > longest ? t - before : longest, before = t;
                on = z;
            }
            longest = 601000 - before > longest ? 601000 - before : longest;
        }
        std::snprintf(line, sizeof(line), "the light watched for ten minutes: never longer than %.1f s without a press, so one comes after the level asks for it, whenever that is",
                      static_cast<double>(longest) / 1000.0);
        Check(longest <= ss::Pulse::kSlowMs + ss::Pulse::kForMs + 100, "G6", line);

        // G7: the search's chunks: each place of a stretch looked at once, whatever its length and the chunk's.
        bool once = ss::Places(ss::kFloats - 1) == 0 && ss::Places(ss::kFloats) == 1;
        for (size_t chunk : {ss::kFloats, ss::kFloats + 1, size_t{100}, size_t{256}})
            for (size_t whole = ss::kFloats; whole < 900; whole += 7) {
                std::string seen(whole, '\0');
                for (size_t from = 0; from + ss::kFloats <= whole;) {
                    const size_t got = whole - from < chunk ? whole - from : chunk, places = ss::Places(got);
                    for (size_t i = 0; i < places; ++i)
                        ++seen[from + i];
                    if (got < chunk)
                        break;
                    from += places;
                }
                for (size_t i = 0; i < whole; ++i)
                    once = once && seen[i] == (i + ss::kFloats <= whole ? 1 : 0);
            }
        const std::string search = Read("src/signalscope.cpp");
        const bool gated = search.empty() || (search.find("const size_t places = Places(got / sizeof(float));") != std::string::npos && search.find("from += places * sizeof(float);") != std::string::npos &&
                                              search.find("ScanThread scanning(skin::Scans());") != std::string::npos && search.find("found || skin::Scans().load(") != std::string::npos);
        Check(once && gated, "G7", "the search: each place in the memory looked at once, a chunk's seam too; one scan at a time with the guns' own");

        ss::Seek s;
        int looks = 0;
        for (unsigned long long t = 1; t < 200000; t += 100)
            looks += ss::Look(s, true, false, t);
        const bool afresh = ss::Look(s, true, false, 206000), foundNone = !ss::Look(s, true, true, 230000), out = !ss::Look(s, false, false, 260000);
        Check(looks == ss::kTries && afresh && foundNone && out, "G4", "looked for six times ten seconds apart, afresh after 5 s out of the nest, never once found or out of it");
    }
    {
        // R1-R3: the M40A5 as one of the mod's own guns (m40a5rows.h).
        namespace m = m40a5rows;
        const recoilguns::Row* row = recoilguns::ByName("M40A5");
        const shaperecipes::Recipe* recipe = shaperecipes::Find(m::kShape);
        const turnbolts::Bolt& b = turnbolts::kBolts[1];
        bool ok = row && row->body == static_cast<int>(m::kBody) && row->shape && !std::strcmp(row->shape, m::kShape) && !std::strcmp(gunprofile::NameOf(m::kShape), "M40A5");
        ok = ok && recipe && recipe->draws[0].count == m::kBody && recipe->draws[0].ibBytes == m::kIndexBytes && recipe->draws[0].vbBytes == m::kVertexBytes && recipe->frameBone == m::kFrameBone;
        ok = ok && b.body == m::kBody && b.depth == m::kDepth && b.frameBone == m::kFrameBone && b.slideBone == m::kBoltBone && b.magBone == m::kMagBone && b.triggerBone == m::kTriggerBone &&
             b.rounds == m::kRounds[0] && b.roundsStart == m::kRounds[1] && std::fabs(b.bore[1] - m::kMuzzle[1]) < 0.001f && m::kBody == static_cast<unsigned>(snipezoom::kBody);
        ok = ok && stockhold::RowOf(m::kShape) && stockhold::RowOf(m::kShape)->kind == stockhold::Kind::kStock;
        Check(ok, "R1", "the M40A5's row: its draw, bones, rounds, buffers and bore the same in its kick's, its shape's, its bolt's, its butt's and its name's tables");
        bool eye = std::fabs(m::kSocket[2] + irnvsight::kEyepiece[2] - snipezoom::kEyepiece[2]) < 0.0005f && std::fabs(m::kSights[1] - snipezoom::kEyepiece[1]) < 0.0005f;
        const float behind = snipezoom::kEyepiece[2] - m::kEyeZ;
        eye = eye && behind > 0.1f && behind < 0.25f && m::kLeftPalm[2] - m::kRightPalm[2] > 0.3f;
        Check(eye, "R2", "its sights' line its night scope's, its eye 17 cm behind the glass, its hands 38 cm apart along it");
        m::Words w;
        bool words = m::On() == m::kOnByDefault && !w.Take("snipezoom 0") && !w.Take("sound m40a5_bolt 0") && w.on && w.Take("m40a5 0") && !w.on;
        int said = 0;
        const auto say = [&](const char*) { ++said; };
        w.Apply(say), w.Apply(say);
        words = words && said == 1 && !m::On() && w.Take("m40a5") && w.on;
        m::Words{}.Apply(say);
        Check(words && said == 2 && m::On(), "R3", "\"m40a5\": on with no line, off with a 0 and only by its own word; each change said once");
    }
    {
        nightwords::Words w;
        int said = 0;
        bool ok = w.Take("snipezoom 2") && w.snipeZoom && w.snipeTest;
        const auto say = [&](const char*) { ++said; };
        const float far[2][3] = {{0.03f, 0.3f, 0.1f}, {-0.03f, 0.3f, 0.1f}};
        w.Apply(say);
        NoteEyes(kBody, true, far, 9000);
        ok = ok && g_eye.load();
        NoteEyes(kBody, false, far, 9000);
        ok = ok && !g_eye.load() && w.Take("snipezoom 1") && !w.snipeTest;
        w.Apply(say);
        NoteEyes(kBody, true, far, 9100);
        Check(ok && said == 2 && !g_eye.load(), "W3", "\"snipezoom 2\": a test's eye at the scope of an M40A5 in a hand, no other time");
    }
    {
        const std::string skin = Read("src/skin.cpp"), input = Read("src/input.cpp"), hands = Read("src/hands.cpp");
        if (skin.empty() || input.empty() || hands.empty()) {
            std::printf("SKIP W2 not run from the project's folder (src\\skin.cpp, src\\input.cpp, src\\hands.cpp)\n");
        } else {
            const size_t take = skin.find("if (nightShift.Take(line))"), zoom = skin.find("std::strstr(line, \"zoom\")");
            const bool words = take != std::string::npos && zoom != std::string::npos && take < zoom && skin.find("nightShift.Apply(") != std::string::npos &&
                               skin.find("nightwords::Words{}.Apply(") != std::string::npos;
            const size_t free = input.find("if (down && m.action == &g_ads && (hands::On() || g_leftSqueeze > 0.5f))"), hook = input.find("down = SnipeZoomWanted(trigger) || down;"),
                         seat = input.find("if (seated && m.action != &g_fire && m.action != &g_use)");
            const bool hooked = free != std::string::npos && hook != std::string::npos && seat != std::string::npos && free < hook && hook < seat &&
                                input.find("SnipeZoomWanted(trigger)", hook + 40) == std::string::npos;
            const bool noted = hands.find("snipezoom::NoteEyes(kin.id, kin.held, kin.eyes, GetTickCount64());") != std::string::npos;
            char what[200];
            std::snprintf(what, sizeof(what), "skin.cpp's reader takes them before \"zoom\" %d; input.cpp hooks the zoom's mapping in one place %d; hands.cpp notes the eyes %d", words, hooked, noted);
            Check(words && hooked && noted, "W2", what);
            const auto has = [&](const char* s) { return skin.find(s) != std::string::npos; };
            const bool row = has("if (m40a5.Take(line))") && has("m40a5.Apply(") && has("m40a5rows::Words{}.Apply(") && has("case m40a5rows::kOptIn:") && has("{m40a5rows::kBody, m40a5rows::kFrameBone,") &&
                             has("m40a5rows::kSpreadRow + 1 == m1911rows::kSpreadRow") && has("nullptr, nullptr, m40a5rows::kBody},") && has("{m40a5rows::kBody, m40a5rows::kSilencer[0]");
            const bool signal = input.find("in.eye = in.held && signalscope::Frame(") != std::string::npos && input.find("signalscope::Idle();") != std::string::npos;
            Check(row && signal, "W4", "skin.cpp has the M40A5's word, row, scatter, scope, silencer; input.cpp asks the signal's zoom and lets its check go");
        }
    }
    std::printf("snipezoomtest: %d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
