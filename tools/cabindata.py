# The tank's cabin's file (src/cabinfile.h, docs/research/tank-cabin.md) made from the game's own files, which are only read: the tank's inside, its two control
# sticks, the toy dinosaur, the player's gloves and arms. The mod makes the very same bytes itself on a player's PC (src/cabinmake.cpp): this is where the
# places in the game's files come from that it goes by (--table), and what its test compares with.
#   python -I -B cabindata.py <the game's folder> <out: cabin.bin> [--table <out: src/cabinaddr.h>] [--cache <the catalogue's names, kept by a run before>]
import hashlib, math, os, struct, sys, types, zlib

HERE = os.path.dirname(os.path.abspath(__file__))
TANK = 'vehicles/m1a2/m1abrams_sp007_mesh'
TOY = 'animations/characters/sp/sp_tankb/killingmiller/dinotoy_weapon_mesh'
ARMS = 'characters/arms/arms1p_bareglove03/arms1p_bareglove03_mesh'
SKELETON = 'animations/skeletons/venice1pske01'


def reader(game, cache=None):  # tools/meshtris.py with the game's catalogue read
    m = types.ModuleType('meshtris')
    kept, sys.argv = sys.argv, ['meshtris', game]
    exec(compile(open(os.path.join(HERE, 'meshtris.py'), encoding='utf-8').read(), 'meshtris', 'exec'), m.__dict__)
    sys.argv = kept
    if cache:
        import pickle
        m.res, m.chunks, m.ebx, m.cat = pickle.load(open(cache, 'rb'))
    else:
        m.res, m.chunks, m.ebx = m.scan()
        m.cat = m.catalogue()
    return m


# The bytes behind a key: a row of blocks (big-endian: u32 the size out, u16 the kind, u16 the size stored). A small mip's block is a zlib stream even where that
# is longer than the plain bytes would be, so the stream itself is asked.
def unblocked(mt, key):
    b, out, at = mt.raw(key), bytearray(), 0
    while at + 8 <= len(b):
        full, kind, stored = struct.unpack_from('>IHH', b, at)
        at += 8
        take = stored or full
        piece = b[at:at + take]
        at += take
        if piece[:2] in (b'\x78\xda', b'\x78\x9c', b'\x78\x01', b'\x78\x5e'):
            try:
                plain = zlib.decompressobj().decompress(piece)
            except zlib.error:
                plain = b''
            if len(plain) == full:
                piece = plain
        if len(piece) != full:
            raise SystemExit('a block of %d bytes gives %d' % (full, len(piece)))
        out += piece
    return bytes(out)


# A texture: its header is u32 version (10), kind, format, flags (2: sRGB), u16 width, height, depth, slices, u16, u8 mips, u8, then the guid of the chunk with all
# its mips, their sizes, and the chunk's size. Formats: 0 and 18 BC1, 2 BC3, 10 one byte, 17 BC5 -> DXGI's numbers.
DXGI = {0: (71, 8), 18: (71, 8), 2: (77, 16), 17: (83, 16), 10: (61, 0)}


def texture(mt, name):
    b = mt.payload(mt.res[name][1])
    version, kind, fmt, flags = struct.unpack_from('<4I', b, 0)
    w, h, depth, slices = struct.unpack_from('<4H', b, 16)
    mips, guid = b[26], bytes(b[28:44])
    size = struct.unpack_from('<I', b, 104)[0]
    if version != 10 or kind or fmt not in DXGI or depth != 1 or slices != 1:
        raise SystemExit('a texture of an unknown kind: ' + name)
    data = unblocked(mt, mt.chunks[guid])
    form, each = DXGI[fmt]
    want = sum((max(1, (w >> k) + 3 >> 2) * max(1, (h >> k) + 3 >> 2) * each) if each else max(1, w >> k) * max(1, h >> k) for k in range(mips))
    if len(data) != size or size != want:
        raise SystemExit('%s: %d bytes, its header says %d, its mips need %d' % (name, len(data), size, want))
    return (name.split('/')[-1], form, w, h, mips, 1 if flags & 2 else 0, data)


# ---- The game's vertices, in cabin space: half a turn about y from the mesh's own axes. All sums in doubles, in this order: cabinmake.cpp does the same.
def unit(v):
    n = math.sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2])
    return (v[0] / n, v[1] / n, v[2] / n) if n > 0.0 else (0.0, 1.0, 0.0)


def turned(v):
    return (0.0 - v[0], v[1], 0.0 - v[2])


# The game's shaders take the tangent the other way round: the file's runs along the texture's u, and cross(normal, tangent) * sign up the picture (against its
# v), so that a normal map's red and green lean along the two as they stand.
def backwards(v):
    return (0.0 - v[0], 0.0 - v[1], 0.0 - v[2])


class Corner:  # one vertex; uv2: the second place in the textures, the game's two half floats as they are
    __slots__ = ('at', 'normal', 'tangent', 'sign', 'uv', 'bone', 'weight', 'uv2')

    def __init__(s, at, normal, tangent, sign, uv, bone=(0, 0, 0, 0), weight=(255, 0, 0, 0), uv2=0):
        s.at, s.normal, s.tangent, s.sign, s.uv, s.bone, s.weight, s.uv2 = at, normal, tangent, sign, uv, bone, weight, uv2


