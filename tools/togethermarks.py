"""Writes src/togethermarks.h: the reticle of a multiplayer sight the campaign's table has no marks for (the ballistic scope), baked from the
game's own zoomed models as tools/scopemarks.ps1 bakes the campaign's (each mark's slope from the sight's line, in the world's terms).
  build\\gamesounds.exe --mesh weapons/accessories/<mesh> --out build/sightfiles/<mesh's name>   (once for each mesh below)
  python tools/togethermarks.py
"""
import math
import struct

# The ballistic scope, zoomed on our server 2026-12-24: "Glass 480/552: the view in its bone 0": eye (-0.0004 0.0356 -0.2578) on the SVD, (-0.0003 0.0363
# -0.2587) on the M40A5, both at FOV 5.80 with the first person's projection 7.596 (FOV 15); the line taken through the reticle's own middle (0 0.0348).
# name, folder, zoomed eye in the reticle's bone 0 (glassdump on our server), the first person's FOV zoomed, the world's, colour, parts (count, start, bright)
SIGHTS = [
    ("Ballistic", "ballisticscope_zoom_1p_mesh", (0.0, 0.0348, -0.2580), 15.0, 5.8, (0.0, 0.0, 0.0), [(480, 552, 0), (282, 1032, 1)]),
]


def half(h):
    s = -1.0 if h >> 15 else 1.0
    e, m = (h >> 10) & 31, h & 1023
    return s * (2.0 ** -14 * (m / 1024.0) if e == 0 else 2.0 ** (e - 15) * (1.0 + m / 1024.0))


def part(folder, count, start, eye, scale):
    name = f"build/sightfiles/{folder}/mesh_{count}_{start}"
    stride, offset = next((int(p[3]), int(p[5])) for p in (l.split() for l in open(name + "_dump.txt")) if p[:2] == ["vb", "0"])
    vb, ib = open(name + "_vb0.bin", "rb").read(), open(name + "_ib.bin", "rb").read()
    out = []
    for i in range(start, start + count):
        o = struct.unpack_from("<H", ib, i * 2)[0] * stride + offset
        x, y, z = (half(h) for h in struct.unpack_from("<3H", vb, o))
        u, v = (half(h) for h in struct.unpack_from("<2H", vb, o + 28))
        d = z - eye[2]
        out.append(((x - eye[0]) / d * scale, (y - eye[1]) / d * scale, u, v))
    return out


def main():
    text = ["// Written by tools/togethermarks.py from the game's own zoomed models: the reticles of the multiplayer's sights the campaign's scopemarks.h has none for.",
            "#pragma once", "", '#include "scopemarks.h"', "", "namespace togethermarks {", ""]
    rows = []
    for name, folder, eye, weapon, world, colour, parts in SIGHTS:
        scale = math.tan(math.radians(world / 2)) / math.tan(math.radians(weapon / 2))
        verts = {0: [], 1: []}
        for count, start, bright in parts:
            verts[bright] += part(folder, count, start, eye, scale)
        reach = max(max(abs(v[0]), abs(v[1])) for k in verts.values() for v in k)
        use = []
        for bright, word in ((0, "Dark"), (1, "Bright")):
            if verts[bright]:
                text.append(f"inline constexpr scopemarks::Vertex k{name}{word}[] = {{")
                cells = ["{%.5ff, %.5ff, %.4ff, %.4ff}," % v for v in verts[bright]]
                text += ["    " + " ".join(cells[i:i + 6]) for i in range(0, len(cells), 6)]
                text.append("};")
                use += [f"k{name}{word}", str(len(verts[bright]))]
            else:
                use += ["nullptr", "0"]
        rows.append("inline constexpr scopemarks::Marks k%s{%s, {%.1ff, %.1ff, %.1ff}, %.4ff};" % (name, ", ".join(use), *colour, reach))
        print(name, "dark", len(verts[0]), "bright", len(verts[1]), "reach %.4f" % reach)
    text += [""] + rows + ["", "}  // namespace togethermarks", ""]
    open("src/togethermarks.h", "w", newline="\n").write("\n".join(text))


main()
