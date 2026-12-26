# One short sheet a gun from its decoded clips: its hold, each clip's length, which part moves how far and when, and which hand moves it.
#   python -I sheets.py <packages folder> <out folder> [<gun> ...]        writes <out>\sheets\<GUN>.md
# Times are the clip's own seconds (the recording's ms: 1000 + 1000 x the second). Places are on the gun's frame: x left, y up, z to the muzzle, mm.
import math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import antlib as A, antpose as P, antrec, guns
STEP = 1 / 60.

def mm(p): return '(%+.1f, %+.1f, %+.1f)' % tuple(x * 1000 for x in p)
def bone(b): return '%s (bone %d)' % (P.rig.SKELETON[b][0].replace('Wep_', '').lower(), b - 152)
def moved(m, n): return A.dist(A.place(m), A.place(n)), A.angle(m, n)
def euler(m):  # degrees about x (up is pitch), y, z of a turn, small-angle readable
    return math.degrees(math.atan2(m[9], m[10])), math.degrees(math.asin(max(-1, min(1, -m[8])))), math.degrees(math.atan2(m[4], m[0]))
def runs(flags, gap=2):  # [(first, last)] of the true ones, holes up to gap filled
    out = []
    for i, f in enumerate(flags):
        if not f: continue
        if out and i - out[-1][1] <= gap + 1: out[-1][1] = i
        else: out.append([i, i])
    return out
def spans(l, least=0): return ', '.join('%.2f-%.2f' % (a * STEP, b * STEP) for a, b in l if b - a >= least)

def sheet_clip(c, hold, out, parts):
    N = int(c.last / STEP + .5) + 1
    W = [c.at(i * STEP) for i in range(N)]
    lines = []
    for b in parts:
        off = [moved(w[b], hold[b]) for w in W]
        far, turn = max(o[0] for o in off), max(o[1] for o in off)
        if far < .0004 and turn < .4: continue
        away = runs([o[0] > .0004 or o[1] > .4 for o in off], 0)
        k = max(range(N), key=lambda i: off[i][0] * 1000 + off[i][1])
        d = [x - y for x, y in zip(A.place(W[k][b]), A.place(hold[b]))]
        still = lambda i: moved(W[i][b], W[i - 1][b])
        moves = runs([False] + [still(i)[0] > .0003 or still(i)[1] > .3 for i in range(1, N)], 1)
        turned = A.mul(A.inv(hold[b]), W[k][b])
        hands = []
        for h, n in ((P.LH, 'left'), (P.RH, 'right')):
            on = []
            for i in range(1, N):
                pm = moved(W[i][b], W[i - 1][b])
                r = moved(A.mul(A.inv(W[i][h]), W[i][b]), A.mul(A.inv(W[i - 1][h]), W[i - 1][b]))
                near = A.dist(A.place(W[i][h]), A.place(W[i][b])) < .45
                on.append(near and pm[0] > .0008 and r[0] < .25 * pm[0] + .0002)
            t = spans([(a + 1, e + 1) for a, e in runs(on, 3)], 2)
            if t: hands.append('%s hand %s' % (n, t))
        lines.append((away[0][0], '| %s | %s | %.1f mm %s | %.1f%s | %s | %s |' % (
            bone(b), spans(away), far * 1000, mm(d), turn, (' (%+.0f, %+.0f, %+.0f)' % euler(turned)) if turn > .5 else '', spans(moves, 1), '; '.join(hands) or '-')))
    out.append('| Part | Off its place in the hold, s | Furthest, and where to | Most turned, degrees (about x, y, z) | Moving, s | Carried by |\n|---|---|---|---|---|---|')
    out += [l for _, l in sorted(lines)]
    # the hands: when each is off its hold
    for h, n in ((P.LH, 'Left'), (P.RH, 'Right')):
        away = runs([moved(w[h], hold[h])[0] > .003 for w in W], 1)
        out.append('- %s hand off its hold (over 3 mm): %s.' % (n, spans(away) or 'never'))
    # the magazine's grip: where the hand takes it
    for h, n in ((P.LH, 'left'), (P.RH, 'right')):
        for b in (159,):
            best = [i for i in range(1, N) if moved(W[i][b], W[i - 1][b])[0] > .003 and moved(A.mul(A.inv(W[i][h]), W[i][b]), A.mul(A.inv(W[i - 1][h]), W[i - 1][b]))[0] < .001]
            if len(best) > 2:
                r = A.mul(A.inv(W[best[0]][b]), W[best[0]][h])
                r2 = A.mul(A.inv(W[best[-1]][b]), W[best[-1]][h])
                out.append('- The %s wrist on the magazine (from the magazine\'s own point): %s at %.2f s; %s at %.2f s.' % (n, mm(A.place(r)), best[0] * STEP, mm(A.place(r2)), best[-1] * STEP))
    return W

def sheet(name, packs, out):
    g = guns.GUNS[name]
    pack = P.Package(os.path.join(packs, g['pack'] + '.ant.bin'))
    hold = pack.clip('IdlePose').at(0)
    folder = os.path.join(out, 'mesh', name)  # the bones its meshes are drawn by (antrec.py put them there)
    parts, draws = set(), []
    for c, s, stride, bones in antrec.dumps(folder):
        if (c, s) in guns.ARMS or (c, s) in guns.DIMA or max(bones) > 24 or stride == 16: continue
        parts.update(152 + b for b in bones)
        draws.append('%d@%d: %s' % (c, s, ', '.join(map(str, bones))))
    parts = sorted(parts - {153})
    o = ['# %s: its reloads as the game\'s files have them' % name, '',
         'Package `%s`, meshes %s. Seconds are the clip\'s; in `%s_*.bin` add 1000 ms. Millimetres on the gun\'s frame: x left, y up, z to the muzzle.' % (g['pack'], ', '.join('`%s`' % m for m in g['mesh']), name), '',
         '- The draws and their bones, in the palette\'s order (the tools\' "frame bone" and "magazine bone" count along it from 0; bone 1 is the frame): ' + '; '.join(draws) + '.', '',
         '## The hold', '',
         '- Right wrist %s, left wrist %s; left palm to right palm %.0f mm.' % (mm(A.place(hold[P.RH])), mm(A.place(hold[P.LH])), 1000 * A.dist(A.place(hold[P.RH]), A.place(hold[P.LH]))),
         '- Parts at rest (their own points): ' + ', '.join('%s %s' % (bone(b), mm(A.place(hold[b]))) for b in parts) + '.', '']
    for what, title in (('partial', 'With a round left'), ('empty', 'From empty'), ('bolt', 'The bolt after a shot')):
        if what not in g or (what == 'empty' and g['empty'] == g['partial']): continue
        n, _, w = g[what].partition(':')
        c = pack.clip(n, int(w or 0))
        both = what == 'partial' and g.get('empty') == g['partial']
        o += ['## %s: `%s`, %.2f s, %d keys (`%s_%s.bin`)' % ('The one reload there is' if both else title, c.name, c.last, len(c.times), name, what), '']
        sheet_clip(c, hold, o, parts)
        o.append('')
    os.makedirs(os.path.join(out, 'sheets'), exist_ok=True)
    open(os.path.join(out, 'sheets', name + '.md'), 'w', newline='\r\n').write('\n'.join(o))

if __name__ == '__main__':
    for n in sys.argv[3:] or guns.GUNS: sheet(n, *sys.argv[1:3])
