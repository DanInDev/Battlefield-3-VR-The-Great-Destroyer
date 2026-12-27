// The hands' skin points as the running mod makes them (src/palmskinread.h out of the game's own vertices, src/palmskinrun.cpp on the card): the same, bit for bit, as
// the points the flat hand was tuned on; anything else refused, said once and tried again; and no point of the game's meshes in src/palmskin.h. On Windows' own
// software device, the draw on a deferred context as the game's are.
// Local files alone hold the game's vertices and those points (build\survey\palmskin_hands.bin, palmskin.bin, palmskin_today.bin; tools/palmskin.cpp): not there,
// what needs them is skipped.
//   palmskintest

#include <windows.h>
#include <d3d11.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../src/log.h"
#include "../src/palmskinrun.h"
#include "palmskinfile.h"

namespace {

std::vector<std::string> g_said;

}  // namespace

void Log(const char* format, ...) {
    char line[700];
    va_list args;
    va_start(args, format);
    std::vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    g_said.push_back(line);
}

namespace {

using namespace palmskinread;

int g_checks = 0, g_failed = 0, g_skipped = 0;
void Check(const char* name, bool ok, const char* format, ...) {
    char text[600];
    va_list args;
    va_start(args, format);
    std::vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    ++g_checks, g_failed += !ok;
    std::printf("%s  %-3s %s\n", ok ? "pass" : "FAIL", name, text);
}
void Skip(const char* name, const char* why) { ++g_skipped, std::printf("SKIP  %-3s %s\n", name, why); }

std::vector<std::vector<uint8_t>> g_hands;  // each draw's vertices
Bytes Of(const std::vector<uint8_t>& v, uint32_t stride = kStride) { return {v.data(), v.size(), stride}; }

void Numbers() {
    // Every half float to five places, as the text of today's table was written and read.
    int wrong = 0, all = 0;
    for (int h = 0; h < 0x10000; ++h) {
        if (((h >> 10) & 0x1F) == 0x1F)
            continue;
        char text[64];
        std::snprintf(text, sizeof(text), "%.5f", static_cast<double>(Half(static_cast<uint16_t>(h))));
        const float read = std::strtof(text, nullptr), made = Five(static_cast<uint16_t>(h));
        ++all, wrong += std::memcmp(&read, &made, 4) != 0;
    }
    Check("N1", wrong == 0, "all %d half floats to five places, as written and read as text: %d otherwise", all, wrong);
    bool one = true;
    for (int d = 0; d < kDraws; ++d)
        for (const uint32_t start : kDraw[d].start)
            one = one && DrawOf(kDraw[d].count, start, 0) == d && DrawOf(kDraw[d].count, start, 1) == -1 && DrawOf(kDraw[d].count + 3, start, 0) == -1 && DrawOf(kDraw[d].count, start + 3, 0) == -1;
    Check("N2", one && kDraw[kDimasGloves].count == 9684 && kDraw[kDimasFingers].count == 4890, "the draws by their count and start; the bare arms' in both their states");
}

void Table() {
    int all = 0, bad = 0;
    for (const SkinTable& t : palmflat::kSkinTables) {
        all += t.count;
        for (int i = 0; i < t.count; ++i)
            bad += t.points[i].draw >= kDraws || t.points[i].finger < -1 || t.points[i].finger > 4 || t.points[i].part > 3;
        bad += t.count > palmflat::kPointsMost || !t.sum;
    }
    Check("T1", all == 3148 && bad == 0, "%d points in six tables, %d not right", all, bad);
    std::string text;
    for (const char* at : {"src\\palmskin.h", "..\\src\\palmskin.h"}) {
        FILE* f = nullptr;
        if (!text.empty() || fopen_s(&f, at, "rb") || !f)
            continue;
        for (int c; (c = std::fgetc(f)) != EOF;)
            text += static_cast<char>(c);
        std::fclose(f);
    }
    if (text.empty()) {
        Skip("T2", "src isn't here");
        return;
    }
    // Between the first table and the last: whole numbers alone, four a point; the only fractions in the file are the six faces and their middles.
    const size_t faces = text.find("kSkinTables[6]");
    int fractions = 0, after = 0, entries = 0, inEntry = 0, four = 0;
    for (size_t i = text.find("namespace palmflat {"); i < text.size(); ++i) {
        const bool point = text[i] == '.' && i > 0 && std::isdigit(static_cast<unsigned char>(text[i - 1]));
        fractions += point && i < faces, after += point && i > faces;
        if (i >= faces)
            continue;
        if (text[i] == '{')
            inEntry = 0;
        inEntry += text[i] == ',';
        if (text[i] == '}' && text[i - 1] != '{' && std::isdigit(static_cast<unsigned char>(text[i - 1])))
            ++entries, four += inEntry == 3;
    }
    Check("T2", faces != std::string::npos && fractions == 0 && after == 36 && entries == 3148 && four == entries && text.find("SkinPoint") == std::string::npos,
          "src\\palmskin.h: %d entries of four whole numbers, no place and no share (%d fractions among them; %d in the six faces and middles)", entries, fractions, after);
}

void Points() {
    if (g_hands.empty()) {
        Skip("P1-P5", "no build\\survey\\palmskin_hands.bin here");
        return;
    }
    const Bytes whole[kDraws] = {Of(g_hands[0]), Of(g_hands[1]), Of(g_hands[2]), Of(g_hands[3])};
    std::vector<std::vector<uint8_t>> today;
    const bool have = palmskinfile::Pieces(palmskinfile::Read("palmskin_today.bin"), palmskinfile::kPointsMark, kSkins, today);
    int same = 0, all = 0, right = 0;
    static SkinPoint made[kSkins][palmflat::kPointsMost];
    double micros[kSkins] = {};
    for (int i = 0; i < kSkins; ++i) {
        const SkinTable& t = palmflat::kSkinTables[i];
        for (int n = 0; n < 20; ++n) {
            const auto from = std::chrono::steady_clock::now();
            const Got got = Make(t, i % 2 == 1, whole, made[i]);
            micros[i] = std::max(micros[i], std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - from).count());
            right += n == 0 && got == Got::kAsMeasured;
        }
        if (have && today[static_cast<size_t>(i)].size() == static_cast<size_t>(t.count) * sizeof(SkinPoint))
            for (int k = 0; k < t.count; ++k, ++all) {
                SkinPoint was;
                std::memcpy(&was, &today[static_cast<size_t>(i)][static_cast<size_t>(k) * sizeof(SkinPoint)], sizeof(was));
                const SkinPoint& p = made[i][k];
                same += std::memcmp(was.at, p.at, 12) == 0 && std::memcmp(was.bone, p.bone, 4) == 0 && std::memcmp(was.share, p.share, 4) == 0 && was.finger == p.finger && was.part == p.part;
            }
    }
    Check("P1", right == kSkins, "%d of the six skins out of the game's vertices as measured (%.0f %.0f %.0f %.0f %.0f %.0f us at the most of twenty)", right, micros[0], micros[1], micros[2], micros[3], micros[4], micros[5]);
    if (have)
        Check("P2", same == 3148 && all == 3148, "%d of %d points bit for bit as the table of 2026-12-23 had them", same, all);
    else
        Skip("P2", "no build\\survey\\palmskin_today.bin here");
    const palmskinfile::Loaded& l = palmskinfile::Get();
    if (l.why.empty()) {
        int alike = 0;
        for (int i = 0; i < kSkins; ++i)
            alike += palmflat::kSkins[i].count == palmflat::kSkinTables[i].count && Sum(palmflat::kSkins[i].points, palmflat::kSkins[i].count) == Sum(made[i], palmflat::kSkinTables[i].count);
        Check("P3", alike == kSkins, "the tests' own file (%s): the same", l.where.c_str());
    } else {
        Skip("P3", l.why.c_str());
    }
    // Anything else is refused.
    int stride = 0, tooShort = 0, changed = 0, none = 0, unseen = 0;
    for (int i = 0; i < kSkins; ++i) {
        const SkinTable& t = palmflat::kSkinTables[i];
        for (int d = 0; d < kDraws; ++d) {
            const uint32_t needs = Needs(t, d);
            if (!needs)
                continue;
            Bytes of[kDraws];
            const auto again = [&] { std::copy(std::begin(whole), std::end(whole), of); };
            again(), of[d].stride = 44, stride += Make(t, i % 2 == 1, of, made[i]) == Got::kStride;
            again(), of[d].size = needs * kStride - 1, tooShort += Make(t, i % 2 == 1, of, made[i]) == Got::kShort;
            again(), of[d].at = nullptr, none += Make(t, i % 2 == 1, of, made[i]) == Got::kNoBytes;
            again();
            // One point's place by the least there is, one's bone, one's share.
            std::vector<uint8_t> other = g_hands[static_cast<size_t>(d)];
            of[d].at = other.data();
            // (Of a point that hangs on two bones, by the entry that has the most of it: an entry with no share is nothing.)
            int at = 0;
            uint32_t entry = 0;
            for (int k = 0; k < t.count; ++k) {
                if (t.points[k].draw != d)
                    continue;
                const uint8_t* const share = &other[t.points[k].at * static_cast<size_t>(kStride) + kSharesAt];
                const int most = static_cast<int>(std::max_element(share, share + 4) - share);
                if (share[most] > 130 && share[most] < 220)
                    at = t.points[k].at, entry = static_cast<uint32_t>(most);
            }
            for (const uint32_t byte : {2u, kBonesAt + entry, kSharesAt + entry}) {
                uint8_t& b = other[static_cast<size_t>(at) * kStride + byte];
                const uint8_t was = b;
                b = static_cast<uint8_t>(byte == kSharesAt + entry ? was - 9 : was ^ 1);
                changed += Make(t, i % 2 == 1, of, made[i]) == Got::kChanged;
                b = was;
            }
            // ... and a vertex that's none of its points changes nothing.
            std::vector<bool> used(needs, false);
            for (int k = 0; k < t.count; ++k)
                if (t.points[k].draw == d)
                    used[t.points[k].at] = true;
            other[static_cast<size_t>(std::find(used.begin(), used.end(), false) - used.begin()) * kStride] ^= 0xFF;
            unseen += Make(t, i % 2 == 1, of, made[i]) == Got::kAsMeasured;
        }
    }
    Check("P4", stride == 8 && tooShort == 8 && none == 8 && unseen == 8, "another stride (%d of 8), a buffer a byte too short (%d), none (%d): refused; a vertex that's none of its points: nothing (%d)", stride, tooShort, none, unseen);
    Check("P5", changed == 24, "one point's place, bone or share changed: refused (%d of 24)", changed);
}

