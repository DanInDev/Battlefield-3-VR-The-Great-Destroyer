// (Fitter's own: included in the class by fit.h.) What a hand with these numbers costs: a sum of squares, so its slope and the way down from it come with it.
// In mm and degrees:
//   in       each point of the skin, and each ball inside the hand, past what's allowed: 0.25 a mm squared; each set's deepest 60
//   touch    a finger's part that touched the part and no longer does, from 0.6 mm off: 3 (Dima's hand 1), past 5 mm by the mm
//   cover    a handle: its front's places from the nearest pad, from 1 mm: 3 over their number
//   palm     the palm past palmgap=, the index's tip past tip=: 3
//   close    the hand's places from where the table has them: 0.02, their mean
//   bends    each joint from the table's: 0.5 for 8 to 11 degrees, a swing for 5
//   limits   a joint past its range, 3 a degree; a finger's last joint bent far from its middle one's way, neighbours bent apart: 0.02 a degree
//   pair     a finger into another or into the palm past what AllowPairs lets it: 15
static void LimitTerms(const Fitter& f, const double* v, std::vector<double>& out) {
    out.clear();
    const double hard = std::sqrt(3.0), soft = std::sqrt(0.02);
    for (int k = 0; k < 5; ++k)
        for (int j = 0; j < 3; ++j) {
            const double a = k == 0 ? v[j == 0 ? 6 : 8 + j] : v[11 + (k - 1) * 4 + j];
            out.push_back(hard * std::max(0.0, f.low[k][j] - a)), out.push_back(hard * std::max(0.0, a - f.high[k][j]));
        }
    out.push_back(hard * std::max(0.0, std::fabs(v[7]) - 25.0)), out.push_back(hard * std::max(0.0, std::fabs(v[8]) - 20.0));
    for (int k = 1; k < 5; ++k) {
        const double* b = v + 11 + (k - 1) * 4;
        out.push_back(hard * std::max(0.0, std::fabs(b[3]) - 10.0));
        // A finger's last joint bends with its middle one: never much more, nor straight while that one's well bent.
        const double mid = f.bent[k][1] + b[1], last = f.bent[k][2] + b[2], mid0 = f.bent[k][1], last0 = f.bent[k][2];
        out.push_back(soft * std::max(0.0, last - std::max(mid + 12.0, last0 + (mid - mid0))));
        out.push_back(soft * std::max(0.0, std::min(0.35 * mid - 8.0, last0 + (mid - mid0)) - last));
        if (k > 1) {
            const double* c = b - 4;
            // The fingers side by side bend alike: each knuckle no further from its neighbour's than the table has it or 15 degrees, each middle joint 20.
            for (int j = 0; j < 2; ++j) {
                const double step = (f.bent[k][j] + b[j]) - (f.bent[k - 1][j] + c[j]), step0 = f.bent[k][j] - f.bent[k - 1][j];
                out.push_back(soft * std::max(0.0, std::fabs(step) - std::max(std::fabs(step0), j ? 20.0 : 15.0)));
            }
        }
    }
}

// How far a place is from the part's faces this set lay on.
float On(int set, const float* q) const { return faceOf[set] >= 0 ? faces[static_cast<size_t>(faceOf[set])].At(q) : part.At(q); }

