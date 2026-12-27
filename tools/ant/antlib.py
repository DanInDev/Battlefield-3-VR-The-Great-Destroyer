# The game's packed first-person animations, read from an inflated ANT package (GD.STRM / GD.REFL / GD.DATA). Python 3 alone, no libraries.
# docs/research/ant-clips.md has the format and the proof. objects(d): each object as a dict of its fields (an array: (count, where)).
# clip(d, v): a DctAnimationAsset's keys or a FrameAnimationAsset's one pose: (frame numbers at 30 a second, [key][channel] = (x, y, z, w)), the
# quaternions' channels first, then the vectors'. What each channel is: rig.py's CHANNELS (makerig.py).
import math, struct

def u32(d, p): return struct.unpack_from('<I', d, p)[0]
def cstr(d, p): return d[p:d.index(b'\0', p)].decode('latin1')

def classes(d):  # GD.REFL: class hash -> (name, size, {field: (offset, size, is array, type hash)})
    base = d.find(b'GD.REFLl') + 16
    out = {}
    for i in range(u32(d, base)):
        r = base + u32(d, base + 8 + 8 * i)
        h = struct.unpack_from('<8I', d, r)
        s = r + h[4]
        fields = {}
        for k in range(max(0, (h[4] - 32) // 32)):
            t, size, off, no, cnt = struct.unpack_from('<5I', d, r + 32 + 32 * k)
            fields[cstr(d, s + no) if no < h[5] else '?%d' % k] = (off, size, bool(cnt >> 16), t)
        out[h[7]] = (cstr(d, s + 1) if h[0] else '', h[2], fields)
    return out

def read_fields(d, cls, o0, b):  # an object's fields: o0 its block's start (what its places count from), b its first field
    v = {}
    for f, (off, size, arr, t) in cls[2].items():
        if b + off + min(size, 16) > len(d): continue
        if arr: v[f] = (u32(d, b + off), o0 + u32(d, b + off + 8))
        elif f == '__name': v['name'] = cstr(d, o0 + u32(d, b + off + 8)) if u32(d, b + off) else ''
        elif f == '__base': v['base'] = u32(d, b + off)
        elif size == 16: v[f] = d[b + off:b + off + 16].hex()
        elif size <= 4: v[f] = int.from_bytes(d[b + off:b + off + size], 'little')
    return v

def objects(d, wanted=None):
    C = classes(d)
    p = d.find(b'GD.STRM')
    while p + 20 <= len(d) and d[p:p + 3] == b'GD.':
        tag, n = d[p + 3:p + 7], u32(d, p + 8)
        if tag == b'DATA' and u32(d, p + 0x20) in C:
            cls = C[u32(d, p + 0x20)]
            if wanted is None or cls[0] in wanted:
                o0 = p + 0x10
                v = read_fields(d, cls, o0, p + 0x30)
                v.update(cls=cls[0], at=p, size=n)
                if v.get('base'):  # what every animation has (AnimationAsset: CodecType, AnimId, TrimOffset, EndFrame, Additive, ChannelToDofAsset)
                    q = o0 + v['base']
                    h = u32(d, q + 0x10) if q + 0x14 <= len(d) else 0
                    if h in C:
                        for f, x in read_fields(d, C[h], o0, q + 0x20).items(): v.setdefault(f, x)
                yield v
        p += 16 if tag == b'STRM' else n

class Bits:  # most significant bit first, two's complement
    def __init__(s, b): s.x, s.n, s.p = int.from_bytes(b, 'big'), len(b) * 8, 0
    def get(s, n):
        if n == 0: return 0
        r = (s.x >> (s.n - s.p - n)) & ((1 << n) - 1)
        s.p += n
        return r - (1 << n) if r >> (n - 1) else r

COS = [[math.cos(math.pi * (2 * k + 1) * j / 16) for j in range(8)] for k in range(8)]
SCALE = 16384.0

def dct(d, v):
    if v['QuantizeMultSubblock'] != 0:
        raise ValueError('%s: quantized by %d/%d, not a block\'s alone as this reader knows' % (v.get('name'), v['QuantizeMultBlock'], v['QuantizeMultSubblock']))
    MB = v['QuantizeMultBlock']  # (4096 in the guns' clips; the jet's scenes have others: their turns come out a unit's length within 0.0007 with it)
    c, o = v['BitsPerSubblock']
    W = struct.unpack_from('<%dH' % c, d, o)
    ca = v['CatchAllBitCount']
    c, o = v['DofTableDescBytes']
    T = [x >> 4 for x in d[o:o + c]]  # how many coefficients each channel has: 0 (it never moves) to 8
    base = list(zip(*[struct.unpack_from('<%dh' % len(T), d, v['DeltaBase' + a][1]) for a in 'XYZW']))
    c, o = v['Data']
    bits = Bits(d[o:o + c])
    out = []
    for b in range((v['NumKeys'] + 7) // 8):  # blocks of 8 keys
        i = 0
        fr = [[None] * len(T) for _ in range(8)]
        for q, t in enumerate(T):
            co = []
            for j in range(t):  # the first block leaves coefficient 0 out (it is the base); later ones give it from the base
                w = W[i + j]
                co.append([0] * 4 if b == 0 and j == 0 else [bits.get(ca if (w >> k & 15) == 15 else w >> k & 15) for k in (12, 8, 4, 0)])
            i += t
            for k in range(8):
                fr[k][q] = tuple((base[q][a] + (co[0][a] if t else 0) + 2 * sum(COS[k][j] * co[j][a] for j in range(1, t))) / SCALE * 4096.0 / MB for a in range(4))
        out += fr
    if bits.p > bits.n: raise ValueError('%s: read %d bits of %d' % (v.get('name'), bits.p, bits.n))
    c, o = v['KeyTimes']
    return list(struct.unpack_from('<%dH' % c, d, o)), out[:v['NumKeys']]

def curves(d, v):  # a CurveAnimationAsset's: plain floats by channel, three angles for a turn (about x, then y, then z), the still ones once
    nq, nv = counts(v)
    n = nq + nv
    ints = lambda f: struct.unpack_from('<%dH' % v[f][0], d, v[f][1])
    floats = lambda f: struct.unpack_from('<%df' % v[f][0], d, v[f][1])
    moving, values = ints('ChannelOffsets'), floats('Values')
    row = [0.] * (4 * n)
    for i, x in zip(ints('ConstOffsets'), floats('Consts')): row[i] = x
    times = list(ints('Keys'))
    if len(values) != len(times) * len(moving): raise ValueError('%s: %d values for %d keys of %d' % (v['name'], len(values), len(times), len(moving)))
    keys = []
    for k in range(len(times)):
        for j, i in enumerate(moving): row[i] = values[k * len(moving) + j]
        key = [tuple(row[4 * i:4 * i + 4]) for i in range(n)]
        for i in range(nq):
            (a, b, c, _), h = key[i], .5
            sx, cx, sy, cy, sz, cz = math.sin(a * h), math.cos(a * h), math.sin(b * h), math.cos(b * h), math.sin(c * h), math.cos(c * h)
            key[i] = (sx * cy * cz - cx * sy * sz, cx * sy * cz + sx * cy * sz, cx * cy * sz - sx * sy * cz, cx * cy * cz + sx * sy * sz)
        keys.append(key)
    return times, keys
def clip(d, v):
    if v['cls'] == 'DctAnimationAsset': return dct(d, v)
    if v['cls'] == 'FrameAnimationAsset':
        c, o = v['Data']
        f = struct.unpack_from('<%df' % c, d, o)
        return [0], [[tuple(f[4 * i:4 * i + 4]) for i in range(c // 4)]]
    if v['cls'] == 'CurveAnimationAsset': return curves(d, v)
    if v['cls'] == 'RawAnimationAsset':  # plain floats, a pose a key; the quaternions whole, the vectors by fours too
        n = v['QuatCount'] + v['Vec3Count']
        c, o = v['Data']
        f = struct.unpack_from('<%df' % c, d, o)
        c, o = v['KeyTimes']
        return list(struct.unpack_from('<%dh' % c, d, o)), [[tuple(f[4 * (k * n + i):4 * (k * n + i) + 4]) for i in range(n)] for k in range(v['NumKeys'])]
    raise ValueError(v['cls'])
def counts(v):
    for q, p in (('NumQuats', 'NumVec3'), ('QuatCount', 'Vec3Count'), ('NumRotations', 'NumVectors')):
        if q in v: return v[q], v[p]

# ---- 3x4s (rows: turn | place), as the mod's recordings have them
ID = (1., 0., 0., 0., 0., 1., 0., 0., 0., 0., 1., 0.)
def mul(a, b):
    r = []
    for i in range(3):
        for j in range(4):
            r.append(a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j] + (a[i * 4 + 3] if j == 3 else 0.))
    return tuple(r)
def inv(m):
    r = [0.] * 12
    for i in range(3):
        for j in range(3): r[i * 4 + j] = m[j * 4 + i]
    for i in range(3): r[i * 4 + 3] = -(r[i * 4] * m[3] + r[i * 4 + 1] * m[7] + r[i * 4 + 2] * m[11])
    return tuple(r)
def quat(q, t=(0., 0., 0.)):
    x, y, z, w = q
    n = math.sqrt(x * x + y * y + z * z + w * w) or 1.
    x, y, z, w = x / n, y / n, z / n, w / n
    return (1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w), t[0],
            2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w), t[1],
            2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y), t[2])
def apply(m, p): return tuple(m[i * 4] * p[0] + m[i * 4 + 1] * p[1] + m[i * 4 + 2] * p[2] + m[i * 4 + 3] for i in range(3))
def place(m): return (m[3], m[7], m[11])
def dist(a, b): return math.sqrt(sum((x - y) ** 2 for x, y in zip(a, b)))
def angle(a, b):  # degrees between two turns
    r = mul(inv(a), b)
    s = math.sqrt((r[9] - r[6]) ** 2 + (r[2] - r[8]) ** 2 + (r[4] - r[1]) ** 2)
    return math.degrees(math.atan2(s, r[0] + r[5] + r[10] - 1))
