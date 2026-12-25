# gp30hand.py <reloadrec.bin of the GP-30's own reload> > src/gp30hand.h: the game's own left hand on the GP-30, out of its reload as "reloadrec" records it
# (the gloves' draw 13755/15051, bones 0-22 the left's, against 6666/0, bone 0 the round, 1 the launcher): on its grip at rest, and with the round at the muzzle.
import struct, sys
import numpy as np

GRIP_MS, ROUND_MS = 78, 2734  # at rest on the grip; the round held still at the muzzle before it goes in
draws, data, at = {}, open(sys.argv[1], "rb").read(), 0
while at + 32 <= len(data):
    count, _, _, start, _, _, ms, bones = struct.unpack_from("<8i", data, at)
    at += 32
    if at + bones * 48 > len(data):
        break
    draws.setdefault((count, start), {})[ms] = np.frombuffer(data, "<f4", bones * 12, at).reshape(bones, 3, 4).astype(float)
    at += bones * 48
whole = lambda m: np.vstack([m, [0, 0, 0, 1]])
glove, gun = draws[(13755, 15051)], draws[(6666, 0)]
row = lambda m: "{" + ", ".join("%.6ff" % (0.0 if abs(v) < 5e-7 else v) for v in m[:3].flatten()) + "}"
out = ["#pragma once", "",
       "// The game's own left hand on the GP-30, from its own reload recorded on our server (tools/gp30hand.py, 2026-12-25). Bones 0-22 of the left glove, 3x4 rows.",
       "namespace gp30 {", "", "// On its grip at rest: each bone from the gloves' bind space onto the launcher's body.",
       "inline constexpr float kGripOnBody[23][12] = {"]
body = np.linalg.inv(whole(gun[GRIP_MS][1]))
out += ["    " + row(body @ whole(glove[GRIP_MS][b])) + "," for b in range(23)]
hand = np.linalg.inv(whole(glove[ROUND_MS][0]))
out += ["};", "// With the round at the muzzle, held by its nose: the round's bone in the glove, and each bone against the glove.",
        "inline constexpr float kRoundInGlove[12] = " + row(hand @ whole(gun[ROUND_MS][0])) + ";", "inline constexpr float kRoundFingers[23][12] = {"]
out += ["    " + row(hand @ whole(glove[ROUND_MS][b])) + "," for b in range(23)]
out += ["};", "", "}  // namespace gp30"]
sys.stdout.reconfigure(newline="\r\n")
print("\n".join(out))
