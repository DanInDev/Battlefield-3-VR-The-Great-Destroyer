#!/usr/bin/env python3
"""src/hangrests.inc: how the hands hold each gun as it's carried, from the recordings of its reload (build/survey, weapon.txt "allrec").

    python tools/hangrests.py [build/survey] > src/hangrests.inc

Each recording's most common shape of the hands (most others within 6 mm of it): the ten fingertips in their own palms, the left palm on the right
(src/hangarms.h's Shape). A recording without the Marines' gloves or Dima's (the M1014's: bare arms) has none.
"""
import glob
import math
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SOURCE = open(os.path.join(HERE, '..', 'src', 'dimaarms.h'), encoding='utf-8').read()


def bones(name):
    return [int(x) for x in re.findall(r'\d+', re.search(name + r'\[\]\s*=\s*\{([^}]*)\}', SOURCE, re.S).group(1))]


KEYS = {(13755, 15051): bones('kMarineGloves'), (9684, 6759): bones('kGlovesBones'), (4890, 16443): bones('kFingersBones')}
TIPS = [147, 128, 133, 138, 143, 74, 55, 60, 65, 70]
BIND = [(-.4782, 1.0904, .3019), (-.5843, 1.0392, .3112), (-.5989, 1.0254, .3051), (-.6034, 1.0196, .2823), (-.5997, 1.0275, .2463),
        (.4807, 1.0905, .3016), (.5855, 1.0376, .3128), (.6005, 1.0244, .3070), (.6038, 1.0165, .2839), (.5992, 1.0266, .2476)]
PALM = (.508, 1.127, .161)


def moved(m, p):
    return [m[r * 4] * p[0] + m[r * 4 + 1] * p[1] + m[r * 4 + 2] * p[2] + m[r * 4 + 3] for r in range(3)]


def into(m, q):
    d = [q[r] - m[r * 4 + 3] for r in range(3)]
    return [m[c] * d[0] + m[4 + c] * d[1] + m[8 + c] * d[2] for c in range(3)]


def rigid(m):
    return all(abs(sum(m[r * 4 + c] ** 2 for r in range(3)) - 1) < .02 for c in range(3))


def shapes(path):
    """Each picture's (one eye's) shape: 30 numbers of the fingertips, 3 of the palm, 9 of its turn."""
    data = open(path, 'rb').read()
    at, now, have, out = 0, None, {}, []

    def close():
        if all(b in have for b in TIPS + [122, 50]):
            right, left = have[122], have[50]
            s = []
            for k, b in enumerate(TIPS):
                s += into(right if k < 5 else left, moved(have[b], BIND[k]))
            s += into(right, moved(left, PALM))
            s += [sum(right[k * 4 + i] * left[k * 4 + j] for k in range(3)) for i in range(3) for j in range(3)]
            out.append(s)

    while at + 32 <= len(data):
        h = struct.unpack_from('<8i', data, at)
        at += 32
        if not 0 <= h[7] <= 400:
            break
        names = KEYS.get((h[0], h[3]))
        if names and h[7] >= 45:
            if now != (h[1], h[2]):
                close()
                now, have = (h[1], h[2]), {}
            for i, b in enumerate(names[:h[7]]):
                if b not in have:
                    m = struct.unpack_from('<12f', data, at + i * 48)
                    if rigid(m):
                        have[b] = m
        at += h[7] * 48
    close()
    return out


def far(a, b):
    return max(math.dist(a[k:k + 3], b[k:k + 3]) for k in range(0, 33, 3))


def main():
    folder = sys.argv[1] if len(sys.argv) > 1 else os.path.join('build', 'survey')
    paths = sorted(glob.glob(os.path.join(folder, '*_partial.bin')) + glob.glob(os.path.join(folder, '*_partial_gloves.bin')))
    paths += [os.path.join(folder, n + '.bin') for n in ('Machete_idle_slash', 'AT4R_rest', 'M320_vanilla')]
    rests = []
    for path in paths:
        name = os.path.basename(path)[:-4].replace('_partial', '').replace('_gloves', '').replace('_idle_slash', '').replace('_rest', '').replace('_vanilla', '')
        if name.startswith('og_') or name.startswith('RPK') or any(n == name for n, _ in rests):
            continue
        s = shapes(path)
        if len(s) < 50:
            sys.stderr.write('%s: %d pictures with both hands whole: none\n' % (name, len(s)))
            continue
        some = s[::8]
        best = max(some, key=lambda a: sum(far(a, b) < .006 for b in some))
        sys.stderr.write('%s: %d pictures, %d%% at its rest\n' % (name, len(s), 100 * sum(far(best, b) < .010 for b in some) / len(some)))
        rests.append((name, best))
    print('// How the hands hold each gun as it\'s carried (tools/hangrests.py, from build\\survey\'s recordings): written by it, not by hand.')
    print('inline constexpr Rest kRests[] = {')
    for name, s in rests:
        f = lambda v: ', '.join('%.4ff' % x for x in v)
        tips = ', '.join('{%s}' % f(s[k:k + 3]) for k in range(0, 30, 3))
        print('    {"%s",\n     {{%s},\n      {%s},\n      {%s}}},' % (name, tips, f(s[30:33]), f(s[33:42])))
    print('};')


if __name__ == '__main__':
    main()