def corners(mt, m, s, bone_of=None):  # a section's vertices; bone_of: the skeleton's bone -> the file's
    S = m['sections'][s]
    c, H, at = m['c'], mt.H, {u: o for u, f, o, _ in S['decl']}
    out, parts = [], []
    for v in range(S['nv']):
        o = S['vb'] + v * S['stride']
        half = lambda k, n: [H[x] for x in struct.unpack_from('<%dH' % n, c, o + k)]
        p, n, t = half(at[1], 3), half(at[6], 3), half(at[7], 3)
        sign, uv = half(at[9], 1)[0], half(at[33], 2)
        part, bone, weight = -1, (0, 0, 0, 0), (255, 0, 0, 0)
        if bone_of is not None:
            weight = tuple(c[o + at[4]:o + at[4] + 4])
            bone = tuple(bone_of[S['bones'][b]] if w else 0 for b, w in zip(c[o + at[2]:o + at[2] + 4], weight))
        elif m['parts']:
            part = c[o + at[2]]
            r = m['parts'][2][part]
            p = [p[0] * r[i] + p[1] * r[4 + i] + p[2] * r[8 + i] + r[12 + i] for i in range(3)]
            n = [n[0] * r[i] + n[1] * r[4 + i] + n[2] * r[8 + i] for i in range(3)]
            t = [t[0] * r[i] + t[1] * r[4 + i] + t[2] * r[8 + i] for i in range(3)]
        second = struct.unpack_from('<I', c, o + at[34])[0] if 34 in at else 0
        out.append(Corner(turned(p), turned(unit(n)), backwards(turned(unit(t))), 1.0 if sign > 0.0 else -1.0, (uv[0], uv[1]), bone, weight, second))
        parts.append(part)
    ix = struct.unpack_from('<%dH' % S['count'], c, m['vbytes'] + S['start'] * 2)
    return out, parts, [(ix[i], ix[i + 1], ix[i + 2]) for i in range(0, len(ix), 3)]


class Mesh:
    def __init__(s, name):
        s.name, s.v, s.ix, s.sections = name, [], [], []

    # triangles of a list of corners; only the corners they use, in the order they come. turn: a corner made another one (mirrored: the triangles turned round)
    def add(s, material, part, V, T, change=None, mirrored=False):
        first, new = len(s.ix), {}
        for t in T:
            for i in ((t[0], t[2], t[1]) if mirrored else t):
                k = new.get(i)
                if k is None:
                    k = new[i] = len(s.v)
                    s.v.append(change(V[i]) if change else V[i])
                s.ix.append(k)
        if s.sections and s.sections[-1][0] == material and s.sections[-1][3] == part:
            _, first, _, _ = s.sections.pop()
        if len(s.ix) > first:
            s.sections.append((material, first, len(s.ix) - first, part))


def mirror(twice):  # about the plane x = twice / 2
    def change(c):
        return Corner((twice - c.at[0], c.at[1], c.at[2]), (0.0 - c.normal[0], c.normal[1], c.normal[2]), (0.0 - c.tangent[0], c.tangent[1], c.tangent[2]),
                      0.0 - c.sign, c.uv, c.bone, c.weight, c.uv2)
    return change


# ---- Which triangles are the stick's: connected pieces of the inside, by a point each holds. The mod goes by the triangles' numbers this finds.
def pieces(V, T):
    root = {}

    def find(a):
        while root[a] != a:
            root[a] = root[root[a]]
            a = root[a]
        return a
    key = [tuple(round(x * 2000.0) for x in c.at) for c in V]
    for t in T:
        for i in t:
            root.setdefault(key[i], key[i])
        for i in t[1:]:
            root[find(key[i])] = find(key[t[0]])
    out = {}
    for n, t in enumerate(T):
        out.setdefault(find(key[t[0]]), []).append(n)
    return sorted(out.values())


def box(V, T, l):
    P = [V[i].at for n in l for i in T[n]]
    return [min(p[k] for p in P) for k in range(3)] + [max(p[k] for p in P) for k in range(3)]


# Pieces of the inside by their boxes (metres, cabin space; each side to 4 mm): the stick's own, and what carries it.
STICK = ((0.912, 1.587, 0.194, 0.992, 1.750, 0.296), (0.918, 1.732, 0.253, 0.935, 1.750, 0.264), (0.916, 1.714, 0.260, 0.930, 1.729, 0.270))
CARRIER = ((0.905, 1.489, 0.209, 1.009, 1.587, 0.349), (0.906, 1.487, 0.149, 1.007, 1.586, 0.214), (0.894, 1.447, 0.012, 1.020, 1.596, 0.155),
           (0.911, 1.573, 0.114, 1.002, 1.604, 0.138), (1.000, 1.579, 0.280, 1.005, 1.584, 0.286), (0.909, 1.579, 0.280, 0.915, 1.584, 0.286),
           (0.902, 1.530, 0.238, 0.910, 1.565, 0.275))


def named(V, T, P, boxes):
    out = []
    for want in boxes:
        hit = [l for l in P if all(abs(a - b) < 0.004 for a, b in zip(box(V, T, l), want))]
        if len(hit) != 1:
            raise SystemExit('a piece of the tank is not where it was: %s, %d found' % (want, len(hit)))
        out += hit[0]
    return sorted(out)


# ---- The mod's own pieces: faces seen from the side they look to
def as_half(x):  # a number as a half float's bits, the nearest one (of two as near the even one): only numbers from 0.0001 to 1000 come here, and 0
    if x == 0.0:
        return 0
    m, e = math.frexp(abs(x))
    k = round(m * 2048.0)
    return (0x8000 if x < 0.0 else 0) + ((e + 14) << 10) + k - 1024


COSINES = (1.0, 0.9238795325112867, 0.7071067811865476, 0.3826834323650898, 0.0)  # of 0, 22.5 .. 90 degrees, as the mod's own maker has them


def cosine(k):  # of k times 22.5 degrees
    k = min(k % 16, 16 - k % 16)
    return COSINES[k] if k <= 4 else 0.0 - COSINES[8 - k]


