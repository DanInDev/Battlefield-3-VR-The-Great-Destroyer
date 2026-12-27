# The pilot's helmet in her arm on the way to her jet (src/walkhelmet.h), from the game's own clips, as src/walkhelmettables.h:
#   python -I walkhelmet.py <the fleet's package> <the helmet's package> <s_basicassets> <gamesounds --dump of pilothelmet_skeleton> <src folder>
#     (animations/antanimations/b_sp04_sub_area_fleet, animations/characters/sp/sp_jet/pilothelmet_animset and .../s_basicassets as gamesounds --ant writes
#     them out, unpacked)
# Three clips are read: WalkOnCarrier1p (her walk: where her right hand is on her chest all the way), PutOnHelmet (her arm in its first picture, where the game shows
# its helmet, and the helmet in her hand there, from the helmet's own clip) and WalkOnCarrier_Pilot_Helmet (the comrade's helmet under his arm: its mask on, its visor
# down). OUT, TURN and MOVE beside them are what the meshes asked for (docs/research/walk-helmet.md): with her arm as in that first picture the helmet is 21 mm in her
# hand; 10 degrees further from her body and the helmet turned and moved so, 0.4 mm.
import math, os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import antlib as A, antpose as P, rig

N, S = P.NAME, rig.SKELETON
CHEST, FIRST, HAND, LAST = N['Spine2'], N['RightShoulder'], N['RightHand'], N['RightShoulderPhys1']
OUT = -10.0                          # degrees her upper arm is turned about the chest's fore-and-aft line, away from her body
TURN = (-0.67, 0.144, 0.612)         # the helmet turned in her hand about its own axes (radians: x, then y, then z)
MOVE = (0.0029, 0.0185, -0.0048)     # ... and its shell's middle moved (metres, the hand's)
MIDDLE = (0.0, 0.045, -0.01)         # its shell's middle in the helmet
HOSE = (0.0, 0.2)                    # the hose's lower end: that much right and forward for one down
BENT = (0.25, 0.5, 0.75, 1.0, 1.0)   # ... bent so far at each of its five joints from the mask down
CARRIED = 2040                       # the comrade's picture the mask and the visor are taken from

def sub(a, b): return [x - y for x, y in zip(a, b)]
def cross(a, b): return [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]
def unit(a):
    n = math.sqrt(sum(x * x for x in a)); return [x / n for x in a]
def turned(m, v): return [sum(m[4 * i + j] * v[j] for j in range(3)) for i in range(3)]
def turn(ax, deg, p):  # about the line through p
    x, y, z = unit(ax); c, s = math.cos(math.radians(deg)), math.sin(math.radians(deg)); t = 1 - c
    r = [t * x * x + c, t * x * y - s * z, t * x * z + s * y, t * x * y + s * z, t * y * y + c, t * y * z - s * x, t * x * z - s * y, t * y * z + s * x, t * z * z + c]; o = []
    for i in range(3): o += r[3 * i:3 * i + 3] + [p[i] - sum(r[3 * i + k] * p[k] for k in range(3))]
    return tuple(o)

def curves(d, v):  # antlib.curves for a clip with plain numbers after its turns and places
    nq, nv = A.counts(v); n = nq + nv
    ints = lambda f: struct.unpack_from('<%dH' % v[f][0], d, v[f][1]); floats = lambda f: struct.unpack_from('<%df' % v[f][0], d, v[f][1])
    moving, values, times = ints('ChannelOffsets'), floats('Values'), list(ints('Keys')); row = [0.0] * (4 * n + v.get('NumFloats', 0)); keys = []
    for i, x in zip(ints('ConstOffsets'), floats('Consts')): row[i] = x
    for k in range(len(times)):
        for j, i in enumerate(moving): row[i] = values[k * len(moving) + j]
        key = [tuple(row[4 * i:4 * i + 4]) for i in range(n)]
        for i in range(nq):
            a, b, c = (x * 0.5 for x in key[i][:3]); sx, cx, sy, cy, sz, cz = math.sin(a), math.cos(a), math.sin(b), math.cos(b), math.sin(c), math.cos(c)
            key[i] = (sx * cy * cz - cx * sy * sz, cx * sy * cz + sx * cy * sz, cx * cy * sz - sx * sy * cz, cx * cy * cz + sx * sy * sz)
        keys.append(key)
    return times, keys
