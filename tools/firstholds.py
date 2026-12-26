#!/usr/bin/env python3
"""src/firstholds.inc: how the game's own hands hold each gun at rest, bone by bone on the gun's frame, from the recordings of its reload
(build/survey, weapon.txt "allrec"): the set src/firstrest.h starts a new player's guns with.

    python tools/firstholds.py <build/survey> [firstrest_<level>.bin ...] > src/firstholds.inc

A firstrest.bin the mod wrote in the game (src/firstrest.h's file; build/handover/army_1221/firstrest_<level>.bin) gives the guns, with a foregrip or without,
that no recording has; --compare with such files says how far each of their holds is from the recording's, whose arms each was learnt on.

Each gun's picture nearest all its others with both palms where they rest on it (the row's of skin.cpp's kHeldKinds, within 8 mm), one whole picture of
the game's, nothing averaged. A bone's matrix there is the same in every draw of a picture and on every level's arms (dimaarms.h, barehold.h); --compare says
how far apart two recordings of one gun are. (docs/research/first-hold.md: which guns, and which have no recording.)
"""
import math
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))


def table(path, name):
    text = open(os.path.join(HERE, '..', 'src', path), encoding='utf-8').read()
    body = re.search(name + r'\[[^=;]*=\s*\{(.*?)\};', text, re.S).group(1)
    return [int(x) for x in re.findall(r'-?\d+', body)]


GLOVES = table('dimaarms.h', 'kMarineGloves')
FOREARMS = table('dimaarms.h', 'kMarineForearms')
DRAWS = {(13755, 15051): GLOVES, (2016, 13035): FOREARMS, (9684, 6759): table('dimaarms.h', 'kGlovesBones'), (4890, 16443): table('dimaarms.h', 'kFingersBones'),
         (3882, 27372): table('dimaarms.h', 'kSleevesBones'), (9060, 53448): table('dimaarms.h', 'kHandsDepthBones')}
EMPTY = {(9684, 6759): {21}, (3882, 27372): {2, 3, 8}, (9060, 53448): {0, 3, 10}, (2016, 13035): {5, 7, 15}}
# The bones kept: the gloves' 45 and the bare forearms' others (src/firstrest.h kBones, in its order).
BONES = GLOVES + [45, 46, 77, 118, 119, 120, 150]
RIGHT, LEFT = 122, 50                            # the right hand's root's bone (the gloves' 37 = 122), the left hand's (their 1 = 50)
RIGHT_PALM, LEFT_PALM = (-0.505, 1.129, 0.150), (0.537, 1.098, 0.207)

