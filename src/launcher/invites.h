#pragma once
// The launcher's "Invited" servers (docs/LAUNCHER.md): each invite link a player pasted, kept for the next time with Windows' per-user encryption
// (DPAPI, CryptProtectData): the file holds no password, GUID or name in plain text, and only this Windows user on this PC can read it back
// (SAFETY.md 3: a passworded server's join link is a secret). Never in bf3vr.ini, never shown again (serverlist::Shown), never logged.
// %LOCALAPPDATA%\bf3vr\invites.dat by default; tools/launcherlisttest.cpp round-trips a scratch file.

#include <string>
#include <vector>

#include "serverlist.h"

namespace invites {

struct Invite {
    std::string name;        // what the player called it (or the GUID's first 8 digits)
    serverlist::Link link;   // its password included
    // Its last-known state (docs/LAUNCHER.md phase 6, option A): the directory's line the last time it listed this server, and when (Unix
    // seconds; 0 never seen). Shown while the directory doesn't list it, so an invite says where it was and how long ago, not just "not seen".
    serverlist::Server last;
    long long seen = 0;
};

// The default file: %LOCALAPPDATA%\bf3vr\invites.dat (its folder made on Save).
std::wstring DefaultPath();

// The invites in path; an empty list when there is no file. false, with why, when it can't be read or isn't this user's (copied from another
// account or PC: DPAPI refuses), or broken.
bool Load(const std::wstring& path, std::vector<Invite>& out, std::string* why = nullptr);

// The list written to path, encrypted for this Windows user, replacing what was there (through a temporary file: a crash never leaves half).
bool Save(const std::wstring& path, const std::vector<Invite>& list, std::string* why = nullptr);

// Added or, for a GUID already there, replaced (the host may have changed the password); the list's order kept, a new one last. A replaced
// invite keeps its last-known state when the new one has none.
void Put(std::vector<Invite>& list, const Invite& invite);

// Each invite the directory lists now takes its line as the last-known state, seen at now. True when something worth saving changed: the
// line itself, or the time by more than kSeenStep (so a refresh every 15 s doesn't rewrite the file each time).
constexpr long long kSeenStep = 600;
bool Remember(std::vector<Invite>& list, const std::vector<serverlist::Server>& listed, long long now);

}  // namespace invites
