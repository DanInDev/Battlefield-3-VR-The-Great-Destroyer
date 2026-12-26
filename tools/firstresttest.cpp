// The hands on a gun from its first picture, the first time in a start too: src/firstrest.h and src/firstrestrun.h (the file, the set that comes with the
// mod, the guess, the way onto the learnt hold), without the game. Each check prints PASS or FAIL (SKIP without its recording), then the totals; the exit code
// is the number failed.
//   f1  a hold's bones: every hand's entry of every arms' row has its bone, a hold spread over the rows and gathered again is the same bit for bit
//   f2  the set that comes with the mod: every one whole, its palms where the rows have them, one a gun and foregrip
//   f3  written and read back bit for bit, one and a full table; its size
//   f4  every damaged form: empty, cut at every length class, one bit turned anywhere, another file, another version, a count that lies, one bent hold
//   f5  the arms: a hold learnt on others is never given; the mod's own is; learnt on these it is
//   f6  another gun with as many indices (its hands elsewhere), a rest learnt wrong: neither kept nor given
//   f7  a full table: the one longest not held goes; what's held again is first; unchanged, nothing is written
//   f8  a foregrip: its own hold; not seen yet, the one held last
//   f9  two starts through the real files: the first keeps, the second gives it bit for bit; a damaged file is written anew; nowhere to write is said, not fatal
//   f10 the word: 0, 1, none, twice, in another word, its line blanked; off, nothing is given nor kept
//   f11 the guess: its palms where the row's are, the hands whole
//   f12 the way onto the learnt hold: from the one to the other without a step
//   f13 the time a draw spends: Give and Keep
//   f14 the first draw of the AS Val and of the Mk11 (their recordings' own hands, brought up as the game raises a gun), without and with
//   f15 the wiring in src\skin.cpp
//   f16 skin.cpp's own steps (src/firstrestrig.inl as it is): a start, a level's change to other arms, a gun only the file knows, foregrips, the word off with
//       a gun in hand, the sights up
//   f17 the same through the AS Val's and the Mk11's recordings, every picture of the game's own hands: where they're drawn, the file written once
//   f18 a file there that can't be opened is left alone; nothing is written before the file is read
// Usage: firstresttest [build\survey] [a firstrest.bin to write, for tools/firstholds.py]

#include "../src/firstrestrun.h"
#include "../src/rigsettle.h"
#include "../src/foregrips.h"
#include "../src/handpose.h"
#include "../src/heldpalms.h"
#include "../src/seatrest.h"

#include "../src/asvalrows.h"
#include "../src/f2000rows.h"
#include "../src/g36crows.h"
#include "../src/mp7rows.h"
#include "../src/p90rows.h"
#include "../src/pkprows.h"
#include "../src/r870rows.h"
#include "../src/sg553rows.h"

#include <atomic>
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <random>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>

