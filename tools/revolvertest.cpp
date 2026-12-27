// Solomon's revolver whole (src/revolver.h, weapon.txt "revolver", as skin.cpp's DrawRevolver runs it) without the game. Each check prints PASS, FAIL or SKIP with
// its numbers; the exit code is the number failed.
//   t1  the runs that stay of each of the eight draws: inside it, in order, none over another, whole triangles; how many go and how many stay
//   t2  against the game's own mesh (revolvertest_mesh.inc): every triangle of the speedloader (bone 8) outside them, every other one inside; the palettes and
//       the buffers' sizes the mesh's own
//   t3  whose a draw is: his eight by their numbers and both buffers' sizes and no other of his draws; every other mesh with the numbers of a LOD 2 or 3 draw
//       (street lamps, signs, a door, the MP7's extended magazine) refused by its buffers' sizes, many of them with an index buffer of the very same size
//   t4  the words: no line the default; "revolver 0", "1", "2"; "revolverlog 1" leaves "revolver" as it is and the other way round; a word inside another isn't
//       one; the line taken out, the default again; no word the reader finds std::strstr's way is inside either
//   t5  the wiring in src\skin.cpp (SKIP elsewhere): the hook once, after the effects' word and before the scope's own picture; the words read and handed over
//       once, and with no file; the player's own refused by the bones AND the stencil; the bones left alone in a scope's picture; the first six bones kept as
//       ever, his eight only while he's about
//   t6  where his pieces are (Judge), the gun turned and 2 km out: closed, none apart; the hammer cocked, the trigger pulled, the cylinder turned, each about its
//       own middle: none apart (their matrices' last columns move by up to 18 cm); the car's clip: all apart; every bone alike: all apart; a frame of no
//       numbers, of zeros or of the wrong size: not known
//   t7  put back (PutBack, PutRoundsBack): each on its place within 1.5 mm, every other bone bit for bit as sent, by every draw's palette; the rounds' own draw by
//       a frame of this picture's or the one before's, as sent by an older one, by none, and when they're at home
//   t8  no other file of src has the count and the start of one of LOD 0's or 1's draws one after the other (not in a comment, not in an address); one of the
//       two by itself, or a count with another start, is anybody's; fails if a later gun adds one
//   t9  the lines: one as he comes, one for each other LOD, none again while he's about; his pieces said after a second, once, and again when it changes; unknown
//       said once; 5 s gone, all again; never more than one a second
//   t10 what a draw that isn't his costs
//   t11 batches of smoke and dust as the game's logs have them, and every count one can have: never his (by numbers 620 and 1172 quads from 0 would be)
//   t12 the order of his bones shows itself with every piece at home and with the rig's own pose, with no other order of the same bones; a piece clear off the
//       gun put back only once it has (weapon.txt "revolver 1"), a hammer cocked, the cylinder swung out and rounds let fall never
// Usage: revolvertest   (from the worktree's folder or beside its sources)

#include "../src/revolver.h"

#include <windows.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <limits>
#include <string>
#include <vector>

#include "revolvertest_mesh.inc"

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

using revolver::kDraws;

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
void Skip(const char* id, const char* what, const char* why) {
    std::printf("%-4s SKIP  %s | %s\n", id, what, why);
    ++g_skipped;
}

std::string Above() {  // the folder above this program's (the worktree's own, its build folder beside its sources)
    char self[MAX_PATH] = {};
    const DWORD n = GetModuleFileNameA(nullptr, self, MAX_PATH);
    std::string dir(self, n < MAX_PATH ? n : 0);
    for (int i = 0; i < 2; ++i) {
        const size_t at = dir.find_last_of("\\/");
        if (at == std::string::npos)
            return {};
        dir.resize(at);
    }
    return dir + "\\";
}
std::string g_src;  // the sources' folder, "" none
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

void RowRuns() {
    constexpr uint32_t kGo[] = {774, 774, 318, 318, 120, 120, 81, 81}, kStay[] = {6258, 7680, 3402, 3906, 696, 696, 354, 354};
    int wrong = 0;
    std::string list;
    for (int d = 0; d < revolver::kDrawCount; ++d) {
        const revolver::Draw& w = kDraws[d];
        uint32_t at = w.start, stay = 0;
        bool good = w.runs >= 1 && w.runs <= revolver::kMostRuns && w.count % 3 == 0;
        for (int i = 0; i < w.runs; ++i) {
            const handleruns::Run r = w.keep[i];
            good = good && r.count && r.count % 3 == 0 && (r.start - w.start) % 3 == 0 && r.start >= at && r.start + r.count <= w.start + w.count;
            at = r.start + r.count, stay += r.count;
        }
        good = good && stay == kStay[d] && w.count - stay == kGo[d];
        wrong += !good;
        list += (d ? ", " : "") + std::to_string(w.count) + "/" + std::to_string(w.start) + " " + std::to_string(stay);
    }
    Report("t1", "the runs that stay: inside their draw, in order, apart, whole triangles, and as many as they should be", wrong == 0 && revolver::kDrawCount == 8, "%d wrong of 8; what stays: %s", wrong,
           list.c_str());
}

