// The launcher's update download (update.h): WinHTTP and Windows' own SHA-256.
#include "launcher/update.h"

#include <windows.h>
#include <bcrypt.h>
#include <winhttp.h>

#pragma comment(lib, "bcrypt.lib")
#pragma comment(lib, "winhttp.lib")

namespace update {

bool Get(const std::string& url, size_t most, std::string& body, std::string& why) {
    body.clear();
    const std::wstring wide(url.begin(), url.end());  // (our own constants and GitHub's ASCII links)
    URL_COMPONENTS parts{sizeof(parts)};
    wchar_t host[256]{}, path[2048]{};
    parts.lpszHostName = host, parts.dwHostNameLength = 256, parts.lpszUrlPath = path, parts.dwUrlPathLength = 2048;
    if (!WinHttpCrackUrl(wide.c_str(), 0, 0, &parts) || parts.nScheme != INTERNET_SCHEME_HTTPS) {
        why = "not an https address";
        return false;
    }
    bool whole = false;
    const HINTERNET session = WinHttpOpen(L"bf3vr-launcher", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    const HINTERNET connection = session ? WinHttpConnect(session, host, parts.nPort, 0) : nullptr;
    const HINTERNET request = connection ? WinHttpOpenRequest(connection, L"GET", path, nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                                              WINHTTP_FLAG_SECURE)
                                         : nullptr;
    if (request)
        WinHttpSetTimeouts(request, 5000, 5000, 10000, 15000);
    if (request && WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) && WinHttpReceiveResponse(request, nullptr)) {
        DWORD status = 0, size = sizeof(status);
        WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status, &size,
                            WINHTTP_NO_HEADER_INDEX);
        if (status != 200) {
            why = "GitHub answered " + std::to_string(status);
        } else {
            for (;;) {
                DWORD available = 0, read = 0;
                if (!WinHttpQueryDataAvailable(request, &available)) {
                    why = "the download broke off";
                    break;
                }
                if (!available) {
                    whole = true;
                    break;
                }
                if (body.size() + available > most) {
                    why = "the answer is too large";
                    break;
                }
                const size_t at = body.size();
                body.resize(at + available);
                const BOOL ok = WinHttpReadData(request, body.data() + at, available, &read);
                body.resize(at + (ok ? read : 0));
                if (!ok || !read) {
                    why = "the download broke off";
                    break;
                }
            }
        }
    } else {
        why = "GitHub couldn't be reached";
    }
    for (const HINTERNET handle : {request, connection, session})
        if (handle)
            WinHttpCloseHandle(handle);
    return whole;
}

std::string Sha256(const std::string& bytes) {
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0)
        return "";
    unsigned char hash[32]{};
    BCRYPT_HASH_HANDLE run = nullptr;
    const bool ok = BCryptCreateHash(algorithm, &run, nullptr, 0, nullptr, 0, 0) == 0 &&
                    BCryptHashData(run, reinterpret_cast<unsigned char*>(const_cast<char*>(bytes.data())), static_cast<ULONG>(bytes.size()), 0) == 0 &&
                    BCryptFinishHash(run, hash, sizeof(hash), 0) == 0;
    if (run)
        BCryptDestroyHash(run);
    BCryptCloseAlgorithmProvider(algorithm, 0);
    std::string hex;
    for (const unsigned char b : hash)
        hex += "0123456789abcdef"[b >> 4], hex += "0123456789abcdef"[b & 15];
    return ok ? hex : "";
}

}  // namespace update
