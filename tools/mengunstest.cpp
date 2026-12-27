// Whole guns in other men's hands (src/menguns.h, weapon.txt "wholeguns", as skin.cpp's DrawMansGun runs it) without the game. Each check prints PASS, FAIL or SKIP
// with its numbers; the exit code is the number failed. (The palettes are made from the game's own poses in mengunrows.h, 2 km out and turned: no recording of
// another man's gun has its bones.)
//   t1  the table: in order, every palette with its pieces, no row twice with the same buffers, Solomon's revolver not in it
//   t2  against what the running game has shown of the player's guns (shaperecipes.h: the same meshes): the buffers' sizes, the frame's entry, each piece's place
//   t3  every draw with its frame in it, its gun as it should be: whole, nothing to put back
//   t4  every such draw in the M4A1's and in the M16A4's pose: each piece on its own place within a millimetre after, the frame and what isn't a gun's bit for bit
//   t5  the M1014 as the owner saw it: its bolt 15 cm under the barrel, its fore-end inside the receiver, the shell by the thumb; each back on its place
//   t5b the M82A3's barrel and a small piece of the SV-98, left on no place by those guns' own poses: each on its place
//   t6  one piece of a whole gun moving (its slide back, its magazine pulled out and carried off, its trigger pulled, a cover opened), every way and every
//       distance: as sent
//   t7  a scene's clip easing from an M16A4's places into the gun's own: whole at every step
//   t8  the shell's own draw (no frame in it) with two men a metre apart, one's gun in pieces and one's whole; by the picture before; by none; an old one
//   t8b every gun's draws of a detail through one picture's notes, those with their frame first: whole, in both rifles' poses, in its own with a piece at nothing,
//       all at nothing; by the same picture and by the one before: each piece on its place in every one of them, one that was there bit for bit
//   t8c numbers several guns share, a magazine's row before a gun's: the gun's draw is judged; a whole gun done with by its bones alone (AllWhole as Judge)
//   t9  whose a draw is: another mesh with the same numbers refused by its buffers' sizes; the player's own refused (the wiring)
//   t10 the words: on with no line, 0 and 1, the log apart from it, a line gone the default again; no word a part of another's
//   t11 the lines: one a kind of gun as it's first found in pieces, none again while it's about, with the log one a second
//   t12 how much of an upload is kept: six bones as ever, all of a machine gun's only while one is about, and nothing put back till they're there
//   t12b the picture through a scope: its bones kept only while a gun in pieces is about
//   t13 the wiring in src\skin.cpp (SKIP elsewhere)
//   t14 what it costs: a draw of no gun, a whole gun
// Usage: mengunstest   (from the worktree's folder or beside its sources)

#include "../src/menguns.h"

#include <windows.h>

#include <chrono>
#include <cstdarg>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

#include "../src/shaperecipes.h"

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

using menguns::Draw;
using menguns::Judged;
using menguns::kDraws;
using menguns::kGuns;
using menguns::Piece;

int g_failed = 0, g_counted = 0, g_skipped = 0;
void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[4096];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-4s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted;
    g_failed += !pass;
}
std::string ReadText(const std::string& path) {
    std::string text;
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "rb") != 0 || !f)
        return text;
    char buffer[65536];
    for (size_t n; (n = std::fread(buffer, 1, sizeof(buffer), f)) > 0;)
        text.append(buffer, n);
    std::fclose(f);
    text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
    return text;
}
int Times(const std::string& text, const char* what) {
    int n = 0;
    for (size_t at = text.find(what); at != std::string::npos; at = text.find(what, at + 1))
        ++n;
    return n;
}

struct M {
    float m[12];
};
M World(int k) {  // a gun's frame somewhere in a level, turned
    const double a = 0.7 + 1.3 * k, x = 0.3, y = 0.8, z = -0.5, l = std::sqrt(x * x + y * y + z * z), c = std::cos(a), s = std::sin(a), X = x / l, Y = y / l, Z = z / l;
    const double r[9] = {c + X * X * (1 - c), X * Y * (1 - c) - Z * s, X * Z * (1 - c) + Y * s, Y * X * (1 - c) + Z * s, c + Y * Y * (1 - c),
                         Y * Z * (1 - c) - X * s, Z * X * (1 - c) - Y * s, Z * Y * (1 - c) + X * s, c + Z * Z * (1 - c)};
    M out;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            out.m[4 * i + j] = static_cast<float>(r[3 * i + j]);
    out.m[3] = 1312.4f, out.m[7] = 57.2f, out.m[11] = -1604.9f;
    return out;
}
struct Palette {
    float m[menguns::kMostBones][12];
};
// A draw's bones, the gun at `frame`; `how(piece, out)` where each piece is on it.
template <class How>
Palette Make(const Draw& d, const M& frame, How how) {
    Palette p{};
    for (int k = 0; k < d.bones; ++k) {
        const Piece* piece = menguns::PieceOf(d.gun, d.bone[k]);
        if (d.bone[k] == menguns::kFrame || !piece) {
            std::memcpy(p.m[k], frame.m, sizeof(M));
            continue;
        }
        float on[12];
        how(*piece, on);
        menguns::Mul(frame.m, on, p.m[k]);
    }
    return p;
}
void AtHome(const Piece& p, float* on) { std::memcpy(on, p.home, sizeof(p.home)); }
struct Rifle {
    int r;
    void operator()(const Piece& p, float* on) const { std::memcpy(on, menguns::Ref(r, p.bone), 12 * sizeof(float)); }
};
float Off(const Draw& d, const Palette& p, const M& frame, bool all = true) {  // the furthest any of its pieces is from its place (m)
    float worst = 0.0f;
    for (int k = 0; k < d.bones; ++k)
        if (const Piece* piece = menguns::PieceOf(d.gun, d.bone[k]); piece && d.bone[k] != menguns::kFrame) {
            float on[12], now[3], own[3];
            menguns::OnFrame(frame.m, p.m[k], on);
            menguns::Put(on, piece->middle, now), menguns::Put(piece->home, piece->middle, own);
            worst = std::max(worst, menguns::Apart(now, own));
            for (int i = 0; all && i < 12; ++i)
                if (i % 4 != 3)
                    worst = std::max(worst, 0.1f * std::fabs(on[i] - piece->home[i]));
        }
    return worst;
}
const Draw& Find(uint32_t count, uint32_t start) { return kDraws[std::max(menguns::FirstOf(count, start), 0)]; }
bool Tells(const Draw& d, int r) {  // whether a piece of it stands elsewhere with that rifle's pose
    for (int k = 0; k < d.bones; ++k)
        if (const Piece* p = menguns::PieceOf(d.gun, d.bone[k]); p && d.bone[k] != menguns::kFrame) {
            float a[3], b[3];
            menguns::Put(menguns::Ref(r, p->bone), p->middle, a), menguns::Put(p->home, p->middle, b);
            if (menguns::Apart(a, b) >= menguns::kTeller)
                return true;
        }
    return false;
}