namespace {

using namespace firstrest;

int g_checks = 0, g_failed = 0;
void Check(bool ok, const char* what) {
    ++g_checks;
    g_failed += !ok;
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
}

Entry Some(uint32_t gun, int arms, const char* from, int foregrip = 0) {
    Entry e;
    e.gun = gun, e.arms = static_cast<uint8_t>(arms), e.foregrip = static_cast<uint8_t>(foregrip);
    for (const Shipped& s : kShipped)
        if (std::strcmp(s.from, from) == 0)
            Unpack(s, e.hold);
    return e;
}
void Move(Entry& e, float x, float y, float z) {
    for (auto& m : e.hold.rel)
        m[3] += x, m[7] += y, m[11] += z;
}
bool Same(const Entry& a, const Entry& b) { return std::memcmp(&a, &b, sizeof(a)) == 0; }

// skin.cpp's kArmDraws' roles.
constexpr const char* kRoles[dimaarms::kRowCount] = {"LLLLLLLLLLLLLLLLLLLLLLLRRRRRRRRRRRRRRRRRRRRRR", "--LLL-LLLLLLLrrrRRRRRRRRRRRRRRRRRRRRRRr", "LLLLL-L-LLRRRRR-RR",
                                                  "cllllll-rrrrrr", "cc-ccccccccccccllllLLLLLLLLLLLLLLLLLLLLLLlrrrrrRRRRRRRr", "c---ccccccccccccc"};

void Bones() {
    bool all = true, once = true;
    uint64_t met = 0;
    for (int r = 0; r < dimaarms::kRowCount; ++r)
        for (int k = 0; kRoles[r][k]; ++k) {
            const int b = RowBone(r, k);
            if (kRoles[r][k] == 'L' || kRoles[r][k] == 'R')
                all = all && b >= 0;
            if (b >= 0 && (r == 0 || r == dimaarms::kForearmsRow))
                met |= uint64_t{1} << b;
        }
    for (int a = 0; a < kBones; ++a)
        for (int b = 0; b < a; ++b)
            once = once && kBone[a] != kBone[b];
    Check(all && once && met == kAllHave, "f1 every hand's entry of every arms' row has its bone, each bone once; the gloves' and the forearms' rows give all 52");
    const Entry e = Some(15012, kMarines, "ASVal_partial");
    float rows[dimaarms::kRowCount][60][12] = {};
    for (int r = 0; r < dimaarms::kRowCount; ++r)
        for (int k = 0; k < dimaarms::kMarineRows[r].count; ++k)
            if (const int b = RowBone(r, k); b >= 0)
                std::memcpy(rows[r][k], e.hold.rel[b], sizeof(rows[r][k]));
    Hold back;
    for (int r = 0; r <= dimaarms::kForearmsRow; r += dimaarms::kForearmsRow)
        for (int k = 0; k < dimaarms::kMarineRows[r].count; ++k)
            if (const int b = RowBone(r, k); b >= 0)
                std::memcpy(back.rel[b], rows[r][k], sizeof(back.rel[b])), back.have |= uint64_t{1} << b;
    Check(std::memcmp(&back, &e.hold, sizeof(back)) == 0, "f1 a hold spread over the rows and gathered again is the same bit for bit");
}

void TheSet() {
    bool good = true, one = true;
    std::printf("     %d holds come with the mod:", kShippedCount);
    for (int i = 0; i < kShippedCount; ++i) {
        Hold h;
        Unpack(kShipped[i], h);
        good = good && Good(h) && h.have == kAllHave;
        std::printf(" %s", kShipped[i].from);
        for (int j = 0; j < i; ++j)
            one = one && !(kShipped[i].gun == kShipped[j].gun && kShipped[i].foregrip == kShipped[j].foregrip);
    }
    std::printf("\n");
    Check(good && one, "f2 every hold of the set whole (52 bones, none bent), one a gun and foregrip");
    struct Row {
        uint32_t gun;
        const float *right, *left;
    };
    static constexpr float kM416R[3] = {-0.063f, -0.091f, 0.224f}, kM416L[3] = {0.007f, -0.144f, 0.687f};  // (its logs' and M320.bin's)
    static constexpr float kAk74R[3] = {-0.032f, -0.080f, 0.193f}, kAk74L[3] = {0.001f, -0.031f, 0.548f}, kM4R[3] = {-0.054f, -0.114f, 0.255f},
                           kM4L[3] = {0.012f, -0.041f, 0.612f}, kMk11R[3] = {-0.054f, -0.114f, 0.254f}, kMk11L[3] = {0.012f, -0.041f, 0.612f},
                           kM1014R[3] = {-0.038f, -0.030f, 0.217f}, kM1014L[3] = {-0.017f, 0.020f, 0.660f};
    const Row rows[] = {{asvalrows::kBody, asvalrows::kRightPalm, asvalrows::kLeftPalm}, {f2000rows::kBody, f2000rows::kRightPalm, f2000rows::kLeftPalm},
                        {g36crows::kBody, g36crows::kRightPalm, g36crows::kLeftPalm},    {mp7rows::kBody, mp7rows::kRightPalm, mp7rows::kLeftPalm},
                        {p90rows::kBody, p90rows::kRightPalm, p90rows::kLeftPalm},       {pkprows::kBody, pkprows::kRightPalm, pkprows::kLeftPalm},
                        {r870rows::kBody, r870rows::kRightPalm, r870rows::kLeftPalm},    {sg553rows::kBody, sg553rows::kRightPalm, sg553rows::kLeftPalm},
                        {12768, kM416R, kM416L}, {21723, kAk74R, kAk74L}, {22194, kM4R, kM4L}, {12456, kMk11R, kMk11L}, {13377, kM1014R, kM1014L}};
    bool fits = true;
    float worst = 0.0f;
    for (const Row& r : rows) {
        const Shipped* s = ShippedFor(r.gun, 0);
        Hold h;
        float at[2][3] = {};
        if (s)
            Unpack(*s, h), Palms(h, at);
        fits = fits && s && !s->foregrip && Fits(h, r.right, r.left);
        if (r.gun != 13377)  // (its row's right palm is 17 mm from where the game's logs and recording have it)
            worst = std::max({worst, Apart(at[0], r.right), Apart(at[1], r.left)});
    }
    std::printf("     the palms at most %.1f mm from their rows'\n", worst * 1000.0f);
    Check(fits && worst < 0.003f, "f2 their palms where the guns' rows have them, within 3 mm");
}

std::vector<Entry> Full(int count) {
    std::vector<Entry> all;
    for (int i = 0; i < count; ++i) {
        Entry e = Some(1000 + static_cast<uint32_t>(i) / 3, 1 + i % 3, kShipped[i % kShippedCount].from);
        e.seats = 5;
        e.seat[0][0] = e.seat[0][5] = e.seat[0][10] = 1.0f, e.seat[0][3] = 0.01f * static_cast<float>(i);
        e.seat[2][0] = e.seat[2][5] = e.seat[2][10] = 1.0f;
        all.push_back(e);
    }
    return all;
}
bool SameAll(const std::vector<Entry>& a, const std::vector<Entry>& b) {
    bool same = a.size() == b.size();
    for (size_t i = 0; same && i < a.size(); ++i)
        same = Same(a[i], b[i]);
    return same;
}

void TheFile() {
    for (const int count : {0, 1, kMost}) {
        const std::vector<Entry> all = Full(count);
        const std::vector<uint8_t> bytes = Write(all);
        std::vector<Entry> back;
        int bad = 0;
        const char* no = Read(bytes.data(), bytes.size(), back, &bad);
        Check(!no && !bad && SameAll(all, back) && bytes.size() <= kMostBytes, count == kMost ? "f3 a full table written and read back bit for bit" : "f3 written and read back bit for bit");
    }
    Check(Write(Full(kMost + 20)).size() == kMostBytes && kMostBytes < 300 * 1024, "f3 never longer than a full table (under 300 KB)");

    const std::vector<uint8_t> whole = Write(Full(4));
    std::vector<Entry> back;
    bool refused = true;
    for (size_t n = 0; n < whole.size(); n += n < 64 ? 1 : 977)
        refused = refused && Read(whole.data(), n, back) && back.empty();
    std::vector<uint8_t> longer = whole;
    longer.push_back(0);
    refused = refused && Read(longer.data(), longer.size(), back) && back.empty();
    Check(refused, "f4 cut at any length, or longer than it says: not used");
    std::mt19937 any(7);
    refused = true;
    for (int i = 0; i < 400; ++i) {
        std::vector<uint8_t> b = whole;
        const size_t at = i < 256 ? static_cast<size_t>(i) / 8 : any() % b.size();
        if (at >= 20 && at < 24)  // (the header's spare)
            continue;
        b[at] ^= static_cast<uint8_t>(1u << (i % 8));
        refused = refused && Read(b.data(), b.size(), back) && back.empty();
    }
    Check(refused, "f4 one bit turned anywhere: not used");
    std::vector<uint8_t> noise(5000);
    for (uint8_t& b : noise)
        b = static_cast<uint8_t>(any());
    std::vector<uint8_t> nought(whole.size(), 0), next = whole, lies = whole;
    next[8] = 2;  // (version)
    lies[16] = 200;  // (count)
    Check(Read(noise.data(), noise.size(), back) && Read(nought.data(), nought.size(), back) && Read(next.data(), next.size(), back) && Read(lies.data(), lies.size(), back) && back.empty(),
          "f4 another file, noughts, another version, a count that lies: not used");
    std::vector<Entry> bent = Full(5);
    bent[1].hold.rel[3][0] = 7.0f;
    bent[2].hold.rel[9][3] = std::nanf("");
    bent[3].hold.have &= ~uint64_t{16};
    const std::vector<uint8_t> b = Write(bent);
    int bad = 0;
    Check(!Read(b.data(), b.size(), back, &bad) && bad == 3 && back.size() == 2 && Same(back[0], bent[0]) && Same(back[1], bent[4]), "f4 a bent hold, one with no number, one with a finger missing: that one alone left out");
}

constexpr const float *kAsR = asvalrows::kRightPalm, *kAsL = asvalrows::kLeftPalm;
void Forget() {
    std::lock_guard lock(firstrestrun::g_mutex);
    firstrestrun::g_kept.clear();
    firstrestrun::g_file.clear();
}

void WhoseArms() {
    using namespace firstrestrun;
    Forget();
    g_dirty = true;  // (nothing written here)
    Entry out, dima = Some(asvalrows::kBody, kDima, "ASVal_partial");
    Move(dima, 0.004f, 0, 0);
    Check(Keep(dima, kAsR, kAsL, false), "f5 a hold learnt is kept");
    Check(Give(asvalrows::kBody, kDima, -1, kAsR, kAsL, false, true, out) == kLearnt && Same(out, dima), "f5 on the arms it was learnt on it is given, bit for bit");
    const From on = Give(asvalrows::kBody, kMarines, -1, kAsR, kAsL, false, true, out), un = Give(asvalrows::kBody, kUnknown, -1, kAsR, kAsL, false, true, out);
    Check(on == firstrestrun::kShipped && un == firstrestrun::kShipped && Farthest(out.hold, dima.hold) > 0.003f, "f5 on others, or on arms not seen yet, it never is: the mod's own");
    static constexpr float kM98R[3] = {-0.054f, -0.114f, 0.255f}, kM98L[3] = {0.012f, -0.02f, 0.65f};
    Check(Give(17274, kDima, -1, kM98R, kM98L, true, true, out) == kGuess && Give(17274, kDima, -1, kM98R, kM98L, true, false, out) == kNone, "f5 a gun neither has: a guess, or none where none is wanted");

    Entry other = Some(asvalrows::kBody, kDima, "FIM92A_partial");
    Check(!Keep(other, kAsR, kAsL, false), "f6 another gun's hands under the same number aren't kept");
    {
        std::lock_guard lock(g_mutex);
        g_kept.assign(1, other);
    }
    Check(Give(asvalrows::kBody, kDima, -1, kAsR, kAsL, false, true, out) == firstrestrun::kShipped, "f6 ... nor given from a file that has them");
    Entry off = dima;
    Move(off, 0.349f, 0.743f, 1.8f);
    Entry grip = dima;
    Move(grip, 0.0f, -0.02f, 0.06f);
    Check(!Keep(off, kAsR, kAsL, false) && !Keep(grip, kAsR, kAsL, false), "f6 a rest learnt 2 m off the gun, or 6 cm down its grip, isn't kept");
    static constexpr float kNearR[3] = {-0.05f, -0.09f, 0.21f};
    Entry learned = dima;
    learned.gun = 17274;
    Check(Keep(learned, kNearR, kM98L, true) && Give(17274, kDima, -1, kNearR, kM98L, true, true, out) == kLearnt, "f6 a gun whose row's palms are a stand-in: kept and given, from where it was learnt");
}

void Table() {
    std::vector<Entry> all;
    bool newOnes = true;
    for (int i = 0; i < kMost; ++i)
        newOnes = newOnes && Put(all, Some(1 + static_cast<uint32_t>(i), kMarines, "MK11_partial"));
    Check(newOnes && all.size() == static_cast<size_t>(kMost) && all.front().gun == static_cast<uint32_t>(kMost), "f7 a full table, the last held first");
    const bool again = Put(all, Some(1, kMarines, "MK11_partial"));
    Check(!again && all.front().gun == 1, "f7 the oldest held again, the same: first now, nothing to write");
    Check(Put(all, Some(900, kDima, "MK11_partial")) && all.size() == static_cast<size_t>(kMost) && !Find(all, 2, kMarines, -1) && Find(all, 1, kMarines, -1), "f7 one more: the one longest not held goes");
    Entry a = Some(900, kDima, "MK11_partial");
    Move(a, 0.001f, 0, 0);
    const bool little = Put(all, a);
    Move(a, 0.006f, 0, 0);
    const bool breath = Put(all, a);
    Move(a, 0.005f, 0, 0);
    const bool more = Put(all, a);
    Check(!little && !breath && more, "f7 a millimetre off is no news, nor 7 (the game's hands breathe); 12 are");
    a.seats = 1, a.seat[0][3] = 0.1f;
    const bool seat = Put(all, a);
    a.seats = 0;
    Put(all, a);
    Check(seat && all.front().seats == 1 && all.front().seat[0][3] == 0.1f, "f7 a magazine's seat learnt later is news, and isn't lost by a hold without it");

    std::vector<Entry> grips;
    Put(grips, Some(21105, kDima, "G36C_partial"));
    Put(grips, Some(21105, kDima, "G36C_foregrip", 1));
    Check(Find(grips, 21105, kDima, 0)->foregrip == 0 && Find(grips, 21105, kDima, 1)->foregrip == 1 && Find(grips, 21105, kDima, -1)->foregrip == 1 && !Find(grips, 21105, kBare, -1),
          "f8 with a foregrip and without, each its own; not seen yet, the one held last");
    Check(ShippedFor(21105, 1)->foregrip == 1 && ShippedFor(21105, 0)->foregrip == 0 && ShippedFor(15012, 1) && !ShippedFor(15012, 1)->foregrip && !ShippedFor(99, 0), "f8 the mod's own alike");
}

std::vector<uint8_t> Bytes(const std::wstring& file) {
    std::vector<uint8_t> b;
    firstrestrun::Load(file, b);
    return b;
}
void TwoStarts() {
    using namespace firstrestrun;
    wchar_t temp[MAX_PATH] = {};
    GetTempPathW(MAX_PATH, temp);
    const std::wstring folder = std::wstring(temp) + L"firstresttest" + std::to_wstring(GetCurrentProcessId()), sub = folder + L"\\new", file = sub + L"\\firstrest.bin";
    g_testPlaces = {file};
    auto start = [] {
        Forget();
        g_dirty = false;
        ReadWork(nullptr);
    };
    auto written = [] {
        g_dirty = true;
        WriteWork(nullptr);
    };
    start();
    Entry out, own = Some(asvalrows::kBody, kDima, "ASVal_partial");
    Move(own, 0.0f, 0.006f, 0.0f);
    own.seats = 1, own.seat[0][0] = own.seat[0][5] = own.seat[0][10] = 1.0f, own.seat[0][11] = 0.31f;
    const From first = Give(asvalrows::kBody, kDima, -1, kAsR, kAsL, false, true, out);
    g_dirty = true;  // (written below, not by its thread)
    Keep(own, kAsR, kAsL, false);
    written();
    Check(first == firstrestrun::kShipped && !Bytes(file).empty(), "f9 the first start of all: the mod's own, then what's learnt written whole (its folder made)");
    start();
    Check(Give(asvalrows::kBody, kDima, -1, kAsR, kAsL, false, true, out) == kLearnt && Same(out, own), "f9 the second start: its hands and its magazine's seat known from picture 1, bit for bit");
    const std::vector<uint8_t> whole = Bytes(file);
    soundsdir::WriteWhole(file, whole.data(), whole.size() / 2);
    start();
    const From cut = Give(asvalrows::kBody, kDima, -1, kAsR, kAsL, false, true, out);
    g_dirty = true;
    Keep(own, kAsR, kAsL, false);
    written();
    start();
    Check(cut == firstrestrun::kShipped && Bytes(file) == whole && Give(asvalrows::kBody, kDima, -1, kAsR, kAsL, false, true, out) == kLearnt, "f9 a file cut in half: not used, written anew, right again the start after");
    // One learnt before the file was read goes over the file's.
    Forget();
    Entry newer = own;
    Move(newer, 0.0f, -0.012f, 0.0f);
    g_dirty = true;
    Keep(newer, kAsR, kAsL, false);
    ReadWork(nullptr);
    Check(Give(asvalrows::kBody, kDima, -1, kAsR, kAsL, false, true, out) == kLearnt && Same(out, newer), "f9 one learnt before the file was read stays");
    for (int i = 0; i < 100 && (g_dirty || Bytes(file) == whole); ++i)
        Sleep(50);
    Check(!g_dirty && Bytes(file) != whole, "f9 ... and is written once it's read");
    // There, but another program has it (f18).
    const std::vector<uint8_t> held = Bytes(file);
    const HANDLE busy = CreateFileW(file.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    g_tryMs = 5;
    start();
    CloseHandle(busy);
    Entry another = Some(12456, kDima, "MK11_partial");
    static constexpr float kMkR[3] = {-0.054f, -0.114f, 0.254f}, kMkL[3] = {0.012f, -0.041f, 0.612f};
    g_dirty = true;
    const bool learnt = Keep(another, kMkR, kMkL, false) == kNew;
    written();
    Check(busy != INVALID_HANDLE_VALUE && learnt && Bytes(file) == held && Give(12456, kDima, -1, kMkR, kMkL, false, true, out) == kLearnt, "f18 a file there that can't be opened is never written over; what's learnt is kept for this start");
    const HANDLE again = CreateFileW(file.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    g_tryMs = 50;
    std::thread letGo([again] {
        Sleep(120);
        CloseHandle(again);
    });
    start();
    letGo.join();
    Check(Give(asvalrows::kBody, kDima, -1, kAsR, kAsL, false, true, out) == kLearnt, "f18 one only busy for a moment is read all the same");
    Forget();
    g_read = false;
    g_dirty = true;
    Keep(another, kMkR, kMkL, false);
    written();
    Check(g_dirty && Bytes(file) == held, "f18 nothing is written before the file has been read");
    g_dirty = false, g_read = true;
    // Nowhere to write: a file where the folder should be.
    const std::wstring blocked = folder + L"\\blocked";
    const uint8_t one = 1;
    soundsdir::WriteWhole(blocked, &one, 1);
    g_testPlaces = {blocked + L"\\firstrest.bin"};
    start();
    g_dirty = true;
    Keep(own, kAsR, kAsL, false);
    written();
    Check(Give(asvalrows::kBody, kDima, -1, kAsR, kAsL, false, true, out) == kLearnt, "f9 nowhere to write: kept for this start all the same");
    g_testPlaces = {blocked + L"\\firstrest.bin", file};
    Forget();
    g_dirty = true;
    Keep(newer, kAsR, kAsL, false);
    written();
    start();
    Check(Give(asvalrows::kBody, kDima, -1, kAsR, kAsL, false, true, out) == kLearnt && Same(out, newer), "f9 the first place can't be written: the second, and read from there");
    Check(GetFileAttributesW((file + L".part").c_str()) == INVALID_FILE_ATTRIBUTES, "f9 no part file left");
    DeleteFileW(file.c_str()), DeleteFileW(blocked.c_str()), RemoveDirectoryW(sub.c_str()), RemoveDirectoryW(folder.c_str());
}

void TheWord() {
    struct {
        const char* text;
        bool on;
    } const kTexts[] = {{"", true}, {"gun 1\r\nfirstrest 0\r\nx 2", false}, {"firstrest 1", true}, {"firstrest", true}, {"myfirstrest 0", true}, {"firstrests 0", true}, {"firstrest 0\nfirstrest 1\n", true},
                        {"  firstrest\t0  ", false}, {"firstrest 00", true}};
    bool ok = ReadWord(nullptr) == kOnByDefault;
    for (const auto& t : kTexts) {
        char text[64];
        strcpy_s(text, t.text);
        ok = ok && ReadWord(text) == t.on;
    }
    char text[64] = "a 1\r\nfirstrest 0\r\nb 2";
    ReadWord(text);
    Check(ok && std::strlen(text) == std::strlen("a 1\r\nfirstrest 0\r\nb 2") && !std::strstr(text, "rest") && std::strstr(text, "a 1\r\n") && std::strstr(text, "\nb 2"),
          "f10 the word: 0, 1, none, the last of two, never inside another; its line blanked, the others as they were");
    using namespace firstrestrun;
    Forget();
    g_on = false;
    Entry out;
    const Entry own = Some(asvalrows::kBody, kDima, "ASVal_partial");
    Check(Give(asvalrows::kBody, kDima, -1, kAsR, kAsL, false, true, out) == kNone && !Keep(own, kAsR, kAsL, false) && g_kept.empty(), "f10 off: nothing given, nothing kept");
    g_on = true;
}

void TheGuess() {
    bool ok = true;
    for (const Shipped& s : kShipped) {  // (each gun as if it weren't known: only where its palms are)
        Hold own, guess;
        float at[2][3], is[2][3];
        Unpack(s, own), Palms(own, at);
        ok = ok && Guess(at[0], at[1], guess) && Good(guess);
        Palms(guess, is);
        ok = ok && Apart(is[0], at[0]) < 1e-4f && Apart(is[1], at[1]) < 1e-4f;
    }
    Check(ok, "f11 a guess has both palms where the row does, both hands whole");
}

void TheWay() {
    const Hold from = Some(1, 1, "MK11_partial").hold, to = Some(1, 1, "SCARH_partial").hold;
    Hold on, last = from;
    float step = 0.0f, off = 0.0f;
    bool good = true;
    for (uint64_t t = 0; t <= kEaseMs + 22; t += 11) {
        Blend(from, to, EasePart(1000, 1000 + t), on);
        step = std::max(step, Farthest(on, last));
        off = std::max(off, Farthest(on, to));
        good = good && Good(on);
        last = on;
    }
    const float whole = Farthest(from, to);
    std::printf("     %.1f mm in %llu ms, at most %.1f mm a picture\n", whole * 1000.0f, static_cast<unsigned long long>(kEaseMs), step * 1000.0f);
    Check(good && std::memcmp(&last, &to, sizeof(last)) == 0 && step < whole * 0.1f && off <= whole * 1.02f, "f12 onto the learnt hold in 0.2 s: no step over a tenth of the way, there bit for bit at the end");
}

void HowLong() {
    using namespace firstrestrun;
    Forget();
    {
        std::lock_guard lock(g_mutex);
        g_kept = Full(kMost - 1);
        g_kept.push_back(Some(asvalrows::kBody, kDima, "ASVal_partial"));
    }
    g_dirty = true;
    Entry out;
    const Entry own = Some(asvalrows::kBody, kDima, "ASVal_partial");
    auto each = [](auto&& f) {
        const auto t = std::chrono::steady_clock::now();
        for (int i = 0; i < 300; ++i)
            f();
        return std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t).count() / 300.0;
    };
    const double give = each([&] { Give(asvalrows::kBody, kDima, -1, kAsR, kAsL, false, true, out); }), keep = each([&] { Keep(own, kAsR, kAsL, false); });
    static constexpr float kR[3] = {-0.054f, -0.114f, 0.255f}, kL[3] = {0.012f, -0.02f, 0.65f};
    const double guess = each([&] { Give(17274, kDima, -1, kR, kL, true, true, out); });
    std::printf("     a full table: %.1f us to give, %.1f to keep (once 1.5 s at rest), %.1f to guess\n", give, keep, guess);
    Check(give < 200.0 && keep < 1000.0 && guess < 1000.0, "f13 the game's thread: under 0.2 ms at a gun's first draw, under 1 ms at a rest kept or a guess");
}

// The two guns' first draw in a start: the recording's own hands at rest, brought up from 40 cm below in 0.35 s with 4 mm of sway after, as the logs have it (the
// Mk11 of 2026-12-03: at its grips 0.57 s after the draw; the AS Val of 2026-12-22: 0.45 s). Without: the glove the player's own (no rest known, rigsettle.h's
// rule as skin.cpp runs it) till settled. With: on the hold given.
void FirstDraw(const char* name, uint32_t gun, const float* right, const float* left, float raise) {
    using namespace firstrestrun;
    Forget();
    g_on = true;
    const Hold game = Some(gun, kDima, gun == asvalrows::kBody ? "ASVal_partial" : "MK11_partial").hold;
    for (const bool with : {false, true}) {
        g_on = with;
        Entry given;
        const bool known = Give(gun, kUnknown, -1, right, left, false, true, given) != kNone;
        rigsettle::State s;
        int away = 0;
        for (int i = 0; i < 216; ++i) {  // 3 s at 72 Hz
            const float t = static_cast<float>(i) / 72.0f, up = t < raise ? 1.0f - t / raise : 0.0f;
            float at[2][3], palm[2][3];
            Palms(game, at);
            for (auto& p : at)
                p[1] -= 0.4f * up * up, p[0] += 0.004f * std::sin(t * 6.0f);
            const bool settled = rigsettle::Note(s, at[0], at[1], 1000 + static_cast<uint64_t>(t * 1000.0f), false, right, left);
            if (known) {
                Palms(given.hold, palm);
                away += Apart(palm[0], right) > 0.015f || Apart(palm[1], left) > 0.015f;
            } else {
                away += !settled;  // (the player's own hand: under the grip, off it)
            }
        }
        std::printf("     %s, %s: the palms further than 1.5 cm from its grips in %d pictures of 216 (%.2f s)\n", name, with ? "with" : "without", away, static_cast<float>(away) / 72.0f);
        if (with)
            Check(away == 0, "f14 with: on its grips from the first picture");
        else
            Check(away > 15, "f14 without: late, as seen");
    }
    g_on = true;
}

// ---- skin.cpp's own part, src/firstrestrig.inl, as it is: what it uses of skin.cpp in small ----
#pragma push_macro("Log")
#undef Log
namespace rig {

using UINT = unsigned;
constexpr size_t kPaletteBones = 60;
struct DrawKey {
    UINT count, start;
    int base;
    bool operator==(const DrawKey& o) const { return count == o.count && start == o.start && base == o.base; }
};
struct DrawKeyHash {
    size_t operator()(const DrawKey& k) const { return k.count * 73856093u ^ k.start * 19349663u; }
};
struct ArmDraw {
    DrawKey key;
    const char* roles;
};
constexpr ArmDraw kArmDraws[] = {{{13755, 15051, 0}, kRoles[0]}, {{7617, 49995, 0}, kRoles[1]}, {{2016, 13035, 0}, kRoles[2]},
                                 {{8529, 0, 0}, kRoles[3]},      {{21189, 28806, 0}, kRoles[4]}, {{4506, 8529, 0}, kRoles[5]}};
struct Learned {
    float rel[kPaletteBones][12] = {};
    bool have[kPaletteBones] = {};
};
struct RigSet {
    std::unordered_map<DrawKey, Learned, DrawKeyHash> bones;
    float fold[2][3] = {};
    bool haveFold = false;
    float left[handpose::kBones][12] = {};
    bool haveLeft = false;
};
struct HeldKind {
    UINT bodyIndices;
    float rightPalm[3], leftPalm[3];
    bool palmsLearned;
};
constexpr HeldKind kHeldKinds[] = {{15012, {-0.0316f, -0.0795f, 0.1909f}, {0.0027f, -0.0349f, 0.5175f}, false}, {12456, {-0.054f, -0.114f, 0.254f}, {0.012f, -0.041f, 0.612f}, false},
                                   {21105, {-0.0331f, -0.0791f, 0.2139f}, {0.0054f, -0.0299f, 0.5380f}, false}, {17274, {-0.054f, -0.114f, 0.255f}, {0.012f, -0.041f, 0.612f}, true},
                                   {11970, {0.0f, -0.05f, 0.0f}, {0.02f, -0.06f, 0.02f}, false}};
constexpr float kForearmMiddle[2][3] = {{0.440f, 1.215f, 0.061f}, {-0.440f, 1.215f, 0.061f}}, kRigRightPalm[3] = {-0.026f, -0.141f, 0.061f}, kRigLeftPalm[3] = {0.039f, -0.073f, 0.315f};
RigSet g_rigNow, g_rigRest;
bool g_rigFrozen = false, g_haveLauncherRear = false;
int g_rigGiven = 0;
uint32_t g_rigKind = 0;
std::atomic<uint32_t> g_frameSerial{100};
float g_launcherRear[12] = {}, g_launcherCaseRest[12] = {};
seatrest::Seats g_heldSeats;
heldpalms::State g_heldPalms;
std::atomic<bool> g_heldPalmsKnown{false};
bool g_foregripOn = false;
float g_fov = 0.9599f;
struct Said {
    std::string all;
    int Count(const char* what) const {
        int n = 0;
        for (size_t at = 0; (at = all.find(what, at)) != std::string::npos; ++at)
            ++n;
        return n;
    }
} g_said;
void Log(const char* format, ...) {
    char line[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    g_said.all += line, g_said.all += "\n";
}
namespace trainpistol {
constexpr UINT kBody = 11970;  // (trainpistol.h's)
}
namespace camera {
float SourceFovRaw() { return g_fov; }
}
void TransformPoint(const float* m, const float* p, float* out) { firstrest::Point(m, p, out); }
float Length3(float x, float y, float z) { return std::sqrt(x * x + y * y + z * z); }
const HeldKind& HeldKindNow() {
    static constexpr HeldKind kNone{};
    for (const HeldKind& k : kHeldKinds)
        if (k.bodyIndices == g_rigKind)
            return k;
    return kNone;
}
const foregrips::Fitted* HeldForegrip(UINT gun) { return g_foregripOn ? foregrips::On(gun) : nullptr; }
const float* HeldLeftPalm(const HeldKind& kind) {
    const foregrips::Fitted* f = HeldForegrip(kind.bodyIndices);
    return f ? f->leftPalm : kind.leftPalm;
}
bool HeldDrawnLast() { return true; }

#include "../src/firstrestrig.inl"

// RigFor's part of it (skin.cpp), and a new start of the game.
struct RigSaved {
    RigSet rest;
    bool frozen = false;
    int arms = 0;
};
std::unordered_map<uint32_t, RigSaved> g_rigSaved;
void RigFor(uint32_t kind) {
    if (kind == g_rigKind)
        return;
    EndFirstHold();
    g_rigSaved[g_rigKind] = {g_rigRest, g_rigFrozen, g_rigRestArms};
    const auto saved = g_rigSaved.find(kind);
    g_rigRest = saved != g_rigSaved.end() ? saved->second.rest : RigSet{};
    g_rigFrozen = saved != g_rigSaved.end() && saved->second.frozen;
    g_rigRestArms = saved != g_rigSaved.end() ? saved->second.arms : 0;
    g_rigNow = RigSet{};
    g_rigKind = kind;
    g_heldPalms = heldpalms::State{};
    g_heldSeats = seatrest::Seats{};
    g_foregripOn = false;
    GiveFirstHold();
}
void NewStart() {
    g_rigSaved.clear();
    g_rigNow = g_rigRest = RigSet{};
    g_rigFrozen = false, g_rigGiven = 0, g_rigKind = 0, g_rigArms = 0, g_rigRestArms = 0, g_rigEaseAt = 0, g_foregripOn = false;
    g_rigGivenDrawn = 0, g_rigForegripAsked = false, g_rigWidestFov = 0.0f, g_fov = 0.9599f;
    g_said.all.clear();
}
// The game's arms seen on the gun: the rows those arms draw.
void Seen(const Hold& hold, int arms) {
    RigSet all;
    RigOfHold(hold, all, kEveryBone);
    for (int row = 0; row < dimaarms::kRowCount; ++row)
        if (arms == kMarines || row == 0 || row == dimaarms::kForearmsRow || (arms == kDima && row == dimaarms::kSleevesRow))
            g_rigNow.bones[kArmDraws[row].key] = all.bones[kArmDraws[row].key];
    std::memcpy(g_rigNow.fold, all.fold, sizeof(all.fold));
    std::memcpy(g_rigNow.left, all.left, sizeof(all.left));
    g_rigNow.haveFold = g_rigNow.haveLeft = true;
}
// The rest kept, as TakeFrameOfRig does it.
void Rest(ULONGLONG now) { TakeRigRest(now), g_rigFrozen = true; }
Hold Drawn() {
    Hold h;
    HoldOfRig(g_rigRest, h);
    return h;
}
bool EveryRow() {
    for (int row = 0; row < dimaarms::kRowCount; ++row)
        for (int k = 0; kRoles[row][k]; ++k)
            if ((kRoles[row][k] == 'L' || kRoles[row][k] == 'R') && !g_rigRest.bones[kArmDraws[row].key].have[k])
                return false;
    return true;
}
bool Near(const Hold& a, const Hold& b, float m = 0.0005f) { return Farthest(a, b) <= m; }

}  // namespace rig
#pragma pop_macro("Log")

// The rig's steps through a start, a level's change, a foregrip, the word, the sights up: skin.cpp's functions themselves.
void TheRig() {
    using namespace rig;
    firstrestrun::g_on = true;
    firstrestrun::g_dirty = true;  // (nothing written here)
    const Hold asVal = Some(15012, kDima, "ASVal_partial").hold, bare = Some(21105, kDima, "G36C_partial").hold, grip = Some(21105, kDima, "G36C_foregrip", 1).hold;
    const auto moved = [](Entry e, float by) {
        Move(e, by, 0, 0);
        return e;
    };
    // A start on Dima's arms, the next level on the Marines'.
    Forget(), NewStart();
    RigFor(15012);
    Check(g_rigFrozen && g_rigGiven == firstrestrun::kShipped && Near(Drawn(), asVal) && EveryRow() && g_said.Count("known from its first picture") == 1, "f16 a gun's first draw: the mod's own hold at once, every arms' draw's bones of it");
    NoteRigArms(kDima, true);
    Entry own = moved(Some(15012, kDima, "ASVal_partial"), 0.006f);
    Seen(own.hold, kDima);
    Rest(1000);
    StepFirstHold(1000 + kEaseMs);
    Check(!g_rigGiven && g_rigRestArms == kDima && Near(Drawn(), own.hold, 1e-5f) && EveryRow(), "f16 the game's own rest taken on Dima's arms: the draws only the Marines' have get its bones too");
    ++g_frameSerial;
    NoteRigArms(kMarines, false);
    const bool stays = g_rigArms == kDima;  // (a draw that isn't the gloves' says nothing against them)
    NoteRigArms(kMarines, true);
    Check(stays && g_rigGiven == firstrestrun::kShipped && Near(Drawn(), asVal), "f16 a level's change, the same gun in hand, the Marines' arms: never Dima's rest, the mod's own");
    Entry theirs = moved(Some(15012, kMarines, "ASVal_partial"), -0.006f);
    Seen(theirs.hold, kMarines);
    Rest(3000);
    StepFirstHold(3000 + kEaseMs);
    RigFor(12456), RigFor(15012);
    const bool kept = !g_rigGiven && Near(Drawn(), theirs.hold, 1e-5f);
    RigFor(12456), NoteRigArms(kDima, true), RigFor(15012);
    Check(kept && g_rigGiven == firstrestrun::kLearnt && Near(Drawn(), own.hold, 1e-5f), "f16 each arms' own again after another gun: the Marines' as kept, then Dima's as learnt on his");
    // A gun with no hold of the mod's own: what was seen in this start stays.
    Forget(), NewStart();
    NoteRigArms(kDima, true);
    RigFor(17274);
    const bool guessed = g_rigGiven == firstrestrun::kGuess;
    const Hold seen = moved(Some(17274, kDima, "M4A1_partial"), 0.004f).hold;
    Seen(seen, kDima);
    Rest(1000);
    StepFirstHold(1000 + kEaseMs);
    NoteRigArms(kBare, true);
    Check(guessed && !g_rigGiven && g_rigFrozen && Near(Drawn(), seen, 1e-5f) && EveryRow(), "f16 a gun the mod has no hold of, on other arms: the game's own seen in this start, no guess over it");
    // A start's first gun known only from the file, its arms told by their first draw (the train's pistol).
    Forget(), NewStart();
    Entry pistol = Some(11970, kBare, "MK11_partial");
    for (int k = 0; k < kBones; ++k)
        for (int i = 0; i < 3; ++i)
            pistol.hold.rel[k][i * 4 + 3] += kBone[k] < 100 ? kHeldKinds[4].leftPalm[i] - kHeldKinds[1].leftPalm[i] : kHeldKinds[4].rightPalm[i] - kHeldKinds[1].rightPalm[i];
    firstrestrun::g_kept.assign(1, pistol);
    RigFor(11970);
    const bool none = !g_rigGiven && !g_rigFrozen;
    NoteRigArms(kBare, false);
    Check(none && g_rigGiven == firstrestrun::kLearnt && Near(Drawn(), pistol.hold, 1e-5f), "f16 a start's first gun only the file knows: given as its arms are first drawn");
    // Foregrips: learnt with one, now without; and the other way about.
    Forget(), NewStart();
    firstrestrun::g_kept.assign(1, Some(21105, kDima, "G36C_foregrip", 1));
    NoteRigArms(kDima, true);
    RigFor(21105);
    const bool last = g_rigGiven == firstrestrun::kLearnt && g_rigGivenHold.foregrip;
    float step = 0.0f;
    Hold was = Drawn();
    for (int i = 0; i < 40; ++i) {
        ++g_frameSerial;
        NoteRigArms(kDima, true);
        StepFirstHold(GetTickCount64() + static_cast<ULONGLONG>(i) * 11);
        const Hold is = Drawn();
        step = std::max(step, Farthest(is, was)), was = is;
    }
    std::printf("     from the foregrip's hold to the bare one: at most %.1f mm a picture of %.1f\n", step * 1000.0f, Farthest(grip, bare) * 1000.0f);
    Check(last && g_rigGiven == firstrestrun::kShipped && !g_rigGivenHold.foregrip && Near(was, bare) && step < 0.2f * Farthest(grip, bare), "f16 learnt with a foregrip, held without: the mod's own without one, after two pictures and with no step");
    Forget(), NewStart();
    firstrestrun::g_kept.assign(1, Some(21105, kDima, "G36C_partial"));
    NoteRigArms(kDima, true);
    RigFor(21105);
    NoteRigArms(kDima, false);
    g_foregripOn = true;
    NoteFirstForegrip();
    Check(g_rigGiven == firstrestrun::kShipped && g_rigGivenHold.foregrip && !g_rigEaseAt && Near(Drawn(), grip), "f16 learnt without one, its foregrip drawn: the mod's own with it, in the same picture");
    // The word off with a hold in hand the game's isn't near: the game's own is taken, as before.
    const auto away = [&](bool word) {
        Forget(), NewStart();
        RigFor(15012);
        NoteRigArms(kDima, true);
        firstrestrun::g_on = word;
        Seen(moved(Some(15012, kDima, "ASVal_partial"), 0.05f).hold, kDima);
        Rest(1000);
        firstrestrun::g_on = true;
        return Farthest(Drawn(), asVal);
    };
    const float on = away(true), off = away(false);
    Check(on < 0.0005f && off > 0.04f && !g_rigGiven && firstrestrun::g_kept.empty(), "f16 the game's hands still 5 cm off the grip: the hold given stays; with firstrest 0 theirs is taken, as before");
    firstrestrun::g_on = false;
    NewStart();
    RigFor(15012), NoteRigArms(kDima, true);
    Check(!g_rigFrozen && !g_rigGiven && g_rigRest.bones.empty(), "f16 firstrest 0 from the start: nothing given");
    firstrestrun::g_on = true;
    // The sights up.
    Forget(), NewStart();
    RigFor(15012), NoteRigArms(kDima, true);
    StepFirstHold(500);
    g_fov = 40.0f * 0.0174533f;
    Seen(moved(Some(15012, kDima, "ASVal_partial"), 0.02f).hold, kDima);
    Rest(1000);
    const bool notKept = !g_rigGiven && firstrestrun::g_kept.empty();
    g_fov = 0.9599f;
    Seen(own.hold, kDima);
    Rest(3000);
    Check(notKept && firstrestrun::g_kept.size() == 1 && Near(firstrestrun::g_kept[0].hold, own.hold, 1e-5f), "f16 its rest with the sights up isn't kept for the next start; the next without them is");
    NewStart();
}

// The game's own hands on a gun, each picture (one eye's) of an allrec recording (tools/firstholds.py pictures).
bool Turned(const float* m) {  // (its place in the world aside)
    float at[12];
    std::memcpy(at, m, sizeof(at));
    at[3] = at[7] = at[11] = 0.0f;
    return Rigid(at);
}
std::vector<Hold> Recorded(const std::string& file, uint32_t body, uint32_t start, int frameBone) {
    std::vector<Hold> all;
    std::ifstream in(file, std::ios::binary);
    if (!in)
        return all;
    const std::vector<char> data((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    const auto invert = [](const float* m, float* o) {  // (rigid)
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c)
                o[r * 4 + c] = m[c * 4 + r];
            o[r * 4 + 3] = -(m[r] * m[3] + m[4 + r] * m[7] + m[8 + r] * m[11]);
        }
    };
    float bones[kBones][12], gun[12];
    uint64_t have = 0;
    bool haveGun = false;
    int32_t frame = 0, eye = 0;
    const auto close = [&] {
        if (!haveGun || (have & kGlovesHave) != kGlovesHave)
            return;
        Hold h;
        float inverse[12];
        invert(gun, inverse);
        h.have = have;
        for (int k = 0; k < kBones; ++k)
            for (int r = 0; r < 3; ++r)
                for (int c = 0; c < 4; ++c)
                    h.rel[k][r * 4 + c] = inverse[r * 4] * bones[k][c] + inverse[r * 4 + 1] * bones[k][4 + c] + inverse[r * 4 + 2] * bones[k][8 + c] + (c == 3 ? inverse[r * 4 + 3] : 0.0f);
        all.push_back(h);
    };
    for (size_t at = 0; at + 32 <= data.size();) {
        int32_t h[8];
        std::memcpy(h, data.data() + at, sizeof(h));
        at += sizeof(h);
        if (h[7] < 0 || h[7] > 400 || at + static_cast<size_t>(h[7]) * 48 > data.size())
            break;
        const char* m = data.data() + at;
        at += static_cast<size_t>(h[7]) * 48;
        if (h[0] == 1)
            continue;
        if (h[1] != frame || h[2] != eye)
            close(), frame = h[1], eye = h[2], have = 0, haveGun = false;
        if (h[0] == static_cast<int32_t>(body) && h[3] == static_cast<int32_t>(start) && frameBone < h[7])
            std::memcpy(gun, m + frameBone * 48, sizeof(gun)), haveGun = true;
        const auto take = [&](const uint8_t* list, int count, const dimaarms::Draw* dima) {
            for (int i = 0; i < count && i < h[7]; ++i)
                for (int k = 0; k < kBones; ++k)
                    if (kBone[k] == list[i] && !((have >> k) & 1u) && !(dima && dimaarms::Empty(*dima, i))) {
                        std::memcpy(bones[k], m + i * 48, sizeof(bones[k]));
                        have |= uint64_t{Turned(bones[k])} << k;
                    }
        };
        if (h[0] == 13755 && h[3] == 15051)
            take(dimaarms::kMarineRows[0].bones, dimaarms::kMarineRows[0].count, nullptr);
        else if (h[0] == 2016 && h[3] == 13035)
            take(dimaarms::kMarineRows[2].bones, dimaarms::kMarineRows[2].count, nullptr);
        else if (const int d = dimaarms::DrawOf(static_cast<uint32_t>(h[0]), static_cast<uint32_t>(h[3]), 0); d == dimaarms::kGloves || d == 2 || d == 4 || d == 6)
            take(dimaarms::kDraws[d].bones, dimaarms::kDraws[d].boneCount, &dimaarms::kDraws[d]);
    }
    close();
    return all;
}

// The game's own hands through a whole recording of a gun (its rest, its reload, its rest), the gun held the first time in a start, through skin.cpp's own steps
// with TakeFrameOfRig's rule of a rest (palms at home, the forearms within 5 mm, 0.7 s, then each 1.5 s): where the hands are drawn, how often the file is asked for.
void FromTheRecording(const std::string& folder, const char* name, const char* file, uint32_t gun, uint32_t start, int frameBone) {
    using namespace rig;
    const std::vector<Hold> all = Recorded(folder + "\\" + file + ".bin", gun, start, frameBone);
    if (all.size() < 200) {
        std::printf("SKIP f17 %s: no recording %s.bin in %s\n", name, file, folder.c_str());
        return;
    }
    for (const bool with : {false, true}) {
        firstrestrun::g_on = with;
        Forget(), NewStart();
        firstrestrun::g_dirty = false;
        int off = 0, writes = 0, rests = 0;
        float gameOff = 0.0f;
        RigFor(gun);
        const HeldKind& kind = HeldKindNow();
        float steady[2][3] = {};
        ULONGLONG since = 0;
        bool have = false;
        rigsettle::State settle;
        for (size_t i = 0; i < all.size(); ++i) {
            const ULONGLONG now = 1000 + i * 1000 / 72;
            ++g_frameSerial;
            NoteRigArms(kDima, true);
            Seen(all[i], kDima);
            float game[2][3], drawn[2][3];
            Palms(all[i], game);
            const bool settled = rigsettle::Note(settle, game[0], game[1], now, false, kind.rightPalm, kind.leftPalm);
            const float right = Apart(game[0], kind.rightPalm), left = Apart(game[1], kind.leftPalm);
            gameOff = std::max(gameOff, std::max(right, left));
            Palms(g_rigFrozen ? Drawn() : all[i], drawn);  // (RigInUse)
            off += (!g_rigFrozen && !settled) || Apart(drawn[0], kind.rightPalm) > 0.015f || Apart(drawn[1], kind.leftPalm) > 0.015f;
            StepFirstHold(now);
            bool same = have && right < 0.02f && left < 0.02f;
            for (int s = 0; s < 2; ++s)
                same = same && Apart(steady[s], g_rigNow.fold[s]) < 0.005f;
            if (!same)
                std::memcpy(steady, g_rigNow.fold, sizeof(steady)), since = now, have = true;
            if (same && now - since > (g_rigFrozen && !g_rigGiven ? 1500u : 700u)) {
                ++rests;
                firstrestrun::g_dirty = true;  // (counted here, not written)
                const std::vector<Entry> before = firstrestrun::g_kept;
                Rest(now), since = now;
                writes += before.size() != firstrestrun::g_kept.size() || (!before.empty() && !Same(before[0], firstrestrun::g_kept[0]));
            }
        }
        std::printf("     %s, %s, %zu pictures of the game's own (its hands up to %.0f cm off): drawn over 1.5 cm off its grips in %d; its rest taken %d times, the file written %d, said %d\n", name,
                    with ? "with" : "without", all.size(), gameOff * 100.0f, off, rests, writes, g_said.Count("kept for the next start"));
        if (with)
            Check(off == 0 && rests > 2 && writes == 1, "f17 with: on its grips in every picture; the file written once, however long it's held");
        else
            Check(off > 5 && writes == 0, "f17 without: late, nothing kept");
    }
    firstrestrun::g_on = true;
    NewStart();
}

void Wiring() {
    std::ifstream in("src/skin.cpp", std::ios::binary);
    if (!in) {
        std::printf("SKIP f15 no src\\skin.cpp here\n");
        return;
    }
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    const auto has = [&](const char* what) { return text.find(what) != std::string::npos; };
    Check(has("firstrestrun::ReadWords(text);") && has("firstrestrun::ReadWords(nullptr);"), "f15 the word read, with a file and without");
    Check(has("StepFirstHold(GetTickCount64());") && has("TakeRigRest(now);") && has("EndFirstHold();") && has("NoteRigArms(forearmsDraw ?") && has("NoteFirstForegrip();") && has("#include \"firstrestrig.inl\"") && has("g_rigFrozen, g_rigRestArms};") &&
              has("g_rigRestArms = saved"), "f15 the rest given at a gun's first draw, taken and eased at the frame's end, the arms told");
    bool roles = true;
    for (const char* r : kRoles)
        roles = roles && has(r);
    Check(roles, "f15 kArmDraws' roles are the ones tried here");
}

}  // namespace

int main(int argc, char** argv) {
    // (The recordings' folder: build\survey, a worktree's main checkout's else.)
    const std::string folder = argc > 1 ? argv[1] : std::ifstream("build\\survey\\ASVal_partial.bin") ? "build\\survey" : "..\\..\\..\\build\\survey";
    Bones();
    TheSet();
    TheFile();
    WhoseArms();
    Table();
    TwoStarts();
    TheWord();
    TheGuess();
    TheWay();
    HowLong();
    FirstDraw("the AS Val", asvalrows::kBody, kAsR, kAsL, 0.45f);
    static constexpr float kMk11R[3] = {-0.054f, -0.114f, 0.254f}, kMk11L[3] = {0.012f, -0.041f, 0.612f};
    FirstDraw("the Mk11", 12456, kMk11R, kMk11L, 0.57f);
    TheRig();
    FromTheRecording(folder, "the AS Val", "ASVal_partial", 15012, 0, 1);
    FromTheRecording(folder, "the Mk11", "MK11_partial", 12456, 2214, 0);
    if (argc > 2)
        if (std::ofstream file(argv[2], std::ios::binary); file) {
            const std::vector<uint8_t> bytes = Write({Some(15012, kDima, "ASVal_partial"), Some(17274, kBare, "M4A1_partial"), Some(21105, kMarines, "G36C_foregrip", 1)});
            file.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        }
    Wiring();
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed;
}