void RowMesh() {
    int wrongIn = 0, wrongOut = 0, wrongRow = 0, loader = 0, others = 0;
    for (const MeshDraw& m : kMesh) {
        const int d = revolver::DrawOf(m.count, m.start);
        if (d < 0) {
            ++wrongRow;
            continue;
        }
        const revolver::Draw& w = kDraws[d];
        bool same = w.lod == m.lod && w.ib == m.ib && w.vb == m.vb && w.bones == m.bones && w.depth == (m.start != 0);
        for (int k = 0; same && k < m.bones; ++k)
            same = w.bone[k] == m.palette[k];
        wrongRow += !same;
        uint32_t at = m.start;
        for (int r = 0; r < m.runs; ++r)
            for (int t = 0; t < m.run[r].triangles; ++t, at += 3) {
                bool in = false;
                for (int i = 0; i < w.runs; ++i)
                    in = in || (at >= w.keep[i].start && at + 3 <= w.keep[i].start + w.keep[i].count);
                (m.run[r].bone == revolver::kLoader ? loader : others)++;
                wrongIn += m.run[r].bone == revolver::kLoader && in;
                wrongOut += m.run[r].bone != revolver::kLoader && !in;
            }
        wrongRow += at != m.start + m.count;
    }
    Report("t2", "against the game's own mesh: the speedloader's triangles go, every other one stays", !wrongIn && !wrongOut && !wrongRow && loader == 862 && std::size(kMesh) == 8,
           "%d of the loader's %d still in, %d of the others' %d lost, %d rows not the mesh's (palette, sizes, LOD)", wrongIn, loader, wrongOut, others, wrongRow);
}

void RowWhose() {
    int his = 0;
    for (int d = 0; d < revolver::kDrawCount; ++d)
        his += revolver::DrawOf(kDraws[d].count, kDraws[d].start) == d && revolver::SizesFit(d, kDraws[d].ib, kDraws[d].vb) && !revolver::SizesFit(d, kDraws[d].ib, kDraws[d].vb + 16) &&
               !revolver::SizesFit(d, kDraws[d].ib + 6, kDraws[d].vb);
    constexpr uint32_t kSmall[][2] = {{18, 7032}, {1404, 7050}, {114, 8454}, {504, 3720}, {54, 4224}, {114, 0}, {114, 114}, {7032, 8568}, {8454, 0}, {3720, 4278}, {4224, 0}, {816, 435}, {435, 816}, {0, 0}};
    int small = 0, rounds = 0, others = 0;
    for (const auto& s : kSmall)
        small += revolver::DrawOf(s[0], s[1]) != -1, rounds += revolver::RoundsOf(s[0], s[1]) >= 0, others += revolver::OthersOf(s[0], s[1]) >= 0;
    const bool apart = others == 3 && revolver::OthersOf(18, 7032) == 0 && revolver::OthersOf(114, 8454) == 0 && revolver::OthersOf(54, 4224) == 2;
    int met = 0, taken = 0, sameIndex = 0, magazine = 0;
    for (const OtherDraw& o : kOthers) {
        const int d = revolver::DrawOf(o.count, o.start);
        met += d >= 0;
        taken += revolver::SizesFit(d, o.ib, o.vb);
        sameIndex += d >= 0 && o.ib == kDraws[d].ib;
        magazine += std::strncmp(o.mesh, "mp7_extendedmag", 15) == 0;
    }
    Report("t3", "whose a draw is: his eight, none of his others, no other mesh's",
           his == 8 && !small && rounds == 2 && revolver::RoundsOf(1404, 7050) == 0 && revolver::RoundsOf(504, 3720) == 2 && apart && met == static_cast<int>(std::size(kOthers)) && !taken && sameIndex >= 25 && magazine == 2 && !revolver::SizesFit(-1, 0, 0),
           "%d of 8 his; %d of 14 others taken for his; the rounds' own draws %d; of %d draws of other meshes with his numbers %d taken (%d with his index buffer's size, %d the MP7's extended magazine)", his,
           small, rounds, met, taken, sameIndex, magazine);
}

