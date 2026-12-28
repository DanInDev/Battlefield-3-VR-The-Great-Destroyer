// How loud the hands' sounds play (src/handlevels.h), without the game running: the measuring on tones and clicks, every clip of the mod's made here in
// memory from the game's own files (read only; skipped, and said, where they aren't), each against its kind's level and against the loudest of its own
// gun's reloads as the game's files have them, and the words. Nothing is played and nothing written.
//   handlevelstest [--game <Battlefield 3's folder>] [--list]
#include <windows.h>

#include <cstdarg>
#include <cstdio>
#include <map>
#include <memory>

#include "../src/handlevels.h"
#include "../src/soundaddr.h"
#include "../src/soundmake.h"
#include "../src/soundtable.h"
#include "../src/tubelever.h"
#include "../src/xasclip.h"

namespace {

int g_checks = 0, g_failed = 0, g_skipped = 0;
void Check(bool good, const char* format, ...) {
    char text[1200];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    ++g_checks;
    g_failed += !good;
    printf("%s %s\n", good ? "ok  " : "FAIL", text);
}

using handlevels::Level;
constexpr double kPi = 3.14159265358979;
std::vector<int16_t> Tone(double db, double seconds, double hz = 1000.0) {
    std::vector<int16_t> v(static_cast<size_t>(48000 * seconds));
    for (size_t i = 0; i < v.size(); ++i)
        v[i] = static_cast<int16_t>(std::lround(32768.0 * std::pow(10.0, db / 20.0) * std::sin(2.0 * kPi * hz * static_cast<double>(i) / 48000.0)));
    return v;
}
bool Near(double a, double b, double by) { return std::fabs(a - b) <= by; }

void Measuring() {
    const std::vector<int16_t> tone = Tone(-20.0, 0.5);
    Level l = handlevels::Measure(tone.data(), tone.size());
    Check(Near(l.peak, -20.0, 0.1) && Near(l.loudest, -23.01, 0.1), "L1 a tone at -20 dB: its peak %.2f, its loudest 50 ms %.2f (-23.01)", l.peak, l.loudest);
    std::vector<int16_t> two = Tone(-40.0, 0.4), loud = Tone(-12.0, 0.05);
    std::copy(loud.begin(), loud.end(), two.begin() + 9000);
    l = handlevels::Measure(two.data(), two.size());
    Check(Near(l.loudest, -15.01, 0.1) && Near(l.peak, -12.0, 0.1), "L1 50 ms at -12 dB inside a quiet tone: found (%.2f)", l.loudest);
    std::vector<int16_t> click = Tone(-6.0, 0.005);
    l = handlevels::Measure(click.data(), click.size());
    Check(Near(l.loudest, -9.01 - 10.0, 0.1), "L1 a click of 5 ms: its energy over 50 ms (%.2f, -19.01)", l.loudest);
    const std::vector<int16_t> silence(4800, 0);
    const int16_t one = 1000;
    const Level none = handlevels::Measure(nullptr, 0), quiet = handlevels::Measure(silence.data(), silence.size()), single = handlevels::Measure(&one, 1);
    Check(handlevels::LiftDb("lever_an94", none, false) == 0.0 && handlevels::LiftDb("lever_an94", quiet, false) == 0.0, "L1 nothing at all and silence aren't turned up");
    Check(std::isfinite(single.loudest) && handlevels::LiftDb("lever_an94", single, false) <= handlevels::kMostLiftDb, "L1 one sample alone: %.1f dB, turned up %.1f", single.loudest,
          handlevels::LiftDb("lever_an94", single, false));
    const auto target = [](const char* n) { return handlevels::TargetDb(n); };
    Check(target("lever") == -24 && target("lever_m4a1") == -24 && target("mag_in_bolt_mp7") == -24 && target("mag_in_mp7") == -25 && target("belt_lay_pkp") == -26 && target("belt_pkp") == -28 &&
              target("bolt_back_m98b") == -22 && target("open_latch_m320") == -26 && target("shell_land_v3_m1014") == -29 && target("take") == -27 && target("take_m67") == -27,
          "L1 each clip's kind by the longest part its name begins with");
    Check(!std::isfinite(target("rustle_v0")) && !std::isfinite(target("land_dirt_v0_loose")) && !std::isfinite(target("hit_metal_v0_loose")) && !std::isfinite(target("bag_v0_loose")) &&
              !std::isfinite(target("aim_v0")) && !std::isfinite(target("leverage")) && !std::isfinite(target("sleeve_v1")) && !std::isfinite(target("")) && !std::isfinite(target(nullptr)),
          "L1 the cloth, the sights, the landings and names of no kind stay as they are");
    Level dry;
    dry.loudest = -25.4, dry.peak = -11.8;
    Check(handlevels::LiftDb("dry", dry, true) == 7.5 && handlevels::LiftDb("dry_m320", dry, true) == 7.5 && handlevels::LiftDb("dry_m320", dry, false) == 0.0,
          "L1 the empty trigger's click 7.5 dB up while it's played turned down (-25.4 - 9.1 + 7.5 = -27.0), else as it was");
}

void Words() {
    const auto read = [](const char* s, std::string* left = nullptr) {
        std::vector<char> text(s, s + strlen(s) + 1);
        const handlevels::Words w = handlevels::ReadWords(text.data());
        if (left)
            *left = text.data();
        return w;
    };
    std::string left;
    const handlevels::Words none = handlevels::ReadWords(nullptr), zero = read("handsounds 0"), more = read("m416 1\nhandsounds 1.5\nsound bolt", &left), old = read("handsounds 1.0 0");
    Check(none.volume == 1.0f && none.levelled && zero.volume == 0.0f && zero.levelled && more.volume == 1.5f && more.levelled && old.volume == 1.0f && !old.levelled,
          "L4 \"handsounds\": no line, 0, 1.5 and \"1.0 0\"");
    Check(left == "m416 1\nsound bolt", "L4 its line is taken out of the text, the others stay");
    const handlevels::Words word = read("handsounds loud"), wild = read("handsounds 1e30"), minus = read("handsounds -4 1"), nan = read("handsounds nan 0"), bare = read("handsounds"),
                            twice = read("handsounds 0.2\r\nhandsounds 0.7 0\r\n"), other = read("xhandsounds 0.5\nhandsoundsx 0.5\n", &left);
    Check(word.volume == 1.0f && word.levelled && wild.volume == handlevels::kMostVolume && minus.volume == 1.0f && nan.volume == 1.0f && bare.volume == 1.0f && twice.volume == 0.7f && !twice.levelled,
          "L4 nonsense: a word, 1e30, -4, nan, nothing; of two lines the last");
    Check(other.volume == 1.0f && left == "xhandsounds 0.5\nhandsoundsx 0.5\n", "L4 a word that only holds it isn't it");
    const auto volume = [](const std::string& s) { return handlevels::GameVolume(s.data(), s.size()); };
    Check(volume("GstRender.X 1\r\nGstAudio.Volume 0.240000\r\nGstAudio.Y 2\r\n") == 0.24f && volume("GstAudio.Volume 1.000000\n") == 1.0f, "L4 the game's own volume read from its settings");
    Check(volume("") == -1.0f && volume("GstRender.X 1\r\n") == -1.0f && volume("GstAudio.Volume 0.2") == -1.0f && volume("GstAudio.Volume ") == -1.0f && volume("GstAudio.Volume x\n") == -1.0f &&
              volume("NotGstAudio.Volume 0.5\n") == -1.0f && volume("GstAudio.Volume 7\n") == -1.0f && handlevels::GameVolume(nullptr, 0) == -1.0f,
          "L4 absent, cut off, no number, out of range: not read");
    Check(handlevels::GameGain(1.0f) == 1.0f && handlevels::GameGain(0.25f) == 0.25f && handlevels::GameGain(0.0f) == 0.0f && handlevels::GameGain(-1.0f) == 1.0f && handlevels::GameGain(NAN) == 1.0f,
          "L4 the mod's sounds follow it: as loud at 1, a quarter at 0.25, none at 0; not read: as at 1");
}

// L5: the M1014's handle drawn back (src/tubelever.h): the frames in which its sound begins.
void Pull() {
    const auto begins = [](std::initializer_list<std::pair<bool, float>> frames) {
        tubelever::Drawn d;
        std::string out;
        int i = 0;
        for (const auto& [held, mm] : frames) {
            if (d.Frame(held, mm / 1000.0f))
                out += std::to_string(i) + " ";
            ++i;
        }
        return out;
    };
    Check(begins({{false, 0.0f}, {true, 0.0f}, {true, 10.0f}, {true, 25.0f}, {true, 60.0f}, {true, 60.0f}, {false, 60.0f}, {false, 0.0f}}) == "3 ", "L5 the handle drawn: once, as it passes 2 cm");
    Check(begins({{true, 0.0f}, {true, 30.0f}, {true, 5.0f}, {true, 40.0f}, {false, 0.0f}, {true, 0.0f}, {true, 25.0f}}) == "1 6 ", "L5 to and fro in one squeeze: once; taken again: again");
    Check(begins({{true, 0.0f}, {true, 15.0f}, {false, 15.0f}, {false, 0.0f}}).empty(), "L5 not as far as 2 cm: not");
    Check(begins({{false, 62.0f}, {true, 62.0f}, {true, 70.0f}, {true, 72.0f}, {false, 0.0f}, {true, 0.0f}, {true, 22.0f}}) == "6 ", "L5 the bolt held open as the hand takes it, and the tug that lets it go: not");
    Check(begins({{false, 0.0f}, {true, 35.0f}, {true, 60.0f}, {false, 0.0f}}) == "1 ", "L5 a yank, past 2 cm in its first frame: heard");
    Check(begins({{false, 62.0f}, {false, 30.0f}, {false, 0.0f}}).empty(), "L5 the bolt back by itself (a shot, the release): not");
    // The M9's slide (its travel 45.7 mm, held open by its stop at 41): from 8 mm.
    tubelever::Drawn slide;
    const auto at = [&](bool held, float mm) { return slide.Frame(held, mm / 1000.0f, tubelever::kSlideAt); };
    const bool shot = at(false, 0) || at(false, 45) || at(false, 0), short_ = at(true, 0) || at(true, 6) || at(false, 0);
    const bool pulled = !at(true, 0) && at(true, 9) && !at(true, 30) && !at(true, 45.7f) && !at(false, 45.7f), offStop = at(false, 41) || at(true, 41) || at(true, 45.7f) || at(false, 0);
    Check(!shot && !short_ && pulled && !offStop, "L5 the M9's slide: heard once a pull, from 8 mm; not at a shot, a touch of 6 mm, or the tug off its stop");
}

// ---- the game's own ----
struct Cut {
    const soundtable::Row* row;
    Level level;
    double lift, gun = 0.0;
};
// The loudest 50 ms of a whole wave of the game's, at the gain the cuts have.
class Waves {
public:
    explicit Waves(const std::wstring& game) {
        for (const soundaddr::Chunk& c : soundaddr::kChunks) {
            gamefiles::Key k;
            gamefiles::KeyFrom(c.key, k);
            keys_.push_back(k);
        }
        std::sort(keys_.begin(), keys_.end());
        places_.resize(keys_.size());
        for (const wchar_t* data : {L"\\Update\\Patch\\Data", L"\\Data"}) {
            gamefiles::File cat;
            if (cat.Open(game + data + L"\\cas.cat") == 0 && gamefiles::ScanCatalogue(cat, keys_, places_, static_cast<int>(roots_.size()), {}) >= 0)
                roots_.push_back(game + data);
        }
    }
    double Loudest(const std::string& name, int take) {
        const auto [it, isNew] = known_.emplace(name + "#" + std::to_string(take), handlevels::kSilenceDb);
        if (!isNew)
            return it->second;
        for (const soundaddr::Wave& w : soundaddr::kWaves)
            if (name == w.name && take < w.takes) {
                const soundaddr::Take& t = soundaddr::kTakes[w.take + take];
                gamefiles::Key key;
                gamefiles::KeyFrom(soundaddr::kChunks[t.chunk].key, key);
                const size_t at = static_cast<size_t>(std::lower_bound(keys_.begin(), keys_.end(), key) - keys_.begin());
                for (const gamefiles::Place& p : places_[at]) {
                    gamefiles::File cas;
                    std::vector<uint8_t> raw;
                    if (cas.Open(roots_[static_cast<size_t>(p.root)] + L"\\" + gamefiles::CasName(p.cas)) || !gamefiles::ReadStored(cas, p, key, raw, {}).empty())
                        continue;
                    xasclip::Sound s;
                    for (int i = 0; i < t.segments; ++i)
                        xasclip::Segment(raw, soundaddr::kSegments[t.segment + i], s);
                    if (show_)
                        Show(name, take, s);
                    return it->second = handlevels::Measure(s.pcm.data(), s.pcm.size()).loudest - 11.8;
                }
            }
        return it->second;
    }