class Own:  # its places in the textures: `uv` at the point `mid`, `per` of them a metre from there; uv2 and per2 the second place
    def __init__(s, mid, uv, per, uv2, per2):
        s.V, s.T, s.mid, s.places = [], [], mid, ((uv, per), (uv2, per2))

    def face(s, points, normal):
        n = unit(normal)
        a, b, c = points[:3]
        e, f = [b[k] - a[k] for k in range(3)], [c[k] - a[k] for k in range(3)]
        g = (e[1] * f[2] - e[2] * f[1], e[2] * f[0] - e[0] * f[2], e[0] * f[1] - e[1] * f[0])
        if g[0] * n[0] + g[1] * n[1] + g[2] * n[2] < 0.0:
            points = points[::-1]
        # u along x (along z on the faces to the side), v along z on what lies flat, else downwards
        flat, side = abs(n[1]) > 0.7, abs(n[1]) <= 0.7 and abs(n[0]) > 0.7
        k = 2 if side else 0
        d = n[k]
        t = unit(tuple((1.0 if i == k else 0.0) - n[i] * d for i in range(3)))
        sign = (1.0 if n[1] > 0.0 else -1.0) if flat else (-1.0 if n[0] > 0.0 else 1.0) if side else (1.0 if n[2] > 0.0 else -1.0)
        first = len(s.V)
        for p in points:
            s.put(p, n, t, sign, p[k] - s.mid[k], p[2] - s.mid[2] if flat else s.mid[1] - p[1])
        for k in range(1, len(points) - 1):
            s.T.append((first, first + k, first + k + 1))

    def put(s, p, n, t, sign, along, down):
        one, two = [(uv[0] + along * per, uv[1] + down * per) for uv, per in s.places]
        s.V.append(Corner(p, n, t, sign, one, uv2=as_half(two[0]) | as_half(two[1]) << 16))

    def box(s, least, most, cut):  # with its edges cut off
        mid, half = [(a + b) * 0.5 for a, b in zip(least, most)], [(b - a) * 0.5 for a, b in zip(least, most)]

        def point(sign, on):  # the corner's point on the face of the axis `on`
            return tuple(mid[k] + sign[k] * (half[k] if k == on else half[k] - cut) for k in range(3))
        for a in range(3):
            b, c = (a + 1) % 3, (a + 2) % 3
            for way in (-1.0, 1.0):
                signs = []
                for u, w in ((-1.0, -1.0), (1.0, -1.0), (1.0, 1.0), (-1.0, 1.0)):
                    q = [0.0, 0.0, 0.0]
                    q[a], q[b], q[c] = way, u, w
                    signs.append(q)
                n = [0.0, 0.0, 0.0]
                n[a] = way
                s.face([point(q, a) for q in signs], n)
                for w in (-1.0, 1.0):  # the edge between this face and the next axis'
                    e0, e1 = [0.0, 0.0, 0.0], [0.0, 0.0, 0.0]
                    e0[a], e0[b], e0[c] = way, w, -1.0
                    e1[a], e1[b], e1[c] = way, w, 1.0
                    n = [0.0, 0.0, 0.0]
                    n[a], n[b] = way, w
                    s.face([point(e0, a), point(e1, a), point(e1, b), point(e0, b)], n)
        for x in (-1.0, 1.0):
            for y in (-1.0, 1.0):
                for z in (-1.0, 1.0):
                    q = [x, y, z]
                    s.face([point(q, 0), point(q, 1), point(q, 2)], q)

    def rod(s, x, z, half, low, high, cut):  # an upright round bar: sixteen sides that look like one round, the ends' edges cut off; u runs round it from behind
        def ring(i):  # column i of the seventeen: the way outwards and the way round
            a, b = cosine(i + 8), cosine(i + 4)
            return (b, 0.0, a), (a, 0.0, 0.0 - b)

        def band(y0, r0, up0, y1, r1, up1):  # from one ring to the one above it
            first = len(s.V)
            for y, r, up in ((y0, r0, up0), (y1, r1, up1)):
                for i in range(17):
                    n, t = ring(i)
                    s.put((x + n[0] * r, y, z + n[2] * r), (0.0, up, 0.0) if up else n, t, 1.0, x - s.mid[0] + (i - 8) * (half * 0.39269908169872414), s.mid[1] - y)
            for i in range(first, first + 16):
                s.T += [(i, i + 1, i + 18), (i, i + 18, i + 17)]
        band(low + cut, half, 0.0, high - cut, half, 0.0)
        band(low, half - cut, -1.0, low + cut, half, 0.0)
        band(high - cut, half, 0.0, high, half - cut, 1.0)
        for y, up in ((low, -1.0), (high, 1.0)):
            s.face([(x + ring(i)[0][0] * (half - cut), y, z + ring(i)[0][2] * (half - cut)) for i in range(16)], (0.0, up, 0.0))

    def room(s, least, most):  # a box seen from inside
        for a in range(3):
            b, c = (a + 1) % 3, (a + 2) % 3
            for way in (-1.0, 1.0):
                points = []
                for u, w in ((least, least), (most, least), (most, most), (least, most)):
                    q = [0.0, 0.0, 0.0]
                    q[a], q[b], q[c] = least[a] if way < 0.0 else most[a], u[b], w[c]
                    points.append(tuple(q))
                n = [0.0, 0.0, 0.0]
                n[a] = 0.0 - way
                s.face(points, n)


PLATE = ((0.435, 2.092, 0.005), (0.565, 2.102, 0.130), 0.001)  # cabinplaces.h's
# The two grab handles beside the upper monitor's glass: a round bar each and its two posts, on the bare panel between the keys' plates (cabinplaces.h's kHandle).
BARS = [(x, 0.153, 0.012, 2.031, 2.269, 0.004) for x in (0.650, 0.946)]
POSTS = [((x - 0.006, y, 0.092), (x + 0.006, y + 0.014, 0.153), 0.004) for x in (0.650, 0.946) for y in (2.031, 2.255)]
# The left stick's pod is the right one's, mirrored: what holds the right one isn't there for it, so it hangs on a bracket under the monitors' panel.
BRACKET = ((0.609, 1.570, 0.042), (0.669, 1.674, 0.084), 0.004)
STEEL = ((0.0, 0.0, 0.0), (0.0, 0.0), 2.8, (0.0, 0.0), 2.8)  # its marks as fine as the panel's
PAINT = ((0.639, 1.622, 0.063), (0.421, 0.390), 0.078, (0.725, 0.850), 0.28)  # the panel's own paint, at a bare spot of it right of the monitors
# Round everything, just outside it: what is seen through the slots the meshes leave.
SHELL = ((-1.12, 0.18, -1.37), (1.35, 2.67, 1.48))
MIDDLE = 0.798  # the monitors' middle x: the left stick is the right one mirrored about it
FOOT = 1.605  # the boot's lower ring lies below, its upper one and the stick above


def leaning(c):  # a stick's corner: bone 0 leans with the stick, bone 1 stands (the boot's foot): the boot bends between them
    return Corner(c.at, c.normal, c.tangent, c.sign, c.uv, (0, 0, 0, 0) if c.at[1] > FOOT else (1, 0, 0, 0), c.weight, c.uv2)