A.curves = curves

def channels(basic):  # her clips' lists of channels, by the slots' names
    d = open(basic, 'rb').read(); by = {x['__guid']: x for x in A.objects(d, {'LayoutAsset', 'LayoutHierarchyAsset', 'ChannelToDofAsset'})}
    n, o = next(x for g, x in by.items() if g.startswith('0008d151'))['LayoutAssets']; slots = []
    for i in range(n):
        q = by.get(d[o + 16 * i:o + 16 * i + 16].hex())
        if not q: slots += ['?'] * 8; continue
        c, p = q['Slots']; slots += [A.cstr(d, q['at'] + 0x10 + A.u32(d, p + 24 * k + 8)) for k in range(c)]
    for want in ('00084158', '00080968'):  # her walk's, her putting it on's
        g, x = next((g, x) for g, x in by.items() if g.startswith(want)); c, p = x['IndexData']; t = []
        for s in d[p:p + c]:
            a = slots[s] if s < len(slots) else '?.q'; t.append((N.get(a[:-2], -1) if a[-2:] in ('.q', '.t') else -1, a[-1] if a[-2:] in ('.q', '.t') else 'q'))
        P.TABLE[g] = t

def palette(clip, f):
    L = P.locals_of(clip.v, clip.channels(f / 30.0)); M = [None] * len(L)
    for b in range(len(L)): M[b] = L[b] if P.PARENT[b] < 0 else A.mul(M[P.PARENT[b]], L[b])
    return [A.mul(M[b], P.UNREST[b]) for b in range(len(L))]

class Helmet:  # its 16 bones, at rest and in its own clips
    def __init__(s, path, dump):
        t = open(dump).read(); s.up = [int(x) for x in re.findall(r'\[\d+\] (-?\d+)\n', t.split('Hierarchy: [16]')[1].split('LocalPose')[0])]
        f = [float(x) for x in re.findall(r'[xyz]: (\S+)', t.split('LocalPose')[1].split('ModelPose')[0])]; s.loc = []
        for i in range(16):
            r = f[12 * i:12 * i + 12]; s.loc.append((r[0], r[3], r[6], r[9], r[1], r[4], r[7], r[10], r[2], r[5], r[8], r[11]))
        s.rest = s.chain(s.loc); s.d = open(path, 'rb').read(); s.clips = [v for v in A.objects(s.d) if v['cls'] == 'CurveAnimationAsset']
    def chain(s, loc):
        M = []
        for b in range(16): M.append(loc[b] if s.up[b] < 0 else A.mul(M[s.up[b]], loc[b]))
        return M
    def at(s, which, f):  # (0 the comrade's: 16 turns, 16 unused places, 16 places; 1 her own: 15 and 15 from the second bone on)
        v = s.clips[which]; t, k = A.clip(s.d, v); i = 0
        while i + 1 < len(t) and t[i + 1] <= f: i += 1
        nq = A.counts(v)[0]; key, loc = k[i], list(s.loc)
        for c, b in enumerate(range(16 - nq, 16)):
            m = A.quat(key[c]); p = key[nq + (16 if nq == 16 else 0) + c]; loc[b] = m[:3] + (p[0],) + m[4:7] + (p[1],) + m[8:11] + (p[2],)
        return s.chain(loc)

def row(m): return '{' + ', '.join('%.6ff' % x for x in m) + '}'
def table(t, what, rows): return 'inline constexpr float %s = {  // %s\n' % (t, what) + ''.join('    %s,\n' % row(m) for m in rows) + '};\n'