void RowTable() {
    int wrong = 0, frameless = 0, taurus = 0;
    for (int i = 0; i < menguns::kDrawCount; ++i) {
        const Draw& d = kDraws[i];
        bool piece = false;
        for (int k = 0; k < d.bones; ++k)
            piece = piece || (d.bone[k] != menguns::kFrame && menguns::PieceOf(d.gun, d.bone[k]));
        wrong += !piece || !d.bones || d.bones > menguns::kMostBones || d.gun >= menguns::kGunCount || !d.ib || !d.vb || d.count % 3 != 0;
        if (i)
            wrong += kDraws[i - 1].count > d.count || (kDraws[i - 1].count == d.count && kDraws[i - 1].start > d.start) ||
                     (kDraws[i - 1].count == d.count && kDraws[i - 1].start == d.start && kDraws[i - 1].ib == d.ib && kDraws[i - 1].vb == d.vb);
        const int at = menguns::FirstOf(d.count, d.start);
        wrong += at < 0 || menguns::DrawOf(at, d.ib, d.vb) != i;
        frameless += menguns::FrameEntry(d) < 0;
        taurus += (d.count == 7032 && d.start == 0) || (d.count == 3720 && d.start == 0);
    }
    Report("t1", "the table", !wrong && !taurus && menguns::kGunCount == 48, "%d guns, %d draws, %d of them with no frame, %d wrong, %d of Solomon's revolver", menguns::kGunCount, menguns::kDrawCount, frameless, wrong, taurus);
}

void RowShown() {
    int draws = 0, pieces = 0, wrong = 0, missing = 0;
    float worst = 0.0f;
    std::string list;
    for (const shaperecipes::Recipe& r : shaperecipes::kRecipes) {
        const shaperecipes::Draw& s = r.draws[0];
        const int at = menguns::FirstOf(s.count, s.start), i = at < 0 ? -1 : menguns::DrawOf(at, s.ibBytes, s.vbBytes);
        if (i < 0) {
            missing += at >= 0;  // (the same numbers with other sizes: ours are wrong)
            list += std::string(" ") + r.name;
            continue;
        }
        const Draw& d = kDraws[i];
        ++draws;
        // (The shape's own frame, one of the bones: the gun's root but for the SMAW, whose tube hangs from another.)
        const auto home = [&](int entry) { return d.bone[entry] == menguns::kFrame ? menguns::kNothing : menguns::PieceOf(d.gun, d.bone[entry]) ? menguns::PieceOf(d.gun, d.bone[entry])->home : nullptr; };
        const float* frame = r.frameBone < d.bones ? home(r.frameBone) : nullptr;
        if (!frame) {
            ++wrong, list += std::string(" [") + r.name + ": no frame]";
            continue;
        }
        for (int k = 0; k < s.restCount; ++k) {
            const shaperecipes::Rest& rest = s.rest[k];
            const float* p = rest.bone < d.bones ? home(rest.bone) : nullptr;
            if (!p) {
                ++wrong, list += std::string(" [") + r.name + ": no piece at " + std::to_string(rest.bone) + "]";
                continue;
            }
            float off = 0.0f, on[12];
            menguns::OnFrame(frame, p, on);
            for (int c = 0; c < 3; ++c) {
                off = std::max(off, std::fabs(rest.at[c] - on[4 * c + 3]));
                for (int a = 0; a < 3; ++a)
                    off = std::max(off, 0.1f * std::fabs(rest.turn[3 * c + a] - on[4 * c + a]));
            }
            if (off > 0.0015f) {
                char one[80];
                std::snprintf(one, sizeof(one), " [%s bone %d off %.1f mm]", r.name, d.bone[rest.bone], off * 1000.0f);
                list += one, ++wrong;
            }
            worst = std::max(worst, off);
            ++pieces;
        }
    }
    Report("t2", "as the running game has shown them", draws >= 25 && pieces >= 30 && !wrong && !missing, "%d guns' bodies, %d pieces, the furthest %.2f mm off, %d wrong, %d of other sizes; not in both:%s", draws, pieces,
           worst * 1000.0f, wrong, missing, list.c_str());
}