    // --wave: a wave looked at by numbers, each 10 ms' loudness (dB, at the cuts' gain), to choose where a clip is cut.
    bool show_ = false;

private:
    static void Show(const std::string& name, int take, const xasclip::Sound& s) {
        const std::vector<double> pcm = xasclip::ToMono(s);
        const size_t step = 480;
        printf("%s, take %d: %.2f s\n", name.c_str(), take, static_cast<double>(pcm.size()) / 48000.0);
        for (size_t at = 0; at + step <= pcm.size(); at += step) {
            double sum = 0.0;
            for (size_t i = at; i < at + step; ++i)
                sum += pcm[i] * pcm[i];
            const double db = 10.0 * std::log10(sum / step / (32768.0 * 32768.0) + 1e-10) - 11.8;
            printf("%s%.2f:%.0f", at % (step * 10) ? " " : "\n", static_cast<double>(at) / 48000.0, db);
        }
        printf("\n");
    }
    std::vector<gamefiles::Key> keys_;
    std::vector<std::vector<gamefiles::Place>> places_;
    std::vector<std::wstring> roots_;
    std::map<std::string, double> known_;
};

void Clips(const std::wstring& game, bool list) {
    soundmake::Setup s;
    s.game = game;
    s.mod = L"Z:\\no such folder of the mod's";  // (nothing of it is read or written here)
    s.outputWaitMs = 0;
    s.keep = false;  // (nothing kept, nothing written)
    soundmake::Maker maker;
    maker.Begin(s);
    maker.Wait(300000);
    std::vector<Cut> cuts;
    std::map<std::string, const Cut*> byName;
    for (int i = 0; i < soundtable::Count(); ++i)
        if (const auto pcm = maker.Get(soundtable::At(i).name.c_str())) {
            Cut c{&soundtable::At(i), handlevels::Measure(reinterpret_cast<const int16_t*>(pcm->data()), pcm->size() / 2), 0.0};
            c.gun = maker.Loudest(c.row->name.c_str());
            c.lift = handlevels::LiftDb(c.row->name.c_str(), c.level, true, c.gun);
            cuts.push_back(c);
        }
    for (const Cut& c : cuts)
        byName[c.row->name] = &c;
    Check(static_cast<int>(cuts.size()) == soundtable::Count(), "L2 %zu of %d clips here to be measured", cuts.size(), soundtable::Count());
    bool within = true, peaks = true;
    std::string low;
    int raised = 0;
    for (const Cut& c : cuts) {
        within = within && c.lift >= 0.0 && c.lift <= handlevels::kMostLiftDb;
        peaks = peaks && (c.lift == 0.0 || c.level.peak + c.lift <= handlevels::kPeakDb + 0.01);
        raised += c.lift > 0.05;
        const double after = c.level.loudest + c.lift;
        const std::string part = c.row->part;
        if ((part == "lever" || part == "bolt" || part == "lever_home") && after < std::min(-26.05, c.gun + handlevels::kOverGunDb - 0.05)) {
            char m[96];
            snprintf(m, sizeof(m), " %s (%.1f)", c.row->name.c_str(), after);
            low += m;
        }
        if (list)
            printf("     %-22s %6.1f dB, peak %6.1f, up %4.1f -> %6.1f\n", c.row->name.c_str(), c.level.loudest, c.level.peak, c.lift, after);
    }
    Check(within && peaks, "L2 %d of them turned up, each by 0 to 12 dB, none past -4 dB at its peak", raised);
    // (Short, sharp clips: their peak stops them first. The M249's bolt: 12 dB, the most.)
    Check(low == " bolt_m249 (-26.1)" || low.empty(), "L2 every handle and bolt at -26 dB or more after it (or as loud as its quiet gun's own reloads allow), but:%s", low.empty() ? " none" : low.c_str());
    const auto lift = [&](const char* n) { return byName.count(n) ? byName[n]->lift : -1.0; };
    Check(Near(lift("lever_m4a1"), 9.9, 0.1) && Near(lift("mag_out_ak74"), 10.3, 0.1) && lift("bolt_an94") == 0.0, "L2 the M4A1's handle %+.1f dB (9.9: as loud as its own reload), the AK-74M's magazine out %+.1f (10.3), the AN-94's bolt %+.1f (0)",
          lift("lever_m4a1"), lift("mag_out_ak74"), lift("bolt_an94"));
    // L3: no clip turned up stands above the loudest moment of its own gun's reloads as the game plays them. (A borrowed sound isn't one of its gun's own:
    // counted only where the gun has no other.)
    Waves waves(game);
    std::map<std::string, double> gun, lent;
    const auto group = [](const soundtable::Row& r) { return std::string(r.shape) == "generic" ? r.wave : std::string(r.shape); };
    for (const Cut& c : cuts) {
        double& most = (c.row->borrowed && std::string(c.row->shape) != "generic" ? lent : gun).emplace(group(*c.row), handlevels::kSilenceDb).first->second;
        most = std::max(most, waves.Loudest(c.row->wave, c.row->take));
    }
    gun.insert(lent.begin(), lent.end());  // (those with none of their own)
    std::string above, apart;
    for (const Cut& c : cuts)
        if (!Near(c.gun, gun[group(*c.row)], 0.05))
            apart += " " + c.row->name;
    Check(apart.empty(), "L3 the maker's own measure of each gun's reloads is this test's, read by itself, but:%s", apart.empty() ? " none" : apart.c_str());
    for (const Cut& c : cuts)
        if (c.lift > 0.05 && !handlevels::IsDry(c.row->name.c_str()))
            if (const double over = c.level.loudest + c.lift - gun[group(*c.row)]; over > 0.01) {
                char m[96];
                snprintf(m, sizeof(m), " %s (%.1f, its gun's %.1f)", c.row->name.c_str(), c.level.loudest + c.lift, gun[group(*c.row)]);
                above += m;
            }
    Check(above.empty(), "L3 none turned up is over the loudest 50 ms of its own gun's reloads as the game has them, but:%s", above.empty() ? " none" : above.c_str());
    // ... and the hands' sounds over it as they were cut (none is ever turned down): those the table has at the level of the older recordings of the game they
    // replaced (tools/gamesounds.cpp g_modClips), 1 to 3.4 dB over the common one. Said, and no more of them than these.
    std::string recorded;
    for (const Cut& c : cuts)
        if (std::isfinite(handlevels::TargetDb(c.row->name.c_str())) && c.level.loudest + c.lift - gun[group(*c.row)] > 0.05) {
            recorded += (recorded.empty() ? "" : " ") + c.row->name;
            printf("     %-22s %.1f dB over its own wave's loudest, as it was cut\n", c.row->name.c_str(), c.level.loudest + c.lift - gun[group(*c.row)]);
        }
    Check(recorded == "pistol_slide pistol_mag_in rocket_unlock rocket_out rocket_take rocket_catch rocket_in rocket_lock",
          "L3 over it as they were cut, at the level the game itself was recorded playing them: the train pistol's slide and magazine and the launcher's rocket, no others (%s)", recorded.c_str());
}

std::wstring FindGame() {
    // Steam's and the EA app's usual places; anything else by --game.
    wchar_t path[MAX_PATH];
    DWORD size = sizeof(path);
    for (const wchar_t* key : {L"SOFTWARE\\EA Games\\Battlefield 3", L"SOFTWARE\\WOW6432Node\\EA Games\\Battlefield 3"})
        if (size = sizeof(path); RegGetValueW(HKEY_LOCAL_MACHINE, key, L"Install Dir", RRF_RT_REG_SZ, nullptr, path, &size) == ERROR_SUCCESS) {
            std::wstring w = path;
            while (!w.empty() && w.back() == L'\\')
                w.pop_back();
            if (GetFileAttributesW((w + L"\\Data\\cas.cat").c_str()) != INVALID_FILE_ATTRIBUTES)
                return w;
        }
    for (wchar_t drive = L'C'; drive <= L'Z'; ++drive)
        for (const wchar_t* at : {L":\\Program Files (x86)\\Steam", L":\\SteamLibrary"})
            if (const std::wstring w = std::wstring(1, drive) + at + L"\\steamapps\\common\\Battlefield 3"; GetFileAttributesW((w + L"\\Data\\cas.cat").c_str()) != INVALID_FILE_ATTRIBUTES)
                return w;
    return L"";
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
    std::wstring game;
    bool list = false;
    std::string wave;
    for (int i = 1; i < argc; ++i)
        if (!wcscmp(argv[i], L"--game") && i + 1 < argc)
            game = argv[++i];
        else if (!wcscmp(argv[i], L"--list"))
            list = true;
        else if (!wcscmp(argv[i], L"--wave") && i + 1 < argc)
            for (const wchar_t* c = argv[++i]; *c; ++c)
                wave += static_cast<char>(*c);
    if (game.empty())
        game = FindGame();
    if (!wave.empty()) {
        Waves waves(game);
        waves.show_ = true;
        for (int take = 0; take < 16; ++take)
            waves.Loudest("sound/weapons/handheld/" + wave, take);
        return 0;
    }
    Measuring();
    Words();
    Pull();
    if (game.empty()) {
        ++g_skipped;
        printf("SKIP L2 L3: Battlefield 3's own files weren't found (--game <folder>)\n");
    } else {
        Clips(game, list);
    }
    printf("%d checks, %d failed, %d skipped\n", g_checks, g_failed, g_skipped);
    return g_failed ? 1 : 0;
}