# The guns: the recording, the body's indices, its draw's start and frame bone, the palms' rest on it (None: as recorded), a foregrip on it.
GUNS = [
    ('M320', 12768, 0, 2, (-0.063, -0.091, 0.224), (0.007, -0.144, 0.687), 0),  # the M416, the left hand on its handguard
    ('RPK_partial', 24492, 0, 3, (-0.032, -0.080, 0.192), (-0.001, -0.029, 0.585), 0),
    ('AN94_partial', 16188, 0, 0, (-0.023, -0.059, 0.192), (0.002, -0.018, 0.561), 0),
    ('AEK971_partial', 21585, 0, 4, (-0.024, -0.079, 0.208), (0.004, -0.031, 0.551), 0),
    ('AK74M_partial', 21723, 0, 2, (-0.032, -0.080, 0.193), (0.001, -0.031, 0.548), 0),
    ('AK74M_foregrip', 21723, 0, 2, (-0.032, -0.079, 0.192), (0.040, -0.047, 0.561), 1),
    ('G3A3_partial', 23064, 0, 0, (-0.034, -0.082, 0.241), (0.020, -0.007, 0.616), 0),
    ('KH2002_partial', 15237, 0, 3, (-0.025, -0.099, 0.234), (0.016, -0.059, 0.447), 0),
    ('M16A4_partial', 17013, 312, 4, (-0.054, -0.123, 0.256), (0.014, -0.041, 0.636), 0),
    ('M4A1_partial', 22194, 312, 2, (-0.054, -0.114, 0.255), (0.012, -0.041, 0.612), 0),
    ('M240_partial', 27588, 2364, 3, (-0.023, -0.115, 0.196), (0.018, -0.065, 0.678), 0),
    ('FIM92A_partial', 20298, 354, 0, (-0.046, -0.132, 0.593), (0.025, -0.146, 0.993), 0),
    ('AKS74u_partial', 17991, 0, 2, (-0.031, -0.080, 0.193), (0.003, -0.035, 0.517), 0),
    ('UMP45_partial', 19314, 234, 2, (-0.053, -0.066, 0.223), (0.004, -0.026, 0.538), 0),
    ('M1014_partial', 13377, 0, 3, (-0.045, -0.035, 0.232), (-0.017, 0.020, 0.660), 0),
    ('MK11_partial', 12456, 2214, 0, (-0.054, -0.114, 0.254), (0.012, -0.041, 0.612), 0),
    ('M249_partial', 24291, 2808, 3, (-0.021, -0.107, 0.218), (0.028, -0.084, 0.583), 0),
    ('PKP_partial', 23298, 2310, 7, (-0.054, -0.112, 0.251), (0.015, -0.073, 0.715), 0),
    ('AT4R_rest', 15987, 0, 0, (-0.091, 0.023, 0.409), (0.037, -0.047, 0.883), 0),
    ('SAIGA12K_partial', 14970, 0, 2, (-0.032, -0.080, 0.193), (-0.006, -0.034, 0.589), 0),
    ('R870_partial', 12246, 0, 3, (-0.040, -0.0236, 0.2422), (-0.0166, 0.0197, 0.6595), 0),
    ('SCARH_partial', 15030, 0, 3, (-0.054, -0.105, 0.260), (0.004, -0.035, 0.591), 0),
    ('M320ALONE_fire', 12450, 0, 0, None, None, 0),
    ('ASVal_partial', 15012, 0, 1, (-0.0316, -0.0795, 0.1909), (0.0027, -0.0349, 0.5175), 0),
    ('F2000_partial', 18720, 0, 4, (-0.0242, -0.0693, 0.2944), (0.0053, -0.0799, 0.4885), 0),
    ('SG553LB_partial', 17937, 0, 3, (-0.0553, -0.1062, 0.2591), (0.0060, -0.0483, 0.6109), 0),
    ('SG553LB_foregrip', 17937, 0, 3, (-0.055, -0.106, 0.259), (0.040, -0.047, 0.585), 1),
    ('MP7R_partial', 24186, 0, 3, (-0.0463, -0.0852, 0.2509), (0.0452, -0.0627, 0.4783), 0),
    ('G36C_partial', 21105, 0, 0, (-0.0331, -0.0791, 0.2139), (0.0054, -0.0299, 0.5380), 0),
    ('G36C_foregrip', 21105, 0, 0, (-0.033, -0.078, 0.211), (0.040, -0.047, 0.605), 1),
    ('P90_partial', 16398, 0, 3, (-0.0512, -0.0925, 0.2905), (0.0097, -0.0706, 0.4683), 0),
]
COMPARE = [('PKP_burst', 'PKP_partial'), ('AK74M_empty', 'AK74M_partial'), ('MK11_dry', 'MK11_partial'), ('ASVal_empty', 'ASVal_partial')]


def moved(m, p):
    return [m[r * 4] * p[0] + m[r * 4 + 1] * p[1] + m[r * 4 + 2] * p[2] + m[r * 4 + 3] for r in range(3)]


def compose(a, b):
    return [sum(a[r * 4 + k] * b[k * 4 + c] for k in range(3)) + (a[r * 4 + 3] if c == 3 else 0.0) for r in range(3) for c in range(4)]


def invert(m):
    t = [m[3], m[7], m[11]]
    out = []
    for c in range(3):
        out += [m[c], m[4 + c], m[8 + c], -sum(m[r * 4 + c] * t[r] for r in range(3))]
    return out


def rigid(m):
    return all(abs(sum(m[r * 4 + i] * m[r * 4 + j] for r in range(3)) - (i == j)) < 2e-3 for i in range(3) for j in range(i, 3))


