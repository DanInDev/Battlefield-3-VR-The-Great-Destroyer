# The bodies of the game's soldiers as shapes on their bones (src/menshapedata.h, for src/menshape.h: weapon.txt "solidmen"), out of the game's own files; reads only.
#   gamesounds --dump veniceantske01 --out <folder>          the soldiers' skeleton as text, once
#   python -I menshapes.py <the game's folder> <folder>\ebx\animations_skeletons_veniceantske01.txt <src\menshapedata.h> <build\survey\men>
# For each mesh a soldier is dressed in (an upper body, a lower one, a head, what's on it) and each part of him (a stretch between two joints, src/menshape.h's kParts): how far out from
# that stretch his drawn surface is, by where along it and which way round (the rest pose, first detail). And every draw those meshes have at any detail: how many indices, the first of them,
# the first bone of its list: by that a man's draws tell what he has on.
# The last folder gets the meshes themselves with their bones (*.bin, for tools/closementest.cpp): the game's own data, never into the repository.
# With "again" behind them all: the tables anew from the meshes kept there (a change of shapes() below), without the long look through the game's files.
import math, os, re, struct, sys
GAMEDIR, SKE, OUT, SURVEY = sys.argv[1:5]
AGAIN = 'again' in sys.argv[5:]
HERE = os.path.dirname(os.path.abspath(__file__))
sys.argv = ['meshtris', GAMEDIR, '', '']
exec(open(os.path.join(HERE, 'meshtris.py')).read().split("if __name__")[0])


def skeleton(path):
    t = open(path, encoding='utf-8').read()
    names = re.findall(r'^    \[\d+\] "(.*)"', t[:t.index('  Hierarchy:')], re.M)
    h = t[t.index('  Hierarchy:'):t.index('  LocalPose:')]
    parents = [int(x) for x in re.findall(r'\] (-?\d+)', h.split('\n', 1)[1])]
    f = [float(x) for x in re.findall(r'^ +[xyz]: (\S+)', t[t.index('  ModelPose:'):], re.M)]
    return names, parents, [f[12 * i:12 * i + 12] for i in range(len(names))]  # right, up, forward, place


NAMES, PARENT, REST = skeleton(SKE)
B = {n: i for i, n in enumerate(NAMES)}


def local(b, p):
    m = REST[b]
    d = [p[i] - m[9 + i] for i in range(3)]
    return [sum(d[i] * m[3 * r + i] for i in range(3)) for r in range(3)]


def dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
def cross(a, b): return [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]
def unit(a):
    n = math.sqrt(dot(a, a))
    return [x / n for x in a]


# name, bone, where along it from and to (its own x; a list: the joint named), how far out it's looked for, its group
PARTS = [('pelvis', 'Hips', -0.06, 0.118, 0.34, 't'), ('belly', 'Spine', 0.0, 0.154, 0.36, 't'), ('ribs', 'Spine1', 0.0, 0.144, 0.38, 't'), ('chest', 'Spine2', 0.0, 0.15, 0.38, 't'),
         ('neck', 'Neck', 0.0, 0.09, 0.14, 'n'), ('head', 'Head', 0.05, 0.12, 0.24, 'h')]
for s in ('Left', 'Right'):
    PARTS.append((s.lower() + ' upper arm', s + 'Arm', 0.0, 0.301, 0.16, 'a'))
for s in ('Left', 'Right'):
    PARTS.append((s.lower() + ' forearm', s + 'ForeArm', 0.0, 0.261, 0.13, 'a'))
for s in ('Left', 'Right'):
    PARTS.append((s.lower() + ' hand', s + 'Hand', 0.02, 0.10, 0.13, 'd'))
for s in ('Left', 'Right'):
    PARTS.append((s.lower() + ' thigh', s + 'UpLeg', 0.0, 0.436, 0.20, 'l'))
for s in ('Left', 'Right'):
    PARTS.append((s.lower() + ' shin', s + 'Leg', 0.0, 0.398, 0.15, 'l'))
for s in ('Left', 'Right'):
    PARTS.append((s.lower() + ' foot', s + 'Foot', 0.0, s + 'Toe', 0.14, 'f'))
