#pragma once

// A request as the pose bridge reads it from the client Lua (posebridge.cpp): room for its longest line, and a line cut short never parsed.
// The longest tells the people (server/mods/bfvr-sync/ext/Client/worldmarks.lua tellPeople: 40 of them at most), and VU's HTTP call sends each comma as
// "%2C": about 35 characters a person. In 1 KB it was cut at 28 of them: the last one's place read short, and the connection closed with the rest unread,
// which can lose the answer ("brow") too. Header only: tools/worldmarkstest.cpp runs it without the game.

#include <cstddef>
#include <cstring>

namespace bridgeline {

inline constexpr size_t kMost = 4096;  // the line and its headers, with the 0 after them

// Nothing more fits and the first line hasn't ended: its tail is missing.
inline bool Cut(const char* request, size_t got) {
    return got + 1 >= kMost && !std::strstr(request, "\r\n");
}

}  // namespace bridgeline
