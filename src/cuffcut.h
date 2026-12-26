#pragma once

// The open handcuff's piece (cuffpart.h) cut from the player's own copy of the game by the mod itself, on a thread of its own (cuffrun.cpp), the way its sounds
// are made (gamefiles.h): no other program is started. Where its four parts lie: each one's key in the game's catalogue (cas.cat: the SHA-1 of its bytes), the
// same in both missions' lists (Levels/SP_New_York and SP_Finale, read 2026-12-22): the chunk of handcuff_object_mesh, and those of the three textures its steel
// wears. Bytes that aren't a key's own are never used, so nothing of them is asked again but their lengths and what Relay asks.

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

#include "cuffpart.h"
#include "gamefiles.h"

namespace cuffcut {

// The mesh's chunk: its vertices (its colour's 853 of 48 bytes, then its depth's 603 of 16), then its indices (its colour's first).
constexpr uint32_t kDepthVertices = 603, kDepthStride = 16, kIndicesAt = cuffpart::kVertices * cuffpart::kStride + kDepthVertices * kDepthStride;
constexpr int kChunks = 4;
inline constexpr const char* kKeys[kChunks] = {"a55cd6a08b82f5f3d12d9ebe13955cb7a5b1a313",   // characters/arms/arms1p_black_bare/handcuff_object_mesh
                                               "ccbb33fdff9c7cb9a815c50d54bfea4d1c2177fe",   // .../textures/handcuff_d
                                               "e44685d130e0745cb79f5c74f6433d4be3e3c67e",   // .../textures/handcuff_s
                                               "7b188be5d5a13d391f85075fb98543c55b2b5881"};  // .../textures/handcuff_n
inline constexpr const char* kSaid[kChunks] = {"its mesh", "its colour", "its shine", "its normals"};

// One chunk unpacked, from the first place that has it whole. "" or why not.
inline std::string Chunk(const std::vector<std::wstring>& folders, const std::vector<gamefiles::Place>& places, const gamefiles::Key& key, std::vector<uint8_t>& out,
                         const gamefiles::Pace& pace) {
    std::string last = "this copy of the game doesn't have it under the key the mod knows";
    for (const gamefiles::Place& p : places) {
        gamefiles::File cas;
        std::vector<uint8_t> raw;
        if (p.cas < 1 || p.cas > gamefiles::limits::kCasNumber)
            last = "the game's catalogue names archive " + std::to_string(p.cas);
        else if (const DWORD e = cas.Open(folders[static_cast<size_t>(p.root)] + L"\\" + gamefiles::CasName(p.cas)))
            last = "the game's archive " + std::to_string(p.cas) + " can't be opened (error " + std::to_string(e) + ")";
        else if (std::string no = gamefiles::ReadStored(cas, p, key, raw, pace); !no.empty())
            last = "in the game's archive " + std::to_string(p.cas) + ": " + no;
        else if (no = gamefiles::Unblock(raw, out); !no.empty())
            last = "in the game's archive " + std::to_string(p.cas) + ": " + no;
        else
            return "";
    }
    return last;
}

// The whole piece from the game's folder (bf3.exe's). "" or why not.
inline std::string Cut(const std::wstring& game, cuffpart::Piece& piece, const gamefiles::Pace& pace = {}) {
    std::vector<gamefiles::Key> wanted(kChunks), keys;
    for (int i = 0; i < kChunks; ++i)
        if (!gamefiles::KeyFrom(kKeys[i], wanted[static_cast<size_t>(i)]))
            return "its keys aren't keys";
    keys = wanted;
    std::sort(keys.begin(), keys.end());
    std::vector<std::vector<gamefiles::Place>> places(kChunks);
    std::vector<std::wstring> folders;
    for (const wchar_t* data : {L"\\Update\\Patch\\Data", L"\\Data"}) {
        gamefiles::File catalogue;
        if (!catalogue.Open(game + data + L"\\cas.cat") && gamefiles::ScanCatalogue(catalogue, keys, places, static_cast<int>(folders.size()), pace) >= 0)
            folders.push_back(game + data);
    }
    if (folders.empty())
        return "the game's own files aren't in its folder (no Data\\cas.cat that can be read)";
    cuffpart::Piece made;
    for (int i = 0; i < kChunks; ++i) {
        const gamefiles::Key& key = wanted[static_cast<size_t>(i)];
        std::vector<uint8_t> bytes;
        std::string no = Chunk(folders, places[static_cast<size_t>(std::lower_bound(keys.begin(), keys.end(), key) - keys.begin())], key, bytes, pace);
        const size_t least = i ? cuffpart::kBlobBytes[cuffpart::kBlobColour + i - 1] : size_t(kIndicesAt) + cuffpart::kBlobBytes[cuffpart::kBlobIndices];
        if (no.empty() && bytes.size() < least)
            no = std::to_string(bytes.size()) + " bytes, not " + std::to_string(least);
        if (no.empty() && !i) {
            const std::vector<uint8_t> vertices(bytes.begin(), bytes.begin() + cuffpart::kVertices * cuffpart::kStride);
            std::vector<uint8_t>& indices = made.blob[cuffpart::kBlobIndices];
            indices.assign(bytes.begin() + kIndicesAt, bytes.begin() + static_cast<std::ptrdiff_t>(least));
            cuffpart::Relay(vertices, indices, cuffpart::kStride, made.blob[cuffpart::kBlobVertices], no);
        } else if (no.empty()) {
            bytes.resize(least);
            made.blob[cuffpart::kBlobColour + i - 1] = std::move(bytes);
        }
        if (!no.empty())
            return std::string(kSaid[i]) + ": " + no;
    }
    piece = std::move(made);
    return "";
}

}  // namespace cuffcut