void RowWhole() {
    int tried = 0, wrong = 0;
    for (int i = 0; i < menguns::kDrawCount; ++i) {
        const Draw& d = kDraws[i];
        if (menguns::FrameEntry(d) < 0)
            continue;
        const M frame = World(i);
        const Palette p = Make(d, frame, AtHome);
        const Judged j = menguns::Judge(d, p.m[0]);
        ++tried;
        wrong += j.is != Judged::Is::kWhole || j.Loose() || j.worst > 0.002f;
    }
    Report("t3", "a whole gun, every draw", tried > 300 && !wrong, "%d draws, %d wrong", tried, wrong);
}

void RowRifles() {
    int tried = 0, still = 0, wrong = 0, moved = 0;
    float worst = 0.0f, farthest = 0.0f;
    std::string list;
    for (int i = 0; i < menguns::kDrawCount; ++i)
        for (int r = 0; r < 2; ++r) {
            const Draw& d = kDraws[i];
            const int f = menguns::FrameEntry(d);
            if (f < 0)
                continue;
            const M frame = World(i + r);
            const Palette was = Make(d, frame, Rifle{r});
            Palette p = was;
            const Judged j = menguns::Judge(d, p.m[0]);
            if (!Tells(d, r)) {
                ++still;
                continue;
            }
            ++tried;
            farthest = std::max(farthest, j.worst);
            menguns::PutBack(d, j, p.m[0]);
            const float off = Off(d, p, frame);
            if (!j.Loose() || off > 0.001f) {
                ++wrong;
                char one[96];
                std::snprintf(one, sizeof(one), " [%s %u/%u %s: %.1f mm]", kGuns[d.gun].name, d.count, d.start, r ? "M16A4" : "M4A1", off * 1000.0f);
                if (list.size() < 1500)
                    list += one;
            }
            worst = std::max(worst, off);
            moved += std::memcmp(p.m[f], was.m[f], 48) != 0;
            for (int k = 0; k < d.bones; ++k)
                moved += d.bone[k] != menguns::kFrame && !menguns::PieceOf(d.gun, d.bone[k]) && std::memcmp(p.m[k], was.m[k], 48) != 0;
        }
    Report("t4", "in the M4A1's and the M16A4's pose, every draw", tried > 500 && !wrong && !moved, "%d tried, the furthest piece %.0f cm off before, %.2f mm after, %d wrong, %d other bones touched; %d with nothing to tell%s", tried,
           farthest * 100.0f, worst * 1000.0f, wrong, moved, still, list.c_str());
}

void RowShotgun() {
    const Draw& d = Find(13377, 0);
    const M frame = World(3);
    Palette p = Make(d, frame, Rifle{0});
    const auto height = [&](int bone, int axis) {
        for (int k = 0; k < d.bones; ++k)
            if (d.bone[k] == bone) {
                float on[12], at[3];
                menguns::OnFrame(frame.m, p.m[k], on);
                menguns::Put(on, menguns::PieceOf(d.gun, d.bone[k])->middle, at);
                return at[axis];
            }
        return -9.0f;
    };
    const float bolt = height(2, 1), fore = height(4, 2);
    const Judged j = menguns::Judge(d, p.m[0]);
    menguns::PutBack(d, j, p.m[0]);
    const float bolt2 = height(2, 1), fore2 = height(4, 2);
    Report("t5", "the M1014 of the owner's picture", !std::strcmp(kGuns[d.gun].name, "M1014") && j.is == Judged::Is::kForeign && bolt < -0.02f && bolt2 > 0.09f && fore < 0.36f && fore2 > 0.6f && Off(d, p, frame) < 0.001f,
           "its bolt from %.1f to %.1f cm over the bore's line, its fore-end's middle from %.1f to %.1f cm out, the furthest piece %.1f cm off", bolt * 100, bolt2 * 100, fore * 100, fore2 * 100, j.worst * 100);
}

void RowLeft() {  // the guns whose own pose leaves one piece at nothing
    int tried = 0, wrong = 0, guns = 0;
    float before = 1.0f, after = 0.0f;
    for (int i = 0; i < menguns::kDrawCount; ++i) {
        const Draw& d = kDraws[i];
        const uint8_t left = kGuns[d.gun].left;
        bool has = false;
        for (int k = 0; k < d.bones; ++k)
            has = has || (left && d.bone[k] == left);
        if (!has || menguns::FrameEntry(d) < 0)
            continue;
        guns += d.lod == 0;
        const M frame = World(i);
        Palette p = Make(d, frame, [&](const Piece& q, float* on) { std::memcpy(on, q.bone == left ? menguns::kNothing : q.home, 48); });
        const Judged j = menguns::Judge(d, p.m[0]);
        before = std::min(before, j.worst);
        menguns::PutBack(d, j, p.m[0]);
        const float off = Off(d, p, frame);
        after = std::max(after, off), ++tried, wrong += off > 0.001f;
    }
    Report("t5b", "the M82A3's barrel and the SV-98's small piece", tried >= 4 && guns >= 2 && !wrong, "%d draws, %.0f cm off or more before, %.2f mm after, %d wrong", tried, before * 100, after * 1000, wrong);
}

