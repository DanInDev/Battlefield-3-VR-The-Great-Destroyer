#pragma once

// The game's own data files read by the mod itself (src/soundmake.cpp; until 2026-12-22 a program of its own did it, gamesounds.exe, which a player's
// virus scanner could take away): its catalogue (cas.cat: which bytes of which cas_NN.cas belong to a key, the key the SHA-1 of those bytes), the bytes
// themselves, and a payload's blocks unpacked. The same readings as tools/gamesounds.cpp's, made for a player's PC and for the game's own process:
//   - only wanted keys are looked for (a sorted list), the catalogue read through in pieces, no list of its 114 790 entries kept
//   - every length is asked as "so many bytes are left", never a pointer past a buffer's end; every buffer has a limit (limits); nothing is thrown out
//   - bytes whose SHA-1 isn't their key are never looked at further
// Windows' files, none of the game's memory. tools/soundsinsidetest.cpp runs it on made-up folders, ten thousand damaged ones among them.

#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace gamefiles {

namespace limits {
constexpr uint32_t kStored = 1u << 20;         // one chunk's bytes in the archive (the largest the mod wants: 205 548)
constexpr uint32_t kUnpacked = 4u << 20;       // ... unpacked
constexpr uint32_t kCasNumber = 99;            // cas_01.cas to cas_99.cas
constexpr size_t kPlaces = 8;                  // the places kept for one key (the patch's, the base game's, the expansions')
constexpr uint64_t kCatalogue = 256ull << 20;  // a catalogue's bytes (the base game's: 3.7 MB)
constexpr uint32_t kPiece = 1u << 16;          // read at a time
}  // namespace limits

struct Key {
    uint8_t b[20]{};
    bool operator==(const Key& o) const { return std::memcmp(b, o.b, 20) == 0; }
    bool operator<(const Key& o) const { return std::memcmp(b, o.b, 20) < 0; }
};
// A key from its 40 hex digits; false when it isn't one.
inline bool KeyFrom(const char* hex, Key& key) {
    key = Key{};
    for (int i = 0; i < 40; ++i) {
        const char c = hex ? hex[i] : 0;
        const int v = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
        if (v < 0)
            return false;
        key.b[i / 2] = static_cast<uint8_t>(key.b[i / 2] << 4 | v);
    }
    return hex[40] == 0;
}

inline uint32_t Le32(const uint8_t* p) { return p[0] | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24); }
inline uint32_t Be32(const uint8_t* p) { return p[3] | (uint32_t(p[2]) << 8) | (uint32_t(p[1]) << 16) | (uint32_t(p[0]) << 24); }
inline uint32_t Be16(const uint8_t* p) { return p[1] | (uint32_t(p[0]) << 8); }