struct Read {
    int mode, log;
    bool cut;
};
Read ReadAll(std::initializer_list<const char*> lines, int* taken = nullptr) {
    revolver::Words w;
    for (const char* line : lines)
        if (w.Read(line) && taken)
            ++*taken;
    w.Done();
    return {revolver::Mode(), revolver::Logs() ? 1 : 0, !revolver::Uncut()};
}
void RowWords() {
    const int d = revolver::kDefault;
    int wrong = 0, n = 0;
    std::string list;
    const auto is = [&](const char* what, Read r, int mode, int log) {
        ++n;
        if (r.mode != mode || r.log != log || r.cut)
            ++wrong, list += std::string(list.empty() ? "" : ", ") + what + " gave " + std::to_string(r.mode) + "/" + std::to_string(r.log);
    };
    g_said.clear();
    is("nothing", ReadAll({}), d, 0);
    const size_t quiet = g_said.size();
    is("0", ReadAll({"revolver 0"}), 0, 0);
    is("0 again", ReadAll({"revolver 0\r"}), 0, 0);
    const size_t once = g_said.size();
    is("1", ReadAll({"revolver 1"}), 1, 0);
    is("2", ReadAll({"  revolver\t2"}), 2, 0);
    is("7", ReadAll({"revolver 7"}), 2, 0);
    is("-1", ReadAll({"revolver -1"}), 0, 0);
    is("the word alone", ReadAll({"revolver"}), 1, 0);
    is("the log alone", ReadAll({"revolverlog 1"}), d, 1);
    is("both", ReadAll({"revolver 0", "revolverlog 1"}), 0, 1);
    is("both, the other way", ReadAll({"revolverlog 1", "revolver 2"}), 2, 1);
    const Read cut = ReadAll({"revolvercut 1"}), uncut = ReadAll({"revolvercut 0"}), alone = ReadAll({"revolvercut"}), with = ReadAll({"revolvercut 1", "revolver 2", "revolverlog 1"});
    n += 4, wrong += !(cut.cut && cut.mode == d) + uncut.cut + !alone.cut + !(with.cut && with.mode == 2 && with.log == 1);
    int taken = 0;
    is("none of them", ReadAll({"revolverlogs 1", "myrevolver 0", "revolver_2", "sound bolt_revolver", "handmag 1", "revolver2 0"}, &taken), d, 0);
    is("gone again", ReadAll({}), d, 0);
    // The reader's words found inside another word (std::strstr's way): none may be in either of these.
    const std::string skin = g_src.empty() ? std::string() : ReadText(g_src + "skin.cpp");
    int inside = 0, asked = 0;
    static const char kFind[] = "std::strstr(line, \"";
    for (size_t at = skin.find(kFind); at != std::string::npos; at = skin.find(kFind, at + 1)) {
        const size_t q = at + sizeof(kFind) - 1, end = skin.find('"', q);
        const std::string word = skin.substr(q, end - q);
        ++asked;
        if (std::strstr("revolverlog 1", word.c_str()))
            ++inside, list += " \"" + word + "\" takes his line";
    }
    Report("t4", "the words: each by itself, the default with no line, said when it changes", !wrong && !taken && !inside && quiet == 0 && once == 1,
           "%d of %d wrong %s; %d lines of others taken; default %d; %d words of the reader's looked at", wrong, n, list.c_str(), taken, d, asked);
}

void RowWiring() {
    const char* what = "the wiring in src\\skin.cpp";
    const std::string skin = g_src.empty() ? std::string() : ReadText(g_src + "skin.cpp");
    if (skin.find("revolver.h") == std::string::npos) {
        Skip("t5", what, "the sources aren't here, or are without it");
        return;
    }
    const size_t draw = skin.find("void DrawIndexed(int which, ID3D11DeviceContext* ctx, UINT count, UINT start, INT base) {"), effects = skin.find("switch (effects::NoteDrawIndexed(", draw),
                 hook = skin.find("if (DrawRevolver(which, ctx, count, start, base))\n        return;", draw), scope = skin.find("if (scopeview::Drawing()) {", draw);
    const bool hooked = draw != std::string::npos && effects < hook && hook < scope && scope != std::string::npos && Times(skin, "if (DrawRevolver(") == 1;
    const std::string effects_ = ReadText(g_src + "effects.cpp");
    const bool instanced = Times(effects_, "if (instances == 1 && revolver::DrawOf(count, start) >= 0 &&") == 2 && Times(effects_, "skin::DrawRevolverInstanced(0, c, count") == 1 &&
                           Times(effects_, "skin::DrawRevolverInstanced(1, c, count") == 1;
    const bool words = Times(skin, "if (revolverWords.Read(line))") == 1 && Times(skin, "revolverWords.Done();") == 1 && Times(skin, "revolver::Words{}.Done();") == 1;
    const size_t body = skin.find("bool DrawRevolver("), end = skin.find("\n}\n", body);
    const std::string fn = body == std::string::npos ? std::string() : skin.substr(body, end - body);
    const bool own = Times(fn, "if (bound && stencil == kFirstPersonStencil && PlayersOwn(t_upload.bytes))\n            return false;") == 1 && Times(fn, "PlayersOwn(") == 2;
    const size_t sizes = fn.find("if (!revolver::SizesFit(his, ib, vb)) {"), cut = fn.find("draw.keep[i]");  // (nothing of it cut before both sizes are asked)
    const bool asked = sizes != std::string::npos && cut != std::string::npos && sizes < cut && fn.find("BuffersOf(ctx, ib, vb);") < sizes;
    const size_t uncut = fn.find("const NoNearCut whole(ctx, revolver::Uncut());");  // (once it's his, and before anything of it is drawn)
    const bool near6 = uncut != std::string::npos && sizes < uncut && uncut < cut && uncut < fn.find("g_origDrawIndexed[which](") && Times(fn, "return asEver();") == 3;
    const bool boundOnly = Times(fn, "const bool bound = !scopeview::Drawing() && t_upload.resource && BoundSlot(ctx, t_upload.resource) >= 0;") == 1;
    const bool kept = Times(skin, "constexpr UINT kGunPrefix = 6 * 48;") == 1 && Times(skin, "t_upload.bytes.assign(data, data + (whole ? p.size : kGunPrefix));") == 1 &&
                      Times(skin, "if (const UINT his = revolver::Kept(g_frameSerial.load(std::memory_order_relaxed), kGunPrefix); !whole && his > kGunPrefix)") == 1;
    const bool keeps = revolver::Kept(1000, 1000, 288) == 384 && revolver::Kept(1072, 1000, 288) == 384 && revolver::Kept(1073, 1000, 288) == 288 && revolver::Kept(1000, 1000, 4096) == 4096 &&
                       revolver::Kept(5, 0x80000000u, 288) == 288 && revolver::g_seenIn.load() == 0x80000000u;
    Report("t5", what, hooked && instanced && words && own && asked && near6 && boundOnly && kept && keeps,
           "the hook %d, the instanced ones %d, the words %d, the player's own by bones and stencil %d, both sizes asked first %d, no bones in a scope's picture %d, the bones kept %d %d", hooked, instanced, words,
           own, asked, boundOnly, kept, keeps);
}

