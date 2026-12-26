"""Writes src/moresightmodels.h from the game's own meshes: the M145's marks (its zoomed model's two flat dark parts) and the IRNV's two dots, each as its
vertices once (x y z, metres, in the part's own bone 0; u v on the game's sheet of markings) and three indices a triangle.

    gamesounds --mesh weapons/accessories/m145/m145_zoom_1p_mesh --out <dir>/m145_zoom_1p_mesh
    gamesounds --mesh weapons/accessories/irnv/irnv_dotreticule_1p_mesh --out <dir>/irnv_dotreticule_1p_mesh
    gamesounds --mesh weapons/accessories/irnv/irnv_dotreticule_small_1p_mesh --out <dir>/irnv_dotreticule_small_1p_mesh
    python tools/moresights.py <dir> src/moresightmodels.h
"""
import re
import struct
import sys

PARTS = [
    ("M145", "the M145's marks: its zoomed model's 150/0 (the lines, the numbers) and 480/4281 (the dark ring at its glass's edge), Scope_HUD both",
     [("m145_zoom_1p_mesh", 150, 0), ("m145_zoom_1p_mesh", 480, 4281)]),
    ("IrnvDot", "the IRNV's dot (60/0, Scope_HUD_Preset, the RX01's dot's own shader): the guns' whose dot sits far ahead of the sight",
     [("irnv_dotreticule_1p_mesh", 60, 0)]),
    ("IrnvDotSmall", "... and the small one, on the guns whose dot sits near it", [("irnv_dotreticule_small_1p_mesh", 60, 0)]),
]
UV_AT = 28


def half(h):
    s, e, m = (h >> 15) & 1, (h >> 10) & 31, h & 1023
    v = m / 1024 * 2.0 ** -14 if e == 0 else (1 + m / 1024) * 2.0 ** (e - 15)
    return -v if s else v


def number(v):
    text = repr(struct.unpack("<f", struct.pack("<f", v))[0])
    short = "%.9g" % v
    return (short if "." in short or "e" in short else short + ".0") + "f" if len(short) < len(text) else text + "f"


def part(folder, count, start):
    name = "%s/mesh_%d_%d_" % (folder, count, start)
    stride, offset = map(int, re.search(r"vb 0 stride (\d+) offset (\d+)", open(name + "dump.txt").read()).groups())
    vb, ib = open(name + "vb0.bin", "rb").read(), open(name + "ib.bin", "rb").read()
    index = struct.unpack_from("<%dH" % count, ib, 2 * start)
    out = []
    for i in index:
        at = offset + i * stride
        x, y, z = (half(h) for h in struct.unpack_from("<3H", vb, at))
        u, v = (half(h) for h in struct.unpack_from("<2H", vb, at + UV_AT))
        out.append((x, y, z, u, v))
    return out


def main():
    where, to = sys.argv[1], sys.argv[2]
    lines = ["// Written by tools/moresights.py from the game's own meshes (gamesounds --mesh). Pure, no game.", "#pragma once", "", "#include <cstdint>", "",
             '#include "sightmodels.h"', "", "namespace moresightmodels {", ""]
    for name, what, draws in PARTS:
        each = [v for folder, count, start in draws for v in part(where + "/" + folder, count, start)]
        seen = {}
        for v in each:
            seen.setdefault(v, len(seen))
        lines.append("// " + what)
        lines.append("inline constexpr sightmodels::Vertex k%s[] = {" % name)
        row = []
        for v in seen:
            row.append("{" + ", ".join(number(n) for n in v) + "}")
            if len(row) == 3:
                lines.append("    " + ", ".join(row) + ",")
                row = []
        if row:
            lines.append("    " + ", ".join(row) + ",")
        lines.append("};")
        lines.append("inline constexpr uint8_t k%sIndex[] = {" % name)
        order = [str(seen[v]) for v in each]
        for i in range(0, len(order), 30):
            lines.append("    " + ", ".join(order[i:i + 30]) + ",")
        lines.append("};")
        lines.append("")
        assert len(seen) < 256
    lines += ["}  // namespace moresightmodels", ""]
    open(to, "w", newline="\n").write("\n".join(lines))


main()
