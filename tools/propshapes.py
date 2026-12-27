# Which of the game's props have which shapes (docs/research/landing.md): the coarse one people run into (RBTypeCollision), the detail one bullets hit
# (RBTypeRaycast), both, or none; and how many of each stand in every level's own groups.
#
# It reads a dump of the game's data files, made by the mod's own reader (tools/gamesounds.cpp; the program is build\gamesounds.exe). A folder for each:
#   gamesounds.exe --dump props/ --out <folder>\out
#   gamesounds.exe --dump levels/sp_ --out <folder>\out2        (the levels: their groups name their members and how many)
#   python -I tools\propshapes.py <folder>                      the counts, and per level
#   python -I tools\propshapes.py <folder> list                 those without a detail shape, sorted (docs/research/prop-shapes.txt)
#   python -I tools\propshapes.py <folder> list all             every prop with its shapes
#   python -I tools\propshapes.py <folder> find sandbag shelf   those with one of these in their name
import collections
import os
import re
import sys

root = sys.argv[1]
mode = sys.argv[2] if len(sys.argv) > 2 else ''
MODEL = re.compile(r'\n#\d+ (StaticModel|BreakableModel|DynamicModel)EntityData')


def shapes(text):
    if not MODEL.search(text):
        return None
    bodies = set(re.findall(r'RigidBodyType: RBType(\w+)', text))
    if 'Raycast' in bodies:
        return 'both' if 'Collision' in bodies else 'detail alone'
    return 'coarse alone' if bodies else 'none'


props, groups = {}, []
for folder in sorted(os.listdir(root)):
    d = os.path.join(root, folder, 'ebx')
    if not os.path.isdir(d):
        continue
    for f in os.listdir(d):
        with open(os.path.join(d, f), encoding='utf-8', errors='replace') as file:
            text = file.read()
        name, _, rest = text.partition('\n')
        guid = re.match(r'file (\S+)', rest)
        if not guid:
            continue
        kind = shapes(text)
        if kind:
            props[guid[1]] = (name, kind)
        if 'StaticModelGroupMemberData' in text and name.startswith('levels/sp_') and all(g[0] != name for g in groups):
            groups.append((name, text))

if mode in ('list', 'find'):
    words = [w.lower() for w in sys.argv[3:]]
    for name, kind in sorted(set(props.values()), key=lambda p: (p[1], p[0])):
        if (words == ['all'] or kind in ('coarse alone', 'none')) if mode == 'list' else any(w in name.lower() for w in words):
            print('%-13s %s' % (kind, name))
    sys.exit()

print(len(set(props.values())), 'props:', dict(collections.Counter(k for _, k in set(props.values()))))
per, which = collections.defaultdict(collections.Counter), collections.defaultdict(collections.Counter)
for name, text in groups:
    level = name.split('/')[1]
    for member in re.split(r'\n    \[\d+\] StaticModelGroupMemberData', text)[1:]:
        t, c = re.search(r'MemberType: -> (\S+)', member), re.search(r'InstanceCount: (\d+)', member)
        if not t or not c:
            continue
        name_, kind = next((props[k] for k in (t[1],) if k in props), (t[1], 'not read'))
        per[level][kind] += int(c[1])
        if kind in ('coarse alone', 'none'):
            which[level, kind][os.path.basename(name_)] += int(c[1])
for level in sorted(per):
    print(level, dict(per[level]))
    for kind in ('coarse alone', 'none'):
        print('   %s: %s' % (kind, ', '.join('%s x%d' % p for p in which[level, kind].most_common(20))))
