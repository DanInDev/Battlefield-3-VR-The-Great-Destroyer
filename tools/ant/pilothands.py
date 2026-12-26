# The pilot's own hands in Going Hunting's takeoff (her clip CockpitTakeoff1p, read from the game's files) as tables for the mod's hands:
#   python -I pilothands.py <the fleet's package> <s_basicassets> <src folder>
#     (animations/antanimations/b_sp04_sub_area_fleet and .../s_basicassets as gamesounds --ant writes them out, unpacked)
# writes thumbsupposes.h: her thumbs up (the picture 28), each finger's moves in the gloves' bind space from the palm out, for each of the four hand meshes; and
# jetgripposes.h: her right hand on the stick (picture 120) and her left on the grab handle (picture 300), in the jet's own frame (the mesh's: x, y up, z the nose).
# The bends beside them, in degrees a joint, are what each hand's own mesh asked for: as the game has her, the finger tips are 5 to 11 mm in her palm, and the
# handle's tube 17 mm in it (nobody sees it there; in a headset it's looked at from 30 cm). docs/research/thumbs-up.md, docs/research/jet-grips.md.
import math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import antlib as A, antpose as P, rig

N, S = P.NAME, rig.SKELETON
F = ('Thumb', 'Index', 'Middle', 'Ring', 'Pinky')
# degrees at the knuckle, the middle and the last joint (positive: closed further), and at the knuckle about the palm's own way out (between the fingers)
UP = {'Pilot': {'Index': (-15, 10, 0, 1), 'Middle': (-1, 0, 0), 'Ring': (-8, 0, 1, -3), 'Pinky': (-8, -9, -3, -10)},
      'Marine': {'Index': (-14, 4, 0), 'Middle': (-4, 0, 0), 'Ring': (-16, 8, 9, -6), 'Pinky': (-8, -9, 17, -8)},
      'Dima': {'Index': (-12, 2, 2), 'Middle': (-6, 0, 0), 'Ring': (-5, 0, 0), 'Pinky': (-7, 0, -1, -0.5)},
      'Bare': {'Index': (-6, 2, 1, -5.5), 'Ring': (-0.5, 7.5, 2, -3), 'Pinky': (-1, 0, -4, -2)}}
# ... and how far the whole hand is moved first (metres, the jet's frame)
GRIP = {'stick': {'move': (-0.0019, 0.0002, -0.0001), 'Thumb': (0, 6, 0), 'Index': (2, -8, -1), 'Middle': (8, -1, -1), 'Ring': (4, 1, -7), 'Pinky': (1, -17, 8)},
        # (the left hand on the stick, as a right one on the stick's mirror image: its trigger is in the palm there; moved and turned, metres and the jet's frame)
        'stickleft': {'move': (-0.0001, 0, 0), 'turn': [0.999098, 0.022186, -0.036206, 0.093723, -0.021871, 0.999720, 0.009061, -0.037725, 0.036397, -0.008261, 0.999303, 0.001067],
                      'Thumb': (-4, 8, 2), 'Index': (-5, -10, -1), 'Middle': (1, -6, -1), 'Ring': (11, 47, 4), 'Pinky': (-6, -5, 0)},
        'handle': {'move': (-0.0168, 0.0228, -0.0115), 'Thumb': (8, 0, -1), 'Index': (-4, -8, -2), 'Middle': (-17, -10, 3), 'Ring': (-3, -22, -15), 'Pinky': (-13, -13, -4)},
        # (the left hand reached across to the RIGHT handle: her hold turned with the tube there, which slants the other way, and moved to its middle)
        'handleacross': {'move': (-0.0012, 0.0003, 0.0003), 'turn': [0.604404, -0.778339, -0.169954, 1.219054, 0.753305, 0.627772, -0.196047, 1.006913, 0.259283, -0.009535, 0.965754, 0.073942],
                         'Thumb': (12, -3, -1), 'Index': (-3, -8, -1), 'Middle': (-14, -15, 11), 'Ring': (3, -27, -20), 'Pinky': (-4, -18, -5)}}

def channels(basic):  # the takeoff's own list of channels (00080968), by the slots' names
    d = open(basic, 'rb').read()
    by = {x['__guid']: x for x in A.objects(d, {'LayoutAsset', 'LayoutHierarchyAsset', 'ChannelToDofAsset'})}
    h = next(x for g, x in by.items() if x['cls'] == 'LayoutHierarchyAsset' and x['name'] == '1P_Upperbody_DOF' and g.startswith('0008721d'))
    n, o = h['LayoutAssets']; U = []
    for i in range(n):
        q = by.get(d[o + 16 * i:o + 16 * i + 16].hex())
        if not q: U.append('?'); continue
        c, p = q['Slots']; U += [A.cstr(d, q['at'] + 0x10 + A.u32(d, p + 24 * k + 8)) for k in range(c)]
    g, x = next((g, x) for g, x in by.items() if g.startswith('00080968')); c, p = x['IndexData']
    # (its slots begin 12 before that layout's; 131 turns, then 60 places)
    P.TABLE[g] = [(N.get(U[s - 12][:-2], -1) if 12 <= s < 158 else -1, U[s - 12][-1] if 12 <= s < 158 else ('q' if i < 131 else 't')) for i, s in enumerate(d[p:p + c])]
    P.TABLE['00080968' + '0' * 24] = P.TABLE[g]

def palette(clip, t):
    L = P.locals_of(clip.v, clip.channels(t)); M = [None] * len(L)
    for b in range(len(L)): M[b] = L[b] if P.PARENT[b] < 0 else A.mul(M[P.PARENT[b]], L[b])
    return [A.mul(M[b], P.UNREST[b]) for b in range(len(L))]

