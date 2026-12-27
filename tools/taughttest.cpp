// What the player has been taught, for good (src/taught.h, src/taught.cpp as the mod runs it, its file in a folder of the test's own): once done never again,
// over two starts, over an update into a new folder; missed twice taught as well; "tips 0", "tips 2", "tips again" once a line; a folder that can't be written;
// lines of a later version kept; many threads asking at once; what an answer costs.
#include <windows.h>

#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

#include "../src/soundsdir.h"
#include "../src/taught.h"

static std::string g_said;
namespace logx {
void Open(HMODULE) {}
void Write(const char* fmt, ...) {
    char line[1024];
    va_list a;
    va_start(a, fmt);
    vsnprintf(line, sizeof(line), fmt, a);
    va_end(a);
    g_said += line;
    g_said += '\n';
}
}  // namespace logx

static int g_checks = 0, g_failed = 0;
#define CHECK(x) (++g_checks, (x) ? 0 : (++g_failed, std::printf("FAILED %s line %d: %s\n", __func__, __LINE__, #x)))

static void Words(const char* text) {
    std::string s = text;
    s.push_back(0);
    taught::ReadWords(s.data());
}
static std::string Text(const std::wstring& file) {
    std::string s;
    if (FILE* f = _wfopen(file.c_str(), L"rb")) {
        char b[4096];
        for (size_t n; (n = std::fread(b, 1, sizeof(b), f)) != 0;)
            s.append(b, n);
        std::fclose(f);
    }
    return s;
}

