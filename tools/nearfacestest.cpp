// src/nearfaces.h: faces, what's past their sides, the nearest place, the way through one; src/handglide.h's word. No game, no headset.
#include <cstdio>

#include "handglide.h"
#include "nearfaces.h"

namespace {

int g_failed = 0, g_counted = 0;
void Check(const char* name, bool ok, const char* what) {
    ++g_counted, g_failed += !ok;
    std::printf("%s %s: %s\n", ok ? "ok  " : "FAIL", name, what);
}
nearfaces::Near g_near;

void Add(const float* a, const float* b, const float* c, int thing) {
    nearfaces::Face& f = g_near.face[g_near.count++];
    f = nearfaces::Face{};
    for (int i = 0; i < 3; ++i)
        f.p[0][i] = a[i], f.p[1][i] = b[i], f.p[2][i] = c[i];
    f.thing = thing;
    nearfaces::WayOut(f);
}
// A box from lo to hi, its faces out; `by`: each face's corners off by so much, as a mesh's parts keep theirs.
void Box(const float* lo, const float* hi, int thing, float by = 0.0f) {
    int k = 0;
    for (int axis = 0; axis < 3; ++axis)
        for (int side = 0; side < 2; ++side) {
            const int u = (axis + 1) % 3, v = (axis + 2) % 3;
            float q[4][3];
            for (int c = 0; c < 4; ++c) {
                q[c][axis] = side ? hi[axis] : lo[axis];
                q[c][u] = c == 1 || c == 2 ? hi[u] : lo[u];
                q[c][v] = c >= 2 ? hi[v] : lo[v];
                for (int i = 0; i < 3; ++i)
                    q[c][i] += by * static_cast<float>((k * 7 + c * 3 + i * 5) % 5 - 2) * 0.5f;
            }
            ++k;
            if (side)
                Add(q[0], q[1], q[2], thing), Add(q[0], q[2], q[3], thing);
            else
                Add(q[0], q[2], q[1], thing), Add(q[0], q[3], q[2], thing);
        }
}
int Count(nearfaces::Edge e) {
    int n = 0;
    for (int k = 0; k < g_near.count; ++k)
        for (int c = 0; c < 3; ++c)
            n += g_near.face[k].edge[c] == e;
    return n;
}

}  // namespace

int main() {
    using namespace nearfaces;
    const float lo[3] = {-0.3f, 0.0f, -0.4f}, hi[3] = {0.4f, 0.48f, 0.45f};
    Box(lo, hi, 1);
    Join(g_near);
    Check("J1", g_near.count == 12 && Count(kConvex) == 24 && Count(kFlat) == 12 && Count(kOpen) == 0 && Count(kConcave) == 0, "a box: 12 edges, 6 faces of two triangles each, nothing open");
    g_near.count = 0;
    Box(lo, hi, 1, 0.0004f);
    Join(g_near);
    Check("J2", Count(kConvex) == 24 && Count(kFlat) == 12 && Count(kOpen) == 0, "its faces' corners up to 0.4 mm off their places each way: the same");
    // A floor and a wall that share their line: up from the one to the other.
    g_near.count = 0;
    const float a[3] = {0, 0, 0}, b[3] = {1, 0, 0}, c[3] = {1, 0, 1}, d[3] = {0, 0, 1}, e[3] = {0, 1, 0}, f[3] = {1, 1, 0};
    Add(a, c, b, 1), Add(a, d, c, 1);   // up
    Add(a, b, f, 2), Add(a, f, e, 2);   // towards +z
    Join(g_near);
    Check("J3", g_near.face[0].n[1] > 0.99f && g_near.face[2].n[2] > 0.99f && Count(kConcave) == 2 && Count(kFlat) == 4, "a floor and a wall: an inner corner");
    g_near.count = 0;
    Box(lo, hi, 1);
    float at[3];
    int on = -1;
    const float top[3] = {0.1f, 0.60f, 0.1f}, past[3] = {0.5f, 0.58f, 0.1f};
    float least = 9.0f;
    for (int k = 0; k < g_near.count; ++k)
        least = std::fmin(least, Closest(g_near.face[k], top, at));
    Check("C1", std::fabs(least - 0.12f) < 1e-5f, "12 cm over a box");
    least = 9.0f;
    float edge[3] = {};
    for (int k = 0; k < g_near.count; ++k)
        if (const float l = Closest(g_near.face[k], past, at, &on); l < least)
            least = l, edge[0] = at[0], edge[1] = at[1];
    Check("C2", std::fabs(least - std::sqrt(0.02f)) < 1e-5f && std::fabs(edge[0] - 0.4f) < 1e-5f && std::fabs(edge[1] - 0.48f) < 1e-5f, "past its edge: the edge itself");
    const float in[3] = {0.1f, 0.30f, 0.1f};
    int front = 0, back = 0;
    float share = 0.0f;
    for (int k = 0; k < g_near.count; ++k)
        front += Through(g_near.face[k], top, in, &share), back += Through(g_near.face[k], in, top);
    Check("T1", front >= 1 && back == 0 && std::fabs(share - 0.4f) < 1e-4f, "in through its top once, at two fifths of the way; out is no face's front");
    Check("W1", handglide::Read("").way == handglide::kByDefault && handglide::Read("palmflat 1\r\n handglide 2 log\r\n").way == 2 && handglide::Read("handglide 2 log").log && handglide::Read("handglide 1\n").way == 1 &&
                    !handglide::Read("handglide 1\n").log && handglide::Read("handglide 0").way == 0 && handglide::Read("handglides 1\n# handglide 2").way == handglide::kByDefault, "the word");
    std::printf("nearfacestest: %d checks, %d failed\n", g_counted, g_failed);
    return g_failed != 0;
}
