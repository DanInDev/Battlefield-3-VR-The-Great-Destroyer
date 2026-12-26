# The second half of menshapes.py: its shapes.pickle written as src/menshapedata.h.
#   python -I menshapes_write.py <build\survey\men\shapes.pickle> <src\menshapedata.h>
import math, pickle, sys
PART, done, draws, REST = pickle.load(open(sys.argv[1], 'rb'))
UNIT = 1.5  # millimetres
ROUND, CAP = 32, 6


def row(v): return ''.join('%d,' % min(255, max(0, int(round(1000 * x / UNIT)))) for x in v)


def mean(maps):  # cell by cell
    def one(r, t):  # (where most of them have nothing: nothing)
        has = [m[r][t] for m in maps if m[r][t] > 0]
        return sum(has) / len(has) if 2 * len(has) > len(maps) else 0.0
    return [[one(r, t) for t in range(ROUND)] for r in range(len(maps[0]))]


keep, index, same = [], {}, {}
heads = [m for n, k, m in done if k == 2]
for i, (n, k, m) in enumerate(done):
    text = repr([(p, [row(r) for r in g]) for p, g in sorted(m.items())])
    if text in same: index[i] = same[text]; continue
    same[text] = len(keep); index[i] = len(keep)
    keep.append((n, k, m))
keep.append(('a head', 2, {p: mean([h[p] for h in heads if p in h]) for p in (4, 5)}))
head = len(keep) - 1
# Nobody's in particular, for a man whose draws haven't told: the soldiers' (no civilian's) middle one.
soldier = lambda n: not any(x in n for x in ('civilian', 'crew', 'emperor', 'pilot', 'general', 'albazir', 'casey', 'police'))
def some(kind, parts):
    out = {}
    for p in parts:
        maps = [m[p] for n, k, m in keep if k == kind and soldier(n) and p in m and not (kind == 0 and 13 in m)]
        if maps: out[p] = mean(maps)
    return out
common = [('a soldier\'s upper body', 0, some(0, [0, 1, 2, 3, 4, 6, 7, 8, 9, 10, 11])), ('a soldier\'s legs', 1, some(1, [0, 12, 13, 14, 15, 16, 17])), ('a soldier\'s helmet', 3, some(3, [5]))]
at = len(keep)
keep += common
with open(sys.argv[2], 'w', newline='\r\n') as f:
    w = f.write
    w('#pragma once\n// Written by tools/menshapes.py and menshapes_write.py from the game\'s own files, not by hand: the bodies of its soldiers as shapes on their bones (menshape.h).\n#include <cstdint>\n\nnamespace menshape {\n\n')
    w('inline constexpr int kParts = %d, kRound = %d, kCap = %d, kRowsMost = %d;\ninline constexpr float kUnit = %.4ff;  // metres a step of kOut\n\n' % (len(PART), ROUND, CAP, max(p['rows'] for p in PART), UNIT / 1000))
    w('// A stretch of him between two joints, in its bone\'s own space: from a along u, so long; v and w across it. rows: ends of kCap each and the cells between.\n')
    w('struct Stretch {\n    const char* name;\n    int bone;\n    float a[3], u[3], v[3], w[3], length;\n    int cells;\n};\ninline constexpr Stretch kStretch[kParts] = {\n')
    v3 = lambda v: '{' + ', '.join('%.5ff' % x for x in v) + '}'
    for p in PART: w('    {"%s", %d, %s, %s, %s, %s, %.5ff, %d},\n' % (p['name'], p['bone'], v3(p['a']), v3(p['u']), v3(p['v']), v3(p['w']), p['length'], p['cells']))
    w('};\n\n// How far out his drawn surface is, by row and round, kUnit each.\ninline constexpr uint8_t kOut[] = {\n')
    offs, total = [], 0
    for n, k, m in keep:
        o = [-1] * len(PART)
        for p, g in sorted(m.items()):
            o[p] = total
            for r in g: w(row(r) + '\n'); total += ROUND
        offs.append(o)
    w('};\n\n// What a man can have on: kind 0 an upper body, 1 a lower one, 2 a head, 3 what\'s on it; where each part\'s rows begin in kOut (-1: none of it).\nstruct Mesh {\n    const char* name;\n    int kind, from[kParts];\n};\ninline constexpr Mesh kMesh[] = {\n')
    for (n, k, m), o in zip(keep, offs): w('    {"%s", %d, {%s}},\n' % (n, k, ', '.join(map(str, o))))
    w('};\ninline constexpr int kMeshes = sizeof(kMesh) / sizeof(kMesh[0]), kAnyUpper = %d, kAnyLower = %d, kAnyHelmet = %d, kBareHead = %d;\n\n' % (at, at + 1, at + 2, head))
    w('// A bone as it is in the model at rest: right, up, forward, place. (The first bones of the draws\' lists.)\nstruct Rest {\n    int bone;\n    float at[12];\n};\n')
    rows = {}
    for c, s, i, b in draws: rows.setdefault((c, s, b), set()).add(index[i])
    rows = {k: v for k, v in rows.items() if len(v) == 1 or len({keep[x][1] for x in v}) == 1}
    used = sorted({k[2] for k in rows})
    w('inline constexpr Rest kRest[] = {\n')
    for b in used: w('    {%d, {%s}},\n' % (b, ', '.join('%.5ff' % x for x in REST[b])))
    w('};\n\n// Every draw of those meshes at every detail, by how many indices and the first of them: the mesh, and which of kRest its list of bones begins with.\nstruct Draw {\n    uint32_t count, start;\n    int16_t mesh, rest;\n};\ninline constexpr Draw kDraws[] = {\n')
    line = ''
    n = 0
    for (c, s, b), v in sorted(rows.items()):
        for x in sorted(v):
            line += '{%d, %d, %d, %d}, ' % (c, s, x, used.index(b)); n += 1
            if len(line) > 160: w('    ' + line.rstrip() + '\n'); line = ''
    if line: w('    ' + line.rstrip() + '\n')
    w('};\ninline constexpr int kDrawCount = sizeof(kDraws) / sizeof(kDraws[0]);\n\n}  // namespace menshape\n')
print(len(keep), 'meshes', total, 'bytes', n, 'draws')
