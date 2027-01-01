#include "invites.h"

#include <windows.h>
#include <dpapi.h>
#include <shlobj.h>

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

#pragma comment(lib, "crypt32.lib")
#pragma comment(lib, "shell32.lib")

namespace invites {
namespace {

// What DPAPI encrypts: a version line, then one line a server, its fields tab-separated: guid, password, name; from version 2 then its
// last-known state: seen, map, mode, players, max, vr, bots, version. (A tab or line break in a name is made a space: Put's input comes from a
// text box.) Version 1 files (name last) are still read; the next Save writes version 2.
constexpr char kHead[] = "bf3vr-invites 2\n";
constexpr char kHead1[] = "bf3vr-invites 1\n";

std::vector<std::string> Fields(const std::string& line) {
    std::vector<std::string> out;
    size_t at = 0;
    for (;;) {
        const size_t tab = line.find('\t', at);
        out.push_back(line.substr(at, tab == std::string::npos ? std::string::npos : tab - at));
        if (tab == std::string::npos)
            return out;
        at = tab + 1;
    }
}

long long Number(const std::string& s) { return s.empty() ? 0 : std::strtoll(s.c_str(), nullptr, 10); }
constexpr wchar_t kEntropy[] = L"bf3vr launcher invites";  // (ties the blob to this use: another program's DPAPI blob isn't read as ours)

std::string Clean(std::string s) {
    for (char& c : s)
        if (c == '\t' || c == '\n' || c == '\r')
            c = ' ';
    return s;
}

DATA_BLOB Entropy() {
    DATA_BLOB e;
    e.pbData = reinterpret_cast<BYTE*>(const_cast<wchar_t*>(kEntropy));
    e.cbData = sizeof(kEntropy);
    return e;
}

}  // namespace

std::wstring DefaultPath() {
    PWSTR local = nullptr;
    std::wstring path;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &local)))
        path = std::wstring(local) + L"\\bf3vr\\invites.dat";
    CoTaskMemFree(local);
    return path;
}

bool Load(const std::wstring& path, std::vector<Invite>& out, std::string* why) {
    out.clear();
    std::ifstream file(path, std::ios::binary);
    if (!file)
        return true;  // (none yet)
    std::string bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    if (bytes.empty())
        return true;
    DATA_BLOB in{static_cast<DWORD>(bytes.size()), reinterpret_cast<BYTE*>(bytes.data())}, plain{};
    DATA_BLOB entropy = Entropy();
    if (!CryptUnprotectData(&in, nullptr, &entropy, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &plain)) {
        if (why)
            *why = "the invites file can't be read by this Windows user (made by another account or PC?)";
        return false;
    }
    std::string text(reinterpret_cast<char*>(plain.pbData), plain.cbData);
    SecureZeroMemory(plain.pbData, plain.cbData);
    LocalFree(plain.pbData);
    const bool v2 = text.rfind(kHead, 0) == 0, v1 = !v2 && text.rfind(kHead1, 0) == 0;
    bool ok = v1 || v2;
    for (size_t at = ok ? sizeof(kHead) - 1 : text.size(); ok && at < text.size();) {
        const size_t end = text.find('\n', at);
        std::string line = text.substr(at, end == std::string::npos ? std::string::npos : end - at);
        at = end == std::string::npos ? text.size() : end + 1;
        if (line.empty())
            continue;
        const size_t t1 = line.find('\t'), t2 = t1 == std::string::npos ? t1 : line.find('\t', t1 + 1);
        Invite v;
        if (t2 == std::string::npos || !serverlist::ReadLink("vu://join/" + line.substr(0, t1) + (t2 > t1 + 1 ? "/" + line.substr(t1 + 1, t2 - t1 - 1) : ""), v.link)) {
            // (a password no link can carry, kept by a launcher before 2027-01-01: join.ps1 never took it. That one left out, the others read)
            serverlist::Link id;
            const bool odd = t2 != std::string::npos && serverlist::ReadLink("vu://join/" + line.substr(0, t1), id);
            SecureZeroMemory(line.data(), line.size());
            if (odd)
                continue;
            ok = false;
            break;
        }
        const std::string rest = line.substr(t2 + 1);  // (no password in it)
        SecureZeroMemory(line.data(), line.size());
        if (v1) {
            v.name = rest;
        } else {
            const std::vector<std::string> f = Fields(rest);  // name, seen, map, mode, players, max, vr, bots, version
            v.name = f[0];
            if (f.size() >= 9) {
                v.seen = Number(f[1]);
                v.last.guid = v.link.guid, v.last.name = f[0], v.last.map = f[2], v.last.mode = f[3], v.last.version = f[8], v.last.join = "invite";
                v.last.players = static_cast<int>(Number(f[4])), v.last.max = static_cast<int>(Number(f[5]));
                v.last.vr = static_cast<int>(Number(f[6])), v.last.bots = static_cast<int>(Number(f[7]));
            }
        }
        out.push_back(v);
    }
    SecureZeroMemory(text.data(), text.size());
    if (!ok) {
        out.clear();
        if (why)
            *why = "the invites file is broken";
    }
    return ok;
}

