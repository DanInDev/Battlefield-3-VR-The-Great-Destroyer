# Makes rig.py (the channels' names and the first-person skeleton) from the game's own files, once:
#   python -I makerig.py <s_basicassets package, inflated> <gamesounds --dump of animations/skeletons/venice1pske01> <...weaponske01> <out rig.py>
#   python -I makerig.py header <out tools/antrig.h>        (the same tables for tools/antclip.cpp, from rig.py)
# The channels: a clip's ChannelToDofAsset gives each channel's place in the set "1P_Upperbody_DOF" (eleven layouts in a row, 146 slots, named
# "<bone>.q" a turn and "<bone>.t" a place). The skeleton: Venice1pSke01's bones, parents, local and model poses.
import os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import antlib as A

def skeleton(path):
    t = open(path, encoding='utf-8').read()
    names = [m[1] for m in re.findall(r'^    \[(\d+)\] "(.*)"', t, re.M)]
    h = t[t.index('  Hierarchy:'):t.index('  LocalPose:')]
    parents = [int(x) for x in re.findall(r'\] (-?\d+)', h.split('\n', 1)[1])]
    def poses(a, b):
        f = [float(x) for x in re.findall(r'^ +[xyz]: (\S+)', t[a:b], re.M)]
        out = []
        for i in range(len(f) // 12):
            r, u, w, p = (f[12 * i + 3 * k:12 * i + 3 * k + 3] for k in range(4))
            out.append(tuple(x for k in range(3) for x in (r[k], u[k], w[k], p[k])))
        return out
    lp, mp = t.index('  LocalPose:'), t.index('  ModelPose:')
    return names, parents, poses(lp, mp), poses(mp, t.index('  WeaponBoneName:'))

def main(shared, ske, wep, out):
    d = open(shared, 'rb').read()
    by = {v['__guid']: v for v in A.objects(d, {'LayoutAsset', 'LayoutHierarchyAsset', 'ChannelToDofAsset'})}
    dof = next(v for v in by.values() if v['name'] == '1P_Upperbody_DOF')
    n, o = dof['LayoutAssets']
    slots = []
    for i in range(n):
        v = by[d[o + 16 * i:o + 16 * i + 16].hex()]
        c, p = v['Slots']
        for k in range(c):
            q = v['at'] + 0x10 + A.u32(d, p + 24 * k + 8)
            slots.append(A.cstr(d, q))
    assert len(slots) == 146, len(slots)
    chan = {}
    for v in by.values():
        if v['cls'] != 'ChannelToDofAsset' or v['StorageType'] != 1: continue
        c, p = v['IndexData']
        ix = list(d[p:p + c])
        if max(ix) < 146:
            names = [slots[i] for i in ix]
            nq = sum(x.endswith('.q') for x in names)
            if v['__guid'][:8] in ('00080b37', '000840dd') and all(x.endswith('.q') for x in names[:nq]) and all(x.endswith('.t') for x in names[nq:]):  # the reloads' and holds', the zooms'
                chan[v['__guid']] = names
    S, W = skeleton(ske), skeleton(wep)
    f6 = lambda p: '(' + ', '.join('%.9g' % x for x in p) + ')'
    with open(out, 'w', newline='\n') as f:
        f.write('# Made by makerig.py from the game\'s own files; not by hand.\n# CHANNELS: a clip\'s ChannelToDofAsset -> each channel\'s bone and whether it is its turn (.q) or its place (.t), both from its parent.\nCHANNELS = {\n')
        for g, names in chan.items():
            f.write("    '%s': [\n" % g)
            for i in range(0, len(names), 6): f.write('        ' + ', '.join("'%s'" % x for x in names[i:i + 6]) + ',\n')
            f.write('    ],\n')
        f.write('}\n')
        for nm, (names, par, loc, mod) in (('SKELETON', S), ('WEAPON', W)):
            f.write('# %s: (bone, its parent, its place from its parent at rest, its place in the model at rest): 3x4s, rows.\n%s = [\n' % (nm, nm))
            for a, b, l, m in zip(names, par, loc, mod): f.write("    ('%s', %d, %s, %s),\n" % (a, b, f6(l), f6(m)))
            f.write(']\n')
    print({k: len(v) for k, v in chan.items()}, len(S[0]), len(W[0]))
def header(out):
    import rig
    at = {n: i for i, (n, _, _, _) in enumerate(rig.SKELETON)}
    f12 = lambda m: '{' + ', '.join(('%.9g' % x) + ('f' if '.' in '%.9g' % x or 'e' in '%.9g' % x else '.0f') for x in m) + '}'
    with open(out, 'w', newline='\n') as f:
        f.write('// Made by tools/ant/makerig.py from the game\'s own files (docs/research/ant-clips.md); not by hand.\n#pragma once\n\nnamespace antrig {\n')
        f.write('// A bone: its parent (-1 none; always before it), its place from its parent at rest and in the model at rest (3x4s, rows: turn | place).\n')
        f.write('struct Bone { const char* name; int parent; float local[12], model[12]; };\n// A clip\'s channel: its bone in kSkeleton (-1: none) and whether it is its place, not its turn.\nstruct Channel { short bone; bool place; };\n')
        for nm, t, note in (('kSkeleton', rig.SKELETON, 'Venice1pSke01: the player\'s arms, and from 153 (Wep_Root) the gun\'s frame and parts.'),
                            ('kWeapon', rig.WEAPON, 'WeaponSke01: a gun mesh\'s own bones; its bone b is kSkeleton\'s 152 + b.')):
            f.write('// %s\ninline constexpr Bone %s[%d] = {\n' % (note, nm, len(t)))
            for n, p, l, m in t: f.write('    {"%s", %d, %s, %s},\n' % (n, p, f12(l), f12(m)))
            f.write('};\n')
        for g, names in rig.CHANNELS.items():
            f.write('inline constexpr Channel kChannels_%s[%d] = {\n' % (g[:8], len(names)))
            c = ['{%d, %s}' % (at.get(n[:-2], -1), 'true' if n.endswith('.t') else 'false') for n in names]
            for i in range(0, len(c), 10): f.write('    ' + ', '.join(c[i:i + 10]) + ',\n')
            f.write('};\n')
        f.write('}  // namespace antrig\n')
if sys.argv[1] == 'header': header(sys.argv[2])
else: main(*sys.argv[1:5])
