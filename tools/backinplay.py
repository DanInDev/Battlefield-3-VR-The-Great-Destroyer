#!/usr/bin/env python3
"""Every time a bf3vr log has the game take play away and give it back: its kind, its level, and how late the aim, the gun and the hands came.

    python tools/backinplay.py LOG [LOG ...]          the table, by kind and level, and the worst ones
    python tools/backinplay.py --each LOG             ... and a line for every hand-over
    python tools/backinplay.py --rows LOG             the scenes' ends as rows for tools/sceneends_rows.h (sceneendstest)
    python tools/backinplay.py --brief LOG            one line: how many, the middle, the worst

A log since 2026-12-22 says each one itself ("Back in play: ...", src/sceneends.h): read as said. An older one has it rebuilt from its other lines: the
scripted camera's, the unturned pictures', the scripted turns', the seats', the loads', with the aim's from "look angles found / walked to / written", the
gun's from "Free hands: awake". Folders are looked through for bf3vr_*.log. A number that can't be told is "?". docs/research/scene-ends.md says how.
"""
import argparse
import bisect
import collections
import glob
import os
import re
import statistics
import sys

STAMP = re.compile(r'\[(\d\d):(\d\d):(\d\d)\.(\d\d\d)\] ?(.*)')
SAID = re.compile(
    r'Back in play: (?P<kind>.+?) \((?P<nth>\d+)(?:st|nd|rd|th) this run\): the aim (?P<aim>NOT|after \d+ ms), the right hand (?P<right>NOT|after \d+ ms|not looked at \([^)]*\)), '
    r'the left (?P<left>NOT|after \d+ ms|not looked at \([^)]*\)), (?P<eyes>both eyes right from picture \d+|the aim seen from picture \d+|not all right in both eyes); '
    r'(?P<last>.*); (?P<late>\d+) pictures? late; play was away (?P<away>[\d.]+) s(?P<guns>, a gun (?:given|taken))?')
GUNAT = re.compile(r'the game drew his gun first (\d+) ms on')
AGAIN = re.compile(r'(.+) again after (\d+) ms, before the rest')

LINES = [(k, re.compile(r)) for k, r in (
    ('SC_ON', r"Views: the game draws from a scripted camera"),
    ('SC_OFF', r"Views: the game draws from its scripted camera no more"),
    ('UN_ON', r"Views: the game draws without the head's turn"),
    ('UN_OFF', r"Views: the head's turn is in the game's camera again"),
    ('TURN_ON', r"Aim: the game turned the look yaw itself by ([\d.]+)"),
    ('TURN_OFF', r"Aim: (?:the game left the look yaw alone for|the scripted moment is over)"),
    ('SOLDIER', r"God mode: the server's soldier is at \w+ \(table slot (\d+)"),
    ('GONE', r"Ground: the client's world is gone"),
    ('SEAT_ON', r"Mounted gun: a vehicle's seat|Jet: the player sits"),
    ('SEAT_OFF', r"Mounted gun: on foot|Jet: the player left"),
    ('FIGHT_ON', r"QTE: a fist fight's trigger: "),
    ('FIGHT_OFF', r"QTE: a fist fight's trigger gone"),
    ('SLOTS', r"Ammo: the soldier's slots: (.*)"),
    ('USE', r"Use: the game used the prompt (\S*)"),
    ('PROMPT', r"ID_H_INT_(SP_[A-Z0-9_]+)"),
    ('VEH', r'"vehicles/([a-z0-9_]+)/'),
    ('FOUND', r"Aim: the look angles (?:found at|found again|found by|taken up again)|Aim: the look walked to from"),
    ('WRIT', r"Aim: (\d+) head moves written in the last second"),
    ('AWAKE', r"Free hands: awake \((.*?) in hand"),
    ('ASLEEP', r"Free hands: asleep: (.*?);"),
    ('DRAWS', r"Hands: draws placed for the left eye (\d+), the right eye (\d+), eye not known (\d+)"),
)]


def numbered(path):
    """(the seconds since the log's first midnight, the line's text)."""
    day = last = 0
    with open(path, encoding='utf-8', errors='replace') as f:
        for raw in f:
            m = STAMP.match(raw)
            if not m:
                continue
            t = int(m[1]) * 3600 + int(m[2]) * 60 + int(m[3]) + int(m[4]) / 1000 + day
            if t < last - 40000:
                day += 86400
                t += 86400
            last = t
            yield t, m[5]


