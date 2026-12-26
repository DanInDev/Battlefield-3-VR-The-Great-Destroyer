// The players' small fixes (2026-12-21: src/playerfix.h and the rules it switches), offline: no game, no headset, no window shown.
//   playerfixtest [<src folder>] [<picture folder>]    (default: ..\src beside this program's folder; a picture folder: the box's texts drawn into it)
// 0 passed, 1 failed.

#include <windows.h>

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <string>

#include "../src/canalbodies.h"
#include "../src/gripkeep.h"
#include "../src/hzhint.h"
#include "../src/novrbox.h"
#include "../src/playerfix.h"
#include "../src/pulllog.h"
#include "../src/relink.h"
#include "../src/shotplace.h"

namespace logx {
void Write(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    std::vprintf(fmt, args);
    va_end(args);
    std::printf("\n");
}
}  // namespace logx

namespace {
int g_failed = 0, g_checks = 0;
void Check(bool ok, const char* what) {
    ++g_checks;
    g_failed += !ok;
    std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
}
int g_said = 0;
std::string g_last;
void Say(const char* s) {
    ++g_said;
    g_last = s;
}

void Switches() {
    using namespace playerfix;
    // (Each against its own default, so one switched on for everyone in playerfix.h fails nothing here.)
    const auto defaults = [](std::initializer_list<int> but = {}) {
        for (int i = 0; i < kSwitches; ++i)
            if (std::find(but.begin(), but.end(), i) == but.end() && On(i) != g_switch[i].byDefault)
                return false;
        return true;
    };
    Read("", Say);
    Check(defaults() && g_said == 0, "with no line every one is at its default, nothing said");
    Read("holsters 1\r\ngripkeep 1\r\n37\r\nnovrbox\r\n", Say);
    Check(GripKeep() && NoVrBox() && defaults({1, 3}) && g_said == !kGripKeep + !kNoVrBox, "a word on by its own line, a word alone too, the others as they were");
    Read("playerfixes 1\nrelink 0\n", Say);
    Check(CanalBodies() && NoVrBox() && !Relink() && GripKeep() && HzHint() && PullLog() && ScarhShot(), "playerfixes 1: all of them, but for one with its own line");
    Read("relink 0\nplayerfixes 1\n", Say);
    Check(!Relink() && HzHint(), "  the own line first: the same");
    g_said = 0;
    Read("relink 0\nplayerfixes 1\n", Say);
    Check(g_said == 0, "the same file again says nothing");
    int changed = 0;
    for (int i = 0; i < kSwitches; ++i)
        changed += On(i) != g_switch[i].byDefault;
    Read(nullptr, Say);
    Check(defaults() && g_said == changed, "the file gone: all at their defaults, each that changed said");
    Read("norelink 1\nrelinked 0\nxpulllog 0\nhzhints 1\n", Say);
    Check(defaults(), "a word inside another word is none");
    char a[] = "offcenter 0.2 0.1", b[] = "offcentre 0.2", c[] = "relink 1", d[] = "scarh 1", e[] = "";
    Check(!Own(a) && !std::strcmp(a, "offcentre 0.2 0.1") && !Own(b) && !std::strcmp(b, "offcentre 0.2") && Own(c) && !Own(d) && !Own(e),
          "offcenter read as offcentre; only the words of these fixes are kept from the reader's chain (never \"scarh 1\")");
    Read("", nullptr);
}

std::string Whole(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    std::string s((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>()), t;
    for (char c : s)
        if (c != '\r')
            t += c;
    return t;
}
bool Has(const std::string& s, const char* what) { return s.find(what) != std::string::npos; }

// Every OpenXR handle or function a file of the mod keeps for the run is let go of as a lost session is taken down: each by its own file's Drop
// (input.cpp's own are looked at one by one above). A new file with one that no DropSession knows fails here.
void Handles(const std::string& src) {
    std::string left;
    int kept = 0;
    for (const auto& entry : std::filesystem::directory_iterator(src)) {
        const std::string file = entry.path().filename().string();
        if ((entry.path().extension() != ".cpp" && entry.path().extension() != ".h") || file == "input.cpp")
            continue;
        const std::string text = Whole(entry.path().string());
        size_t from = text.find("bool DropSession() {");
        if (from == std::string::npos)
            from = text.find("\nvoid Drop() {");
        const std::string drop = from == std::string::npos ? "" : text.substr(from, text.find("\n}\n", from) - from);
        for (const char* type : {"XrInstance", "XrSystemId", "XrSession", "XrSpace", "XrActionSet", "XrAction", "XrPath", "XrSwapchain", "XrHandTrackerEXT", "PFN_xr"})
            for (const char* before : {"\n", "\nstatic ", "\ninline "})
                for (size_t at = 0; (at = text.find(std::string(before) + type, at)) != std::string::npos; ++at) {
                    const std::string line = text.substr(at + 1, text.find('\n', at + 1) - at - 1);
                    size_t g = line.find(" g_"), end = g + 1;
                    if (g == std::string::npos || line.find('(') < g || (!std::strcmp(type, "PFN_xr") ? false : line[line.find(type) + std::strlen(type)] != ' '))
                        continue;
                    while (end < line.size() && (isalnum(static_cast<unsigned char>(line[end])) || line[end] == '_'))
                        ++end;
                    ++kept;
                    if (const std::string name = line.substr(g + 1, end - g - 1); drop.find(name) == std::string::npos)
                        left += " " + file + "'s " + name;
                }
    }
    char what[400];
    std::snprintf(what, sizeof(what), "the %d OpenXR handles the other files keep are forgotten too%s%s", kept, left.empty() ? "" : ": not", left.c_str());
    Check(kept >= 12 && left.empty(), what);
    const std::string input = Whole(src + "\\input.cpp"), xr = Whole(src + "\\xr_runtime.cpp"), buzz = Whole(src + "\\buzzrun.cpp");
    Check(Has(input, "    buzzrun::Drop();\n    fingerfollow::Drop();\n") && Has(xr, "if (!input::DropSession())") && Has(buzz, "    buzzpanel::Drop();\n"), "  each file's own drop is called");
    // Why there is no VR: this try's own, and none left without a word.
    const size_t clear = xr.find("g_noVrCause = novr::Cause::kNone;  //"), init = xr.find("bool ok = Init(device);"), rest = xr.find("if (!ok && g_noVrCause == novr::Cause::kNone)");
    Check(clear != std::string::npos && clear < init && init < rest && rest != std::string::npos && Has(xr, "g_failed = true;\n        g_noVrCause = novr::Cause::kOldLevel;"),
          "every try that comes to nothing leaves its own reason for the box");
    const size_t step = xr.find("bool RelinkStep() {"), back = xr.find("relink::Back(g_relink, now);", step), word = xr.find("if (!playerfix::Relink())\n        return g_relink.dropped;", step);
    Check(back != std::string::npos && back < word && word != std::string::npos && word < xr.find("relink::Step(g_relink", step),
          "\"relink 0\" with the old session down: a session there is known as back, and none is tried");
    const std::string skin = Whole(src + "\\skin.cpp");
    const size_t own = skin.find("shotplace::OfScarh("), ways = skin.find("solidrun::WriteWay(", own), next = skin.find("continue;", own);
    Check(own != std::string::npos && ways < next, "the SCAR-H's bullets get the way past the aim's limit, as every other gun's");
}

void Sources(const std::string& src) {
    const std::string skin = Whole(src + "\\skin.cpp");
    if (skin.empty()) {
        std::printf("      (no %s\\skin.cpp: the sources not looked at)\n", src.c_str());
        return;
    }
    const size_t loop = skin.find("for (char* line = text; line && *line;)");
    const size_t own = skin.find("if (playerfix::Own(line)) {"), first = skin.find("std::strstr(line, \"", loop), read = skin.find("playerfix::Read(text,");
    Check(loop != std::string::npos && read < loop && own > loop && own < first && Has(skin, "playerfix::Read(\"\","),
          "skin.cpp reads them before its chain, keeps their lines from it, and lets them go with the file");
    // A line of these words is never taken for another's by the chain, nor another's line for one of these: no word of the chain is in one of them.
    bool clash = false;
    for (size_t at = loop; (at = skin.find("strstr(line, \"", at)) != std::string::npos; ++at) {
        const std::string word = skin.substr(at + 14, skin.find('"', at + 14) - at - 14);
        bool on;
        if (playerfix::Of(word.c_str(), on) >= 0) {
            clash = true;
            std::printf("      the chain's own \"%s\"\n", word.c_str());
        }
    }
    Check(!clash, "none of these words is one of the chain's");
    Check(Has(skin, "kind.optIn == kOptInScarh ? shotplace::OfScarh(playerfix::ScarhShot(), shaped, startNone,"), "the SCAR-H's start asked about with its word and its row in hand");
    const std::string xr = Whole(src + "\\xr_runtime.cpp"), input = Whole(src + "\\input.cpp"), bodies = Whole(src + "\\bodies.cpp");
    Check(Has(xr, "const bool hold = RelinkStep();") && Has(xr, "if (hold || g_failed || !TryInit(swap)) {") && Has(xr, "NoVrStep(swap);") &&
              Has(input, "KeepGrips();") && Has(input, "if (playerfix::PullLog())") && Has(bodies, "canalbodies::Step(g_canal, playerfix::CanalBodies()"),
          "each hooked where it works");
    // XrPaths are an instance's own: none kept for the run in input.cpp but those asked for again after a drop.
    int kept = 0;
    for (size_t at = 0; (at = input.find("static const XrPath", at)) != std::string::npos; ++at)
        ++kept;
    for (size_t at = 0; (at = input.find("static XrPath", at)) != std::string::npos; ++at)
        ++kept;
    int again = 0;
    for (size_t at = 0; (at = input.find("dropped = g_sessionsDropped", at)) != std::string::npos; ++at)
        ++again;
    Check(kept == 2 && again == 2, "input.cpp keeps two hands' paths, both asked for again after a session was taken down");
    // Every action and space input.cpp makes is let go of by its DropSession.
    const size_t from = input.find("bool DropSession() {"), till = input.find("\n}\n", from);
    const std::string drop = from == std::string::npos ? "" : input.substr(from, till - from);
    const size_t table = input.find("Mapping g_buttons[] = {");
    const std::string buttons = input.substr(table, input.find("};", table) - table);
    std::string left;
    int actions = 0;
    for (size_t at = 0; (at = input.find("\nXrAction g_", at)) != std::string::npos; ++at) {
        std::string line = input.substr(at + 1, input.find(';', at) - at - 1);
        for (size_t g = 0; (g = line.find("g_", g)) != std::string::npos; ++g) {
            size_t end = g;
            while (end < line.size() && (isalnum(static_cast<unsigned char>(line[end])) || line[end] == '_'))
                ++end;
            const std::string name = "&" + line.substr(g, end - g);
            ++actions;
            const auto in = [&](const std::string& s) { return s.find(name + ",") != std::string::npos || s.find(name + "}") != std::string::npos; };
            if (!in(drop) && !in(buttons))
                left += " " + name;
            g = end;
        }
    }
    Handles(src);
    char what[300];
    std::snprintf(what, sizeof(what), "DropSession forgets all %d actions of input.cpp%s%s", actions, left.empty() ? "" : ": not", left.c_str());
    Check(actions > 20 && left.empty(), what);
}

void Canal() {
    using namespace canalbodies;
    State s;
    const float nest[3] = {-1034.3f, 148.0f, -328.7f}, wall[3] = {-1143.3f, 157.5f, -334.0f}, start[3] = {-1271, 203, -547}, edge[3] = {-1034.3f + 170, 146.7f, -328.7f},
                far_[3] = {-1034.3f + 176, 146.7f, -328.7f}, under[3] = {-1034.3f, 80.0f, -328.7f};
    Check(!Step(s, false, nest) && !Step(s, true, start) && Step(s, true, wall) && Step(s, true, nest), "Guillotine: the game's own time from the wall's top to the nest, not at the climb's start, never with the word off");
    Check(Step(s, true, edge) && Step(s, true, nullptr) && !Step(s, true, far_) && !Step(s, true, edge) && !Step(s, true, under) && !Step(s, true, nullptr),
          "  its edge has 15 m of give, an eye not known changes nothing, another height is elsewhere");
    Owns o;
    o.Note(100, 15.0f);
    o.Note(200, 30.0f);
    o.Note(100, 20.0f);
    Check(o.Of(100) == 20.0f && o.Of(200) == 30.0f && o.Of(300) == 15.0f, "each soldier kind's own time kept, 15 s for one not seen");
    for (int i = 0; i < 200; ++i)
        o.Note(1000 + i, 25.0f);
    Check(o.count == Owns::kMost && o.Of(1199) == 25.0f && o.Of(100) == 15.0f, "  a level's worth of them, the oldest given up");
    Check(Lower(600.0f, 15.0f, 600.0f) && Lower(320.0f, 15.0f, 600.0f) && !Lower(15.0f, 15.0f, 600.0f) && !Lower(3.0f, 15.0f, 600.0f) && !Lower(9000.0f, 15.0f, 600.0f),
          "only a time the setting made longer is cut");
}

void Grips() {
    using namespace gripkeep;
    const auto g = [](float v, bool read = true, bool placed = true) { return Grip{v, read, placed}; };
    State s;
    const auto two = [&](uint64_t now, Grip l, Grip r) {
        const Grip in[2] = {l, r};
        return Step(s, true, now, in);
    };
    // Both closed by hand over some frames: graded.
    for (float v : {0.0f, 0.3f, 0.7f, 1.0f})
        two(1000, g(v), g(v));
    Out o = two(1014, g(0), g(0));
    Check(o.value[0] == 1.0f && o.value[1] == 1.0f && o.read[0] && o.say[0] == Say::kKept, "both grips at nothing in one frame: kept closed");
    o = two(1100, g(0.95f), g(0));
    Check(o.value[0] == 0.95f && o.say[0] == Say::kBackAgain && o.ms[0] == 86 && o.value[1] == 1.0f, "  one back: as it reads, the other still kept");
    o = two(1230, g(0.95f), g(0));
    Check(o.value[1] == 0.0f && o.say[1] == Say::kLetGo && o.value[0] == 0.95f, "  the other let go after 0.2 s");
    for (float v : {0.5f, 1.0f})
        two(2000, g(v), g(v));
    o = two(2014, g(1), g(0));
    Check(o.value[1] == 0.0f && o.say[1] == Say::kNone, "one hand alone, its controller there: let go the same frame");
    two(2028, g(1), g(1));
    two(2042, g(0.6f), g(0.6f));
    o = two(2056, g(0.2f), g(0.1f));
    Check(o.value[0] == 0.2f && o.value[1] == 0.1f, "both hands opened over some frames: as read");
    two(2060, g(1), g(1));
    o = two(2074, g(1), g(0, false, false));
    Check(o.value[1] == 1.0f && o.read[1] && o.value[0] == 1.0f, "one controller gone (no place, its grip not read): kept closed, and read");
    o = two(2400, g(1), g(0, false, false));
    Check(o.value[1] == 1.0f, "  still at 0.33 s");
    o = two(2480, g(1), g(0, false, false));
    Check(o.value[1] == 0.0f && !o.read[1] && o.say[1] == Say::kLetGo, "  let go after 0.4 s");
    two(3000, g(1), g(1));
    two(3014, g(1), g(0, true, false));
    o = two(3100, g(1), g(0, true, true));
    Check(o.value[1] == 0.0f && o.say[1] == Say::kLetGo, "  there again with an open hand: let go at once");
    s = State{};
    two(4000, g(0), g(0));
    two(4014, g(1), g(1));
    o = two(4028, g(0), g(0));
    Check(o.value[0] == 0.0f && o.value[1] == 0.0f, "grips that are buttons (never in between), both let go at once: as read");
    const Grip in[2] = {g(0), g(0.4f, false)};
    s = State{};
    s.was[0] = s.was[1] = 1.0f;
    o = Step(s, false, 5000, in);
    Check(o.value[0] == 0.0f && o.value[1] == 0.4f && !o.read[1] && o.read[0], "the word off: bit for bit as read");
}

void Hz() {
    using namespace hzhint;
    State s;
    Hint h;
    int at = 0;
    for (int i = 1; i <= 200; ++i)
        if (h = Second(s, 70, 1003.0, 1000.0 / 90); h.say) {
            at = i;
            break;
        }
    Check(at == kSeconds && h.hz > 89.9 && h.hz < 90.1 && h.made > 69.0 && h.made < 71.0, "90 Hz with 70 pictures a second: said after a minute, with both numbers");
    bool more = false;
    for (int i = 0; i < 300; ++i)
        more = more || Second(s, 70, 1000.0, 1000.0 / 90).say;
    Check(!more, "  once a run");
    const auto run = [](double hz, int made, int short_) {
        State t;
        bool say = false;
        for (int i = 0; i < 200; ++i)
            say = say || Second(t, i % 60 < short_ ? made : static_cast<int>(hz), 1000.0, 1000.0 / hz).say;
        return say;
    };
    Check(!run(72, 50, 60) && !run(90, 89, 60) && !run(90, 60, 20) && run(120, 72, 60) && run(80, 60, 50), "not at 72 Hz, not kept up with, not for a few bad seconds; at 120 and 80 yes");
    Check(!std::strstr(Advice(80.1), "80 on an Index") && std::strstr(Advice(80.1), "[window] size") && std::strstr(Advice(90.0), "80 on an Index") && std::strstr(Advice(120.0), "72 Hz"),
          "  at 80 Hz an Index's player isn't told to set 80");
    State half;
    bool say = false;
    for (int i = 0; i < 60; ++i)
        say = say || Second(half, 45, 1000.0, i == 5 ? 1000.0 / 90 : 1000.0 / 45).say;
    Check(say, "a runtime that halves the rate: the headset's own is the most it said");
}

void Pulls() {
    using namespace pulllog;
    State s;
    uint64_t now = 10000;
    const auto step = [&](float pull, bool sent, bool said = false, int rounds = 20, bool counted = true, int ms = 14) {
        now += ms;
        In in;
        in.now = now, in.pull = pull, in.sent = sent, in.said = said, in.rounds = rounds, in.counted = counted;
        return Step(s, in);
    };
    What seen = What::kNothing;
    int lines = 0;
    const auto note = [&](Out o) {
        if (o.what != What::kNothing)
            seen = o.what, ++lines;
        return o;
    };
    const auto clean = [&] {
        for (int i = 0; i < 300; ++i)
            note(step(0, false));
        seen = What::kNothing, lines = 0;
    };
    for (int i = 0; i < 40; ++i)
        note(step(1, i > 0, false, i > 1 ? 19 : 20));
    note(step(0, false, false, 19));
    clean();
    for (int i = 0; i < 60; ++i)
        note(step(i < 10 ? 1.0f : 0.0f, i > 0 && i < 10, false, i > 2 ? 19 : 20));
    Check(lines == 0, "a pull that fires: nothing said");
    clean();
    for (int i = 0; i < 100; ++i)
        note(step(1, false));
    Check(lines == 1 && seen == What::kRefused, "a pull held off that nobody said why: said once");
    clean();
    for (int i = 0; i < 100; ++i)
        note(step(1, false, i == 1));
    Check(lines == 0, "one a rule has said why: not again");
    clean();
    for (int i = 0; i < 100; ++i)
        note(step(i < 10 ? 1.0f : 0.0f, i < 10, i < 10));
    Check(lines == 0, "a click in a menu (sent, and marked as said): nothing said of the rounds it didn't fire");
    clean();
    note(step(1, false)), note(step(0, false));
    Check(lines == 1 && seen == What::kRefused, "a tap shorter than the wait: said as it's let go");
    clean();
    for (int i = 0; i < 100; ++i)
        note(step(i < 10 ? 1.0f : 0.0f, i < 10));
    Check(lines == 1 && seen == What::kNoShot, "a press that went to the game and fired nothing: said 0.7 s on, the trigger let go long since");
    clean();
    for (int i = 0; i < 100; ++i)
        note(step(i < 10 ? 1.0f : 0.0f, i < 10, false, 0, false));
    Check(lines == 0, "a gun whose rounds aren't known: nothing said");
    clean();
    int unsaid = 0;
    for (int p = 0; p < 40; ++p)
        for (int i = 0; i < 20; ++i)
            unsaid += note(step(i < 10 ? 1.0f : 0.0f, false)).unsaid;
    Check(lines == 4 && unsaid >= 27 && unsaid < 40, "many in a row: a line every 3 s, the others counted");
}

void Link() {
    using namespace relink;
    State s;
    Check(Step(s, 5, true, false) == Do::kNothing && !NeedsLook(s, true), "nothing lost: nothing done, no process looked for");
    Lost(s, How::kLost, 1000);
    Check(!Lost(s, How::kQuit, 1100) && Step(s, 1500, false, false) == Do::kWait && Step(s, 3000, false, false) == Do::kDrop, "a lost link: the old session down 2 s after");
    Dropped(s);
    Check(!NeedsLook(s, false) && Step(s, 3014, false, false) == Do::kTry, "  then tried, on a runtime of its own");
    Check(NeedsLook(s, true) && Step(s, 3014, true, false) == Do::kWait && Step(s, 9000, true, true) == Do::kTry, "  on SteamVR only while it runs");
    Back(s, 60000);
    Check(s.how == How::kNone && Step(s, 60001, true, true) == Do::kNothing, "  back: nothing more");
    Lost(s, How::kQuit, 200000);
    Dropped(s);
    Check(Step(s, 203000, true, true) == Do::kWait && Step(s, 290000, true, true) == Do::kWait && Step(s, 300000, true, false) == Do::kWait &&
              Step(s, 310000, true, true) == Do::kTry,
          "asked to leave by SteamVR: only once SteamVR was gone and is back");
    // SteamVR restarting itself, between two looks: another process.
    State r;
    Lost(r, How::kQuit, 1000);
    Note(r, 4711);
    Dropped(r);
    Check(Step(r, 3100, true, 4711) == Do::kWait && Step(r, 5600, true, 815) == Do::kTry && Step(r, 8100, true, 815) == Do::kTry, "  one that restarted between two looks too: another process");
    Back(r, 9000);
    Lost(r, How::kQuit, 90000);
    Check(!r.noted, "  the next loss looks afresh");
    Note(r, 0);
    Dropped(r);
    Check(Step(r, 92500, true, 99) == Do::kTry, "  one gone already at the loss, and there again");
    Back(s, 310000);
    Lost(s, How::kQuit, 400000);
    Dropped(s);
    Check(Step(s, 405000, false, false) == Do::kWait && Step(s, 410000, false, false) == Do::kTry, "asked to leave by another runtime: 10 s on");
    State q;
    uint64_t t = 1000;
    Lost(q, How::kLost, t);
    for (int i = 0; i < 2; ++i) {
        Dropped(q);
        Back(q, t += 5000);
        Lost(q, How::kLost, t += 5000);
    }
    Check(!q.gaveUp && q.quick == 2, "lost twice right after coming back: tried on");
    Back(q, t += 5000);
    Lost(q, How::kLost, t += 5000);
    Check(q.gaveUp && Step(q, t + 9000, false, false) == Do::kNothing, "  a third time: left alone");
    Back(q, t += 5000);
    Lost(q, How::kLost, t += 60000);
    Check(!q.gaveUp && q.quick == 0, "  one that held a minute starts the count again");
}

void Box(const std::string& pictures) {
    using namespace novr;
    State s;
    Check(Step(s, false, false, Cause::kNoHeadset, false, 1000) == Do::kNothing && !s.since, "the box: nothing with the word off");
    Check(Step(s, true, false, Cause::kNotReady, false, 1000) == Do::kNothing && Step(s, true, false, Cause::kNoHeadset, false, 19000) == Do::kNothing &&
              Step(s, true, false, Cause::kNoHeadset, false, 21000) == Do::kNothing && Step(s, true, false, Cause::kNoHeadset, false, 24000) == Do::kShow,
          "  20 s for SteamVR to start, and its last word 5 s old");
    Check(Step(s, true, false, Cause::kNoHeadset, false, 24014) == Do::kNothing && Step(s, true, true, Cause::kNoHeadset, false, 30000) == Do::kHide, "  gone the moment VR is there");
    s = State{};
    Step(s, true, false, Cause::kNoHeadset, false, 1000);
    Step(s, true, false, Cause::kNoHeadset, false, 22000);
    Check(Step(s, true, false, Cause::kNoHeadset, true, 23000) == Do::kHide && Step(s, true, false, Cause::kNoHeadset, true, 90000) == Do::kNothing &&
              Step(s, true, false, Cause::kRuntime, true, 91000) == Do::kNothing && Step(s, true, false, Cause::kRuntime, true, 97000) == Do::kShow,
          "  clicked away: not again for the same cause, for another yes");
    Check(Step(s, true, false, Cause::kRuntime, false, 97000 + kShowMs) == Do::kHide, "  gone by itself after a minute");
    s = State{};
    Check(Step(s, true, true, Cause::kNone, false, 1000) == Do::kNothing && Step(s, true, false, Cause::kLost, false, 50000) == Do::kNothing &&
              Step(s, true, false, Cause::kLost, false, 54000) == Do::kShow,
          "  a lost link: 4 s after");
    bool whole = true;
    int n = 0;
    using xrcheck::Runtime;
    for (Cause c : {Cause::kRuntime, Cause::kNotReady, Cause::kNoHeadset, Cause::kSession, Cause::kWrongCard, Cause::kOldLevel, Cause::kNotD3d11, Cause::kLost})
        for (Runtime kind : {Runtime::kSteamVr, Runtime::kVdxr, Runtime::kMeta, Runtime::kOther})
            for (int back = 0; back < 2; ++back)
                for (int found = 0; found < (c == Cause::kRuntime ? 2 : 1); ++found) {
                    const Words w = Text(c, kind, back != 0, found ? "SteamVR can't work: its manifest names a library that isn't there (vrclient.dll)" : "",
                                         found ? "install SteamVR from Steam (free) and start it once: the mod takes its runtime" : "");
                    whole = whole && !w.title.empty() && !w.what.empty() && !w.todo.empty() && !w.foot.empty() && w.what.back() == '.' && w.todo.back() == '.' &&
                            isupper(static_cast<unsigned char>(w.todo[0])) && (kind == Runtime::kSteamVr || found || (!Has(w.what, "SteamVR") && !Has(w.todo, "Start SteamVR") && !Has(w.todo, "Close SteamVR"))) &&
                            (kind == Runtime::kVdxr || !Has(w.what + w.todo, "Streamer"));
                    const int width = 840, height = novrbox::Paint(nullptr, width, 1.5f, w);
                    whole = whole && height > 200 && height < 520;
                    if (pictures.empty() || (kind != Runtime::kSteamVr && back) || (found && kind != Runtime::kSteamVr))
                        continue;
                    BITMAPINFO bi{};
                    bi.bmiHeader = {sizeof(BITMAPINFOHEADER), width, -height, 1, 32, BI_RGB};
                    void* bits = nullptr;
                    HDC dc = CreateCompatibleDC(nullptr);
                    HBITMAP map = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
                    HGDIOBJ was = SelectObject(dc, map);
                    novrbox::Paint(dc, width, 1.5f, w);
                    GdiFlush();
                    char name[64];
                    std::snprintf(name, sizeof(name), "\\box_%02d.bmp", n++);
                    std::ofstream f(pictures + name, std::ios::binary);
                    BITMAPFILEHEADER h{};
                    h.bfType = 0x4D42;
                    h.bfOffBits = sizeof(h) + sizeof(BITMAPINFOHEADER);
                    h.bfSize = h.bfOffBits + static_cast<DWORD>(width * height * 4);
                    f.write(reinterpret_cast<const char*>(&h), sizeof(h));
                    f.write(reinterpret_cast<const char*>(&bi.bmiHeader), sizeof(BITMAPINFOHEADER));
                    f.write(static_cast<const char*>(bits), width * height * 4);
                    SelectObject(dc, was);
                    DeleteObject(map);
                    DeleteDC(dc);
                }
    Check(whole, "  every cause has its reason and one thing to do, in whole sentences, in a box of a fair height");
}

void Shots() {
    using namespace shotplace;
    Check(OfScarh(true, true, true, 420.0f) == Take::kWrite && OfScarh(true, true, false, 420.0f) == Take::kWrite &&
              OfScarh(false, true, true, 420.0f) == Take::kKeep && OfScarh(false, true, false, 420.0f) == Take::kRestore,
          "the SCAR-H's 420 m/s: written with its word alone; without it the game's own start there, the place kept for the word switched on");
    Check(OfScarh(true, false, true, 420.0f) == Take::kDrop && OfScarh(true, true, true, 600.0f) == Take::kDrop && OfScarh(false, false, false, 420.0f) == Take::kDrop,
          "  a place gone or another speed's: left to the rule for every gun");
}
}  // namespace

int main(int argc, char** argv) {
    char own[MAX_PATH];
    GetModuleFileNameA(nullptr, own, MAX_PATH);
    std::string src = own;
    src = argc > 1 ? argv[1] : src.substr(0, src.find_last_of('\\')) + "\\..\\src";
    Switches();
    Sources(src);
    Canal();
    Grips();
    Hz();
    Pulls();
    Link();
    Box(argc > 2 ? argv[2] : "");
    Shots();
    std::printf("playerfixtest: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
