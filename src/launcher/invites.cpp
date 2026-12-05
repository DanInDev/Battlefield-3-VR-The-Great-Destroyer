#include "invites.h"

#include <windows.h>
#include <dpapi.h>
#include <shlobj.h>

#include <cstdio>
#include <fstream>
#include <iterator>

#pragma comment(lib, "crypt32.lib")
#pragma comment(lib, "shell32.lib")

namespace invites {
namespace {

// What DPAPI encrypts: a version line, then one line a server, its fields tab-separated: guid, password, name. (A tab or line break in a name
// is made a space: Put's input comes from a text box.)
constexpr char kHead[] = "bf3vr-invites 1\n";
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
    bool ok = text.rfind(kHead, 0) == 0;
    for (size_t at = ok ? sizeof(kHead) - 1 : text.size(); ok && at < text.size();) {
        const size_t end = text.find('\n', at);
        const std::string line = text.substr(at, end == std::string::npos ? std::string::npos : end - at);
        at = end == std::string::npos ? text.size() : end + 1;
        if (line.empty())
            continue;
        const size_t t1 = line.find('\t'), t2 = t1 == std::string::npos ? t1 : line.find('\t', t1 + 1);
        Invite v;
        if (t2 == std::string::npos || !serverlist::ReadLink("vu://join/" + line.substr(0, t1) + (t2 > t1 + 1 ? "/" + line.substr(t1 + 1, t2 - t1 - 1) : ""), v.link)) {
            ok = false;
            break;
        }
        v.name = line.substr(t2 + 1);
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
        text += v.link.guid + "\t" + Clean(v.link.password) + "\t" + Clean(v.name) + "\n";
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
            v = invite;
            return;
        }
    }
    list.push_back(invite);
}

}  // namespace invites
