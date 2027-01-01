# The physics' step length under Venice Unleashed

Read in `build\vu_mem.exe`, 2027-01-01, for #154 (in some sessions a turning turret is turned about four times too fast on this PC and pulled back by the server).

**VU has replaced the game's fixed step length with two words of its own**, side by side: a float (`60F7EE44` in that run) and a double (`60F7EE48`). Their place
changes with each start; the game's instructions hold it.

| Word | Read at |
| --- | --- |
| the float, loaded (`D9 05`) | `0058C163`, `0058CFDC`, `0058D8A1`, `005CA4E1`, `005CA5CA` (a rigid body's setTransform), `005CA6E9` |
| the double, divided by (`DC 35`, `F2 0F 5E 05`) | `01064E2D`, `01084BCC`, `0119BAFD`, `0119BEDD`, `0119C14D`, `0119C3CD`, `0119DAC9` |

**Why it matters for #154:** a client whose step here isn't the server's would turn things at another speed than the server does. That is a lead, not a finding: the
value in a bad session has never been read.

**What the log says now** (`src/vustep.h`): the step once at the first seat taken, and beside each "the game's own view lurched back" line. A good session's should say 0.03333 s on
a server of 30 steps a second. If a bad one says the same, this lead is dead.