void RowMoving() {
    int tried = 0, taken = 0, alone = 0;
    std::string list;
    for (int i = 0; i < menguns::kDrawCount; ++i) {
        const Draw& d = kDraws[i];
        const int f = menguns::FrameEntry(d);
        if (f < 0)
            continue;
        const M frame = World(i);
        for (int k = 0; k < d.bones; ++k) {
            const Piece* one = menguns::PieceOf(d.gun, d.bone[k]);
            if (!one || k == f)
                continue;
            for (int axis = 0; axis < 7; ++axis)
                for (int cm = -40; cm <= 40; ++cm) {
                    if (cm > -2 && cm < 2)
                        continue;
                    const Palette was = Make(d, frame, [&](const Piece& p, float* on) {
                        AtHome(p, on);
                        if (&p != one)
                            return;
                        if (axis < 3) {
                            on[4 * axis + 3] += 0.01f * cm;
                        } else if (axis < 6) {  // turned about its own middle
                            const float a = 0.05f * cm, c = std::cos(a), s = std::sin(a);
                            float t[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0}, mid[3], now[3];
                            const int u = (axis - 3 + 1) % 3, v = (axis - 3 + 2) % 3;
                            t[4 * u + u] = c, t[4 * u + v] = -s, t[4 * v + u] = s, t[4 * v + v] = c;
                            menguns::Put(on, p.middle, mid);
                            menguns::Mul(t, on, on);
                            menguns::Put(on, p.middle, now);
                            for (int x = 0; x < 3; ++x)
                                on[4 * x + 3] += mid[x] - now[x];
                        } else {  // down and back, as a magazine is taken out
                            on[7] -= 0.01f * std::abs(cm), on[11] += 0.004f * cm;
                        }
                    });
                    const Judged j = menguns::Judge(d, was.m[0]);
                    ++tried;
                    if (j.Loose()) {
                        int others = 0;
                        for (int m = 0; m < d.bones; ++m)
                            others += m != k && m != f && menguns::PieceOf(d.gun, d.bone[m]) != nullptr;
                        ++taken;
                        alone += !others;
                        if (list.size() < 900) {
                            char text[96];
                            std::snprintf(text, sizeof(text), " [%s LOD %d %s, axis %d %d cm]", kGuns[d.gun].name, d.lod, menguns::BoneName(one->bone), axis, cm);
                            list += text;
                        }
                    }
                }
        }
    }
    Report("t6", "one piece moving on a whole gun", tried > 100000 && taken * 2000 < tried, "%d tried, %d taken for a gun in pieces (%d of them the draw's only piece):%s", tried, taken, alone, list.empty() ? " none" : list.c_str());
    // The moves guns make: a slide or a bolt back along the bore up to 15 cm, a magazine down and away.
    int real = 0, bad = 0;
    std::string which;
    for (int i = 0; i < menguns::kDrawCount; ++i) {
        const Draw& d = kDraws[i];
        const int f = menguns::FrameEntry(d);
        if (f < 0)
            continue;
        const M frame = World(i);
        for (int back = 2; back <= 15; ++back)
            for (const bool mag : {false, true}) {
                bool any = false;
                const Palette p = Make(d, frame, [&](const Piece& q, float* on) {
                    AtHome(q, on);
                    if (!mag && q.bone == 4)
                        on[11] -= 0.01f * back, any = true;
                    if (mag && (q.bone == 7 || q.bone == 8))
                        on[7] -= 0.02f * back, on[11] += 0.003f * back, any = true;
                });
                if (!any)
                    continue;
                ++real;
                if (menguns::Judge(d, p.m[0]).Loose()) {
                    ++bad;
                    if (which.size() < 900)
                        which += std::string(" ") + kGuns[d.gun].name + (mag ? " magazine " : " slide ") + std::to_string(back);
                }
            }
    }
    Report("t6b", "a slide going back, a magazine taken out", real > 3000 && !bad, "%d tried, %d touched:%s", real, bad, which.empty() ? " none" : which.c_str());
}

void RowGlide() {
    int tried = 0, wrong = 0;
    float worst = 0.0f;
    std::string list;
    for (const auto& [count, start] : {std::pair<uint32_t, uint32_t>{13377u, 0u}, {24291u, 2808u}, {15030u, 0u}, {11970u, 0u}}) {
        const Draw& d = Find(count, start);
        for (int r = 0; r < 2; ++r)
            for (int step = 0; step <= 20; ++step) {
                const M frame = World(step);
                const float t = step / 20.0f;
                Palette p = Make(d, frame, [&](const Piece& q, float* on) {
                    const float* ref = menguns::Ref(r, q.bone);
                    for (int i = 0; i < 12; ++i)
                        on[i] = t > 0.5f ? ref[i] : q.home[i];  // (turned at once: how a piece turned on the way gets there is no matter here)
                    float a[3], b[3], now[3];
                    menguns::Put(q.home, q.middle, a), menguns::Put(ref, q.middle, b), menguns::Put(on, q.middle, now);
                    for (int c = 0; c < 3; ++c)
                        on[4 * c + 3] += a[c] + t * (b[c] - a[c]) - now[c];
                });
                const Judged j = menguns::Judge(d, p.m[0]);
                menguns::PutBack(d, j, p.m[0]);
                const float off = Off(d, p, frame);
                ++tried;
                worst = std::max(worst, off);
                if (off > menguns::kHome + 0.001f) {
                    ++wrong;
                    char one[80];
                    std::snprintf(one, sizeof(one), " [%s %d %.2f: %.1f cm]", kGuns[d.gun].name, r, t, off * 100);
                    if (list.size() < 900)
                        list += one;
                }
            }
    }
    Report("t7", "easing from another gun's places into its own", tried >= 160 && !wrong, "%d steps, at most %.1f cm off after, %d wrong%s", tried, worst * 100, wrong, list.c_str());
}

