#include "soundtable.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace {

// (The table alone: everything else of the tool is left out by this word.)
#define GAMESOUNDS_TABLE
#include "../tools/gamesounds.cpp"
#undef GAMESOUNDS_TABLE

std::string Name(const Cut& c) {
    return std::string(c.shape) == "generic" ? std::string(c.part) : std::string(c.part) + "_" + c.shape;
}
// (The tool's cutNamed: the last of g_cuts by that name, else the first of g_modClips.)
const Cut* Named(const std::string& name) {
    const Cut* cut = nullptr;
    for (const Cut& c : g_cuts)
        if (Name(c) == name)
            cut = &c;
    for (const Cut& c : g_modClips)
        if (!cut && Name(c) == name)
            cut = &c;
    return cut;
}

struct Table {
    std::vector<soundtable::Row> rows;
    std::vector<int> byName;
    Table() {
        const auto add = [&](const Cut& c) {
            const std::string name = Name(c);
            for (const soundtable::Row& r : rows)
                if (r.name == name)
                    return;
            const Cut& cut = *Named(name);
            soundtable::Row r;
            r.part = cut.part, r.shape = cut.shape, r.name = name;
            r.wave = std::string(cut.wave).rfind("sound/", 0) == 0 ? std::string(cut.wave) : "sound/weapons/handheld/" + std::string(cut.wave);
            for (char& ch : r.wave)
                if (ch >= 'A' && ch <= 'Z')
                    ch = static_cast<char>(ch + 32);
            r.from = cut.from, r.to = cut.to, r.pitch = cut.pitch, r.take = cut.variation;
            r.gainDb = std::isnan(cut.gain) ? kFinalGainDb : cut.gain;
            r.borrowed = std::string(cut.sure) == "BORROWED";
            rows.push_back(std::move(r));
        };
        for (const Cut& c : g_cuts)
            add(c);
        for (const Cut& c : g_modClips)
            add(c);
        for (int i = 0; i < static_cast<int>(rows.size()); ++i)
            byName.push_back(i);
        std::sort(byName.begin(), byName.end(), [&](int a, int b) { return rows[static_cast<size_t>(a)].name < rows[static_cast<size_t>(b)].name; });
        (void)g_alternatives, (void)kFadeInMs, (void)kFadeOutMs;  // (the tool's own)
    }
};
const Table& The() {
    static const Table table;
    return table;
}

}  // namespace

namespace soundtable {

int Count() { return static_cast<int>(The().rows.size()); }
const Row& At(int i) { return The().rows[static_cast<size_t>(i)]; }
int Find(const char* name) {
    if (!name || !*name)
        return -1;
    const Table& t = The();
    const auto it = std::lower_bound(t.byName.begin(), t.byName.end(), name, [&](int row, const char* n) { return t.rows[static_cast<size_t>(row)].name.compare(n) < 0; });
    return it != t.byName.end() && t.rows[static_cast<size_t>(*it)].name == name ? *it : -1;
}

}  // namespace soundtable
