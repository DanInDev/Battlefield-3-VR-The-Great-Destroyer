// jetwholetest --look: her mesh and the cockpit's drawn by a small renderer of its own.
struct Mesh {
    struct Section {
        std::vector<uint8_t> bones;
        std::vector<float> at;        // 3 a vertex
        std::vector<uint8_t> weigh;   // 8 a vertex: 4 entries, 4 weights
        std::vector<uint16_t> index;
    } section[5];
    bool Read(const char* path) {
        std::ifstream f(path, std::ios::binary);
        for (Section& s : section) {
            int n[3];
            if (!f.read(reinterpret_cast<char*>(n), sizeof(n)))
                return false;
            s.bones.resize(n[2]), s.at.resize(3 * n[0]), s.weigh.resize(8 * n[0]), s.index.resize(n[1]);
            f.read(reinterpret_cast<char*>(s.bones.data()), n[2]);
            for (int v = 0; v < n[0]; ++v)
                f.read(reinterpret_cast<char*>(&s.at[3 * v]), 12), f.read(reinterpret_cast<char*>(&s.weigh[8 * v]), 8);
            f.read(reinterpret_cast<char*>(s.index.data()), 2 * n[1]);
        }
        return static_cast<bool>(f);
    }
};
struct Tri {
    float p[3][3];
    float n[3];
    uint8_t colour[3];
    uint8_t mine;  // 1 her body, 2 a cockpit's
};
void Normal(Tri& t) {
    const float a[3] = {t.p[1][0] - t.p[0][0], t.p[1][1] - t.p[0][1], t.p[1][2] - t.p[0][2]}, b[3] = {t.p[2][0] - t.p[0][0], t.p[2][1] - t.p[0][1], t.p[2][2] - t.p[0][2]};
    armik::detail::Cross(a, b, t.n);
    armik::detail::Normalize(t.n);
}
float Half(uint16_t h) {
    const int e = (h >> 10) & 31;
    const float v = e ? std::ldexp(1.0f + (h & 1023) / 1024.0f, e - 15) : std::ldexp(static_cast<float>(h & 1023), -24);
    return h & 0x8000 ? -v : v;
}
// The lids of one of those draws (jetwholelids.h).
void Lids(int section, const float* palette, const uint8_t* colour, std::vector<Tri>& out) {
    const jetwhole::Lid lid = jetwhole::LidOf(section);
    for (int t = 0; t + 2 < lid.count; t += 3) {
        Tri x;
        for (int e = 0; e < 3; ++e) {
            const uint32_t* p = pilotlidsfile::Get().point[lid.index[t + e]];
            const float in[3] = {Half(p[0] & 0xFFFF), Half(p[0] >> 16), Half(p[1] & 0xFFFF)};
            float q[3] = {}, one[3];
            for (int j = 0; j < 4; ++j) {
                At(palette + 12 * ((p[2] >> (8 * j)) & 255), in, one);
                for (int i = 0; i < 3; ++i)
                    q[i] += one[i] * static_cast<float>((p[3] >> (8 * j)) & 255) / 255.0f;
            }
            std::memcpy(x.p[e], q, sizeof(q));
        }
        Normal(x);
        for (int i = 0; i < 3; ++i)
            x.colour[i] = static_cast<uint8_t>(colour[i] / (section == 0 && t < 36 ? 2 : 1));
        x.mine = 1;
        out.push_back(x);
    }
}
// Her three colour draws in the space toDraw puts them in.
void Put(const Mesh& mesh, const Hands& h, const Whole& w, const float* toDraw, std::vector<Tri>& out, bool whole) {
    static const uint8_t kColour[3][3] = {{120, 140, 105}, {150, 165, 130}, {165, 140, 95}};
    for (int d = 0; d < 3; ++d) {
        const Mesh::Section& s = mesh.section[d];
        const int count = static_cast<int>(s.bones.size());
        std::vector<float> palette(12 * count, 0.0f);
        if (!seathands::Palette(h, toDraw, s.bones.data(), count, palette.data()) && !whole)
            continue;
        if (whole) {
            jetwhole::Dress(w.body, w.arm, h.seen, toDraw, s.bones.data(), count, palette.data());
        } else {
            pilotbody::Ends ends;
            if (pilotbody::EndsOf(palette.data(), s.bones.data(), count, ends))
                pilotbody::Fold(ends, s.bones.data(), count, palette.data());
        }
        if (whole)
            Lids(d, palette.data(), kColour[d], out);
        std::vector<float> at(s.at.size());
        for (size_t v = 0; v < s.at.size() / 3; ++v) {
            float q[3] = {}, one[3];
            for (int j = 0; j < 4; ++j)
                if (const int e = s.weigh[8 * v + j], g = s.weigh[8 * v + 4 + j]; g) {
                    At(&palette[12 * e], &s.at[3 * v], one);
                    for (int i = 0; i < 3; ++i)
                        q[i] += one[i] * static_cast<float>(g) / 255.0f;
                }
            std::memcpy(&at[3 * v], q, sizeof(q));
        }
        for (size_t t = 0; t + 2 < s.index.size(); t += 3) {
            Tri x;
            for (int e = 0; e < 3; ++e)
                std::memcpy(x.p[e], &at[3 * s.index[t + e]], 12);
            Normal(x);
            std::memcpy(x.colour, kColour[d], 3);
            x.mine = 1;
            out.push_back(x);
        }
    }
}
bool Cockpit(const char* path, std::vector<Tri>& out) {
    std::ifstream f(path, std::ios::binary);
    float p[9];
    int n[2];
    while (f.read(reinterpret_cast<char*>(p), 36) && f.read(reinterpret_cast<char*>(n), 8)) {
        if (n[0] == 0 || n[0] == 21 || n[0] >= 24)
            continue;  // (the glass, the visor's sight, the shadow's copy)
        const float dx = p[0], dy = p[1] - 1.2f, dz = p[2] - 3.3f;
        if (dx * dx + dy * dy + dz * dz > 4.0f)
            continue;
        Tri t;
        std::memcpy(t.p, p, sizeof(p));
        Normal(t);
        const bool screen = n[0] >= 3 && n[0] <= 16;
        const uint8_t c[3] = {static_cast<uint8_t>(screen ? 60 : 62), static_cast<uint8_t>(screen ? 95 : 66), static_cast<uint8_t>(screen ? 70 : 74)};
        std::memcpy(t.colour, c, 3);
        t.mine = 2;
        out.push_back(t);
    }
    return !out.empty();
}
// One eye's picture: triangles in the eye's own space (x right, y up, z back). A back face is drawn in red: what one would look into.
struct Canvas {
    int size;
    std::vector<float> depth;
    std::vector<uint8_t> pixel;
    std::vector<uint8_t> inside;  // where a back face of hers is seen
    explicit Canvas(int n) : size(n), depth(n * n, 1e9f), pixel(n * n * 3, 150), inside(n * n, 0) {}
    void Draw(const Tri& t, float tan, bool redBacks) {
        constexpr float kNear = 0.004f;
        float in[4][3];
        int n = 0;
        for (int e = 0; e < 3; ++e) {
            const float *a = t.p[e], *b = t.p[(e + 1) % 3];
            const bool ia = a[2] < -kNear, ib = b[2] < -kNear;
            if (ia)
                std::memcpy(in[n++], a, 12);
            if (ia != ib) {
                const float s = (-kNear - a[2]) / (b[2] - a[2]);
                for (int i = 0; i < 3; ++i)
                    in[n][i] = a[i] + (b[i] - a[i]) * s;
                ++n;
            }
        }
        const bool front = t.n[0] * t.p[0][0] + t.n[1] * t.p[0][1] + t.n[2] * t.p[0][2] < 0.0f;
        const float way = std::fabs(0.25f * t.n[0] + 0.55f * t.n[1] + 0.75f * t.n[2]);
        const float light = 0.35f + 0.85f * way;
        for (int k = 1; k + 1 < n; ++k) {
            const float* c[3] = {in[0], in[k], in[k + 1]};
            float s[3][2];
            for (int e = 0; e < 3; ++e)
                s[e][0] = size * 0.5f * (1.0f + c[e][0] / -c[e][2] / tan), s[e][1] = size * 0.5f * (1.0f + c[e][1] / -c[e][2] / tan);
            const float area = (s[1][0] - s[0][0]) * (s[2][1] - s[0][1]) - (s[2][0] - s[0][0]) * (s[1][1] - s[0][1]);
            if (std::fabs(area) < 1e-6f)
                continue;
            const auto lo = [&](int i) { return std::max(0, static_cast<int>(std::max(-1.0f, std::min({s[0][i], s[1][i], s[2][i]})))); };
            const auto hi = [&](int i) { return std::min(size - 1, static_cast<int>(std::min(static_cast<float>(size), std::max({s[0][i], s[1][i], s[2][i]}))) + 1); };
            for (int y = lo(1), y1 = hi(1); y <= y1; ++y)
                for (int x = lo(0), x1 = hi(0); x <= x1; ++x) {
                    const float fx = x + 0.5f, fy = y + 0.5f;
                    const float w0 = ((s[1][0] - fx) * (s[2][1] - fy) - (s[2][0] - fx) * (s[1][1] - fy)) / area, w1 = ((s[2][0] - fx) * (s[0][1] - fy) - (s[0][0] - fx) * (s[2][1] - fy)) / area, w2 = 1 - w0 - w1;
                    if (w0 < 0 || w1 < 0 || w2 < 0)
                        continue;
                    const float z = 1.0f / (w0 / -c[0][2] + w1 / -c[1][2] + w2 / -c[2][2]);
                    float& d = depth[y * size + x];
                    if (z >= d)
                        continue;
                    d = z;
                    uint8_t* q = &pixel[3 * (y * size + x)];
                    const bool red = redBacks && t.mine == 1 && !front;
                    inside[y * size + x] = red;
                    for (int i = 0; i < 3; ++i)
                        q[i] = static_cast<uint8_t>(std::min(255.0f, (red ? (i == 0 ? 235.0f : 20.0f) : t.colour[i] * (t.mine == 2 ? 0.75f : 1.15f)) * light));
                }
        }
    }
};
void Bmp(const std::string& path, const std::vector<const Canvas*>& side) {
    const int n = side[0]->size, w = n * static_cast<int>(side.size()), row = (w * 3 + 3) / 4 * 4;
    std::vector<uint8_t> out(static_cast<size_t>(row) * n);
    for (size_t c = 0; c < side.size(); ++c)
        for (int y = 0; y < n; ++y)
            for (int x = 0; x < n; ++x)
                for (int i = 0; i < 3; ++i)
                    out[y * row + 3 * (c * n + x) + 2 - i] = side[c]->pixel[3 * (y * n + x) + i];
    uint8_t head[54] = {'B', 'M'};
    const auto put = [&](int at, uint32_t v) { std::memcpy(head + at, &v, 4); };
    put(2, 54 + static_cast<uint32_t>(out.size())), put(10, 54), put(14, 40), put(18, w), put(22, n), put(26, 1 | (24 << 16)), put(34, static_cast<uint32_t>(out.size()));
    std::ofstream f(path, std::ios::binary);
    f.write(reinterpret_cast<const char*>(head), 54);
    f.write(reinterpret_cast<const char*>(out.data()), static_cast<std::streamsize>(out.size()));
}
struct Shot {
    const char* name;
    Head head;
    Hand hand[2];
    float body = 0.0f;  // (Make's)
};
const Shot kShots[] = {
    {"01_ahead_stick_handle", {{0, 0, 0}, 0, 0, 0}, {{kOnHandle}, {kOnStick}}},
    {"02_down30_stick_handle", {{0, 0, 0}, 0, -30, 0}, {{kOnHandle}, {kOnStick}}},
    {"03_down60_stick_handle", {{0, -0.04f, -0.03f}, 0, -60, 0}, {{kOnHandle}, {kOnStick}}},
    {"04_down80_stick_handle", {{0, -0.08f, -0.03f}, 0, -80, 0}, {{kOnHandle}, {kOnStick}}},
    {"05_down80_still", {{0, 0, 0}, 0, -80, 0}, {{kOnHandle}, {kOnStick}}},
    {"06_left60_down35", {{-0.05f, 0, 0}, 60, -35, 0}, {{kOnHandle}, {kOnHandle}}},
    {"07_right60_down35", {{0.05f, 0, 0}, -60, -35, 0}, {{kOnHandle}, {kOnHandle}}},
    {"08_ahead15_down45", {{0, -0.03f, -0.15f}, 0, -45, 0}, {{kOnHandle}, {kOnHandle}}},
    {"09_lean_left_down45", {{-0.15f, -0.02f, 0}, 0, -45, 0}, {{kOnHandle}, {kOnStick}}},
    {"10_lean_right_down45", {{0.15f, -0.02f, 0}, 0, -45, 0}, {{kOnHandle}, {kOnStick}}},
    {"11_free_before_chest", {{0, 0, 0}, 0, -45, 0}, {{kFree, {-0.14f, -0.28f, -0.34f}, {-15, 10, 60}, 0.3f}, {kFree, {0.14f, -0.28f, -0.34f}, {15, 10, -60}, 0.3f}}},
    {"12_on_the_lap", {{0, -0.02f, -0.02f}, 0, -60, 0}, {{kFree, {-0.12f, -0.52f, -0.36f}, {-10, -10, 0}, 0.1f}, {kFree, {0.12f, -0.52f, -0.36f}, {10, -10, 0}, 0.1f}}},
    {"13_thumb_up", {{0, 0, 0}, 0, -20, 0}, {{kOnHandle}, {kThumbUp, {0.16f, -0.16f, -0.42f}, {10, 10, -90}, 1.0f}}},
    {"14_low25_down45", {{0, -0.25f, 0}, 0, -45, 0}, {{kOnHandle}, {kOnStick}}},
    {"15_one_hand", {{0, 0, 0}, 0, -50, 0}, {{kOff}, {kOnStick}}},
    {"16_no_hand", {{0, -0.02f, 0}, 0, -60, 0}, {{kOff}, {kOff}}},
    {"17_high5_down45", {{0, 0.05f, 0}, 0, -45, 0}, {{kOnHandle}, {kOnStick}}},
    {"18_back20_down30", {{0, 0, 0.20f}, 0, -30, 0}, {{kOnHandle}, {kOnStick}}},
    {"19_left90", {{-0.08f, 0, 0.04f}, 90, -20, 0}, {{kOnHandle}, {kOnStick}}},
    {"20_ahead28_down60", {{0, -0.06f, -0.28f}, 0, -60, 0}, {{kOnHandle}, {kOnHandle}}},
    {"21_low40_down30", {{0, -0.40f, 0}, 0, -30, 0}, {{kOnHandle}, {kOnHandle}}},
    {"22_wide_apart", {{0, 0, 0}, 0, -40, 0}, {{kFree, {-0.55f, -0.10f, -0.25f}, {40, 10, 20}, 0.2f}, {kFree, {0.55f, -0.10f, -0.25f}, {-40, 10, -20}, 0.2f}}},
    {"23_at_the_face", {{0, 0, 0}, 0, -20, 0}, {{kFree, {-0.10f, -0.08f, -0.22f}, {0, 60, 60}, 0.3f}, {kFree, {0.10f, -0.08f, -0.22f}, {0, 60, -60}, 0.3f}}},
    {"24_left60_settled", {{-0.05f, 0, 0}, 60, -45, 0}, {{kOnHandle}, {kOnStick}}, 60},
    {"25_left90_at_once", {{-0.08f, 0, 0}, 90, -40, 0}, {{kOnHandle}, {kOnStick}}, 55},
    {"26_left90_settled", {{-0.08f, 0, 0}, 90, -40, 0}, {{kOnHandle}, {kOnStick}}, 90},
    {"27_right60_settled", {{0.05f, 0, 0}, -60, -45, 0}, {{kOnHandle}, {kOnStick}}, -60},
    {"28_right90_settled", {{0.08f, 0, 0}, -90, -40, 0}, {{kOnHandle}, {kOnStick}}, -90},
    {"29_right90_across", {{0.08f, 0, 0}, -90, -40, 0}, {{kOnAcross}, {kOnStick}}, -90},
    {"30_right60_across", {{0.05f, 0, 0}, -60, -45, 0}, {{kOnAcross}, {kOnStick}}, -60},
    {"31_left90_right_on_handle", {{-0.08f, 0, 0}, 90, -40, 0}, {{kOnStick}, {kOnHandle}}, 90},
};
int Look(const char* herMesh, const char* jet, const std::string& folder) {
    Mesh mesh;
    std::vector<Tri> cockpit;
    if (!mesh.Read(herMesh) || !Cockpit(jet, cockpit)) {
        std::printf("no mesh\n");
        return 1;
    }
    constexpr int kSize = 640;
    const float tan = std::tan(53.0f * kRad);
    const auto into = [](const std::vector<Tri>& in, const float* m, std::vector<Tri>& out) {
        for (Tri t : in) {
            for (auto& p : t.p)
                At(m, p, p);
            Normal(t);
            out.push_back(t);
        }
    };
    for (const Shot& s : kShots) {
        float seat[12], head[12];
        SeatFromHead(s.head, seat);
        Inverse(seat, head);
        const Hands h = Make(seat, s.hand, s.body);
        const Whole w = Wear(seat, h);
        std::printf("%-24s lean ahead %5.1f side %5.1f length %.2f sunk %.3f clear %.3f%s | her shoulders give %.3f %.3f, arms of %.2f %.2f\n", s.name, w.pose.ahead / kRad, w.pose.side / kRad, w.pose.longer, w.pose.sunk,
                    w.pose.clear, w.pose.fits ? "" : " NOT MADE", w.arm[0].gives, w.arm[1].gives, w.arm[0].longer, w.arm[1].longer);
        std::vector<Tri> tris;
        into(cockpit, head, tris);
        float id[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
        Put(mesh, h, w, id, tris, true);
        Canvas eye[2] = {Canvas(kSize), Canvas(kSize)}, side(kSize);
        for (int e = 0; e < 2; ++e)
            for (Tri t : tris) {
                for (auto& p : t.p)
                    p[0] -= e == 0 ? -pilotbody::kEyes : pilotbody::kEyes;
                eye[e].Draw(t, tan, true);
            }
        std::printf("  %-22s pixels of her inside seen: %d left, %d right\n", "", static_cast<int>(std::count(eye[0].inside.begin(), eye[0].inside.end(), 1)), static_cast<int>(std::count(eye[1].inside.begin(), eye[1].inside.end(), 1)));
        // ... and from beside her, at 1.1 m, without the cockpit; her eyes a small mark.
        std::vector<Tri> her;
        Put(mesh, h, w, seat, her, true);
        for (int e = 0; e < 2; ++e) {
            float a[3] = {e ? 0.032f : -0.032f, 0, 0}, q[3];
            At(seat, a, q);
            Tri t{{{q[0], q[1] + 0.012f, q[2]}, {q[0], q[1] - 0.012f, q[2] + 0.012f}, {q[0], q[1] - 0.012f, q[2] - 0.012f}}, {}, {255, 255, 40}, 3};
            Normal(t);
            her.push_back(t);
        }
        for (Tri t : her) {
            for (auto& p : t.p) {
                // (seen from her left side, a little ahead of her and above)
                const float x = p[0] - 0.0f, y = p[1] - 1.05f, z = p[2] - 3.2f;
                const float c = std::cos(0.6f), n = std::sin(0.6f);
                const float r[3] = {-(z * c) + x * n, y, x * c + z * n};
                const float c2 = std::cos(0.25f), n2 = std::sin(0.25f);
                p[0] = r[0], p[1] = r[1] * c2 - r[2] * n2, p[2] = r[1] * n2 + r[2] * c2 - 1.3f;
            }
            Normal(t);
            side.Draw(t, 0.6f, true);
        }
        Bmp(folder + "/" + s.name + ".bmp", {&eye[0], &eye[1], &side});
    }
    return 0;
}