bool Said(const char* text) {
    return std::any_of(g_said.begin(), g_said.end(), [&](const std::string& s) { return s.find(text) != std::string::npos; });
}
template <class T>
void Let(T*& p) {
    if (p)
        p->Release();
    p = nullptr;
}

void Card() {
    if (g_hands.empty()) {
        Skip("C1-C13", "no build\\survey\\palmskin_hands.bin here");
        return;
    }
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext *now = nullptr, *later = nullptr;
    const D3D_FEATURE_LEVEL level = D3D_FEATURE_LEVEL_11_0;
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, &level, 1, D3D11_SDK_VERSION, &device, nullptr, &now)) || FAILED(device->CreateDeferredContext(0, &later))) {
        Skip("C1-C13", "no software device here");
        return;
    }
    // (As the game's: the section somewhere in a buffer the processor can't read.)
    const auto make = [&](const std::vector<uint8_t>& v, UINT offset, size_t size) {
        std::vector<uint8_t> all(offset + size);
        std::copy(v.begin(), v.begin() + static_cast<ptrdiff_t>(std::min(size, v.size())), all.begin() + offset);
        const D3D11_BUFFER_DESC desc{static_cast<UINT>(all.size()), D3D11_USAGE_IMMUTABLE, D3D11_BIND_VERTEX_BUFFER, 0, 0, 0};
        const D3D11_SUBRESOURCE_DATA data{all.data(), 0, 0};
        ID3D11Buffer* b = nullptr;
        device->CreateBuffer(&desc, &data, &b);
        return b;
    };
    const auto draw = [&](int d, ID3D11Buffer* b, UINT offset, UINT stride = kStride, int state = 0) {
        later->IASetVertexBuffers(0, 1, &b, &stride, &offset);
        palmskinrun::Drawn(later, kDraw[d].count, kDraw[d].start[state], 0);
    };
    const auto picture = [&] {
        palmskinrun::Present();
        now->Flush();
        Sleep(1);
    };
    const auto have = [&] {
        int n = 0;
        for (int i = 0; i < kSkins; ++i)
            n += palmskinrun::g_skin[i].load() != nullptr;
        return n;
    };
    const auto unbind = [&] {  // (nothing of the test's own holds a buffer after it)
        ID3D11Buffer* none = nullptr;
        const UINT zero = 0;
        later->IASetVertexBuffers(0, 1, &none, &zero, &zero);
        ID3D11CommandList* list = nullptr;
        later->FinishCommandList(FALSE, &list);
        Let(list);
        now->ClearState(), now->Flush();
    };
    constexpr UINT kOffset = 186288;
    ID3D11Buffer* game[kDraws];
    for (int d = 0; d < kDraws; ++d)
        game[d] = make(g_hands[static_cast<size_t>(d)], kOffset, g_hands[static_cast<size_t>(d)].size() + 480);
    const auto as = [&](int i) {
        const palmflat::Skin* const s = palmskinrun::g_skin[i].load();
        return s && s->count == palmflat::kSkinTables[i].count && Sum(s->points, s->count) == palmflat::kSkinTables[i].sum && std::memcmp(s->down, palmflat::kSkinTables[i].down, 12) == 0 &&
               std::memcmp(s->centre, palmflat::kSkinTables[i].centre, 12) == 0;
    };
    {
        Check("C1", !palmskinrun::Of(0) && !palmskinrun::g_busy.load(), "before any draw: no skin, nothing to do");
        int pictures = 0;
        for (; pictures < 60 && have() < 2; ++pictures)
            draw(kMarines, game[kMarines], kOffset), picture();
        Check("C2", as(0) && as(1) && have() == 2 && pictures <= 6, "the Marines' gloves, drawn on a deferred context: both skins after %d pictures", pictures);
        std::printf("      %s\n      %s\n", g_said.empty() ? "" : g_said[0].c_str(), g_said.size() < 2 ? "" : g_said[1].c_str());
        Check("C3", g_said.size() == 2 && Said("Palm skin: the Marines' left glove: 495 points out of your own game, as measured (") && Said("the Marines' right glove: 500 points"), "a line each");
        const palmflat::Skin* const kept = palmskinrun::Of(0);
        // (The level goes, its buffer with it: the skin stays, and another's drawn from again isn't read.)
        unbind();
        const ULONG left = game[kMarines]->Release();
        ID3D11Buffer* next = make(g_hands[kMarines], 0, g_hands[kMarines].size());
        for (int i = 0; i < 5; ++i)
            draw(kMarines, next, 0), picture();
        Check("C4", left == 0 && palmskinrun::Of(0) == kept && as(0) && g_said.size() == 2 && !palmskinrun::g_busy.load() && !(palmskinrun::g_wants.load() & 1u << kMarines),
              "nothing of the game's is held (%lu left), the skin stays, no draw of it is looked at again", left);
        Let(next), game[kMarines] = nullptr;
    }
    {
        // Dima's: two draws, the fingers some pictures late; Blackburn's with the cuffs off.
        for (int i = 0; i < 8; ++i)
            draw(kDimasGloves, game[kDimasGloves], kOffset), picture();
        const int before = have();
        int pictures = 0;
        for (; pictures < 60 && have() < 4; ++pictures)
            draw(kDimasGloves, game[kDimasGloves], kOffset), draw(kDimasFingers, game[kDimasFingers], kOffset), picture();
        Check("C5", before == 2 && as(2) && as(3) && pictures <= 6, "Dima's hands: none by his gloves alone, both %d pictures after his fingers are drawn too", pictures);
        for (pictures = 0; pictures < 60 && have() < 6; ++pictures)
            draw(kBare, game[kBare], kOffset, kStride, 1), picture();
        picture();  // (the next one: it's looked at once more, and no more)
        Check("C6", as(4) && as(5) && pictures <= 6 && palmskinrun::g_wants.load() == 0 && !palmskinrun::g_busy.load(), "the bare hands, the cuffs off: after %d pictures; nothing more is wanted", pictures);
    }
    {
        // What isn't it: tried twenty times, a pause between, said once; and from another buffer after all.
        palmskinrun::Reset();
        g_said.clear();
        std::vector<uint8_t> other = g_hands[kBare];
        for (const int i : {4, 5})
            other[palmflat::kSkinTables[i].points[0].at * static_cast<size_t>(kStride)] ^= 4;
        ID3D11Buffer *wrong = make(other, 0, other.size()), *little = make(other, 0, other.size() - 600);
        int pictures = 0;
        for (; pictures < 2000 && g_said.empty(); ++pictures)
            draw(kBare, wrong, 0), picture();
        for (int i = 0; i < 100; ++i)
            draw(kBare, wrong, 0), picture();
        Check("C7", g_said.size() == 2 && Said("the bare left hand: not read out of your own game, that hand is laid flat on nothing: its mesh isn't the one") && Said("(20 tries)") && have() == 0 && pictures > 500,
              "another mesh: given up after %d pictures, one line a hand", pictures);
        if (!g_said.empty())
            std::printf("      %s\n", g_said[0].c_str());
        for (pictures = 0; pictures < 60 && have() < 2; ++pictures)
            draw(kBare, game[kBare], kOffset), picture();
        Check("C8", as(4) && as(5) && pictures <= 6, "... and the right one, drawn later: read after %d pictures", pictures);
        palmskinrun::Reset(), g_said.clear();
        for (int i = 0; i < 1000 && g_said.empty(); ++i)
            draw(kBare, little, 0), picture();
        const bool tooShort = Said("too short");
        palmskinrun::Reset(), g_said.clear();
        for (int i = 0; i < 1000 && g_said.empty(); ++i)
            draw(kBare, game[kBare], kOffset, 44), picture();
        const bool stride = Said("44 bytes each, not 48");
        palmskinrun::Reset(), g_said.clear();
        for (int i = 0; i < 1000 && g_said.empty(); ++i)
            draw(kBare, nullptr, 0), picture();
        Check("C9", tooShort && stride && Said("no vertices of its own were bound"), "a buffer too short, another stride, none: each said, none read");
        palmskinrun::Reset();
        Let(wrong), Let(little);
    }
    const auto spoilt = [&](std::initializer_list<int> hands) {
        std::vector<uint8_t> v = g_hands[kBare];
        for (const int i : hands)
            v[palmflat::kSkinTables[i].points[0].at * static_cast<size_t>(kStride)] ^= 4;
        return v;
    };
    {
        // One hand of the two isn't as measured: the other is read all the same, and each line has its own hand's sums.
        for (const int bad : {4, 5}) {
            palmskinrun::Reset(), g_said.clear();
            const std::vector<uint8_t> v = spoilt({bad});
            const Bytes of[kDraws] = {{}, {}, {}, Of(v)};
            static SkinPoint made[palmflat::kPointsMost];
            uint64_t sum = 0;
            Make(palmflat::kSkinTables[bad], bad % 2 == 1, of, made, &sum);
            char sums[80];
            std::snprintf(sums, sizeof(sums), "(%016llx, not %016llx) (20 tries)", static_cast<unsigned long long>(sum), static_cast<unsigned long long>(palmflat::kSkinTables[bad].sum));
            ID3D11Buffer* half = make(v, 0, v.size());
            int pictures = 0;
            for (; pictures < 60 && have() < 1; ++pictures)
                draw(kBare, half, 0), picture();
            const bool other = as(9 - bad) && have() == 1 && pictures <= 6;
            for (int i = 0; i < 2000; ++i)
                draw(kBare, half, 0), picture();
            Check("C10", other && as(9 - bad) && have() == 1 && g_said.size() == 2 && Said(kName[bad]) && Said(sums) && !palmskinrun::g_busy.load(), "%s changed alone: the other read after %d pictures, its own refused with its own sums", kName[bad], pictures);
            for (pictures = 0; pictures < 60 && have() < 2; ++pictures)
                draw(kBare, game[kBare], kOffset), picture();
            Check("C10", as(4) && as(5) && pictures <= 6, "... and from the right mesh later, after %d pictures", pictures);
            Let(half);
        }
    }
    {
        // One left is held, so no other can have its address; another one, or the same from another place in it, is tried afresh and said again.
        palmskinrun::Reset(), g_said.clear();
        std::vector<uint8_t> v = spoilt({4, 5});
        const UINT second = static_cast<UINT>(v.size());
        v.insert(v.end(), g_hands[kBare].begin(), g_hands[kBare].end());
        ID3D11Buffer *first = make(spoilt({4, 5}), 0, g_hands[kBare].size()), *both = make(v, 0, v.size());
        for (int i = 0; i < 2000 && g_said.size() < 2; ++i)
            draw(kBare, first, 0), picture();
        unbind();
        const ULONG held = first->Release();  // (the level's gone)
        const size_t once = g_said.size();
        for (int i = 0; i < 2000 && g_said.size() < 4; ++i)
            draw(kBare, both, 0), picture();
        const size_t twice = g_said.size();
        int pictures = 0;
        for (; pictures < 60 && have() < 2; ++pictures)
            draw(kBare, both, second), picture();
        picture(), unbind();
        const ULONG left = both->Release();
        Check("C11", held == 1 && once == 2 && twice == 4 && as(4) && as(5) && pictures <= 6 && left == 0,
              "a refused buffer is held (%lu), another one refused is said again (%d, %d lines), the same one from another place read after %d pictures; then nothing is held (%lu)", held, static_cast<int>(once), static_cast<int>(twice), pictures, left);
    }
    {
        // Whose arms they are isn't known for a moment, or never ("dimaarms 0"): the Marines' are asked for, and on a level without them it's the hand that's there.
        palmskinrun::Reset(), g_said.clear();
        const auto until = [&](int d, int second, int n) {
            for (int i = 0; i < 60 && have() < n; ++i) {
                draw(d, game[d], kOffset);
                if (second >= 0)
                    draw(second, game[second], kOffset);
                picture();
            }
        };
        until(kBare, -1, 2);
        const bool bare = palmskinrun::Of(0) == palmskinrun::g_skin[4].load() && palmskinrun::Of(1) == palmskinrun::g_skin[5].load() && palmskinrun::Of(0) && !palmskinrun::Of(2) && !palmskinrun::Of(3);
        until(kDimasGloves, kDimasFingers, 4);
        const bool dimas = palmskinrun::Of(0) == palmskinrun::g_skin[2].load() && palmskinrun::Of(1) == palmskinrun::g_skin[3].load();
        const bool back = palmskinrun::Of(4) == palmskinrun::g_skin[4].load() && palmskinrun::Of(0) == palmskinrun::g_skin[4].load() && palmskinrun::Of(1) == palmskinrun::g_skin[3].load();
        const bool uncounted = palmskinrun::g_asked[0].load() == 0 && palmskinrun::g_asked[1].load() == 0;
        game[kMarines] = make(g_hands[kMarines], 0, g_hands[kMarines].size());
        draw(kMarines, game[kMarines], 0);
        const bool theirs = !palmskinrun::Of(0) && !palmskinrun::Of(1);  // (drawn: their own is on its way)
        for (int i = 0; i < 60 && have() < 6; ++i)
            draw(kMarines, game[kMarines], 0), picture();
        Check("C12", bare && dimas && back && uncounted && theirs && as(0) && palmskinrun::Of(0) == palmskinrun::g_skin[0].load() && palmskinrun::Of(1) == palmskinrun::g_skin[1].load(),
              "no Marines' glove drawn: the bare hand's (%d), Dima's once read (%d), the last handed out (%d), each on its own side; theirs drawn: none till it's read, then their own (%d)", bare, dimas, back, theirs);
    }
    {
        // Wanted for long where nothing of it is ever drawn: one line says why.
        palmskinrun::Reset(), g_said.clear();
        for (int i = 0; i < 5000; ++i) {
            palmskinrun::Of(0);
            palmskinrun::Present();
        }
        Check("C13", g_said.size() == 1 && Said("the Marines' left glove: wanted 720 times and not there yet") && Said("your game hasn't drawn it") && !palmskinrun::g_busy.load(), "wanted 5000 times, never drawn: %d line", static_cast<int>(g_said.size()));
        if (!g_said.empty())
            std::printf("      %s\n", g_said[0].c_str());
        palmskinrun::Reset();
    }
    for (ID3D11Buffer*& b : game)
        Let(b);
    Let(later), Let(now), Let(device);
}

}  // namespace

int main() {
    if (!palmskinfile::Pieces(palmskinfile::Read("palmskin_hands.bin"), palmskinfile::kHandsMark, kDraws, g_hands))
        g_hands.clear();
    Numbers(), Table(), Points(), Card();
    std::printf("palmskintest: %d checks, %d failed, %d skipped\n", g_checks, g_failed, g_skipped);
    return g_failed;
}