void RowShell() {
    const Draw &body = Find(13377, 0), &shell = Find(450, 13701);
    M one = World(5), two = World(5);
    two.m[3] += 0.8f, two.m[11] += 0.5f;
    menguns::Notes notes;
    const auto note = [&](const M& frame, bool loose, uint32_t picture) {
        const Palette p = loose ? Make(body, frame, Rifle{0}) : Make(body, frame, AtHome);
        notes.Add(body.gun, menguns::Judge(body, p.m[0]), frame.m, picture);
    };
    note(one, true, 100), note(two, false, 100);
    Palette his = Make(shell, one, Rifle{0}), other = Make(shell, two, AtHome);
    const Palette otherWas = other;
    const bool put = menguns::OfNotes(notes, shell, 100, his.m[0]), left = !menguns::OfNotes(notes, shell, 100, other.m[0]) && !std::memcmp(&other, &otherWas, sizeof(other));
    const float off = Off(shell, his, one);
    M step = one;
    step.m[3] += 0.12f, step.m[7] += 0.02f;  // the man a picture on: 12 cm further
    Palette next = Make(shell, step, Rifle{0});
    const bool putNext = menguns::OfNotes(notes, shell, 101, next.m[0]);
    const float offNext = Off(shell, next, step);
    Palette old = Make(shell, one, Rifle{0}), none = old;
    const bool oldLeft = !menguns::OfNotes(notes, shell, 103, old.m[0]), noneLeft = !menguns::OfNotes(menguns::Notes{}, shell, 100, none.m[0]);
    Palette flown = Make(shell, one, [](const Piece& p, float* on) { AtHome(p, on), on[7] -= 0.5f; });
    const bool away = !menguns::OfNotes(notes, shell, 100, flown.m[0]);
    // A far detail's draw of the same gun, told after, doesn't take back what a nearer said.
    Judged nothing;
    nothing.is = Judged::Is::kMoving;
    notes.Add(body.gun, nothing, one.m, 100);
    Palette again = Make(shell, one, Rifle{0});
    const bool still = menguns::OfNotes(notes, shell, 100, again.m[0]);
    Report("t8", "the shell's own draw", menguns::FrameEntry(shell) < 0 && put && left && off < 0.001f && putNext && offNext < 0.001f && oldLeft && noneLeft && away && still,
           "put back %d (%.2f mm off), the whole gun's beside it left %d, by the picture before %d (%.2f mm), an old picture's not %d, none known not %d, a shell in the air not %d, the note kept %d", put,
           off * 1000, left, putNext, offNext * 1000, oldLeft, noneLeft, away, still);
}

// A gun's draws of one detail as one picture has them, those with their frame first, then the ones without by the notes: how many bones end up off their place, or
// were on it and touched. (step: the notes are of the picture before, the man this far back.)
struct Whole {
    int draws = 0, wrong = 0;
    float worst = 0.0f;
};
template <class How>
void OneGun(int gun, int lod, How how, float step, Whole& all, std::string& list, const char* pose) {
    menguns::Notes notes;
    const M now = World(gun + lod);
    M then = now;
    then.m[3] -= step, then.m[7] -= 0.2f * step;
    for (int pass = 0; pass < 2; ++pass)
        for (int i = 0; i < menguns::kDrawCount; ++i) {
            const Draw& d = kDraws[i];
            const int f = menguns::FrameEntry(d);
            if (d.gun != gun || d.lod != lod || (f < 0) != (pass == 1))
                continue;
            if (!pass && step > 0.0f) {
                const Palette p = Make(d, then, how);
                notes.Add(gun, menguns::Judge(d, p.m[0]), then.m, 99);
            }
            const Palette was = Make(d, now, how);
            Palette p = was;
            if (!pass) {
                const Judged j = menguns::Judge(d, p.m[0]);
                if (j.Loose())
                    menguns::PutBack(d, j, p.m[0]);
                if (step <= 0.0f)
                    notes.Add(gun, j, now.m, 100);
            } else {
                menguns::OfNotes(notes, d, 100, p.m[0]);
            }
            ++all.draws;
            bool bad = false;
            for (int k = 0; k < d.bones; ++k) {
                const Piece* piece = menguns::PieceOf(gun, d.bone[k]);
                if (!piece || k == f)
                    continue;
                float on[12];
                how(*piece, on);
                bad = bad || (!std::memcmp(on, piece->home, sizeof(on)) && pass == 1 && std::memcmp(p.m[k], was.m[k], 48) != 0);
            }
            const float off = Off(d, p, now);
            all.worst = std::max(all.worst, off);
            if (bad || off > 0.001f) {
                ++all.wrong;
                char one[120];
                std::snprintf(one, sizeof(one), " [%s LOD %d %u/%u, %s: %.1f cm%s]", kGuns[gun].name, lod, d.count, d.start, pose, off * 100, bad ? ", one at home moved" : "");
                if (list.size() < 1500)
                    list += one;
            }
        }
}
void RowAllPasses() {
    Whole same, before, left;
    std::string list;
    for (int gun = 0; gun < menguns::kGunCount; ++gun)
        for (int lod = 0; lod < 6; ++lod) {
            bool framed = false, tells[2] = {}, hasLeft = false;
            for (const Draw& d : kDraws)
                if (d.gun == gun && d.lod == lod && menguns::FrameEntry(d) >= 0) {
                    framed = true, tells[0] = tells[0] || Tells(d, 0), tells[1] = tells[1] || Tells(d, 1);
                    for (int k = 0; k < d.bones; ++k)
                        hasLeft = hasLeft || (kGuns[gun].left && d.bone[k] == kGuns[gun].left);
                }
            if (!framed)
                continue;
            for (const float step : {0.0f, 0.12f}) {
                Whole& to = step > 0.0f ? before : same;
                OneGun(gun, lod, AtHome, step, to, list, "whole");
                for (int r = 0; r < 2; ++r)
                    if (tells[r])
                        OneGun(gun, lod, Rifle{r}, step, to, list, r ? "M16A4" : "M4A1");
                if (hasLeft) {
                    const uint8_t bone = kGuns[gun].left;
                    OneGun(gun, lod, [bone](const Piece& p, float* on) { std::memcpy(on, p.bone == bone ? menguns::kNothing : p.home, 48); }, step, left, list, "its own");
                }
                if (hasLeft && step <= 0.0f)
                    OneGun(gun, lod, [](const Piece&, float* on) { std::memcpy(on, menguns::kNothing, 48); }, step, left, list, "all at nothing");
            }
        }
    Report("t8b", "a gun's draws of a picture, all of them", same.draws > 1000 && before.draws > 1000 && left.draws >= 30 && !same.wrong && !before.wrong && !left.wrong,
           "by the same picture %d draws, %d wrong (%.2f mm at most), by the one before %d, %d wrong (%.2f mm), with a piece at nothing %d, %d wrong (%.2f mm)%s", same.draws, same.wrong, same.worst * 1000, before.draws,
           before.wrong, before.worst * 1000, left.draws, left.wrong, left.worst * 1000, list.c_str());
}

