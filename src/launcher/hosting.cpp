// The launcher's RCON session and login hash (hosting.h): Winsock on 127.0.0.1 and MD5 through Windows CNG. Called off the window's thread.

#include "launcher/hosting.h"

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <bcrypt.h>

#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "bcrypt.lib")

namespace hosting {

std::string RandomPassword() {
    constexpr std::string_view kLetters = "abcdefghjkmnpqrstuvwxyzABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    std::string out;
    while (out.size() < 14) {
        unsigned char byte = 0;
        if (BCryptGenRandom(nullptr, &byte, 1, BCRYPT_USE_SYSTEM_PREFERRED_RNG) < 0)
            return {};
        if (byte < 256 / kLetters.size() * kLetters.size())
            out.push_back(kLetters[byte % kLetters.size()]);
    }
    return out;
}

std::string LoginHash(const std::string& saltHex, const std::string& password) {
    if (saltHex.size() % 2)
        return {};
    std::string bytes;
    for (size_t i = 0; i < saltHex.size(); i += 2) {
        const auto nibble = [](char c) {
            return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
        };
        const int hi = nibble(saltHex[i]), lo = nibble(saltHex[i + 1]);
        if (hi < 0 || lo < 0)
            return {};
        bytes.push_back(static_cast<char>(hi * 16 + lo));
    }
    bytes += password;
    unsigned char digest[16]{};
    const NTSTATUS status = BCryptHash(BCRYPT_MD5_ALG_HANDLE, nullptr, 0, reinterpret_cast<PUCHAR>(bytes.data()), static_cast<ULONG>(bytes.size()),
                                       digest, sizeof(digest));
    SecureZeroMemory(bytes.data(), bytes.size());
    if (status < 0)
        return {};
    static const char kHex[] = "0123456789ABCDEF";
    std::string out;
    for (unsigned char b : digest)
        out += kHex[b >> 4], out += kHex[b & 15];
    return out;
}

namespace {

struct Socket {
    SOCKET s = INVALID_SOCKET;
    ~Socket() {
        if (s != INVALID_SOCKET)
            closesocket(s);
    }
};

bool SendAll(SOCKET s, const std::string& data) {
    for (size_t at = 0; at < data.size();) {
        const int sent = send(s, data.data() + at, static_cast<int>(data.size() - at), 0);
        if (sent <= 0)
            return false;
        at += static_cast<size_t>(sent);
    }
    return true;
}

// The next packet: false when the connection closed, timed out or sent something that isn't RCON.
bool Receive(SOCKET s, std::string& pending, uint32_t& header, std::vector<std::string>& words) {
    for (;;) {
        size_t used = 0;
        switch (DecodePacket(pending, header, words, used)) {
        case Decoded::kPacket: pending.erase(0, used); return true;
        case Decoded::kBroken: return false;
        case Decoded::kNeedMore: break;
        }
        char chunk[4096];
        const int got = recv(s, chunk, sizeof(chunk), 0);
        if (got <= 0)
            return false;
        pending.append(chunk, static_cast<size_t>(got));
    }
}

}  // namespace

Answers Query(unsigned short port, const std::string& password, const std::vector<std::vector<std::string>>& commands, unsigned timeoutMs) {
    Answers result;
    WSADATA wsa{};
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        result.why = "Windows sockets didn't start";
        return result;
    }
    {
        Socket sock;
        sock.s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        sockaddr_in to{};
        to.sin_family = AF_INET, to.sin_port = htons(port);
        to.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        const DWORD timeout = timeoutMs;
        setsockopt(sock.s, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
        setsockopt(sock.s, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
        if (sock.s == INVALID_SOCKET || connect(sock.s, reinterpret_cast<const sockaddr*>(&to), sizeof(to)) != 0) {
            result.why = "no server answers RCON on 127.0.0.1:" + std::to_string(port);
        } else {
            result.listening = true;
            std::string pending;
            uint32_t sequence = 0;
            // One command and its answer; the server's own events (a player joined ...) acknowledged on the way.
            const auto ask = [&](const std::vector<std::string>& words, std::vector<std::string>& answer) {
                ++sequence;
                if (!SendAll(sock.s, EncodePacket(sequence & kSequence, words)))
                    return false;
                for (;;) {
                    uint32_t header = 0;
                    if (!Receive(sock.s, pending, header, answer))
                        return false;
                    if ((header & kFromServer) && !(header & kResponse)) {
                        if (!SendAll(sock.s, EncodePacket(header | kResponse, {"OK"})))
                            return false;
                        continue;
                    }
                    if ((header & kResponse) && (header & kSequence) == (sequence & kSequence))
                        return true;
                }
            };
            std::vector<std::string> salt, login;
            if (!ask({"login.hashed"}, salt) || salt.size() < 2 || salt[0] != "OK") {
                result.why = "the server took the connection but didn't answer the login (still loading?)";
            } else if (const std::string hash = LoginHash(salt[1], password); hash.empty() || !ask({"login.hashed", hash}, login) || login.empty() ||
                                                                              login[0] != "OK") {
                result.why = "RCON refused the login (admin.password in Startup.txt isn't the running server's?)";
            } else {
                result.ok = true;
                for (const auto& command : commands) {
                    std::vector<std::string> answer;
                    if (!ask(command, answer)) {
                        result.ok = false, result.why = "the server stopped answering";
                        break;
                    }
                    result.words.push_back(std::move(answer));
                }
            }
        }
    }
    WSACleanup();
    return result;
}

}  // namespace hosting