def level(slots, prompts, vehicles):
    """The mission by what only it has: its prompts' names, its vehicles, what is carried in it. '?' where nothing tells."""
    s = collections.Counter()
    for p in prompts:
        s[{'SP_FINALE': 'Semper Fidelis', 'SP_PARIS': 'Comrades', 'SP_EARTHQUAKE2': 'Uprising', 'SP_EARTHQUAKE': 'Swordbreaker'}.get('_'.join(p.split('_')[:2]), '')] += 5
        if 'BANK_' in p and 'BREACH' not in p:
            s['Guillotine'] += 5
    for v in vehicles:
        s['Going Hunting' if v.startswith('f18') else 'Thunder Run' if v.startswith('m1a2') else 'Uprising' if v.startswith('humvee') else
          'Swordbreaker' if v.startswith('technical') else ''] += 9
    for x in slots:
        x = x.replace(' (a launcher)', '').strip()
        s['Semper Fidelis' if 'Handcuffs' in x or x == '0 AKS-74u, 7 Knife' else
          'Comrades' if 'Machete' in x else
          'Guillotine' if 'M224' in x or 'SCAR-H' in x or ('870' in x and 'Knife' in x and 'AKS' not in x) else
          'Swordbreaker' if 'Mk11' in x or 'AT4' in x else
          'Rock and a Hard Place' if 'M416' in x or 'SMAW' in x else
          'Thunder Run' if x == '0 M4A1' else
          'Uprising' if 'AKS-74u' in x or x == '0 Knife' else ''] += 3
    s.pop('', None)
    return s.most_common(1)[0][0] if s else '?'


def ms_of(said):
    return int(said.split()[1]) if said.startswith('after') else None


