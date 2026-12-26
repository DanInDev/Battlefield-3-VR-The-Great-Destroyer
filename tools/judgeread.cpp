// Reads what the solid world's judge wrote (weapon.txt "solidjudge", src/solidjudge.h): build\solidjudge\<date>_<time>.bin. A table by what was wrong, with which thing in the hands, at
// what, where in the level, the worst first, with the times (the log's clock and a film's), so the pictures can be found.
// Usage: judgeread <file.bin> [-top n] [-from hh:mm:ss] [-to hh:mm:ss] [-kind in|gap|leap|lag|tremble|on/off] [-of gun|left|right] [-things] [-pictures] [-csv]
//   -top n      so many places (30)
//   -from -to   only what was between those times
//   -of         the gun alone, or one hand (the free hand's own table)
//   -things     by thing alone, wherever it is
//   -pictures   every picture with something wrong, one a line
//   -all        ... and those with nothing (the drawn and the wanted place, what presses)
//   -csv        with commas, for a spreadsheet

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "../src/solidjudge.h"

namespace {

using namespace solidjudge;

double TimeOf(const char* text) {
    double h = 0.0, m = 0.0, s = 0.0;
    const int n = std::sscanf(text, "%lf:%lf:%lf", &h, &m, &s);
    return n >= 2 ? h * 3600.0 + m * 60.0 + (n > 2 ? s : 0.0) : -1.0;
}
std::string At(double when) {
    char c[16];
    Clock(when, c);
    return c;
}
double D(float v) { return static_cast<double>(v); }
std::string Much(int kind, float much) {
    char t[32];
    if (kind == kShook)
        std::snprintf(t, sizeof(t), "%.0f turns", D(much));
    else
        std::snprintf(t, sizeof(t), "%.1f mm", D(much) * 1000.0);
    return t;
}

}  // namespace

