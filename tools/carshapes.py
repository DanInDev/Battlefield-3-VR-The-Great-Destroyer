# The game's own shapes of its cars, out of its files into build\survey\cars\*.txt, one triangle a line, for solidtest's rows V8 to V13 (docs/research/
# solid-world.md, "Cars"). Read only; what it writes is the game's own data and stays out of the repository.
#   python -I tools\carshapes.py ["E:\...\Battlefield 3"]
#   python -I tools\carshapes.py game <a reading>
# The second makes game_car.txt, tools/glideworld.h's "car in the game", out of the faces the running game had round civiliancar_04 in Rock and a Hard Place (1254 67 -838,
# read on 2026-12-23): a line of words, then a triangle a line, nine numbers in metres from there. The ground's are the squares of a metre; they are its part 0, the car's part 1.
# A car is a Havok pack (resource type 0x91043F65, <its asset>_physics_0_win32): the coarse shape of boxes and hulls, and the detail ones, a compressed mesh a part
# (hkpCompressedMeshShape: big triangles of 20 bytes; chunks of 80 whose corners are 16-bit steps of the shape's own error from the chunk's offset, strips first,
# then triangles). Checked against the bounds each mesh says of itself (+0xA0): the same to the centimetre.
import math
import os
import re
import struct
import sys
import zlib

GAME = sys.argv[1] if len(sys.argv) > 1 else r'E:\SteamLibrary\steamapps\common\Battlefield 3'
OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'build', 'survey', 'cars')
PACK = 0x91043F65