def analyse(path):
    """One row a hand-over: kind, level, at, away (s), aim, gun, right, left (ms; None: not before the next one), late (pictures; None not said), said, next (s)."""
    events, said = [], []
    for t, text in numbered(path):
        m = SAID.search(text)
        if m:
            said.append((t, m))
        for k, r in LINES:
            x = r.search(text)
            if x:
                events.append((t, k, x.groups()))
                if k not in ('USE', 'SEAT_ON', 'FOUND'):
                    break
    times = [e[0] for e in events]
    gone = [t for t, k, g in events if k == 'GONE']
    levels = {}

    def level_at(t):
        a = max([x for x in gone if x <= t], default=0)
        if a not in levels:
            b = min([x for x in gone if x > t], default=1e9)
            pick = lambda what, lo, hi: [g[0] for tt, k, g in events if k == what and lo <= tt < hi]
            near = [pick(w, a, b) for w in ('SLOTS', 'PROMPT', 'VEH')]
            levels[a] = level(*(near if any(near) else [pick(w, 0, 1e9) for w in ('SLOTS', 'PROMPT', 'VEH')]))
        return levels[a]

    if said:
        rows = []
        for i, (t, m) in enumerate(said):
            again = AGAIN.search(m['last'])
            gun = GUNAT.search(m['last'])
            rows.append(dict(kind=m['kind'], level=level_at(t), at=t, away=float(m['away']), aim=ms_of(m['aim']), right=ms_of(m['right']), left=ms_of(m['left']),
                             gun=int(gun[1]) if gun else 0, late=int(m['late']), said=True, again=bool(again), last=m['last'], next=None, guns=bool(m['guns']),
                             judged=not again))
        return rows
    # An older log: play's gaps put together from its lines, those closer than 0.35 s one.
    spans, opened = [], {}

    def close(k, t):
        if k in opened:
            spans.append([opened.pop(k), t, k])

    end = times[-1] if times else 0
    for t, k, g in events:
        if k in ('SC_ON', 'UN_ON', 'TURN_ON', 'SEAT_ON', 'GONE'):
            opened.setdefault({'SC_ON': 'camera', 'UN_ON': 'unturned', 'TURN_ON': 'turn', 'SEAT_ON': 'seat', 'GONE': 'load'}[k], t)
        elif k in ('SC_OFF', 'UN_OFF', 'TURN_OFF', 'SEAT_OFF'):
            close({'SC_OFF': 'camera', 'UN_OFF': 'unturned', 'TURN_OFF': 'turn', 'SEAT_OFF': 'seat'}[k], t)
            if k == 'SC_OFF':
                close('turn', t)
        elif k == 'SOLDIER':
            if 'load' in opened:
                close('load', t)
            else:
                spans.append([t, t, 'load'])
    for k, t in opened.items():
        spans.append([t, end + 999, k])
    joined = []
    for a, b, k in sorted(spans):
        if joined and (a <= joined[-1][1] + 0.35 or (k == 'load' and a - joined[-1][1] < 1.5 and 'unturned' in joined[-1][2])):
            joined[-1][1] = max(joined[-1][1], b)
            joined[-1][2].add(k)
        else:
            joined.append([a, b, {k}])

    def fighting(a, b):
        on = None
        for t, k, g in events:
            if t > b:
                break
            if k == 'FIGHT_ON':
                on = t
            elif k == 'FIGHT_OFF' and on is not None:
                if t >= a:
                    return True
                on = None
        return on is not None

    def awake_at(t):
        for tt, k, g in reversed(events[:bisect.bisect_right(times, t + 0.002)]):
            if k in ('AWAKE', 'ASLEEP'):
                return k == 'AWAKE'
        return False

    rows = []
    for i, (a, b, kinds) in enumerate(joined):
        if b > end + 100:
            continue
        nxt = joined[i + 1][0] if i + 1 < len(joined) else end
        stop = min(nxt, b + 60)
        inside = [e for e in events[bisect.bisect_left(times, a - 3):] if e[0] <= b + 0.5]
        after = [e for e in events[bisect.bisect_left(times, b - 0.02):] if e[0] <= stop]
        fight = fighting(a, b)
        used = any(k == 'USE' and t <= a + 0.6 for t, k, g in inside)
        kind = ('a load' if 'load' in kinds else 'a seat' if 'seat' in kinds else
                ('a fight' if fight else "a prompt's scene" if used else 'a scene') if 'camera' in kinds else
                "a picture without the head's turn" if 'unturned' in kinds else 'a fight' if fight else 'a scripted turn')
        aim = None
        for t, k, g in after:
            if k == 'FOUND':
                aim = max(0, t - b)
                break
            if k == 'WRIT' and int(g[0]) > 0 and t - b > 0.05 and (t - b >= 1.0 or b - a > 1.05):  # (said for the second before it)
                aim = max(0, t - b - 1.0)
                break
        gun = 0.0 if awake_at(b) else next((t - b for t, k, g in after if k == 'AWAKE'), None)
        eyes = None  # how long the first seconds' draws stood in one eye's place alone
        for t, k, g in after:
            if k != 'DRAWS' or t - b > 8:
                continue
            l, r, _ = map(int, g)
            if l and abs(l - r) <= 0.03 * max(l, r):
                break
            if l + r:
                eyes = round(t - b, 1)
        guns = any(k == 'SLOTS' and t >= a - 0.3 for t, k, g in inside)
        ms = lambda x: None if x is None else int(round(x * 1000))
        rows.append(dict(kind=kind, level=level_at(b), at=b, away=b - a, aim=ms(aim), gun=ms(gun), right=None, left=None, late=None, said=False, again=False, last='', next=nxt - b,
                         guns=guns, eyes=eyes, camera='camera' in kinds, judged=True))
    return rows


def scene_ends(path):
    """Each end of a scripted camera by itself, as the aim's lateness was first counted (38 in the log of 2026-12-17: the middle 1.30 s, the worst 10.27)."""
    lines = list(numbered(path))
    ends = [t for t, x in lines if 'scripted camera no more' in x]
    starts = [t for t, x in lines if 'the game draws from a scripted camera' in x]
    found = re.compile(r'look angles taken up again|look angles found again|look angles found at|the look walked to|head moves written')
    awake = re.compile(r'Free hands: awake \(')
    asleep = re.compile(r'Free hands: asleep: ')
    rows = []
    for t in ends:
        nxt = next((s for s in starts if s > t), None)
        stop = min(t + 60, nxt or t + 60)
        aim = None
        for tt, x in lines[max(0, bisect.bisect_left(lines, (t, '')) - 5):]:
            if tt > stop:
                break
            if tt >= t and found.search(x):
                aim = max(0, tt - t - 1) if 'head moves' in x else tt - t
                break
        have = False
        for tt, x in lines:
            if tt > t + 0.002:
                break
            have = True if awake.search(x) else False if asleep.search(x) else have
        gun = 0.0 if have else next((tt - t for tt, x in lines if t < tt <= stop and awake.search(x)), None)
        before = [s for s in starts if s < t]
        rows.append((t, t - before[-1] if before else 0, aim, gun, None if nxt is None else nxt - t))
    return rows