ROUND, CAP = 32, 6
PART = []
for name, bone, a, b, far, group in PARTS:
    b_ = B[bone]
    A = [a, 0.0, 0.0]
    E = local(b_, REST[B[b]][9:]) if isinstance(b, str) else [b, 0.0, 0.0]
    if group == 'f': E = [0.8 * x for x in E]
    L = math.sqrt(sum((E[i] - A[i]) ** 2 for i in range(3)))
    u = unit([E[i] - A[i] for i in range(3)])
    v = unit([(0.0, 1.0, 0.0)[i] - u[1] * u[i] for i in range(3)])
    rows = max(1, int(math.ceil(L / 0.022)))
    PART.append(dict(name=name, bone=b_, a=A, u=u, v=v, w=cross(u, v), length=L, cells=rows, rows=rows + 1 + 2 * CAP, far=far, group=group))


def part_of(bone):  # the part whose bone it is or hangs from
    while bone >= 0:
        for k, p in enumerate(PART):
            if p['bone'] == bone: return k
        bone = PARENT[bone]
    return 0


OF = [part_of(b) for b in range(len(NAMES))]
NEAR = {}  # whose triangles a part's own stretch is made from
for k, p in enumerate(PART):
    same = [j for j, q in enumerate(PART) if q['group'] == p['group'] and (p['group'] == 't' or q['name'].split()[0] == p['name'].split()[0])]
    if p['group'] == 't': same += [4] if p['name'] == 'chest' else []
    if p['group'] == 'd': same = [k, k - 2]
    if p['group'] == 'f': same = [k, k - 2]
    if p['name'] == 'neck': same = [4, 5, 3]
    if p['name'] == 'head': same = [5, 4]
    NEAR[k] = set(same)


def where(p, q):  # a place in the bone's own space -> (row, round, out)
    d = [q[i] - p['a'][i] for i in range(3)]
    s = dot(d, p['u'])
    x, y = dot(d, p['v']), dot(d, p['w'])
    r = math.hypot(x, y)
    th = math.atan2(y, x) / (2 * math.pi) * ROUND
    if s < 0: return CAP - math.atan2(-s, r) / (math.pi / 2) * CAP, th, math.hypot(s, r)
    if s > p['length']:
        s -= p['length']
        return CAP + p['cells'] + math.atan2(s, r) / (math.pi / 2) * CAP, th, math.hypot(s, r)
    return CAP + s / p['length'] * p['cells'], th, r


def mesh(name, lod):  # every vertex once for each colour section: place, [(bone, weight)]; triangles
    m = load(name, 2 * lod)
    V, T = [], []
    seen = set()
    for S in m['sections']:
        key = (S['vb'], S['nv'], S['stride'])
        c = m['c']
        at = {u: (f, o) for u, f, o, _ in S['decl']}
        if 2 not in at or not S['bones']: continue
        ix = struct.unpack_from('<%dH' % S['count'], c, m['vbytes'] + S['start'] * 2)
        if at.get(33) is None and at.get(30) is None and len(m['sections']) > 1: continue  # (the depth pass's)
        if key in seen: continue
        seen.add(key)
        base = len(V)
        for v in range(S['nv']):
            o = S['vb'] + v * S['stride']
            p = [H[x] for x in struct.unpack_from('<3H', c, o)]
            bones = c[o + at[2][1]:o + at[2][1] + 4]
            w = c[o + at[4][1]:o + at[4][1] + 4] if 4 in at else b'\xff\0\0\0'
            n = float(sum(w)) or 1.0
            V.append((p, [(S['bones'][bones[i]] if bones[i] < len(S['bones']) else S['bones'][0], w[i] / n) for i in range(4) if w[i]]))
        T += [(base + ix[i], base + ix[i + 1], base + ix[i + 2]) for i in range(0, len(ix), 3)]
    return m, V, T