// ---- The pieces ----
struct Bone {
    float m[12];
};
struct Turn {
    double r[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
};
Turn About(double x, double y, double z, double degrees) {
    const double l = std::sqrt(x * x + y * y + z * z), a = degrees / 57.29577951308232, c = std::cos(a), s = std::sin(a);
    x /= l, y /= l, z /= l;
    const double r[9] = {c + x * x * (1 - c), x * y * (1 - c) - z * s, x * z * (1 - c) + y * s, y * x * (1 - c) + z * s, c + y * y * (1 - c),
                         y * z * (1 - c) - x * s, z * x * (1 - c) - y * s, z * y * (1 - c) + x * s, c + z * z * (1 - c)};
    Turn t;
    std::copy(r, r + 9, t.r);
    return t;
}
struct Gun {  // his gun in the world: its frame, and each other bone on it as a matrix on the frame
    Turn turn;
    double at[3] = {1312.4, 57.2, -1604.9};
    Turn on[23];
    double move[23][3] = {};
};
Gun Closed() {
    Gun g;
    g.turn = About(0.3, 0.8, -0.5, 117);
    for (const revolver::Part& p : revolver::kParts)
        for (int i = 0; i < 3; ++i)
            g.move[p.bone][i] = p.closed[i];
    g.move[8][1] = 0.14008, g.move[8][2] = -0.30;  // the loader, behind it
    return g;
}
void TurnPiece(Gun& g, int part, const Turn& t) {  // about the piece's own middle: it stays where it is
    const revolver::Part& p = revolver::kParts[part];
    g.on[p.bone] = t;
    for (int r = 0; r < 3; ++r)
        g.move[p.bone][r] = p.rest[r] + p.closed[r] - (t.r[3 * r] * p.rest[0] + t.r[3 * r + 1] * p.rest[1] + t.r[3 * r + 2] * p.rest[2]);
}
Bone In(const Gun& g, int bone) {
    Bone b;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c)
            b.m[4 * r + c] = static_cast<float>(g.turn.r[3 * r] * g.on[bone].r[c] + g.turn.r[3 * r + 1] * g.on[bone].r[3 + c] + g.turn.r[3 * r + 2] * g.on[bone].r[6 + c]);
        b.m[4 * r + 3] = static_cast<float>(g.turn.r[3 * r] * g.move[bone][0] + g.turn.r[3 * r + 1] * g.move[bone][1] + g.turn.r[3 * r + 2] * g.move[bone][2] + g.at[r]);
    }
    return b;
}
std::vector<float> Palette(const Gun& g, const revolver::Draw& d) {
    std::vector<float> all;
    for (int k = 0; k < d.bones; ++k) {
        const Bone b = In(g, d.bone[k]);
        all.insert(all.end(), b.m, b.m + 12);
    }
    return all;
}
Gun Hijack() {  // SolomonHijacksCar_Solomon_Loop's own places: the rig's, its clip says nothing of the gun's pieces
    Gun g = Closed();
    constexpr double kAt[][4] = {{3, 0, 0.03465, 0.20236},   {2, 0, -0.18952, 0.49489}, {9, -0.02185, -0.09757, 0.41481},
                                 {4, 0, -0.02813, -0.02962}, {7, 0, 0.1086, 0.33819},   {22, -0.14631, 0.22383, 0.39287}};
    for (const auto& a : kAt)
        for (int i = 0; i < 3; ++i)
            g.move[static_cast<int>(a[0])][i] = a[1 + i];
    constexpr double kRod[9] = {0.00012, 1, 0, 0, 0, -1, -1, 0.00012, 0};
    std::copy(kRod, kRod + 9, g.on[22].r);
    return g;
}
uint32_t PartsIn(const revolver::Draw& d) {
    uint32_t all = 0;
    for (int k = 0; k < d.bones; ++k)
        if (const int p = revolver::PartOf(d.bone[k]); p >= 0)
            all |= 1u << p;
    return all;
}
float Worst(const revolver::Judged& j) { return *std::max_element(j.away, j.away + revolver::kPartCount); }

