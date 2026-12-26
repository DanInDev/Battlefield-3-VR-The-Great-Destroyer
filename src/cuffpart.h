// The open handcuff on Blackburn's right wrist (Semper Fidelis, The Great Destroyer): the piece itself, without the game or a graphics card, so
// tools/cufftest.cpp runs it. The owner, 2026-12-22: "let's also try to get that cuff dangling from Blackburn's wrist and open as well ... with follow
// physics of movement", "Make sure that thing is dangling off the chain from the cuff on his other wrist": one cuff closed round his wrist, the game's own three
// links from it, the other cuff hanging open at their end.
//
// It is the game's own: characters/arms/arms1p_black_bare/handcuff_object_mesh, there in the files of both levels, cut from the player's own copy of the game by
// the mod itself (cuffcut.h) and kept as parts\cuff.bin beside the mod's other piece (cuffdir.h). 853 vertices of 48 bytes, 3492 indices, one bone a vertex
// (weight 255 in the fourth place):
//   2 the link at the wrist's ring, 1 the middle link, 0 the link at the open cuff, 3 the open cuff's swung-out arm, 4 its lock and fixed half with the swivel.
// Every piece is laid along the mesh's x with a link's hole in the next one's, in one bind space: hung straight, all five go by one matrix.
// (Not to be taken for weapons/handcuffs/handcuff_1p_mesh, what the game itself draws in The Great Destroyer, 3492 from 0 as well: that one's bones are in
// another order, each in a place of its own. Relay refuses it.)
//
// The closed ring: the arms' own mesh has it round the wrist (barestate.h: 2682 from 13371) while the game draws him handcuffed; once it takes the cuffs off, the
// same cheek and arm of the prop again, closed on the wrist by the two matrices below (fitted by the texture's coordinates the two meshes share: within 0.6 mm).
#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace cuffpart {

inline constexpr char kMesh[] = "characters/arms/arms1p_black_bare/handcuff_object_mesh";

constexpr uint32_t kVertices = 853, kIndices = 3492, kStride = 48;
// With the closed ring: the cheek's and the arm's vertices and indices once more, for bones 5 and 6.
constexpr uint32_t kRingVertices = 688, kRingIndices = 2772;
constexpr uint32_t kAllVertices = kVertices + kRingVertices, kAllIndices = kIndices + kRingIndices;
enum Bone : int { kLinkCuff = 0, kLinkMiddle = 1, kLinkRing = 2, kArm = 3, kCheek = 4, kRingCheek = 5, kRingArm = 6, kBones = 7, kPieces = 5 };
constexpr uint32_t kBoneIndices[kPieces] = {240, 240, 240, 1170, 1602};

// Where one piece hangs in the next, along the mesh's x: the end in the ring's eye, between the links, the open cuff's own hole.
constexpr float kAt[4] = {0.0363f, 0.01215f, -0.01135f, -0.0353f};
constexpr float kLength[3] = {kAt[0] - kAt[1], kAt[1] - kAt[2], kAt[2] - kAt[3]};

// The closed ring's two halves: the prop's bind space -> the right arm's (rows, 3 by 4).
inline constexpr float kRingCheekPlace[12] = {0.51675f, 0.45628f, 0.72441f, -0.4319f, -0.79789f, 0.56342f, 0.21429f, 1.06605f, -0.31037f, -0.68874f, 0.65521f, 0.09401f};
inline constexpr float kRingArmPlace[12] = {-0.296f, 0.45667f, 0.83895f, -0.54316f, -0.63352f, 0.56347f, -0.53024f, 1.08551f, -0.71487f, -0.68844f, 0.12252f, 0.03613f};
// The ring's eye, where the chain hangs, in the right arm's bind space; and how the game's own ring carries it: over its draw's first two bones (by its wrist bone
// alone it's 4 mm off as a rule and up to 8.7: a gap as wide as a link's own hole).
inline constexpr float kEye[3] = {-0.4501f, 1.0942f, 0.1050f};
constexpr float kEyeBone0 = 0.765f, kEyeBone1 = 0.235f;

