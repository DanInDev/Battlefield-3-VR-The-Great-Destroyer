# The fire clips' kicks: how far the gun goes back and how far its muzzle rises from its hold, and when, as kick.tsv counts them (streetrec.h's KickOf:
# back along the gun's own -z, up about its x), and the zoomed eye (ZoomPose's camera on the gun's frame).
#   python -I kicks.py <packages folder> <out.tsv>
import glob, math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import antlib as A, antpose as P

def in_the_rig(v, frame, b=P.WROOT):  # where the gun's frame is from the soldier's root, not on itself as pose() has it
    L = P.locals_of(v, frame)
    m, p = L[b], P.PARENT[b]
    while p >= 0: m, p = A.mul(L[p], m), P.PARENT[p]
    return m
def kick(c, rest):
    back = A.inv(rest)
    out = []
    for ms in range(0, int(c.last * 1000) + 1, 4):
        m = A.mul(back, in_the_rig(c.v, c.channels(ms / 1000.)))
        out.append((ms, -m[11] * 100, math.degrees(math.atan2(m[6], m[10]))))
    return out

def main(packs, path):
    o = ['package\tclip\tkind\tadds_to_hold\tseconds\tback_cm\tback_ms\trise_deg\trise_ms\tstart_back_cm\tstart_rise_deg']
    eyes = ['package\teye_x\teye_y\teye_z\tforward_x\tforward_y\tforward_z']
    for f in sorted(glob.glob(os.path.join(packs, '*.ant.bin'))):
        p, g = P.Package(f), os.path.basename(f)[:-8]
        holds = {}
        for n in ('IdlePose', 'ZoomPose'):
            try: c = p.clip(n)
            except (KeyError, ValueError): continue
            if c.v['ChannelToDofAsset'] in P.TABLE: holds[n] = c
        if 'ZoomPose' in holds:
            m = holds['ZoomPose'].at(0)[P.NAME['CameraJoint']]
            eyes.append('\t'.join([g] + ['%.4f' % x for x in A.place(m) + (m[2], m[6], m[10])]))
        for n in p.named:
            if 'fire' not in n: continue
            for i in range(p.count(n)):
                try: c = p.clip(n, i)
                except ValueError: continue  # (a variable-rate clip: most zoomFires; not read)
                if c.v['ChannelToDofAsset'] not in P.TABLE: continue
                rest = holds.get('ZoomPose' if 'zoom' in n else 'IdlePose')
                if c.added: rest = next((h for h in (holds.get('IdlePose'), holds.get('ZoomPose')) if h and h.v['ChannelToDofAsset'] == c.v['ChannelToDofAsset']), None)
                if not rest: continue
                k = kick(c, in_the_rig(rest.v, rest.keys[0]))
                b, r = max(k, key=lambda x: x[1]), max(k, key=lambda x: x[2])
                o.append('%s\t%s:%d\t%s\t%d\t%.2f\t%.2f\t%d\t%.2f\t%d\t%.2f\t%.2f' % (g, n, i, c.v['cls'][:5], c.added, c.last, b[1], b[0], r[2], r[0], k[0][1], k[0][2]))
    open(path, 'w', newline='\r\n').write('\n'.join(o) + '\n')
    open(os.path.splitext(path)[0] + '_eyes.tsv', 'w', newline='\r\n').write('\n'.join(eyes) + '\n')
if __name__ == '__main__': main(*sys.argv[1:3])