void RowShared() {
    int shared = 0, hidden = 0, wrong = 0, wholes = 0, apart = 0, moved = 0;
    for (int i = 0; i < menguns::kDrawCount; ++i) {
        const Draw& d = kDraws[i];
        const int first = menguns::FirstOf(d.count, d.start);
        shared += first != i;
        if (menguns::FrameEntry(d) < 0)
            continue;
        hidden += menguns::FrameEntry(kDraws[first]) < 0;
        wrong += !menguns::AnyFramed(first);
        const M frame = World(i);
        const Palette whole = Make(d, frame, AtHome);
        const bool alone = first == i && !menguns::SameNumbers(i + 1, first);
        wholes += menguns::AllWhole(first, whole.m[0], 48u * d.bones);
        wrong += alone && !menguns::AllWhole(first, whole.m[0], 48u * d.bones);
        wrong += menguns::AllWhole(first, whole.m[0], 48u * d.bones - 48u);
        for (int r = 0; r < 2; ++r)
            if (const Palette p = Make(d, frame, Rifle{r}); menguns::AllWhole(first, p.m[0], 48u * d.bones))
                wrong += menguns::Judge(d, p.m[0]).is != Judged::Is::kWhole;
        for (int k = 0; k < d.bones; ++k)  // each piece moved a little further each time: the two agree but within a float's reach of the limit
            for (int mm = 1; mm < 30; ++mm) {
                const Palette p = Make(d, frame, [&](const Piece& q, float* on) { AtHome(q, on), on[7] += q.bone == d.bone[k] ? 0.001f * mm : 0.0f; });
                const Judged j = menguns::Judge(d, p.m[0]);
                ++moved;
                if (alone && std::fabs(j.worst - menguns::kHome) > 0.0005f)
                    apart += menguns::AllWhole(first, p.m[0], 48u * d.bones) != (j.is == Judged::Is::kWhole);
            }
    }
    Palette bad = Make(Find(13377, 0), World(1), AtHome);
    bad.m[0][3] = std::numeric_limits<float>::quiet_NaN();
    const bool nan = !menguns::AllWhole(menguns::FirstOf(13377, 0), bad.m[0], sizeof(bad));
    const int rpk = menguns::FirstOf(426, 0), shell = menguns::FirstOf(450, 13701);
    const bool named = rpk >= 0 && menguns::FrameEntry(kDraws[rpk]) < 0 && menguns::AnyFramed(rpk) && !menguns::AnyFramed(shell);
    // Done with while whole; not once one of its kind was in pieces; a machine gun's bones go on being kept.
    const int m1014 = menguns::FirstOf(13377, 0);
    const Palette w = Make(kDraws[m1014], World(1), AtHome), l = Make(kDraws[m1014], World(1), Rifle{0});
    const bool done = menguns::DoneWith(m1014, w.m[0], 288, 9000) && !menguns::DoneWith(m1014, l.m[0], 288, 9000);
    menguns::Found(kDraws[m1014].gun, 9000);
    const bool after = !menguns::DoneWith(m1014, w.m[0], 288, 9001) && menguns::DoneWith(m1014, w.m[0], 288, 9000 + menguns::kAbout + 1);
    bool deep = false;
    for (int i = 0; i < menguns::kDrawCount && !deep; ++i)
        if (menguns::HasMore(kDraws[i].gun) && kDraws[i].bones > menguns::kAsEver && menguns::FirstOf(kDraws[i].count, kDraws[i].start) == i && !menguns::SameNumbers(i + 1, i)) {
            const Palette p = Make(kDraws[i], World(2), AtHome);
            deep = menguns::Kept(9500, 288) == 288 && !menguns::DoneWith(i, p.m[0], 288, 9500) && menguns::DoneWith(i, p.m[0], sizeof(p), 9500) && menguns::Kept(9501, 288) > 288;
        }
    Report("t8c", "shared numbers, and a whole gun done with", hidden > 0 && !wrong && !apart && nan && named && done && after && deep,
           "%d rows behind another of the same numbers, %d with a frame behind one without, %d wrong; %d whole by their bones, %d moves tried, %d told otherwise than Judge; the RPK-74M's %d, done with %d, not with one in pieces about %d, a machine gun's kept %d",
           shared, hidden, wrong, wholes, moved, apart, named, done, after, deep);
}