bool Save(const std::wstring& path, const std::vector<Invite>& list, std::string* why) {
    std::string text = kHead;
    for (const Invite& v : list)
        text += v.link.guid + "\t" + Clean(v.link.password) + "\t" + Clean(v.name) + "\t" + std::to_string(v.seen) + "\t" + Clean(v.last.map) + "\t" +
                Clean(v.last.mode) + "\t" + std::to_string(v.last.players) + "\t" + std::to_string(v.last.max) + "\t" + std::to_string(v.last.vr) + "\t" +
                std::to_string(v.last.bots) + "\t" + Clean(v.last.version) + "\n";
    DATA_BLOB in{static_cast<DWORD>(text.size()), reinterpret_cast<BYTE*>(text.data())}, sealed{};
    DATA_BLOB entropy = Entropy();
    const BOOL protectedOk = CryptProtectData(&in, L"BF3 VR invites", &entropy, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &sealed);
    SecureZeroMemory(text.data(), text.size());
    if (!protectedOk) {
        if (why)
            *why = "Windows couldn't encrypt the invites";
        return false;
    }
    const size_t slash = path.find_last_of(L"\\/");
    if (slash != std::wstring::npos)
        SHCreateDirectoryExW(nullptr, path.substr(0, slash).c_str(), nullptr);
    const std::wstring temp = path + L".new";
    bool ok = false;
    {
        std::ofstream file(temp, std::ios::binary | std::ios::trunc);
        ok = file && file.write(reinterpret_cast<const char*>(sealed.pbData), sealed.cbData).good();
    }
    LocalFree(sealed.pbData);
    ok = ok && MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
    if (!ok) {
        DeleteFileW(temp.c_str());
        if (why)
            *why = "the invites file couldn't be written";
    }
    return ok;
}

void Put(std::vector<Invite>& list, const Invite& invite) {
    for (Invite& v : list) {
        if (v.link.guid == invite.link.guid) {
            const serverlist::Server last = v.last;
            const long long seen = v.seen;
            v = invite;
            if (v.seen == 0)
                v.last = last, v.seen = seen;
            return;
        }
    }
    list.push_back(invite);
}

bool Remember(std::vector<Invite>& list, const std::vector<serverlist::Server>& listed, long long now) {
    bool changed = false;
    for (Invite& v : list) {
        for (const serverlist::Server& s : listed) {
            if (s.guid != v.link.guid)
                continue;
            const serverlist::Server& o = v.last;
            const bool same = o.map == s.map && o.mode == s.mode && o.version == s.version && o.players == s.players && o.max == s.max &&
                              o.vr == s.vr && o.bots == s.bots;
            if (same && now - v.seen < kSeenStep)
                continue;  // (seen stays as saved: bumping it each refresh would keep it under the step forever)
            changed = true;
            v.last = s;
            v.last.age = 0;
            v.seen = now;
        }
    }
    return changed;
}

}  // namespace invites
