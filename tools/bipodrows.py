"""Writes src/bipodrows.h (#78): every multiplayer gun's bipod, its legs' folded places and their turn out, from the bench's recordings.

  python tools\\bipodrows.py [build\\bipod2]

Needs per gun <name>_s.bin (allrec, standing: the legs folded) and <name>_p.bin (lying down: the game has swung them out), guns.txt (name body, a line
each) and, per bipod mesh, mesh_<count>_0_{vb0.bin,ib.bin,dump.txt} (dumpown) for where the feet and the hinge are. A bone is taken relative to the draw's
bone 0 as it stands folded on the gun (the big guns' bone 0 is itself a leg: placed by the gun's body); from the one place to the other it is one turn
about a fixed line (a slide along it on the M249's stay).
"""
import os, struct, sys
import numpy as np

D = sys.argv[1] if len(sys.argv) > 1 else os.path.join('build', 'bipod2')
DRAWS = (2952, 1824, 1560, 1620, 1212, 612, 1248, 1968, 1806, 3288, 546)


def palettes(path):
    """An allrec file: {(count, start): [(ms, lane, bones n x 3 x 4), ...]}."""
    d, o, out = open(path, 'rb').read(), 0, {}
    while o + 32 <= len(d):
        k, _, _, s, lane, _, ms, n = struct.unpack_from('<8i', d, o)
        o += 32
        if o + n * 48 > len(d):
            break
        out.setdefault((k, s), []).append((ms, lane, np.frombuffer(d, '<f4', n * 12, o).reshape(n, 3, 4)))
        o += n * 48
    return out


def h(m):
    out = np.eye(4)
    out[:3] = m
    return out