void RowWhose() {
    const Draw& d = Find(13377, 0);
    const bool sizes = menguns::DrawOf(menguns::FirstOf(13377, 0), d.ib, d.vb) >= 0 && menguns::DrawOf(menguns::FirstOf(13377, 0), d.ib + 2, d.vb) < 0 && menguns::DrawOf(menguns::FirstOf(13377, 0), d.ib, d.vb + 48) < 0 &&
                       menguns::DrawOf(menguns::FirstOf(13377, 0), 8388608, 8388608) < 0;
    int taken = 0;
    for (uint32_t count = 6; count < 60000; count += 6)  // batches of smoke: quads from 0, out of one buffer of 8 MB
        taken += menguns::DrawOf(menguns::FirstOf(count, 0), 8388608, 8388608) >= 0;
    const bool none = menguns::FirstOf(13376, 0) < 0 && menguns::FirstOf(13377, 3) < 0 && menguns::FirstOf(0, 0) < 0 && menguns::FirstOf(0xFFFFFFFFu, 0xFFFFFFFFu) < 0;
    Palette bad = Make(d, World(1), Rifle{0});
    for (int k = 0; k < d.bones; ++k)
        if (d.bone[k] == menguns::kFrame)
            bad.m[k][5] = std::numeric_limits<float>::quiet_NaN();
    const bool nan = menguns::Judge(d, bad.m[0]).is == Judged::Is::kUnknown;
    Palette zero{};
    const bool nothing = menguns::Judge(d, zero.m[0]).is == Judged::Is::kUnknown;
    Report("t9", "whose a draw is", sizes && !taken && none && nan && nothing, "by both sizes %d, smoke's batches taken %d, other numbers none %d, a frame of no numbers %d, of zeros %d", sizes, taken, none, nan, nothing);
}

void RowWords() {
    const auto read = [](std::initializer_list<const char*> lines) {
        menguns::Words w;
        int taken = 0;
        for (const char* l : lines)
            taken += w.Read(l);
        w.Done();
        return taken * 100 + menguns::Mode() * 10 + menguns::Logs();
    };
    const int none = read({}), off = read({"wholeguns 0"}), on = read({"wholeguns 1"}), log = read({"wholegunslog 1"}), both = read({"wholeguns 0", "wholegunslog 1"}), bare = read({"wholeguns"}), gone = read({}),
              others = read({"revolver 0", "nowholeguns 0", "wholeguns2 0", "guns 0"});
    Report("t10", "the words", none == 10 && off == 100 && on == 110 && log == 111 && both == 201 && bare == 110 && gone == 10 && others == 10, "none %d, 0: %d, 1: %d, the log %d, both %d, bare %d, gone %d, others' %d", none, off, on,
           log, both, bare, gone, others);
}

void RowLines() {
    menguns::Told t;
    const Draw& d = Find(13377, 0);
    const Palette loose = Make(d, World(2), Rifle{0}), whole = Make(d, World(2), AtHome);
    const Judged j = menguns::Judge(d, loose.m[0]), w = menguns::Judge(d, whole.m[0]);
    char line[400] = {};
    const bool wholeQuiet = !menguns::Tell(t, d, w, false, false, 9.0f, 5000, line, sizeof(line));
    const bool first = menguns::Tell(t, d, j, true, false, 9.0f, 5010, line, sizeof(line));
    const std::string said = line;
    int again = 0;
    for (int i = 0; i < 6000; ++i)
        again += menguns::Tell(t, d, j, true, false, 9.0f, 5020 + 14ull * i, line, sizeof(line));
    const bool later = menguns::Tell(t, d, j, true, false, 9.0f, 5020 + 14 * 6000 + 61000, line, sizeof(line));
    menguns::Told l;
    int logged = 0;
    for (int i = 0; i < 720; ++i)
        logged += menguns::Tell(l, d, i % 2 ? j : w, i % 2, true, 9.0f, 100000 + 14ull * i, line, sizeof(line));
    std::printf("     \"%s\"\n     \"%s\"\n", said.c_str(), line);
    Report("t11", "the lines", wholeQuiet && first && !again && later && logged >= 10 && logged <= 13 && said.find("M1014") != std::string::npos && said.size() < 330 && std::string(line).find("in pieces") != std::string::npos,
           "a whole gun quiet %d, the first said %d, again %d, a minute after %d, with the log %d in ten seconds", wholeQuiet, first, again, later, logged);
}

void RowKept() {
    int more = 0;
    std::string names;
    for (int g = 0; g < menguns::kGunCount; ++g)
        if (menguns::HasMore(g))
            ++more, names += std::string(" ") + kGuns[g].name;
    const uint32_t before = menguns::Kept(1000, 288);
    const bool first = menguns::AllBones(1000), same = menguns::AllBones(1000), then = menguns::AllBones(1001), on = menguns::AllBones(1050);
    const uint32_t about = menguns::Kept(1051, 288), gone = menguns::Kept(1050 + 73, 288);
    const bool afresh = menguns::AllBones(1200), afresh2 = menguns::AllBones(1201);
    Report("t12", "how much of an upload is kept", more >= 4 && !menguns::HasMore(Find(13377, 0).gun) && before == 288 && !first && !same && then && on && about == menguns::kMostBones * 48u && gone == 288 && !afresh && afresh2,
           "%u bytes, %u with a machine gun about, %u after; its first picture as sent %d, then all %d; more than six bones:%s", before, about, gone, !first && !same, then && on, names.c_str());
}