// ---- Small sums on 3 by 4 matrices (rows) ----
inline void Apply(const float* m, const float* p, float* out) {
    float r[3];
    for (int i = 0; i < 3; ++i)
        r[i] = m[i * 4] * p[0] + m[i * 4 + 1] * p[1] + m[i * 4 + 2] * p[2] + m[i * 4 + 3];
    std::memcpy(out, r, sizeof(r));
}
inline void Compose(const float* a, const float* b, float* out) {
    float r[12];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 4; ++j)
            r[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j] + (j == 3 ? a[i * 4 + 3] : 0.0f);
    std::memcpy(out, r, sizeof(r));
}
// Turned back, of a turn and a move alone (its rows as long as one).
inline void Inverse(const float* m, float* out) {
    float r[12];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            r[i * 4 + j] = m[j * 4 + i];
        r[i * 4 + 3] = -(m[i] * m[3] + m[4 + i] * m[7] + m[8 + i] * m[11]);
    }
    std::memcpy(out, r, sizeof(r));
}
// A turn and a move, nothing else: a bone folded away (all noughts, or drawn onto a point) or not a number isn't.
inline bool Rigid(const float* m) {
    for (int i = 0; i < 12; ++i)
        if (!std::isfinite(m[i]))
            return false;
    for (int i = 0; i < 3; ++i) {
        const float n = m[i * 4] * m[i * 4] + m[i * 4 + 1] * m[i * 4 + 1] + m[i * 4 + 2] * m[i * 4 + 2];
        const int k = (i + 1) % 3;
        const float d = m[i * 4] * m[k * 4] + m[i * 4 + 1] * m[k * 4 + 1] + m[i * 4 + 2] * m[k * 4 + 2];
        if (!(n > 0.9f && n < 1.1f && d > -0.05f && d < 0.05f))
            return false;
    }
    return true;
}