# ---- What the materials are made of, as the game's own shaders of the two levels take it (docs/research/tank-cabin.md, "The file"). A material of the name with a +
# behind it holds what more its shader mixes in, its tint the numbers for that.
TANKS, HANDS, KIT = 'vehicles/m1a2/', 'characters/arms/arms1p_bareglove03/textures/arms1p_bareglove03_', 'characters/upperbody/us_upperbody01/texture/us_upperbody01_'
TOYS, CLOTH = 'objects/toydino/toydino_', 'characters/shared/detail/'
WHITE = (1.0, 1.0, 1.0, 1.0)
LAMP, GREEN = (0.016, 0.627, 1.0, 1.0), (0.3135, 1.0, 0.17, 1.0)
MATERIALS = {  # name: colour, normal, gloss, light, tint, channels
    'Interior_Main': (TANKS + 'm1a2interior_d', None, TANKS + 'm1a2_interior_s', None, (0.52, 0.612, 0.698, 1.0), 's=r g=0.2'),
    'Interior_Main+': ('textures/metal/brushedmetal', None, 'textures/masks/1024/generic_t03_gm', TANKS + 'm1a2_interior_lighting_d', (50.0, 30.0, 0.256, 0.298), 'uv2'),
    'Turret_Main': (TANKS + 'm1a2_turret_d', None, None, None, (0.5, 0.5, 0.5, 1.0), ''),
    'PeriscopeGlass_Mainq': (TANKS + 'm1a2_screen_details_d', None, None, None, (0.001, 0.001, 0.001, 1.0), 'glass'),
    'Screen1_main': (None, None, None, TANKS + 'm1a2_screen2_m', (1.0, 0.212, 0.0, 1.0), 'light=rgb'),
    'Screen2_Main': (None, None, None, TANKS + 'm1a2_interior_screen', GREEN, 'light=rgb'),
    'SreenButtons_Main': (TANKS + 'm1a2_screen_details_d', None, None, None, WHITE, ''),
    'Glows': (None, None, None, None, LAMP, 'glows'),
    'BottomScreen1_Main': (None, None, None, TANKS + 'screen_map', WHITE, 'light=rgb'),
    'BottomScreen2_Main': (None, None, None, TANKS + 'screen_connecting_m', GREEN, 'light=rgb'),
    'TopScreen1_Main': (None, None, None, TANKS + 'm1a2_crosshair_maingun_m', GREEN, 'light=rgb'),
    'TopScreen2_Main': (None, None, None, TANKS + 'screen_connecting_m', GREEN, 'light=rgb'),
    'Glows2': (None, None, None, None, LAMP, 'glows'),
    'BlueLight': (None, None, None, None, (0.2, 0.3, 1.0, 1.0), 'glows'),
    'ViewfinderGlass': (None, None, None, None, (0.01, 0.01, 0.01, 1.0), 'glass'),
    'Plate': (None, None, None, None, (0.50, 0.51, 0.49, 1.0), 'own steel'),
    'Shell': (None, None, None, None, (0.004, 0.004, 0.005, 1.0), 'dark'),
    'ToyDino_Base_Mat': (TOYS + 'base_d', TOYS + 'base_n', TOYS + 'base_d', None, WHITE, 's=r*.1 g=g*.5'),
    'ToyDino_Mat': (TOYS + 'd', TOYS + 'n', TOYS + 'n', None, WHITE, 's=r*.15 g=g*.5'),
    'Gloves': (HANDS + 'miller_c', HANDS + 'n', HANDS + 's', None, WHITE, 's=r g=+gloss.r'),
    'Gloves+': (None, None, HANDS + 'sf', None, WHITE, 'g=r fresnel=g'),
    'Forearms': (HANDS + 'miller_c', HANDS + 'n', HANDS + 's', None, WHITE, 's=r g=g*.5'),
    'Sleeves': (KIT + 'c', KIT + 'n', KIT + 's', None, (0.92, 0.92, 0.92, 1.0), 's=r*.125 g=r'),
    'Sleeves+': ('characters/shared/clothcamo/us_marpat_desert2', None, KIT + 'm3', KIT + 'ao', (10.0, 0.2, 0.0, 0.0), 'camo mask ao'),
}


# ---- The skeleton of the player's arms (its asset's own fields)
def skeleton(d, where_too=False):
    I = lambda o: struct.unpack_from('<I', d, o)[0]
    text, ng, ni, nc, nf, ln, ls, na = I(4), I(12), I(20), I(24), I(28), I(32), I(36), I(40)
    at = 80 + 32 * ng
    names = {}
    for w in d[at:at + ln].split(b'\0'):
        h = 5381
        for x in w:
            h = ((h * 33) & 0xFFFFFFFF) ^ x
        names[h] = w.decode('latin1')
    at += ln
    F = [struct.unpack_from('<IHHII', d, at + 16 * i) for i in range(nf)]
    at += 16 * nf + 16 * nc + 12 * ni
    at += -at % 16
    A = [struct.unpack_from('<III', d, at + 12 * i) for i in range(na)]
    inst = text + ls + 16
    lists = text + ls + I(44)
    where = {names.get(f[0]): f[3] for f in F}

    def array(field):
        o, n, _ = A[I(inst + where[field])]
        return lists + o, n
    a, n = array('BoneNames')
    places = (text, a)
    bones = []
    for i in range(n):
        o = text + I(a + 4 * i)
        bones.append(d[o:d.index(b'\0', o)].decode('latin1'))
    a, k = array('Hierarchy')
    parents = list(struct.unpack_from('<%di' % k, d, a))
    places += (a,)
    a, k = array('ModelPose')
    places += (a,)
    rest = [struct.unpack_from('<16f', d, a + 64 * i) for i in range(k)]
    if not (n == len(parents) == len(rest)):
        raise SystemExit('the skeleton is not as known')
    return (bones, parents, rest, places) if where_too else (bones, parents, rest)