// The cost; with use, its normal equations too (A use.size() squared, b): the slope over those numbers.
double Look(const Params& p, Term* say = nullptr, const std::vector<int>* use = nullptr, double* A = nullptr, double* b = nullptr) const {
    Term t;
    Mats m0;
    MatsAt(p, m0);
    const size_t K = use ? use->size() : 0;
    static thread_local std::vector<Mats> mk;
    static thread_local std::vector<double> g;
    constexpr double kStep = 0.05;  // mm, degrees
    if (use) {
        mk.resize(K), g.assign(K, 0.0);
        for (size_t k = 0; k < K; ++k) {
            Params q = p;
            q.v[static_cast<size_t>((*use)[k])] += kStep;
            MatsAt(q, mk[k]);
        }
        std::fill(A, A + K * K, 0.0), std::fill(b, b + K, 0.0);
    }
    auto push = [&](double r) {
        for (size_t i = 0; i < K; ++i) {
            if (g[i] == 0.0)
                continue;
            b[i] += g[i] * r;
            for (size_t j = 0; j <= i; ++j)
                A[i * K + j] += g[i] * g[j];
        }
    };
    // A residual scale * f(where the point is), mm.
    auto slope = [&](const Hand& h, const Point& s, double value, double scale, auto f) {
        if (!use)
            return;
        for (size_t k = 0; k < K; ++k) {
            float q[3];
            PointAt(h, s, mk[k].m, q);
            g[k] = scale * (f(q) - value) / kStep;
        }
        push(scale * value);
    };
    const size_t faces = std::min<size_t>(facePoints.size(), 64);
    float covered[64];
    int covers[64];
    std::fill(covered, covered + 64, 0.015f), std::fill(covers, covers + 64, -1);
    float tip = 1.0f;
    int tipAt = -1;
    double in = 0.0, touch = 0.0, palm = 0.0, pair = 0.0;
    for (size_t w = 0; w < hands.size(); ++w) {
        const Hand& h = hand[w];
        int skinAt[kSets], ballAt[kSets], gapAt[kSets];
        std::fill(t.skin[w], t.skin[w] + kSets, -1.0f), std::fill(t.ball[w], t.ball[w] + kSets, -1.0f), std::fill(t.gap[w], t.gap[w] + kSets, 0.05f);
        std::fill(skinAt, skinAt + kSets, -1), std::fill(ballAt, ballAt + kSets, -1), std::fill(gapAt, gapAt + kSets, -1);
        for (size_t i = 0; i < h.skin.size(); ++i) {
            const Point& s = h.skin[i];
            float q[3];
            PointAt(h, s, m0.m, q);
            const float d = -all.At(q);
            if (d > t.skin[w][s.set])
                t.skin[w][s.set] = d, skinAt[s.set] = static_cast<int>(i);
            const double over = (d - allowSkin[w][s.set]) * 1000.0;
            if (over > 0.0) {
                in += 0.25 * over * over;
                slope(h, s, over, 0.5, [&](const float* x) { return (-all.At(x) - allowSkin[w][s.set]) * 1000.0; });
            }
            if ((wants.touch[s.set] > 0.0f && (s.pad || wants.on[s.set].empty())) || (s.set == 0 && wants.palmGap > 0.0f)) {
                const float gap = s.set == 0 ? std::min(part.At(q), rest0.At(q)) : On(s.set, q);
                if (gap < t.gap[w][s.set])
                    t.gap[w][s.set] = gap, gapAt[s.set] = static_cast<int>(i);
            }
            if (w)
                continue;
            const int f = FingerOfSet(s.set);
            if (faces && f >= 0 && s.pad && wants.cover[f] > 0.0f && (s.set - 1) % 4 >= 1)
                for (size_t k = 0; k < faces; ++k) {
                    const float x = q[0] - facePoints[k][0], y = q[1] - facePoints[k][1], z = q[2] - facePoints[k][2], d2 = x * x + y * y + z * z;
                    if (d2 < covered[k] * covered[k])
                        covered[k] = std::sqrt(d2), covers[k] = static_cast<int>(i);
                }
            if (wants.tipTo[3] > 0.0f && s.set == 8) {
                const float x = q[0] - wants.tipTo[0], y = q[1] - wants.tipTo[1], z = q[2] - wants.tipTo[2], d1 = std::sqrt(x * x + y * y + z * z);
                if (d1 < tip)
                    tip = d1, tipAt = static_cast<int>(i);
            }
        }
        for (size_t i = 0; i < h.balls.size(); ++i) {
            const Point& s = h.balls[i];
            float q[3];
            PointAt(h, s, m0.m, q);
            const float d = s.r - all.At(q);
            if (d > t.ball[w][s.set])
                t.ball[w][s.set] = d, ballAt[s.set] = static_cast<int>(i);
            const double over = (d - allowBall[w][s.set]) * 1000.0;
            if (over > 0.0) {
                in += 0.25 * over * over;
                slope(h, s, over, 0.5, [&](const float* x) { return (s.r - all.At(x) - allowBall[w][s.set]) * 1000.0; });
            }
        }
        for (const Pin& q : pins) {
            if (q.hand != static_cast<int>(w))
                continue;
            float c[3][3];
            for (int k = 0; k < (q.reverse ? 3 : 1); ++k)
                PointAt(pinned[w], q.v[k], m0.m, c[k]);
            const double over = PinOver(q, c) * 1000.0;
            if (over <= 0.0 || over > 8.0)  // (so far: it isn't by that skin any more)
                continue;
            in += 60.0 * over * over;
            if (use) {
                for (size_t i = 0; i < K; ++i) {
                    float d[3][3];
                    for (int k = 0; k < (q.reverse ? 3 : 1); ++k)
                        PointAt(pinned[w], q.v[k], mk[i].m, d[k]);
                    g[i] = std::sqrt(60.0) * (PinOver(q, d) * 1000.0 - over) / kStep;
                }
                push(std::sqrt(60.0) * over);
            }
        }
        for (int s = 0; s < kSets; ++s) {
            const double a = (t.skin[w][s] - allowSkin[w][s]) * 1000.0, c = (t.ball[w][s] - allowBall[w][s]) * 1000.0;
            if (a > 0.0) {
                in += 60.0 * a * a;
                slope(h, h.skin[static_cast<size_t>(skinAt[s])], a, std::sqrt(60.0), [&](const float* x) { return (-all.At(x) - allowSkin[w][s]) * 1000.0; });
            }
            if (c > 0.0) {
                const Point& q = h.balls[static_cast<size_t>(ballAt[s])];
                in += 60.0 * c * c;
                slope(h, q, c, std::sqrt(60.0), [&](const float* x) { return (q.r - all.At(x) - allowBall[w][s]) * 1000.0; });
            }
            if (wants.touch[s] > 0.0f) {
                const double off = t.gap[w][s] * 1000.0 - 0.6, much = wants.touch[s] * (w == 0 ? 3.0 : 1.0);
                if (off > 0.0) {
                    touch += much * (off < 5.0 ? off * off : 10.0 * off - 25.0);
                    if (gapAt[s] >= 0)
                        slope(h, h.skin[static_cast<size_t>(gapAt[s])], off, std::sqrt(much * (off < 5.0 ? 1.0 : 5.0 / off)), [&](const float* x) { return On(s, x) * 1000.0 - 0.6; });
                }
            }
        }
        if (w == 0 && wants.palmGap > 0.0f) {
            const double off = (t.gap[0][0] - wants.palmGap) * 1000.0;
            if (off > 0.0) {
                palm += 3.0 * off * off;
                if (gapAt[0] >= 0)
                    slope(h, h.skin[static_cast<size_t>(gapAt[0])], off, std::sqrt(3.0), [&](const float* x) { return (std::min(part.At(x), rest0.At(x)) - wants.palmGap) * 1000.0; });
            }
        }
        Pair pairs[kGroups][kGroups];
        PairsOf(h, m0.m, pairs);
        for (int a = 0; a < kGroups - 1; ++a)
            for (int c = a + 1; c < kGroups; ++c) {
                const double over = (pairs[a][c].into - h.apart[a][c]) * 1000.0;
                if (over <= 0.0 || pairs[a][c].a < 0)
                    continue;
                const double much = 15.0;
                pair += much * over * over;
                if (use) {
                    const Point& x = h.balls[static_cast<size_t>(pairs[a][c].a)];
                    const Point& y = h.balls[static_cast<size_t>(pairs[a][c].b)];
                    for (size_t k = 0; k < K; ++k) {
                        float q[3], r[3], d[3];
                        PointAt(h, x, mk[k].m, q), PointAt(h, y, mk[k].m, r), Sub(q, r, d);
                        g[k] = std::sqrt(much) * ((x.r + y.r - std::sqrt(Dot3(d, d)) - h.apart[a][c]) * 1000.0 - over) / kStep;
                    }
                    push(std::sqrt(much) * over);
                }
            }
    }
    if (wants.tipTo[3] > 0.0f) {
        const double off = (tip - wants.tipTo[3]) * 1000.0;
        if (off > 0.0 && tipAt >= 0) {
            palm += 3.0 * off * off;
            slope(hand[0], hand[0].skin[static_cast<size_t>(tipAt)], off, std::sqrt(3.0), [&](const float* x) {
                float d[3];
                Sub(x, wants.tipTo, d);
                return (std::sqrt(Dot3(d, d)) - wants.tipTo[3]) * 1000.0;
            });
        }
    }
    double cover = 0.0;
    for (size_t k = 0; k < faces; ++k) {
        const double off = covered[k] * 1000.0 - 1.0, much = 3.0 * wants.faces / static_cast<double>(faces);
        if (off <= 0.0)
            continue;
        cover += much * off * off;
        if (covers[k] >= 0)
            slope(hand[0], hand[0].skin[static_cast<size_t>(covers[k])], off, std::sqrt(much), [&](const float* x) {
                float d[3];
                Sub(x, facePoints[k].data(), d);
                return std::sqrt(Dot3(d, d)) * 1000.0 - 1.0;
            });
    }
    // How far from the table's own hand: its places' move, and each joint's bend.
    double close = 0.0;
    const double dear = wants.closeness * 0.02 / static_cast<double>(std::max<size_t>(1, marks0.size()));
    for (size_t k = 0; k < marks0.size(); ++k) {
        Point e{};
        e.first = markEnt0[k], e.count = markEntN[k];
        float q[3], d[3];
        PointAt(hand[0], e, m0.m, q);
        Sub(q, marks0[k].data(), d);
        close += dear * Dot3(d, d) * 1e6;
        if (use) {
            static thread_local std::vector<std::array<float, 3>> qk;
            qk.resize(K);
            for (size_t i = 0; i < K; ++i)
                PointAt(hand[0], e, mk[i].m, qk[i].data());
            for (int c = 0; c < 3; ++c) {
                for (size_t i = 0; i < K; ++i)
                    g[i] = std::sqrt(dear) * (qk[i][static_cast<size_t>(c)] - q[c]) * 1000.0 / kStep;
                push(std::sqrt(dear) * d[c] * 1000.0);
            }
        }
    }
    const double* v = p.v.data();
    double bends = 0.0;
    for (int k = 6; k < kParams; ++k) {
        const int f = k < 11 ? 0 : (k - 11) / 4 + 1;
        const double per = k < 8 ? 8 : k == 8 ? 7 : k < 11 ? 10 : (k - 11) % 4 == 3 ? 5 : 11, much = std::sqrt(0.5 * wants.angles * wants.fingerFree[f]) / per;
        bends += much * much * v[k] * v[k];
        if (use)
            for (size_t i = 0; i < K; ++i)
                if ((*use)[i] == k)
                    b[i] += much * much * v[k], A[i * K + i] += much * much;
    }
    static thread_local std::vector<double> l0, l1;
    static thread_local std::vector<std::vector<double>> lk;
    LimitTerms(*this, v, l0);
    double limits = 0.0;
    for (double x : l0)
        limits += x * x;
    if (use && limits > 0.0) {
        lk.resize(K);
        for (size_t i = 0; i < K; ++i) {
            Params q = p;
            q.v[static_cast<size_t>((*use)[i])] += kStep;
            LimitTerms(*this, q.v.data(), lk[i]);
        }
        for (size_t x = 0; x < l0.size(); ++x) {
            if (l0[x] <= 0.0)
                continue;
            for (size_t i = 0; i < K; ++i)
                g[i] = (lk[i][x] - l0[x]) / kStep;
            push(l0[x]);
        }
    }
    const double total = in + touch + cover + palm + close + bends + limits + pair;
    if (say) {
        t.in = static_cast<float>(in), t.touch = static_cast<float>(touch), t.cover = static_cast<float>(cover), t.palm = static_cast<float>(palm), t.close = static_cast<float>(close);
        t.bends = static_cast<float>(bends), t.limits = static_cast<float>(limits), t.pair = static_cast<float>(pair), t.total = static_cast<float>(total);
        *say = t;
    }
    return total;
}