void RowPieces() {
    int closed = 0, moved = 0, car = 0, alike = 0, refused = 0;
    float worst = 0, column = 0;
    for (const revolver::Draw& d : kDraws) {
        Gun g = Closed();
        revolver::Judged j = revolver::Judge(d, Palette(g, d).data());
        closed += j.known && !j.apart && Worst(j) < 0.0015f;
        const Bone before[2] = {In(g, 2), In(g, 4)};
        TurnPiece(g, 0, About(1, 0, 0, -45));
        TurnPiece(g, 1, About(1, 0, 0, 20));
        TurnPiece(g, 2, About(0, 0, 1, 60));
        TurnPiece(g, 3, About(0, 0, 1, 60));
        j = revolver::Judge(d, Palette(g, d).data());
        moved += j.known && !j.apart;
        worst = std::max(worst, Worst(j));
        for (int i = 0; i < 2; ++i) {
            const Bone after = In(g, i ? 4 : 2);
            const float x = after.m[3] - before[i].m[3], y = after.m[7] - before[i].m[7], z = after.m[11] - before[i].m[11];
            column = std::max(column, std::sqrt(x * x + y * y + z * z));
        }
        j = revolver::Judge(d, Palette(Hijack(), d).data());
        car += j.known && j.apart == PartsIn(d) && PartsIn(d);
        Gun same = Closed();
        std::memset(same.move, 0, sizeof(same.move));
        j = revolver::Judge(d, Palette(same, d).data());
        alike += j.known && j.apart == PartsIn(d);
        const int f = revolver::FrameEntry(d);
        std::vector<float> bad = Palette(g, d);
        std::fill(bad.begin() + 12 * f, bad.begin() + 12 * f + 12, 0.0f);
        refused += !revolver::Judge(d, bad.data()).known && !revolver::Judge(d, bad.data()).apart;
        bad = Palette(g, d);
        bad[12 * f + 5] = std::numeric_limits<float>::quiet_NaN();
        refused += !revolver::Judge(d, bad.data()).known;
        bad = Palette(g, d);
        for (int i = 0; i < 12; ++i)
            bad[12 * f + i] *= i % 4 == 3 ? 1.0f : 1.2f;
        refused += !revolver::Judge(d, bad.data()).known;
        bad = Palette(g, d);
        bad[0] = std::numeric_limits<float>::quiet_NaN();  // (a piece of no numbers: apart, never at home)
        j = revolver::Judge(d, bad.data());
        refused += j.known && (j.apart & 1u << revolver::PartOf(d.bone[0]));
    }
    Report("t6", "where his pieces are, turned and 2 km out", closed == 8 && moved == 8 && car == 8 && alike == 8 && refused == 32,
           "closed: home in %d of 8 draws; cocked, pulled and turned: home in %d of 8 (%.2f cm at most, a matrix's last column moved %.0f cm); the car's clip: all apart in %d; every bone alike: all apart in %d; "
           "no numbers to go by: right in %d of 32",
           closed, moved, worst * 100.0f, column * 100.0f, car, alike, refused);
}

void RowPutBack() {
    int home = 0, asSent = 0;
    float worst = 0;
    Gun mixed = Closed();
    TurnPiece(mixed, 0, About(1, 0, 0, -45));  // the hammer cocked, at home: left alone; the trigger and the cylinder gone
    mixed.move[3][2] += 0.30, mixed.move[4][0] += 0.05;
    for (const revolver::Draw& d : kDraws)
        for (const Gun& g : {Hijack(), mixed}) {
            const std::vector<float> sent = Palette(g, d);
            std::vector<float> put = sent;
            const revolver::Judged j = revolver::Judge(d, sent.data());
            revolver::PutBack(d, j, put.data());
            const revolver::Judged after = revolver::Judge(d, put.data());
            bool good = after.known && !after.apart, same = true;
            for (int k = 0; k < d.bones; ++k) {
                const int p = revolver::PartOf(d.bone[k]);
                if (p >= 0 && (j.apart >> p & 1u)) {
                    worst = std::max(worst, after.away[p]);
                    good = good && after.away[p] < 0.0015f;
                    for (int i = 0; i < 12; ++i)  // (turned as the frame is)
                        good = good && (i % 4 == 3 || put[12 * k + i] == sent[12 * revolver::FrameEntry(d) + i]);
                } else {
                    same = same && std::memcmp(&put[12 * k], &sent[12 * k], 48) == 0;
                }
            }
            home += good, asSent += same;
        }
    // The rounds' own draw.
    const revolver::Draw& whole = kDraws[1];
    const Gun car = Hijack();
    const std::vector<float> sent = Palette(car, whole);
    const revolver::Judged j = revolver::Judge(whole, sent.data());
    int rounds = 0;
    for (const uint32_t later : {0u, 1u, 2u, 500u, 0xFFFFFFFFu}) {
        revolver::FrameNote n;
        revolver::NoteFrame(n, whole, j, sent.data(), 700);
        const Bone r = In(car, revolver::kRounds);
        Bone put = r;
        const bool did = revolver::PutRoundsBack(n, 700 + later, put.m);
        const bool is = revolver::Away(revolver::kParts[revolver::PartOf(revolver::kRounds)], &sent[12 * revolver::FrameEntry(whole)], put.m) < 0.0015f;
        rounds += later <= 1 ? did && is : !did && std::memcmp(&put, &r, sizeof(r)) == 0;
    }
    {
        revolver::FrameNote none, gun;
        Bone r = In(car, revolver::kRounds);
        const Bone was = r;
        rounds += !revolver::PutRoundsBack(none, 700, r.m) && std::memcmp(&r, &was, sizeof(r)) == 0;
        const std::vector<float> closed = Palette(Closed(), whole);  // a gun whole isn't noted at all
        revolver::NoteFrame(gun, whole, revolver::Judge(whole, closed.data()), closed.data(), 700);
        rounds += !gun.known;
        revolver::NoteFrame(gun, whole, j, sent.data(), 700);
        r = In(Closed(), revolver::kRounds);  // rounds at home on that frame: as sent, their turn with the cylinder theirs
        rounds += !revolver::PutRoundsBack(gun, 700, r.m);
    }
    Report("t7", "his pieces put back, 2 km out", home == 16 && asSent == 16 && rounds == 8,
           "home in %d of 16 (%.2f mm off at most), every other bone bit for bit as sent in %d of 16; the rounds' own draw right in %d of 8 cases", home, worst * 1000.0f, asSent, rounds);
}

