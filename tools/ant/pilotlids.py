# The open rings of the pilot's mesh closed: src/jetwholelids.h, which of the mesh's own points close them. No point of the mesh is written there: its number in its draw's vertices, and what's
# the mod's own (the lid's light, its place on the texture); the running mod takes the rest from the game's own buffer (src/jetwholedraw.h).
# python -I -B tools/ant/pilotlids.py <mesh.pkl: 'c' the chunk, 'vbytes', 'sections' with start, count, vb, nv, stride, bones> <src folder> [build\survey: the tests' pilotlids.bin, her
# suit's and her sleeves' own vertices up to the last one used, into it (never tracked)]
# Her suit ends at the throat and at both armholes in an open ring, her sleeves at their tops: the flat game's camera never sees into them. Each ring is closed by the triangles over it with the least
# area, in the colour draw that has it from its own points (their place, bones and weights the game's; their places on the texture drawn together inside one large triangle of the cloth beside
# the ring, their light the lid's), in the body's depth draw from that draw's own copies of the same points: the same triangles in the same order, so the same depth.
import pickle, struct, sys, collections, functools, math
H = [struct.unpack('<e', struct.pack('<H', x))[0] for x in range(65536)]
m = pickle.load(open(sys.argv[1], 'rb')); c = m['c']
half = lambda x: struct.unpack('<H', struct.pack('<e', x))[0]
sub = lambda a, b: [a[i] - b[i] for i in range(3)]
dot = lambda a, b: sum(a[i] * b[i] for i in range(3))
cross = lambda a, b: [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]
norm = lambda a: [x / math.sqrt(dot(a, a)) for x in a]

def section(s):
    S = m['sections'][s]
    ix = struct.unpack_from('<%dH' % S['count'], c, m['vbytes'] + S['start'] * 2)
    raw = [c[S['vb'] + v * S['stride']:S['vb'] + (v + 1) * S['stride']] for v in range(S['nv'])]
    return S, ix, raw
def rings(ix, raw):  # the open edges as rings of places, the way round that the cloth's own triangles have them
    key = [r[:6] for r in raw]
    have = set(); first = {}
    for v, k in enumerate(key): first.setdefault(k, v)
    for t in range(0, len(ix), 3):
        for e in range(3): have.add((key[ix[t + e]], key[ix[t + (e + 1) % 3]]))
    nxt = {a: b for a, b in have if (b, a) not in have and a != b}
    seen = set(); out = []
    for a in nxt:
        if a in seen: continue
        L = []
        while a in nxt and a not in seen: seen.add(a); L.append(a); a = nxt[a]
        out.append(L)
    return out, first
place = lambda k: [H[x] for x in struct.unpack('<3H', k[:6])]
def mid(L): p = [place(k) for k in L]; return [sum(q[i] for q in p) / len(p) for i in range(3)]
def bones(S, r): return sorted((S['bones'][r[8 + j]], r[12 + j]) for j in range(4) if r[12 + j])

def cover(L):  # the triangles over the ring with the least area, wound against the ring's way (as cloth beside it is)
    p = [place(k) for k in L]
    area = lambda i, j, k: math.sqrt(dot(*[cross(sub(p[j], p[i]), sub(p[k], p[i]))] * 2)) / 2
    @functools.lru_cache(None)
    def best(i, j):
        if j - i < 2: return 0.0, ()
        return min(((best(i, k)[0] + best(k, j)[0] + area(i, k, j)), best(i, k)[1] + best(k, j)[1] + ((i, j, k),)) for k in range(i + 1, j))
    return best(0, len(L) - 1)

# which: the ring's middle, the colour draw, its light turned into her (the throat: seen as a collar's inside), the point it begins with
WANT = [('the suit at the throat', 0, (-.004, 1.53, -.039), True, 2313), ('the suit at her left arm', 0, (.173, 1.43, -.052), False, 203), ('the suit at her right arm', 0, (-.173, 1.436, -.052), False, 1157),
        ('the left sleeve\'s top', 1, (.153, 1.45, -.056), False, 2630), ('the right sleeve\'s top', 1, (-.153, 1.45, -.056), False, 3160)]