def bone_rows(r):  # a bone's rest (three axes and the place, each a row of four in the game's file) in cabin space, and its inverse
    ax = [turned(r[4 * k:4 * k + 3]) for k in range(4)]
    m = [[ax[c][row] for c in range(4)] for row in range(3)]
    a, b, c = m[0][:3], m[1][:3], m[2][:3]
    det = a[0] * (b[1] * c[2] - b[2] * c[1]) - a[1] * (b[0] * c[2] - b[2] * c[0]) + a[2] * (b[0] * c[1] - b[1] * c[0])
    v = [[(b[1] * c[2] - b[2] * c[1]) / det, (a[2] * c[1] - a[1] * c[2]) / det, (a[1] * b[2] - a[2] * b[1]) / det],
         [(b[2] * c[0] - b[0] * c[2]) / det, (a[0] * c[2] - a[2] * c[0]) / det, (a[2] * b[0] - a[0] * b[2]) / det],
         [(b[0] * c[1] - b[1] * c[0]) / det, (a[1] * c[0] - a[0] * c[1]) / det, (a[0] * b[1] - a[1] * b[0]) / det]]
    inv = [row + [0.0 - (row[0] * m[0][3] + row[1] * m[1][3] + row[2] * m[2][3])] for row in v]
    return [x for row in m for x in row], [x for row in inv for x in row]


# ---- The file
def text(s, n):
    b = s.encode('ascii')
    if len(b) >= n:
        raise SystemExit('a name too long: ' + s)
    return b + b'\0' * (n - len(b))


def pack(meshes, materials, textures, bones):
    body = bytearray()
    HEAD = 80

    def place(b):
        body.extend(b'\0' * (-(HEAD + len(body)) % 16))
        at = HEAD + len(body)
        body.extend(b)
        return at
    # the tables first (their offsets filled in after), then what they name
    at_mesh = place(b'\0' * 96 * len(meshes))
    at_material = place(b''.join(text(n, 32) + struct.pack('<4i4f', *t, *tint) + text(ch, 16) for n, t, tint, ch in materials))
    at_texture = place(b'\0' * 96 * len(textures))
    at_bone = place(b''.join(text(n, 32) + struct.pack('<i3I12f12f', parent, no, 0, 0, *rest, *inv) for n, parent, no, rest, inv in bones))
    rows = []
    for m in meshes:
        v = place(b''.join(struct.pack('<3f3f4f2f4B4BfI', *c.at, *c.normal, *c.tangent, c.sign, *c.uv, *c.bone, *c.weight, 1.0, c.uv2) for c in m.v))
        i = place(struct.pack('<%dI' % len(m.ix), *m.ix))
        s = place(b''.join(struct.pack('<iIIi4I', a, f, n, p, 0, 0, 0, 0) for a, f, n, p in m.sections))
        low = [min(c.at[k] for c in m.v) for k in range(3)]
        high = [max(c.at[k] for c in m.v) for k in range(3)]
        rows.append(text(m.name, 32) + struct.pack('<8I3f3f2I', len(m.v), len(m.ix), len(m.sections), 0, v, i, s, 0, *low, *high, 0, 0))
    body[at_mesh - HEAD:at_mesh - HEAD + 96 * len(rows)] = b''.join(rows)
    rows = []
    for name, fmt, w, h, mips, srgb, data in textures:
        rows.append(text(name, 64) + struct.pack('<8I', fmt, w, h, mips, len(data), place(data), srgb, 0))
    body[at_texture - HEAD:at_texture - HEAD + 96 * len(rows)] = b''.join(rows)
    body.extend(b'\0' * (-len(body) % 16))
    head = b'BF3CABIN' + struct.pack('<10I', 1, HEAD + len(body), len(meshes), at_mesh, len(materials), at_material, len(textures), at_texture, len(bones), at_bone)
    return head + hashlib.sha1(bytes(body)).digest() + b'\0' * 12 + bytes(body)


def good(d):  # cabinfile::Good, word for word
    if len(d) < 80 or d[:8] != b'BF3CABIN':
        return False
    version, size, nm, am, nt, at, nx, ax, nb, ab = struct.unpack_from('<10I', d, 8)
    if version != 1 or size != len(d):
        return False
    inside = lambda a, count, each: a <= size and count * each <= size - a
    if not (inside(am, nm, 96) and inside(at, nt, 80) and inside(ax, nx, 96) and inside(ab, nb, 144)):
        return False
    for i in range(nm):
        vc, ic, sc, _, v, x, s, _ = struct.unpack_from('<8I', d, am + 96 * i + 32)
        if not (inside(v, vc, 64) and inside(x, ic, 4) and inside(s, sc, 32)):
            return False
        if ic and max(struct.unpack_from('<%dI' % ic, d, x)) >= vc:
            return False
        for k in range(sc):
            material, first, count, _ = struct.unpack_from('<iIIi', d, s + 32 * k)
            if first + count > ic or material >= nt:
                return False
    for i in range(nx):
        _, w, h, mips, count, a = struct.unpack_from('<6I', d, ax + 96 * i + 64)
        if not inside(a, count, 1) or not w or not h or not mips:
            return False
    for i in range(nb):
        if struct.unpack_from('<i', d, ab + 144 * i + 32)[0] >= i:
            return False
    return True


# The roof: the inside's own mesh leaves both hatches open (it was made for one camera). The outside's mesh has their undersides, the vision blocks' frames and the
# rings: its triangles over the two openings that don't look up.
def roof(V, t):
    for i in t:
        x, y, z = V[i].at
        a, b = x - 0.4815, z - 0.590
        c, d = x + 0.4495, z - 0.582
        if not (2.25 < y < 2.75 and (a * a + b * b < 0.3136 or c * c + d * d < 0.16)):
            return False
    return V[t[0]].normal[1] + V[t[1]].normal[1] + V[t[2]].normal[1] < 0.9


def about(c):  # a corner of a face that is to be seen from its other side
    return Corner(c.at, (0.0 - c.normal[0], 0.0 - c.normal[1], 0.0 - c.normal[2]), c.tangent, 0.0 - c.sign, c.uv, c.bone, c.weight, c.uv2)