// ---- The vertices, laid out as the arms' ----
// The prop's: its place in halves at 0, bones at 8, weights at 12, normal at 16, tangent at 24, the texture's coordinates at 32. The arms' and the ring's: 4 bytes
// of nought at 16, normal at 20, tangent at 28, the coordinates at 36, noughts to the end. So a draw of the arms' shaders reads the piece as its own.
inline float Half(const uint8_t* p) {
    uint16_t h;
    std::memcpy(&h, p, 2);
    const int e = (h >> 10) & 31, m = h & 1023;
    const float v = e == 0 ? std::ldexp(static_cast<float>(m), -24) : e == 31 ? INFINITY : std::ldexp(static_cast<float>(m + 1024), e - 25);
    return h & 0x8000 ? -v : v;
}
// The prop's own bytes (its first section's vertices, its indices) made the piece's. False, and why: not the mesh this knows.
inline bool Relay(const std::vector<uint8_t>& mesh, const std::vector<uint8_t>& indices, uint32_t stride, std::vector<uint8_t>& out, std::string& why) {
    if (stride != kStride || mesh.size() != static_cast<size_t>(kVertices) * kStride) {
        why = std::to_string(mesh.size()) + " bytes of vertices of " + std::to_string(stride) + ", not " + std::to_string(kVertices) + " of " + std::to_string(kStride);
        return false;
    }
    if (indices.size() != static_cast<size_t>(kIndices) * 2) {
        why = std::to_string(indices.size() / 2) + " indices, not " + std::to_string(kIndices);
        return false;
    }
    float low[kPieces], high[kPieces];
    for (int b = 0; b < kPieces; ++b)
        low[b] = 1.0f, high[b] = -1.0f;
    for (uint32_t v = 0; v < kVertices; ++v) {
        const uint8_t* p = mesh.data() + static_cast<size_t>(v) * kStride;
        if (p[15] != 255 || p[12] || p[13] || p[14] || p[11] >= kPieces) {
            why = "vertex " + std::to_string(v) + " isn't on one of its " + std::to_string(static_cast<int>(kPieces)) + " bones whole";
            return false;
        }
        const float x = Half(p);
        low[p[11]] = x < low[p[11]] ? x : low[p[11]], high[p[11]] = x > high[p[11]] ? x : high[p[11]];
        for (int at : {16, 24}) {
            const float a = Half(p + at), b = Half(p + at + 2), c = Half(p + at + 4), n = a * a + b * b + c * c;
            if (!(n > 0.95f && n < 1.05f)) {
                why = "vertex " + std::to_string(v) + "'s " + (at == 16 ? "normal" : "tangent") + " isn't one long: another layout";
                return false;
            }
        }
    }
    uint32_t count[kPieces] = {};
    for (uint32_t i = 0; i < kIndices; i += 3) {
        uint16_t t[3];
        std::memcpy(t, indices.data() + static_cast<size_t>(i) * 2, sizeof(t));
        if (t[0] >= kVertices || t[1] >= kVertices || t[2] >= kVertices) {
            why = "an index past its vertices";
            return false;
        }
        const uint8_t b = mesh[static_cast<size_t>(t[0]) * kStride + 11];
        if (mesh[static_cast<size_t>(t[1]) * kStride + 11] != b || mesh[static_cast<size_t>(t[2]) * kStride + 11] != b) {
            why = "a triangle over two of its bones";
            return false;
        }
        count[b] += 3;
    }
    // Which bone is which piece, by how much of it there is and by where it lies along the chain (the other mesh of as many indices has them elsewhere).
    for (int b = 0; b < kPieces; ++b)
        if (count[b] != kBoneIndices[b]) {
            why = "bone " + std::to_string(b) + " carries " + std::to_string(count[b]) + " indices, not " + std::to_string(kBoneIndices[b]) + " (the other handcuffs' mesh?)";
            return false;
        }
    const auto hangs = [&](int bone, float top, float bottom) { return high[bone] > top && low[bone] < bottom && high[bone] < top + 0.006f && low[bone] > bottom - 0.006f; };
    if (!hangs(kLinkRing, kAt[0], kAt[1]) || !hangs(kLinkMiddle, kAt[1], kAt[2]) || !hangs(kLinkCuff, kAt[2], kAt[3]) || !(high[kCheek] > kAt[3]) || !(low[kArm] < -0.15f)) {
        why = "its links don't lie end in end along its x (the other handcuffs' mesh?)";
        return false;
    }
    out.assign(mesh.begin(), mesh.end());
    for (uint32_t v = 0; v < kVertices; ++v) {
        uint8_t* p = out.data() + static_cast<size_t>(v) * kStride;
        std::memcpy(p + 20, mesh.data() + static_cast<size_t>(v) * kStride + 16, 20);
        std::memset(p + 16, 0, 4);
        std::memset(p + 40, 0, 8);
    }
    return true;
}
// The piece with the closed ring's own after it: the vertices and triangles of the cheek and the arm once more, on bones 5 and 6.
inline bool WithRing(const std::vector<uint8_t>& vertices, const std::vector<uint8_t>& indices, std::vector<uint8_t>& allVertices, std::vector<uint8_t>& allIndices) {
    allVertices = vertices, allIndices = indices;
    std::vector<int> to(kVertices, -1);
    for (uint32_t i = 0; i < kIndices; ++i) {
        uint16_t v;
        std::memcpy(&v, indices.data() + static_cast<size_t>(i) * 2, 2);
        const uint8_t* p = vertices.data() + static_cast<size_t>(v) * kStride;
        if (p[11] != kArm && p[11] != kCheek)
            continue;
        if (to[v] < 0) {
            to[v] = static_cast<int>(allVertices.size() / kStride);
            const size_t at = allVertices.size();
            allVertices.insert(allVertices.end(), p, p + kStride);
            allVertices[at + 11] = static_cast<uint8_t>(p[11] == kCheek ? kRingCheek : kRingArm);
        }
        const uint16_t w = static_cast<uint16_t>(to[v]);
        allIndices.push_back(static_cast<uint8_t>(w & 255)), allIndices.push_back(static_cast<uint8_t>(w >> 8));
    }
    return allVertices.size() == static_cast<size_t>(kAllVertices) * kStride && allIndices.size() == static_cast<size_t>(kAllIndices) * 2;
}

