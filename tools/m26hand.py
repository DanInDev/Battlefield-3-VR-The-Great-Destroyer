# m26hand.py <reloadrec.bin of the M26's own reload> > src/m26hand.h: the game's own left hand on the M26, out of its reload as "reloadrec" records it (the gloves' draw
# 13755/15051, bones 0-22 the left's, against 9651/0: bone 0 the body, 2 the handle, 3 the magazine): on the handle at rest, and carrying the magazine.
import struct, sys
import numpy as np

HANDLE_MS, MAG_MS = 93, 2400
draws, data, at = {}, open(sys.argv[1], "rb").read(), 0
while at + 32 <= len(data):
    count, _, _, start, _, _, ms, bones = struct.unpack_from("<8i", data, at)
    at += 32
    if at + bones * 48 > len(data):
        break
    draws.setdefault((count, start), {})[ms] = np.frombuffer(data, "<f4", bones * 12, at).reshape(bones, 3, 4).astype(float)
    at += bones * 48
whole = lambda m: np.vstack([m, [0, 0, 0, 1]])
glove, gun = draws[(13755, 15051)], draws[(9651, 0)]
near = lambda t: min(set(glove) & set(gun), key=lambda ms: abs(ms - t))
row = lambda m: "{" + ", ".join("%.6ff" % (0.0 if abs(v) < 5e-7 else v) for v in m[:3].flatten()) + "}"
rest, carry = near(HANDLE_MS), near(MAG_MS)
body, hand = np.linalg.inv(whole(gun[rest][0])), np.linalg.inv(whole(glove[carry][0]))
own = np.linalg.inv(whole(glove[rest][0]))
table = lambda name, rows: ["inline constexpr float %s[23][12] = {" % name] + ["    " + row(r) + "," for r in rows] + ["};"]
out = ["#pragma once", "", "// The game's own left hand on the M26, from its own reload recorded on our server (tools/m26hand.py, 2026-12-25). Bones 0-22 of the left glove, 3x4 rows.",
       "namespace m26 {", "", "// On its handle at rest, which is where the game holds and fires it: each bone from the gloves' bind space onto the launcher's body."]
out += table("kGripOnBody", [body @ whole(glove[rest][b]) for b in range(23)])
out += ["// ... the same fingers against the glove."] + table("kHandleFingers", [own @ whole(glove[rest][b]) for b in range(23)])
out += ["// With the magazine: its bone in the glove, and each bone against the glove.",
        "inline constexpr float kMagInGlove[12] = " + row(hand @ whole(gun[carry][3])) + ";"]
out += table("kMagFingers", [hand @ whole(glove[carry][b]) for b in range(23)]) + ["", "}  // namespace m26"]
sys.stdout.reconfigure(newline="\r\n")
print("\n".join(out))
