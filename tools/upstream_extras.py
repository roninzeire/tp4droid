#!/usr/bin/env python3
"""The extras brought from Top Gear PC 2.4.0: infinite fuel, tall road (Top Gear 2 and 3000), rival view.

Fuel: the tank never goes down with it, and does without it. Tall road: the horizon goes up, the
HUD and the race itself stay as they were, and the pictures in between two frames lie between them
(no jumps). Rival view: the player's view above, a dark gap, and the rival's road below it.
"""

import argparse
import os
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

from tg2_wide_views import pixel, read_ppm

# Per game: the recording, the player's fuel word, two frames to read it at, the picture's frame,
# a run of frames over hills, and a corner of the HUD (x, y, width, height).
GAMES = {
    "1": ("race_1p.txt", 0x1E62, (4500, 5400), 4400, None, None),
    "2": ("first_race.txt", 0x01AE, (3000, 4600), 3500, (4960, 5000), (25, 22, 60, 20)),
    "3": ("first_race.txt", 0x0258, (5400, 6600), 5520, (6300, 6340), (14, 8, 60, 12)),
}


def run(args, options, frames, extra=()):
    fd, script = tempfile.mkstemp(suffix=".txt")
    with os.fdopen(fd, "w") as out, open(os.path.join(args.inputs, GAMES[args.game][0])) as f:
        out.write("0 smooth on\n" + "".join(f"0 {o} on\n" for o in options) + f.read())
    subprocess.run([args.bin, "--rom", args.rom, "--port", "native", "--frames", str(frames), "--input", script, *extra],
                   check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    os.unlink(script)


def fuel(args, d, options, frame):
    path = os.path.join(d, f"fuel{len(options)}-{frame}")
    run(args, options, frame, ["--dump-wram", path])
    with open(path, "rb") as f:
        ram = f.read()
    a = GAMES[args.game][1]
    return ram[a] | ram[a + 1] << 8


def shots(args, d, options, first, last):
    out = os.path.join(d, "_".join(options) + f"-{first}")
    os.mkdir(out)
    run(args, options, last + 1, ["--interp-steps", "2", "--shots-every", "1", "--shots-from", str(first), "--shots-dir", out])
    return {n: read_ppm(os.path.join(out, n)) for n in sorted(os.listdir(out))}


def difference(a, b):
    points = [(x, y) for y in range(2, a[1], 5) for x in range(2, a[0], 5)]
    return sum(max(abs(p - q) for p, q in zip(pixel(a, *at), pixel(b, *at))) > 40 for at in points) / len(points)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--bin", required=True)
    ap.add_argument("--rom", required=True)
    ap.add_argument("--inputs", required=True)
    ap.add_argument("--game", required=True, choices=GAMES)
    args = ap.parse_args()
    _, _, at, still, hills, hud = GAMES[args.game]
    bad = []

    def check(ok, text):
        print(text + ("" if ok else "  WRONG"))
        if not ok:
            bad.append(text)

    with tempfile.TemporaryDirectory() as d, ThreadPoolExecutor(4) as pool:
        tanks = [pool.submit(fuel, args, d, o, f) for o in ((), ("fuel",)) for f in at]
        if args.game == "1":
            view = pool.submit(shots, args, d, ("fullview", "rivalview"), still, still)
            plain = pool.submit(shots, args, d, ("fullview",), still, still)
        else:
            view = pool.submit(shots, args, d, ("tallroad",), still, still)
            plain = pool.submit(shots, args, d, ("smooth",), still, still)
            moving = [pool.submit(shots, args, d, (o,), *hills) for o in ("tallroad", "smooth")]
        off0, off1, on0, on1 = (t.result() for t in tanks)
        check(off1 < off0, f"fuel without it: {off0} -> {off1}")
        check(on1 == on0 >= off0, f"infinite fuel: {on0} -> {on1}")
        name = f"frame{still:06d}.ppm"
        a, b = view.result()[name], plain.result()[name]
        if args.game == "1":
            gap = [max(pixel(a, x, y)) for y in (166, 167) for x in range(0, a[0], 4)]
            check(max(gap) == 0, "rival view: a dark gap between the views")
            below = {pixel(a, x, y) for y in range(168, 224, 4) for x in range(0, a[0], 4)}
            check(len(below) > 6, f"rival view: {len(below)} colours in the rival's view")
            check(difference(a, b) > 0.2, "rival view: not the plain full view")
        else:
            moved = difference(a, b)
            check(moved > 0.1, f"tall road: {moved:.0%} of the picture changed")
            x0, y0, w, h = hud
            same = all(pixel(a, x, y) == pixel(b, x, y) for y in range(y0, y0 + h) for x in range(x0, x0 + w)
                       if max(pixel(b, x, y)) > 200 and min(pixel(b, x, y)) < 90)
            check(same, "tall road: the HUD stays")
            # In-between pictures: how much further than the frames themselves are apart. Those of
            # the game as it was are the measure.
            jumps = []
            for m in moving:
                p = m.result()
                worst = 0
                for f in range(hills[0] + 1, hills[1] + 1):
                    last, mid, this = p.get(f"frame{f - 1:06d}.ppm"), p.get(f"frame{f:06d}_1.ppm"), p.get(f"frame{f:06d}.ppm")
                    if last and mid and this:
                        worst = max(worst, min(difference(last, mid), difference(mid, this)) - difference(last, this))
                jumps.append(worst)
            check(jumps[0] < jumps[1] + 0.08, f"tall road: in-between pictures off by {jumps[0]:.1%} (as it was: {jumps[1]:.1%})")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
