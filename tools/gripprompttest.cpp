// GRIP in the game's prompts (src/gripprompts.h, as src/gripprompts.cpp's hooks run it; weapon.txt "gripprompts"), without the game:
//   g1  weapon.txt's word: no line (the default), 0, 1, 2, no number, other lines round it, the last of two; inside another word it isn't there; the settings
//       packed and back
//   g2  the prompt in the world: which reads GRIP, which TRIGGER, which stays: doors, the AT4, a held R, a jump, going prone, the knife's stab, a reach too far,
//       a flag, a seat in a vehicle, a gun on the ground, the co-op ones; each with the player's own settings turned off;
//       with the free hands asleep (the train's pistol in hand) a gun on the ground and a vehicle's way in stay the game's
//   g3  the hint rows by their action
//   g4  the game's string written over in place: the names that hold each word, the room too small, an empty and a broken string left alone; nothing past its room
//   g5  the quick-time event: all 25 texts of the two graphs and "Reset": the mouse pictures given a key box of the same state, the keys' text as it was; off,
//       with "qte 0" and after "Reset" nothing; the four key names a box can ask for, each only its own box's
//   g6  the places in both builds against their images: every place and call as read, each function's return as its hook has it (the words it takes off the
//       stack); one byte of each place changed, or a build not known: refused
//   g7  the wiring in src\skin.cpp: the word reset with no weapon.txt, read from the whole text before the lines, its line taken in the chain before the
//       tail that reads numbers, the hooks' turn beside the reader
//   g8  the event's box from text to text: a fight's, a mouse picture's, the end's 2 s with no "Reset" (a jump's prompt 3 s after is SPACE again); play's own
//       Jump onto the train stays SPACE, its end too; one asked again once the grips answer it reads GRIP; the box packed and back
// Usage: gripprompttest [folder of the images]   (from the project folder; the images: build\bf3_mem.exe, build\bf3_mem_20261210_update.exe, SKIP without)
// The exit code is the number of failed checks.

#include <cstdarg>
#include <cstdio>
#include <string>
#include <vector>

#include "../src/gripprompts.h"