int main(int argc, char** argv) {
    const char* path = nullptr;
    int top = 30, only = -1, of = -1;
    double from = -1.0, to = -1.0;
    bool csv = false, pictures = false, all = false, things = false;
    for (int i = 1; i < argc; ++i) {
        const auto next = [&] { return i + 1 < argc ? argv[++i] : ""; };
        if (!std::strcmp(argv[i], "-top"))
            top = std::atoi(next());
        else if (!std::strcmp(argv[i], "-from"))
            from = TimeOf(next());
        else if (!std::strcmp(argv[i], "-to"))
            to = TimeOf(next());
        else if (!std::strcmp(argv[i], "-kind")) {
            const char* k = next();
            for (int j = 0; j < kKinds; ++j)
                if (!std::strcmp(k, KindText(j)))
                    only = j;
        } else if (!std::strcmp(argv[i], "-of")) {
            const char* k = next();
            of = !std::strcmp(k, "gun") ? kGun : !std::strcmp(k, "left") ? kLeft : !std::strcmp(k, "right") ? kRight : -1;
        } else if (!std::strcmp(argv[i], "-csv"))
            csv = true;
        else if (!std::strcmp(argv[i], "-pictures"))
            pictures = true;
        else if (!std::strcmp(argv[i], "-all"))
            pictures = all = true;
        else if (!std::strcmp(argv[i], "-things"))
            things = true;
        else
            path = argv[i];
    }
    if (!path) {
        std::printf("judgeread <file.bin> [-top n] [-from hh:mm:ss] [-to hh:mm:ss] [-kind in|gap|leap|lag|tremble|on/off] [-of gun|left|right] [-things] [-pictures] [-all] [-csv]\n");
        return 1;
    }
    FILE* f = nullptr;
    if (fopen_s(&f, path, "rb") || !f) {
        std::printf("%s can't be opened\n", path);
        return 1;
    }
    FileHead head;
    if (std::fread(&head, sizeof(head), 1, f) != 1 || head.magic != kMagic || head.record != sizeof(Record)) {
        std::printf("%s isn't one of the judge's files, or another build's (its pictures of %u bytes, these of %u)\n", path, head.record, static_cast<unsigned>(sizeof(Record)));
        std::fclose(f);
        return 1;
    }
    std::vector<std::string> names{"-"};
    auto sum = std::make_unique<Sum>();
    double first = 0.0, last = 0.0;
    float most = 0.0f, micros = 0.0f;
    int asked = 0;
    Chunk c;
    std::vector<char> body;
    if (csv && pictures)
        std::printf("time,picture,kind,thing,part,much,at_what,x,y,z\n");
    while (std::fread(&c, sizeof(c), 1, f) == 1 && c.size < (1u << 20)) {
        body.resize(c.size);
        if (c.size && std::fread(body.data(), 1, c.size, f) != c.size)
            break;  // (cut off as the game went: what's before it counts)
        if (c.tag == 'N') {
            if (names.size() <= c.name)
                names.resize(c.name + 1u);
            names[c.name].assign(body.data(), body.size());
            continue;
        }
        if (c.tag != 'P' || c.size != sizeof(Record))
            continue;
        Record r;
        std::memcpy(&r, body.data(), sizeof(r));
        if ((from >= 0.0 && r.when < from) || (to >= 0.0 && r.when > to))
            continue;
        first = first > 0.0 ? first : r.when, last = r.when;
        most = std::fmax(most, r.micros), micros += r.micros, asked += r.rays > 0;
        Fault faults[kThings * kKinds];
        int n = FaultsOf(r, faults), kept = 0;
        Seen seen[kThings];
        SeenOf(r, seen);
        if (of >= 0)
            for (int t = 0; t < kThings; ++t)
                seen[t] = t == of ? seen[t] : Seen{};
        for (int i = 0; i < n; ++i)
            if ((only < 0 || faults[i].kind == only) && (of < 0 || faults[i].thing == of))
                faults[kept++] = faults[i];
        n = kept;
        if (pictures) {
            for (int i = 0; i < n; ++i) {
                const Fault& q = faults[i];
                const char* name = q.name < names.size() ? names[q.name].c_str() : "?";
                if (csv)
                    std::printf("%s,%u,%s,%s,%s,%.4f,%s,%.3f,%.3f,%.3f\n", At(q.when).c_str(), r.serial, KindText(q.kind), ThingText(q.thing), q.kind == kSank || q.kind == kGapped ? PartText(q.part) : "",
                                D(q.much), name, D(q.at[0]), D(q.at[1]), D(q.at[2]));
                else
                    std::printf("%s %7u  %-7s %-14s %9s  %s%s%s  at %.2f %.2f %.2f\n", At(q.when).c_str(), r.serial, KindText(q.kind), ThingText(q.thing), Much(q.kind, q.much).c_str(), name,
                                q.kind == kSank ? ", its " : "", q.kind == kSank ? PartText(q.part) : "", D(q.at[0]), D(q.at[1]), D(q.at[2]));
            }
            for (int t = 0; t < kThings && all; ++t)
                if (const RecordOf& q = r.of[t]; q.have)
                    std::printf("%s %7u    %-14s off %.1f mm, stepped %.1f, in %.1f (%s), wanted %.1f in %s, air %.1f, %s; %.0f us\n", At(r.when).c_str(), r.serial, ThingText(t), D(q.off) * 1000.0,
                                D(q.step) * 1000.0, D(q.depth) * 1000.0, PartText(q.part), D(q.deep) * 1000.0, q.pressed < names.size() ? names[q.pressed].c_str() : "?", D(q.gap) * 1000.0,
                                q.free ? "the way free" : "", D(r.micros));
        }
        if (things)
            for (int i = 0; i < n; ++i)
                faults[i].at[0] = faults[i].at[1] = faults[i].at[2] = 0.0f;
        sum->Picture(faults, n, D(r.dt), seen);
    }
    std::fclose(f);
    if (pictures && csv)
        return 0;
    sum->Sort();
    if (csv) {
        std::printf("kind,thing,at_what,part,worst,pictures,first,worst_at,last,x,y,z\n");
    } else {
        std::printf("%s: \"solidjudge %d\", %s to %s: %.0f s, %d pictures kept; in %d, gap %d, leap %d, lag %d, tremble %d, on or off the gun %d; rays %.0f us a picture it looked at, %.0f at the most\n", path, head.level,
                    At(first).c_str(), At(last).c_str(), last - first, sum->pictures, sum->kinds[kSank], sum->kinds[kGapped], sum->kinds[kLeapt], sum->kinds[kLagged], sum->kinds[kShook], sum->kinds[kOnOff],
                    D(asked ? micros / static_cast<float>(asked) : 0.0f), D(most));
        char shares[700];
        sum->Shares(shares, sizeof(shares));
        std::printf("%s\n", shares);
        std::printf("%-8s %-14s %-34s %-22s %10s %8s  %-12s %-12s %-12s %s\n", "what", "of", "at", "its", "worst", "pictures", "from", "worst at", "to", "place");
    }
    for (int k = 0; k < sum->places && k < top; ++k) {
        const PlaceOf& p = sum->place[k];
        const char* name = p.name < names.size() ? names[p.name].c_str() : "?";
        const char* part = p.kind == kSank || p.kind == kGapped ? PartText(p.part) : "-";
        std::printf(csv ? "%s,%s,%s,%s,%s,%d,%s,%s,%s,%.2f,%.2f,%.2f\n" : "%-8s %-14s %-34s %-22.22s %10s %8d  %-12s %-12s %-12s %.2f %.2f %.2f\n", KindText(p.kind), ThingText(p.thing), name, part,
                    Much(p.kind, p.worst).c_str(), p.pictures, At(p.first).c_str(), At(p.when).c_str(), At(p.last).c_str(), D(p.at[0]), D(p.at[1]), D(p.at[2]));
    }
    if (sum->lost)
        std::printf("(%d more, no room for their places)\n", sum->lost);
    return 0;
}
