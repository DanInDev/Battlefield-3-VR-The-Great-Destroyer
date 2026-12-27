# The proof: a gun's decoded reload against the same reload recorded in the game (weapon.txt "allrec"), frame by frame.
#   python -I proof.py <recording.bin> <package> <clip>[:<which>] <count>@<start>:<bone,bone,...> [<count>@<start>:...] [ms from] [ms to] [bones]
# A draw's bones: its palette in the mesh's own order (gamesounds --mesh's "skeleton" line), the first draw's bone 1 the gun's frame.
# The clip's start is found by the recording itself (the moment whose every part and hand comes nearest); then each frame of the recording is compared
# with the clip at its time: each part's and each hand bone's place (at the bone itself, millimetres) and turn (degrees). Writes the worst and the median.
import os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import antlib as A, antpose as P, guns
ARMS = {k: b for k, b in list(guns.ARMS.items()) + list(guns.DIMA.items()) if 63 in b}  # (the gloves and bare fingers: Marines' or Dima's)

def records(path):
    d = open(path, 'rb').read()
    a = 0
    while a + 32 <= len(d):
        h = struct.unpack_from('<8i', d, a)
        if h[7] <= 0 or h[7] > 4096: break
        yield h, d, a + 32
        a += 32 + 48 * h[7]
def frames(path, draws):
    out = []
    for h, d, a in records(path):
        if not out or out[-1]['serial'] != h[1]: out.append({'serial': h[1], 'ms': h[6]})
        k = (h[0], h[3])
        if k in draws and k not in out[-1]: out[-1][k] = [struct.unpack_from('<12f', d, a + 48 * i) for i in range(min(h[7], draws[k]))]
    return out

def on_gun(f, parts):  # the recording's frame -> {bone: place on the gun's frame} (weapon bones 1-24 as 153-176)
    k0, b0 = parts[0]
    if k0 not in f: return None
    back = A.inv(f[k0][b0.index(1)])  # the frame's own rest in the model is none
    out = {}
    for k, bones in parts:
        if k in f:
            for i, b in enumerate(bones):
                out[b + 152] = A.mul(A.mul(back, f[k][i]), P.rig.WEAPON[b][3])
    for k, bones in ARMS.items():
        if k in f:
            for i, b in enumerate(bones): out[b] = A.mul(A.mul(back, f[k][i]), P.rig.SKELETON[b][3])
    return out

def off(rec, W, bones): return sum(min(0.05, A.dist(A.place(rec[b]), A.place(W[b]))) for b in bones if b in rec) / max(1, len(bones))

TIPS = [b for b in range(51, 148) if P.rig.SKELETON[b][0] in ('LeftHandIndex3', 'LeftHandMiddle3', 'LeftHandThumb3', 'RightHandIndex3')]
WHAT = (('the gun\'s parts', lambda b: 153 < b and b not in (159, 160), 1., 1.), ('the magazine', lambda b: b in (159, 160), 1., 1.),
        ('left hand', lambda b: b == P.LH, 1., 1.), ('right hand', lambda b: b == P.RH, 1., 1.),
        ('left fingers', lambda b: 50 < b < 75, 2., None), ('right fingers', lambda b: 123 < b < 148, 2., None))