def mesh(count):
    p = os.path.join(D, f'mesh_{count}_0_')
    stride = int([l.split() for l in open(p + 'dump.txt') if l.startswith('vb 0')][0][3])
    raw = np.frombuffer(open(p + 'vb0.bin', 'rb').read(), 'u1')
    raw = raw[:len(raw) // stride * stride].reshape(-1, stride)
    used = np.unique(np.frombuffer(open(p + 'ib.bin', 'rb').read(), '<u2')[:count])
    at = raw[:, :8].copy().view('<f2').astype(float)[:, :3]
    if stride == 48:
        own = raw[:, 8:12][np.arange(len(raw)), raw[:, 12:16].argmax(1)]
    else:
        own = raw[:, 8]
    return at[used], own[used]


def turn_of(w):
    """(axis, a point on it, angle, slide) of a rigid move."""
    a = np.arccos(np.clip((np.trace(w[:3, :3]) - 1) / 2, -1, 1))
    axis = np.array([w[2, 1] - w[1, 2], w[0, 2] - w[2, 0], w[1, 0] - w[0, 1]])
    axis /= np.linalg.norm(axis)
    slide = w[:3, 3] @ axis
    across = w[:3, 3] - slide * axis
    point = np.linalg.lstsq(np.vstack([np.eye(3) - w[:3, :3], axis]), np.append(across, 0), rcond=1e-6)[0]
    return axis, point, a, slide


def f(v):
    return ', '.join(f'{x:.5f}f' for x in np.ravel(v))


def place(pal, bone):
    """That bone relative to the draw's bone 0."""
    return np.linalg.inv(h(pal[0].astype(float))) @ h(pal[bone].astype(float))


def moved(a, b):
    w = b @ np.linalg.inv(a)
    return np.degrees(np.arccos(np.clip((np.trace(w[:3, :3]) - 1) / 2, -1, 1)))


guns = []  # name, body, count, bones, folded {bone: place}, out {bone: place} or None
rows, skipped, borrowed, always = [], [], [], []
for line in open(os.path.join(D, 'guns.txt')):
    name, body = line.split()
    a, b = (os.path.join(D, f'{name}_{k}.bin') for k in 'sp')
    if not (os.path.exists(a) and os.path.exists(b)):
        skipped.append((name, 'not recorded'))
        continue
    A, B = palettes(a), palettes(b)
    count = next((c for c in DRAWS if (c, 0) in A), None)
    if not count:
        skipped.append((name, 'no bipod drawn'))
        continue
    if not os.path.exists(os.path.join(D, f'mesh_{count}_0_dump.txt')):
        skipped.append((name, f'mesh {count}/0 not dumped'))
        continue
    at, own = mesh(count)
    # Does bone 0 itself swing on the gun? (Against the gun's body: its first bone.)
    base = np.eye(4)
    ga, gb = (next((v[-1][2].astype(float) for q, v in P.items() if q[0] == int(body) and abs(np.linalg.det(v[-1][2][0][:, :3])) > 0.5), None) for P in (A, B))
    if ga is not None and gb is not None and (count, 0) in B:
        base = np.linalg.inv(np.linalg.inv(h(ga[0])) @ h(A[(count, 0)][-1][2][0].astype(float))) @ (np.linalg.inv(h(gb[0])) @ h(B[(count, 0)][-1][2][0].astype(float)))
        if moved(np.eye(4), base) < 5:
            base = np.eye(4)
    elif count != 2952:
        skipped.append((name, 'its body not recorded both ways'))
        continue
    bones = [int(x) for x in np.unique(own) if x or moved(np.eye(4), base) >= 5]
    fold = {k: place(A[(count, 0)][-1][2], k) for k in bones}
    out = {k: base @ place(B[(count, 0)][-1][2], k) for k in bones} if (count, 0) in B else None
    if out and max(moved(fold[k], out[k]) for k in bones) < 2:
        out = None
    guns.append((name, body, count, at, own, bones, fold, out))
# The guns sharing a mesh have one deployed place (checked here, 3 mm and 1 degree): a gun the bench never got to swing its legs out takes that one.
shared = {}
for name, _, count, _, _, bones, _, out in guns:
    if out:
        first = shared.setdefault(count, (name, out))[1]
        for k in bones:
            if moved(first[k], out[k]) > 1 or np.linalg.norm(first[k][:3, 3] - out[k][:3, 3]) > 0.003:
                print(f'NOTE {name}: its {count}/0 swung out differs from the {shared[count][0]}: {moved(first[k], out[k]):.1f} deg, {1000 * np.linalg.norm(first[k][:3, 3] - out[k][:3, 3]):.1f} mm')
for name, body, count, at, own, bones, folds, outs in guns:
    if not outs:
        if count not in shared:
            skipped.append((name, f'its legs never swung out, nor any other {count}/0'))
            continue
        borrowed.append(f'{name} ({shared[count][0]})')
        outs = shared[count][1]
        if max(moved(folds[k], outs[k]) for k in bones) < 2:
            # The game never folds this one (the AKS-74u, the M4A1): folded as the gun lending it its deployed place.
            always.append(name)
            folds = next(g[6] for g in guns if g[0] == shared[count][0])
    legs, foot = [], {}
    for bone in bones:
        fold, out = folds[bone], outs[bone]
        if moved(fold, out) < 2:
            continue
        w = out @ np.linalg.inv(fold)
        axis, point, a_, slide = turn_of(w)
        v = at[own == bone]
        vf, vo = (fold[:3, :3] @ v.T).T + fold[:3, 3], (out[:3, :3] @ v.T).T + out[:3, 3]
        legs.append((bone, fold[:3], axis, point, a_, slide))
        foot[bone] = (vf, vo, axis, point)
    if not legs:
        skipped.append((name, 'its legs stand out already'))
        continue
    # The feet: the legs' ends, the 5 mm farthest from their turns' lines (the long ones, not the hub or a stay); the hinge: the lines' points by their tops.
    def off(v, axis, point):
        d = v - point
        return np.linalg.norm(d - np.outer(d @ axis, axis), axis=1)
    reach = {k: off(vo, axis, point).max() for k, (vf, vo, axis, point) in foot.items()}
    ff, fo, hinge = [], [], []
    for k, (vf, vo, axis, point) in foot.items():
        if reach[k] < 0.6 * max(reach.values()):
            continue
        far = off(vo, axis, point)
        tip, top = far > far.max() - 0.005, vo[far < far.min() + 0.005].mean(0)
        ff.append(vf[tip].mean(0)), fo.append(vo[tip].mean(0))
        hinge.append(point + axis * ((top - point) @ axis))
    rows.append((name, int(body), count, legs, np.mean(hinge, 0), np.mean(ff, 0), np.mean(fo, 0)))

for s_ in ([] if rows else skipped):
    print('SKIPPED', *s_)
out = ['''#pragma once
// Every multiplayer gun's bipod (#78), written by tools/bipodrows.py from the bench's recordings of 2026-12-24: don't edit. The bones that
// swing, relative to the draw's bone 0 as it stands folded (the big guns' bone 0 is a leg itself: bone 0 among its own): folded as the game has them
// standing, and the one turn to where it swings them lying down and aiming. hinge, folded, out: the middles of the hinge and of
// the feet, in that bone's own space.
#include <cmath>

namespace bipodrows {

struct Leg {
    int bone;
    float fold[12];
    float axis[3], at[3];  // the turn's line
    float angle, slide;    // radians about it, metres along it, folded to out
};
struct Row {
    unsigned body;   // its gun's body (indices)
    unsigned count;  // its draw (count, 0), its depth pass (count, count)
    int legs;
    Leg leg[%d];
    float hinge[3], folded[3], out[3];
    const char* name;
};
''' % max(len(r[3]) for r in rows)]
out.append('inline constexpr Row kRows[] = {')
for name, body, count, legs, hinge, folded, feet in rows:
    out.append(f'    {{{body}, {count}, {len(legs)},\n     {{')
    for bone, fold, axis, point, a, slide in legs:
        out.append(f'      {{{bone}, {{{f(fold)}}},\n       {{{f(axis)}}}, {{{f(point)}}}, {a:.5f}f, {slide:.5f}f}},')
    out.append(f'     }},\n     {{{f(hinge)}}}, {{{f(folded)}}}, {{{f(feet)}}}, "{name}"}},')
out.append('''};

inline const Row* For(unsigned body, unsigned count, unsigned start) {
    for (const Row& r : kRows)
        if (r.body == body && r.count == count && (start == 0 || start == count))
            return &r;
    return nullptr;
}
// A leg's move that far out (0 folded, 1 out), 3x4, rows.
inline void Turn(const Leg& l, float out, float* m) {
    const float a = l.angle * out, c = std::cos(a), s = std::sin(a), k = 1.0f - c, x = l.axis[0], y = l.axis[1], z = l.axis[2];
    const float r[9] = {c + x * x * k, x * y * k - z * s, x * z * k + y * s, y * x * k + z * s, c + y * y * k, y * z * k - x * s,
                        z * x * k - y * s, z * y * k + x * s, c + z * z * k};
    for (int i = 0; i < 3; ++i) {
        m[i * 4] = r[i * 3], m[i * 4 + 1] = r[i * 3 + 1], m[i * 4 + 2] = r[i * 3 + 2];
        m[i * 4 + 3] = l.at[i] - (r[i * 3] * l.at[0] + r[i * 3 + 1] * l.at[1] + r[i * 3 + 2] * l.at[2]) + l.axis[i] * l.slide * out;
    }
}

}  // namespace bipodrows
''')
open(os.path.join('src', 'bipodrows.h'), 'w', newline='\r\n').write('\n'.join(out))
for name, body, count, legs, hinge, folded, feet in rows:
    print(f'{name:9} {body:6} {count:5} legs {len(legs)} turns {[round(float(np.degrees(l[4])), 1) for l in legs]} hinge {np.round(hinge, 3)} folded {np.round(folded, 3)} out {np.round(feet, 3)}')
for s in skipped:
    print('SKIPPED', *s)
print('swung out as another gun of its mesh:', ', '.join(borrowed) or 'none')
print('always out in the game, folded as that gun:', ', '.join(always) or 'none')