// Every number standing by itself in a source: comments and quoted text out, an address or a number with a point one word.
std::vector<std::string> NumbersOf(const std::string& code) {
    const auto digit = [](char c) { return c >= '0' && c <= '9'; };
    std::vector<std::string> all;
    for (size_t i = 0; i < code.size();) {
        const char c = code[i];
        if (c == '/' && i + 1 < code.size() && code[i + 1] == '/') {
            i = std::min(code.find('\n', i), code.size());
        } else if (c == '/' && i + 1 < code.size() && code[i + 1] == '*') {
            const size_t end = code.find("*/", i + 2);
            i = end == std::string::npos ? code.size() : end + 2;
        } else if (c == '"') {
            for (++i; i < code.size() && code[i] != '"' && code[i] != '\n'; ++i)
                i += code[i] == '\\';
            ++i;
        } else if (c == '\'') {  // (a character by itself: '"' among them)
            i += i + 1 < code.size() && code[i + 1] == '\\' ? 4 : 3;
        } else if (weaponwords::WordChar(c) || c == '.') {
            size_t end = i;
            while (end < code.size() && (weaponwords::WordChar(code[end]) || code[end] == '.' || (code[end] == '\'' && digit(c))))
                ++end;
            if (digit(c)) {
                std::string n = code.substr(i, end - i);
                n.erase(std::remove(n.begin(), n.end(), '\''), n.end());
                while (!n.empty() && (n.back() == 'u' || n.back() == 'U' || n.back() == 'l' || n.back() == 'L'))
                    n.pop_back();
                all.push_back(n);
            }
            i = end;
        } else {
            ++i;
        }
    }
    return all;
}
void RowKeys() {
    const char* what = "his draws' counts and starts are nobody else's in src";
    if (g_src.empty()) {
        Skip("t8", what, "the sources aren't here");
        return;
    }
    const std::vector<std::string> probe = NumbersOf("a = {7032, 0}; // 8454\n b(7'032u, '\"', '\\n'); c = 0x011F7050; d = 7032.5f; \"1404\"; x7050; /* 3720 */ {4224,4278}");
    const auto in = [&](const char* n) { return static_cast<int>(std::count(probe.begin(), probe.end(), n)); };
    const bool reads = in("7032") == 2 && in("4224") == 1 && in("4278") == 1 && !in("8454") && !in("7050") && !in("1404") && !in("3720");
    constexpr const char* kHis[][2] = {{"7032", "0"}, {"8454", "8568"}, {"1404", "7050"}, {"3720", "0"}, {"504", "3720"}, {"4224", "4278"}};  // (816 and 435: t3)
    const auto pairs = [&](const std::vector<std::string>& n, std::string* list) {  // one of his counts with its start right after it
        int found = 0;
        for (size_t i = 0; i + 1 < n.size(); ++i)
            for (const auto& his : kHis)
                if (n[i] == his[0] && n[i + 1] == his[1]) {
                    ++found;
                    if (list)
                        *list += " " + n[i] + "/" + n[i + 1];
                }
        return found;
    };
    const bool told = pairs(NumbersOf("{7032, 0, 1}, kCount = 4224, kStart = 4278, {504u, 3'720u}"), nullptr) == 3 &&
                      pairs(NumbersOf("{168, 3720, 0x0}; wait(1404); {120, 4224, 48}, {3720, 180}, {7032, 8568}"), nullptr) == 0;
    int files = 0, doubles = 0, own = 0, magazine = 0;
    std::string list;
    WIN32_FIND_DATAA found;
    const HANDLE h = FindFirstFileA((g_src + "*").c_str(), &found);
    for (BOOL more = h != INVALID_HANDLE_VALUE; more; more = FindNextFileA(h, &found)) {
        const std::string name = found.cFileName;
        const auto ends = [&](const char* e) { return name.size() > std::strlen(e) && name.compare(name.size() - std::strlen(e), std::strlen(e), e) == 0; };
        if (!ends(".h") && !ends(".cpp") && !ends(".inc"))
            continue;
        if (name == "taurus44rows.h")  // (this fork's held .44, multiplayer's: the same gun's mesh, a row of its own)
            continue;
        if (name == "firstholds.inc")  // (measured turns and places by the thousand, no draw among them)
            continue;
        ++files;
        const std::string code = ReadText(g_src + name);
        std::string in_;
        if (const int n = pairs(NumbersOf(code), &in_); name == "revolver.h")
            own += n;
        else if (n)
            doubles += n, list += " " + name + in_;
        if (name == "mp7rows.h")
            magazine = Times(code, "kExtMagCount = 816, kExtMagStart = 0,");
    }
    if (h != INVALID_HANDLE_VALUE)
        FindClose(h);
    Report("t8", what, reads && told && files > 100 && own >= 6 && !doubles, "%d files read, %d doubles%s; %d in revolver.h; the MP7's extended magazine (816 from 0) in %d place, told apart by its buffers' sizes (t3)",
           files, doubles, list.c_str(), own, magazine);
}