def compare(rec, pack, clip, parts, window=(), t0=None):
    name, _, which = clip.partition(':')
    c = P.Package(pack).clip(name, int(which or 0))
    draws = {k: len(b) for k, b in parts}
    draws.update((k, len(b)) for k, b in ARMS.items())
    fr = [(f['ms'], on_gun(f, parts)) for f in frames(rec, draws)]
    fr = [x for x in fr if x[1]]
    if window: fr = [x for x in fr if window[0] <= x[0] <= window[1]]
    track = [b for b in (159, 159, 159, P.LH, P.RH, 156, 164, *TIPS) if b in fr[0][1]]
    key = [c.at(k / 30.) for k in range(int(c.last * 30) + 1)]
    best = (9, 0)
    for step, span in ((33, None), (4, 40), (1, 5)):
        lo, hi = (fr[0][0], fr[-1][0] - int(c.last * 500)) if span is None else (best[1] - span, best[1] + span)
        for t in range(lo, hi, step):
            use = [x for x in fr if t + 100 <= x[0] < t + c.last * 1000 - 50]
            if len(use) < 12: continue
            use = use[::max(1, len(use) // (24 if span is None else 60))]
            s = sum(off(r, key[int((ms - t) * .03 + .5)] if span is None else c.at((ms - t) / 1000.), track) for ms, r in use) / len(use)
            if s < best[0]: best = (s, t)
    t0 = best[1]
    rows = []  # (ms, the clip's second, how near a key 0..1 of the way, {bone: (mm, degrees)})
    for ms, r in fr:
        t = (ms - t0) / 1000.
        if t < 0.15 or t > c.last - 0.25: continue          # the game blends the clip in and out of its hold there
        # the recording's clock is 16 ms coarse and runs a frame early or late: the clip's moment within +-32 ms of the frame's that fits its hands and
        # magazine best (a magazine flung at 20 m/s is 2 mm on in 0.1 ms, so the last step is 0.1 ms)
        for span, step in ((32, 4), (4, .5), (.5, .1)):
            t = min((t + e * step / 1000. for e in range(-int(span / step), int(span / step) + 1)), key=lambda x: off(r, c.at(x), track))
        W = c.at(t)
        i, j, u = c.between(t)
        rows.append((ms, t, min(u, 1 - u) * (c.times[j] - c.times[i]), {b: (A.dist(A.place(m), A.place(W[b])) * 1000, A.angle(m, W[b])) for b, m in r.items()}))
    return c, t0, best[0] * 1000, rows

def table(rows, out=print):
    for n, which, mm, deg in WHAT:
        l = [(max(v[0] for v in x), max(v[1] for v in x), near, ms) for ms, t, near, d in rows for x in [[v for b, v in d.items() if which(b)]] if x]
        if not l: continue
        k = [x for x in l if x[2] < .12] or [(0, 0, 0, 0)]
        w, g = sorted(x[0] for x in l), sorted(x[1] for x in l)
        good = sum(1 for x in l if x[0] <= mm and (deg is None or x[1] <= deg))
        kg = sum(1 for x in k if x[0] <= mm and (deg is None or x[1] <= deg))
        kw = sorted(x[0] for x in k)
        out('| %s | %d of %d (%d%%) | %d of %d | %.2f / %.2f / %.1f mm | %.2f / %.2f / %.1f | %.2f mm |' % (
            n, good, len(l), 100 * good // len(l), kg, len(k), w[len(w) // 2], w[int(.95 * len(w))], w[-1], g[len(g) // 2], g[int(.95 * len(g))], g[-1], kw[len(kw) // 2]))

def main(argv):
    rec, pack, clip = argv[:3]
    parts, window = [], []
    for a in argv[3:]:
        if '@' in a:
            k, b = a.split(':')
            c, s = k.split('@')
            parts.append(((int(c), int(s)), [int(x) for x in b.split(',')]))
        elif a != 'bones': window.append(int(a))
    c, t0, mean, rows = compare(rec, pack, clip, parts, window)
    print('%s | %s, %.2f s: starts at %d ms of the recording, mean distance of hands and magazine %.2f mm' % (os.path.basename(rec), c.name, c.last, t0, mean))
    print('| | within the limits | at the clip\'s own keys | middle / 95% / most | turn, degrees | middle at the keys |\n|---|---|---|---|---|---|')
    table(rows)
    if 'bones' in argv:
        for b in sorted(rows[0][3], key=lambda b: (b < 153, b)):
            l = [(x[3][b], x[0]) for x in rows if b in x[3]]
            w, g = sorted(x[0][0] for x in l), sorted(x[0][1] for x in l)
            print('  %-20s place middle %.2f mm, 95%% %.2f, most %.2f at %d ms; turn middle %.2f deg, most %.2f' %
                  (P.rig.SKELETON[b][0], w[len(w) // 2], w[int(len(w) * .95)], w[-1], max(l)[1], g[len(g) // 2], g[-1]))
if __name__ == '__main__': main(sys.argv[1:])