// ---- The file (parts\cuff.bin) ----
// The relaid vertices, the indices, and its steel: the three textures the game's own ring wears (512 square, all ten sizes, the largest first): colour and shine
// (BC1, both read as the game does, sRGB), and normals (BC5: two channels).
enum Blob : int { kBlobVertices, kBlobIndices, kBlobColour, kBlobShine, kBlobNormals, kBlobs };
constexpr uint32_t kTexture = 512, kMips = 10;
constexpr uint32_t ChainBytes(uint32_t blockBytes) {
    uint32_t n = 0;
    for (uint32_t m = 0, w = kTexture; m < kMips; ++m, w = w > 1 ? w / 2 : 1)
        n += ((w + 3) / 4) * ((w + 3) / 4) * blockBytes;
    return n;
}
constexpr uint32_t kBlobBytes[kBlobs] = {kVertices * kStride, kIndices * 2, ChainBytes(8), ChainBytes(8), ChainBytes(16)};
inline constexpr char kTextures[3][80] = {"characters/arms/arms1p_black_bare/textures/handcuff_d", "characters/arms/arms1p_black_bare/textures/handcuff_s",
                                          "characters/arms/arms1p_black_bare/textures/handcuff_n"};
constexpr uint32_t kMagic = 0x46465543u, kVersion = 1;  // "CUFF"
constexpr size_t kHead = 4 * (3 + kBlobs), kTail = 8;
constexpr size_t FileBytes() {
    size_t n = kHead + kTail;
    for (uint32_t b : kBlobBytes)
        n += b;
    return n;
}
struct Piece {
    std::vector<uint8_t> blob[kBlobs];
};
inline uint64_t Sum(const uint8_t* p, size_t n) {
    uint64_t h = 14695981039346656037ull;
    for (size_t i = 0; i < n; ++i)
        h = (h ^ p[i]) * 1099511628211ull;
    return h;
}
inline std::vector<uint8_t> Pack(const Piece& piece, std::string& why) {
    std::vector<uint8_t> out;
    for (int b = 0; b < kBlobs; ++b)
        if (piece.blob[b].size() != kBlobBytes[b]) {
            why = "its part " + std::to_string(b) + " is " + std::to_string(piece.blob[b].size()) + " bytes, not " + std::to_string(kBlobBytes[b]);
            return {};
        }
    out.reserve(FileBytes());
    const auto put = [&](const void* p, size_t n) { out.insert(out.end(), static_cast<const uint8_t*>(p), static_cast<const uint8_t*>(p) + n); };
    const uint32_t head[3] = {kMagic, kVersion, kBlobs};
    put(head, sizeof(head));
    put(kBlobBytes, sizeof(kBlobBytes));
    for (const std::vector<uint8_t>& b : piece.blob)
        put(b.data(), b.size());
    const uint64_t sum = Sum(out.data(), out.size());
    put(&sum, sizeof(sum));
    return out;
}
inline bool Unpack(const std::vector<uint8_t>& file, Piece& piece, std::string& why) {
    uint32_t head[3 + kBlobs] = {};
    if (file.size() >= sizeof(head))
        std::memcpy(head, file.data(), sizeof(head));
    if (file.size() < sizeof(head) || head[0] != kMagic) {
        why = "not a piece of the mod's";
        return false;
    }
    if (head[1] != kVersion || head[2] != kBlobs || std::memcmp(head + 3, kBlobBytes, sizeof(kBlobBytes)) != 0) {
        why = "another version's";
        return false;
    }
    if (file.size() != FileBytes()) {
        why = "cut short (" + std::to_string(file.size()) + " of " + std::to_string(FileBytes()) + " bytes)";
        return false;
    }
    uint64_t sum;
    std::memcpy(&sum, file.data() + file.size() - kTail, sizeof(sum));
    if (sum != Sum(file.data(), file.size() - kTail)) {
        why = "changed since it was made";
        return false;
    }
    const uint8_t* at = file.data() + kHead;
    for (int b = 0; b < kBlobs; ++b) {
        piece.blob[b].assign(at, at + kBlobBytes[b]);
        at += kBlobBytes[b];
    }
    return true;
}

