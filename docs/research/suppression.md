# What makes the game call a soldier suppressed (#126)

Read at the desk on 2027-01-01 in VU's client (`build\vu_mem.exe`, offset = address - 0x400000), with the public Venice-EBX listing's numbers. Nothing here has
been watched in the running game yet; "The next bench run" says what to look at.

**In short:** automatic fire has to pass close several times in quick succession; a .338 or a bolt-action 7.62 does it with one or two. VU's event `Player:SuppressedEnemy` most likely comes with each near miss, the
number the guns read only once enough have gathered: about 4 rounds of 5.56 (the bots' too) right past the head, or 8 at the edge of the reach, half a second apart.

## The sum

| Step | What the code does | Where |
| --- | --- | --- |
| A near miss | an enemy's round that doesn't hit the soldier and passes within 1.5 m of their middle (`SuppressionSphereRadius`) | `0083A3F0`, `0082F290` |
| What it's worth | the round's own value x 1000, half of that at the edge of the reach (`SuppressionDecay` 0.5) | `00828A40` |
| | x the shooter's and the soldier's specializations (1 without) | `007E86A0`, `0083A5F7` |
| Gathered | added to a count of at most 65535, which the server sends the client | `0082C4D0`, `008289D0`, `007A7900` |
| Fading | nothing for 2 s after the last one, then 10000 x the square of the seconds past those 2 taken off | `006F8580` |
| Suppressed | from 40% of the most, until it's under 30% (`SuppressionHighThreshold`, `SuppressionLowThreshold`) | `0082F1D0`, `007ABA60` |
| What the guns read | 0 while not suppressed; else s = (share - 0.3) / 0.7 | `006F8660` |
| The gun's factor | log10(1 + 9 s) x the gun's own modifier: 0.36 of it at the mark already, 0.79 at 70%, 1 at the most | `007096D0` (VU hooks it: `GunSway:Update`) |

An explosion adds by its own distance (`007E5B20`).

The rounds' own values (Venice-EBX, `WeaponSuppressionData`, the same near and far): 5.56 and the bots' `AI_Western_Tracer` 7, 7.62 NATO 10, .338 and the bolt-action 7.62 NATO 35. So how many
near misses reach the mark, each this long after the last:

| Round | Past the head, 0.5 s | 0.75 m off, 0.5 s | 1.5 m off, 0.5 s | 0.75 m off, 2.5 s | 0.75 m off, 3 s |
| --- | --- | --- | --- | --- | --- |
| 5.56, the bots' | 4 | 5 | 8 | 9 | never |
| 7.62 NATO | 3 | 4 | 6 | 5 | never |
| .338, bolt-action 7.62 | 1 | 1 | 2 | 1 | 1 |

After the last one it holds 2.8 s from the mark, 4.1 s from the most.

## What it says of the bench's fights of 2026-12-27 (`shot-lines.md`)

- **The event isn't "is suppressed now"**: that fits. The message that goes with each addition is sent before the sum is even looked at (`0082C4D0`). That VU's event
  is that message is inferred from its count, not read in VU's own code.
- **A round that hits doesn't count.** With hard bots close by that may leave few that do (a guess: hits and misses weren't counted then).
- **Not explained:** the mark lowered to 0.02 "changed nothing". One rifle round within reach is worth 5 to 11%, so a single one should have been enough. The
  call that lowers the mark answered with the number it meant to write, not with what the data held; whether a later call read it back that day isn't noted.
  Since bfvr-sync 0.2.49 that call reads it back too.

## The next bench run

`bf3vr.log` has a line every ten seconds while fire comes near (`src/suppresslog.h`, together mode, read only):

    Suppression: near misses came 20 times in 10 s, 60% gathered at the most; the game's mark is 40.0%, till 30.0%: 10.0 s suppressed (#126)

1. A bot 15 to 40 m off shooting past the player, a minute. Compare the line with `bfvr.sync swaytest`'s level.
2. `bfvr.sync swaytest x x both 0.02`, the same again: the log's mark must say 2.0%.

| The log | Then |
| --- | --- |
| Much gathered, past the mark, the level above 0 | it works as read; the fights before had too few close misses at a time |
| Much gathered, past the mark, the level 0 | the fault is in how `gunsway.lua` reads the factor |
| Little gathered, the event counted often | the event isn't a near miss of this player's; the sum is right |
| The mark still 40.0% after 2 | the write doesn't reach the game, and likely didn't on 2026-12-27 |

If suppression should set in sooner for a VR player, the mark is the number to change (the soldier's data, everyone's on the server), not the scatter.