def main(fleet, helmet, basic, dump, src):
    channels(basic); d = open(fleet, 'rb').read(); V = {v['name']: v for v in A.objects(d) if 'EndFrame' in v}
    walk, put, H = P.Clip(d, V['WalkOnCarrier1p Anim']), P.Clip(d, V['PutOnHelmet Anim']), Helmet(helmet, dump)
    # her chest, her arm and the helmet in the first picture of putting it on, all from the chest's own frame at rest
    pal = palette(put, 0); home = A.inv(pal[CHEST]); arm = {b: A.mul(home, pal[b]) for b in range(FIRST, LAST + 1)}; joint = lambda b: A.mul(arm[b], S[b][3])
    her = H.at(1, 0); held = A.mul(A.inv(A.mul(pal[HAND], S[HAND][3])), her[3]); root = A.inv(her[3])
    left, right, chest = A.mul(home, A.mul(pal[N['LeftArm']], S[N['LeftArm']][3])), joint(N['RightArm']), S[CHEST][3]
    up = turned(home, (0, 1, 0)); ax = sub(A.place(right), A.place(left)); k = sum(a * b for a, b in zip(ax, up)); side = unit([a - k * b for a, b in zip(ax, up)]); fore = cross(up, side)
    if sum((a - b) * c for a, b, c in zip(A.place(joint(HAND)), A.place(chest), fore)) < 0: fore = [-x for x in fore]
    away = turn(fore, OUT, A.place(right)); carry = dict(arm)
    for b in carry:
        if b != FIRST and b != LAST: carry[b] = A.mul(away, arm[b])
    # the helmet in her hand so: turned about its shell's middle
    cs = [(math.cos(a), math.sin(a)) for a in TURN]; (ca, sa), (cb, sb), (cc, sc) = cs
    R = A.mul((cc, -sc, 0, 0, sc, cc, 0, 0, 0, 0, 1, 0), A.mul((cb, 0, sb, 0, 0, 1, 0, 0, -sb, 0, cb, 0), (1, 0, 0, 0, 0, ca, -sa, 0, 0, sa, ca, 0)))
    R = list(A.mul(tuple(0 if i % 4 == 3 else x for i, x in enumerate(held)), R)); mid = [a + b for a, b in zip(A.place(A.mul(held, (1, 0, 0, MIDDLE[0], 0, 1, 0, MIDDLE[1], 0, 0, 1, MIDDLE[2]))), MOVE)]
    for i in range(3): R[4 * i + 3] = mid[i] - sum(R[4 * i + j] * MIDDLE[j] for j in range(3))
    R = tuple(R)
    # its mask and visor as the comrade's, the hose hanging from the mask
    his = H.at(0, CARRIED); st = [A.mul(A.inv(his[3]), m) for m in his]; at = [A.mul(A.inv(H.rest[3]), m) for m in H.rest]; on = A.mul(st[4], A.inv(at[4])); q = [A.mul(on, m) for m in at]
    back = A.inv(A.mul(A.mul(carry[HAND], S[HAND][3]), R)); want = unit(turned(back, [HOSE[0] * s + HOSE[1] * f - u for s, f, u in zip(side, fore, up)]))
    way = unit(sub(A.place(q[14]), A.place(q[11]))); bend = cross(way, want); angle = math.degrees(math.acos(max(-1, min(1, sum(a * b for a, b in zip(way, want))))))
    G = (1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0); was = 0
    for b, f in zip((10, 11, 12, 13, 14), BENT): G = A.mul(turn(bend, angle * (f - was), A.place(A.mul(G, q[b]))), G); was = f; st[b] = A.mul(G, q[b])
    for b in (8, 9): st[b] = A.mul(G, q[b])
    inHand = lambda hold, bones: [A.mul(A.mul(A.mul(S[HAND][3], hold), m), A.inv(r)) for m, r in zip(bones, H.rest)]
    carried, given = inHand(R, st), inHand(held, [A.mul(root, m) for m in her])
    # her hand on her chest all along the walk: its middle, and the picture with the least worst turn from it
    hands = []
    for f in range(0, 2594, 8): p = palette(walk, f); hands.append(A.mul(A.inv(p[CHEST]), p[HAND]))
    spot = lambda m: A.place(A.mul(m, S[HAND][3])); mean = [sum(spot(m)[i] for m in hands) / len(hands) for i in range(3)]; best = min(hands[::4], key=lambda a: max(A.angle(a, b) for b in hands[::2]))
    print('walk: from the middle at most %.3f m and %.1f degrees; to the first picture of putting it on at least %.3f m and %.1f degrees' % (max(A.dist(spot(m), mean) for m in hands),
          max(A.angle(best, m) for m in hands), min(A.dist(spot(m), spot(arm[HAND])) for m in hands), min(A.angle(arm[HAND], m) for m in hands)))
    t = '''#pragma once
// Made by tools/ant/walkhelmet.py from the game's own clips (WalkOnCarrier1p, PutOnHelmet, WalkOnCarrier_Pilot_Helmet): not by hand. 3x4s by rows (turn | place), metres,
// each a move of a bone's skin from the bind pose. docs/research/walk-helmet.md.

namespace walkhelmet {

inline constexpr int kChest = %d, kFirst = %d, kHand = %d, kArm = %d, kHelmet = 16;  // her bones in the first person's skeleton (her right arm: kArm from kFirst on), the helmet's
''' % (CHEST, FIRST, HAND, LAST - FIRST + 1)
    t += table('kArmCarry[kArm][12]', 'her right arm with the helmet in it, each bone from her chest', [carry[b] for b in range(FIRST, LAST + 1)])
    t += table('kArmJoint[kArm][3]', "... each one's joint at rest", [A.place(S[b][3]) for b in range(FIRST, LAST + 1)])
    t += table('kHelmetCarry[kHelmet][12]', 'the helmet in her hand so: each of its bones from the hand', carried)
    t += table('kHelmetPut[kHelmet][12]', "... and as the game's own is in it as she begins to put it on", given)
    t += table('kHelmetJoint[kHelmet][3]', "... each one's joint at rest", [A.place(m) for m in H.rest])
    t += 'inline constexpr float kWalkHand[12] = %s;  // her hand from her chest, the middle of the walk\n' % row(best)
    t += "inline constexpr float kWalkSpot[3] = %s;  // ... and where its joint is there, the mean\n" % row(mean)
    t += 'inline constexpr float kPutHand[12] = %s;  // ... in the first picture of putting it on\n' % row(arm[HAND])
    open(os.path.join(src, 'walkhelmettables.h'), 'wb').write((t + '\n}  // namespace walkhelmet\n').replace('\n', '\r\n').encode('utf-8'))

    # her hand from her chest all through each clip of hers with these arms, for tools/walkhelmettest.cpp
    names = ['WalkOnCarrier1p Anim', 'PutOnHelmet Anim'] + sorted(k for k in V if re.match(r'(ClimbInCockpit|CloseCanopy|CockpitTakeoff)\w* Anim$', k) and V[k].get('EndFrame', 0) > 60)
    t = "// Made by tools/ant/walkhelmet.py from the game's own clips: her right hand from her chest (their skins' moves), picture by picture. {clip, picture, the 3x4}\n"
    t += ''.join('// clip %d: %s\n' % (i, k) for i, k in enumerate(names)) + 'constexpr struct Hand { int clip, frame; float m[12]; } kHands[] = {\n'
    for i, k in enumerate(names):
        try: c = P.Clip(d, V[k]); palette(c, 0)
        except Exception as e: print('left out:', k, type(e).__name__, e); continue
        for f in range(0, int(V[k]['EndFrame']), 24 if i == 0 else 3 if i == 1 else 20):
            p = palette(c, f); t += '    {%d, %d, %s},\n' % (i, f, row(A.mul(A.inv(p[CHEST]), p[HAND])))
    open(os.path.join(src, '..', 'tools', 'walkhelmet_clips.inc'), 'wb').write((t + '};\n').replace('\n', '\r\n').encode('utf-8'))

if __name__ == '__main__': main(*sys.argv[1:6])
