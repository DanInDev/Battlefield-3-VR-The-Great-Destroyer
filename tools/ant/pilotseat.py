# The pilot's whole body as she sits in the jet's back seat (her clip CockpitTakeoff1p) as a table for src/jetwhole.h:
#   python -I pilotseat.py <the fleet's package> <s_basicassets> <src folder>      (the two as for pilothands.py)
# writes jetwholepose.h: each body bone's move from the bind space into the jet's own frame (the mesh's: x her left, y up, z the nose).
# The clip has every bone of her, not her arms alone: its channels run through the layout "Anim" (0008d151), that layout's slot n + 7 from the fifth on
# (the fourth is a set of eight): the hips, the legs and the spine come at 158 to 224. AITrajectory among them turns her into the jet's frame, so nothing is
# to be turned or moved afterwards: her camera then stands at (0, 1.465, 3.172), the seat's own eye. Hips, legs and spine stand still through all 620 pictures.
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import antlib as A, antpose as P, rig, pilothands as H

BONES = [6, 7, 8, 9, 14, 15, 16, 17, 18, 21, 29, 30, 31, 32, 33, 36, 44, 80, 81, 117]
PICTURE = 300  # (both hands forward: her left on the handle, her right on the stick)

def channels(basic):
    d = open(basic, 'rb').read()
    by = {x['__guid']: x for x in A.objects(d, {'LayoutAsset', 'LayoutHierarchyAsset', 'ChannelToDofAsset'})}
    n, o = next(x for g, x in by.items() if g.startswith('0008d151'))['LayoutAssets']; slots = []
    for i in range(n):
        q = by.get(d[o + 16 * i:o + 16 * i + 16].hex())
        if not q: slots += ['?'] * 8; continue
        c, p = q['Slots']; slots += [A.cstr(d, q['at'] + 0x10 + A.u32(d, p + 24 * k + 8)) for k in range(c)]
    g, x = next((g, x) for g, x in by.items() if g.startswith('00080968')); c, p = x['IndexData']
    name = lambda s: slots[s] if s < len(slots) and slots[s][-2:] in ('.q', '.t') else '?.q'
    P.TABLE[g] = [(P.NAME.get(name(s)[:-2], -1), name(s)[-1]) for s in d[p:p + c]]

def main(fleet, basic, src):
    channels(basic); d = open(fleet, 'rb').read()
    clip = P.Clip(d, next(v for v in A.objects(d) if v.get('name') == 'CockpitTakeoff1p Anim' and 'EndFrame' in v))
    pal = H.palette(clip, PICTURE / 30.0)
    joint = lambda b: A.place(A.mul(pal[b], rig.SKELETON[b][3]))
    v3 = lambda p: '{%s}' % ', '.join('%.4ff' % x for x in p)
    t = """#pragma once
// Made by tools/ant/pilotseat.py from the game's own clip (CockpitTakeoff1p): not by hand. The pilot sitting in the jet's back seat: each bone of her body and her
// collar as a move from the bind space into the jet's own frame (the mesh's: x her left, y up, z the nose, metres).

namespace jetwhole {

struct Seated {
    unsigned char bone;
    float at[12];
};
inline constexpr Seated kSeated[] = {
"""
    for b in BONES: t += '    {%d, {%s}},  // %s\n' % (b, ', '.join('%.6ff' % x for x in pal[b]), rig.SKELETON[b][0])
    t += '};\ninline constexpr float kHerEye[3] = %s, kHerHips[3] = %s, kHerNeck[3] = %s;  // (her camera, her hips and the lower end of her neck)\n' % (v3(joint(5)), v3(joint(6)), v3(joint(80)))
    t += 'inline constexpr float kHerShoulder[2][3] = {%s, %s};  // (the joints of her upper arms: the left one, the right one)\n' % (v3(joint(45)), v3(joint(118)))
    H.write(os.path.join(src, 'jetwholepose.h'), t + '\n}  // namespace jetwhole\n')

if __name__ == '__main__': main(*sys.argv[1:4])