def shapes(V, T):
    main = [max(w, key=lambda x: x[1])[0] if w else 0 for _, w in V]
    fine = [{} for _ in PART]  # part -> (row third, round third) -> how far out at the most, by its own triangles or a neighbour's
    for a, b, c in T:
        A, Bp, C = V[a][0], V[b][0], V[c][0]
        votes = [OF[main[i]] for i in (a, b, c)]
        his = max(set(votes), key=votes.count)
        size = max(math.dist(A, Bp), math.dist(Bp, C), math.dist(C, A))
        n = min(max(1, int(math.ceil(size / 0.006))), 40)
        points = [[(A[k] * (n - i - j) + Bp[k] * i + C[k] * j) / n for k in range(3)] for i in range(n + 1) for j in range(n + 1 - i)]
        for k, p in enumerate(PART):
            if his not in NEAR[k]: continue
            for q in points:
                row, th, out = where(p, local(p['bone'], q))
                if out > p['far']: continue
                cap = row < CAP or row > CAP + p['cells']
                if cap and his != k: continue
                key = (int(math.floor(row * 3 + 0.5)), int(math.floor(th * 3 + 0.5)) % (3 * ROUND))
                if out > fine[k].get(key, 0.0): fine[k][key] = out
    made = {}
    for k, p in enumerate(PART):
        f = fine[k]
        rows = p['rows']
        body = [x for x in f if 3 * CAP <= x[0] <= 3 * (CAP + p['cells'])]
        if len(body) < 0.02 * 3 * ROUND * (3 * p['cells'] + 1): continue
        g = [[None] * ROUND for _ in range(rows)]
        for r in range(rows):
            for t in range(ROUND):
                got = [f[key] for i in (-1, 0, 1) for j in (-1, 0, 1) for key in [(3 * r + i, (3 * t + j) % (3 * ROUND))] if key in f]
                if got: g[r][t] = 0.5 * (sum(got) / len(got) + max(got))
        # what's missing: a gap of a cell or two in it closed; where the mesh isn't at all, nothing (another he wears is there)
        for r in range(CAP, CAP + p['cells'] + 1):
            row = g[r][:]
            for t in range(ROUND):
                if row[t] is None:
                    l = next((i for i in range(1, 5) if g[r][(t - i) % ROUND] is not None), 0)
                    h = next((i for i in range(1, 5) if g[r][(t + i) % ROUND] is not None), 0)
                    row[t] = (g[r][(t - l) % ROUND] * h + g[r][(t + h) % ROUND] * l) / (l + h) if l and h and l + h <= 5 else None
            g[r] = row
        for r in range(CAP, CAP + p['cells'] + 1):
            for t in range(ROUND):
                if g[r][t] is None:
                    ends = [g[i][t] for i in (r - 1, r + 1) if CAP <= i <= CAP + p['cells'] and g[i][t]]
                    g[r][t] = sum(ends) / 2 if len(ends) == 2 else 0.0
        for end in (0, 1):  # its two ends: by its own surface there, else shut low over the joint (inside its neighbour, or round a bent joint)
            edge = g[CAP] if end == 0 else g[CAP + p['cells']]
            inner = p['group'] == 't' and not (p['name'] == 'pelvis' and end == 0) and not (p['name'] == 'chest' and end == 1)
            high = 0.04 if inner else 0.08 if p['group'] == 't' else 1.0
            shut = False
            for i in range(1, CAP + 1):
                r = CAP - i if end == 0 else CAP + p['cells'] + i
                own = [t for t in range(ROUND) if g[r][t] is not None]
                shut = shut or inner or (len(own) < ROUND // 3 and (i < 3 or not own and i < CAP))
                up = i / CAP * math.pi / 2
                if not shut:
                    # His own skin over it: where no point of it was met, between those beside it (over the crown they lie further apart than the cells are wide), at the very middle
                    # as the ones round it. (It was the edge's width there: a spike of 4 cm on every head and helmet, 2026-12-24.)
                    if own:
                        mean = [g[r][t] for t in own]
                        was = g[r][:]
                        for t in range(ROUND):
                            if was[t] is None:
                                l = next(j for j in range(1, ROUND + 1) if was[(t - j) % ROUND] is not None)
                                h = next(j for j in range(1, ROUND + 1) if was[(t + j) % ROUND] is not None)
                                g[r][t] = (was[(t - l) % ROUND] * h + was[(t + h) % ROUND] * l) / (l + h)
                        if i == CAP: g[r] = [sum(mean) / len(mean)] * ROUND
                    else:
                        beside = g[r + 1 if end == 0 else r - 1]
                        g[r] = [sum(beside) / ROUND] * ROUND
                    continue
                for t in range(ROUND):
                    if edge[t] < 0.02:
                        g[r][t] = g[r][t] or 0.0
                        continue
                    g[r][t] = 1.0 / math.sqrt((math.cos(up) / edge[t]) ** 2 + (math.sin(up) / min(high, edge[t])) ** 2)
                if i == CAP: g[r] = [sum(g[r]) / ROUND if min(edge) > 0.02 else min(g[r])] * ROUND
        made[k] = g
    return made


def kept(short):  # a mesh as main below wrote it: what mesh() gave
    d = open(os.path.join(SURVEY, short + '.bin'), 'rb').read()
    nv, nt = struct.unpack_from('<II', d, 0)
    V = []
    for i in range(nv):
        x = struct.unpack_from('<3f4H4f', d, 8 + 36 * i)
        V.append((list(x[:3]), [(x[3 + k], x[7 + k]) for k in range(4) if x[7 + k]]))
    return V, [struct.unpack_from('<3I', d, 8 + 36 * nv + 12 * i) for i in range(nt)]


LEAVE = ('arms/', 'parachute', 'deadposes', 'nukebag', 'chemlights', 'whistler', 'interrogator', 'sp_halo', 'riggedhelmet', 'pilot_gear_mesh', 'swat_fullbody', '/gasmask01/')
if __name__ == '__main__' and AGAIN:
    import pickle
    _, old, draws, _ = pickle.load(open(os.path.join(SURVEY, 'shapes.pickle'), 'rb'))
    done = []
    for short, kind, _ in old:
        done.append((short, kind, shapes(*kept(short))))
        print(short, flush=True)
    pickle.dump((PART, done, draws, REST), open(os.path.join(SURVEY, 'shapes.pickle'), 'wb'))
elif __name__ == '__main__':
    os.makedirs(SURVEY, exist_ok=True)
    res, chunks, ebx = scan(); cat = catalogue()
    names = [n for n in sorted(res) if n.startswith('characters/') and n.endswith('_mesh') and res[n][0] == 0x49b156d4 and not any(x in n for x in LEAVE)]
    with open(os.path.join(SURVEY, 'skeleton.bin'), 'wb') as f:
        f.write(struct.pack('<I', len(NAMES)))
        for i in range(len(NAMES)): f.write(struct.pack('<i12f', PARENT[i], *REST[i]))
    done, draws = [], []
    for n in names:
        short = n.split('/')[-1][:-5]
        try: m, V, T = mesh(n, 0)
        except Exception as e: print('NOT READ', n, repr(e)); continue
        made = shapes(V, T)
        kind = 0 if any(x in n for x in ('upperbody', 'body_mesh', '_ub', 'fullbody')) and 'lowerbody' not in n else 1 if any(x in n for x in ('lowerbody', '_lb', 'lb0')) else 3 if 'headgear' in n or 'helmet' in n else 2
        print(short, 'UPPER LOWER HEAD ON'.split()[kind], len(V), len(T), ' '.join('%s %.0f' % (PART[k]['name'], 1000 * sum(map(sum, g[CAP:-CAP])) / (len(g) - 2 * CAP) / ROUND) for k, g in made.items()), flush=True)
        if not made: continue
        with open(os.path.join(SURVEY, short + '.bin'), 'wb') as f:
            f.write(struct.pack('<II', len(V), len(T)))
            for p, w in V:
                w = (w + [(0, 0.0)] * 4)[:4]
                f.write(struct.pack('<3f4H4f', *p, *[x[0] for x in w], *[x[1] for x in w]))
            for t in T: f.write(struct.pack('<3I', *t))
        for lod in range(5):
            try: d = load(n, 2 * lod)
            except Exception: break
            for s in d['sections']:
                if s['bones'] and s['count'] >= 60: draws.append((s['count'], s['start'], len(done), s['bones'][0]))
        done.append((short, kind, made))
    import pickle
    pickle.dump((PART, done, draws, REST), open(os.path.join(SURVEY, 'shapes.pickle'), 'wb'))
    print(len(done), 'meshes', len(draws), 'draws')