// Down from p to where no step over use makes it less (Levenberg and Marquardt's).
double Descend(Params& p, const std::vector<int>& use, int most = 40) const {
    const size_t K = use.size();
    std::vector<double> A(K * K), b(K), L(K * K), d(K);
    double lambda = 1e-2, cost = Look(p, nullptr, &use, A.data(), b.data());
    int small = 0;
    for (int it = 0; it < most; ++it) {
        bool down = false;
        for (int tries = 0; tries < 7 && !down; ++tries) {
            // (Cholesky's)
            bool good = true;
            for (size_t i = 0; i < K && good; ++i)
                for (size_t j = 0; j <= i; ++j) {
                    double s = A[i * K + j] + (i == j ? lambda * (A[i * K + i] + 1e-3) + 1e-9 : 0.0);
                    for (size_t k = 0; k < j; ++k)
                        s -= L[i * K + k] * L[j * K + k];
                    if (i == j) {
                        good = s > 0.0;
                        L[i * K + i] = good ? std::sqrt(s) : 1.0;
                    } else
                        L[i * K + j] = s / L[j * K + j];
                }
            if (good) {
                for (size_t i = 0; i < K; ++i) {
                    double s = -b[i];
                    for (size_t k = 0; k < i; ++k)
                        s -= L[i * K + k] * d[k];
                    d[i] = s / L[i * K + i];
                }
                for (size_t i = K; i-- > 0;) {
                    double s = d[i];
                    for (size_t k = i + 1; k < K; ++k)
                        s -= L[k * K + i] * d[k];
                    d[i] = s / L[i * K + i];
                }
                double far1 = 1.0;
                for (size_t i = 0; i < K; ++i)
                    far1 = std::max(far1, std::fabs(d[i]) / (1.2 * kScale[use[i]]));
                Params q = p;
                for (size_t i = 0; i < K; ++i)
                    q.v[static_cast<size_t>(use[i])] += d[i] / far1;
                const double c = Look(q);
                if (c < cost) {
                    down = true;
                    small = cost - c < 1e-4 * cost + 1e-4 ? small + 1 : 0;
                    p = q, cost = c, lambda = std::max(lambda * 0.2, 1e-7);
                    break;
                }
            }
            lambda *= 6.0;
        }
        if (!down || small >= 3)
            break;
        Look(p, nullptr, &use, A.data(), b.data());
    }
    return cost;
}

// The least found from p by hops: its numbers shaken (all of them, the whole hand's, or one finger's) and down again, the better kept.
double Hop(Params& p, const std::vector<int>& use, int hops, double sigma, unsigned seed) const {
    std::mt19937 rng(seed);
    std::normal_distribution<double> gauss;
    double cost = Descend(p, use);
    for (int k = 0; k < hops; ++k) {
        Params q = p;
        const int which = static_cast<int>(rng() % 8);  // 0-1 all; 2 the whole hand; 3-7 a finger
        const double s = sigma * (0.4 + 1.2 * static_cast<double>(rng() % 1000) / 1000.0);
        for (int i : use) {
            const int f = i < 6 ? -1 : i < 11 ? 0 : (i - 11) / 4 + 1;
            if (which < 2 || (which == 2 && f < 0) || which - 3 == f)
                q.v[static_cast<size_t>(i)] += gauss(rng) * s * kScale[i];
        }
        const double c = Descend(q, use, 25);
        if (c < cost - 1e-6)
            cost = c, p = q;
    }
    return cost;
}