int main() {
    using taught::Sign;
    wchar_t temp[MAX_PATH];
    GetTempPathW(MAX_PATH, temp);
    const std::wstring base = std::wstring(temp) + L"bf3vr_taughttest_" + std::to_wstring(GetCurrentProcessId()), folder = base + L"\\BF3 VR", file = folder + L"\\taught.txt";
    // t1: all new; done: never again; over the next start; the others still new.
    taught::Open(folder.c_str());
    for (int i = 0; i < taught::kSigns; ++i)
        CHECK(taught::Show(static_cast<Sign>(i)));
    CHECK(!taught::Show(Sign::kCount));
    taught::Done(Sign::kWalk);
    CHECK(!taught::Show(Sign::kWalk) && taught::Show(Sign::kTurn));
    taught::Open(folder.c_str());  // (the next start)
    CHECK(!taught::Show(Sign::kWalk) && taught::Show(Sign::kTurn));
    CHECK(Text(file).find("taught walk\r\n") != std::string::npos);
    // t2: missed once: once more, over a start too; twice: taught.
    taught::Missed(Sign::kCrouch);
    CHECK(taught::Show(Sign::kCrouch));
    taught::Open(folder.c_str());
    CHECK(taught::Show(Sign::kCrouch));
    taught::Missed(Sign::kCrouch);
    CHECK(!taught::Show(Sign::kCrouch));
    taught::Missed(Sign::kWalk);
    CHECK(!taught::Show(Sign::kWalk));
    // t3: the game's own tips by their ids.
    CHECK(taught::Show("ID_H_MES_SP_CROUCH") && taught::Show(static_cast<const char*>(nullptr)));
    taught::Done("ID_H_MES_SP_CROUCH");
    CHECK(!taught::Show("ID_H_MES_SP_CROUCH") && taught::Show("ID_H_MES_SP_PRONE"));
    taught::Open(folder.c_str());
    CHECK(!taught::Show("ID_H_MES_SP_CROUCH") && taught::Show("ID_H_MES_SP_PRONE"));
    for (int i = 0; i < 200; ++i) {  // (more than there's room for: none lost, none crashed)
        char id[32];
        std::snprintf(id, sizeof(id), "ID_TEST_%d", i);
        taught::Done(id);
    }
    CHECK(!taught::Show("ID_TEST_0") && !taught::Show("ID_TEST_50") && taught::Show("ID_TEST_199"));
    // t4: "tips 0": none; "tips 2": all new, nothing written; back: as it was.
    taught::Settle();
    const std::string before = Text(file);
    Words("m416 1\ntips 0\n");
    CHECK(!taught::Show(Sign::kTurn) && !taught::Show("ID_X") && taught::Mode() == 0);
    Words("tips 2\n");
    CHECK(taught::Show(Sign::kWalk) && taught::Show("ID_H_MES_SP_CROUCH"));
    taught::Done(Sign::kWalk), taught::Done(Sign::kTurn), taught::Done("ID_Y"), taught::Missed(Sign::kProne);
    CHECK(!taught::Show(Sign::kWalk) && !taught::Show("ID_Y"));
    Words("tips 2\n");
    CHECK(!taught::Show(Sign::kWalk));  // (read again with other words changed: goes on)
    Words("tips 1\n"), Words("tips 2\n");
    CHECK(taught::Show(Sign::kWalk));   // (set anew: begins again)
    Words("");
    taught::Settle();
    CHECK(taught::Mode() == 1 && !taught::Show(Sign::kWalk) && taught::Show(Sign::kTurn) && Text(file) == before);
    // t5: the line is taken out, only a line that begins with it, others left alone.
    {
        char text[] = "grip 1\n  tips 0\r\nnotips 2\nmytips 2\n# tips 2\n";
        taught::ReadWords(text);
        CHECK(taught::Mode() == 0 && !std::strstr(text, "  tips") && std::strstr(text, "notips 2") && std::strstr(text, "grip 1\n"));
        taught::ReadWords(nullptr);
        CHECK(taught::Mode() == 1);
    }
    // t6: "tips again": once for the line, not at every start; taken away and put back: again.
    Words("tips again\n");
    CHECK(taught::Show(Sign::kWalk) && taught::Show("ID_H_MES_SP_CROUCH"));
    taught::Done(Sign::kWalk);
    Words("tips again\n");
    CHECK(!taught::Show(Sign::kWalk));
    taught::Open(folder.c_str());
    Words("tips again\n");
    CHECK(!taught::Show(Sign::kWalk));
    Words("");
    taught::Open(folder.c_str());
    Words("tips again\n");
    CHECK(taught::Show(Sign::kWalk));
    Words("");
    taught::Done(Sign::kKnife);
    taught::Forget();
    CHECK(taught::Show(Sign::kKnife));
    taught::Settle();
    // t7: a later version's line stays; rubbish does no harm.
    {
        FILE* f = _wfopen(file.c_str(), L"wb");
        std::fputs("taught walk\ntaught teleport\n\n\x01\x02zzz\ngame ID_A\n", f);
        std::fclose(f);
        taught::Open(folder.c_str());
        CHECK(!taught::Show(Sign::kWalk) && !taught::Show("ID_A") && taught::Show(Sign::kTurn));
        taught::Done(Sign::kTurn);
        taught::Settle();
        const std::string s = Text(file);
        CHECK(s.find("taught teleport\r\n") != std::string::npos && s.find("taught turn\r\n") != std::string::npos && s.find("game ID_A\r\n") != std::string::npos);
    }
    // t8: an update unzipped into a new folder asks the user's own folder, whatever folder the mod is in (UserRoot has nothing of the mod's place in it).
    SetEnvironmentVariableW(L"LOCALAPPDATA", base.c_str());
    CHECK(soundsdir::UserRoot() == folder);
    taught::Open(nullptr);
    CHECK(!taught::Show(Sign::kTurn));
    // t9: no folder to write: kept for this run, said once.
    {
        const std::wstring blocked = base + L"\\afile";
        if (FILE* f = _wfopen(blocked.c_str(), L"wb"))
            std::fclose(f);
        taught::Open((blocked + L"\\BF3 VR").c_str());
        g_said.clear();
        taught::Done(Sign::kWalk), taught::Settle();
        taught::Done(Sign::kTurn), taught::Settle();
        CHECK(!taught::Show(Sign::kWalk) && !taught::Show(Sign::kTurn));
        const size_t first = g_said.find("can't be kept");
        CHECK(first != std::string::npos && g_said.find("can't be kept", first + 1) == std::string::npos);
    }
    // t10: from many threads at once, and what an answer costs.
    {
        taught::Open(folder.c_str());
        std::vector<std::thread> all;
        for (int t = 0; t < 8; ++t)
            all.emplace_back([t] {
                for (int i = 0; i < 2000; ++i) {
                    taught::Show(static_cast<Sign>((i + t) % taught::kSigns));
                    if (i % 100 == 0)
                        taught::Done(static_cast<Sign>((i / 100 + t) % taught::kSigns));
                }
            });
        for (auto& t : all)
            t.join();
        taught::Open(folder.c_str());
        int left = 0;
        for (int i = 0; i < taught::kSigns; ++i)
            left += taught::Show(static_cast<Sign>(i));
        CHECK(left == taught::kSigns - 27);
        const auto from = std::chrono::steady_clock::now();
        int n = 0;
        for (int i = 0; i < 1000000; ++i)
            n += taught::Show(static_cast<Sign>(i % taught::kSigns));
        const double ns = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - from).count() / 1e6;
        std::printf("an answer: %.1f ns (%d)\n", ns, n);
        CHECK(ns < 200.0);
    }
    DeleteFileW(file.c_str());
    DeleteFileW((base + L"\\afile").c_str());
    RemoveDirectoryW(folder.c_str()), RemoveDirectoryW(base.c_str());
    std::printf("taughttest: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
