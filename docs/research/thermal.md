# The thermal picture in a night scope's glass (weapon.txt `thermal`)

Night Shift's M40A5 and Kaffarov's M82A3 carry a thermal scope (the IRNV sight, 8.51 times). In the flat game the whole screen turns thermal while it's
zoomed: warm men bright on a dark world. In VR only the glass should. This work gives that glass its own thermal picture, made for it alone, and leaves
both eyes' own pictures as they are.

**On with no line** (`kBuiltIn` 2 in `src\thermallook.h`). Night Shift was played with it on 2026-12-22, its four lamps and the infrared light found with it,
and its glass was looked at closely in both eyes before it went on for everyone. The same sight on guns picked up (Kaffarov, The Great Destroyer: section 5)
comes on with it and hasn't been seen in the game.

## 1. The words

| Line | What it does |
| --- | --- |
| `thermal N` | 0 off, 1 the glass brightened, 2 the thermal look (the built-in); `thermal` alone is 2 |
| `thermalforce 1` | a test: every magnified scope's glass taken for a thermal one (the M416's ACOG, the Mk11's scope, on any level) |
| `thermalgain G` | the glass's light scaled, 0.1 to 10 (1) |
| `thermalcolor N` | 0 orange men on dark blue-green, the game's own table; 1 white men on dark grey |
| `thermalfog 1` | the game's own green thermal fog in the look 2 (none without it) |
| `thermallog 1` | one line a second with the numbers |
| `thermaleyes N` | 1 (the built-in, while `thermal` is on) the eyes' picture kept plain while the game's own zoom of this sight is held (section 6); 0 the game's |

Read by `thermallook::WordsIn` out of all that skin.cpp's reader hands it (the size is the reader's alone). A word counts only where it starts its line, so
a remark behind another word ("standin 0 (for the thermal test)") is no order. A line taken away is the built-in again.

## 2. How the game does it (read in its data)

The zoom level `10xENVG` (field of view 7; `1xENVG` has 40) switches on `FX/VisualEnviroments/NightVision/IR_Enhanched_NightVision`:

- light: a dim even one, sun 0.1, sky 0.04, ground 0.03, from 60 degrees up; no sun shine; a level exposure of 5;
- a shader parameter `FLIRData` (1 1 1 1): the soldiers' own pixel shader pulls its colour to (3.3 0 3.3) by its fourth number times the object's own
  `FLIRScale`: a magenta no other material has. This is the heat key. What the game does with a dead man's scale isn't known;
- 113 of the 4251 pixel shaders dumped read it, not the soldiers' alone. 30 have a heat map of their own (`texture_HeatMap`: with the camouflage, scratch and
  burned pictures, so vehicles and wrecks); 28 of those go to (map + 0.3, 0, map + 0.3), 1 at most, by the same two numbers (0347ec5a1980d1b5): an engine warm in
  the map to 1, the hull to 0.3, which the game's table and the glass here both show as hot. The others are props with one fixed warmth (0.3 to 1.3) and
  the vehicles' screens. So **engines are the game's own work too**; how warm a standing car is depends on its own `FLIRScale`, not known;
- a green fog to 800 m;
- a colour table (`colorcube_flir_irnvg_coop`, 32 x 32 x 32) by which magenta comes out orange and everything else on a dark blue-green ramp, with
  brightness 2, contrast 1.5, saturation 0.7 beside it.

The environment is one for the whole frame, so in the game every view gets it, both eyes too.

## 3. What the mod does

1. **Look 2, the light and the key** (`thermalview::BeforeSetup`, called from `scopeview.cpp`'s ViewSetupHook). The world renderer copies the blended
   environment afresh into each of its views on every dispatch (by 01791F30), and the view's setup (017C22D0, called from 017C7BE4 alone) reads
   it there. Right before that setup, for the scope's own renderer only, `thermallook::Apply` writes the light, no fog, and `FLIRData` into that copy.
   Everything is checked first (switches 0 or 1, angles and colours finite, tone method 0 to 3, at most 16 parameters, every name readable); anything
   not as measured and nothing is written, one log line says why, and the glass falls back to look 1.
2. **The table's work** (`thermallook::kHlsl`, called in `gunshaders.h`'s kScopeZoom inside `#ifdef THERMAL`). The picture's light is toned as the game
   tones it (FilmicNeutral), the key read as `min(r, b) - g`, warm made orange (or white) and the rest put on the table's dark ramp; fires and lamps go to
   a warm white by their light. Then the eye's tone map is inverted and its exposure divided out, so the glass looks the same whatever the eye's exposure.
