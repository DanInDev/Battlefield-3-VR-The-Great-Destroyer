// The game's packets held back on their way out, so a server on this PC answers as late as one far away (issue #154). Beside the DLL: netdelay.txt, one
// number, the milliseconds each packet waits; read four times a second, no file or 0: sent at once. Only this process's own UDP, only when asked for; the
// bench alone (the runtime is never shipped). In simxr.cpp, in its unnamed namespace.
//
// Both ways of sending are taken (sendto and WSASendTo). One the caller waits on (an overlapped one) goes to a socket of our own that nobody reads, so it is
// finished as ever, and a copy goes to the true place later. In order; a packet never overtakes the one before it.
namespace netdelay {
struct Packet {
    double due;
    SOCKET socket;
    sockaddr_storage to;
    int toLength;
    std::vector<char> bytes;
};
std::mutex g_mutex;
std::deque<Packet> g_packets;
std::atomic<int> g_ms{0};
std::atomic<uint64_t> g_held{0};
SOCKET g_sink = INVALID_SOCKET;
sockaddr_in g_sinkAt{};
using SendToFn = int(WSAAPI*)(SOCKET, const char*, int, int, const sockaddr*, int);
using WsaSendToFn = int(WSAAPI*)(SOCKET, LPWSABUF, DWORD, LPDWORD, DWORD, const sockaddr*, int, LPWSAOVERLAPPED, LPWSAOVERLAPPED_COMPLETION_ROUTINE);
SendToFn g_sendTo = nullptr;
WsaSendToFn g_wsaSendTo = nullptr;

double Ms() { return static_cast<double>(Now()) / 1e6; }

// Whether this packet waits: datagrams to an IPv4 or IPv6 place, while a delay is on, or while earlier ones still wait.
bool Waits(SOCKET s, const sockaddr* to, int toLength) {
    if (!to || toLength <= 0 || toLength > static_cast<int>(sizeof(sockaddr_storage)))
        return false;
    int type = 0, size = sizeof(type);
    if (getsockopt(s, SOL_SOCKET, SO_TYPE, reinterpret_cast<char*>(&type), &size) != 0 || type != SOCK_DGRAM)
        return false;
    if (g_ms.load(std::memory_order_relaxed) > 0)
        return true;
    std::lock_guard lock(g_mutex);
    return !g_packets.empty();
}
void Hold(SOCKET s, std::vector<char> bytes, const sockaddr* to, int toLength) {
    Packet p{0, s, {}, toLength, std::move(bytes)};
    std::memcpy(&p.to, to, toLength);
    std::lock_guard lock(g_mutex);
    p.due = Ms() + g_ms.load(std::memory_order_relaxed);
    if (!g_packets.empty() && p.due < g_packets.back().due)
        p.due = g_packets.back().due;
    g_packets.push_back(std::move(p));
    g_held.fetch_add(1, std::memory_order_relaxed);
}

int WSAAPI SendTo(SOCKET s, const char* data, int length, int flags, const sockaddr* to, int toLength) {
    if (!data || length < 0 || !Waits(s, to, toLength))
        return g_sendTo(s, data, length, flags, to, toLength);
    Hold(s, std::vector<char>(data, data + length), to, toLength);
    return length;
}
int WSAAPI WsaSendTo(SOCKET s, LPWSABUF buffers, DWORD count, LPDWORD sent, DWORD flags, const sockaddr* to, int toLength, LPWSAOVERLAPPED overlapped,
                     LPWSAOVERLAPPED_COMPLETION_ROUTINE done) {
    if (!buffers || !Waits(s, to, toLength) || (overlapped && to->sa_family != AF_INET))
        return g_wsaSendTo(s, buffers, count, sent, flags, to, toLength, overlapped, done);
    std::vector<char> bytes;
    for (DWORD i = 0; i < count; ++i)
        bytes.insert(bytes.end(), buffers[i].buf, buffers[i].buf + buffers[i].len);
    const DWORD length = static_cast<DWORD>(bytes.size());
    Hold(s, std::move(bytes), to, toLength);
    if (overlapped)
        return g_wsaSendTo(s, buffers, count, sent, flags, reinterpret_cast<const sockaddr*>(&g_sinkAt), sizeof(g_sinkAt), overlapped, done);
    if (sent)
        *sent = length;
    return 0;
}

bool Hook() {
    WSADATA data;
    HMODULE ws = LoadLibraryW(L"ws2_32.dll");
    if (!ws || WSAStartup(MAKEWORD(2, 2), &data) != 0)
        return false;
    g_sink = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    g_sinkAt.sin_family = AF_INET;
    g_sinkAt.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    int size = sizeof(g_sinkAt);
    if (g_sink == INVALID_SOCKET || bind(g_sink, reinterpret_cast<sockaddr*>(&g_sinkAt), sizeof(g_sinkAt)) != 0 ||
        getsockname(g_sink, reinterpret_cast<sockaddr*>(&g_sinkAt), &size) != 0)
        return false;
    const MH_STATUS up = MH_Initialize();
    void* a = reinterpret_cast<void*>(GetProcAddress(ws, "sendto"));
    void* b = reinterpret_cast<void*>(GetProcAddress(ws, "WSASendTo"));
    return (up == MH_OK || up == MH_ERROR_ALREADY_INITIALIZED) && a && b &&
           MH_CreateHook(a, reinterpret_cast<void*>(&SendTo), reinterpret_cast<void**>(&g_sendTo)) == MH_OK &&
           MH_CreateHook(b, reinterpret_cast<void*>(&WsaSendTo), reinterpret_cast<void**>(&g_wsaSendTo)) == MH_OK && MH_EnableHook(a) == MH_OK &&
           MH_EnableHook(b) == MH_OK;
}

// The packets sent when due, the file read now and then. For the process's life.
void Run() {
    timeBeginPeriod(1);
    double readAt = 0;
    bool hooked = false, failed = false;
    for (;;) {
        const double now = Ms();
        if (now >= readAt) {
            readAt = now + 250;
            int ms = 0;
            if (std::ifstream file{Beside(L"netdelay.txt")}; !(file >> ms) || ms < 0 || ms > 2000)
                ms = 0;
            if (ms && !hooked && !failed) {
                hooked = Hook();
                failed = !hooked;
                if (failed)
                    Say("network delay: the game's sending couldn't be taken: none");
            }
            if (hooked && g_ms.exchange(ms) != ms)
                Say("network delay: each packet waits %d ms on its way out (%llu held so far)", ms, static_cast<unsigned long long>(g_held.load()));
        }
        for (;;) {
            Packet p;
            {
                std::lock_guard lock(g_mutex);
                if (g_packets.empty() || g_packets.front().due > now)
                    break;
                p = std::move(g_packets.front());
                g_packets.pop_front();
            }
            g_sendTo(p.socket, p.bytes.data(), static_cast<int>(p.bytes.size()), 0, reinterpret_cast<const sockaddr*>(&p.to), p.toLength);
        }
        Sleep(hooked ? 1 : 100);
    }
}
void Start() {
    static std::once_flag s_once;
    std::call_once(s_once, [] { std::thread(Run).detach(); });
}
}  // namespace netdelay