// ---- When, and how much of it ----
// weapon.txt "cuff": 0 as the game has it, 1 (no line too) in both missions from his first picture of play with bare arms to the last, 2 only while the game itself
// draws its closed ring.
constexpr int kDefault = 1;
enum class Host : uint8_t {
    kRing,      // the game's own closed ring's draw: its steel, its light
    kArmsOnly,  // the arms' own, the game drawing no ring any more
    kArms,      // the arms' own, the ring's draw to come after it
};
struct Asked {
    int word = kDefault;
    bool loaded = false;  // the piece read whole
    bool own = false;     // the player's own bones
    bool moved = false;   // the mod drew this arm at the player's hand (play, never a scene the game has the arms in)
    bool wrist = false;   // the right hand is drawn in this view: its wrist's bone a turn and a move, not folded away
    Host host = Host::kArms;
};
// How many of its indices this draw brings: none, the chain and the open cuff, or those with the closed ring.
constexpr uint32_t Shows(const Asked& a) {
    if (a.word <= 0 || !a.loaded || !a.own || !a.moved || !a.wrist)
        return 0;
    if (a.host == Host::kRing)
        return kIndices;
    return a.host == Host::kArmsOnly && a.word == 1 ? kAllIndices : 0;
}

// The wrist in the ring's own draw: every one of its bones was moved alike, so the wrist's bone as the game sent it with the arms (gameWrist), moved as they were.
inline bool RingWrist(const float* ringMoved, const float* ringSent, const float* gameWrist, float* out) {
    if (!Rigid(ringMoved) || !Rigid(ringSent) || !Rigid(gameWrist))
        return false;
    float back[12], move[12];
    Inverse(ringSent, back);
    Compose(ringMoved, back, move);
    Compose(move, gameWrist, out);
    return true;
}
// The ring's eye as its draw's bones carry it.
inline void RingEye(const float* bones, float* out) {
    float a[3], b[3];
    Apply(bones, kEye, a);
    Apply(bones + 12, kEye, b);
    for (int i = 0; i < 3; ++i)
        out[i] = kEyeBone0 * a[i] + kEyeBone1 * b[i];
}
// A draw's bones (kBones of them): each piece where the movement has it on the right arm (pieces: the prop's bind space -> the arm's), carried by the wrist's bone
// as drawn, the whole shifted so its top hangs in the ring's eye (eye null: where the closed ring's own is).
inline void Palette(const float* wrist, const float (*pieces)[12], const float* eye, float* bones) {
    float shift[3] = {};
    if (eye) {
        float at[3];
        Apply(wrist, kEye, at);
        for (int i = 0; i < 3; ++i)
            shift[i] = eye[i] - at[i];
    }
    for (int b = 0; b < kPieces; ++b) {
        Compose(wrist, pieces[b], bones + b * 12);
        for (int i = 0; i < 3; ++i)
            bones[b * 12 + i * 4 + 3] += shift[i];
    }
    Compose(wrist, kRingCheekPlace, bones + kRingCheek * 12);
    Compose(wrist, kRingArmPlace, bones + kRingArm * 12);
}

}  // namespace cuffpart
