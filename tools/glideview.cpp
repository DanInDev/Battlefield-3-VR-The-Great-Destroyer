// A picture of one way of tools/glideworld.h as one of the free hand's rules draws it (tools/gliderun.h), so that a person sees at one look whether it glides: the things cut through where the
// palm is, the real hand's way (grey) and its skin, the drawn hand's (each finger its own colour, red what's in something), at 12 moments from two sides; both ways whole; and over time how far
// the drawn palm is from the real one, its step and how deep it is.
//   glideview -way 1 -place "box r3" -only "cutting it by 5" [-hand 0-5] [-from s -to s] [-out <folder>] [-rate 72]    the first way whose name has it
//   glideview -way 1 -csv <glidejudge's -csv file> [-out <folder>]                     the ten worst of it and five good ones
// PNGs into build\glide\<way>\ unless a folder is named.

#include <windows.h>

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <map>
#include <objidl.h>
namespace Gdiplus {
using std::max;
using std::min;
}  // namespace Gdiplus
#include <gdiplus.h>

#include "gliderun.h"

namespace {

using namespace gliderun;
using Gdiplus::Color;
using Gdiplus::REAL;

std::wstring Wide(const std::string& s) { return std::wstring(s.begin(), s.end()); }

struct Canvas {
    Gdiplus::Bitmap bitmap;
    Gdiplus::Graphics g;
    Canvas(int w, int h) : bitmap(w, h, PixelFormat24bppRGB), g(&bitmap) {
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.Clear(Color(255, 252, 252, 250));
    }
    void Line(float x0, float y0, float x1, float y1, Color c, float w = 1.0f) {
        Gdiplus::Pen p(c, w);
        g.DrawLine(&p, x0, y0, x1, y1);
    }
    void Dot(float x, float y, float r, Color c) {
        Gdiplus::SolidBrush b(c);
        g.FillEllipse(&b, x - r, y - r, 2 * r, 2 * r);
    }
    void Text(float x, float y, const std::string& s, float size = 13.0f, Color c = Color(255, 30, 30, 30)) {
        Gdiplus::Font f(L"Segoe UI", size, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
        Gdiplus::SolidBrush b(c);
        g.DrawString(Wide(s).c_str(), -1, &f, Gdiplus::PointF(x, y), &b);
    }
    bool Save(const std::string& path) {
        UINT n = 0, size = 0;
        Gdiplus::GetImageEncodersSize(&n, &size);
        std::vector<char> all(size);
        auto* e = reinterpret_cast<Gdiplus::ImageCodecInfo*>(all.data());
        Gdiplus::GetImageEncoders(n, size, e);
        for (UINT i = 0; i < n; ++i)
            if (std::wcscmp(e[i].MimeType, L"image/png") == 0)
                return bitmap.Save(Wide(path).c_str(), &e[i].Clsid, nullptr) == Gdiplus::Ok;
        return false;
    }
};

struct View {
    int across, up, along;  // the world's axes: to the right, up, into the picture
    const char* name;
};
struct Panel {
    float x, y, w, h;
    View v;
    P middle;
    float scale;  // points a metre
    void At(P p, float& px, float& py) const {
        px = x + w * 0.5f + (p[v.across] - middle[v.across]) * scale, py = y + h * 0.5f - (p[v.up] - middle[v.up]) * scale;
    }
};

const Color kFinger[6] = {Color(255, 90, 90, 90), Color(255, 214, 120, 0), Color(255, 0, 130, 60), Color(255, 0, 110, 200), Color(255, 130, 60, 190), Color(255, 0, 150, 160)};

void Things(Canvas& c, const Panel& q, const World& w, float cut) {
    Gdiplus::Region clip(Gdiplus::RectF(q.x, q.y, q.w, q.h));
    c.g.SetClip(&clip);
    const float a = q.w * 0.5f / q.scale + 0.05f, b = q.h * 0.5f / q.scale + 0.05f;
    for (int pass = 0; pass < 2; ++pass)
        for (size_t i = 0; i < w.now.size(); ++i) {
            if (!w.Lies(i) || w.low[i][q.v.across] > q.middle[q.v.across] + a || w.high[i][q.v.across] < q.middle[q.v.across] - a || w.low[i][q.v.up] > q.middle[q.v.up] + b || w.high[i][q.v.up] < q.middle[q.v.up] - b)
                continue;
            const Face& f = w.now[i];
            if (pass == 0) {
                if (w.low[i][q.v.along] > cut + 0.12f || w.high[i][q.v.along] < cut - 0.12f)
                    continue;
                for (int k = 0; k < 3; ++k) {
                    float x0, y0, x1, y1;
                    q.At(Of(f.p[k]), x0, y0), q.At(Of(f.p[(k + 1) % 3]), x1, y1);
                    c.Line(x0, y0, x1, y1, Color(255, 226, 222, 212));
                }
                continue;
            }
            // Where the face is cut.
            P on[3];
            int n = 0;
            for (int k = 0; k < 3; ++k) {
                const P s = Of(f.p[k]), e = Of(f.p[(k + 1) % 3]);
                const float u = s[q.v.along] - cut, v = e[q.v.along] - cut;
                if ((u < 0.0f) != (v < 0.0f) && n < 3)
                    on[n++] = Mix(s, e, u / (u - v));
            }
            if (n == 2) {
                float x0, y0, x1, y1;
                q.At(on[0], x0, y0), q.At(on[1], x1, y1);
                c.Line(x0, y0, x1, y1, Color(255, 120, 90, 50), 2.0f);
                // (A little line on its inner side.)
                const P m = Mix(on[0], on[1], 0.5f), in = m - Of(f.n) * 0.006f;
                q.At(m, x0, y0), q.At(in, x1, y1);
                c.Line(x0, y0, x1, y1, Color(255, 180, 150, 110), 1.0f);
            }
        }
    c.g.ResetClip();
}

bool Draw(const Place& place, const Way& way, int which, int hand, float rate, float from, float to, const std::string& path) {
    auto rule = Make(which);
    const Run run = Go(place, way, *rule, hand, rate, true, true);
    const std::vector<Shot>& s = run.shots;
    // The span: from just before it's held the first time to just after the last, or as asked.
    size_t a = 0, b = s.size() - 1;
    if (to > from) {
        a = (std::min)(b, static_cast<size_t>(from * rate)), b = (std::min)(b, static_cast<size_t>(to * rate));
    } else {
        while (a + 1 < s.size() && !s[a].held)
            ++a;
        while (b > a && !s[b].held)
            --b;
        if (a >= b)
            a = 0, b = s.size() - 1;
        a = a > static_cast<size_t>(rate * 0.1f) ? a - static_cast<size_t>(rate * 0.1f) : 0, b = (std::min)(s.size() - 1, b + static_cast<size_t>(rate * 0.15f));
    }
    // The two sides it moves most in.
    P lo = s[a].real, hi = lo;
    for (size_t i = a; i <= b; ++i)
        for (int k = 0; k < 3; ++k)
            lo[k] = std::fmin(lo[k], std::fmin(s[i].real[k], s[i].drawn[k])), hi[k] = std::fmax(hi[k], std::fmax(s[i].real[k], s[i].drawn[k]));
    const P size = hi - lo;
    std::vector<View> views = {{2, 1, 0, "from his right... z across, y up"}, {0, 1, 2, "from him: x across, y up"}, {0, 2, 1, "from above: x across, z up"}};
    std::stable_sort(views.begin(), views.end(), [&](const View& p, const View& q) { return size[p.across] * size[p.up] + 0.05f * (size[p.across] + size[p.up]) > size[q.across] * size[q.up] + 0.05f * (size[q.across] + size[q.up]); });
    const int across = 6, big = 330, tall = 270;
    Canvas c(across * big + 10, 60 + 4 * tall + 330);
    std::string line = "handglide " + std::to_string(which) + "   " + place.name + " | " + way.name + "   (hand " + std::to_string(hand) + ")";
    c.Text(8, 4, line, 20);
    line.clear();
    for (int k = 0; k < glidemeasure::kWhats; ++k)
        if (const auto& f = run.result.of[static_cast<size_t>(k)]; f.pictures) {
            char text[120];
            std::snprintf(text, sizeof(text), "%s %.1f %s at %.2f s (%d)   ", glidemeasure::kName[k], static_cast<double>(f.worst), glidemeasure::kUnit[k], static_cast<double>(f.at), f.pictures);
            line += text;
        }
    c.Text(8, 32, line.empty() ? "within every measure" : line, 14, line.empty() ? Color(255, 0, 120, 40) : Color(255, 180, 20, 20));
    World w = place.world;
    const palmflat::Skin& skin = palmflat::kSkins[hand];
    for (int k = 0; k < 12; ++k) {
        const Shot& q = s[a + (b - a) * static_cast<size_t>(k) / 11];
        w.At(q.t);
        for (int side = 0; side < 2; ++side) {
            const View v = views[static_cast<size_t>(side)];
            const int row = (k / across) * 2 + side;
            Panel p{5.0f + static_cast<float>(k % across * big), 58.0f + static_cast<float>(row * tall), static_cast<float>(big) - 6.0f, static_cast<float>(tall) - 6.0f, v, Mix(q.drawn, q.real, 0.35f), 780.0f};
            Gdiplus::SolidBrush paper(side ? Color(255, 246, 249, 252) : Color(255, 255, 255, 255));
            c.g.FillRectangle(&paper, p.x, p.y, p.w, p.h);
            if (const float d = std::fmax(std::fabs(q.drawn[v.across] - q.real[v.across]) / p.w, std::fabs(q.drawn[v.up] - q.real[v.up]) / p.h) * 1.5f + 0.18f / p.w * 1.6f; d * p.scale > 1.0f)
                p.scale = 1.0f / d;
            Things(c, p, w, q.drawn[v.along]);
            Gdiplus::Region clip(Gdiplus::RectF(p.x, p.y, p.w, p.h));
            c.g.SetClip(&clip);
            float x0, y0, x1, y1;
            for (size_t i = a; i < b; i += 2) {
                p.At(s[i].real, x0, y0), p.At(s[(std::min)(b, i + 2)].real, x1, y1);
                c.Line(x0, y0, x1, y1, Color(255, 190, 190, 200));
            }
            for (const P& x : q.realSkin)
                p.At(x, x0, y0), c.Dot(x0, y0, 0.9f, Color(255, 185, 185, 190));
            for (size_t i = 0; i < q.skin.size(); ++i)
                p.At(q.skin[i], x0, y0), c.Dot(x0, y0, 1.4f, kFinger[skin.points[i].finger + 1]);
            p.At(q.real, x0, y0), p.At(q.drawn, x1, y1);
            c.Line(x0, y0, x1, y1, Color(255, 200, 60, 60));
            c.Dot(x0, y0, 3.0f, Color(255, 120, 120, 130)), c.Dot(x1, y1, 3.0f, Color(255, 200, 30, 30));
            c.g.ResetClip();
            char text[160];
            if (side == 0)
                std::snprintf(text, sizeof(text), "%.3f s  %s%.1f mm in, %.1f mm off", static_cast<double>(q.t), q.held ? "held, " : "", static_cast<double>(q.deep * 1000), static_cast<double>((std::min)(q.gap, 0.999f) * 1000));
            else
                std::snprintf(text, sizeof(text), "%s", v.name);
            c.Text(p.x + 3, p.y + 2, text, 12, q.deep > glidemeasure::kDeepest && side == 0 ? Color(255, 200, 0, 0) : Color(255, 60, 60, 60));
        }
    }
    // Over time.
    const float top = 58.0f + 4.0f * static_cast<float>(tall) + 6.0f, high = 90.0f, left = 60.0f, wide = static_cast<float>(across * big) - 80.0f;
    const float tw = way.seconds;
    struct Row {
        const char* name;
        float most;
    } rows[3] = {{"drawn palm from the real one, cm", 0.0f}, {"its step (red) and the real hand's (grey), mm a picture", 0.0f}, {"deepest skin, mm", 0.0f}};
    std::vector<std::array<float, 4>> value(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        value[i] = {Length(s[i].drawn - s[i].real) * 100.0f, i ? Length(s[i].drawn - s[i - 1].drawn) * 1000.0f : 0.0f, s[i].deep * 1000.0f, i ? Length(s[i].real - s[i - 1].real) * 1000.0f : 0.0f};
        rows[0].most = std::fmax(rows[0].most, value[i][0]), rows[1].most = std::fmax(rows[1].most, std::fmax(value[i][1], value[i][3])), rows[2].most = std::fmax(rows[2].most, value[i][2]);
    }
    for (int r = 0; r < 3; ++r) {
        const float y = top + static_cast<float>(r) * (high + 14.0f), most = std::fmax(rows[r].most, r == 2 ? 2.0f : 5.0f);
        c.Line(left, y + high, left + wide, y + high, Color(255, 120, 120, 120));
        char text[160];
        std::snprintf(text, sizeof(text), "%s; the most %.1f", rows[r].name, static_cast<double>(rows[r].most));
        const auto px = [&](size_t i) { return left + wide * s[i].t / tw; };
        const auto py = [&](float v) { return y + high - v / most * (high - 8.0f); };
        for (size_t i = 1; i < s.size(); ++i) {
            if (r == 1)
                c.Line(px(i - 1), py(value[i - 1][3]), px(i), py(value[i][3]), Color(255, 160, 160, 170), 1.2f);
            c.Line(px(i - 1), py(value[i - 1][static_cast<size_t>(r)]), px(i), py(value[i][static_cast<size_t>(r)]), Color(255, 200, 40, 40), 1.4f);
        }
        for (int k = 0; k < 12; ++k) {
            const float x = px(a + (b - a) * static_cast<size_t>(k) / 11);
            c.Line(x, y + 4, x, y + high, Color(60, 0, 90, 200));
        }
        c.Text(left + 4, y, text, 13);
        std::snprintf(text, sizeof(text), "%.0f", static_cast<double>(most));
        c.Text(20, y, text, 12);
    }
    std::filesystem::create_directories(std::filesystem::path(path).parent_path());
    const bool saved = c.Save(path);
    std::printf("%s: %s%s\n", saved ? "written" : "NOT written", path.c_str(), run.result.Clean() ? " (within every measure)" : "");
    return saved;
}

std::string FileName(const std::string& s) {
    std::string o;
    for (const char c : s)
        o += (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' ? c : (o.empty() || o.back() == '_' ? '_' : '_');
    while (o.find("__") != std::string::npos)
        o.erase(o.find("__"), 1);
    return o.substr(0, 90);
}

}  // namespace

int main(int argc, char** argv) {
    int way = 1, hand = -1;
    float from = 0.0f, to = 0.0f, rate = 72.0f;
    std::string place, only, csv, out;
    for (int i = 1; i + 1 < argc; i += 2) {
        const std::string a = argv[i], v = argv[i + 1];
        if (a == "-way") way = std::atoi(v.c_str());
        else if (a == "-place") place = v;
        else if (a == "-only") only = v;
        else if (a == "-hand") hand = std::atoi(v.c_str());
        else if (a == "-from") from = static_cast<float>(std::atof(v.c_str()));
        else if (a == "-to") to = static_cast<float>(std::atof(v.c_str()));
        else if (a == "-rate") rate = static_cast<float>(std::atof(v.c_str()));
        else if (a == "-csv") csv = v;
        else if (a == "-out") out = v;
        else {
            std::printf("glideview: what's %s? (see the top of tools\\glideview.cpp)\n", a.c_str());
            return 2;
        }
    }
    if (out.empty())
        out = "build/glide/" + std::to_string(way);
    if (palmskinfile::Missing("glideview"))
        return 2;
    ULONG_PTR token = 0;
    Gdiplus::GdiplusStartupInput start;
    Gdiplus::GdiplusStartup(&token, &start, nullptr);
    palmflat::TheRig();
    int failed = 0, drawn = 0;
    const auto draw = [&](const std::string& p, const std::string& w, int h, const std::string& before) {
        const Place q = PlaceNamed(p);
        for (const Way& k : q.ways)
            if (k.name.find(w) != std::string::npos) {
                ++drawn, failed += !Draw(q, k, way, h, rate, from, to, out + "/" + before + FileName(p + "_" + k.name + "_h" + std::to_string(h)) + ".png");
                return;
            }
    };
    if (!csv.empty()) {
        std::FILE* f = std::fopen(csv.c_str(), "rb");
        if (!f) {
            std::printf("glideview: no %s\n", csv.c_str());
            return 2;
        }
        struct Row {
            std::string place, way;
            int hand, held;
            float bad;
        };
        std::vector<Row> rows;
        char line[4096];
        const std::map<std::string, int> hands = {{"Marine left", 0}, {"Marine right", 1}, {"Dima left", 2}, {"Dima right", 3}, {"bare left", 4}, {"bare right", 5}};
        while (std::fgets(line, sizeof(line), f)) {
            std::vector<std::string> v(1);
            for (const char* c = line; *c && *c != '\n'; ++c) {
                if (*c == ';')
                    v.emplace_back();
                else
                    v.back() += *c;
            }
            if (v.size() > 6 && hands.count(v[2]))
                rows.push_back({v[0], v[1], hands.at(v[2]), std::atoi(v[4].c_str()), static_cast<float>(std::atof(v[5].c_str()))});
        }
        std::fclose(f);
        std::stable_sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return a.bad > b.bad; });
        std::vector<std::string> had;
        int n = 0;
        for (const Row& r : rows)
            if (r.bad > 0.0f && n < 10 && std::find(had.begin(), had.end(), r.place + r.way) == had.end())
                had.push_back(r.place + r.way), ++n, draw(r.place, r.way, r.hand, "worst" + std::to_string(n / 10) + std::to_string(n % 10) + "_");
        std::stable_sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return (a.bad <= 0.0f ? a.held : -1) > (b.bad <= 0.0f ? b.held : -1); });
        n = 0, had.clear();
        for (const Row& r : rows)
            if (r.bad <= 0.0f && r.held > 0 && n < 5 && std::find(had.begin(), had.end(), r.place) == had.end())
                had.push_back(r.place), ++n, draw(r.place, r.way, r.hand, "good" + std::to_string(n) + "_");
    } else {
        for (const std::string& name : Names())
            if (name == place)
                draw(name, only, hand < 0 ? 0 : hand, "");
    }
    Gdiplus::GdiplusShutdown(token);
    if (!drawn)
        std::printf("glideview: no such place and way (glidejudge -list names them)\n");
    return failed || !drawn;
}
