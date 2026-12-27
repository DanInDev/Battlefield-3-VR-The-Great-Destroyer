#pragma once

// src/soundaddr.h written by gamesounds --addresses <file> (included by tools/gamesounds.cpp alone, after its readers): where in the game's archives the
// waves lie that the mod cuts its sounds from, so that the mod finds them on a player's PC by one look through the game's catalogue, no bundle and no
// asset read. For every wave of the table and every other wave of a gun worked by hand (by its name: IsHandling), so that a new gun's cuts need nothing
// written anew: its takes, each take's segments' places in its chunk, and each chunk's key (the SHA-1 of its bytes) and size. And the pieces of the
// game's meshes the mod draws itself (src/ownmag.h): the MeshSet's key and its chunk's. Names, hashes and numbers: nothing of the game's own content.

namespace soundaddrwrite {

static bool IsHandling(const std::string& n) {
    const bool place = n.rfind("sound/weapons/", 0) == 0 || n.rfind("sound/m98b", 0) == 0 || holds(n, "clothes") || holds(n, "maoism") || holds(n, "dropat");
    if (!place) return false;
    for (const char* w : {"reload", "bolt", "pump", "deploy", "remove_safety", "handling/", "shellcasing", "clothing/", "special_objects/", "generic_materials/", "_drop", "rooftop_dropat"})
        if (holds(n, w)) return true;
    return false;
}

static int Write(const fs::path& to) {
    std::set<std::string> table;
    const auto want = [&](const Cut& c) {
        const std::string w = c.wave;
        table.insert(lower(w.rfind("sound/", 0) == 0 ? w : "sound/weapons/handheld/" + w));
    };
    for (const Cut& c : g_cuts) want(c);
    for (const Cut& c : g_modClips) want(c);
    std::map<std::string, const ParsedFile*> waves;
    for (const ParsedFile& pf : g_files) {
        const std::string name = lower(pf.ref->name);
        if (!pf.waves.empty() && !pf.waves[0].variations.empty() && (table.count(name) || IsHandling(name))) waves.emplace(name, &pf);
    }
    std::string chunks, takes, names;
    std::vector<u32> segments;
    std::map<Sha, u32> chunkAt;
    size_t takeCount = 0, waveCount = 0, left = 0;
    char m[256];
    for (const auto& [name, pf] : waves) {
        const Wave& w = pf->waves[0];
        // (The wave whole, or not in it at all.)
        std::vector<const std::pair<const Sha, CatEntry>*> at;
        for (const WaveVariation& v : w.variations) {
            const auto ck = v.chunkIndex < w.chunks.size() ? g_chunks.find(w.chunks[v.chunkIndex].id) : g_chunks.end();
            const auto cat = ck != g_chunks.end() && ck->second.sb.empty() ? g_cat.find(ck->second.sha) : g_cat.end();
            if (cat == g_cat.end() || v.segments.empty() || v.segments.size() > 16) break;
            at.push_back(&*cat);
        }
        if (at.size() != w.variations.size()) {
            printf("--addresses: %s left out: a take of it isn't in the archives by a key%s\n", name.c_str(), table.count(name) ? " (IN THE TABLE)" : "");
            continue;
        }
        std::string mine;
        for (size_t i = 0; i < at.size(); ++i) {
            const auto [known, isNew] = chunkAt.emplace(at[i]->first, u32(chunkAt.size()));
            if (isNew) {
                sprintf_s(m, "    {\"%s\", %u},\n", hexOf(at[i]->first.b, 20).c_str(), at[i]->second.size);
                chunks += m;
            }
            const std::vector<WaveSegment>& s = w.variations[i].segments;
            sprintf_s(m, "%s{%u, %zu, %zu},", i ? " " : "    ", known->second, segments.size(), s.size());
            mine += m;
            for (const WaveSegment& x : s) segments.push_back(x.samplesOffset);
        }
        takes += mine + "\n";
        sprintf_s(m, "    {\"%s\", %zu, %zu},\n", name.c_str(), takeCount, w.variations.size());
        names += m;
        takeCount += w.variations.size();
        ++waveCount;
        table.erase(name);
    }
    for (const std::string& name : table) printf("--addresses: %s of the table has no address\n", name.c_str());
    std::string pieces;
    for (const ownmag::Part* part : ownmag::kParts) {
        const auto res = g_res.find(lower(part->mesh));
        const auto cat = res != g_res.end() && res->second.hasSha ? g_cat.find(res->second.sha) : g_cat.end();
        std::vector<u8> raw, set;
        if (cat == g_cat.end() || !readRaw(cat->second, cat->second.size, raw)) { printf("--addresses: no mesh %s\n", part->mesh); ++left; continue; }
        payloadOf(raw, set, size_t(16) << 20);
        const size_t lod = set.size() >= 0x38 ? le32(set.data() + 0x30) : 0;
        Guid id;
        if (lod && lod + 0x64 <= set.size()) memcpy(id.b, set.data() + lod + 0x54, 16);
        const auto ck = g_chunks.find(id);
        const auto chunk = ck != g_chunks.end() ? g_cat.find(ck->second.sha) : g_cat.end();
        if (chunk == g_cat.end()) { printf("--addresses: no chunk of %s\n", part->mesh); ++left; continue; }
        pieces += std::string("    {\"") + part->name + "\", \"" + hexOf(cat->first.b, 20) + "\", \"" + hexOf(chunk->first.b, 20) + "\"},\n";
    }
    std::string text =
        "#pragma once\n\n"
        "// Written by gamesounds --addresses (tools/soundaddrwrite.h): not changed by hand. Where the waves of the guns worked by hand lie in the game's\n"
        "// archives: each wave's takes, each take's chunk and its segments' places in it, each chunk's key in the game's catalogue (cas.cat: the SHA-1 of its\n"
        "// bytes) and its size; and the pieces of the game's meshes the mod draws itself (src/ownmag.h). Read by src/soundmake.cpp. A cut whose wave isn't here\n"
        "// (tools/soundsinsidetest.cpp says so): build gamesounds and run, from the project's folder,\n"
        "//   build\\gamesounds.exe --addresses src\\soundaddr.h\n\n"
        "#include <cstdint>\n\nnamespace soundaddr {\n\n"
        "struct Chunk {\n    const char* key;\n    uint32_t size;\n};\n"
        "struct Take {\n    uint16_t chunk, segment, segments;  // its segments' places: kSegments from segment on\n};\n"
        "struct Wave {\n    const char* name;\n    uint16_t take, takes;\n};\n"
        "struct Piece {\n    const char* name;\n    const char* set;    // its MeshSet's key\n    const char* chunk;  // its vertices' and indices'\n};\n\n";
    sprintf_s(m, "// %zu waves, %zu takes, %zu chunks.\n", waveCount, takeCount, chunkAt.size());
    text += m;
    text += "inline constexpr Chunk kChunks[] = {\n" + chunks + "};\n\n";
    text += "inline constexpr uint32_t kSegments[] = {";
    for (size_t i = 0; i < segments.size(); ++i) { sprintf_s(m, "%s%u,", i % 24 ? " " : "\n    ", segments[i]); text += m; }
    text += "\n};\n\n// {chunk, its first segment, how many}, a wave a line, in kWaves' order.\ninline constexpr Take kTakes[] = {\n" + takes + "};\n\n";
    text += "// By name (sorted): {name, its first take, how many}.\ninline constexpr Wave kWaves[] = {\n" + names + "};\n\n";
    text += "inline constexpr Piece kPieces[] = {\n" + pieces + "};\n\n}  // namespace soundaddr\n";
    std::ofstream o(to, std::ios::binary);
    o.write(text.data(), std::streamsize(text.size()));
    if (!o.good()) { printf("--addresses: %s can't be written\n", shown(to).c_str()); return 4; }
    printf("--addresses: %zu waves, %zu takes, %zu chunks, %zu segments (%zu bytes) in %s\n", waveCount, takeCount, chunkAt.size(), segments.size(), text.size(), shown(to).c_str());
    return table.empty() && !left ? 0 : 2;
}

}  // namespace soundaddrwrite