D, dix, draw = section(3); depth, dfirst = rings(dix, draw)
points = []; lights = []; most = [0, 0]; colour = {0: [], 1: []}; dark = []; said = []
for name, s, at, inward, begins in WANT:
    S, ix, raw = section(s); R, first = rings(ix, raw)
    close = lambda R: min(R, key=lambda L: sum((mid(L)[i] - at[i]) ** 2 for i in range(3)))
    L = close(R); i = L.index(raw[begins][:6]); L = L[i:] + L[:i]; assert max(abs(mid(L)[i] - at[i]) for i in range(3)) < .003, (name, mid(L))
    assert set(L) == set(close(depth)) and all(bones(S, raw[first[k]]) == bones(D, draw[dfirst[k]]) for k in L), name
    size, tris = cover(L)
    n = [0, 0, 0]
    for t in tris:
        q = [place(L[i]) for i in t]; x = cross(sub(q[1], q[0]), sub(q[2], q[0])); n = [n[i] + x[i] for i in range(3)]
    n = norm(n); u = norm(cross([0, 0, 1] if abs(n[2]) < .8 else [0, 1, 0], n)); w = cross(n, u)
    # the cloth's triangle beside it with the most of the texture in it: the middle of the circle inside
    uv = lambda v: [H[x] for x in struct.unpack('<2H', raw[v][32:36])]
    def inside(t):
        q = [uv(v) for v in t]; l = [math.dist(q[(i + 1) % 3], q[(i + 2) % 3]) for i in range(3)]; per = sum(l) or 1
        a = abs((q[1][0] - q[0][0]) * (q[2][1] - q[0][1]) - (q[2][0] - q[0][0]) * (q[1][1] - q[0][1])) / 2
        return 2 * a / per, [sum(l[i] * q[i][k] for i in range(3)) / per for k in range(2)]
    ts = [t for t in (ix[i:i + 3] for i in range(0, len(ix), 3)) if all(math.dist(place(raw[v]), mid(L)) < .22 for v in t)]
    r, cloth = max(inside(t) for t in ts)
    flat = [(dot(sub(place(k), mid(L)), u), dot(sub(place(k), mid(L)), w)) for k in L]; far = max(math.hypot(*f) for f in flat)
    base = len(points)
    light = [-x for x in n] if inward else n
    for k, f in zip(L, flat):
        points.append((first[k], *[half(cloth[i] + f[i] / far * r * .9) for i in range(2)])); most[s] = max(most[s], first[k] + 1)
    lights.append((s, base, len(L), [half(x) for x in light + [1] + u + [1]]))
    colour[s] += [base + i for t in tris for i in t]; dark += [dfirst[L[i]] for t in tris for i in t]
    said.append('%s: %d points, %d triangles, %.0f square centimetres' % (name, len(L), len(tris), size * 1e4))
    print(said[-1], 'normal', [round(x, 2) for x in n], 'cloth', [round(x, 3) for x in cloth], 'r', round(r, 4))
o = ['#pragma once', '// Made by tools/ant/pilotlids.py from her mesh (pilotarms.h): the open rings of her suit and sleeves closed with their own points. Not to be changed by hand.', '//   ' + '\n//   '.join(said), '',
     '#include <cstdint>', '', 'namespace jetwhole {', '', '// A point of a lid: which of its draw\'s vertices it is (its place, its bones and their weights are the game\'s own, in the game\'s buffer alone), and the lid\'s own place on the texture (half floats).',
     'struct LidPoint {', '    uint16_t at, cloth[2];', '};', 'inline constexpr LidPoint kLidPoint[] = {']
for i in range(0, len(points), 8): o.append('    ' + ' '.join('{%d, {0x%04X, 0x%04X}},' % p for p in points[i:i + 8]))
o += ['};', '// Each lid: its draw (0 the suit, 1 the sleeves), its first point and how many, and its light, the lid\'s own: the way out of it and along it (half floats).',
      'struct LidRing {', '    uint8_t section, first, count;', '    uint16_t light[8];', '};', 'inline constexpr LidRing kLidRing[] = {']
for s, base, n, l in lights: o.append('    {%d, %d, %d, {%s}},' % (s, base, n, ', '.join('0x%04X' % x for x in l)))
o += ['};']
def table(name, l):
    o.append('inline constexpr uint16_t %s[] = {' % name)
    for i in range(0, len(l), 24): o.append('    ' + ', '.join(map(str, l[i:i + 24])) + ',')
    o.append('};')
o.append('// The triangles: the suit\'s and the sleeves\' by the points above, the body\'s depth draw\'s by its own points, in the same order.')
table('kLidSuit', colour[0]); table('kLidSleeves', colour[1]); table('kLidDepth', dark)
o += ['', '}  // namespace jetwhole', '']
open(sys.argv[2] + '/jetwholelids.h', 'w', encoding='utf-8', newline='\r\n').write('\n'.join(o))
if len(sys.argv) > 3:
    with open(sys.argv[3] + '/pilotlids.bin', 'wb') as f:
        f.write(b'PSL1')
        for s in (0, 1): S, ix, raw = section(s); d = b''.join(raw[:most[s]]); f.write(struct.pack('<I', len(d)) + d)