def sub(a, b): return [x - y for x, y in zip(a, b)]
def cross(a, b): return [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]
def unit(a):
    n = math.sqrt(sum(x * x for x in a)); return [x / n for x in a]
def turn(ax, deg, p):
    c, s = math.cos(math.radians(deg)), math.sin(math.radians(deg)); t = 1 - c; x, y, z = ax
    r = [t * x * x + c, t * x * y - s * z, t * x * z + s * y, t * x * y + s * z, t * y * y + c, t * y * z - s * x, t * x * z - s * y, t * y * z + s * x, t * z * z + c]; o = []
    for i in range(3): o += r[3 * i:3 * i + 3] + [p[i] - sum(r[3 * i + k] * p[k] for k in range(3))]
    return o
def rest(n): return A.place(S[N[n]][3])

def fingers(pal, side, bends):  # each finger's three moves with its bends
    J = [[rest('%sHand%s%d' % (side, f, d)) for d in (1, 2, 3)] for f in F]
    out = cross(sub(J[1][0], J[4][0]), unit(sub(J[2][0], rest(side + 'Hand'))))  # out of the palm
    out = unit([-x for x in out] if side == 'Left' else out); got = []
    for f in range(5):
        ax = unit(cross(unit(sub(J[f][1], J[f][0])), out)); b = list(bends.get(F[f], (0, 0, 0))) + [0]
        T = [pal[N['%sHand%s%d' % (side, F[f], d)]] for d in (1, 2, 3)]; L = [T[0], A.mul(A.inv(T[0]), T[1]), A.mul(A.inv(T[1]), T[2])]
        L = [A.mul(L[k], turn(ax, b[k], J[f][k])) for k in range(3)]; L[0] = A.mul(turn(out, b[3], J[f][0]), L[0])
        got.append([L[0], A.mul(L[0], L[1]), A.mul(A.mul(L[0], L[1]), L[2])])
    return got
def mirror(m): return [-x if i in (1, 2, 3, 4, 8) else x for i, x in enumerate(m)]
def row(m): return '{' + ', '.join('%.6ff' % x for x in m) + '}'
def write(path, text): open(path, 'wb').write(text.replace('\n', '\r\n').encode('utf-8'))

def main(fleet, basic, src):
    channels(basic); d = open(fleet, 'rb').read()
    clip = P.Clip(d, next(v for v in A.objects(d) if v.get('name') == 'CockpitTakeoff1p Anim' and 'EndFrame' in v))
    pal = palette(clip, 28 / 30.0); home = A.inv(pal[N['RightHand']]); on = [A.mul(home, m) for m in pal]
    t = """#pragma once
// Made by tools/ant/pilothands.py from the game's own clip (CockpitTakeoff1p, its picture 28: the pilot's thumbs up): not by hand. Each finger's move after its
// first, second and third joint from the palm, the palm at rest, in the gloves' bind space; the left hand's (her right one mirrored), the thumb first.

namespace thumbsup {

enum Who : int { kPilot, kMarine, kDima, kBare, kWho };
inline constexpr const char* kWhoName[kWho] = {"the pilot's glove", "the marines' glove", "Dima's hand", "the bare hand"};
inline constexpr float kPose[kWho][5][3][12] = {
"""
    for who in UP:
        t += '    {  // %s\n' % who
        for f, m in zip(F, fingers(on, 'Right', UP[who])): t += '        {' + ',\n         '.join(row(mirror(x)) for x in m) + '},  // %s\n' % f.lower()
        t += '    },\n'
    write(os.path.join(src, 'thumbsupposes.h'), t + '};\n\n}  // namespace thumbsup\n')

    jet = [0, 0, -1, 0, 0, 1, 0, 0, 1, 0, 0, 3.063]  # the clip's own root in the jet
    t = """#pragma once
// Made by tools/ant/pilothands.py from the game's own clip (CockpitTakeoff1p): not by hand. The pilot's hands on her stick and on a grab handle: the hand's place
// (a move from the gloves' bind space into the jet's own frame, the mesh's: x, y up, z the nose), and each finger's moves after its first, second and third joint
// from the palm, the palm at rest, in the LEFT glove's layout (the stick's hand is her right one, mirrored), the thumb first.

namespace jetgrips {

"""
    for name, k, side in (('Stick', 120, 'Right'), ('StickLeft', 120, 'Right'), ('Handle', 300, 'Left'), ('HandleAcross', 300, 'Left')):
        g = GRIP[name.lower()]; m = g.get('move', (0, 0, 0)); pal = palette(clip, k / 30.0); palm = A.mul(jet, pal[N[side + 'Hand']]); at = A.mul([1, 0, 0, m[0], 0, 1, 0, m[1], 0, 0, 1, m[2]], A.mul(g['turn'], palm) if 'turn' in g else palm)
        if name == 'StickLeft': at = mirror(at)
        home = A.inv(pal[N[side + 'Hand']]); on = [A.mul(home, x) for x in pal]; flip = mirror if side == 'Right' else (lambda x: x)
        t += 'inline constexpr float k%sPalm[12] = %s;  // %s\ninline constexpr float k%sFingers[5][3][12] = {\n' % (name, row(at), {'Stick': 'her right hand', 'StickLeft': "the left hand there", 'Handle': 'her left hand', 'HandleAcross': 'the left hand on the right handle'}[name], name)
        for f, x in zip(F, fingers(on, side, g)): t += '    {' + ',\n     '.join(row(flip(y)) for y in x) + '},  // %s\n' % f.lower()
        t += '};\n'
    write(os.path.join(src, 'jetgripposes.h'), t + '\n}  // namespace jetgrips\n')

if __name__ == '__main__': main(*sys.argv[1:4])
