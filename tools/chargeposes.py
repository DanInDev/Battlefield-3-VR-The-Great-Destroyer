# The game's own hands on the claymore, the C4 and its clacker, out of the game's own animation packages (docs/research/charges.md section 4): a text of
# rows for tools/chargefit.cpp --own, which measures them on the meshes, eases what lies deeper than 1.5 mm and writes src/chargeposes.h.
#   gamesounds --ant claymore --with weapons/gadgets/claymore/claymore_1p_mesh --out build\charges\ant
#   gamesounds --ant c4 --with weapons/gadgets/c4/c4_1p_mesh --out build\charges\ant
#   python -I tools\chargeposes.py <the folder of tools\ant> build\charges\ant build\charges\own.txt
# The packages' holds: claymore.ant's IdlePose has both hands on it, one at each end. c4.ant has two: its first the clacker in the right hand (the block
# and the left hand far away), its second the block in the right hand (the clacker unposed). Its Fire added to the clacker's hold is the squeeze: the lever
# (bone 4) 18 degrees in with the fingers, the hand still.
# A row: a name and twelve numbers. "on": the thing's frame bone (the claymore's 1, the block's 7, the clacker's 1) on that hand's palm bone (32 right,
# 1 left). "finger": the hand's bones on its palm, in the left glove's layout (a right hand mirrored, each bone its twin's). "part": each of the clacker's
# colour draw's ten bones on its frame.
import os, sys
sys.dont_write_bytecode = True
ant, packs, out = sys.argv[1:4]
sys.path.insert(0, ant)
import antlib as A, antpose as P, guns

RIGHT_OF_LEFT = [37, 32, 39, 33, 44, 44, 23, 25, 24, 26, 40, 27, 28, 29, 30, 31, 34, 36, 35, 38, 41, 42, 43]  # src/handpose.h kRightOfLeft
CLACKER = [12, 13, 14, 4, 9, 11, 22, 1, 10, 2]                                                                # its colour draw's skeleton
mirror = lambda m: tuple(x * s for x, s in zip(m, (1, -1, -1, -1, -1, 1, 1, 1, -1, 1, 1, 1)))
rows = []
def say(name, m): rows.append(name + ' ' + ' '.join('%.7f' % x for x in m))
def hand(name, W, bone, side):
    gloves = P.palette(W, guns.ARMS[guns.GLOVES], False)
    back = A.inv(gloves[32 if side else 1])
    say(name + ' on', A.mul(back, P.palette(W, [bone])[0]))
    for b in range(23):
        m = A.mul(back, gloves[RIGHT_OF_LEFT[b] if side else b])
        say(name + ' finger', mirror(m) if side else m)
claymore, c4 = (P.Package(os.path.join(packs, n + '.ant.bin')) for n in ('claymore', 'c4'))
W = claymore.clip('IdlePose').at(0)
hand('claymore_right', W, 1, 1)
hand('claymore_left', W, 1, 0)
hand('c4_right', c4.clip('IdlePose', 1).at(0), 7, 1)
rest, pressed = c4.clip('IdlePose', 0).at(0), c4.clip('Fire', 1).at(0.1)
for name, W in (('clacker_right', rest), ('clackerin_right', pressed)):
    hand(name, W, 1, 1)
    back = A.inv(P.palette(W, [1])[0])
    for m in P.palette(W, CLACKER): say(name + ' part', A.mul(back, m))
open(out, 'w', newline='\n').write('\n'.join(rows) + '\n')
print('%d rows into %s' % (len(rows), out))
