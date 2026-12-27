#pragma once
// A bone from one table to another by a share, as hands.cpp draws a hand on its way between two (its BlendAbout): holdsweep's mix= and fits1223test.
#include <algorithm>
#include <cmath>

// hands.cpp's BlendAbout: a bone from one place to another by a share, about a point.
inline void BlendAbout(const float* a, const float* b, float share, const float* pivot, float* out) {
    float qa[4], qb[4];
    const auto quat = [](const float* m, float* q) {
        const float trace = m[0] + m[5] + m[10];
        if (trace > 0.0f) {
            const float s = std::sqrt(trace + 1.0f) * 2.0f;
            q[3] = s / 4, q[0] = (m[9] - m[6]) / s, q[1] = (m[2] - m[8]) / s, q[2] = (m[4] - m[1]) / s;
        } else {
            const int i = m[0] > m[5] && m[0] > m[10] ? 0 : m[5] > m[10] ? 1 : 2, j = (i + 1) % 3, k = (i + 2) % 3;
            const float s = std::sqrt(std::max(1.0f + m[i * 5] - m[j * 5] - m[k * 5], 1e-9f)) * 2.0f;
            q[i] = s / 4, q[3] = (m[k * 4 + j] - m[j * 4 + k]) / s, q[j] = (m[j * 4 + i] + m[i * 4 + j]) / s, q[k] = (m[k * 4 + i] + m[i * 4 + k]) / s;
        }
    };
    quat(a, qa), quat(b, qb);
    const float dot = qa[0] * qb[0] + qa[1] * qb[1] + qa[2] * qb[2] + qa[3] * qb[3];
    float q[4], n = 0.0f;
    for (int i = 0; i < 4; ++i)
        q[i] = qa[i] + ((dot < 0.0f ? -qb[i] : qb[i]) - qa[i]) * share, n += q[i] * q[i];
    n = std::sqrt(n);
    for (float& x : q)
        x /= n;
    const float x = q[0], y = q[1], z = q[2], w = q[3];
    const float r[9] = {1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w), 2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w), 2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)};
    for (int i = 0; i < 3; ++i) {
        float pa = a[i * 4 + 3], pb = b[i * 4 + 3], turned = 0.0f;
        for (int k = 0; k < 3; ++k)
            pa += a[i * 4 + k] * pivot[k], pb += b[i * 4 + k] * pivot[k], turned += r[i * 3 + k] * pivot[k], out[i * 4 + k] = r[i * 3 + k];
        out[i * 4 + 3] = pa + (pb - pa) * share - turned;
    }
}