def clock(t):
    t %= 86400
    return '%02d:%02d:%06.3f' % (t // 3600, t % 3600 // 60, t % 60)


def number(x, digits=0):
    return '-' if x is None else '%.*f' % (digits, x)


def at(v, p):
    v = sorted(v)
    return v[min(len(v) - 1, int(p * len(v)))] if v else None


def table(rows, out):
    groups = collections.defaultdict(list)
    for r in rows:
        groups[(r['kind'], r['level'])].append(r)
        groups[(r['kind'], '* all')].append(r)
    size = {k[0]: len(v) for k, v in groups.items() if k[1] == '* all'}
    out.write('%-34s %-22s %5s | %-37s | %-24s | %s\n' % ('kind', 'level', 'n', 'aim, ms: middle  9 of 10  worst never', 'gun, ms: middle  worst never', 'pictures late: worst  over 2'))
    for k in sorted(groups, key=lambda k: (-size[k[0]], k[0], k[1])):
        v = groups[k]
        judged = [r for r in v if r['judged']]
        aim = [r['aim'] for r in judged if r['aim'] is not None]
        gun = [r['gun'] for r in judged if r['gun'] is not None]
        late = [r['late'] for r in judged if r['late'] is not None]
        out.write('%-34s %-22s %5d | %15s %8s %6s %5d | %14s %6s %5d | %20s %7s\n' % (
            k[0], k[1], len(v), number(at(aim, .5)), number(at(aim, .9)), number(max(aim, default=None)), sum(r['aim'] is None for r in judged),
            number(at(gun, .5)), number(max(gun, default=None)), sum(r['gun'] is None for r in judged),
            number(max(late, default=None)) if late else '?', sum(x > 2 for x in late) if late else '?'))


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('logs', nargs='+')
    p.add_argument('--each', action='store_true')
    p.add_argument('--rows', action='store_true')
    p.add_argument('--brief', action='store_true')
    o = p.parse_args()
    paths = []
    for x in o.logs:
        paths += sorted(glob.glob(os.path.join(x, 'bf3vr_*.log'))) if os.path.isdir(x) else sorted(glob.glob(x)) or [x]
    out = sys.stdout
    every = []
    for path in paths:
        if o.rows or o.brief:
            ends = scene_ends(path)
            aims = sorted(r[2] for r in ends if r[2] is not None)
            if o.rows:
                for t, away, aim, gun, nxt in ends:
                    out.write('    {"%s", %.1ff, %d, %d, %d},\n' % (clock(t)[:8], away, *(-1 if x is None else int(round(x * 1000)) for x in (aim, gun, nxt))))
            else:
                out.write('%s: %d ends, the aim back after %s s at the middle, %s at the worst, over 1 s %d, not before the next scene %d\n' % (
                    os.path.basename(path), len(ends), number(aims[len(aims) // 2] if aims else None, 2), number(aims[-1] if aims else None, 2), sum(a > 1 for a in aims),
                    sum(r[2] is None for r in ends)))
            continue
        rows = analyse(path)
        every += rows
        out.write('%s: %d times play came back (%s)\n' % (os.path.basename(path), len(rows), 'as the log says each' if rows and rows[0]['said'] else 'rebuilt from its other lines'))
        if o.each:
            for r in rows:
                out.write('  %s %-34s %-22s away %7.1f s, aim %5s ms, gun %5s ms%s%s\n' % (
                    clock(r['at']), r['kind'], r['level'], r['away'], number(r['aim']), number(r['gun']),
                    '' if r['late'] is None else ', right hand %s, left %s, %d late' % (number(r['right']), number(r['left']), r['late']), '; ' + r['last'] if r['last'] else ''))
    if every:
        table(every, out)


if __name__ == '__main__':
    main()