void RowLines() {
    revolver::Showing s;
    char line[400] = "";
    unsigned long long now = 100000, lastSaid = 0;
    int seen = 0, noted = 0, tooSoon = 0;
    std::vector<std::string> all;
    const auto run = [&](int seconds, int draw, const revolver::Judged* j) {  // 72 pictures a second, both eyes
        for (int i = 0; i < seconds * 144; ++i, now += i % 2 ? 14 : 0) {
            if (revolver::Seen(s, draw, now, line, sizeof(line)))
                ++seen, all.push_back(line);
            if (revolver::Noted(s, j, j && revolver::PutsBack(revolver::Mode(), revolver::g_order, *j), now, line, sizeof(line))) {
                ++noted, all.push_back(line);
                tooSoon += lastSaid && now - lastSaid < 1000;
                lastSaid = now;
            }
        }
    };
    const auto last = [&](const char* what) { return !all.empty() && all.back().find(what) != std::string::npos; };
    revolver::g_mode = 1;
    const revolver::Judged home = revolver::Judge(kDraws[0], Palette(Closed(), kDraws[0]).data()), apart = revolver::Judge(kDraws[0], Palette(Hijack(), kDraws[0]).data());
    run(4, 0, &home);
    const bool first = seen == 1 && noted == 1 && all[0].find("(LOD 0)") != std::string::npos && last("every other piece at home");
    run(3, 1, &home), run(3, 4, &home);
    const bool lods = seen == 2 && noted == 1 && last("(LOD 2)");
    run(4, 0, &apart);
    const bool gone = seen == 2 && noted == 2 && last("pieces APART") && last("cylinder 29 cm, crane") && last("put back on the frame in 0 of them (its bones' order hasn't shown itself yet");
    for (const std::string& a : all)
        std::printf("     %s\n", a.c_str());
    revolver::g_mode = 2;
    run(4, 0, &home), run(2, 0, &apart);
    const bool back = noted == 4 && last("put back on the frame in 144 of them");
    std::printf("     %s\n", all.back().c_str());
    now += 4900, run(1, 0, &apart);
    const bool still = seen == 2;
    now += 5100, run(3, 0, nullptr);
    const bool again = seen == 3 && noted == 5 && last("not known");
    std::printf("     %s\n", all.back().c_str());
    revolver::g_mode = 1, revolver::g_order = true;
    run(1, 0, &home), run(2, 0, &apart);
    const bool shown = last("put back on the frame in 144 of them");
    revolver::g_order = false;
    revolver::g_mode = revolver::kDefault;
    Report("t9", "the lines, one when something starts or changes", first && lods && gone && back && still && again && shown && !tooSoon,
           "as he comes %d, another LOD %d, pieces apart %d, home and apart again %d, 4.9 s away the same showing %d, 5.1 s a new one %d, put back once the order has shown itself %d; %d of %d sooner than a second after the one before", first, lods, gone, back, still, again,
           shown, tooSoon, noted);
}

// Draws as the logs of the game have them ("Draw scan:" of a session of 2026-12-02 06:31, stride 48): batches of smoke and dust, a count that changes from picture to
// picture; and the two his own counts would be of. All out of one buffer of 8 MB (effects.cpp kQuadRing), whatever list of indices they go by.
void RowBatches() {
    constexpr uint32_t kRecorded[][2] = {{3600, 0}, {24, 3648}, {3648, 0}, {3654, 0}, {3636, 0}, {180, 3636}, {3630, 0}, {180, 3918}, {3618, 0}, {3840, 0}, {3852, 0}, {3882, 0},
                                         {3864, 0}, {3624, 0}, {3846, 0}, {3612, 0}, {3606, 0}, {168, 3720}, {180, 3720}, {120, 4224}, {2328, 0}, {4800, 0}, {15012, 0}};
    int byNumbers = 0, taken = 0, quads = 0;
    const auto ask = [&](uint32_t count, uint32_t start) {
        const int d = revolver::DrawOf(count, start), rounds = d < 0 ? revolver::RoundsOf(count, start) : -1, other = revolver::OthersOf(count, start), his = d >= 0 ? d : rounds >= 0 ? rounds : other;
        byNumbers += his >= 0;
        for (const uint32_t vb : {1024u * 1024u, 8u * 1024u * 1024u, 4096u * 4u * 48u})
            for (const uint32_t ib : {34044u, 17004u, 3264u, 49152u, 131072u})  // (his own index buffers' sizes too)
                taken += revolver::SizesFit(his, ib, vb);
    };
    for (const auto& r : kRecorded)
        ask(r[0], r[1]);
    const int recorded = byNumbers;
    for (uint32_t n = 1; n <= 4096; ++n)  // every batch there can be, from 0 and from where his rounds' draws start
        ask(6 * n, 0), ask(6 * n, 7050), ask(6 * n, 3720), quads += revolver::DrawOf(6 * n, 0) >= 0;
    Report("t11", "batches of smoke and dust never his, whatever their count", !recorded && quads == 3 && byNumbers == 5 && !taken,
           "%d of %d recorded have his numbers; of every batch of 1 to 4096 quads %d have a draw's of his from 0 (816, 3720, 7032), %d taken by their buffers' sizes", recorded, static_cast<int>(std::size(kRecorded)),
           quads, taken);
}