def plain(v):  # a table of contents as the game keeps it: scrambled with its own first bytes
    if len(v) < 0x22C or v[:3] != b'\0\xD1\xCE' or v[3] not in (0, 1):
        return v
    body, key = v[0x22C:], bytes(b ^ 0x7B for b in v[0x128:0x128 + 257])
    n = len(body)
    return (int.from_bytes(body, 'little') ^ int.from_bytes((key * (n // 257 + 1))[:n], 'little')).to_bytes(n, 'little')


def leb(b, p):
    v = shift = 0
    while True:
        c = b[p]
        p, v, shift = p + 1, v | (c & 0x7F) << shift, shift + 7
        if not c & 0x80:
            return v, p


def node(b, p):
    tag = b[p]
    p += 1
    if not tag:
        return None, None, p
    kind, name = tag & 0x1F, ''
    if not tag & 0x80:
        e = b.index(0, p)
        name, p = b[p:e].decode('latin1'), e + 1
    if kind in (1, 2):
        size, p = leb(b, p)
        end, out = p + size, [] if kind == 1 else {}
        while p < end:
            n, v, p = node(b, p)
            if n is None:
                break
            if kind == 1:
                out.append(v)
            else:
                out[n] = v
        return name, out, end
    if kind in (7, 0x13):
        size, p = leb(b, p)
        d = b[p:p + size]
        return name, d.rstrip(b'\0').decode('latin1') if kind == 7 else d, p + size
    size = {5: 8, 6: 1, 8: 4, 9: 8, 0xF: 16, 0x10: 20}[kind]
    d = b[p:p + size]
    return name, struct.unpack('<i', d)[0] if kind == 8 else struct.unpack('<q', d)[0] if kind in (5, 9) else d, p + size


def unpacked(raw):
    if raw[:4] == b'\xCE\xD1\xB2\x0F':
        return raw
    out, at = bytearray(), 0
    while at + 8 <= len(raw):
        full, kind, stored = struct.unpack_from('>IHH', raw, at)
        d = raw[at + 8:at + 8 + (stored or full)]
        at += 8 + len(d)
        out += zlib.decompressobj(-15).decompress(d[2:], full) if len(d) < full or kind == 0x270 else d
    return bytes(out)


class Files:
    def __init__(self):
        self.roots = [r for r in (os.path.join(GAME, 'Update', 'Patch', 'Data'), os.path.join(GAME, 'Data')) if os.path.isdir(r)]
        self.where, self.packs = {}, {}
        for r in self.roots:
            v = plain(open(os.path.join(r, 'cas.cat'), 'rb').read())
            for at in range(16, len(v) - 31, 32):
                self.where.setdefault(v[at:at + 20], (r,) + struct.unpack_from('<III', v, at + 20))
        for r in self.roots:
            base = os.path.join(r, 'Win32')
            for d, _, names in os.walk(os.path.join(base, 'Levels')):
                for n in names:
                    if n.lower().endswith('.toc') and os.path.relpath(d, base).lower().startswith('levels\\sp_'):
                        self.level(os.path.join(d, n))

    def level(self, path):
        v = plain(open(path, 'rb').read())
        books = path[:-4] + '.sb'
        if not v or not os.path.exists(books) or os.path.getsize(books) > 64 << 20:
            return
        root, sb = node(v, 0)[1], open(books, 'rb').read()
        for b in root.get('bundles', []):
            if b.get('base') or 'offset' not in b:
                continue
            d = node(sb, b['offset'])[1]
            for x in d.get('res', []) if isinstance(d, dict) else []:
                if 'sha1' in x and x.get('resType', 0) & 0xFFFFFFFF == PACK:
                    self.packs.setdefault(x['name'].lower(), x['sha1'])

    def data(self, sha):
        r, at, size, cas = self.where[sha]
        with open(os.path.join(r, 'cas_%02d.cas' % cas), 'rb') as f:
            f.seek(at)
            return unpacked(f.read(size))


class Pack:  # a Havok pack: its data, its pointers, its objects
    def __init__(self, b):
        self.b, self.near, self.objects = b, {}, []
        magic = b'\x57\xE0\xE0\x57'
        h = b.find(magic)

        def data(o):  # the third section's numbers: where its data begins, and its tables'
            return struct.unpack_from('<7I', b, o + 0x40 + 2 * 0x30 + 20)

        d, names = data(h), struct.unpack_from('<I', b, h + 0x40 + 20)[0]
        self.at = h + d[0]
        for o in range(self.at + d[3], self.at + d[4], 12):
            a, _, c = struct.unpack_from('<iii', b, o)
            if a >= 0:
                p = h + names + c
                self.objects.append((a, b[p:b.index(0, p)].decode()))
        # The near pointers stand after the pack (the game's own table), or after a second one behind it.
        end = self.at + d[4]
        if b[end:end + 4] == magic:
            d2 = data(end)
            end += d2[0] + d2[4]
        for o in range(end + 8, end + 8 + d[2], 8):
            a, c = struct.unpack_from('<ii', b, o)
            if a == -1:
                break
            self.near[a] = c

    def u(self, o):
        return struct.unpack_from('<I', self.b, self.at + o)[0]

    def f(self, o, n=3):
        return struct.unpack_from('<%df' % n, self.b, self.at + o)

    def shorts(self, o):
        n = self.u(o + 4)
        return struct.unpack_from('<%dH' % n, self.b, self.at + self.near[o]) if n else ()


def turned(q, v):
    x, y, z, w = q
    t = (2 * (y * v[2] - z * v[1]), 2 * (z * v[0] - x * v[2]), 2 * (x * v[1] - y * v[0]))
    return v[0] + w * t[0] + y * t[2] - z * t[1], v[1] + w * t[1] + z * t[0] - x * t[2], v[2] + w * t[2] + x * t[1] - y * t[0]


def triangles(k, o, turned_right=False):  # turned_right: every triangle by the right hand round its way out (a strip's every second one is the other way round)
    out, step = [], k.f(o + 0x90, 1)[0]
    for i in range(k.u(o + 0x70)):
        out.append(tuple(k.f(k.near[o + 0x60] + 16 * c) for c in struct.unpack_from('<3H', k.b, k.at + k.near[o + 0x6C] + 20 * i)))
    for i in range(k.u(o + 0x7C)):
        c = k.near[o + 0x78] + 0x50 * i
        off, v, corner, strips = k.f(c), k.shorts(c + 0x10), k.shorts(c + 0x1C), k.shorts(c + 0x28)
        p = [tuple(off[j] + v[m + j] * step for j in range(3)) for m in range(0, len(v) - 2, 3)]
        way = struct.unpack_from('<H', k.b, k.at + c + 0x46)[0]
        if way != 0xFFFF and way < k.u(o + 0x58):
            t = k.near[o + 0x54] + 48 * way
            p = [tuple(a + b for a, b in zip(turned(k.f(t + 16, 4), x), k.f(t))) for x in p]
        at = 0
        for n in strips:
            out += [(p[corner[at + m]], p[corner[at + m + 1 + (m & 1 if turned_right else 0)]], p[corner[at + m + 2 - (m & 1 if turned_right else 0)]]) for m in range(n - 2) if len(set(corner[at + m:at + m + 3])) == 3]
            at += n
        out += [(p[corner[m]], p[corner[m + 1]], p[corner[m + 2]]) for m in range(at, len(corner) - 2, 3)]
    return out


# What's there while it's whole: the parts of a car that breaks have a mesh for each state, and the wheels' lie round their own hubs (left out).
def pane(n, low):
    return n < 30 and low > 0.8


CARS = [('parked_01', 'civiliancar_01/civiliancar_01', lambda i, n, low, side: n == 515 and i == 0 or pane(n, low)),
        ('doors_open_01', 'civiliancar_01/civiliancar_01_open', lambda i, n, low, side: n in (1422, 104) or n == 185 and side < 0.72 or n == 28 or pane(n, low)),
        ('burnt_out_01', 'civiliancar_01/civiliancar_01_staticwreck_01', lambda *_: True),
        ('parked_02', 'civiliancar_02/civiliancar_02_static', lambda *_: True),
        ('parked_03', 'civiliancar_03/civiliancar_03_nodestruction', lambda *_: True),
        ('van', 'iedvan_01/iedvan_01', lambda *_: True)]


# For tools/glideworld.h: with each triangle's way out, its part's number before its corners. The one of Rock and a Hard Place (its undamaged parts: the body, the doors, the bonnet, the boot,
# the wheels), the same car in one skin, and another.
GLIDE = [('glide_04', 'civiliancar_04/civiliancar_04', (0, 1, 2, 3, 4, 31, 32, 39, 40, 41, 42)), ('glide_04_whole', 'civiliancar_04/civiliancar_04_nodestruction', None),
         ('glide_03', 'civiliancar_03/civiliancar_03_nodestruction', None)]


def glide(files):
    for name, asset, parts in GLIDE:
        k, every, part = Pack(files.data(files.packs['props/vehicles/%s_physics_0_win32' % asset])), [], 0
        for o, kind in sorted(k.objects):
            if kind == 'hkpCompressedMeshShape':
                if parts is None or part in parts:
                    every += [(part, t) for t in triangles(k, o, True)]
                part += 1
        with open(os.path.join(OUT, name + '.txt'), 'w') as f:
            f.write('%d\n' % len(every))
            for part, t in every:
                f.write('%d ' % part + ' '.join('%.4f' % c for corner in t for c in corner) + '\n')
        print('%-14s %5d triangles' % (name, len(every)))


def game(reading):
    lines = [s.split() for s in open(reading).read().splitlines()[1:] if s.strip()]
    os.makedirs(OUT, exist_ok=True)
    ground = 0
    with open(os.path.join(OUT, 'game_car.txt'), 'w') as f:
        f.write('part x y z x y z x y z: the faces round a car of Rock and a Hard Place as they stand in the game; part 0 the ground\n')
        for v in lines:
            whole = all(abs(float(v[i]) - round(float(v[i]))) < 1e-4 for i in (0, 2, 3, 5, 6, 8))
            ground += whole
            f.write('%d %s\n' % (not whole, ' '.join(v)))
    print('game_car %d triangles, %d of them the ground' % (len(lines), ground))


def main():
    if len(sys.argv) > 2 and sys.argv[1] == 'game':
        return game(sys.argv[2])
    files = Files()
    os.makedirs(OUT, exist_ok=True)
    for name, asset, there in CARS:
        k = Pack(files.data(files.packs['props/vehicles/%s_physics_0_win32' % asset]))
        every, seen = [], {}
        for o, kind in sorted(k.objects):
            if kind != 'hkpCompressedMeshShape':
                continue
            t = triangles(k, o)
            low = [min(c[i] for x in t for c in x) for i in range(3)]
            high = [max(c[i] for x in t for c in x) for i in range(3)]
            own = k.f(o + 0xA0) + k.f(o + 0xB0)
            assert max(abs(a - b) for a, b in zip(low + high, own)) < 0.02, (name, low, high, own)
            i = seen.get(len(t), 0)
            seen[len(t)] = i + 1
            if there(i, len(t), low[1], low[0]):
                every += t
        with open(os.path.join(OUT, name + '.txt'), 'w') as f:
            f.write('%d\n' % len(every))
            for t in every:
                f.write(' '.join('%.4f' % c for corner in t for c in corner) + '\n')
        size = [max(c[i] for x in every for c in x) - min(c[i] for x in every for c in x) for i in range(3)]
        print('%-14s %5d triangles, %.2f x %.2f x %.2f m' % (name, len(every), *size))
    glide(files)


main()
