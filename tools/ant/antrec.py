# Writes a gun's decoded clips as the mod's own recordings (weapon.txt "allrec"), so magfit, boxway, holdpic and the rest read them unchanged:
#   python -I antrec.py <packages folder> <meshes folder> <out folder> [<gun> ...]        (the guns: guns.py; none named: all of them)
# In the out folder, per gun G:
#   G_partial.bin, G_empty.bin                 the reload with a round left, and from empty; both with the Marines' gloves in them (13755/15051)
#   G_partial_gloves.bin, G_empty_gloves.bin   the same files under the names the fitting commands use
#   G_bolt.bin                                 the bolt worked after a shot (the bolt rifles)
#   G_poses.bin                                one frame each: 0 ms the hold, 1000 ms the zoomed hold
#   mesh\G\mesh_<count>_<start>_*              its meshes' dumps, their bones as the hold has them (gamesounds --mesh leaves them unposed), and the gloves
# A recording: records of 8 ints (the draw's index count, the frame, the eye -1, its first index, 0, 0, the ms, its bones) and 12 floats a bone.
# The clip begins at 1000 ms (its hold before that, and half a second after it), 60 frames a second, so every key of the clip (30 a second) is a frame.
# The gun's frame stands still at the origin, unturned. The rounds' two numbers are 0: the files don't say them.
import os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import antlib as A, antpose as P, guns
LEAD = 1000

def dumps(folder):  # a gamesounds --mesh folder -> [(count, start, stride, [bones])], the colour draws first
    out = []
    for f in sorted(os.listdir(folder)):
        if not f.endswith('_dump.txt'): continue
        t = open(os.path.join(folder, f)).read().split()
        c, s = int(t[1]), int(t[2])
        stride = int(t[t.index('stride') + 1])
        bones = [int(x) for x in t[t.index('skeleton') + 2:]] if 'skeleton' in t else [1]
        out.append((c, s, stride, bones))
    return sorted(out, key=lambda x: (x[2] == 16, x[1]))

def record(o, key, serial, ms, bones):
    o.write(struct.pack('<8i', key[0], serial, -1, key[1], 0, 0, ms, len(bones)))
    for m in bones: o.write(struct.pack('<12f', *m))

def draws_of(gun, meshes):
    out = []
    for m in gun['mesh']:
        for c, s, stride, bones in dumps(os.path.join(meshes, m)): out.append(((c, s), bones, True, stride))
    out.sort(key=lambda x: x[3] == 16)                                   # colour, then depth; the gun before what's drawn apart
    for k, b in list(guns.ARMS.items()) + list(guns.DIMA.items()): out.append((k, b, False, 48))
    return out

def write(path, draws, frames):
    with open(path, 'wb') as o:
        for n, (ms, W) in enumerate(frames):
            for key, bones, weapon, _ in draws: record(o, key, n + 1, ms, P.palette(W, bones, weapon))

def link(a, b):
    if os.path.exists(b): os.remove(b)
    try: os.link(a, b)
    except OSError: open(b, 'wb').write(open(a, 'rb').read())

def clip_of(pack, text):
    n, _, w = text.partition(':')
    return pack.clip(n, int(w or 0))

def frames_of(c, hold):
    f = [(round(k * 1000 / 60), hold) for k in range(LEAD * 60 // 1000)]
    n = int(c.last * 60 + .5)
    f += [(LEAD + round(k * 1000 / 60), c.at(k / 60.)) for k in range(n + 1)]
    end = f[-1][0]
    return f + [(end + round(k * 1000 / 60), hold) for k in range(1, 31)]

def make(name, packs, meshes, out):
    gun = guns.GUNS[name]
    pack = P.Package(os.path.join(packs, gun['pack'] + '.ant.bin'))
    draws = draws_of(gun, meshes)
    hold = pack.clip('IdlePose').at(0)
    for what in ('partial', 'empty', 'bolt'):
        if what not in gun: continue
        c = clip_of(pack, gun[what])
        p = os.path.join(out, '%s_%s.bin' % (name, what))
        write(p, draws, frames_of(c, hold))
        link(p, p[:-4] + '_gloves.bin')
        print('%s: %s, %.2f s from %d ms, %d draws' % (os.path.basename(p), gun[what], c.last, LEAD, len(draws)))
    poses = [(0, hold)]
    if pack.has('ZoomPose'): poses.append((1000, pack.clip('ZoomPose').at(0)))
    write(os.path.join(out, name + '_poses.bin'), draws, poses)
    # the meshes, posed by the hold
    to = os.path.join(out, 'mesh', name)
    os.makedirs(to, exist_ok=True)
    seen = set()
    for m in gun['mesh'] + ['gloves']:
        for f in os.listdir(os.path.join(meshes, m)):
            if f.endswith('_bones.bin'): continue
            open(os.path.join(to, f), 'wb').write(open(os.path.join(meshes, m, f), 'rb').read())
    for (c, s), bones, weapon, _ in draws:
        b = b''.join(struct.pack('<12f', *x) for x in P.palette(hold, bones, weapon))
        open(os.path.join(to, 'mesh_%d_%d_bones.bin' % (c, s)), 'wb').write(b.ljust(4096, b'\0'))
    return pack, gun, hold

if __name__ == '__main__':
    packs, meshes, out = sys.argv[1:4]
    os.makedirs(out, exist_ok=True)
    for n in sys.argv[4:] or guns.GUNS:
        miss = [m for m in guns.GUNS[n]['mesh'] + ['gloves'] if not os.path.isdir(os.path.join(meshes, m))]
        if miss and miss[0] in guns.GUNS[n]['mesh'][:1] + ['gloves']: print('%s: no mesh %s: left out' % (n, miss)); continue
        if miss: print('%s: without its %s (no mesh here)' % (n, ', '.join(miss))); guns.GUNS[n]['mesh'] = [m for m in guns.GUNS[n]['mesh'] if m not in miss]
        make(n, packs, meshes, out)
