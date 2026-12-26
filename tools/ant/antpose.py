# A decoded key as bones: every place and turn on the gun's own frame (Wep_Root, the bone the mod's rows call the frame).
#   the gun's parts: their channels down from Wep_Root (Wep_Mag_Ammo from the magazine, the belt's links each from the one before, the bipod's legs).
#   the arms and hands: every joint's own turn down from the spine (the skeleton's lengths; the shoulders and the palm's four bones have a place of
#   their own in the clip), then each hand whole moved to the wrist's place the clip carries too (IK_Joint_LeftHand, IK_Joint_RightHand: mostly the
#   joints' own place within a millimetre, but centimetres off where the arm would be drawn out straight, and there the recordings follow it). Between
#   two keys the joints turn (an arc, not a line) and that last move is blended: so the game's recordings have it (docs/research/ant-clips.md).
#   The forearms: the game solves its own elbows, about 2 degrees off these (the glove's cuff and sleeve only: the mod draws its own).
# A mesh's palette entry is its bone's place here times the inverse of that bone's place in the model at rest (rig.py): Palette().
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import antlib as A, rig

NAME = {n: i for i, (n, _, _, _) in enumerate(rig.SKELETON)}
WROOT = NAME['Wep_Root']                      # 153: the weapon skeleton's bone b is the first-person skeleton's 152 + b
PARENT = [s[1] for s in rig.SKELETON]
LOCAL = [s[2] for s in rig.SKELETON]
UNREST = [A.inv(s[3]) for s in rig.SKELETON]  # out of the model at rest
WEAPON_UNREST = [A.inv(s[3]) for s in rig.WEAPON]
TABLE = {}
for g, names in rig.CHANNELS.items():
    TABLE[g] = [(NAME.get(n[:-2], -1), n[-1]) for n in names]

def locals_of(v, frame):  # one key's channels -> each bone's place from its parent
    t = TABLE.get(v['ChannelToDofAsset'])
    if t is None: raise ValueError('%s: channels %s not in rig.py' % (v.get('name'), v['ChannelToDofAsset']))
    q, p = {}, {}
    for (b, kind), x in zip(t, frame):
        if b >= 0: (q if kind == 'q' else p)[b] = x
    out = list(LOCAL)
    for b in set(q) | set(p):
        l = LOCAL[b]
        m = A.quat(q[b]) if b in q else l
        o = p[b][:3] if b in p else A.place(l)
        out[b] = m[:3] + (o[0],) + m[4:7] + (o[1],) + m[8:11] + (o[2],)
    return out

LH, RH, IKL, IKR = NAME['LeftHand'], NAME['RightHand'], NAME['IK_Joint_LeftHand'], NAME['IK_Joint_RightHand']

CHILDREN = {}
for hand in (LH, RH):
    CHILDREN[hand] = []
    for b in range(len(PARENT)):
        p = b
        while p >= 0 and p != hand: p = PARENT[p]
        if p == hand: CHILDREN[hand].append(b)

def joints(v, frame):  # [bone] = its place on the gun's frame, by its joints alone
    L = locals_of(v, frame)
    W = [None] * len(L)
    for b in range(len(L)): W[b] = L[b] if PARENT[b] < 0 else A.mul(W[PARENT[b]], L[b])  # (a parent always comes before)
    back = A.inv(W[WROOT])
    return [A.mul(back, m) for m in W]
def wrists(W):  # how far each hand's wrist place in the clip is from its joints'
    return tuple(tuple(x - y for x, y in zip(A.place(W[ik]), A.place(W[h]))) for h, ik in ((LH, IKL), (RH, IKR)))
def shift(W, moves):
    for h, m in zip((LH, RH), moves):
        for b in CHILDREN[h]:
            w = W[b]
            W[b] = w[:3] + (w[3] + m[0],) + w[4:7] + (w[7] + m[1],) + w[8:11] + (w[11] + m[2],)
    return W