3. **Look 1** touches nothing of the game's: the same picture the scope shows today, its light seen at 3 times the eye's exposure, its colours kept, the
   heat key not looked for where there can be none (a wall in purple light has red and blue over green too).
4. **While look 2's picture isn't there yet** (the scope's own picture starts a few frames after the glass is big and straight before the eye, and can miss a
   frame) the glass has look 2's dark world on the picture there is, at the eye's own exposure and with no heat: no bright flash at a raise. Look 1 only where
   look 2 can't be: refused, or its picture due for half a second and not come (`scopeview 0`, held back for the frame rate, no memory for it):
   `thermallook::LookNow`.

No draw and no pass more than today. The two thermal shaders are compiled only once a word asks, on a thread of their own at the lowest priority, and kept in
the shader cache. The lens shader of every other sight is byte for byte the one it was (thermaltest t6). `thermaltest cost` draws a glass of 1600 x 1600 on the
computer's own card: 0.34 ms with the look against 0.16 without (the owner's card, 2026-12-22, with the game running beside it, so the real numbers may be lower);
a smaller glass takes its share of that. In the game nothing is measured yet.

The eye's exposure comes from the mod's own copy of the eyes' tone-map constants (`postpin::EyeExposure`), never from the game's mapped memory. Pictures of
100 degrees and narrower have no such copy by themselves: `postpin::TakeTone` has it kept there too, nothing scaled, from the first look through a thermal
glass till 10 s after the last. Without one the level's MaxExposure is used (the log then says the glass may be too dark), without that 5.

## 4. The state's offsets (from the state's start; the state is at view + 0x1F2F0, renderer + 0x27F10 + view x 0x1FDC0)

| Offset | What | Checked by |
| --- | --- | --- |
| +0, +20, +30 | sun, sky and ground colour, three floats each | read once, not checked a second time |
| +40, +44 | the sun's height and its way round, degrees | the sun's vector built from [1F330] and its neighbour |
| +4C, +50, +58 | sky light's angle factor, sun's shine, sun shadow's height scale | read once, not checked a second time |
| +7C | the outdoor light on, a byte | read at 1F36C |
| +114 | the tone map's method (3 FilmicNeutral, 2 Filmic: a reading) | compared with 3 at 017C0EF4 and 017C1074 |
| +124 | MaxExposure | read once, not checked a second time |
| +250 to +29C, +2B4 to +2B7 | the fog, and four switches of it, the second the fog on | the switch at +2B5: read (1F5A5) at 017BDC35; the numbers read once |
| +660, 20h each | the shader parameters: four floats, the name's pointer at +10h | the loop 017B8760, and the blend's end (01798682) that writes them |
| +91C | how many, 16 at most | the same two |

A name is looked up without regard to case (006BB420 lowers it).

Read in the disassembly of the first build's image; the 2026-12-10 build has the same code at the addresses in `src\gamebuild1210.h`. No offset has been
read in the running game by this lane.

## 5. The sight (`src\irnvsight.h`)

- Its mesh: body 6441 from 24, depth pass 6441 from 6465, glass 24 from 0. The look is a property of the mesh (`thermalview::Mark` after SightMarks in
  skin.cpp's DrawHeldPart), so any gun's row with it gets the look.
- Its power: 8.51 on the M40A5 (body draw 14127) and the M82A3 (17022), 1.43 on any other gun.
- Its cross on the two rifles is the mod's own, with a small mark every 0.0063 (from the game's mesh and its two fields of view), white with a dark edge. How
  thick the game draws its own isn't known. At 1.43 times it has the gun's own dot (moresights.h).
- With the word on, a 1.43 one gets its own picture as the Javelin's CLU does: the sight is a closed tube, and the eye's own picture there is its inside.
- **The rows.** Every other gun's is moresights.h's (1.43 times, each gun's own red dot from the game's mesh, never on these two rifles nor the Type 88; its draws,
  place and radius written once, in irnvsight.h). It's on with `irnvsight 1`, and with `thermal 1` or `2` by itself (kaffarovwords.h's EndWords). The M40A5's is in too (m40a5rows.h: `onlyOn` its body draw, 8.51 times, this file's cross; the gun is
  held by the mod with no line at all), the M82A3's comes with that gun. With `thermal 1` or `2` their scope has its lens and the mod's cross whatever its row says of its marks (`thermalview::Cross`, asked first by skin.cpp's SightMarks and
  SightRefused): a row that calls them unmeasured is overruled only while the word is on. One row for all guns would make every dropped gun's 8.51.