namespace {

namespace gp = gripprompts;
int g_failed = 0, g_counted = 0, g_skipped = 0;

void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-3s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted;
    g_failed += !pass;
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

bool SameWord(const char* a, const char* b) { return a == b || (a && b && std::strcmp(a, b) == 0); }
const char* Shown(const char* w) { return w ? w : "as it is"; }

gp::Answers All() {
    gp::Answers a;
    a.on = a.quickTime = a.use = a.anywhere = a.guns = a.tap = a.onFoot = a.awake = true;
    return a;
}

void Words() {
    const int none = gp::kOnByDefault ? 1 : 0;
    const struct {
        const char* text;
        int mode;
    } cases[] = {
        {nullptr, none}, {"", none}, {"scarh 1\nmp7 1\n", none}, {"gripprompts 0", 0}, {"gripprompts 1", 1}, {"gripprompts 2\r\n", 2}, {"gripprompts", 1},
        {"gripprompts\r\nmp7 0\r\n", 1}, {"mp7 1\r\ngripprompts 1\r\nqte 2\r\n", 1}, {"gripprompts 1\ngripprompts 0\n", 0}, {"mygripprompts 1\n", none},
        {"gripprompts2 1\n", none}, {"gripprompts\t0\n", 0}, {"gripprompts 7", 1},
    };
    int wrong = 0;
    for (const auto& c : cases)
        if (gp::ModeOf(c.text) != c.mode) {
            ++wrong;
            std::printf("    \"%s\" is %d, wanted %d\n", c.text ? c.text : "(none)", gp::ModeOf(c.text), c.mode);
        }
    int packed = 0;
    for (uint32_t v = 0; v < 256; ++v)
        packed += gp::Pack(gp::Unpack(v)) != v;
    Report("g1", "weapon.txt's word, and the settings packed and back", wrong == 0 && packed == 0,
           "%d of %zu texts wrong, %d of 256 settings; %s by default", wrong, sizeof(cases) / sizeof(cases[0]), packed, none ? "ON" : "off");
}

void Tags() {
    const auto use = [](int action, bool hold, float radius, int kind = 0) {
        gp::Tag t;
        t.icon = gp::kIconUse, t.action = action, t.hold = hold, t.radius = radius, t.kind = kind;
        return t;
    };
    const auto icon = [](uint32_t i, bool hold) {
        gp::Tag t;
        t.icon = i, t.hold = hold;
        return t;
    };
    const char* const grip = gp::kGrip;
    const char* const trigger = gp::kTrigger;
    gp::Answers off = All(), noUse = All(), reach = All(), noGuns = All(), noTap = All(), seated = All(), asleep = All(), asleepReach = All();
    off.on = false, noUse.use = false, reach.anywhere = false, noGuns.guns = false, noTap.tap = false, seated.onFoot = false;
    asleep.awake = false, asleepReach.awake = asleepReach.anywhere = false;
    const struct {
        const char* what;
        gp::Tag tag;
        gp::Answers answers;
        const char* word;
    } cases[] = {
        {"a door on E", use(35, false, 2.0f), All(), grip},
        {"the AT4 on R, a press", use(15, false, 1.5f), All(), grip},
        {"R held (X's)", use(15, true, 1.5f), All(), nullptr},
        {"E held (Y's)", use(35, true, 2.0f), All(), nullptr},
        {"the HALO start, 5 m", use(35, false, 5.0f), All(), grip},
        {"... with usereach 1", use(35, false, 5.0f), reach, nullptr},
        {"the tank's laser, 300 m", use(35, false, 300.0f), All(), nullptr},
        {"a jump", use(12, false, 2.0f), All(), nullptr},
        {"going prone", use(17, false, 2.0f), All(), nullptr},
        {"the knife's stab", use(7, false, 2.0f), All(), trigger},
        {"a flag", use(35, false, 2.0f, 3), All(), nullptr},
        {"its data not read", use(-1, false, 0.0f), All(), nullptr},
        {"a door, no use by hand", use(35, false, 2.0f), noUse, nullptr},
        {"a door, the word off", use(35, false, 2.0f), off, nullptr},
        {"the stab, the word off", use(7, false, 2.0f), off, nullptr},
        {"a vehicle's way in", icon(0x09, false), All(), grip},
        {"... with interact 0", icon(0x09, false), noTap, nullptr},
        {"... seated", icon(0x09, false), seated, nullptr},
        {"a gun on the ground", icon(0x54, true), All(), grip},
        {"... named", icon(0x63, true), All(), grip},
        {"... no guns by hand", icon(0x54, true), noGuns, nullptr},
        {"the jammed door's shotgun, the train's pistol in hand", icon(0x54, true), asleep, nullptr},
        {"a vehicle's way in, asleep", icon(0x09, false), asleep, nullptr},
        {"a door, asleep (a free grip still opens it)", use(35, false, 2.0f), asleep, grip},
        {"... with usereach 1", use(35, false, 2.0f), asleepReach, nullptr},
        {"reviving", icon(0x77, true), All(), nullptr},
        {"repairing", icon(0x78, false), All(), nullptr},
        {"anything else", icon(0xAA, false), All(), nullptr},
    };
    int wrong = 0;
    for (const auto& c : cases)
        if (const char* got = gp::TagWord(c.tag, c.answers); !SameWord(got, c.word)) {
            ++wrong;
            std::printf("    %s: %s, wanted %s\n", c.what, Shown(got), Shown(c.word));
        }
    Report("g2", "the prompt in the world: GRIP, TRIGGER or as it is", wrong == 0, "%d of %zu wrong", wrong, sizeof(cases) / sizeof(cases[0]));

    gp::Answers noQte = All();
    noQte.quickTime = false;
    int hints = 0;
    for (int action = -1; action < 0x81; ++action) {
        const bool qte = action >= 0x3C && action <= 0x41;
        const char* const want = action == 7 ? trigger : qte || action == 35 ? grip : nullptr;
        hints += !SameWord(gp::HintWord(action, All()), want) || gp::HintWord(action, off) != nullptr;
        hints += !SameWord(gp::HintWord(action, noQte), qte ? nullptr : want);
        hints += !SameWord(gp::HintWord(action, noTap), action == 35 ? nullptr : want) || !SameWord(gp::HintWord(action, seated), action == 35 ? nullptr : want);
        hints += !SameWord(gp::HintWord(action, asleep), action == 35 ? nullptr : want);
    }
    Report("g3", "the hint rows by their action: the quick-time six and interact GRIP, fire TRIGGER, the rest as they are", hints == 0, "%d wrong", hints);
}

void Strings() {
    const struct {
        const char* was;
        size_t room;  // bytes, its end mark's with them
        const char* word;
        bool done;
    } cases[] = {
        {"ID_IDK_E", 9, "GRIP", true},        {"ID_IDK_R", 9, "TRIGGER", true},    {"ID_IDB_Button_0", 16, "TRIGGER", true}, {"ID_IDK_Space", 13, "GRIP", true},
        {"1", 2, "GRIP", false},              {"abcd", 5, "GRIP", true},           {"abc", 4, "GRIP", false},                {"abc", 8, "TRIGGER", true},
        {"", 1, "GRIP", false},               {"ID_IDK_E", 9, "", false},          {"ID_IDK_E", 9, nullptr, false},
    };
    int wrong = 0;
    for (const auto& c : cases) {
        char memory[64];
        std::memset(memory, 0x5A, sizeof(memory));
        std::memcpy(memory + 8, c.was, std::strlen(c.was) + 1);
        char before[64];
        std::memcpy(before, memory, sizeof(memory));
        gp::GameString s = {memory + 8, memory + 8 + std::strlen(c.was), memory + 8 + c.room};
        const bool done = gp::Overwrite(s, c.word);
        bool ok = done == c.done && s.begin == memory + 8 && s.room == memory + 8 + c.room;
        for (size_t i = 0; i < sizeof(memory); ++i)
            if ((i < 8 || i >= 8 + c.room || !done) && memory[i] != before[i])
                ok = false;
        ok = ok && (done ? std::strcmp(s.begin, c.word) == 0 && s.end == s.begin + std::strlen(c.word) && *s.end == 0 : s.end == s.begin + std::strlen(c.was));
        if (!ok) {
            ++wrong;
            std::printf("    \"%s\" (room %zu) -> \"%s\": %s\n", c.was, c.room, c.word ? c.word : "(none)", done ? s.begin : "not written");
        }
    }
    char x[8] = "abcdef";
    gp::GameString broken[] = {{nullptr, nullptr, nullptr}, {x + 4, x, x + 7}, {x, x + 6, x + 6}, {x, x + 6, x + 100000}};
    int taken = 0;
    for (gp::GameString& s : broken)
        taken += gp::Overwrite(s, "GRIP");
    Report("g4", "the game's string written over in place, never past its room", wrong == 0 && taken == 0 && std::strcmp(x, "abcdef") == 0,
           "%d of %zu wrong, %d broken ones taken", wrong, sizeof(cases) / sizeof(cases[0]), taken);
}

void QuickTime() {
    const char* const keys[] = {"EIAQuicktimeDown", "EIAQuicktimeRight", "EIAQuicktimeRightStick", "EIAQuicktimeRightButton"};
    const char* const mice[][2] = {{"EIAQuicktimeRightTrigger", "EIAQuicktimeRightButton"}, {"EIAQuicktimeLeftTrigger", "EIAQuicktimeRightStick"}};
    const char* const states[] = {"start", "mash", "success", "fail", "hold"};  // (hold: the film clip knows it, the graphs never set it)
    gp::Answers off = All(), noQte = All();
    off.on = false, noQte.quickTime = false;
    int wrong = 0, texts = 0;
    const auto check = [&](const std::string& text, const std::string& want, bool shown) {
        ++texts;
        const gp::Qte q = gp::OnQte(text.c_str(), All());
        bool ok = q.shown == shown && q.grip == shown && (want.empty() ? q.text == nullptr : q.text && want == q.text);
        for (const gp::Answers& a : {off, noQte}) {
            const gp::Qte no = gp::OnQte(text.c_str(), a);
            ok = ok && !no.text && !no.grip && no.shown == shown;
        }
        if (!ok) {
            ++wrong;
            std::printf("    \"%s\": %s, shown %d, grip %d\n", text.c_str(), Shown(q.text), q.shown, q.grip);
        }
    };
    for (const char* state : states) {
        for (const char* key : keys)
            check(std::string(key) + ";" + state, "", true);
        for (const auto& m : mice)
            check(std::string(m[0]) + ";" + state, std::string(m[1]) + ";" + state, true);
    }
    for (const char* none : {"EIAQuicktimeInvalid;start", "Reset", "", "EIAQuicktimeRightTrigger", "EIAQuicktimeRightTrigger;", "EIAQuicktimeRightTrigger;starting", ";start",
                             "EIAQuicktimeRightTriggers;start"})
        check(none, "", false);
    const gp::Qte null = gp::OnQte(nullptr, All());
    const bool nullOk = !null.text && !null.shown && !null.grip;

    // (which name each text's box asks for, the pictures' after the change; an end told from the rest)
    int names = 0;
    const struct {
        const char* text;
        const wchar_t* name;
        bool closing;
    } boxes[] = {{"EIAQuicktimeDown;start", L"ID_IDK_Space", false},         {"EIAQuicktimeRight;mash", L"ID_IDK_E", false},
                 {"EIAQuicktimeRightStick;hold", L"ID_IDK_Z", false},        {"EIAQuicktimeRightButton;success", L"ID_IDK_F", true},
                 {"EIAQuicktimeRightTrigger;fail", L"ID_IDK_F", true},       {"EIAQuicktimeLeftTrigger;start", L"ID_IDK_Z", false}};
    for (const auto& b : boxes) {
        const gp::Qte q = gp::OnQte(b.text, All());
        names += q.closing != b.closing;
        for (int n = 0; n < 4; ++n)
            names += gp::IsQteName(b.name, n) != (n == q.name);
    }
    for (const wchar_t* no : {L"ID_IDK_", L"ID_IDK_EE", L"ID_IDK_R", L"ID_H_QUICKTIME_MASH", L"ID_IDK_Spac", L"GRIP", L"", L"id_idk_e", static_cast<const wchar_t*>(nullptr)})
        for (int n = -1; n < 5; ++n)
            names += gp::IsQteName(no, n);
    Report("g5", "the quick-time event: a mouse picture a key box of the same state, the keys as they were, the name its box asks for", wrong == 0 && nullOk && names == 0,
           "%d of %d texts wrong, %d names", wrong, texts, names);
}

void Boxes() {
    // One text or one ask of the translator at its time; reads: whether the box reads GRIP after the text, or the ask is answered GRIP.
    struct Step {
        uint64_t ms;
        const char* text;     // the event's text, or
        const wchar_t* asked; // the name asked for
        bool live;            // the grips answer what the game awaits
        bool grip;
    };
    const wchar_t* const space = L"ID_IDK_Space";
    const wchar_t* const e = L"ID_IDK_E";
    const wchar_t* const f = L"ID_IDK_F";
    const struct {
        const char* what;
        std::vector<Step> steps;
    } runs[] = {
        {"a fight's Space, then a jump's prompt 3 s after its end, no Reset",
         {{1000, "Reset", nullptr, true, false}, {1000, "EIAQuicktimeDown;start", nullptr, true, true}, {1010, nullptr, space, true, true}, {1010, nullptr, e, true, false},
          {2000, "EIAQuicktimeDown;success", nullptr, false, true}, {2010, nullptr, space, false, true}, {5000, nullptr, space, false, false}}},
        {"a fight's E, failed, then a held E and a prone prompt",
         {{1000, "EIAQuicktimeRight;mash", nullptr, true, true}, {1010, nullptr, e, true, true}, {1010, nullptr, L"ID_IDK_Z", true, false},
          {2000, "EIAQuicktimeRight;fail", nullptr, true, true}, {4500, nullptr, e, true, false}, {4500, nullptr, L"ID_IDK_Z", true, false}}},
        {"a mouse picture, as F's box", {{1000, "EIAQuicktimeRightTrigger;start", nullptr, false, true}, {1010, nullptr, f, false, true}, {1500, "EIAQuicktimeRightTrigger;fail", nullptr, false, true}}},
        {"the jump onto the train: nothing of the grips' live",
         {{1000, "EIAQuicktimeDown;start", nullptr, false, false}, {1010, nullptr, space, false, false}, {9000, "EIAQuicktimeDown;success", nullptr, false, false},
          {9010, nullptr, space, false, false}}},
        {"... once a grip answers it, asked again",
         {{1000, "EIAQuicktimeDown;start", nullptr, false, false}, {1100, nullptr, space, true, true}, {2000, nullptr, space, false, true},
          {3000, "EIAQuicktimeDown;success", nullptr, false, true}}},
        {"no end at all: 30 s", {{1000, "EIAQuicktimeRight;start", nullptr, true, true}, {30900, nullptr, e, true, true}, {31000, nullptr, e, true, false}}},
        {"an end past the 30 s keeps its box", {{1000, "EIAQuicktimeRightTrigger;mash", nullptr, true, true}, {90000, "EIAQuicktimeRightTrigger;success", nullptr, true, true}, {90010, nullptr, f, true, true}}},
        {"an end with no start (the word switched on between)", {{1000, "EIAQuicktimeRightTrigger;fail", nullptr, true, false}, {1010, nullptr, f, true, false}}},
    };
    int wrong = 0, steps = 0;
    for (const auto& r : runs) {
        uint64_t kept = 0;  // (as the hooks keep it)
        for (const Step& s : r.steps) {
            gp::Box b = gp::UnpackBox(kept);
            bool grip;
            if (s.text)
                b = gp::NextBox(b, gp::OnQte(s.text, All()), s.live, s.ms), grip = b.grip;
            else
                grip = gp::AnswerName(b, s.asked, s.live, s.ms);
            kept = gp::PackBox(b);
            ++steps;
            if (grip != s.grip) {
                ++wrong;
                std::printf("    %s: at %llu ms %s\n", r.what, static_cast<unsigned long long>(s.ms), grip ? "reads GRIP" : "is left");
            }
        }
    }
    gp::Answers off = All();
    off.on = false;
    const gp::Box none = gp::NextBox({5000, 1, true}, gp::OnQte("EIAQuicktimeRight;success", off), true, 1000);
    Report("g8", "the event's box from text to text: play's own jump stays SPACE, an end is 2 s", wrong == 0 && !none.until && !none.grip, "%d of %d steps wrong", wrong, steps);
}

void Places(const std::string& folder) {
    const struct {
        gamebuild::Build build;
        const char* file;
    } builds[] = {{gamebuild::kOriginal, "bf3_mem.exe"}, {gamebuild::kUpdate1210, "bf3_mem_20261210_update.exe"}};
    // Where each hooked function ends (from its start) and the bytes it takes off the stack there (0: its caller does).
    const struct {
        int place;
        uint32_t end;
        int bytes;
    } ends[] = {{gp::kTagAt, 0x4F9, 0x30}, {gp::kNameAt, 0x24F, 0}, {gp::kHintAt, 0x60, 8}, {gp::kDataSetAt, 0x6F, 0x10}, {gp::kTranslateAt, 0xE9, 4}, {gp::kResultAt, 0x47, 8}};
    for (const auto& b : builds) {
        std::vector<uint8_t> image;
        if (!Read(folder + "\\" + b.file, image)) {
            std::printf("g6  SKIP  no %s\\%s\n", folder.c_str(), b.file);
            ++g_skipped;
            continue;
        }
        const auto read = [&](uint32_t va, uint8_t* out, size_t n) {
            const size_t at = va - gamebuild::kImageBase;
            if (va < gamebuild::kImageBase || at + n > image.size())
                return false;
            std::memcpy(out, image.data() + at, n);
            return true;
        };
        uint32_t at = 0;
        const char* const what = gp::NotAsRead(b.build, read, &at);
        int returns = 0;
        for (const auto& e : ends) {
            uint8_t now[3] = {};
            read(gp::At(b.build, e.place) + e.end, now, 3);
            const bool ok = e.bytes ? now[0] == 0xC2 && now[1] == e.bytes && now[2] == 0 : now[0] == 0xC3;
            if (!ok) {
                ++returns;
                std::printf("    %s's return at %08X isn't as its hook has it\n", gp::kPlaces[e.place].what, gp::At(b.build, e.place) + e.end);
            }
        }
        int passed = 0;  // a byte changed and not seen
        for (const gp::Place& p : gp::kPlaces) {
            const size_t i = gp::At(b.build, p.old, p.now) - gamebuild::kImageBase;
            image[i] ^= 1;
            passed += gp::NotAsRead(b.build, read) == nullptr;
            image[i] ^= 1;
        }
        for (const gp::Call& c : gp::kCalls) {
            const size_t i = gp::At(b.build, c.old, c.now) - gamebuild::kImageBase + 1;
            image[i] ^= 1;
            passed += gp::NotAsRead(b.build, read) == nullptr;
            image[i] ^= 1;
        }
        const bool other = gp::NotAsRead(b.build == gamebuild::kOriginal ? gamebuild::kUpdate1210 : gamebuild::kOriginal, read) != nullptr &&
                           gp::NotAsRead(gamebuild::kUnknown, read) != nullptr;
        char id[4] = "g6";
        Report(id, b.file, !what && returns == 0 && passed == 0 && other, "%s%s%08X, %d returns wrong, %d changed bytes let through, another build %s",
               what ? "not as read: " : "all as read", what ? what : ", last ", at, returns, passed, other ? "refused" : "TAKEN");
    }
}

void Wiring() {
    std::vector<uint8_t> bytes;
    if (!Read("src\\skin.cpp", bytes)) {
        std::printf("g7  SKIP  no src\\skin.cpp here\n");
        ++g_skipped;
        return;
    }
    const std::string code(bytes.begin(), bytes.end());
    const size_t fn = code.find("void ReadWeaponSelection() {"), none = code.find("gripprompts::ReadText(nullptr)", fn), text = code.find("gripprompts::ReadText(text)", fn);
    const size_t loop = code.find("for (char* line = text; line && *line;)", fn), line = code.find("WordAt(line, \"gripprompts\")", fn);
    const size_t tail = code.find("watch |= std::strstr(line, \"watch\")", fn), probe = code.find("        ReadWeaponSelection();"), turn = code.find("gripprompts::OnFrame();");
    const size_t no = std::string::npos;
    Report("g7", "the wiring in src\\skin.cpp",
           fn != no && none != no && text != no && loop != no && line != no && tail != no && probe != no && turn != no && fn < none && none < text && text < loop && loop < line &&
               line < tail && turn > probe && turn - probe < 200,
           "reset with no file %s, the whole text before the lines %s, its line taken before the tail %s, the hooks' turn beside the reader %s", none < text ? "yes" : "NO",
           text < loop ? "yes" : "NO", line < tail ? "yes" : "NO", turn != no && turn > probe && turn - probe < 200 ? "yes" : "NO");
}

}  // namespace

int main(int argc, char** argv) {
    Words();
    Tags();
    Strings();
    QuickTime();
    Boxes();
    Places(argc > 1 ? argv[1] : "build");
    Wiring();
    std::printf("gripprompttest: %d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed;
}