def pictures(path, body, start, frame_bone):
    """Each picture's (one eye's) bones on the gun's frame."""
    data = open(path, 'rb').read()
    bare_glove, only, fore = table('barehold.h', 'kBareGlove'), table('barehold.h', 'kGloveOnly'), table('barehold.h', 'kForearmsDraw')
    at, now, have, gun, out = 0, None, {}, None, []

    def close():
        if gun and all(b in have for b in GLOVES):
            inverse = invert(gun)
            out.append({b: compose(inverse, have[b]) for b in BONES if b in have})

    while at + 32 <= len(data):
        h = struct.unpack_from('<8i', data, at)
        at += 32
        if not 0 <= h[7] <= 400:
            break
        if h[0] == 1:  # (the bare arms noted again, by the eye)
            at += h[7] * 48
            continue
        if now != (h[1], h[2]):
            close()
            now, have, gun = (h[1], h[2]), {}, None
        key = (h[0], h[3])
        m = lambda i: struct.unpack_from('<12f', data, at + i * 48)
        if key == (body, start):
            gun = m(frame_bone)
        elif key in DRAWS:
            for i, b in enumerate(DRAWS[key][:h[7]]):
                if b not in have and i not in EMPTY.get(key, ()):
                    v = m(i)
                    if rigid(v):
                        have[b] = v
        elif key in ((18108, 16053), (18108, 13371)):  # the bare arms in their own numbers (barestate.h)
            for i, g in enumerate(bare_glove):
                if g >= 0:
                    have.setdefault(GLOVES[g], m(i))
            for g, i in zip(only[::2], only[1::2]):
                have.setdefault(GLOVES[g], m(i))
            for k, i in enumerate(fore):
                if i >= 0:
                    have.setdefault(FOREARMS[k], m(i))
        at += h[7] * 48
    close()
    return out


def palms(p):
    return moved(p[RIGHT], RIGHT_PALM), moved(p[LEFT], LEFT_PALM)


# A point of each bone's own (the hand's bind place) to measure it by.
def far(a, b):
    worst = 0.0
    for bone in a:
        if bone in b:
            bind = LEFT_PALM if bone < 100 else RIGHT_PALM
            worst = max(worst, math.dist(moved(a[bone], bind), moved(b[bone], bind)))
    return worst