Which guns have it, by every kit (`Characters/Soldiers/Customizations`) and every pickup in the campaign levels' own data (the installed game, 2026-12-22; a level
also lists the sight among the parts each of its guns could have: that says nothing):

| Mission | Guns | Whose | Power |
| --- | --- | --- | --- |
| Night Shift | M40A5 (`u_m40a5_sp_sniper_nvg`) | the player's kit (UsHumanSpSoldier_SP_Sniper) and a pickup in the overwatch's logic | 8.51 |
| Kaffarov | M82A3 (`u_m82_sp_villa_irnv`) | the player's from the pool house on (SP_Dima_SP_10_Sniper) | 8.51 |
| Kaffarov | AEK-971, AK-74M, F2000, SCAR-H; RPK-74M, Type 88; DAO-12, USAS-12 | the pool house's mercenaries (SP_MERC_ASSAULT, _LMG, _SHG_IRNV) | 1.43 |
| The Great Destroyer | MP7, Saiga 12K | Solomon's guards (TERR_SMG, TERR_SHG_SolomonsGuard) | 1.43 |
| Operation Guillotine | none (the M98B has the plain ballistic scope) | | |
| the others | none | | |

## 6. The eyes kept out of the game's own zoom (`thermaleyes`, on while `thermal` is)

Night Shift's infrared signal waits for the game's own zoom, and that zoom turns the whole frame thermal. The game's blend of its
environments (01797FD0; 01842CA0 in the 2026-12-10 build; its one caller, 00FB97D5, takes nothing back) is hooked. From a look through a thermal glass (1.5 s
for the zoom to come: the gun and its glass are gone while it's held) and then for as long as there is one (till 2 s after the last), each environment in
its list (pointers from [self+20h] to [self+24h]) with a `FLIRData` of weight over 0 (parameters' pointers at +70h, their count at +B4h) has its own skip
byte (+9, read at 017980BF) set for that one call and put back after it. The scope's own picture doesn't need it: section 3 writes its own. It is hooked
only at the first look through a night sight itself (not `thermalforce`'s). A hook on the blend was never run in the game. With the gun not held by the mod
(`m40a5 0`) no thermal glass is ever looked through, so the game's own zoom stays the game's.

## 7. The runbook (nobody in the headset; `standin 1`)

The list with what each should show is in the lane's questions; `check_thermal.ps1` beside the other in-game checks runs 1 to 5 by itself on Guillotine's
`og_SaveAfterWall_2026-12-09` (the SCAR-H's ACOG at the eye) and counts the orange, the raw magenta and the other eye's brightness in its pictures. In this order:

1. `thermal 1`, `thermalforce 1`, `thermallog 1`, the M416's ACOG at the eye, anywhere dark: the glass brighter, the world round it as before.
2. `thermal 2`, the same, at living and dead men by night, 30 to 110 m: living men orange, never magenta; the log's "Thermal: on, look 2 ... FLIRData entry
   n of m". **If men stay dark there, the key doesn't reach them** and the look needs another way: a variant of the soldiers' own shaders.
3. `thermalcolor 1`, `thermalfog 1`, `thermalgain`: the owner's choice.
4. `gputime 1` at `thermal 0`, 1 and 2.
5. On Night Shift with the M40A5: without `thermalforce`; with the game's zoom held for over 2 s, no line (plain eyes) and `thermaleyes 0` (the infrared signal no
   longer needs that zoom: signalscope.h; it's the fall-back there).
6. `kBuiltIn` 2: done.

## 8. The tests (`tools\thermaltest.cpp`)

The words and skin.cpp's chain (t1, t2), the state's writes and refusals (t3), the tone curve both ways (t4), the colours against the game's own table (t5: needs
`build\thermal\flir_table.bin`, the table's 131072 bytes, never committed; skipped without it), the shader against its C++ (t5), other sights' shader unchanged
(t6), pictures through the real lens shader on a software graphics card (t7: `build\thermal\*.png`, a scene made up for it, not the game's), numbers off
them (t8, t9), purple light, and which look a glass has from its raising on (t9), the sight, its cross and whose it is (t10), the wiring (t11), the blend's list
and a zoom held for 35 s (t12).