# The sleeves without the chest: the triangles whose corners all hang on an arm's bones (from the shoulder's ring on), and the open ends' rings, closed with a fan
# each. `arm`: which of the file's bones are an arm's.
def sleeves(V, T, arm):
    on = [any(w and b in arm for b, w in zip(c.bone, c.weight)) for c in V]
    kept = [n for n, t in enumerate(T) if on[t[0]] and on[t[1]] and on[t[2]]]
    key = lambda i: V[i].at
    edges = {}
    for n in kept:
        t = T[n]
        for k in range(3):
            edges[(key(t[k]), key(t[(k + 1) % 3]))] = (t[k], t[(k + 1) % 3])
    after = {a: (i, b) for (a, b), (i, j) in edges.items() if (b, a) not in edges}
    rings = []
    while after:
        a = min(after)
        ring, at = [], a
        while at in after:
            i, at = after.pop(at)
            ring.append(i)
        if at != a:
            raise SystemExit('an open ring of the sleeves does not close')
        rings.append(ring)
    # (The other open rings are the cuffs, round the forearms.)
    return kept, [r for r in rings if max(V[i].at[1] for i in r) > 1.4]


# What of the sleeves hangs on the body's bone hangs on its own side's collar bone instead: so each arm moves, or is left out, by itself.
def collared(hips, collars):
    def change(c):
        bone, weight, to = list(c.bone), list(c.weight), collars[0 if c.at[0] < 0.0 else 1]
        for k in range(4):
            if weight[k] and bone[k] == hips:
                there = [j for j in range(4) if j != k and weight[j] and bone[j] == to]
                if there:
                    weight[there[0]] += weight[k]
                    bone[k] = weight[k] = 0
                else:
                    bone[k] = to
        return Corner(c.at, c.normal, c.tangent, c.sign, c.uv, tuple(bone), tuple(weight), c.uv2)
    return change


BLACK = (0.75, 0.66)  # in a patch of the sleeves' textures that is black all round


def capped(V, ring):  # a ring's fan, looking out of the open end
    P = [V[i] for i in ring[::-1]]
    a = [0.0, 0.0, 0.0]
    for k in range(1, len(P) - 1):
        e, f = [P[k].at[i] - P[0].at[i] for i in range(3)], [P[k + 1].at[i] - P[0].at[i] for i in range(3)]
        g = (e[1] * f[2] - e[2] * f[1], e[2] * f[0] - e[0] * f[2], e[0] * f[1] - e[1] * f[0])
        a = [a[i] + g[i] for i in range(3)]
    n = unit(a)
    t = unit((1.0 - n[0] * n[0], 0.0 - n[1] * n[0], 0.0 - n[2] * n[0]) if abs(n[0]) < 0.7 else (0.0 - n[0] * n[2], 0.0 - n[1] * n[2], 1.0 - n[2] * n[2]))
    return [Corner(c.at, n, t, 1.0, BLACK, c.bone, c.weight) for c in P], [(0, k, k + 1) for k in range(1, len(P) - 1)]


def make(mt, notes):  # notes: what the mod has to know beforehand (--table)
    materials, textures, where = [], [], {}

    def picture(name):
        if name is None:
            return -1
        if name not in where:
            where[name] = len(textures)
            textures.append(texture(mt, name))
        return where[name]

    def material(name):
        for i, m in enumerate(materials):
            if m[0] == name:
                return i
        for more in (name, name + '+'):
            if more in MATERIALS:
                *maps, tint, channels = MATERIALS[more]
                materials.append((more, tuple(picture(x) for x in maps), tint, channels))
        return [m[0] for m in materials].index(name)
    # ---- the tank's inside
    m = mt.load(TANK)
    tank, sticks = Mesh('tank'), (Mesh('stickL'), Mesh('stickR'))
    carried = None
    for s in (3, 4, 5, 6, 7, 8, 10, 11, 12, 13, 14, 15, 16):
        V, part, T = corners(mt, m, s)
        what = material(m['sections'][s]['name'])
        without = ()
        if s == 7:
            P = pieces(V, T)
            stick, carrier = named(V, T, P, STICK), named(V, T, P, CARRIER)
            notes['stick'], notes['carrier'] = stick, carrier
            without = set(stick)
            for side in (0, 1):
                other = mirror(2.0 * MIDDLE)
                sticks[side].add(what, 11, V, [T[n] for n in stick], leaning if side else lambda c: leaning(other(c)), not side)
            carried = (V, [T[n] for n in carrier])
        for p in sorted(set(part[t[0]] for t in T)):
            # (Part 12, the door of the ammunition's bunker, looks out of the inside: turned round.)
            tank.add(what, p, V, [t for n, t in enumerate(T) if part[t[0]] == p and n not in without], about if p == 12 else None, p == 12)
    tank.add(material('Interior_Main'), 11, carried[0], carried[1], mirror(2.0 * MIDDLE), True)
    for s, parts in ((0, (9, 10, 27, 53)), (9, (10,))):
        V, part, T = corners(mt, m, s)
        for p in parts:
            over = [n for n, t in enumerate(T) if part[t[0]] == p and roof(V, t)]
            notes.setdefault('roof', []).append((s, p, over))
            tank.add(material('Turret_Main'), p, V, [T[n] for n in over])
    paint, steel, dark = Own(*PAINT), Own(*STEEL), Own(*STEEL)
    paint.box(*BRACKET)
    tank.add(material('Interior_Main'), 11, paint.V, paint.T)
    steel.box(*PLATE)
    for bar in BARS:
        steel.rod(*bar)
    for post in POSTS:
        steel.box(*post)
    tank.add(material('Plate'), 11, steel.V, steel.T)
    dark.room(*SHELL)
    tank.add(material('Shell'), 11, dark.V, dark.T)
    # ---- the toy: its foot's middle at the origin, its nose to -z
    m = mt.load(TOY)
    toy = Mesh('toy')
    foot = None
    for s in (0, 1):
        V, _, T = corners(mt, m, s)
        if foot is None:
            low = min(c.at[1] for c in V)
            P = [c.at for c in V if c.at[1] < low + 0.004]
            foot = ((min(p[0] for p in P) + max(p[0] for p in P)) * 0.5, low, (min(p[2] for p in P) + max(p[2] for p in P)) * 0.5)
        move = lambda c: Corner((c.at[0] - foot[0], c.at[1] - foot[1], c.at[2] - foot[2]), c.normal, c.tangent, c.sign, c.uv)
        toy.add(material(m['sections'][s]['name']), -1, V, T, move)
    # ---- the arms
    names, parents, rest = skeleton(mt.payload(mt.ebx[SKELETON]))
    m = mt.load(ARMS)
    used = set()
    for s in (3, 2, 0):
        S = m['sections'][s]
        at = {u: o for u, f, o, _ in S['decl']}
        for v in range(S['nv']):
            o = S['vb'] + v * S['stride']
            for k in range(4):
                if m['c'][o + at[4] + k]:
                    b = S['bones'][m['c'][o + at[2] + k]]
                    while b >= 0:
                        used.add(b)
                        b = parents[b]
    order = sorted(used)
    place = {b: i for i, b in enumerate(order)}
    bones = [(names[b], place[parents[b]] if parents[b] >= 0 else -1, b + 1) + bone_rows(rest[b]) for b in order]
    arms = Mesh('arms')
    for s, name in ((3, 'Gloves'), (2, 'Forearms'), (0, 'Sleeves')):
        V, _, T = corners(mt, m, s, place)
        rings, change = [], None
        if s == 0:
            hips, *collars = [names.index(n) for n in ('Hips', 'LeftShoulder', 'RightShoulder')]
            notes['hips'], change = (hips, collars[0], collars[1]), collared(place[hips], [place[c] for c in collars])
            kept, rings = sleeves(V, T, set(i for i, b in enumerate(order) if 'Arm' in names[b] or 'Elbow' in names[b] or 'Hand' in names[b]))
            notes['sleeves'], notes['rings'] = kept, rings
            T = [T[n] for n in kept]
        arms.add(material(name), -1, V, T, change)
        for ring in rings:
            arms.add(material(name), -1, *capped(V, ring), change)
    notes['materials'], notes['textures'], notes['bones'] = materials, [(name, t) for (name, _), t in zip(where.items(), textures)], order
    return pack([tank, sticks[0], sticks[1], toy, arms], materials, textures, bones)