// Whether the order of the bones shows itself, and when his pieces are put back by it.
void RowOrder() {
    int shown = 0, wrongShown = 0, swaps = 0, moved = 0, rightly = 0, cases = 0;
    const auto putsBack = [&](bool is, bool should) { ++cases, rightly += is == should; };
    Gun cocked = Closed(), open = Closed(), off = Closed(), dropped = Closed();
    TurnPiece(cocked, 0, About(1, 0, 0, -45)), TurnPiece(cocked, 2, About(0, 0, 1, 60)), TurnPiece(cocked, 3, About(0, 0, 1, 60));
    for (const int b : {4, 7, 9, 22})  // the cylinder swung out with its crane, rounds and rod
        open.move[b][0] += 0.05, open.move[b][1] -= 0.03;
    off.move[4][1] -= 0.29;
    dropped.move[7][1] -= 0.80;  // the rounds alone, let fall
    for (const revolver::Draw& d : kDraws) {
        for (const Gun& g : {Closed(), cocked, Hijack()}) {
            const std::vector<float> sent = Palette(g, d);
            shown += revolver::OrderShown(revolver::Judge(d, sent.data()));
            for (int a = 0; a < d.bones; ++a)  // the same bones in any other order: two changed places, or all moved along
                for (int b = a + 1; b < d.bones; ++b) {
                    std::vector<float> other = sent;
                    std::swap_ranges(other.begin() + 12 * a, other.begin() + 12 * a + 12, other.begin() + 12 * b);
                    if (d.bone[a] == revolver::kLoader || d.bone[b] == revolver::kLoader) {  // (the loader's own place isn't asked: with it goes a piece's)
                        const int with = d.bone[a] == revolver::kLoader ? b : a;
                        if (revolver::PartOf(d.bone[with]) < 0 && d.bone[with] != revolver::kFrame)
                            continue;
                    }
                    ++swaps, wrongShown += revolver::OrderShown(revolver::Judge(d, other.data()));
                }
            for (int by = 1; by < d.bones; ++by) {
                std::vector<float> other = sent;
                std::rotate(other.begin(), other.begin() + 12 * by, other.end());
                ++swaps, wrongShown += revolver::OrderShown(revolver::Judge(d, other.data()));
            }
        }
        const revolver::Judged none;
        moved += revolver::OrderShown(none) || revolver::PutsBack(2, true, none);
        const auto j = [&](const Gun& g) { return revolver::Judge(d, Palette(g, d).data()); };
        for (const bool order : {false, true}) {
            putsBack(revolver::PutsBack(1, order, j(Closed())), false);
            putsBack(revolver::PutsBack(1, order, j(cocked)), false);
            putsBack(revolver::PutsBack(1, order, j(open)), false);
            putsBack(revolver::PutsBack(1, order, j(dropped)), false);
            putsBack(revolver::PutsBack(1, order, j(off)), order);
            putsBack(revolver::PutsBack(1, order, j(Hijack())), order);
            putsBack(revolver::PutsBack(2, order, j(Hijack())), true);
            putsBack(revolver::PutsBack(2, order, j(open)), true);
            putsBack(revolver::PutsBack(0, order, j(Hijack())), false);
        }
    }
    revolver::g_order = true, revolver::g_orderIn = 700;  // shown in a picture: used from the next on, a picture's passes all alike
    const bool next = !revolver::Order(700) && revolver::Order(701) && revolver::Order(5);
    revolver::g_order = false;
    ++cases, rightly += next && !revolver::Order(701);
    Report("t12", "the order of his bones shows itself, no other passes for it; a piece clear off the gun put back only then", shown == 24 && !wrongShown && !moved && rightly == cases,
           "shown in %d of 24 (closed, cocked and turned, the rig's own); %d of %d other orders pass; with no bones known %d; put back or left as it should in %d of %d", shown, wrongShown, swaps, moved,
           rightly, cases);
}

void RowCost() {
    std::vector<uint32_t> counts(4096);
    for (size_t i = 0; i < counts.size(); ++i)
        counts[i] = static_cast<uint32_t>(3 * (1 + (i * 2654435761u) % 9000));
    int n = 0;
    const auto from = std::chrono::steady_clock::now();
    for (int k = 0; k < 2000; ++k)
        for (const uint32_t c : counts)
            n += revolver::DrawOf(c, static_cast<uint32_t>(k)) >= 0 || revolver::RoundsOf(c, static_cast<uint32_t>(k)) >= 0 || revolver::OthersOf(c, static_cast<uint32_t>(k)) >= 0;
    const double ns = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - from).count() / (2000.0 * counts.size());
    Report("t10", "what a draw that isn't his costs", ns < 100.0, "%.2f ns a draw: %.4f ms for 5000 draws (%d his by chance)", ns, ns * 5000 * 1e-6, n);
}

}  // namespace

int main() {
    for (const std::string& folder : {std::string("src\\"), Above() + "src\\"})
        if (g_src.empty() && !ReadText(folder + "revolver.h").empty())
            g_src = folder;
    RowRuns();
    RowMesh();
    RowWhose();
    RowWords();
    RowWiring();
    RowPieces();
    RowPutBack();
    RowKeys();
    RowLines();
    RowBatches();
    RowOrder();
    RowCost();
    std::printf("%d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed;
}