def rest_of(folder, gun):
    name, body, start, frame_bone, right, left, _ = gun
    every = pictures(os.path.join(folder, name + '.bin'), body, start, frame_bone)
    if right:
        every = [p for p in every if math.dist(palms(p)[0], right) < 0.008 and (not left or math.dist(palms(p)[1], left) < 0.008)]
    if not every:
        return None, 0
    some = every[::max(1, len(every) // 60)]
    best = min(some, key=lambda a: sorted(far(a, b) for b in some)[len(some) // 2])
    return best, len(every)


ARMS = ['?', "the Marines' gloves", "Dima's gloves", "Blackburn's bare arms"]
FILE_HEAD, FILE_ENTRY = '<8s4IQ', '<I4B624fQ48f'  # src/firstrest.h's Header and Entry


def kept(path):
    """The holds of a firstrest.bin: (gun, arms, foregrip, {bone: matrix}); an empty list, said why, for a file the mod itself wouldn't use."""
    data = open(path, 'rb').read()
    head, entry = struct.calcsize(FILE_HEAD), struct.calcsize(FILE_ENTRY)
    if len(data) < head:
        sys.stderr.write('%s: too short\n' % path)
        return []
    magic, version, size, count, _, total = struct.unpack_from(FILE_HEAD, data)
    if magic != b'BF3VRFR\0' or version != 1 or size != entry or len(data) != head + count * entry:
        sys.stderr.write("%s: not a file of the mod's, or another version's\n" % path)
        return []
    h = 1469598103934665603
    for b in data[head:]:
        h = ((h ^ b) * 1099511628211) & 0xffffffffffffffff
    if h != total:
        sys.stderr.write('%s: damaged\n' % path)
        return []
    out = []
    for i in range(count):
        v = struct.unpack_from(FILE_ENTRY, data, head + i * entry)
        rel, have = v[5:5 + 624], v[5 + 624]
        out.append((v[0], v[1], v[2], {b: list(rel[k * 12:k * 12 + 12]) for k, b in enumerate(BONES) if have >> k & 1}))
    return out


def quaternion(m):
    r = lambda i, j: m[i * 4 + j]
    t = r(0, 0) + r(1, 1) + r(2, 2)
    if t > 0:
        s = math.sqrt(t + 1) * 2
        q = [(r(2, 1) - r(1, 2)) / s, (r(0, 2) - r(2, 0)) / s, (r(1, 0) - r(0, 1)) / s, s / 4]
    else:
        i = max(range(3), key=lambda k: r(k, k))
        j, k = (i + 1) % 3, (i + 2) % 3
        s = math.sqrt(max(1e-9, 1 + r(i, i) - r(j, j) - r(k, k))) * 2
        q = [0, 0, 0, (r(k, j) - r(j, k)) / s]
        q[i], q[j], q[k] = s / 4, (r(j, i) + r(i, j)) / s, (r(k, i) + r(i, k)) / s
    n = math.sqrt(sum(x * x for x in q))
    return [x / n for x in q]


def main():
    folder = sys.argv[1]
    guns = {g[0]: g for g in GUNS}
    files = [a for a in sys.argv[2:] if not a.startswith('--')]
    if '--compare' in sys.argv:
        for a, b in COMPARE:
            like = guns[b]
            x, y = rest_of(folder, (a,) + like[1:])[0], rest_of(folder, like)[0]
            sys.stderr.write('%s and %s: no bone more than %.1f mm apart\n' % (a, b, 1000 * far(x, y)))
        for path in files:
            for gun, arms, foregrip, hold in kept(path):
                like = [g for g in GUNS if g[1] == gun and g[6] == foregrip]
                x = rest_of(folder, like[0])[0] if like else None
                sys.stderr.write('%s: %d%s on %s: %s\n' % (os.path.basename(path), gun, ', its foregrip on' if foregrip else '', ARMS[arms],
                                                          'no bone more than %.1f mm from %s' % (1000 * far(x, hold), like[0][0]) if x else 'no recording'))
        return
    print('// How the game\'s own hands hold each gun at rest, bone by bone on the gun\'s frame (tools/firstholds.py, from build\\survey\'s recordings): written by it, not by hand.')
    print('// A row a bone, firstrest.h\'s kBones in order: its turn (a quaternion x y z w, 1 = 32767) and its place (hundredths of a millimetre). All 0: not recorded.')
    print('inline constexpr Shipped kShipped[] = {')
    done, more = set(), []
    for path in files:  # (the Marines' gloves before others' arms: those the recordings are of. The SMAW, 0, needs its tube's place with it: the file's alone.)
        for gun, arms, foregrip, hold in sorted(kept(path), key=lambda e: e[1]):
            if gun:
                more.append(((os.path.splitext(os.path.basename(path))[0], gun, 0, 0, None, None, foregrip), hold))
    for gun, hold in [(g, None) for g in GUNS] + more:
        if (gun[1], gun[6]) in done:
            continue
        best, count = (hold, 1) if hold else rest_of(folder, gun)
        if not best:
            sys.stderr.write('%s: no picture at rest\n' % gun[0])
            continue
        done.add((gun[1], gun[6]))
        r, l = palms(best)
        sys.stderr.write('%-18s %5d pictures at rest, %d of %d bones, palms (%.3f %.3f %.3f) (%.3f %.3f %.3f)\n' % ((gun[0], count, len(best), len(BONES)) + tuple(r) + tuple(l)))
        rows = []
        for b in BONES:
            if b in best:
                m = best[b]
                rows.append('{%s}' % ','.join('%d' % round(v) for v in [32767 * q for q in quaternion(m)] + [1e5 * m[3], 1e5 * m[7], 1e5 * m[11]]))
            else:
                rows.append('{}')
        print('    {%d, %d, "%s", {' % (gun[1], gun[6], gun[0]))
        for k in range(0, len(rows), 4):
            print('        %s,' % ', '.join(rows[k:k + 4]))
        print('    }},')
    print('};')


if __name__ == '__main__':
    main()