# ---- What the mod goes by: src/cabinaddr.h
def table(mt, notes, data):
    out = []

    def rows(items, head='    '):  # as many of them on a line as fit
        line = head
        for x in items:
            if len(line) + len(x) + 2 > 158:
                out.append(line.rstrip())
                line = head
            line += x + ', '
        out.append(line.rstrip())

    def runs(numbers):
        r = []
        for n in numbers:
            if r and r[-1][0] + r[-1][1] == n:
                r[-1][1] += 1
            else:
                r.append([n, 1])
        return ['{%d, %d}' % (a, b) for a, b in r]

    def key(k):
        return '"%s"' % k.hex()

    def piece(name, k):
        stored, plain = mt.raw(k), mt.payload(k)
        if stored != plain and unblocked(mt, k) != plain or stored == plain and name != SKELETON or stored != plain and len(stored) == len(plain):
            raise SystemExit('a piece packed in another way: ' + name)
        return '    {"%s", %s, %d, %d},' % (name, key(k), len(stored), len(plain))

    def chunk(name):
        b = mt.res[name][1]
        b = mt.payload(b)
        lod = struct.unpack_from('<I', b, 0x30)[0]
        return mt.chunks[bytes(b[lod + 0x54:lod + 0x64])]

    def section(m, s, name):
        S, b = m['sections'][s], m['b']
        lod = struct.unpack_from('<I', b, 0x30)[0]
        q = struct.unpack_from('<I', b, lod + 8)[0] + s * 0x94
        at, many = (struct.unpack_from('<I', b, q + 0x28)[0], len(S['bones'])) if S['bones'] and not m['parts'] else (0, 0)
        if S['stride'] != 48 or S['nv'] > 0xFFFF or m['vbytes'] % 4:
            raise SystemExit('a section of another kind: ' + name)
        return '{"%s", %d, %d, %d, %d, %d, %d}' % (name, S['vb'], S['nv'], m['vbytes'] + 2 * S['start'], S['count'] // 3, at, many)

    def layout(m, s):
        at = {u: o for u, f, o, _ in m['sections'][s]['decl']}
        return '{%s}' % ', '.join(str(at.get(u, -1)) for u in (1, 9, 6, 7, 33, 34, 2, 4))
    tank, toy, arms = mt.load(TANK), mt.load(TOY), mt.load(ARMS)
    d = mt.payload(mt.ebx[SKELETON])
    names, parents, rest, where = skeleton(d, True)
    out += ['#pragma once', '',
            '// Written by tools/cabindata.py --table: not changed by hand. What src/cabinmake.cpp goes by to make the tank\'s cabin\'s file (src/cabinfile.h) on a player\'s PC:',
            '// the keys of the pieces in the game\'s catalogue (cas.cat: the SHA-1 of a piece\'s bytes) with their sizes, where in them the vertices lie, which triangles are',
            '// taken, the file\'s materials (docs/research/tank-cabin.md, "The file"), and what must come of it. No piece of the game\'s is in here. After a change of',
            '// tools/cabindata.py, from the project\'s folder:',
            '//   python -I -B tools\\cabindata.py "<the game\'s folder>" <a file to write> --table src\\cabinaddr.h', '',
            '#include <cstdint>', '', 'namespace cabinaddr {', '',
            'inline constexpr char kMade[] = "%s";  // the SHA-1 of the made file\'s bytes after its head' % hashlib.sha1(data[80:]).hexdigest(),
            'inline constexpr uint32_t kBytes = %d;' % len(data), '',
            'struct Piece {             // `stored` bytes in an archive of the game\'s, whose SHA-1 is the key, `bytes` when unpacked (as many: they lie there plain)',
            '    const char* name;', '    const char* key;', '    uint32_t stored, bytes;', '};',
            'enum : int { kTankSet = 0, kTankChunk, kToyChunk, kArmsSet, kArmsChunk, kSkeleton };',
            'inline constexpr Piece kPieces[] = {', piece(TANK, mt.res[TANK][1]), piece(TANK, chunk(TANK)), piece(TOY, chunk(TOY)), piece(ARMS, mt.res[ARMS][1]),
            piece(ARMS, chunk(ARMS)), piece(SKELETON, mt.ebx[SKELETON]), '};', '',
            '// Vertices are 48 bytes each: where in them the place, the bitangent\'s sign, the normal, the tangent, both places in the textures (all half floats), the four',
            '// bones and their weights (bytes) lie; -1: they have none.',
            'constexpr uint32_t kStride = 48;',
            'struct Layout {', '    int at, sign, normal, tangent, uv, uv2, bone, weight;', '};',
            'inline constexpr Layout kTankLayout = %s, kToyLayout = %s, kArmsLayout = %s;' % (layout(tank, 7), layout(toy, 0), layout(arms, 0)),
            'struct Section {           // of one of the game\'s meshes; all offsets count from its chunk\'s first byte, the bones\' from its set\'s',
            '    const char* material;  // the file\'s', '    uint32_t vertexAt, vertices;', '    uint32_t indexAt, triangles;   // three uint16_t each',
            '    uint32_t boneAt, bones;        // its own list of the skeleton\'s bones, uint16_t; 0: none', '};',
            'inline constexpr Section kTank[] = {']
    inside = (3, 4, 5, 6, 7, 8, 10, 11, 12, 13, 14, 15, 16)
    out += ['    %s,%s' % (section(tank, s, tank['sections'][s]['name']), '  // the one with the stick' if s == 7 else '') for s in inside] + ['};']
    if any(layout(tank, s) != layout(tank, 7) for s in inside + (0, 9)) or layout(toy, 1) != layout(toy, 0) or any(layout(arms, s) != layout(arms, 0) for s in (2, 3)):
        raise SystemExit('sections with other vertices')
    out += ['constexpr int kSteel = %d;  // the one with the stick' % inside.index(7),
            'inline constexpr Section kOutside[] = {'] + ['    %s,' % section(tank, s, 'Turret_Main') for s in (0, 9)] + ['};',
            'inline constexpr Section kToy[] = {'] + ['    %s,' % section(toy, s, toy['sections'][s]['name']) for s in (0, 1)] + ['};',
            'inline constexpr Section kArms[] = {'] + ['    %s,' % section(arms, s, n) for s, n in ((3, 'Gloves'), (2, 'Forearms'), (0, 'Sleeves'))] + ['};',
            '// The tank\'s parts: each one\'s rest, 16 floats, in its set.',
            'constexpr uint32_t kParts = %d, kPartAt = %d;' % (tank['parts'][0], tank['parts'][1] + 32 * tank['parts'][0]), '',
            '// Triangles by their numbers in a section: from the first on, so many.', 'struct Run {', '    uint16_t first, count;', '};',
            '// The moving stick\'s, and those of what carries it, in the section kSteel.', 'inline constexpr Run kStick[] = {']
    out[-1] += ', '.join(runs(notes['stick'])) + '};'
    out.append('inline constexpr Run kCarrier[] = {' + ', '.join(runs(notes['carrier'])) + '};')
    out += ['// The undersides of the hatches: of kOutside[section], of the tank\'s part, the runs from `run` on.', 'inline constexpr Run kRoofRuns[] = {']
    every, index = [], []
    for s, part, over in notes['roof']:
        r = runs(over)
        index.append('{%d, %d, %d, %d}' % ((0, 9).index(s), part, len(every), len(r)))
        every += r
    rows(every)
    out += ['};', 'struct Roof {', '    int section, part, run, runs;', '};', 'inline constexpr Roof kRoof[] = {%s};' % ', '.join(index),
            '// The sleeves without the chest, in kArms\' last section; the vertices round each open shoulder, in the way of the triangles\' own edges.',
            'inline constexpr Run kSleeves[] = {']
    rows(runs(notes['sleeves']))
    out += ['};', 'inline constexpr uint16_t kRings[2][%d] = {%s};' % (len(notes['rings'][0]), ', '.join('{%s}' % ', '.join(map(str, r)) for r in notes['rings'])), '',
            '// The skeleton of the player\'s arms: where in its piece the bones\' names (uint32_t each, from kTextAt on), their parents (int32_t) and their rests (16',
            '// floats) lie, and which bones the file has.',
            'constexpr uint32_t kTextAt = %d, kNameAt = %d, kParentAt = %d, kRestAt = %d, kSkeletonBones = %d;' % (where + (len(names),)),
            'inline constexpr uint16_t kBones[] = {']
    rows([str(b) for b in notes['bones']])
    out += ['};', '// The body\'s bone, and the collar bones that carry the sleeves\' ends instead of it.',
            'constexpr int kHips = %d, kCollar[2] = {%d, %d};' % notes['hips'], '', 'struct Material {', '    const char* name;', '    int colour, normal, gloss, light;  // numbers in kTextures; -1: none', '    double tint[4];',
            '    const char* channels;', '};', 'inline constexpr Material kMaterials[] = {']
    out += ['    {"%s", %s, {%s}, "%s"},' % (n, ', '.join(map(str, t)), ', '.join(repr(float(x)) for x in tint), ch) for n, t, tint, ch in notes['materials']]
    out += ['};', '', 'struct Texture {', '    Piece piece;           // all its mips, the largest first; its name in the file is what stands behind the last /',
            '    uint32_t format, width, height, mips, srgb;', '};', 'inline constexpr Texture kTextures[] = {']
    for name, (_, form, w, h, mips, srgb, b) in notes['textures']:
        k = mt.chunks[bytes(mt.payload(mt.res[name][1])[28:44])]
        stored = len(mt.raw(k))
        if stored == len(b):
            raise SystemExit('a texture packed in another way: ' + name)
        out.append('    {{"%s", %s, %d, %d}, %d, %d, %d, %d, %d},' % (name, key(k), stored, len(b), form, w, h, mips, srgb))
    out += ['};', '', '}  // namespace cabinaddr', '']
    long = [l for l in out if len(l) > 170]
    if long:
        raise SystemExit('a line too long: ' + long[0])
    return '\r\n'.join(out).encode('ascii')


def write(path, data):
    with open(path + '.new', 'wb') as f:
        f.write(data)
    os.replace(path + '.new', path)


if __name__ == '__main__':
    words, options = [], {}
    rest = sys.argv[1:]
    while rest:
        w = rest.pop(0)
        if w in ('--table', '--cache') and rest:
            options[w] = rest.pop(0)
        else:
            words.append(w)
    if len(words) != 2:
        sys.exit('see the top of this file')
    mt, notes = reader(words[0], options.get('--cache')), {}
    data = make(mt, notes)
    if not good(data):
        sys.exit('the file is not good')
    write(words[1], data)
    print('%s: %d bytes' % (words[1], len(data)))
    if '--table' in options:
        write(options['--table'], table(mt, notes, data))