// ---------------------------------------------------------------------------------------------------------------- SHA-1
inline Key Sha1(const uint8_t* data, size_t size) {
    uint32_t h[5] = {0x67452301u, 0xEFCDAB89u, 0x98BADCFEu, 0x10325476u, 0xC3D2E1F0u};
    const auto roll = [](uint32_t v, int n) { return v << n | v >> (32 - n); };
    const auto block = [&](const uint8_t* p) {
        uint32_t w[80];
        for (int i = 0; i < 16; ++i)
            w[i] = Be32(p + i * 4);
        for (int i = 16; i < 80; ++i)
            w[i] = roll(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
        for (int i = 0; i < 80; ++i) {
            const uint32_t f = i < 20 ? (b & c) | (~b & d) : i < 40 ? b ^ c ^ d : i < 60 ? (b & c) | (b & d) | (c & d) : b ^ c ^ d;
            const uint32_t k = i < 20 ? 0x5A827999u : i < 40 ? 0x6ED9EBA1u : i < 60 ? 0x8F1BBCDCu : 0xCA62C1D6u;
            const uint32_t t = roll(a, 5) + f + e + k + w[i];
            e = d, d = c, c = roll(b, 30), b = a, a = t;
        }
        h[0] += a, h[1] += b, h[2] += c, h[3] += d, h[4] += e;
    };
    size_t at = 0;
    for (; size - at >= 64; at += 64)
        block(data + at);
    uint8_t tail[128] = {};
    const size_t left = size - at;
    if (left)
        std::memcpy(tail, data + at, left);
    tail[left] = 0x80;
    const size_t end = left + 9 <= 64 ? 64 : 128;
    const uint64_t bits = uint64_t(size) * 8;
    for (int i = 0; i < 8; ++i)
        tail[end - 1 - i] = static_cast<uint8_t>(bits >> (8 * i));
    block(tail);
    if (end == 128)
        block(tail + 64);
    Key key;
    for (int i = 0; i < 5; ++i)
        for (int k = 0; k < 4; ++k)
            key.b[i * 4 + k] = static_cast<uint8_t>(h[i] >> (24 - 8 * k));
    return key;
}

// --------------------------------------------------------------------------------------------------------------- files
// What the readings go by: asked before each piece and told after it (the maker's: a low disk priority while nothing is waited for, and its count of
// bytes; a test's: how slow the disk is).
struct Pace {
    bool (*low)(void*) = nullptr;                   // whether the next piece may wait for the disk's other work
    void (*read)(void*, uint32_t bytes) = nullptr;  // so many bytes were read
    void* context = nullptr;
};
class File {
public:
    File() = default;
    File(const File&) = delete;
    File& operator=(const File&) = delete;
    ~File() { Close(); }
    // 0, or Windows' error.
    DWORD Open(const std::wstring& path) {
        Close();
        handle_ = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (handle_ == INVALID_HANDLE_VALUE)
            return GetLastError();
        LARGE_INTEGER size{};
        size_ = GetFileSizeEx(handle_, &size) && size.QuadPart > 0 ? static_cast<uint64_t>(size.QuadPart) : 0;
        low_ = false;
        return 0;
    }
    void Close() {
        if (handle_ != INVALID_HANDLE_VALUE)
            CloseHandle(handle_);
        handle_ = INVALID_HANDLE_VALUE;
        size_ = 0;
    }
    bool IsOpen() const { return handle_ != INVALID_HANDLE_VALUE; }
    uint64_t Size() const { return size_; }
    // So many bytes from there, in pieces; how many were read (fewer: the file ends, or Windows refused).
    size_t Read(uint64_t offset, uint8_t* to, size_t size, const Pace& pace) {
        size_t got = 0;
        while (got < size) {
            if (pace.low)
                Low(pace.low(pace.context));
            LARGE_INTEGER at;
            at.QuadPart = static_cast<LONGLONG>(offset + got);
            const DWORD want = static_cast<DWORD>(std::min<size_t>(size - got, limits::kPiece));
            DWORD n = 0;
            if (!SetFilePointerEx(handle_, at, nullptr, FILE_BEGIN) || !ReadFile(handle_, to + got, want, &n, nullptr) || !n)
                break;
            got += n;
            if (pace.read)
                pace.read(pace.context, n);
        }
        return got;
    }

private:
    // The disk's priority for this handle's next readings (a hint: Windows needn't take it; its struct on 8 bytes, or 32-bit Windows refuses it).
    void Low(bool low) {
        if (low == low_)
            return;
        low_ = low;
        alignas(8) FILE_IO_PRIORITY_HINT_INFO hint{};
        hint.PriorityHint = low ? IoPriorityHintLow : IoPriorityHintNormal;
        SetFileInformationByHandle(handle_, FileIoPriorityHintInfo, &hint, sizeof(hint));
    }
    HANDLE handle_ = INVALID_HANDLE_VALUE;
    uint64_t size_ = 0;
    bool low_ = false;
};

// ----------------------------------------------------------------------------------------------------------- the catalogue
struct Place {
    uint32_t cas = 0, offset = 0, size = 0;
    int root = 0;  // the catalogue that named it: its cas files stand beside it
};
// A catalogue's lines are 32 bytes: the key, then offset, size and the cas file's number, after 16 bytes of head. It may be lightly scrambled: 0x22C bytes
// more before it, whose bytes from 0x128 on are a 257-byte table. Each wanted key's (sorted) places are added to its own list. How many lines were read;
// -1: it isn't a catalogue.
inline long long ScanCatalogue(File& file, const std::vector<Key>& wanted, std::vector<std::vector<Place>>& found, int root, const Pace& pace) {
    static const char kHead[] = "NyanNyanNyanNyan";
    constexpr size_t kScrambled = 0x22C, kTable = 0x128;
    uint8_t head[kScrambled] = {};
    const uint64_t size = std::min(file.Size(), limits::kCatalogue);
    const size_t gotHead = file.Read(0, head, static_cast<size_t>(std::min<uint64_t>(size, kScrambled)), pace);
    const bool scrambled = gotHead == kScrambled && head[0] == 0x00 && head[1] == 0xD1 && head[2] == 0xCE && head[3] <= 0x01;
    std::vector<uint8_t> piece(limits::kPiece);
    uint8_t line[32];
    size_t inLine = 0;
    uint64_t at = 0;  // in the catalogue's own bytes
    long long lines = 0;
    bool headed = false;
    for (uint64_t from = scrambled ? kScrambled : 0; from < size;) {
        const size_t want = static_cast<size_t>(std::min<uint64_t>(piece.size(), size - from));
        const size_t got = file.Read(from, piece.data(), want, pace);
        for (size_t i = 0; i < got; ++i, ++at) {
            const uint8_t c = scrambled ? static_cast<uint8_t>(piece[i] ^ head[kTable + static_cast<size_t>(at % 257)] ^ 0x7B) : piece[i];
            if (at < 16) {
                if (c != static_cast<uint8_t>(kHead[at]))
                    return -1;
                headed = at == 15;
                continue;
            }
            line[inLine++] = c;
            if (inLine < sizeof(line))
                continue;
            inLine = 0;
            ++lines;
            Key key;
            std::memcpy(key.b, line, 20);
            const auto it = std::lower_bound(wanted.begin(), wanted.end(), key);
            if (it == wanted.end() || !(*it == key))
                continue;
            std::vector<Place>& places = found[static_cast<size_t>(it - wanted.begin())];
            if (places.size() < limits::kPlaces)
                places.push_back({Le32(line + 28), Le32(line + 20), Le32(line + 24), root});
        }
        from += got;
        if (got < want)
            break;
    }
    return headed ? lines : -1;
}

// The cas file's name beside its catalogue.
inline std::wstring CasName(uint32_t number) {
    wchar_t name[32];
    swprintf_s(name, L"cas_%02u.cas", number);
    return name;
}

// A key's bytes from one of its places: "" when they're its own (their SHA-1), else why not. check false: the SHA-1 not asked (a test's damaged bytes: what
// comes after must stand them alone).
inline std::string ReadStored(File& cas, const Place& place, const Key& key, std::vector<uint8_t>& out, const Pace& pace, bool check = true) {
    out.clear();
    if (!place.size || place.size > limits::kStored)
        return "its size there is " + std::to_string(place.size) + " bytes";
    if (uint64_t(place.offset) + place.size > cas.Size())
        return "it would end past the file's end";
    out.resize(place.size);
    const size_t got = cas.Read(place.offset, out.data(), out.size(), pace);
    if (got != out.size()) {
        out.clear();
        return "only " + std::to_string(got) + " of its " + std::to_string(place.size) + " bytes can be read";
    }
    if (check && !(Sha1(out.data(), out.size()) == key)) {
        out.clear();
        return "its bytes there are damaged";
    }
    return "";
}

// ------------------------------------------------------------------------------------------------------------- unpacking
// A plain DEFLATE reader (tools/gamesounds.cpp's, its tables in the object). Input that ends early ends it quietly with what came out so far; anything
// it can't be is false.
class Inflater {
public:
    Inflater(const uint8_t* in, size_t size, std::vector<uint8_t>& out, size_t limit) : in_(in), size_(size), out_(out), limit_(limit) {}
    bool Run() {
        for (;;) {
            const int last = Bits(1), type = Bits(2);
            if (ended_)
                return true;
            if (type == 0) {
                buffer_ = 0, count_ = 0;
                if (size_ - at_ < 4)
                    return true;
                const size_t length = size_t(in_[at_]) | (size_t(in_[at_ + 1]) << 8);
                at_ += 4;
                for (size_t i = 0; i < length; ++i) {
                    if (at_ >= size_ || out_.size() >= limit_)
                        return true;
                    out_.push_back(in_[at_++]);
                }
            } else if (type == 1) {
                short l[320];
                int s = 0;
                for (; s < 144; ++s)
                    l[s] = 8;
                for (; s < 256; ++s)
                    l[s] = 9;
                for (; s < 280; ++s)
                    l[s] = 7;
                for (; s < 288; ++s)
                    l[s] = 8;
                Build(literals_, l, 288);
                for (s = 0; s < 30; ++s)
                    l[s] = 5;
                Build(distances_, l, 30);
                if (!Codes())
                    return ended_ || full_;
            } else if (type == 2) {
                static const short order[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
                const int nlen = Bits(5) + 257, ndist = Bits(5) + 1, ncode = Bits(4) + 4;
                short l[320] = {}, all[320] = {};
                for (int i = 0; i < ncode; ++i)
                    l[order[i]] = static_cast<short>(Bits(3));
                if (ended_)
                    return true;
                if (!Build(lengths_, l, 19))
                    return false;
                for (int i = 0; i < nlen + ndist;) {
                    const int symbol = Decode(lengths_);
                    if (symbol < 0)
                        return ended_;
                    if (symbol < 16) {
                        all[i++] = static_cast<short>(symbol);
                        continue;
                    }
                    int previous = 0, repeat = 0;
                    if (symbol == 16) {
                        if (!i)
                            return false;
                        previous = all[i - 1];
                        repeat = 3 + Bits(2);
                    } else {
                        repeat = symbol == 17 ? 3 + Bits(3) : 11 + Bits(7);
                    }
                    if (ended_)
                        return true;
                    if (i + repeat > nlen + ndist)
                        return false;
                    while (repeat--)
                        all[i++] = static_cast<short>(previous);
                }
                if (!Build(literals_, all, nlen) || !Build(distances_, all + nlen, ndist))
                    return false;
                if (!Codes())
                    return ended_ || full_;
            } else {
                return false;
            }
            if (last)
                return true;
        }
    }

private:
    struct Huffman {
        short count[16], symbol[320];
    };
    int Bits(int need) {
        uint32_t v = buffer_;
        while (count_ < need) {
            if (at_ >= size_) {
                ended_ = true;
                return 0;
            }
            v |= uint32_t(in_[at_++]) << count_;
            count_ += 8;
        }
        buffer_ = v >> need;
        count_ -= need;
        return static_cast<int>(v & ((1u << need) - 1));
    }
    int Decode(const Huffman& h) {
        int code = 0, first = 0, index = 0;
        for (int length = 1; length <= 15; ++length) {
            code |= Bits(1);
            if (ended_)
                return -1;
            const int count = h.count[length];
            if (code - count < first)
                return h.symbol[index + (code - first)];
            index += count, first += count;
            first <<= 1, code <<= 1;
        }
        return -1;
    }
    // False: more codes than there's room for (one below its length's first would be read from outside the table).
    static bool Build(Huffman& h, const short* length, int count) {
        short offset[16] = {};
        std::memset(&h, 0, sizeof(h));
        for (int i = 0; i < count; ++i)
            h.count[length[i]]++;
        h.count[0] = 0;
        int left = 1;
        for (int i = 1; i <= 15; ++i) {
            left = left * 2 - h.count[i];
            if (left < 0)
                return false;
        }
        for (int i = 1; i < 15; ++i)
            offset[i + 1] = static_cast<short>(offset[i] + h.count[i]);
        for (int i = 0; i < count; ++i)
            if (length[i])
                h.symbol[offset[length[i]]++] = static_cast<short>(i);
        return true;
    }
    bool Codes() {
        static const short lens[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
        static const short lext[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
        static const short dists[30] = {1,   2,   3,   4,   5,   7,    9,    13,   17,   25,   33,   49,   65,    97,    129,
                                        193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
        static const short dext[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
        for (;;) {
            if (out_.size() >= limit_) {
                full_ = true;
                return false;
            }
            int symbol = Decode(literals_);
            if (symbol < 0)
                return false;
            if (symbol < 256) {
                out_.push_back(static_cast<uint8_t>(symbol));
                continue;
            }
            if (symbol == 256)
                return true;
            symbol -= 257;
            if (symbol >= 29)
                return false;
            const int length = lens[symbol] + Bits(lext[symbol]);
            const int d = Decode(distances_);
            if (d < 0 || d >= 30)
                return false;
            const size_t back = size_t(dists[d]) + Bits(dext[d]);
            if (ended_ || back > out_.size())
                return false;
            for (int i = 0; i < length; ++i)
                out_.push_back(out_[out_.size() - back]);
        }
    }
    const uint8_t* in_;
    size_t size_, at_ = 0;
    uint32_t buffer_ = 0;
    int count_ = 0;
    std::vector<uint8_t>& out_;
    size_t limit_;
    bool ended_ = false, full_ = false;
    Huffman literals_{}, distances_{}, lengths_{};
};

// A payload's row of blocks (big-endian: u32 the size out, u16 its kind, u16 the size stored), as the tool's unblock reads it. "" when read; else why not.
inline std::string Unblock(const std::vector<uint8_t>& raw, std::vector<uint8_t>& out, size_t limit = limits::kUnpacked) {
    out.clear();
    limit = std::min<size_t>(limit, limits::kUnpacked);
    size_t at = 0;
    while (raw.size() - at >= 8 && out.size() < limit) {
        const uint32_t full = Be32(&raw[at]), kind = Be16(&raw[at + 4]), stored = Be16(&raw[at + 6]);
        at += 8;
        const size_t left = raw.size() - at;
        const size_t most = std::min<size_t>(limit, out.size() + std::min<size_t>(full, limit));
        bool packed = kind == 0x0270;
        if (!packed && kind != 0x0070 && kind != 0x0071 && kind != 0x0000) {
            char m[48];
            std::snprintf(m, sizeof(m), "a block of an unknown kind (%04x)", kind);
            return m;
        }
        uint32_t take = packed || stored ? stored : full;
        if (take > left)
            take = static_cast<uint32_t>(left);
        // (Fewer bytes stored than it holds, a zlib stream's head first: packed after all, the meshes' own.)
        packed = packed || (take > 2 && take < full && raw[at] == 0x78);
        if (packed) {
            if (take > 2) {
                Inflater inflater(raw.data() + at + 2, take - 2, out, most);
                if (!inflater.Run())
                    return "a block that can't be unpacked";
            }
        } else {
            const size_t n = std::min<size_t>(take, limit - out.size());
            out.insert(out.end(), raw.begin() + static_cast<std::ptrdiff_t>(at), raw.begin() + static_cast<std::ptrdiff_t>(at + n));
        }
        at += take;
    }
    return "";
}

}  // namespace gamefiles