void RowScope() {
    menguns::g_mode = 1;
    const int gun = Find(13377, 0).gun;
    const bool before = menguns::InScope(5000);
    menguns::Found(gun, 5000);
    const bool same = menguns::InScope(5000), next = menguns::InScope(5001);
    menguns::Found(gun, 5001);
    const bool on = menguns::InScope(5001) && menguns::InScope(5073), gone = menguns::InScope(5074);
    menguns::g_mode = 0;
    const bool off = menguns::InScope(5002);
    menguns::g_mode = 1;
    const bool any = menguns::AnyLoose(menguns::FirstOf(450, 13701), 5001) && !menguns::AnyLoose(menguns::FirstOf(450, 13701), 5074);
    Report("t12b", "the picture through a scope", !before && !same && next && on && !gone && !off && any, "its bones kept with no such gun about %d, in the picture one is found in %d, from the next on %d, a second after the last %d, with the word off %d; its shell asked for %d", before, same,
           next && on, gone, off, any);
}

void RowWiring() {
    std::string skin;
    for (const char* path : {"src\\skin.cpp", "..\\src\\skin.cpp"})
        if (skin.empty())
            skin = ReadText(path);
    if (skin.find("menguns.h") == std::string::npos) {
        std::printf("t13  SKIP  the wiring in src\\skin.cpp | the sources aren't here\n");
        ++g_skipped;
        return;
    }
    const size_t draw = skin.find("void DrawIndexed(int which, ID3D11DeviceContext* ctx, UINT count, UINT start, INT base) {"), revolver = skin.find("if (DrawRevolver(which, ctx, count, start, base))", draw),
                 hook = skin.find("if (DrawMansGun(which, ctx, count, start, base))\n        return;", draw), scope = skin.find("if (scopeview::Drawing()) {", draw);
    const bool hooked = revolver < hook && hook < scope && scope != std::string::npos && Times(skin, "if (DrawMansGun(") == 1;
    const bool words = Times(skin, "if (manGunWords.Read(line))") == 1 && Times(skin, "manGunWords.Done();") == 1 && Times(skin, "menguns::Words{}.Done();") == 1;
    const size_t body = skin.find("bool DrawMansGun("), end = skin.find("\n}\n", body);
    const std::string fn = body == std::string::npos ? std::string() : skin.substr(body, end - body);
    const bool early = fn.find("!menguns::AnyFramed(first) && !menguns::AnyLoose(first, frame)") < fn.find("menguns::DoneWith(first, ") && fn.find("menguns::DoneWith(first, ") < fn.find("BuffersOf(");
    const bool byStencil = Times(fn, "if (MayBeOwn(u.bytes.data())) {") == 1 && fn.find("if (PlayersOwn") == std::string::npos;
    const size_t own = fn.find("std::fabs(at[3]) < kFirstPersonReach"), stencil = fn.find("if (stencil == kFirstPersonStencil)\n            return false;"), put = fn.find("DrawWithPalette("), sizes = fn.find("menguns::DrawOf(first, ib, vb)");
    const bool his = own != std::string::npos && stencil != std::string::npos && own < sizes && own < fn.find("menguns::DoneWith(") && sizes < stencil && stencil < put;
    const bool kept = Times(skin, "menguns::Kept(g_frameSerial.load(std::memory_order_relaxed), kGunPrefix)") == 1;
    const bool scoped = Times(skin, "scopeview::Drawing() && menguns::InScope(g_frameSerial.load(std::memory_order_relaxed)))\n        NoteScopeMap(ctx, resource, mapped);") == 1 && fn.find("t_upload") == fn.find("t_upload;") &&
                        Times(fn, "t_upload") == 1 && Times(fn, "(scoped && (u.serial != frame || !menguns::InScope(frame)))") == 1;
    Report("t13", "the wiring in src\\skin.cpp", hooked && words && his && kept && scoped && early && byStencil, "a whole gun done with before the device is asked %d, the first person's by the stencil alone %d, the hook %d, the words %d, the player's own refused first %d, the bones kept %d, the scope's own bones in its picture %d", early, byStencil, hooked, words, his, kept, scoped);
}

void RowCost() {
    using Clock = std::chrono::steady_clock;
    volatile int sink = 0;
    constexpr int kTimes = 2000000;
    auto t0 = Clock::now();
    for (int i = 0; i < kTimes; ++i)
        sink = sink + menguns::FirstOf(static_cast<uint32_t>(i * 3 % 40000), static_cast<uint32_t>(i % 977));
    const double none = std::chrono::duration<double, std::nano>(Clock::now() - t0).count() / kTimes;
    const Draw& d = Find(13377, 0);
    const Palette p = Make(d, World(2), AtHome);
    t0 = Clock::now();
    for (int i = 0; i < kTimes / 4; ++i)
        sink = sink + static_cast<int>(menguns::Judge(d, p.m[0]).is);
    const double whole = std::chrono::duration<double, std::nano>(Clock::now() - t0).count() / (kTimes / 4);
    const int first = menguns::FirstOf(13377, 0);
    t0 = Clock::now();
    for (int i = 0; i < kTimes / 4; ++i)
        sink = sink + menguns::DoneWith(first, p.m[0], 288, 20000);
    const double done = std::chrono::duration<double, std::nano>(Clock::now() - t0).count() / (kTimes / 4);
    Report("t14", "what it costs", none < 60 && whole < 3000 && done < 1000, "a draw of no gun %.1f ns, a whole M1014 done with in %.0f ns, judged in %.0f ns", none, done, whole);
}

}  // namespace

int main() {
    RowTable();
    RowShown();
    RowWhole();
    RowRifles();
    RowShotgun();
    RowLeft();
    RowMoving();
    RowGlide();
    RowShell();
    RowAllPasses();
    RowShared();
    RowWhose();
    RowWords();
    RowLines();
    RowKept();
    RowScope();
    RowWiring();
    RowCost();
    std::printf("%d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed;
}
