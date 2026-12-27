#pragma once
// VR back by itself after its session was lost (weapon.txt "relink 1", playerfix.h). Until now a lost link was the end of VR for that run: the runtime
// says the session or the instance is going (Virtual Desktop's link dropped, SteamVR closed or crashed), the mod steps back, and only a new start of the
// game brings the picture back. With the word on, the old session is taken down (xr_runtime.cpp) and the usual try every 5 s goes on, as at the start.
//   - Lost (the loss events, or a call's "lost" with no event): taken down kDropMs after it.
//   - Asked to quit (SteamVR closing, or "quit" in its dashboard): taken down alike, but tried again only once SteamVR has been gone and is back.
//     Its server is told by its process: one that restarts itself between two looks is another one then, and counts as gone and back.
//   - On SteamVR no try is made while its server isn't running: asking its runtime for an instance starts SteamVR, which a player who closed it doesn't want.
//   - A session that is lost again within kQuickMs of coming back, kQuickMost times running: left alone for the rest of the run, as before.
// Pure: tools/playerfixtest.cpp checks it.

#include <cstdint>

namespace relink {

constexpr uint64_t kDropMs = 2000, kQuickMs = 30000, kQuitWaitMs = 10000, kLookMs = 2500;
constexpr int kQuickMost = 3;

enum class How { kNone, kLost, kQuit };
struct State {
    How how = How::kNone;
    uint64_t at = 0;       // when it was lost
    bool dropped = false;  // the old session taken down
    bool serverGone = false;
    bool noted = false;       // SteamVR's server looked at right after the loss (Note)
    uint32_t serverWas = 0;   // ... the process it was then (0: none)
    uint64_t backAt = 0;   // when it last came back
    int quick = 0;
    bool gaveUp = false;
};

// The session lost now. False: already known.
inline bool Lost(State& s, How how, uint64_t now) {
    if (s.how != How::kNone)
        return false;
    s.how = how;
    s.at = now;
    s.dropped = s.serverGone = s.noted = false;
    s.quick = s.backAt && now - s.backAt < kQuickMs ? s.quick + 1 : 0;
    s.gaveUp = s.quick >= kQuickMost;
    return true;
}

// SteamVR's server as it runs right after the loss: its process, 0 none.
inline void Note(State& s, uint32_t server) {
    s.noted = true;
    s.serverWas = server;
}

enum class Do { kNothing, kDrop, kWait, kTry };
// What to do this frame. needsServer: the runtime is SteamVR's; server: its process, 0 none (looked at every kLookMs, only while asked about: NeedsLook).
inline bool NeedsLook(const State& s, bool needsServer) { return s.how != How::kNone && s.dropped && !s.gaveUp && needsServer; }
inline Do Step(State& s, uint64_t now, bool needsServer, uint32_t server) {
    if (s.how == How::kNone || s.gaveUp)
        return Do::kNothing;
    if (!s.dropped)
        return now - s.at >= kDropMs ? Do::kDrop : Do::kWait;
    if (needsServer) {
        s.serverGone = s.serverGone || !server || (s.noted && server != s.serverWas);
        return server && (s.how == How::kLost || s.serverGone) ? Do::kTry : Do::kWait;
    }
    return s.how == How::kLost || now - s.at >= kQuitWaitMs ? Do::kTry : Do::kWait;
}
inline void Dropped(State& s) { s.dropped = true; }
// A session made again.
inline void Back(State& s, uint64_t now) {
    s.how = How::kNone;
    s.dropped = s.serverGone = false;
    s.backAt = now;
}

}  // namespace relink