def pose(v, frame):  # one key
    W = joints(v, frame)
    return shift(W, wrists(W))

def palette(W, bones, weapon=True, seat=A.ID):  # bones: a mesh's list (weapon: its skeleton's own numbers 0-24); seat: the gun's frame anywhere
    if weapon: return [A.mul(seat, A.mul(W[b + WROOT - 1] if b else A.ID, WEAPON_UNREST[b])) for b in bones]
    return [A.mul(seat, A.mul(W[b], UNREST[b])) for b in bones]

def turned(a, b):  # one turn on another: a, then b in a's own axes
    ax, ay, az, aw = a
    bx, by, bz, bw = b
    return aw * bx + ax * bw + ay * bz - az * by, aw * by - ax * bz + ay * bw + az * bx, aw * bz + ax * by - ay * bx + az * bw, aw * bw - ax * bx - ay * by - az * bz
class Clip:  # a clip's keys and any moment between them: at(seconds) -> the bones of pose()
    # Additive (255): the keys are what the clip adds to the hold (a bolt worked, a foregrip's hand, a kick): each turn in its bone's own axes, each place
    # summed. base: the hold's key, of the same channels.
    def __init__(s, d, v, base=None):
        s.v = v
        s.times, s.keys = A.clip(d, v)
        s.nq, s.nv = A.counts(v)
        s.added = bool(v.get('Additive'))
        if s.added and base:
            s.keys = [[turned(b, k) for b, k in zip(base[:s.nq], f)] + [tuple(x + y for x, y in zip(b, k)) for b, k in zip(base[s.nq:], f[s.nq:])] for f in s.keys]
        s.name = v['name']
        s.last = s.times[-1] / 30.
        s.length = max(v.get('EndFrame', 0), s.times[-1]) / 30.
        s.moves = {}
    def move(s, i):
        if i not in s.moves: s.moves[i] = wrists(joints(s.v, s.keys[i]))
        return s.moves[i]
    def between(s, sec):  # (key, the next, how far on)
        f = max(0., sec * 30.)
        t = s.times
        if f >= t[-1]: return len(t) - 1, len(t) - 1, 0.
        i = 0
        while t[i + 1] <= f: i += 1
        return i, i + 1, (f - t[i]) / (t[i + 1] - t[i])
    def channels(s, sec):
        i, j, k = s.between(sec)
        a, b = s.keys[i], s.keys[j]
        if k < 1e-6: return a
        out = []
        for c, (x, y) in enumerate(zip(a, b)):
            if c < s.nq and sum(m * n for m, n in zip(x, y)) < 0: y = tuple(-n for n in y)
            out.append(tuple(m + (n - m) * k for m, n in zip(x, y)))
        return out
    def at(s, sec):
        i, j, k = s.between(sec)
        return shift(joints(s.v, s.channels(sec)), tuple(tuple(x + (y - x) * k for x, y in zip(a, b)) for a, b in zip(s.move(i), s.move(j))))

def short_name(text):  # "Reload Anim[1]" -> "reload"
    text = text.lower().split('[')[0].strip()
    return text[:-5] if text.endswith(' anim') else text
class Package:
    def __init__(s, path):
        s.path = path
        s.d = open(path, 'rb').read()
        s.all = list(A.objects(s.d))
        s.named = {}
        for v in s.all: s.named.setdefault(short_name(v['name']), []).append(v)
    def has(s, name): return name.lower() in s.named
    def clip(s, name, which=0):
        v = s.named[name.lower()][which]
        for hold in ('IdlePose', 'ZoomPose') if v.get('Additive') else ():  # (what it adds to: the hold of the same channels)
            if s.has(hold) and s.named[hold.lower()][0]['ChannelToDofAsset'] == v['ChannelToDofAsset']: return Clip(s.d, v, s.clip(hold).keys[0])
        return Clip(s.d, v)
    def count(s, name): return len(s.named.get(name.lower(), []))
